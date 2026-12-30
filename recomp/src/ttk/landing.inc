// D08Z3 modern landing (DNTTK_LANDING=modern, the Modernized default; the
// launcher passes original for Vanilla). documentation/136-d08z3-modern-landing.md.
//
// Original: the airborne handler lands through the selector 0x80054c04. It
// continues the gait (78/84/85/76, +0x228 bit 3) only after a directional or
// running flight (+0x23e 98/103/104/108) with a direction held at that very
// update, starts the next jump (96) with jump held, and otherwise plays the
// recovery 105. 105 (and the hard landing 106) run the landing-pose handler
// 0x80052fb8 from the ground dispatcher, which takes no input until the
// animation ends (105: about 37 fields at 60 Hz). A straight-up jump steered
// in the air, or a jump whose direction was let go before the touch-down,
// stands Duke still for about 0.6 s, in Vanilla too.
//
// Modern: 105 stays the landing pose while nothing is pressed. A held
// direction starts the walk or run from it at the ground dispatcher, in the
// same update, as the gait switch there does for 70/71 (frame 0, original
// handler, collision and stride); a jump press lets the next jump start.
// Takeoffs, flights, the landing choice and sound, fall damage, the hard
// landing 106 and water entries stay original.
//
// D49J: held fire with a weapon drawn (+0x3b8 2) also ends 105, in the
// stance 63 (the D51 wall bump's stop). 105's handler never reaches the fire
// code, so a held Flamethrower or Energy Weapon stream stopped for the whole
// pose (734 ms measured) on every settled landing; a bunny hop skips 105.
// The touchdown update itself would still end the stream: see
// landing_fire_keep below.
static bool landing_modern() {
    const char* v=ttk_live_env("DNTTK_LANDING");
    return !v || std::strcmp(v,"original");
}
static PSX_RL unsigned landing_recoveries,landing_fire_recoveries,landing_fire_kept;   // D49J: the last two
PSX_RL_COPY(landing_recoveries) PSX_RL_COPY(landing_fire_recoveries) PSX_RL_COPY(landing_fire_kept)
// Ground dispatcher 0x80048410 from the player update (ra 0x8004b634), before
// it runs this update's handler for +0x60.
static bool landing_recover(CPUState* cpu,uint32_t ra,const InputFrame& f) {
    if(cpu->gpr[4]!=player || ra!=0x8004b634 || !landing_modern() || psx_mod_read_half(player+0x60)!=105 ||
       psx_mod_read_byte(player+0x22c)!=0 || psx_mod_read_byte(player+0x22d)!=0)return false;
    const bool move=f.move_x || f.move_y;
    static const bool fire_off=[]{const char* v=std::getenv("DNTTK_LANDING_FIRE");return v && !std::strcmp(v,"off");}();
    const bool firing=!fire_off && f.held[fire] && !f.held[holster] && !f.held[interact] && psx_mod_read_byte(player+0x3b8)==2;
    if(!f.active || (!move && !input_jump_pending() && !firing) || f.held[crouch] || f.held[original_aim] ||
       (psx_mod_read_word(player)&0x20002) || (psx_mod_read_word(player+0x224)&0x202002c1) ||
       psx_mod_read_word(camera+0xa4)!=player || psx_mod_read_word(player+0x7d4)!=camera ||
       (shallow_land_water_early() && !grounded_water_modern()) || !player_identity_ready())return false;
    // A jump pressed on landing with no direction: the stance 63, where the
    // host's buffered press reaches the original standing jump (the buffer
    // only feeds the pad in a settled gait, and lapses within 105).
    const unsigned next=!move?63u:input_running()?76u:72u;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-landing recover time=%u -> %u move=%.2f,%.2f jump=%d fire=%d\n",
        (unsigned)psx_mod_read_half(player+0x6a),next,f.move_x,f.move_y,input_jump_pending()?1:0,firing?1:0);
    psx_mod_write_half(player+0x60,next);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    if(firing)++landing_fire_recoveries;
    ++landing_recoveries;
    return true;
}
// D49J: the stream tick 0x8003d524 (Flamethrower) keeps a stream at full
// charge (+0x224 0x800, +0x81c 100) only while the fire flag 0x400 is set,
// which the ready pose 23's handler sets each update fire is held; without
// it the tick runs the stream's end 0x8003d3bc (the loop voice +0x260
// stopped, sound 0x100e) and a new stream ignites later (0x100c, 0x100d).
// In the touchdown update the 23 handler does not set the flag, so every
// settled landing stopped the flame and its sound; with the pose ended at
// once (above) the flames came back on the next update with a fresh
// ignition, the sound cut in between. The tick has no entry hook in the
// generated code; the landing selector 0x80054c04 runs before it in the same
// update and requests the dry landing's thud 0x2007 (return 0x80054ce4) on
// every dry landing, before the landing pose is chosen. There, with fire
// held, a weapon drawn, the gun up in 23 and a stream running, the
// flag is set (fire is held): the stream and its sound run on through the
// landing, whatever pose follows. The Energy Weapon's beam routine
// 0x80058a7c has the same rule (its end 0x80058bd4: voice stopped, 0x1011;
// restart 0x100f, 0x1010), so any running stream (0x800) is kept. Water
// landings (0x3001) keep the original.
static void landing_fire_keep(CPUState* cpu) {
    static const bool fire_off=[]{const char* v=std::getenv("DNTTK_LANDING_FIRE");return v && !std::strcmp(v,"off");}();
    if(cpu->gpr[17]!=player || cpu->gpr[4]!=0x2007 || fire_off || !input_modernized() || !landing_modern() ||
       psx_mod_read_byte(player+0x22c)!=9 || psx_mod_read_byte(player+0x3b8)!=2 || psx_mod_read_half(player+0x74)!=23 ||
       !player_identity_ready())return;
    const auto& f=input_snapshot(Context::Gameplay);
    if(!f.active || !f.held[fire] || f.held[holster] || f.held[interact])return;
    const uint32_t flags=psx_mod_read_word(player+0x224);
    if((flags&0xc00)!=0x800)return;
    psx_mod_write_word(player+0x224,flags|0x400);
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-landing fire kept\n");
    ++landing_fire_kept;
}
// D08AK7: a landing no longer lowers a firing gun. The touch-down writes the
// pose 105 inside the animation runner, before the upper body's handlers of
// the same update. 105's entry in the clip table has bit 0x20000 (the gun does
// not fire), so a looping fire track that ended in just that update
// (0x8004f434 for the Gatling's 34) went to the lowering, and the whole raise
// followed: 15 updates without a round, by chance of where the track stood.
// In that one update a held fire loop stops short of its end; the next update
// has the stance or the gait again (above) and it loops as always. The table
// itself is never touched: the identity check guards it.
static PSX_RL bool landing_touch;   // the pose 105 is new in this update
PSX_RL_COPY(landing_touch)
static PSX_RL unsigned landing_loops_held;
PSX_RL_COPY(landing_loops_held)
static void landing_fire_begin() {landing_touch=psx_mod_read_half(player+0x60)!=105;}   // the runner's entry
// D08Z11 held jump (manual jump with modern landing): a directional or running
// flight that lands with a direction held continues through 78, the run
// continuation, which ignores the jump input until it ends (about 18 fields at
// 60 Hz), so Space held through the flight jumps again only after 0.3 s.
// EDuke32 jumps again as soon as Duke is down. At its end 78 (handler
// 0x80053500) continues into the run 76 or, with jump held, the running jump
// 103 itself. With jump held (or a press buffered) and a direction held, 78
// hands over to the run 76 (frame 0) in the update after the touch-down and
// the held jump counts as a press, so the original run handler launches its
// running jump at once instead of 0.3 s later. Taps, the touch-down update
// itself, the landing choice and sound stay original.
// D08Z15: shallow water owned by SWIMMING MODERN (D08AC, land gaits in
// grounded water) re-jumps the same; SWIMMING ORIGINAL keeps its wade.
static PSX_RL unsigned landing_rejumps;
PSX_RL_COPY(landing_rejumps)
static bool landing_rejump(CPUState* cpu,uint32_t ra,const InputFrame& f) {
    if(cpu->gpr[4]!=player || ra!=0x8004b634 || !landing_modern() || !manual_jump() ||
       psx_mod_read_half(player+0x60)!=78 ||
       psx_mod_read_byte(player+0x22c)!=0 || psx_mod_read_byte(player+0x22d)!=0)return false;
    if(!f.active || !(f.move_x || f.move_y) || !(f.held[jump] || input_jump_pending()) ||
       f.held[crouch] || f.held[original_aim] ||
       (psx_mod_read_word(player)&0x20002) || (psx_mod_read_word(player+0x224)&0x202002c1) ||
       psx_mod_read_word(camera+0xa4)!=player || psx_mod_read_word(player+0x7d4)!=camera ||
       (shallow_land_water_early() && !grounded_water_modern()) || !player_identity_ready())return false;
    const bool held=input_rejump_held();
    if(!held && !input_jump_pending())return false;
    const unsigned next=76;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-landing rejump time=%u -> %u held=%d\n",
        (unsigned)psx_mod_read_half(player+0x6a),next,held?1:0);
    psx_mod_write_half(player+0x60,next);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    ++landing_rejumps;
    return true;
}
// D08Z14 standing jumps stay put. The root-step routine 0x80052fb8 (collision
// 0x800788e0, then position += +0xfc/+0xfe/+0x100) runs for the takeoff
// crouch 96 (from 0x8005492c, ra 0x80054940) and the landing poses 105/106
// (from the ground dispatcher, ra 0x80049250). Their clips step Duke about
// 20 units back in 96 and 40 in 105 at the TIME TO KILL start, in Vanilla
// too, so jumping on the spot walks him backwards (about 60 units a jump).
// Duke 3D jumps and lands in place. Modern landing clears the horizontal step
// of those clips: 96 only with no direction held (a directional takeoff stays
// original), 105/106 always; the vertical step, collision and the poses stay.
// Cleared at the ground dispatcher 0x80048410 (ra 0x8004b634), which runs the
// 96/105/106 handlers after the track advance wrote this update's step (the
// routine itself has no entry hook in the generated code).
// The crouch 176 (down and, reversed, up; same routine from 0x80048bb0) steps
// him about 110 units back and returns all but about 13, so each crouch on the
// spot leaves him a little further back. Modern crouch clears its horizontal
// step on dry ground, as Duke 3D crouches in place (the deep-water 176 dip and
// the crouch walk 181-184 stay original).
// DNTTK_JUMP_STEADY=off restores the original steps for A/B.
static PSX_RL unsigned steady_steps;
PSX_RL_COPY(steady_steps)
static bool steady_off() {
    const char* v=std::getenv("DNTTK_JUMP_STEADY");
    return v && !std::strcmp(v,"off");
}
static void landing_steady(CPUState* cpu,uint32_t ra,const InputFrame& f) {
    if(cpu->gpr[4]!=player || ra!=0x8004b634 || steady_off() ||
       psx_mod_read_byte(player+0x22c)!=0 || !player_identity_ready())return;
    const unsigned a=psx_mod_read_half(player+0x60);
    if(a==176) {
        const char* c=ttk_live_env("DNTTK_CROUCH");
        if((c && !std::strcmp(c,"original")) || psx_mod_read_byte(player+0x22d)!=0 || in_water_early())return;
    } else if(!landing_modern() || (a==96 ? (f.move_x || f.move_y) : (a!=105 && a!=106)))return;
    if(!psx_mod_read_half(player+0xfc) && !psx_mod_read_half(player+0x100))return;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-landing steady anim=%u step=%d,%d\n",a,
        (int16_t)psx_mod_read_half(player+0xfc),(int16_t)psx_mod_read_half(player+0x100));
    psx_mod_write_half(player+0xfc,0);psx_mod_write_half(player+0x100,0);
    ++steady_steps;
}
// D08Z12 steroids keep their pace to the touch-down. Duke's time step +0xba
// comes from the lower-track update (0x8005a3e8): while a clip plays it is the
// clip's advance at the rate +0xb0, which the steroid timer raises from 0x1000
// to 0x1640 each update (0x800414c8); once the clip is held (track state
// +0x68 = 3) it is the plain global step [0x800d21fc], with no rate. A running
// jump 104 holds its last frame for the last 6-8 updates of the flight, so on
// steroids the ballistic update 0x8003ebf4 drops from about 147 units an
// update to the unboosted 98 before every landing (a third of the speed, and a
// slower descent): the bunny-hop chain averaged 64 units a field against the
// steroid run's 72, where without steroids hop and run are equal (50 / 50).
// Modern landing (Modernized) scales the held step by the rate in flight, as
// the clip phase already is, so a steroid flight is the same arc as a normal
// one, 1.39 times faster throughout. Without steroids, Vanilla, the jetpack
// (D08Q9 applies the gain itself) and DNTTK_STEROID_AIR=original: original.
// Read at the airborne handler's integration call (ra 0x80055934), before the
// other hooks at that entry, so the presolve and steering see the same step.
static PSX_RL unsigned steroid_air_steps;
PSX_RL_COPY(steroid_air_steps)
static bool steroid_air_original() {
    const char* v=std::getenv("DNTTK_STEROID_AIR");
    return v && !std::strcmp(v,"original");
}
static void steroid_air_time(CPUState* cpu,uint32_t ra) {
    if(cpu->gpr[4]!=player || ra!=0x80055934 || psx_mod_read_byte(player+0x22c)!=9 ||
       psx_mod_read_half(player+0x68)!=3 || !(steroid_flags()&2) || (int16_t)psx_mod_read_half(player+0x366)<=0)return;
    const unsigned rate=psx_mod_read_half(player+0xb0),step=psx_mod_read_half(0x800d21fc);
    if(rate<=0x1000 || rate>0x2000 || !step || step>64 || psx_mod_read_half(player+0xba)!=step ||
       !landing_modern() || steroid_air_original() || jetpack_flying_early() || !player_identity_ready())return;
    const unsigned scaled=(step*rate+0x800)>>12;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-landing steroid air anim=%u step=%u -> %u\n",
        (unsigned)psx_mod_read_half(player+0x60),step,scaled);
    psx_mod_write_half(player+0xba,(uint16_t)scaled);
    ++steroid_air_steps;
}
// The same gain as a speed factor for a flight this rule covers (D08AH2: the
// jetpack takes over a jump's speed), 1 for any other.
static double steroid_air_scale() {
    const unsigned rate=psx_mod_read_half(player+0xb0);
    return psx_mod_read_byte(player+0x22c)==9 && psx_mod_read_half(player+0x68)==3 && (steroid_flags()&2) &&
        (int16_t)psx_mod_read_half(player+0x366)>0 && rate>0x1000 && rate<=0x2000 && landing_modern() && !steroid_air_original() ? rate/4096.0 : 1.0;
}
static const char* unwedge_debug_json();   // flight_unwedge.inc
static const char* landing_debug_json() {
    static char buffer[384];
    std::snprintf(buffer,sizeof buffer,"{\"modern\":%s,\"recoveries\":%u,\"fire_recoveries\":%u,\"fire_kept\":%u,\"rejumps\":%u,\"steady\":%s,\"steady_steps\":%u,\"steroid_air_steps\":%u,\"unwedge\":%s}",landing_modern()?"true":"false",
        landing_recoveries,landing_fire_recoveries,landing_fire_kept,landing_rejumps,steady_off()?"false":"true",steady_steps,steroid_air_steps,unwedge_debug_json());
    return buffer;
}
