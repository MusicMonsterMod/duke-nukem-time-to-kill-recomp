// D08J6A: firing while climbing (note 377); D08J7A: and from ledge hangs (note 378);
// D08J6D: and under climbable ceilings. Included in the guarded controls
// adapter after shortcuts.inc. The original climb states already stop, draw,
// fire and stow: the climb dispatcher 0x80043eb8 refuses to move while the
// upper animation carries table flag 8 (a weapon pose), a weapon request or a
// Circle tap draws while attached, Cross fires real rounds and a second Circle
// tap stows. Modernized adds the controls: fire draws the sidearm, climbing
// input stows, shots follow the camera (weapon_aim.cpp).
//
// Uncharted/Tomb Raider rule: one hand stays on the climb, so only the
// one-handed sidearm (slot 4) comes out. Another selected weapon is swapped
// for it and given back once Duke holsters, or on the ground after letting go
// armed or pulling up armed, once the player has been off the trigger for
// 0.75 s (D08J7C).
static constexpr unsigned climb_sidearm=4;
static constexpr unsigned climb_no_swap=255;
static PSX_RL unsigned climb_swap_from=climb_no_swap;
PSX_RL_COPY(climb_swap_from)
// D08Z8: a host swap to the sidearm (D08J8 on a climb, D08Z8 on a jump grab)
// replaces the weapon at once, so its own fire end never runs: the Gatling's
// loop (0x1010, handle +0x260, spin flag +0x224 0x800) kept playing. The
// original's end (0x80058bd4): clear 0x800 and +0x81c, stop +0x260
// (0x8006af44), clear it, the spin-down 0x1011 at Duke (0x8006b270, 0x800).
// Done at the next player update with a CPU (sidearm_mantle_update).
static PSX_RL unsigned weapon_loop_stop_from;   // the weapon swapped out, 0 = none
PSX_RL_COPY(weapon_loop_stop_from)
static PSX_RL unsigned weapon_loop_stops;
PSX_RL_COPY(weapon_loop_stops)
static PSX_RL unsigned climb_fire_draws,climb_swaps,climb_restores,climb_ground_restores;
PSX_RL_COPY(climb_fire_draws) PSX_RL_COPY(climb_swaps) PSX_RL_COPY(climb_restores) PSX_RL_COPY(climb_ground_restores)
static PSX_RL unsigned climb_empty_notices; PSX_RL_COPY(climb_empty_notices)
static PSX_RL bool climb_empty_fire_held;
PSX_RL_COPY(climb_empty_fire_held)
// Ladder rungs 186-189, chain/pole 192-195, climbing wall 198-205: the
// clips the climb dispatcher runs for a settled attachment (mounts, catches
// and exits excluded).
static bool climb_clip(unsigned a) {return (a>=186 && a<=189) || (a>=192 && a<=195) || (a>=198 && a<=205);}
static bool attached_weapon_owner() {
    return input_modernized() && gameplay_context() &&
       !(psx_mod_read_word(player)&0x20002) && !(psx_mod_read_word(player+0x224)&0x20000000) &&
       psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera;
}
// D08J7A (note 378): the settled ledge hang (149, mode 6) gets the same
// lease. The original already draws there on Circle or the weapon request,
// fires with one hand on the lip and stows; armed, it refuses the shimmy,
// pull-up and drop (its moves wait for an upper body without a weapon pose).
bool hang_weapon_ready() {
    return attached_weapon_owner() && psx_mod_read_byte(player+0x22c)==6 && psx_mod_read_byte(player+0x22d)==6 &&
        psx_mod_read_half(player+0x60)==149 && identity();
}
// D08J6D: the ceiling monkey bars (mode 7 under a climbable object, D08J4).
// The original draws there on Circle, fires with one hand on the bar, stows,
// and lets go armed through Square; armed, it refuses the hand-over-hand
// travel (150/151). Crates (0xc0) are let go at once (D08X) and never get it.
static bool ceiling_attached() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return attached_weapon_owner() && psx_mod_read_byte(player+0x22c)==7 && psx_mod_read_byte(player+0x22d)==7 &&
        a>=149 && a<=151 && (object_type_flags(psx_mod_read_word(player+0x17c))&object_climbable)==0x80u && identity();
}
bool ceiling_weapon_ready() {return ceiling_attached() && psx_mod_read_half(player+0x60)==149;}
bool climb_weapon_ready() {
    if(!attached_weapon_owner())return false;
    if(psx_mod_read_byte(player+0x22c)==6)return hang_weapon_ready();
    if(psx_mod_read_byte(player+0x22c)==7)return ceiling_weapon_ready();
    return psx_mod_read_byte(player+0x22c)==3 && psx_mod_read_byte(player+0x22d)==3 &&
        climb_clip(psx_mod_read_half(player+0x60)) && psx_mod_read_word(player+0x17c) && identity();
}
// Holstered on a climb with a loaded sidearm: held fire stops the climb (the
// host sends no climb directions) and must never reach the climb handlers as
// unarmed Cross (Down + Cross steps off a ladder, D08U).
// On the ceiling also during a travel step: held fire ends it at the next
// hang (ceiling_hang.inc sends no Up), where the draw starts.
bool climb_fire_hold_ready() {
    return (climb_weapon_ready() || ceiling_attached()) && psx_mod_read_byte(player+0x3b8)==0 && usable_weapon(climb_sidearm);
}
// The draw starts at once, also inside a climb step: with no direction sent
// the step ends at its rest, where the flag-8 refusal holds Duke.
static bool climb_fire_draw_ready() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return climb_weapon_ready() && climb_fire_hold_ready() && !shimmy_between_faces() && psx_mod_read_half(player+0x74)==a &&
        !(psx_mod_read_word(player+0x224)&0x2cd);
}
// Armed on a climb in the weapon's settled idle, or the one-arm aim hold (8)
// that lingers after the last shot: climbing input may spend one Circle tap
// to stow (otherwise the same idle set as the E stow).
bool climb_stow_ready() {
    const unsigned upper=psx_mod_read_half(player+0x74);
    return climb_weapon_ready() && psx_mod_read_byte(player+0x3b8)==2 &&
        !(psx_mod_read_word(player+0x224)&4) &&
        (upper==5 || upper==8 || upper==20 || upper==29 || upper==35 || upper==39);
}
bool armed_pullup_shot_ready();
static bool trav_shot_ready();
static bool door_fire_owned();   // weapon_feel.inc (D08J9)
bool climb_shot_ready() {return (climb_weapon_ready() && psx_mod_read_byte(player+0x3b8)==2) || armed_pullup_shot_ready() || trav_shot_ready() || door_fire_owned();}
// The draw request and the swap's return while still attached: at the climb
// dispatcher entry (Duke from 0x8004b60c), and once per player update in a
// ledge hang or under a ceiling (hang_fire_update).
static void climb_fire_request() {
    if(!interaction_alive()) {climb_swap_from=climb_no_swap;return;}
    const auto& f=input_snapshot(Context::Gameplay);
    const uint32_t flags=psx_mod_read_word(player+0x224);
    // D08J7B: W held in a hang climbs on (the draw then waits for the ground).
    const bool climbing_on=psx_mod_read_byte(player+0x22c)==6 && f.held[move_forward];
    if(f.held[fire] && !f.held[holster] && !f.held[interact] && !climbing_on && climb_fire_draw_ready()) {
        const unsigned selected=psx_mod_read_byte(player+0x3ba);
        if(base_weapon(selected)!=climb_sidearm) {
            if(climb_swap_from==climb_no_swap)climb_swap_from=selected;
            ++climb_swaps;
        }
        psx_mod_write_byte(player+0x3ba,climb_sidearm);
        psx_mod_write_word(player+0x224,flags|4);++selections;++climb_fire_draws;
        climb_empty_fire_held=true;
        return;
    }
    // D08J6G: a new left click on a climb, holstered, with no usable sidearm
    // (empty or not owned) says why nothing happens instead of staying silent.
    if(f.held[fire] && !climb_empty_fire_held && !f.held[holster] && !f.held[interact] && !climbing_on &&
       climb_weapon_ready() && psx_mod_read_byte(player+0x3b8)==0 && !usable_weapon(climb_sidearm)) {
        const bool owned=psx_mod_read_half(player+0x2c4+4*climb_sidearm)&1;
        const char* text=owned?"DESERT EAGLE: EMPTY":"DESERT EAGLE: NOT FOUND";
        host_osd_push_centered(text,3000);++climb_empty_notices;
        std::fprintf(stderr,"[TTK climb fire] %s (mode %u)\n",text,unsigned(psx_mod_read_byte(player+0x22c)));
    }
    climb_empty_fire_held=f.held[fire];
    const unsigned a=psx_mod_read_half(player+0x60);
    if(climb_swap_from!=climb_no_swap && climb_weapon_ready() && psx_mod_read_byte(player+0x3b8)==0 &&
       !(flags&0x2cd) && psx_mod_read_half(player+0x74)==a) {
        psx_mod_write_byte(player+0x3ba,climb_swap_from);
        climb_swap_from=climb_no_swap;++climb_restores;
    }
}
static void climb_fire_dispatch(CPUState* cpu) {
    if(cpu->gpr[4]==player && cpu->gpr[31]==0x8004b60cu)climb_fire_request();
}
// D08J7A: S or Space in an armed ledge hang lets go with the weapon out, as
// Space does on ladders. For one player update the upper track takes the hang
// pose (the original then releases through Down, 108); at the next update the
// kept weapon block (+0x74, 0x14 bytes) comes back, in the fall or, if the
// original refused, still hanging. Same handoff as the D08Z2 mantles.
static uint32_t hang_drop_block[0x14/4];
static PSX_RL bool hang_drop_pending;
PSX_RL_COPY(hang_drop_pending)
static PSX_RL uint64_t hang_drop_loads;
PSX_RL_COPY(hang_drop_loads)
static PSX_RL unsigned hang_drop_handoffs,hang_drop_restores;
PSX_RL_COPY(hang_drop_handoffs) PSX_RL_COPY(hang_drop_restores)
bool hang_drop_armed_ready(bool drop) {
    const unsigned upper=psx_mod_read_half(player+0x74);
    return drop && hang_weapon_ready() && psx_mod_read_byte(player+0x3b8)==2 &&
        !(psx_mod_read_word(player+0x224)&0x2cd) &&
        (upper==5 || upper==8 || upper==20 || upper==29 || upper==35 || upper==39);
}
// D08J7C: W in a ledge hang with the sidearm out pulls up one-handed, firing
// or not: the same handoff starts the pull-up 140, and the gun arm (upper
// track, channel 1) keeps the sidearm's pose while the body and the off hand
// (channels 0, 2, 3) play the pull-up. Any sidearm pose but a draw or stow.
static bool sidearm_pose(unsigned upper) {
    return upper<280 && (psx_mod_read_word(0x800c2824+4*upper)&8) && upper!=6 && upper!=7;
}
// Input: original Up while W is held in a hang with the sidearm out. The
// original's pull-up check (0x8004728c) refuses a weapon pose, so Up does
// nothing until the handoff update gives it the hang pose.
bool hang_pullup_input_ready(bool pull) {
    return pull && hang_weapon_ready() && psx_mod_read_byte(player+0x3b8)==2 &&
        base_weapon(psx_mod_read_byte(player+0x3b9))==climb_sidearm;
}
static bool hang_pullup_armed_ready(bool pull) {
    return hang_pullup_input_ready(pull) && !(psx_mod_read_word(player+0x224)&0x2cd) &&
        sidearm_pose(psx_mod_read_half(player+0x74));
}
// The armed pull-up lasts from the handoff until the lower track leaves 140.
// Its first frame is kept at the restore update. The late phase is the knee
// on the lip to standing: pull-up frame 6 of 10 on (measured on the D35G
// alley platform: chest over the lip between frames 4 and 5, knee 5 and 6);
// revision 2 refused shots before it, revision 3 allows them throughout.
static constexpr unsigned armed_pullup_late=6;
static PSX_RL bool armed_pullup;
PSX_RL_COPY(armed_pullup)
static PSX_RL unsigned armed_pullup_first,armed_pullups,armed_pullup_restores;
PSX_RL_COPY(armed_pullup_first) PSX_RL_COPY(armed_pullups) PSX_RL_COPY(armed_pullup_restores)
// The one-handed pull-up pose (onehand_pullup.inc): its weight, 140 position
// (frames from the first, fractional) and writes, for the debug report.
static PSX_RL double onehand_weight,onehand_phase;
PSX_RL_COPY(onehand_weight) PSX_RL_COPY(onehand_phase)
// D08J7D: the first-person viewmodel's high ready (0 aimed, 1 raised beside
// the head), the clip's gun-arm weight as onehand_pullup_pose last wrote it.
static PSX_RL double onehand_view_raise;
PSX_RL_COPY(onehand_view_raise)
static PSX_RL bool onehand_owned;
PSX_RL_COPY(onehand_owned)
static PSX_RL unsigned onehand_writes;
PSX_RL_COPY(onehand_writes)
bool hang_pullup_handoff() {return hang_drop_pending && armed_pullup && hang_weapon_ready();}
static bool armed_pullup_active() {
    return armed_pullup && !hang_drop_pending && input_modernized() && psx_mod_read_half(player+0x60)==140 &&
        psx_mod_read_byte(player+0x22c)==8 && psx_mod_read_byte(player+0x3b8)==2 && player_identity_ready();
}
static bool armed_pullup_late_phase() {
    return (unsigned)(psx_mod_read_half(player+0x66)-armed_pullup_first)>=armed_pullup_late;
}
// D08J7C revision 3: with one hand on the lip Duke can shoot the whole way up
// (user: Duke never needs to stop shooting). Shots are view-aimed
// from the real muzzle; the aim's body-to-muzzle check keeps a muzzle behind
// the lip on Duke's side, so a shot into the ledge face hits it, over the lip
// or along the wall it goes. Only the handoff update stays masked (the hang's
// Cross must not reach the game while the original starts 140). The late
// phase now only times the pose's gun-arm handback (onehand_pullup.inc).
bool armed_pullup_shot_ready() {return armed_pullup_active() && attached_weapon_owner();}
bool armed_pullup_fire_masked() {return armed_pullup && hang_drop_pending;}
// The original aim's look-at (0x80097a44) takes the view direction while the
// armed pull-up fires, as presentation_ready() gives it on the ground, so the
// chest and pistol turn to the crosshair the shots go to (climbs and hangs
// otherwise keep the original direction). View aiming only.
// D08J8: the same for the other climbs over a lip (water exit, ladder, chain
// and wall tops), where the original fires from track 10 and its build turns
// the chest and pistol to this direction (user, slot 8 wall top).
static bool trav_fire_owned();
static bool trav_view_aim() {
    const char* mode=ttk_live_env("DNTTK_WEAPON_AIM");
    return ((trav_shot_ready() && !trav_fire_owned()) || door_fire_owned()) && independent_camera() && mode && !std::strcmp(mode,"view") &&
        !input_snapshot(Context::Gameplay).held[original_aim] && !(psx_mod_read_word(player+0x224)&0x80);
}
static bool armed_pullup_view_aim() {
    if(trav_view_aim())return true;
    const char* mode=ttk_live_env("DNTTK_WEAPON_AIM");
    return armed_pullup_shot_ready() && independent_camera() && mode && !std::strcmp(mode,"view") &&
        !input_snapshot(Context::Gameplay).held[original_aim] && !(psx_mod_read_word(player+0x224)&0x80);
}
static void hang_fire_update() {
    if(hang_drop_pending) {
        hang_drop_pending=false;
        const unsigned upper=psx_mod_read_half(player+0x74);
        if(psx_mod_savestate_loads()!=hang_drop_loads || !player_identity_ready() ||
           psx_mod_read_byte(player+0x3b8)!=2 || upper>=280 || (psx_mod_read_word(0x800c2824+4*upper)&8)) {
            armed_pullup=false;return;
        }
        for(unsigned i=0;i<std::size(hang_drop_block);++i)psx_mod_write_word(player+0x74+4*i,hang_drop_block[i]);
        if(!armed_pullup) {++hang_drop_restores;return;}
        ++armed_pullup_restores;
        // Refused (still hanging): no pull-up to track.
        if(psx_mod_read_half(player+0x60)!=140)armed_pullup=false;
        else armed_pullup_first=psx_mod_read_half(player+0x66);
        return;
    }
    if(armed_pullup && !armed_pullup_active())armed_pullup=false;
    if(ceiling_weapon_ready()) {climb_fire_request();return;}
    if(!hang_weapon_ready())return;
    climb_fire_request();
    const auto& f=input_snapshot(Context::Gameplay);
    // D08J8: in a hang a climb ended in armed, E still held from the grab pulls up too.
    const bool on=trav_hang_climbing();
    const bool pull=f.active && (f.held[move_forward] || (on && f.held[interact])) && !f.held[move_back] && !f.held[holster] &&
        (!f.held[interact] || on);
    const bool drop=f.active && !f.held[fire] && !f.held[holster] && !f.held[interact] && !f.held[move_forward] &&
        (f.held[jump] || f.held[move_back]);
    const bool pullup=hang_pullup_armed_ready(pull);
    if(!pullup && !hang_drop_armed_ready(drop))return;
    for(unsigned i=0;i<std::size(hang_drop_block);++i)hang_drop_block[i]=psx_mod_read_word(player+0x74+4*i);
    hang_drop_loads=psx_mod_savestate_loads();hang_drop_pending=true;
    psx_mod_write_half(player+0x74,149);
    psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
    armed_pullup=pullup;
    if(pullup)++armed_pullups; else ++hang_drop_handoffs;
}
// Ground weapon selection (select_weapon): Duke let go with the sidearm out.
// Once settled, the original request switches back to the swapped weapon; a
// holstered Duke just gets its selection back.
// D08J7C: one rule for the armed pull-up, the D08J7A armed drop and the
// D08J6A armed let-go: Duke keeps the sidearm while the player keeps shooting;
// the swapped weapon comes back after sidearm_return_ms off the trigger (real
// time, the same at every frame rate), so taps never start the swap between
// them. The player's own weapon choice cancels it (climb_swap_cancel).
// D66E: the weapon comes back the moment the trigger is let go (was 750 ms
// off the trigger): the sidearm only ever fills in while Duke climbs.
static constexpr double sidearm_return_ms=0;
// D66E: a sidearm return in flight (the request written above): once the
// sidearm's drop has ended (empty hands), the weapon's own draw starts at once
// (sidearm_return_draw) instead of after the original's empty-hands wait.
static PSX_RL unsigned sidearm_return_target=255;
PSX_RL_COPY(sidearm_return_target)
static PSX_RL double sidearm_return_since;
PSX_RL_COPY(sidearm_return_since)
static PSX_RL unsigned sidearm_return_direct;
PSX_RL_COPY(sidearm_return_direct)
// Each weapon's draw track (upper 6/13/21/22/30/36/40...), learned from the
// original's own draws; seeded with the measured Desert Eagle, Shotgun and Gatling.
static PSX_RL uint16_t weapon_draw_track[16]={0,0,0,0,6,21,0,30,0,0,0,0,0,0,0,0};
PSX_RL_COPY(weapon_draw_track)
static PSX_RL unsigned draw_learn_eq=255;
PSX_RL_COPY(draw_learn_eq)
static void weapon_draw_learn() {
    const unsigned eq=psx_mod_read_byte(player+0x3b8),upper=psx_mod_read_half(player+0x74);
    const unsigned w=base_weapon(psx_mod_read_byte(player+0x3b9));
    if(draw_learn_eq==0 && eq==2 && psx_mod_read_half(player+0x7e)!=1 && w<16 &&
       (upper==6 || upper==13 || upper==21 || upper==22 || upper==30 || upper==36 || upper==40))
        weapon_draw_track[w]=(uint16_t)upper;
    draw_learn_eq=eq;
}
static void weapon_feel_draw_press();   // weapon_feel.inc
static void sidearm_return_draw() {
    if(sidearm_return_target==255) return;
    const unsigned w=base_weapon(sidearm_return_target);
    if(input_clock_ms()-sidearm_return_since>2000 || w>=16) {sidearm_return_target=255;return;}
    const unsigned eq=psx_mod_read_byte(player+0x3b8),upper=psx_mod_read_half(player+0x74);
    if(eq==2 && base_weapon(psx_mod_read_byte(player+0x3b9))==w) {sidearm_return_target=255;return;}   // already drawn
    if(eq!=0 || (upper!=0 && upper!=1) || !weapon_draw_track[w] || !usable_weapon(w) ||
       psx_mod_read_byte(player+0x22c)!=0 || psx_mod_read_byte(player+0x3ba)!=sidearm_return_target) return;
    // The D08J8 draw: the weapon in hand, its draw track from the start.
    psx_mod_write_byte(player+0x3b9,sidearm_return_target);
    psx_mod_write_byte(player+0x3b8,2);
    psx_mod_write_half(player+0x74,weapon_draw_track[w]);psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
    psx_mod_write_word(player+0x224,psx_mod_read_word(player+0x224)&~4u);
    sidearm_return_target=255;++sidearm_return_direct;++selections;
    weapon_feel_draw_press();
}
static bool trav_clip_any(unsigned a) {return (a>=134 && a<=142) || a==149 || a==190 || a==196 || a==206;}
static PSX_RL double sidearm_fire_ms;
PSX_RL_COPY(sidearm_fire_ms)
static PSX_RL unsigned sidearm_return_waits,sidearm_return_cancels;
PSX_RL_COPY(sidearm_return_waits) PSX_RL_COPY(sidearm_return_cancels)
static void climb_swap_cancel() {
    if(climb_swap_from==climb_no_swap)return;
    climb_swap_from=climb_no_swap;++sidearm_return_cancels;
}
// OPTIONS > SIDEARM RETURN: AUTO (the default since D66E) runs the timer
// above; NEVER keeps the sidearm on the ground (the swap is forgotten; on a
// climb a holster still gives the selection back).
static bool sidearm_return_auto() {
    const char* v=ttk_live_env("DNTTK_SIDEARM_RETURN");
    return !(v && !std::strcmp(v,"never"));
}
// D66E: Duke is on the ground and out of any climb. The movement lease
// (movement_ready) opens only once Duke moves after a climb (the previous
// mode stays 8), so standing still the weapon never came back; the original
// weapon request is served here (as the D08J7B queue's).
static bool sidearm_ground_settled() {
    if(!player_identity_ready() || !gameplay_context())return false;
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    return mode==0 && !trav_clip_any(a);
}
static void climb_fire_ground_restore(const InputFrame& f,unsigned equipment,uint32_t flags) {
    if(climb_swap_from==climb_no_swap)return;
    if(!interaction_alive()) {climb_swap_from=climb_no_swap;return;}
    if(!sidearm_return_auto() && movement_ready()) {climb_swap_cancel();return;}
    const bool settled=movement_ready() || sidearm_ground_settled();
    const double now=input_clock_ms();
    if(f.held[fire])sidearm_fire_ms=now;
    if(!settled || f.held[fire] || f.held[original_aim] || (flags&0x2cd))return;
    const unsigned from=climb_swap_from;
    if(equipment==0) {
        psx_mod_write_byte(player+0x3ba,from);
        climb_swap_from=climb_no_swap;++climb_restores;return;
    }
    const unsigned upper=psx_mod_read_half(player+0x74);
    if(equipment!=2 || base_weapon(psx_mod_read_byte(player+0x3b9))!=climb_sidearm) {climb_swap_from=climb_no_swap;return;}
    // D66E: from the idle pose or straight out of a shot (the sidearm's fire
    // tracks: 8-11 on a climb, 14-16 on the ground, whose hold after the last
    // shot ran about 0.5 s): the drop starts wherever the gun is (D63).
    if(!(upper==5 || upper==20 || upper==29 || upper==35 || upper==39 || (upper>=8 && upper<=11) || (upper>=14 && upper<=16)))return;
    if(base_weapon(from)>14) {climb_swap_from=climb_no_swap;return;}
    if(now-sidearm_fire_ms<sidearm_return_ms) {++sidearm_return_waits;return;}
    // D08J7A: the original can report a weapon unusable for a moment (seen
    // landing on the dumpster after an armed hang drop); wait for it. A
    // holster or another selection ends the wait above.
    if(!usable_weapon(base_weapon(from)))return;
    climb_swap_from=climb_no_swap;
    // D66E: the switch starts the moment the trigger is let go: the sidearm
    // drops away (D63) and the weapon rises, the empty hands between them
    // skipped (sidearm_return_draw). Out of a shot or the aim hold the
    // original would first finish its fire track (about 0.1 s) and then hold
    // the gun from the aim (track 13, about 0.25 s): the sidearm is put on
    // its idle pose first, whose holster (6) starts at once and ends within
    // the drop. Developer DNTTK_SIDEARM_DIRECT=1: no put-away, the weapon's
    // own draw at once.
    static const bool direct=[]{const char* t=std::getenv("DNTTK_SIDEARM_DIRECT");return t && t[0]=='1';}();
    if(!direct && ((upper>=8 && upper<=11) || (upper>=14 && upper<=16))) {
        psx_mod_write_half(player+0x74,5);psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
    }
    const unsigned fw=base_weapon(from);
    if(direct && fw<16 && weapon_draw_track[fw] && psx_mod_read_byte(player+0x22c)==0) {
        weapon_loop_stop_from=psx_mod_read_byte(player+0x3b9);
        psx_mod_write_byte(player+0x3ba,from);psx_mod_write_byte(player+0x3b9,from);
        psx_mod_write_half(player+0x74,weapon_draw_track[fw]);psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
        psx_mod_write_word(player+0x224,flags&~4u);
        ++selections;++climb_ground_restores;++sidearm_return_direct;
        weapon_feel_draw_press();
        return;
    }
    psx_mod_write_byte(player+0x3ba,from);
    psx_mod_write_word(player+0x224,flags|4);++selections;++climb_ground_restores;
    sidearm_return_target=from;sidearm_return_since=input_clock_ms();
}
static const char* climb_fire_debug_json() {
    static char buffer[512];
    std::snprintf(buffer,sizeof buffer,"{\"ready\":%s,\"hang\":%s,\"ceiling\":%s,\"hold\":%s,\"stow\":%s,\"shot\":%s,\"swap_from\":%d,\"draws\":%u,\"swaps\":%u,\"restores\":%u,\"ground_restores\":%u,\"hang_drops\":%u,\"hang_drop_restores\":%u,\"armed_pullup\":%s,\"armed_pullup_late\":%s,\"armed_pullups\":%u,\"armed_pullup_restores\":%u,\"return_waits\":%u,\"return_cancels\":%u,\"onehand_weight\":%.3f,\"onehand_phase\":%.3f,\"onehand_writes\":%u,\"empty_notices\":%u}",
        climb_weapon_ready()?"true":"false",hang_weapon_ready()?"true":"false",ceiling_weapon_ready()?"true":"false",climb_fire_hold_ready()?"true":"false",climb_stow_ready()?"true":"false",
        climb_shot_ready()?"true":"false",climb_swap_from==climb_no_swap?-1:(int)climb_swap_from,
        climb_fire_draws,climb_swaps,climb_restores,climb_ground_restores,hang_drop_handoffs,hang_drop_restores,
        armed_pullup?"true":"false",armed_pullup_shot_ready()?"true":"false",armed_pullups,armed_pullup_restores,sidearm_return_waits,sidearm_return_cancels,onehand_weight,onehand_phase,onehand_writes,climb_empty_notices);
    return buffer;
}
// D08J7B (note 378 part B): fire never interrupts a climb over a lip. Fire
// held or clicked during the climb up the face (139), the pull-up (140), a
// height mantle (134..138) or a hang Duke is climbing on from (149 with W
// held) queues the weapon he had before the E stow; the original weapon
// request then draws it on the first ground frame, at the D08J6A 2x rate.
// The request waits for the pull-up: the original serves it at once in a
// ledge hang, which would stop a platform climb in its brief hang. Modernized also plays the pull-up 140 1.6x faster (1.74 s ->
// about 1.09 s): only the runner's time, so its events, root motion and end
// position stay the original's.
static constexpr unsigned pullup_scale_num=8,pullup_scale_den=5;
static PSX_RL bool mantle_draw_queued,mantle_draw_boost,pullup_boosted[4];
PSX_RL_COPY(mantle_draw_queued) PSX_RL_COPY(mantle_draw_boost) PSX_RL_COPY(pullup_boosted)
static PSX_RL unsigned mantle_draw_weapon,mantle_draw_updates;
PSX_RL_COPY(mantle_draw_weapon) PSX_RL_COPY(mantle_draw_updates)
static PSX_RL unsigned mantle_draw_queues,mantle_draw_requests,mantle_draw_drops,pullup_boosts,mantle_restore_queues;
PSX_RL_COPY(mantle_draw_queues) PSX_RL_COPY(mantle_draw_requests) PSX_RL_COPY(mantle_draw_drops)
PSX_RL_COPY(pullup_boosts) PSX_RL_COPY(mantle_restore_queues)
static bool mantle_clip(unsigned a) {return a>=134 && a<=140;}
// Duke climbing on: a mantle clip, or the hang between the two climbs of a
// platform route while W is held (the original pulls up from it).
static bool mantle_climbing(const InputFrame& f) {
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    return (mantle_clip(a) && (mode==8 || mode==0)) || (a==149 && mode==6 && f.held[move_forward]);
}
// D08J8 (batch): shoot through traversal. Fire held while Duke climbs over a
// lip draws the sidearm at once, inside the climb, one hand on the climb as on
// ladders (D08J6A swap and SIDEARM RETURN): the mantles 134-139, the pull-up
// 140, the water exit 142 and the ladder, chain and climbing-wall tops 190,
// 196, 206 (all mode 8; the D08Y step-up mantles 134-138 also in mode 0).
// Measured (user UI slots 10, 12, 7): the climb runs on to its end with the
// gun out and Duke lands armed. Before, fire there was dropped (142, 190, 196,
// 206) or queued for the landing (D08J7B: 134-140), 1.6-1.7 s with no shot.
// The original fires by itself from 140/142/190/196/206 once armed; the
// mantles 134-139 carry upper-table bit 0x2000, for which the fire request
// (0x80058120) is refused every update, so weapon_feel.inc drives their fire
// track (trav_fire_drive). In the pull-up the D08J7C one-handed pose applies.
static bool trav_clip(unsigned a) {return (a>=134 && a<=140) || a==142 || a==190 || a==196 || a==206;}
static void sidearm_lower_update();   // ledge_reach.inc
static bool trav_weapon_ready() {
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    return attached_weapon_owner() && trav_clip(a) && (mode==8 || (mode==0 && a<=138)) && identity();
}
static bool trav_shot_ready() {
    return trav_weapon_ready() && psx_mod_read_byte(player+0x3b8)==2 && base_weapon(psx_mod_read_byte(player+0x3b9))==climb_sidearm;
}
static PSX_RL bool trav_drawn;   // this climb's sidearm draw, until the clip ends
PSX_RL_COPY(trav_drawn)
// The climb up the face (139) ended armed in a ledge hang: the original's
// 139 -> 140 chain refuses a weapon pose, so a W+E route (the alley dumpster)
// stops there. W or E still held from the climb pulls up one-handed (D08J7C).
static PSX_RL bool trav_hang;
PSX_RL_COPY(trav_hang)
bool trav_hang_climbing() {return trav_hang && hang_weapon_ready();}
static PSX_RL unsigned trav_draws,trav_swaps,trav_pullups;
PSX_RL_COPY(trav_draws) PSX_RL_COPY(trav_swaps) PSX_RL_COPY(trav_pullups)
static void weapon_feel_draw_press();   // weapon_feel.inc
static void trav_aim_flag_set();       // weapon_feel.inc
static void trav_aim_flag_clear();
static bool trav_fire_owned();
// E may still be held from the grab (W+E climbs out of water): it has no
// meaning inside these clips, so it does not hold the draw back.
static bool trav_draw_ready(const InputFrame& f) {
    return f.active && f.held[fire] && !f.held[holster] && trav_weapon_ready() &&
        psx_mod_read_byte(player+0x3b8)==0 && !(psx_mod_read_word(player+0x224)&0x2cd) && usable_weapon(climb_sidearm);
}
// D66E: E put a two-handed weapon away for this climb: the sidearm comes out
// at once inside it, fire or not, so Duke climbs armed (one hand on the
// climb) and the weapon he had comes back the moment he is up (SIDEARM
// RETURN: AUTO, climb_fire_ground_restore). NEVER keeps the old stow.
static PSX_RL unsigned trav_auto_draws;
PSX_RL_COPY(trav_auto_draws)
static bool trav_auto_ready(const InputFrame& f) {
    if(!f.active || f.held[holster] || !sidearm_return_auto() || !input_restore_owned() || !trav_weapon_ready()) return false;
    if(psx_mod_read_byte(player+0x3b8)!=0 || (psx_mod_read_word(player+0x224)&0x2cd) || !usable_weapon(climb_sidearm)) return false;
    const unsigned w=base_weapon(psx_mod_read_byte(player+0x3ba));
    return w>=1 && w<=14 && w!=climb_sidearm;
}
// Once per player update, before the D08J7B queue (which it replaces when
// the sidearm can come out; without sidearm ammo the queue still serves).
static void trav_fire_update(const InputFrame& f) {
    if(!trav_weapon_ready()) {
        if(trav_drawn && hang_weapon_ready())trav_hang=true;
        else if(!hang_weapon_ready())trav_hang=false;
        trav_drawn=false;return;
    }
    trav_hang=false;
    const bool auto_draw=!trav_draw_ready(f) && trav_auto_ready(f);
    if(trav_draw_ready(f) || auto_draw) {
        if(auto_draw) {input_restore_served();++trav_auto_draws;}
        const unsigned selected=psx_mod_read_byte(player+0x3ba);
        if(base_weapon(selected)!=climb_sidearm && climb_swap_from==climb_no_swap) {climb_swap_from=selected;++trav_swaps;}
        if(base_weapon(psx_mod_read_byte(player+0x3b9))!=climb_sidearm)weapon_loop_stop_from=psx_mod_read_byte(player+0x3b9);
        mantle_draw_queued=false;
        psx_mod_write_byte(player+0x3ba,climb_sidearm);psx_mod_write_byte(player+0x3b9,climb_sidearm);
        psx_mod_write_byte(player+0x3b8,2);
        psx_mod_write_half(player+0x74,6);psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
        trav_drawn=true;++trav_draws;++selections;
        weapon_feel_draw_press();
    }
    // Armed in the pull-up after this climb's draw (a direct 139 -> 140
    // mantle, or a draw inside 140): the D08J7C one-handed pull-up.
    if(trav_drawn && !armed_pullup && psx_mod_read_half(player+0x60)==140 && trav_shot_ready()) {
        const int clip=int16_t(psx_mod_read_half(0x800c2d64+8*140));
        if(clip>=0 && clip<2048) {
            armed_pullup=true;armed_pullup_first=psx_mod_read_half(0x800d8328+4*clip);++trav_pullups;
        }
    }
}
static bool trav_draw_masked() {
    if(!input_modernized() || !trav_weapon_ready() || psx_mod_read_byte(player+0x3b8)==2)return false;
    const auto& f=input_snapshot(Context::Gameplay);
    return f.held[fire] && usable_weapon(climb_sidearm);
}
bool mantle_fire_cross_masked() {return input_modernized() && (((mantle_draw_queued || mantle_draw_boost) && psx_mod_read_byte(player+0x3b8)!=2) || trav_draw_masked() || trav_fire_owned());}
static void mantle_fire_update() {
    for(bool& b:pullup_boosted)b=false;
    if(!interaction_alive() || !gameplay_context()) {mantle_draw_queued=mantle_draw_boost=trav_drawn=false;return;}
    const auto& f=input_snapshot(Context::Gameplay);
    sidearm_lower_update();   // D08AK9
    trav_fire_update(f);
    const unsigned equipment=psx_mod_read_byte(player+0x3b8),upper=psx_mod_read_half(player+0x74);
    const uint32_t flags=psx_mod_read_word(player+0x224);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    // D66E: the weapon-selection hook (select_weapon) runs only on some player
    // updates: standing still after a climb it never came, so the sidearm's
    // return waited for Duke to move. Settled on the ground outside the lease,
    // the return runs here, every update (select_weapon keeps the lease case).
    if(climb_swap_from!=climb_no_swap && f.active && !movement_ready() && sidearm_ground_settled())
        climb_fire_ground_restore(f,equipment,flags);
    weapon_draw_learn();
    sidearm_return_draw();
    if(mantle_draw_boost && ((equipment==2 && (upper==5 || upper==20 || upper==29 || upper==35 || upper==39)) ||
       (mode==0 && ++mantle_draw_updates>360)))mantle_draw_boost=false;
    if(!f.active)return;
    const bool climbing=mantle_climbing(f);
    // D66E: a weapon E stowed for this climb queues the same way without fire,
    // so it comes back at the climb's end instead of after the landing's
    // movement lease, settle and Circle tap (standing still, it never came).
    const bool restore=input_restore_owned();
    if(!mantle_draw_queued && climbing && (f.held[fire] || restore) && !f.held[holster] && equipment==0 && !(flags&4) &&
       player_identity_ready()) {
        const unsigned w=climb_swap_from!=climb_no_swap?climb_swap_from:psx_mod_read_byte(player+0x3ba);
        if(base_weapon(w)>=1 && base_weapon(w)<=14 && usable_weapon(base_weapon(w))) {
            mantle_draw_queued=true;mantle_draw_weapon=w;++mantle_draw_queues;
            if(!f.held[fire])++mantle_restore_queues;
        }
    }
    // In the pull-up (no hang follows it) the original keeps the request
    // and serves it on the first ground frame, before the upper track blends
    // out of the mantle; a height mantle (134..138) is served on the ground.
    const bool pullup=psx_mod_read_half(player+0x60)==140 && mode==8;
    if(!mantle_draw_queued || (climbing && !pullup))return;
    // A holster, a weapon of its own or anything but the ground ends it.
    if(f.held[holster] || equipment!=0 || (flags&4) || (mode!=0 && !pullup) || !player_identity_ready()) {
        mantle_draw_queued=false;++mantle_draw_drops;return;
    }
    if((flags&0x2cd) || upper>=280)return;
    climb_swap_from=climb_no_swap;mantle_draw_queued=false;
    psx_mod_write_byte(player+0x3ba,mantle_draw_weapon);
    psx_mod_write_word(player+0x224,flags|4);++selections;++mantle_draw_requests;
    mantle_draw_boost=true;mantle_draw_updates=0;
    if(restore)input_restore_served();
}
// Animation runner 0x80059db0, once per player update and channel: the legs
// from the player update (ra 0x8005a3d4, delta at sp+0x10 of that frame, a3 0)
// and, when they play the pull-up too, channels 1-3 (right arm, left arm,
// chest/head: ra 0x8005a5a8, 0x8005a75c, 0x8005a7bc; sp+0x12/0x14/0x16, a3 1-3).
// D36H10: every channel's time is scaled. Channels 2 and 3 run their own
// clock and are then put on channel 1's frames by offset (0x8005a11c); left at
// the original rate they kept a stale previous frame whenever channel 1 crossed
// into the next one first, so the chest and left arm jumped up to two frames
// back and forth on every frame of 140: the body rocked about 200 units in
// 66 ms, seen in first person as vibrating arms (water exit, UI slot 12).
// DNTTK_PULLUP_SYNC=off scales only channels 0 and 1, as D08J7B (developer A/B).
static void pullup_advance(CPUState* cpu,uint32_t ra) {
    if(!input_modernized() || psx_mod_read_half(player+0x60)!=140 || psx_mod_read_byte(player+0x22c)!=8 ||
       cpu->gpr[5]!=player || !player_identity_ready())return;
    static const bool sync_off=[]{const char* t=std::getenv("DNTTK_PULLUP_SYNC");return t && !std::strcmp(t,"off");}();
    static constexpr uint32_t returns[4]={0x8005a3d4,0x8005a5a8,0x8005a75c,0x8005a7bc};
    const unsigned ch=cpu->gpr[7];
    if(ch>3 || (sync_off && ch>1) || pullup_boosted[ch] || ra!=returns[ch] || cpu->gpr[4]!=player+0x60+0x14*ch ||
       cpu->gpr[6]!=weapon_update_sp-0x30+2*ch || psx_mod_read_half(player+0x60+0x14*ch)!=140)return;
    const int delta=(int16_t)psx_mod_read_half(cpu->gpr[6]);
    if(delta<=0 || delta>4096)return;
    psx_mod_write_half(cpu->gpr[6],(delta*pullup_scale_num+pullup_scale_den/2)/pullup_scale_den);
    pullup_boosted[ch]=true;
    if(ch==0)++pullup_boosts;
}
static const char* door_use_debug_json();   // door_use.inc
static const char* wall_press_debug_json();   // wall_press.inc (D71)
static const char* trav_drive_debug_json();  // weapon_feel.inc
static const char* mantle_fire_debug_json() {
    static char buffer[1024];
    std::snprintf(buffer,sizeof buffer,"{\"queued\":%s,\"weapon\":%u,\"boost\":%s,\"queues\":%u,\"requests\":%u,\"drops\":%u,\"restore_queues\":%u,\"pullup_boosts\":%u,\"trav\":{\"ready\":%s,\"shot\":%s,\"drawn\":%s,\"draws\":%u,\"swaps\":%u,\"pullups\":%u,\"drive\":%s},\"door\":%s,\"wall_press\":%s}",
        mantle_draw_queued?"true":"false",mantle_draw_weapon,mantle_draw_boost?"true":"false",
        mantle_draw_queues,mantle_draw_requests,mantle_draw_drops,mantle_restore_queues,pullup_boosts,
        trav_weapon_ready()?"true":"false",trav_shot_ready()?"true":"false",trav_drawn?"true":"false",trav_draws,trav_swaps,trav_pullups,
        trav_drive_debug_json(),door_use_debug_json(),wall_press_debug_json());
    return buffer;
}
