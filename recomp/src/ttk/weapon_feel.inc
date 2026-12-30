// D10H4 WEAPON FEEL (Modernized, DNTTK_WEAPON_FEEL): RETRO (the default)
// gives the guns with a Duke Nukem 3D analog a close simulation of EDuke32's
// press response (named RETRO, not EDuke32, until it matches: user,
// 2026-11-05); MODERN keeps the original timing. Both parts serve one press's first shot:
//  - Latch: the press reaches the game for at least two player updates. The
//    game samples the pad once per update (about 30 Hz), so a click shorter
//    than that can fall between two samples; the original's own fire request
//    (+0x224 0x100) then holds it until the fire track's shot test.
//  - Earlier shot: until that press's round leaves (0x8003c500 from the gun
//    call, weapon_aim.cpp), the raise runs 4x and the fire track 2x. Desert
//    Eagle 15 / 16, Combat Shotgun 24 / 25, Gatling and Freezer 33 / 34, RPG
//    37 (no raise). Measured from rest at 180 Hz the original takes about
//    200 / 350 / 285 / 190 ms; EDuke32 58 / 123 / 88 / 108 (note 389).
// D10H6 held fire: the original repeats whenever the looping fire track
// passes its fire-event keyframe (flag 8), at about 11 units per update, so
// the Desert Eagle's 70-unit loop fired after 6 or 7 updates (200 / 233 ms)
// in an uneven pattern. EDuke32 fires every 5 tics. The upper delta is the
// game clock (0x800d21fc: 10 per two-field update, 15 per three-field one,
// 300 per second) times Duke's animation rate (+0xb0). While fire is held
// after a shot, the fire track is now placed on the game clock instead: at
// the share of its loop that the time since the shot is of EDuke32's period,
// reaching the fire event exactly when the period is up (overshoot carries
// to the next shot). Desert Eagle 5 tics (6/s), Gatling 3 (10/s), Freezer 4
// (7.5/s); an EDuke32 tic is 10 clock units. Running or swimming, the Desert Eagle's
// fire track is 10 (weapon_feel_fire_on), paced the same way; D08J8: on climbs,
// hangs and monkey bars it is 11 (the same keys), and the shot states of
// climbs and traversal join the pacing (they ran 200-233 ms, user UI slot 7).
// The shotgun (pump) and RPG already repeat faster than Duke 3D: native.
// D10H10: the Buffalo Rifle and the Crossbow have no Duke 3D analog, but they
// use the shotgun's raise and fire tracks (24 / 25) and fired about 350 ms
// after the press beside its 50: they get the same press response. Their rate
// stays the original's: see weapon_feel_cycled.
// Ammo, damage, spread, the Flamethrower, the Energy Weapon and throws stay
// original.
static std::atomic<uint64_t> feel_press_serial{0}, feel_press_seen{0}, feel_updates{0}, feel_latch_until{0};
static PSX_RL uint64_t feel_presses, feel_latches, feel_boosted_shots, feel_shots, feel_boost_updates, feel_expired;
PSX_RL_COPY(feel_presses) PSX_RL_COPY(feel_latches) PSX_RL_COPY(feel_boosted_shots) PSX_RL_COPY(feel_shots)
PSX_RL_COPY(feel_boost_updates) PSX_RL_COPY(feel_expired)
static PSX_RL bool feel_pending;          // a latched press whose round has not left yet
PSX_RL_COPY(feel_pending)
static PSX_RL unsigned feel_pending_updates;
PSX_RL_COPY(feel_pending_updates)
static PSX_RL uint64_t feel_last_shot=0;  // player update of the last gun call
PSX_RL_COPY(feel_last_shot)
static PSX_RL unsigned feel_last_weapon;
PSX_RL_COPY(feel_last_weapon)
static PSX_RL uint64_t feel_cadence_updates;
PSX_RL_COPY(feel_cadence_updates)
static PSX_RL unsigned feel_last_gap;     // updates between the last two shots
PSX_RL_COPY(feel_last_gap)
static PSX_RL bool feel_paced;            // the last cadence update reached its shot
PSX_RL_COPY(feel_paced)
static PSX_RL int feel_clock;             // game clock since the last held shot
PSX_RL_COPY(feel_clock)
static PSX_RL int feel_last_clock;        // clock units between the last two paced shots
PSX_RL_COPY(feel_last_clock)
static PSX_RL int feel_step;              // the clock of the last paced update
PSX_RL_COPY(feel_step)
static bool weapon_feel_retro() {
    const char* v=ttk_live_env("DNTTK_WEAPON_FEEL");
    return input_modernized() && (!v || std::strcmp(v,"modern"));
}
static double weapon_feel_factor(const char* name,double fallback) {
    const char* v=ttk_live_env(name);char* end=nullptr;
    const double x=v?std::strtod(v,&end):fallback;
    return v && end!=v && std::isfinite(x) ? std::clamp(x,1.0,8.0) : fallback;
}
// Upper fire track and raise of the armed weapon (+0x3b9); 0 when it has no
// Duke 3D analog.
static void weapon_feel_tracks(unsigned weapon,unsigned& raise,unsigned& fire) {
    raise=fire=0;
    switch(weapon) {
    case 4: raise=15;fire=16;break;                  // Desert Eagle: pistol
    case 5: raise=24;fire=25;break;                  // Combat Shotgun: shotgun
    case 6: raise=24;fire=25;break;                  // Buffalo Rifle (D10H10)
    case 3: raise=24;fire=25;break;                  // Crossbow (D10H10)
    case 7: case 28: case 11: raise=33;fire=34;break; // Gatling: chaingun; Freezer: freezethrower
    case 8: case 29: fire=37;break;                  // RPG
    }
}
// The fire track playing on the upper body (+0x74), or 0. Running (forward,
// back or sideways) or swimming, the Desert Eagle fires from track 10 instead of 16: keys
// 57 (0, 20), 58 (8, 20), 59 (1, 30), the same 70-unit loop with its fire
// event on the second key. D08J8: the one-arm fire of climbs, hangs and
// traversal is 11 (keys 53-55, the same durations and event), raised by 9.
static unsigned weapon_feel_fire_on(unsigned weapon,unsigned upper) {
    unsigned raise,fire;weapon_feel_tracks(weapon,raise,fire);
    return upper==fire || (weapon==4 && (upper==10 || upper==11)) ? upper : 0;
}
// D10H6: EDuke32's repeat in game updates (30 per second, its tics).
static unsigned weapon_feel_repeat(unsigned weapon) {
    switch(weapon) {
    case 4: return 5;                 // pistol: 6 per second
    case 7: case 28: return 3;        // chaingun: 10 per second
    case 11: return 4;                // freezethrower: 7.5 per second
    }
    return 0;
}
// The looping upper animation's keys, as the upper advancer 0x80059db0 reads
// them (variant 1): animation 0x800c2d64, key range 0x800d8328, keys
// *0x800d8324 (flags, duration; the key table lives above main RAM, at
// 0x80faf380 in the player build). The track's active key is +6 with +2 left.
struct FeelLoop {int first=0,count=0,event=-1,total=0;int duration[16]={};};
static bool weapon_feel_keys(unsigned anim,FeelLoop& loop) {
    const int index=(int16_t)psx_mod_read_half(0x800c2d64+anim*8+2);
    if(index<0 || index>=4096)return false;
    loop.first=(int16_t)psx_mod_read_half(0x800d8328+4*index);loop.count=(int16_t)psx_mod_read_half(0x800d8328+4*index+2);
    const uint32_t keys=psx_mod_read_word(0x800d8324);
    if(loop.first<0 || loop.count<1 || loop.count>16 || keys<0x80010000u || keys>0x80fffff0u || (keys&3))return false;
    int events=0;loop.total=0;
    for(int i=0;i<loop.count;++i) {
        const uint32_t key=keys+8*(uint32_t)(loop.first+i);
        if(key>0x80fffff8u)return false;
        const int duration=(int16_t)psx_mod_read_half(key+2);
        if(duration<1 || duration>1000)return false;
        loop.duration[i]=duration;loop.total+=duration;
        if(psx_mod_read_half(key)&8) {loop.event=i;++events;}
    }
    return events<=1;
}
static bool weapon_feel_loop(unsigned anim,FeelLoop& loop) {
    return weapon_feel_keys(anim,loop) && loop.event>=0;   // one fire event per loop
}
// Units the playing upper track has left up to the end of key `last` (its
// last key when -1), or -1 when it is past it.
static int weapon_feel_rest(const FeelLoop& loop,int last=-1) {
    const int active=(int16_t)psx_mod_read_half(player+0x7a)-loop.first,left=(int16_t)psx_mod_read_half(player+0x76);
    if(last<0)last=loop.count-1;
    if(active<0 || active>last || left<0 || left>loop.duration[active])return -1;
    int units=left;
    for(int i=active+1;i<=last;++i)units+=loop.duration[i];
    return units;
}
// Units from a fire track's start to the end of its fire key.
static int weapon_feel_to_event(const FeelLoop& loop) {
    int units=0;
    for(int i=0;i<=loop.event;++i)units+=loop.duration[i];
    return units;
}
// Units the track has run since the loop's fire event (0..total), or -1.
static int weapon_feel_since_event(const FeelLoop& loop) {
    const int active=(int16_t)psx_mod_read_half(player+0x7a)-loop.first,left=(int16_t)psx_mod_read_half(player+0x76);
    if(active<0 || active>=loop.count || left<0 || left>loop.duration[active])return -1;
    int units=loop.duration[active]-left;
    for(int i=(loop.event+1)%loop.count;i!=active;i=(i+1)%loop.count)units+=loop.duration[i];
    return active==loop.event && left==0 ? loop.total : units;
}
// D10H10: units a lowering (a raise played backwards) has left, or -1.
static int weapon_feel_lower_rest(const FeelLoop& raise) {
    const int active=(int16_t)psx_mod_read_half(player+0x7a)-raise.first,left=(int16_t)psx_mod_read_half(player+0x76);
    if(active<0 || active>=raise.count || left<0 || left>raise.duration[active])return -1;
    int units=left;
    for(int i=0;i<active;++i)units+=raise.duration[i];
    return units;
}
// D10H10: the track a weapon works its action on after each shot, for the
// weapons whose clicks must not outrun held fire (0: no such limit).
static unsigned weapon_feel_action(unsigned weapon) {
    switch(weapon) {
    case 6: return 27;                // Buffalo Rifle: 290 units
    case 3: return 28;                // Crossbow: 240 units
    }
    return 0;
}
static PSX_RL int feel_cycle;             // the original's upper units since the last shot
static PSX_RL uint64_t feel_cycle_update; // the update counted last
PSX_RL_COPY(feel_cycle) PSX_RL_COPY(feel_cycle_update)
// Held fire repeats after the rest of the fire track, the action and the fire
// key (the rifle: 350 units, about 31 updates). A press is only brought
// forward once the original's own clock has run that long since the shot, so
// quick clicking never beats holding fire.
static bool weapon_feel_cycled(unsigned weapon,unsigned fire) {
    const unsigned action=weapon_feel_action(weapon);
    FeelLoop shot,work;
    return !action || feel_last_weapon!=weapon || !weapon_feel_keys(fire,shot) || !weapon_feel_keys(action,work) || feel_cycle>=shot.total+work.total;
}
static bool weapon_feel_armed() {
    if(!weapon_feel_retro() || !player_identity_ready() || psx_mod_read_byte(player+0x3b8)!=2)return false;
    unsigned raise,fire;weapon_feel_tracks(psx_mod_read_byte(player+0x3b9),raise,fire);
    return fire!=0;
}
// D10H9: the stream weapons, Flamethrower (9, upgraded 27) and Energy Weapon
// (10), fire from the ready pose 23 on every update fire is held there
// (23 handler 0x8004f184 sets +0x224 0x400; per-update tick 0x8003d6b4). From
// rest the original sees the press, waits an update, plays the raise 24 (80
// units, about 265 ms) and fires only if fire is still held at its end, so
// 60-150 ms clicks fired nothing; a release lowers at once (24 backwards)
// and a new press waited for the whole lowering and raise (410-600 ms); the
// Flamethrower then ramps +0x81c 0..100 over three more updates
// (0x8003d2d0, nothing drawn) before its first fireball. RETRO:
//  - Latch: a press holds the fire pad until the stream has started (+0x224
//    0x800, the Energy Weapon's beam sound or the Flamethrower at full) and
//    one update more, so every click fires (at most 30 updates).
//  - Raise: until then the raise runs out on its first update and carries
//    into 23, where the original starts the stream; a lowering in progress
//    runs 4x.
//  - Ready: the original's own hold timer +0x23a keeps 23 up while it is set
//    (0x80058284 counts it down by the clock). It is 0 while streaming, so a
//    release lowered at once; the original then sets it to 100 (about
//    333 ms), too late. It is kept at 1 s (300 clock units,
//    DNTTK_WEAPON_FEEL_READY) while fire is held in 23 and raised to that
//    again after the original's write, so a press within a second of letting
//    go fires on the next update.
//  - Ignition: +0x81c is precharged to 68 as the raise runs out (or raised to
//    68 after a ramp's first step), so the first ramp step reaches full: the
//    first fireball two updates after the raise instead of four. The ignition
//    sounds still play; no ammo is spent in the ramp.
// Ammo, damage, the beam's lock and reach and fireball flight stay original.
static std::atomic<bool> feel_stream_hold{false};
static PSX_RL bool feel_stream_pending;
PSX_RL_COPY(feel_stream_pending)
static PSX_RL unsigned feel_stream_updates,feel_stream_after;
PSX_RL_COPY(feel_stream_updates) PSX_RL_COPY(feel_stream_after)
static PSX_RL bool feel_raise_forward;      // the direction track 24 plays (key order)
PSX_RL_COPY(feel_raise_forward)
static PSX_RL bool feel_raise_turned;       // a lowering was run out: the next 24 is the raise
PSX_RL_COPY(feel_raise_turned)
static PSX_RL bool feel_ready_pending;      // fire was held in 23; refresh the hold when the stream ends
PSX_RL_COPY(feel_ready_pending)
static PSX_RL unsigned feel_raise_prev_upper,feel_raise_prev_key;
PSX_RL_COPY(feel_raise_prev_upper) PSX_RL_COPY(feel_raise_prev_key)
static PSX_RL uint64_t feel_stream_presses,feel_stream_started,feel_stream_expired,feel_ready_holds,feel_ramp_cuts,feel_stream_raises;
PSX_RL_COPY(feel_stream_presses) PSX_RL_COPY(feel_stream_started) PSX_RL_COPY(feel_stream_expired)
PSX_RL_COPY(feel_ready_holds) PSX_RL_COPY(feel_ramp_cuts) PSX_RL_COPY(feel_stream_raises)
static bool weapon_feel_stream_weapon(unsigned weapon) {return weapon==9 || weapon==27 || weapon==10;}
static bool weapon_feel_stream_armed() {
    return weapon_feel_retro() && player_identity_ready() && psx_mod_read_byte(player+0x3b8)==2 && weapon_feel_stream_weapon(psx_mod_read_byte(player+0x3b9));
}
static int weapon_feel_env_int(const char* name,int fallback,int low,int high) {
    const char* v=ttk_live_env(name);char* end=nullptr;
    const long x=v?std::strtol(v,&end,10):fallback;
    return v && end!=v ? (int)std::clamp<long>(x,low,high) : fallback;
}
// Player update: the D10H9 latch's end, the ready hold and the ignition cut.
static void weapon_feel_stream_update(bool fire_held) {
    if(feel_stream_pending) {
        if(!weapon_feel_stream_armed() || ++feel_stream_updates>30) {feel_stream_pending=false;++feel_stream_expired;}
        else if(psx_mod_read_word(player+0x224)&0x800) {
            if(++feel_stream_after>=2) {feel_stream_pending=false;++feel_stream_started;}
        }
        if(!feel_stream_pending)feel_stream_hold.store(false);
    }
    // Track 24 is the raise forward and the lowering backwards: entered on
    // its first key it is the raise, on its last the lowering; then key order.
    const unsigned upper=psx_mod_read_half(player+0x74),key=psx_mod_read_half(player+0x7a);
    if(upper==24) {
        FeelLoop raise;
        if(feel_raise_turned)feel_raise_forward=true;
        else if(feel_raise_prev_upper!=24 && weapon_feel_keys(24,raise))feel_raise_forward=(int)key!=raise.first+raise.count-1;
        else if(feel_raise_prev_upper==24 && key!=feel_raise_prev_key)feel_raise_forward=key>feel_raise_prev_key;
    }
    feel_raise_turned=false;feel_raise_prev_upper=upper;feel_raise_prev_key=key;
    if(!weapon_feel_stream_armed())return;
    const int ready=weapon_feel_env_int("DNTTK_WEAPON_FEEL_READY",300,0,3000);
    const uint32_t flags=psx_mod_read_word(player+0x224);
    // The original sets +0x23a to 100 (about 333 ms) once as the stream
    // ends; raise it to the ready time on the first update after that.
    if(upper!=23)feel_ready_pending=false;
    else if(fire_held) {
        // Set while streaming, so the 23 handler's first update without fire
        // stays up instead of lowering.
        feel_ready_pending=ready>0;
        if(ready>0 && (int16_t)psx_mod_read_half(player+0x23a)<ready)psx_mod_write_half(player+0x23a,(uint16_t)ready);
    } else if(feel_ready_pending && !(flags&0x800)) {
        feel_ready_pending=false;
        if((int16_t)psx_mod_read_half(player+0x23a)<ready) {psx_mod_write_half(player+0x23a,(uint16_t)ready);++feel_ready_holds;}
    }
    const unsigned weapon=psx_mod_read_byte(player+0x3b9);
    const int charge=(int)psx_mod_read_word(player+0x81c);
    if((weapon==9 || weapon==27) && !(flags&0x800) && charge>0 && charge<68 && fire_held &&
       weapon_feel_env_int("DNTTK_WEAPON_FEEL_IGNITION",1,0,1)) {
        psx_mod_write_word(player+0x81c,68);++feel_ramp_cuts;
    }
}
// Input thread: a fire press edge in captured Modernized gameplay.
void weapon_feel_press() {if(weapon_feel_retro())feel_press_serial.fetch_add(1);}
// D08J8: a sidearm drawn by held fire inside a climb (climb_fire.inc) gets
// the press's first-shot boost, as if fire had been pressed with it up.
static void weapon_feel_draw_press() {
    if(!weapon_feel_retro())return;
    feel_pending=true;feel_pending_updates=0;++feel_latches;
}
// Input thread: hold the fire pad while a press is unseen by the game or latched.
bool weapon_feel_latched_fire() {
    const uint64_t serial=feel_press_serial.load();
    return weapon_feel_retro() && (serial!=feel_press_seen.load() || feel_updates.load()<feel_latch_until.load() || feel_stream_hold.load());
}
// Gun call 0x8003c500 for the player (weapon_aim.cpp), in any aim mode.
void weapon_feel_shot() {
    ++feel_shots;
    if(feel_pending) {feel_pending=false;++feel_boosted_shots;}
    const uint64_t now=feel_updates.load();
    feel_last_gap=(unsigned)std::min<uint64_t>(now-feel_last_shot,999);
    feel_last_shot=now;feel_last_weapon=psx_mod_read_byte(player+0x3b9);feel_cycle=0;
    // A paced shot keeps the overshoot of the update that crossed the period,
    // so the average rate holds; lateness from a slow update is not owed
    // (no catch-up burst). Any other shot starts the clock afresh.
    const int period=10*(int)weapon_feel_repeat(feel_last_weapon);
    feel_last_clock=feel_paced ? feel_clock : 0;
    const int over=feel_clock-period;
    feel_clock=feel_paced && period && over>=0 && over<feel_step ? over : 0;
    feel_paced=false;
    static const bool trace=[]{const char* v=std::getenv("DNTTK_AIM_TRACE");return v && !std::strcmp(v,"1");}();
    if(trace)std::fprintf(stderr,"ttk-feel-shot weapon=%u gap=%u clock=%d upper=%u\n",feel_last_weapon,feel_last_gap,feel_last_clock,psx_mod_read_half(player+0x74));
}
// D10H6 fire CPU: a shot can only fall on a game update, and at CPU SPEED 150
// the game slips to three-field (50 ms) updates under fire, so held gaps ran
// 148-199 ms (note 391). While fire is held on a RETRO weapon, and for three
// updates after, the runtime overclock (psx_cycles.c) runs at
// DNTTK_WEAPON_FEEL_CPU (200 by default; never below the player's CPU SPEED;
// run.py --fire-cpu off passes 100). Walking, running and swimming cover the
// same distance at either speed (measured; note 391).
extern "C" PSX_RL uint32_t g_psx_overclock_q16;
static PSX_RL uint64_t feel_cpu_until, feel_cpu_updates;
PSX_RL_COPY(feel_cpu_until) PSX_RL_COPY(feel_cpu_updates)
static PSX_RL bool feel_cpu_on;
PSX_RL_COPY(feel_cpu_on)
static void weapon_feel_cpu(uint64_t updates,bool fire_held) {
    static const uint32_t base=g_psx_overclock_q16;   // the player's CPU SPEED
    if(fire_held && weapon_feel_armed() && !weapon_feel_action(psx_mod_read_byte(player+0x3b9)))feel_cpu_until=updates+3;   // D10H10: not for an original rate
    feel_cpu_on=updates<feel_cpu_until;
    const char* v=ttk_live_env("DNTTK_WEAPON_FEEL_CPU");
    const long percent=std::clamp(v?std::strtol(v,nullptr,10):200L,100L,400L);
    g_psx_overclock_q16=feel_cpu_on ? std::min(base,(uint32_t)(6553600ull/(uint64_t)percent)) : base;
    if(feel_cpu_on)++feel_cpu_updates;
}
// D10H6 wall bump: a run into a wall plays the stumble 94/95 (about 20
// fields; 0x800537f4..0x800538d8), whose upper pose drops the gun (tracks 9,
// 5, then the raise 15) so no shot leaves for about 500 ms. EDuke32 just
// stops. With a RETRO gun up, the bump stores the original's own stop
// instead (idle 63, as 0x800537ec..0x800539dc does); its thud (this call,
// 0x8006b270 from 0x800538c4), rumble and noise stay. Landings keep 94/95.
// D51: any drawn weapon (+0x3b8 2), not only the paced guns: held Energy
// Weapon and Flamethrower streams stopped for about 630 ms at the stumble.
static uint64_t feel_bumps_stopped;
static void weapon_feel_bump(CPUState* cpu) {
    if(cpu->gpr[18]!=player+0x60 || !weapon_feel_retro() || !player_identity_ready() ||
       psx_mod_read_byte(player+0x3b8)!=2)return;
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(animation!=94 && animation!=95)return;
    psx_mod_write_half(player+0x60,63);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    ++feel_bumps_stopped;
}
// Authenticated player update (0x8005a210).
static void weapon_feel_update(bool fire_held) {
    const uint64_t updates=feel_updates.fetch_add(1)+1;
    weapon_feel_cpu(updates,fire_held);
    // D10H9 lab: one line per player update (diagnostic, never set by run.py).
    static const bool trace=[]{const char* v=std::getenv("DNTTK_FEEL_TRACE");return v && !std::strcmp(v,"1");}();
    if(trace && player_identity_ready())
        std::fprintf(stderr,"ttk-feel-upd n=%llu held=%d armed=%u weapon=%u lower=%u upper=%u key=%u left=%d end=%u hold=%d charge=%d flags=%08x clock=%u\n",
            (unsigned long long)updates,(int)fire_held,psx_mod_read_byte(player+0x3b8),psx_mod_read_byte(player+0x3b9),
            psx_mod_read_half(player+0x60),psx_mod_read_half(player+0x74),psx_mod_read_half(player+0x7a),(int16_t)psx_mod_read_half(player+0x76),
            psx_mod_read_half(player+0x78),(int16_t)psx_mod_read_half(player+0x23a),(int)psx_mod_read_word(player+0x81c),
            psx_mod_read_word(player+0x224),psx_mod_read_word(0x800d21fc));
    const uint64_t serial=feel_press_serial.load();
    if(serial!=feel_press_seen.load()) {
        feel_press_seen.store(serial);++feel_presses;
        if(weapon_feel_armed()) {
            feel_latch_until.store(updates+2);++feel_latches;
            feel_pending=true;feel_pending_updates=0;
        } else if(weapon_feel_stream_armed()) { // D10H9
            feel_stream_hold.store(true);feel_stream_pending=true;feel_stream_updates=feel_stream_after=0;
            ++feel_stream_presses;++feel_latches;
            // Gun already up (the ready hold): precharge the ramp as the raise
            // does, so this update's ramp step reaches full.
            const unsigned weapon=psx_mod_read_byte(player+0x3b9);
            if(psx_mod_read_half(player+0x74)==23 && (weapon==9 || weapon==27) && !psx_mod_read_word(player+0x81c) &&
               !(psx_mod_read_word(player+0x224)&0x800) && weapon_feel_env_int("DNTTK_WEAPON_FEEL_IGNITION",1,0,1))
                {psx_mod_write_word(player+0x81c,68);++feel_ramp_cuts;}
        }
    }
    weapon_feel_stream_update(fire_held || feel_stream_hold.load());
    // A press the original refuses (pump, reload, a hit reaction, a switch)
    // stops waiting after about a second of game updates.
    if(feel_pending && (!weapon_feel_armed() || ++feel_pending_updates>30)) {feel_pending=false;++feel_expired;}
}
// Upper track (0x80059db0 from 0x8005a5a8): this update's delta (unchanged when none).
static int weapon_feel_delta(unsigned upper,int delta,bool fire_held) {
    // The caller (0x8005a588) calls again with what a finished key left over:
    // only the first call of an update brings new units.
    if(const uint64_t now=feel_updates.load();feel_cycle_update!=now) {feel_cycle_update=now;feel_cycle=std::min(feel_cycle+delta,100000);}
    if(feel_stream_pending && upper==24 && weapon_feel_stream_armed() &&
       (movement_ready() || airborne_shot_ready() || jetpack_input_ready() || swim_weapon_ready())) {
        // D10H9: the raise runs out and carries into 23; a lowering runs
        // out so the original's next update starts the raise.
        FeelLoop raise;
        const int scaled=(int)std::lround(delta*weapon_feel_factor("DNTTK_WEAPON_FEEL_RAISE",4));
        if(!weapon_feel_keys(24,raise))return scaled;
        int rest=-1;
        if(feel_raise_forward)rest=weapon_feel_rest(raise);
        else {
            rest=weapon_feel_lower_rest(raise);
            if(rest>=0)feel_raise_turned=true;
        }
        if(rest<0)return scaled;
        ++feel_stream_raises;
        // The Flamethrower's ramp starts in the 23 handler's update, after
        // this call: precharged, its first step reaches full.
        const unsigned weapon=psx_mod_read_byte(player+0x3b9);
        if(feel_raise_forward && (weapon==9 || weapon==27) && !psx_mod_read_word(player+0x81c) &&
           !(psx_mod_read_word(player+0x224)&0x800) && weapon_feel_env_int("DNTTK_WEAPON_FEEL_IGNITION",1,0,1))
            {psx_mod_write_word(player+0x81c,68);++feel_ramp_cuts;}
        return std::max(scaled,rest+1);
    }
    if(!weapon_feel_armed())return delta;
    if(!(movement_ready() || airborne_shot_ready() || jetpack_input_ready() || swim_weapon_ready() || climb_shot_ready()))return delta;
    const unsigned weapon=psx_mod_read_byte(player+0x3b9);
    unsigned raise,fire;weapon_feel_tracks(weapon,raise,fire);
    if(feel_pending) {
        if(!weapon_feel_cycled(weapon,fire))return delta;   // D10H10
        // D10H10: a press while the gun is being lowered runs the lowering
        // out, so the raise starts on the next update. A click the action
        // swallowed is not wanted any more: that lowering keeps its pace.
        if(weapon_feel_action(weapon) && upper==raise && !feel_raise_forward) {
            FeelLoop lower;
            if(!(fire_held || weapon_feel_latched_fire()) || !weapon_feel_keys(upper,lower))return delta;
            const int rest=weapon_feel_lower_rest(lower);
            if(rest<0)return delta;
            feel_raise_turned=true;
            return std::max(delta,rest+1);
        }
        // The advancer carries into the next track in the same call, so the
        // first update on the raise runs it out and on through the fire key:
        // the round leaves on the update after the game saw the press, as
        // EDuke32's does on the tic after. The Desert Eagle's fire track may
        // be 16 or, running, 10: the later fire key of the two. D08J8: its
        // one-arm raise 9 (climbs, water exit) leads to 10 or 11.
        FeelLoop track,shot;
        const bool one_arm=weapon==4 && upper==9;
        if(raise && (upper==raise || one_arm)) {
            const int scaled=(int)std::lround(delta*weapon_feel_factor("DNTTK_WEAPON_FEEL_RAISE",4));
            if(!weapon_feel_keys(upper,track) || !weapon_feel_loop(one_arm?11:fire,shot))return scaled;
            int to_event=weapon_feel_to_event(shot);
            if(weapon==4 && weapon_feel_loop(10,shot))to_event=std::max(to_event,weapon_feel_to_event(shot));
            const int rest=weapon_feel_rest(track);
            if(rest>=0 && weapon_feel_action(weapon))return rest+to_event+1;   // D10H10: no overshoot into the action
            return rest<0 ? scaled : std::max(scaled,rest+to_event+1);
        }
        if(weapon_feel_fire_on(weapon,upper)) {
            const int scaled=(int)std::lround(delta*weapon_feel_factor("DNTTK_WEAPON_FEEL_FIRE",2));
            if(!weapon_feel_loop(upper,shot))return scaled;
            const int rest=weapon_feel_rest(shot,shot.event);
            if(weapon_feel_action(weapon))return rest<0 ? delta : rest+1;   // D10H10
            return rest<0 ? scaled : std::max(scaled,rest+1);
        }
        return delta;
    }
    // D10H6: held fire after a shot of this weapon, on the game clock.
    const int period=10*(int)weapon_feel_repeat(weapon);
    const int clock=(int)psx_mod_read_word(0x800d21fc);
    const uint64_t since=feel_updates.load()-feel_last_shot;
    if(!period || !fire_held || weapon!=feel_last_weapon || since<1 || since>8 || clock<1 || clock>60)
        {feel_paced=false;return delta;}
    // The Freezer leaves its fire loop for one update of the gun-up pose (32)
    // after each shot; that time counts too.
    if(upper==32 && fire==34) {feel_clock+=clock;feel_paced=false;return delta;}
    if(!weapon_feel_fire_on(weapon,upper)) {feel_paced=false;return delta;}
    FeelLoop loop;
    if(!weapon_feel_loop(upper,loop))return delta;
    const int at=weapon_feel_since_event(loop);
    if(at<0)return delta;
    feel_clock+=clock;feel_step=clock;++feel_cadence_updates;
    feel_paced=feel_clock>=period;
    int target=feel_paced ? loop.total : loop.total*feel_clock/period;
    // The Freezer's loop ends after the key that follows the shot; finish that
    // key at once so the gun-up update and the restart fit in its 4 tics.
    const int after=loop.total-loop.duration[loop.event];
    if(fire==34 && weapon==11 && at<after)target=std::max(target,after);
    return std::max(0,target-at);
}

// D08AK7 (landing.inc): the touch-down's update, a looping fire track, fire held.
static int landing_fire_loop(unsigned upper,int delta,const InputFrame& f) {
    if(!landing_touch || psx_mod_read_half(player+0x60)!=105 || !landing_modern() || !f.active || !f.held[fire] || f.held[holster] ||
       f.held[interact] || f.held[crouch] || f.held[original_aim] || psx_mod_read_byte(player+0x3b8)!=2 || !player_identity_ready())return delta;
    const unsigned weapon=psx_mod_read_byte(player+0x3b9);
    FeelLoop loop;
    if(!weapon_feel_repeat(weapon) || !weapon_feel_fire_on(weapon,upper) || !weapon_feel_loop(upper,loop))return delta;
    const int rest=weapon_feel_rest(loop);
    if(rest<1 || delta<rest)return delta;
    ++landing_loops_held;
    return rest-1;
}

// D08J8D: the mantles 134-139 (lower table bit 0x2000) refuse the fire
// request every update, so the original never raises or aims a fire track
// there; their shot still comes from the track's fire key. With the sidearm
// out the host owns the fire there: the game's Cross is masked
// (mantle_fire_cross_masked), and while fire is held the one-arm fire track
// 11 (the climbs' own; climb_aim.inc turns its arm to the view, user: third
// person pointed the gun along Duke's heading, slot 10 crates) is put on the
// gun arm. It loops by itself without the request (measured), and
// weapon_feel_delta paces it as on climbs (RETRO 6/s; MODERN keeps its
// 70-unit loop, about 210 ms). The runner starts a newly written track on its
// next call (a rewrite of the playing track does nothing). Not during a draw,
// stow or reload (12, 17, the shotgun pump 26), so the original's reload
// still runs. The other climbs over a lip fire by themselves (track 10); their
// aim takes the view (trav_view_aim).
// D08J9: doors no longer come here; through an armed door use the weapon
// fires by itself (door_use.inc), and door_fire_owned only admits the shot
// rules (pacing, first-shot boost, view-aimed rounds) as on the ground.
static PSX_RL bool trav_driving;
PSX_RL_COPY(trav_driving)
static PSX_RL unsigned trav_drive_starts;
PSX_RL_COPY(trav_drive_starts)
static bool door_fire_owned() {return armed_door_use();}
static bool trav_fire_owned() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return input_modernized() && trav_shot_ready() && a<280 && (psx_mod_read_word(0x800c2824+4*a)&0x2000);
}
static unsigned trav_fire_track() {return 11;}
static void trav_fire_drive(unsigned upper,bool held) {
    if(!held || !trav_fire_owned() || upper==6 || upper==7 || upper==3 || upper==0 || upper==1 ||
       upper==12 || upper==13 || upper==17 || upper==26 || (upper>=21 && upper<=23) || upper==30 || upper==31 || upper==36 || upper==40) {trav_driving=false;return;}
    trav_driving=true;
    const unsigned track=trav_fire_track();
    if(upper==track)return;
    psx_mod_write_half(player+0x74,track);psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
    ++trav_drive_starts;
}
// The aim build (one-arm aim of poses 8/11, which climb_aim.inc turns to the
// view) runs only with the fire request +0x224 0x100, which these
// clips refuse each update. While the track is driven it is set for the model
// build (0x800411b8, climb_aim_begin) and taken back at the next player
// update, before the game reads it.
static PSX_RL bool trav_aim_flag;
PSX_RL_COPY(trav_aim_flag)
static PSX_RL unsigned trav_aim_builds;
PSX_RL_COPY(trav_aim_builds)
static void trav_aim_flag_set() {
    const uint32_t flags=psx_mod_read_word(player+0x224);
    if(!trav_driving || psx_mod_read_half(player+0x74)!=trav_fire_track() || (flags&0x100) || !trav_fire_owned())return;
    psx_mod_write_word(player+0x224,flags|0x100);trav_aim_flag=true;++trav_aim_builds;
}
static void trav_aim_flag_clear() {
    if(!trav_aim_flag)return;
    trav_aim_flag=false;
    psx_mod_write_word(player+0x224,psx_mod_read_word(player+0x224)&~0x100u);
}
// The driven track is no loop of its own: at its end the runner moves on to
// the lowering 9 within the same call, and the next start of the track was a
// fresh track change with its blend, every shot (user, slot 10: the head
// jerked back and forth while shooting). Once this update's delta (after the
// D10H6 pacing) would reach its end, the host wraps it to its first key, as
// a looping track does, and gives the runner no delta. Stops at the fire key
// if the carry would pass it, so no shot is skipped.
static PSX_RL unsigned trav_wraps;
PSX_RL_COPY(trav_wraps)
static int trav_fire_wrap(int delta) {
    const unsigned track=trav_fire_track();
    if(!trav_driving || psx_mod_read_half(player+0x74)!=track || delta<=0)return delta;
    FeelLoop loop;
    if(!weapon_feel_loop(track,loop))return delta;
    const int rest=weapon_feel_rest(loop);
    if(rest<0 || delta<rest)return delta;
    int over=delta-rest,k=0;
    while(k<loop.event && over>=loop.duration[k]) {over-=loop.duration[k];++k;}
    const int left=std::max(1,loop.duration[k]-over);
    psx_mod_write_half(player+0x78,(uint16_t)(loop.first+loop.count-1));
    psx_mod_write_half(player+0x7a,(uint16_t)(loop.first+k));
    psx_mod_write_half(player+0x76,(uint16_t)left);
    ++trav_wraps;
    return 0;
}
static const char* trav_drive_debug_json() {
    static char buffer[96];
    std::snprintf(buffer,sizeof buffer,"{\"driving\":%s,\"starts\":%u,\"wraps\":%u,\"aim_builds\":%u}",trav_driving?"true":"false",trav_drive_starts,trav_wraps,trav_aim_builds);
    return buffer;
}
static const char* weapon_feel_debug_json() {
    static char buffer[768];
    std::snprintf(buffer,sizeof buffer,"{\"profile\":\"%s\",\"presses\":%llu,\"latches\":%llu,\"shots\":%llu,\"boosted_shots\":%llu,\"boost_updates\":%llu,\"expired\":%llu,\"pending\":%s,\"latched\":%s,\"cadence_updates\":%llu,\"last_gap\":%u,\"cpu_boost\":%s,\"cpu_boost_updates\":%llu,\"bumps_stopped\":%llu,\"stream\":{\"presses\":%llu,\"started\":%llu,\"expired\":%llu,\"raises\":%llu,\"ready_holds\":%llu,\"ramp_cuts\":%llu,\"pending\":%s}}",
        weapon_feel_retro()?"retro":"modern",(unsigned long long)feel_presses,(unsigned long long)feel_latches,(unsigned long long)feel_shots,
        (unsigned long long)feel_boosted_shots,(unsigned long long)feel_boost_updates,(unsigned long long)feel_expired,
        feel_pending?"true":"false",weapon_feel_latched_fire()?"true":"false",(unsigned long long)feel_cadence_updates,feel_last_gap,
        feel_cpu_on?"true":"false",(unsigned long long)feel_cpu_updates,(unsigned long long)feel_bumps_stopped,
        (unsigned long long)feel_stream_presses,(unsigned long long)feel_stream_started,(unsigned long long)feel_stream_expired,
        (unsigned long long)feel_stream_raises,(unsigned long long)feel_ready_holds,(unsigned long long)feel_ramp_cuts,feel_stream_pending?"true":"false");
    return buffer;
}
