// D36P: one short teleport for every trigger, Duke 3D's feel (Modernized;
// Vanilla keeps the game's own beam and exit hold). Note 620.
//
// The game sends every teleport through its beam (0x80099614(actor, dir):
// dir 1 out, 0 in; record at actor+0x1e0, updated by 0x800996f4 from Duke's
// class 2 and class 5 updates while player word bit 0x20000000 is set) and
// every level end through the exit state 0x800c5684 (state 7 counts the word
// 0x800dd820 down in milliseconds, then end code 4 and the statistics).
//
// - Departure: the beam's two ends separate (rec+8 down, rec+0x18 up, 3 x the
//   frame delta each per tick, phase 1 until 1201 apart) and the glow fades
//   Duke's light (+0x1b, 4 x the delta) tp_speed times faster. The pad
//   handler moves Duke as soon as the bit clears.
// - Arrival: the first update runs (the beam sound at Duke, sparks, the two
//   blue glows, which fade on their own), then the beam ends at once: Duke is
//   visible at his normal light and in control (Duke 3D never locks input).
// - The flash (screen_flash.cpp teleport_flash_*): a quick rise on departure,
//   falls away on arrival.
// - D36Q: every level end plays the time slip (screen_flash.cpp level_end_*,
//   the present shear and tint): a teleporter exit flares first, an area
//   exit (no departure beam: a trigger area, an object, a boss kill off a
//   pad) slips at once. No level table: the kind follows from whether the
//   game's own exit ran the beam. The countdown is cut to the slip's length.
// - Pads read as live (teleport_pads.h; lights and glows in prop_lights.cpp).
// - Portal exits keep first person (pivot(): the game points the camera's
//   look target at its portal copy of Duke's pivot, 0x800dd808).

constexpr uint32_t tp_exit_state=0x800c5684,tp_exit_timer=0x800dd820,tp_portal_pivot=0x800dd808;
constexpr int tp_speed=8;              // departure beam: 0.8 s becomes about 0.15 s
constexpr int32_t tp_exit_hold_ms=830; // D36Q teleporter exit: the flare, the 600 ms slip, a black beat
constexpr int32_t tp_area_hold_ms=700; // D36Q area exit: the 600 ms slip, a black beat
static PSX_RL uint64_t tp_fast_out,tp_fast_in,tp_exit_cuts,tp_beams_out,tp_beams_in;
PSX_RL_COPY(tp_fast_out) PSX_RL_COPY(tp_fast_in) PSX_RL_COPY(tp_exit_cuts) PSX_RL_COPY(tp_beams_out)
PSX_RL_COPY(tp_beams_in)
static PSX_RL uint8_t tp_last_exit_state;
PSX_RL_COPY(tp_last_exit_state)
// D36Q: an exit while Duke is mid-line waits for him (live view, the exit
// countdown held), then slips; capped so a stuck stream never strands play.
constexpr uint32_t tp_speech_state=0x800c26a8;   // 5-7 while a line streams (concurrent_music.cpp)
constexpr int64_t tp_line_cap_ms=4000;
static PSX_RL bool tp_line_wait;
PSX_RL_COPY(tp_line_wait)
static PSX_RL_OBJ LevelEndKind tp_line_kind;
PSX_RL_COPY(tp_line_kind)
static PSX_RL_OBJ std::chrono::steady_clock::time_point tp_line_t0;
PSX_RL_COPY(tp_line_t0)
static PSX_RL uint64_t tp_line_waits;
PSX_RL_COPY(tp_line_waits)
// While Duke finishes a line at an area exit he can look and shoot with his
// feet planted (the game's exit lock, class 5 and the camera's follow bit, is
// lifted and put back as the slip starts; movement input is held back by
// input_plant_feet); a teleporter exit stays locked (its beam is running).
static PSX_RL bool tp_line_free;
PSX_RL_COPY(tp_line_free)
static PSX_RL uint8_t tp_line_class;
PSX_RL_COPY(tp_line_class)
static PSX_RL uint32_t tp_line_cam;
PSX_RL_COPY(tp_line_cam)
static void teleport_line_free(bool on) {
    if(on) {
        tp_line_class=psx_mod_read_byte(player+0x15);tp_line_cam=psx_mod_read_word(camera+0x80);
        psx_mod_write_byte(player+0x15,2);psx_mod_write_word(camera+0x80,tp_line_cam|1u);tp_line_free=true;
        input_plant_feet(true);   // look and shoot, feet planted (user choice)
    } else if(tp_line_free) {
        psx_mod_write_byte(player+0x15,tp_line_class);psx_mod_write_word(camera+0x80,tp_line_cam);tp_line_free=false;
        input_plant_feet(false);
    }
}
static PSX_RL int64_t tp_line_last_ms;
PSX_RL_COPY(tp_line_last_ms)
static bool teleport_duke_talking() {
    const int st=psx_mod_read_half(tp_speech_state);
    return (st==5 || st==6 || st==7) && !duke_talk_muted();
}
// The game keeps a line's state for about a second of silent stream after
// the words end (measured on DUKE HILL's lever line): the wait also ends once
// the CD input (the voice) has had no audible frame for tp_line_quiet_ms.
constexpr int64_t tp_line_quiet_ms=250;
static PSX_RL uint64_t tp_line_audible;
PSX_RL_COPY(tp_line_audible)
static PSX_RL_OBJ std::chrono::steady_clock::time_point tp_line_heard;
PSX_RL_COPY(tp_line_heard)
static uint64_t teleport_voice_audible() {
    AudioTraceStats st{};audio_trace_get_stats(&st);
    return st.tap_audible[AUDIO_TAP_CD_IN];
}
static bool teleport_modern() {
    return input_modernized() && !psx_mod_replay_active() && !g_precise_mode && !g_ls_mode;
}
static uint32_t teleport_record(uint32_t actor) {
    const uint32_t rec=psx_mod_read_word(actor+0x1e0);
    return rec>=0x800dd9f0u && rec<0x800dd9f0u+6*0x2c && !((rec-0x800dd9f0u)%0x2c) ? rec : 0;
}
// 0x80099614 entry: a beam starts on an actor.
static void teleport_beam_start(CPUState* cpu) {
    if(cpu->gpr[4]!=player || !teleport_modern()) return;
    if(cpu->gpr[5]) {++tp_beams_out;teleport_flash_depart();rumble_play(Rumble::teleport_out);}
    else ++tp_beams_in;
}
// 0x800996f4 entry: one beam update (a0 the actor).
static void teleport_beam_update(CPUState* cpu) {
    if(cpu->gpr[4]!=player || !teleport_modern()) return;
    const uint32_t rec=teleport_record(player);
    if(!rec || !(psx_mod_read_word(player)&0x20000000u)) return;
    const uint16_t flags=psx_mod_read_half(rec);
    const int16_t phase=(int16_t)psx_mod_read_half(rec+2);
    const int32_t delta=(int32_t)psx_mod_read_word(0x800d21fc);
    if(delta<=0 || delta>100) return;
    if(flags&0x8000) {
        // Out: run the column and the glow tp_speed times as fast (the game's
        // own step is added once by the update itself).
        if(phase==1) {
            const int32_t extra=(tp_speed-1)*3*delta;
            psx_mod_write_word(rec+8,(uint32_t)((int32_t)psx_mod_read_word(rec+8)-extra));
            psx_mod_write_word(rec+0x18,(uint32_t)((int32_t)psx_mod_read_word(rec+0x18)+extra));
        }
        if(flags&2) {
            const int light=psx_mod_read_byte(player+0x1b),step=(tp_speed-1)*4*delta;
            // Leave one game step for the update, which ends the beam at 0.
            psx_mod_write_byte(player+0x1b,(uint8_t)std::max(std::min(light,4*delta),light-step));
        }
        ++tp_fast_out;
        return;
    }
    // In: the first update (phase 0) has played the sound, the sparks and the
    // glows; from the next one Duke is simply there.
    if(phase<1) return;
    const uint32_t desc=psx_mod_read_word(player+0x48);
    const uint8_t light=desc>=0x80010000u && desc<0x801fff00u ? psx_mod_read_byte(desc+5) : psx_mod_read_byte(player+0x1b);
    psx_mod_write_byte(player+0x1b,light);
    psx_mod_write_word(player,psx_mod_read_word(player)&~(0x20000000u|0x10000u|0x40u));
    psx_mod_write_half(rec+2,2);psx_mod_write_half(rec,(uint16_t)(flags|2));
    teleport_flash_arrive();rumble_play(Rumble::teleport_in);
    ++tp_fast_in;
}
// Pads that read as live (teleport_pads.h): each pad's own light (+0x1b,
// the game's object light, which colors its metal frame) keeps the level's
// value while usable (the shimmer is added at the draw, near_clip.cpp) and
// is near dark while not.
// The value the level gave it is the base (kept per object table slot).
static uint32_t tp_pad_obj[64];static PSX_RL uint8_t tp_pad_base[64]; PSX_RL_COPY(tp_pad_base)
static PSX_RL bool tp_pad_was[64];
PSX_RL_COPY(tp_pad_was)
static PSX_RL uint64_t tp_pad_flares;
PSX_RL_COPY(tp_pad_flares)
// A pad that turns usable while the level runs flares (teleport_pads.h);
// one usable from its first frame (level start, a load) does not.
static void teleport_pad_flare_start(uint32_t o,uint32_t ms) {
    unsigned slot=0;uint32_t oldest=0;
    for(unsigned i=0;i<teleport_pad_flare_slots;++i) {
        const uint32_t at=teleport_pad_flare_at[i].load(std::memory_order_relaxed);
        if(teleport_pad_flare_obj[i].load(std::memory_order_relaxed)==o) {slot=i;break;}
        if(i==0 || ms-at>oldest) {oldest=ms-at;slot=i;}
    }
    teleport_pad_flare_at[slot].store(ms,std::memory_order_relaxed);teleport_pad_flare_obj[slot].store(o,std::memory_order_relaxed);
    ++tp_pad_flares;
}
static PSX_RL uint64_t tp_pad_frames;
PSX_RL_COPY(tp_pad_frames)
static void teleport_pads_frame() {
    const uint32_t ms=ttk_draw_clock_ms();   // the draws' clock (flares, shimmer)
    for(uint32_t i=0;i<64;++i) {
        const uint32_t o=psx_mod_read_word(0x800d2550u+4*i);
        if(o<0x80010000u || o>0x801fff00u || (o&3) || psx_mod_read_half(o+0x2c)!=teleport_pad_type) {tp_pad_obj[i]=0;continue;}
        const bool usable=teleport_pad_usable(o);
        if(tp_pad_obj[i]!=o) {tp_pad_obj[i]=o;tp_pad_base[i]=psx_mod_read_byte(o+0x1b);tp_pad_was[i]=usable;}
        // D20L (fourth playtest): the page shows the pads as in play
        // (teleport_pad_usable), so as it opened every pad turned usable again
        // after the countdown's dark and flared at once (MOLOCH, BLOOD BATHS):
        // no unlock flare under the page.
        if(usable && !tp_pad_was[i] && !level_end_vista_on()) teleport_pad_flare_start(o,ms);
        tp_pad_was[i]=usable;
        // Usable: the level's value (the frame's pulse is added at the
        // draw, on the disc's clock); not usable: near dark.
        const int base=tp_pad_base[i];
        const int v=usable ? base : base/6;
        psx_mod_write_byte(o+0x1b,(uint8_t)std::clamp(v,0,255));
    }
    ++tp_pad_frames;
}
// Main loop, every game frame in play (0x8002e850 from 0x800265d4): the exit.
static void teleport_frame() {
    if(!teleport_modern() || psx_mod_read_half(0x800bcbb0)!=1) {tp_last_exit_state=0;if(tp_line_free)input_plant_feet(false);tp_line_wait=tp_line_free=false;return;}
    teleport_pads_frame();
    const uint8_t s=psx_mod_read_byte(tp_exit_state);
    auto start=[&](LevelEndKind kind) {
        level_end_start(kind);
        // D09C: a build-up through the slip, cut dead at the black.
        rumble_play(Rumble::slip,0,1,1,(float)(kind==LevelEndKind::Teleport ? tp_exit_hold_ms-tp_area_hold_ms : 0));
        int32_t hold=kind==LevelEndKind::Teleport ? tp_exit_hold_ms : tp_area_hold_ms;
        // Developer: DNTTK_EXIT_HOLD_MS sets the countdown (D36Q research).
        static const int32_t dev_hold=[]{const char* t=std::getenv("DNTTK_EXIT_HOLD_MS");return t?std::atoi(t):0;}();
        if(dev_hold>0) hold=dev_hold;
        const int32_t left=(int32_t)psx_mod_read_word(tp_exit_timer);
        if(left>hold) {psx_mod_write_word(tp_exit_timer,(uint32_t)hold);++tp_exit_cuts;}
    };
    if(s==7 && tp_last_exit_state!=7) {
        // An exit's countdown just started (5000 ms, or 2000 after a portal
        // beam). Every exit plays the time slip (D36Q); a teleporter exit,
        // read from the beam, flares first. If Duke is mid-line the level
        // stays live until he finishes; the statistics follow the slip.
        const LevelEndKind kind=level_end_classify();
        if(teleport_duke_talking()) {
            tp_line_wait=true;tp_line_kind=kind;tp_line_t0=tp_line_heard=std::chrono::steady_clock::now();++tp_line_waits;
            tp_line_audible=teleport_voice_audible();
            if(kind==LevelEndKind::Area && psx_mod_read_byte(player+0x15)==5) teleport_line_free(true);
        } else {tp_line_wait=false;start(kind);}
    } else if(s==7 && tp_line_wait) {
        const auto now=std::chrono::steady_clock::now();
        const int64_t ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-tp_line_t0).count();
        const uint64_t heard=teleport_voice_audible();
        if(heard!=tp_line_audible) {tp_line_audible=heard;tp_line_heard=now;}
        const int64_t quiet=std::chrono::duration_cast<std::chrono::milliseconds>(now-tp_line_heard).count();
        if(!teleport_duke_talking() || quiet>=tp_line_quiet_ms || ms>=tp_line_cap_ms) {tp_line_wait=false;tp_line_last_ms=ms;teleport_line_free(false);start(tp_line_kind);}
        else if(tp_line_free && psx_mod_read_byte(player+0x15)==5) psx_mod_write_byte(player+0x15,2);   // keep control
        else if((int32_t)psx_mod_read_word(tp_exit_timer)<2000) psx_mod_write_word(tp_exit_timer,2000);   // hold the countdown
    } else if(s!=7) {if(tp_line_free)input_plant_feet(false);tp_line_wait=false;tp_line_free=false;}
    // D20L: the level end over a vista holds the countdown near its end
    // (game_menu.cpp) until CONTINUE or SAVE GAME.
    if(s==7 && !tp_line_wait) {
        constexpr int32_t held_ms=200;
        const int32_t left=(int32_t)psx_mod_read_word(tp_exit_timer);
        if(vista_hold(left) && left<held_ms) psx_mod_write_word(tp_exit_timer,(uint32_t)held_ms);
    }
    tp_last_exit_state=s;
}
// pivot() (modern_controls.cpp): during a portal exit the game looks at its
// copy of Duke's pivot at the portal; first person stays on Duke.
static bool teleport_portal_look() {
    const uint8_t s=psx_mod_read_byte(tp_exit_state);
    return input_modernized() && (s==2 || s==7) && psx_mod_read_word(camera+0x4c)==tp_portal_pivot &&
        input_snapshot(Context::Gameplay).first_person;
}
static const char* teleport_debug_json() {
    static char text[480];
    std::snprintf(text,sizeof text,"{\"beams_out\":%llu,\"beams_in\":%llu,\"fast_out\":%llu,\"fast_in\":%llu,\"exit_cuts\":%llu,\"line_waits\":%llu,\"line_last_ms\":%lld,\"pad_frames\":%llu,\"pad_flares\":%llu,\"exit_state\":%u,\"exit_timer\":%d,\"hold\":%d,\"style\":%d,\"draws\":%u,\"drawn\":%d,\"flash\":%s}",
        (unsigned long long)tp_beams_out,(unsigned long long)tp_beams_in,(unsigned long long)tp_fast_out,(unsigned long long)tp_fast_in,
        (unsigned long long)tp_exit_cuts,(unsigned long long)tp_line_waits,(long long)tp_line_last_ms,(unsigned long long)tp_pad_frames,(unsigned long long)tp_pad_flares,psx_mod_read_byte(tp_exit_state),(int32_t)psx_mod_read_word(tp_exit_timer),
        teleport_pad_hold.load(),teleport_pad_style.load(),teleport_pad_draws.load(),teleport_pad_drawn_palette.load(),teleport_flash_json());
    return text;
}
// D36P console: "pad" (state), "pad look ours|original" (the disc's palettes),
// "pad spin <degrees a second>" (0 holds the disc still). Session only.
bool pad_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"pad") && std::strncmp(line,"pad ",4)) return false;
    close=false;
    const char* a=line[3]?line+4:"";
    char reply[160];
    if(!std::strcmp(a,"look ours")) teleport_pad_ours.store(true);
    else if(!std::strcmp(a,"look original")) teleport_pad_ours.store(false);
    else if(!std::strncmp(a,"spin ",5)) {
        char* end=nullptr;const double v=std::strtod(a+5,&end);
        if(!end || *end || !std::isfinite(v) || v<-720 || v>720) {say("Usage: pad spin <degrees a second, -720..720> (0 holds the disc still)");return true;}
        teleport_pad_spin.store((float)v);
    } else if(!std::strncmp(a,"hold ",5)) {
        const char* v=a+5;
        if(!std::strcmp(v,"off")) teleport_pad_hold.store(-1);
        else if(v[0]>='0' && v[0]<='3' && !v[1]) teleport_pad_hold.store(v[0]-'0');
        else {say("Usage: pad hold 0..3|off");return true;}
        close=true;
    } else if(!std::strncmp(a,"style ",6)) {
        int s=-1;for(int i=0;i<teleport_pad_styles;++i) if(!std::strcmp(a+6,teleport_pad_style_name[i])) s=i;
        if(s<0) {say("Usage: pad style frame|leak|halo|disc");return true;}
        teleport_pad_style.store(s);
        close=true;   // back to play, so the look shows at once
    } else if(*a) {say("Usage: pad | pad look ours|original | pad spin <degrees a second> | pad style frame|leak|halo|disc");return true;}
    std::snprintf(reply,sizeof reply,"Teleporter pads: %s disc palettes, style %s, spin %.0f degrees a second (session only)",
        teleport_pad_ours.load()?"our":"the original",teleport_pad_style_name[teleport_pad_style.load()],teleport_pad_spin.load());
    say(reply);return true;
}

