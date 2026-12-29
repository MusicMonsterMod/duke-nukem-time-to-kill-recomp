// D63: first-person weapon switching (Modernized, OPTIONS WEAPON SWITCH
// modern, the default; classic keeps the original look and speed).
//
// The original draws the held weapon at a size (player+0x856, 4096 full),
// shrinking it while a holster track plays backwards and growing it from a
// quarter after the swap (0x8003f1a4, 0x8004e518). In third person that
// reads as the gun appearing in a moving hand; in the eye view the seeded
// weapons keep their firing pose, so a switch only showed the size change:
// a swell, with a second jump to full size when the draw track ended.
// Research (local, research/d63/): Quake, Alkaline and System Shock swap
// instantly; Half-Life raises the new gun from below with no visible
// put-away and fires at 500 ms; Quake III drops 200 ms and raises 250 ms;
// Doom 3 about 220 ms and 584 ms. None scales the weapon.
//
// In the eye view, with WEAPON SWITCH modern:
//  - the weapon is always drawn at full size (the original size stays for
//    third person and Vanilla);
//  - a holster (any upper track played backwards with the weapon drawn)
//    drops the gun out of the bottom of the view in 170 ms, nose tipping
//    down with a slight inward swing, accelerating; it starts from wherever
//    the gun is, so a new choice during a rise sends it back down from there;
//  - the next draw (equipment back to 2 after empty hands) brings the new
//    gun up from low right, rotating in, ease-out, in place at 200 ms, then a
//    subtle settle (2-4 degrees past rest, about 120 ms, scaled by weight);
//  - fire pressed during the rise brings the gun into place within 66 ms,
//    before the first flash can come (the original queues the shot during
//    its draw, so holding fire off would delay it), and a shot cuts the
//    settle short;
//  - the redraw of the next throwable after a throw keeps its native hand
//    animation (no drop, no rise);
//  - an item drawn in the hand between a drop and the next gun (equipment
//    1: a key card at its slot, a mission item, the remote) shows as the
//    original draws it: the dropped gun's pose would hold the hand below the
//    view (the card was invisible at its slot, D17BF6 playtest);
//  - D63C, the throwables (slot 6): their holster (track 40 backwards) runs
//    at 1.5x, not 3x, so the game's direct swap to the next item (no empty
//    hands between a throwable and a gun) comes after the 170 ms drop, not
//    100 ms into it; at 3x the new item rose from the old one's half-lowered
//    pose, well up at once. A direct swap that still arrives before the drop
//    is nearly done hides the new item below the view for a short beat and
//    raises it from low right like any draw. The detonator (equipment 1)
//    drops on its put-away (track 40 backwards; detonating is track 44) and
//    rises on its draw after a switch, like the guns, instead of the
//    original's put-away and four-field draw;
//  - the original holster, empty-hands and draw tracks run faster so the new
//    gun is in the hand about 250 ms after the press (switch_track_factor,
//    used by the transition speed hook in modern_controls.cpp). The original
//    runner and completion handlers run every event (sounds, voice lines,
//    ammo, the swap itself). Holsters that the game starts itself (E stow,
//    ladders, mantles) keep their speed; their redraws are fast.
// The pose uses the D36N convention (pitch muzzle up, yaw muzzle right,
// roll, x right, y down, z forward; degrees and view units) and is added to
// the weapon and both display arms about the grip. Stepped once per player
// update on the game's frame step, published with the render state and
// blended between ticks by the redraw workers.
// Developer: DNTTK_FP_SWITCH_LOG=1 (one line per phase change),
// DNTTK_FP_SWITCH_HOLD=0 (A/B: the throwables' native clip 40 in a switch),
// DNTTK_FP_SWITCH_ITEMS=0 (A/B: a held item keeps the dropped gun's pose).

static bool sidearm_lower_live();   // ledge_reach.inc
static bool weapon_switch_modern() {
    static PSX_RL const char* parsed=nullptr; static PSX_RL bool v=true; static PSX_RL bool have=false;   // D24M: the text is each thread's own
    const char* t=ttk_live_env("DNTTK_WEAPON_SWITCH");
    if(have && t==parsed) return v;
    have=true; parsed=t;
    v=!(t && (!std::strcmp(t,"classic") || !std::strcmp(t,"off") || !std::strcmp(t,"0")));
    return v;
}
enum class SwitchPhase : uint8_t {Idle,Away,Hidden,Rise,Settle};
static const char* switch_phase_name(SwitchPhase p) {
    switch(p) {case SwitchPhase::Away:return "away";case SwitchPhase::Hidden:return "hidden";
    case SwitchPhase::Rise:return "rise";case SwitchPhase::Settle:return "settle";default:return "idle";}
}
struct SwitchTuning {
    double away_s=0.170, rise_s=0.200, settle_s=0.120, quick_s=0.066;   // quick: the rest of a rise once fire is pressed
    // End of the drop: below the view, nose down, swung in a little.
    double away[6]={-40,-8,-6,-40,430,40};
    // D63C: a direct swap before the drop is this far done hides the new
    // item for beat_s before its rise (the old item is out of view by then).
    double swap_done=0.9, beat_s=0.083;
    // Start of the rise: low right, nose down and turned out, rolled.
    double rise[6]={-35,20,14,130,400,40};
    double settle_pitch=3.0, settle_y=-6;   // past rest: muzzle up, a little high
    // D63A: the RPG's deploy (rpg_deploy.inc). The tubes stay retracted for
    // the first deploy_delay of a rise, then extend (smoothstep) to seat
    // as the rise ends; a drop retracts them in deploy_away_s; seating
    // overshoots by deploy_clack at the settle's peak (the lock).
    double deploy_delay=0.25, deploy_away_s=0.120, deploy_clack=0.06, deploy_fill_s=0.200;
};
// Developer tuning (D36U lab): DNTTK_FP_SWITCH_AWAY / DNTTK_FP_SWITCH_RISE =
// pitch,yaw,roll,x,y,z for the drop's end and the rise's start.
static const SwitchTuning switch_tuning=[]{
    SwitchTuning t;
    auto read=[](const char* name,double* v){
        const char* e=std::getenv(name);double r[6];
        if(e && std::sscanf(e,"%lf,%lf,%lf,%lf,%lf,%lf",r,r+1,r+2,r+3,r+4,r+5)==6) for(int i=0;i<6;++i) v[i]=r[i];
    };
    read("DNTTK_FP_SWITCH_AWAY",t.away);read("DNTTK_FP_SWITCH_RISE",t.rise);
    return t;
}();
// Weight per display slot: heavier guns overshoot less and settle slower.
static double switch_weight(unsigned slot) {
    static constexpr double w[15]={1.0,0.8,0.8,1.0,0.8,1.0,1.1,1.25,1.25,1.0,1.1,1.1,0.8,0.8,0.8};
    return slot<15 ? w[slot] : 1.0;
}
struct SwitchState {
    SwitchPhase phase=SwitchPhase::Idle;
    double t=0, from[6]={}, pose[6]={}, settle=1, rise_s=0.2;
    unsigned slot=32, thrown=255;
    bool last_eq2=false, switching=false;   // switching: hidden between a drop and the next draw
    bool from_det=false;                     // D63C: the drop is the detonator's
    bool hold=false;                         // D63C: hold key until the throwable's clip 40 and its blend end
    double hold_ms=0;
    bool det=false;                          // D63C: the detonator shown under the switch pose (drawn after a drop)
    double beat_until=0;                     // D63C: the new item stays below the view until then (clock ms)
    bool empty_settled=true; int empty_quiet=0; // D36U: the empty hands after a put-away have settled
    bool asked=false;                        // D36U: the drop is one the player asked for (not an E stow or a traversal)
    double hidden_ms=0;
    uint64_t aways=0, rises=0, settles=0, native_redraws=0, cuts=0, quick=0, turnarounds=0, beats=0, det_aways=0, det_rises=0;
    double last_appear_ms=0, clock_ms=0, press_ms=-1;
    // D63A: RPG deploy, 0 retracted to 1 seated (above 1 in the lock).
    double dep=1, dep_from=1; bool empty=false; uint64_t deploys=0, retracts=0;
};
static PSX_RL_OBJ SwitchState sw;
PSX_RL_COPY(sw)
// Published pose: pitch, yaw, roll, x, y, z, then full size (1) or not (0),
// then D63A's RPG deploy: owned (1) or native (0), and the deploy amount,
// then D36U's empty-hands hide (1).
static constexpr int switch_values=10;   // D36U: [9] hide the native empty hands at the eye
static PSX_RL double switch_pose_live[switch_values];
PSX_RL_COPY(switch_pose_live)
static PSX_RL double override_switch_pose[switch_values];
PSX_RL_COPY(override_switch_pose)
static PSX_RL uint32_t rpg_copy, rpg_copy_source;   // D63A: guest copy of the armed mesh, and the mesh it copies (rpg_deploy.inc)
PSX_RL_COPY(rpg_copy) PSX_RL_COPY(rpg_copy_source)
static PSX_RL uint64_t rpg_deploy_draws;     // D63A: eye-view RPG draws with the posed copy (rpg_deploy.inc)
PSX_RL_COPY(rpg_deploy_draws)
static PSX_RL uint64_t switch_items;          // D17BF6 playtest: held items shown natively in the hidden phase
PSX_RL_COPY(switch_items)
static PSX_RL uint64_t switch_track_boosts;   // updates the switch factor sped up (modern_controls.cpp)
PSX_RL_COPY(switch_track_boosts)
static PSX_RL uint64_t switch_empty_hides;    // D36U: empty-hand arm draws hidden at the eye in a switch
PSX_RL_COPY(switch_empty_hides)

static bool switch_transition_anim(unsigned upper) {
    return upper==6 || upper==7 || upper==13 || upper==21 || upper==22 || upper==30 || upper==31 || upper==36 || upper==40;
}
// The eye view the switch layer serves (live updates only).
static PSX_RL bool switch_test_fp;   // native test: stand in for the live eye view
PSX_RL_COPY(switch_test_fp)
static bool switch_fp_live() {
    return input_modernized() && weapon_switch_modern() && (switch_test_fp || (first_person_view_live() && fp_policy.effective));
}
static double ease_in2(double u) {u=std::clamp(u,0.0,1.0);return u*u;}
static double ease_out3(double u) {u=std::clamp(u,0.0,1.0);const double v=1-u;return 1-v*v*v;}
static void switch_log(const char* what) {
    static const bool log=std::getenv("DNTTK_FP_SWITCH_LOG")!=nullptr;
    if(log) std::fprintf(stderr,"[TTK fp switch] %.0f ms %s phase %s slot %u eq %u upper %u back %u\n",sw.clock_ms,what,switch_phase_name(sw.phase),
        sw.slot,psx_mod_read_byte(player+0x3b8),psx_mod_read_half(player+0x74),psx_mod_read_half(player+0x7e));
}
static void switch_begin(SwitchPhase p) {
    std::memcpy(sw.from,sw.pose,sizeof sw.from);sw.t=0;sw.phase=p;sw.rise_s=switch_tuning.rise_s;sw.dep_from=sw.dep;
}
static bool switch_rpg() {return sw.slot==8;}   // weapon_view_slot: the Incendiary RPG (29) shows as 8
static bool switch_empty_hide_now();   // D36U, below
static void switch_publish(bool full) {
    // D36U: while hidden between a drop and the next draw, the hand shows
    // the rise's start pose, not the drop's end. The game puts the new gun in
    // hand during an update, after this layer has stepped, so its first tick
    // is drawn with this pose; at the drop's end a long gun (the Shotgun)
    // still showed as a dark slab across the lower right for that tick.
    const bool hidden_dropped=sw.phase==SwitchPhase::Hidden && sw.pose[4]>=switch_tuning.away[4]-1;
    static const int fix=ttk_env_switch("DNTTK_FP_SWITCH_GRIP");
    for(int i=0;i<6;++i) switch_pose_live[i]=hidden_dropped && fix ? switch_tuning.rise[i] : sw.pose[i];
    switch_pose_live[6]=full?1:0;
    switch_pose_live[7]=switch_rpg()?1:0;
    switch_pose_live[8]=sw.dep;
    switch_pose_live[9]=switch_empty_hide_now()?(sidearm_lower_live()?2:1):0;   // 2: in a climb too (D08AK9)
}
// The drawn RPG's rockets, the word 0x8004013c reads: the held record's, or
// the Incendiary RPG's (29) when the held record carries the upgrade bit (8),
// as a won CHALLENGE STAGE 4 leaves the base RPG (8: flags 0x9, its rockets
// in 29). Reading 8's own word there drew the armed RPG folded (D63A1).
static int switch_rpg_ammo() {
    unsigned rec=psx_mod_read_byte(player+0x3b9);
    if(rec>=32) return 0;
    if(psx_mod_read_half(player+0x2c4+4*rec)&8) rec=29;
    return (int16_t)psx_mod_read_half(player+0x2c6+4*rec);
}
static void switch_reset() {
    const uint64_t a=sw.aways,r=sw.rises,s=sw.settles,n=sw.native_redraws,c=sw.cuts,m=sw.quick,t=sw.turnarounds,b=sw.beats,da=sw.det_aways,dr=sw.det_rises;const double l=sw.last_appear_ms;
    sw={};sw.aways=a;sw.rises=r;sw.settles=s;sw.native_redraws=n;sw.cuts=c;sw.quick=m;sw.turnarounds=t;sw.beats=b;sw.det_aways=da;sw.det_rises=dr;sw.last_appear_ms=l;
    std::memset(switch_pose_live,0,sizeof switch_pose_live);
}
// Once per player update (0x8005a210 entry), before the game steps its tracks.
// fire: the game's fire input this update (held).
static void switch_tick(bool fire) {
    if(!switch_fp_live()) {
        if(sw.phase!=SwitchPhase::Idle || switch_pose_live[6]!=0) switch_reset();
        sw.last_eq2=psx_mod_read_byte(player+0x3b8)==2;
        return;
    }
    const SwitchTuning& T=switch_tuning;
    const double dt=std::clamp(psx_mod_read_word(0x800d21fc)/300.0,0.0,0.1);
    sw.clock_ms+=dt*1000;
    const unsigned eq=psx_mod_read_byte(player+0x3b8),upper=psx_mod_read_half(player+0x74);
    const bool back=psx_mod_read_half(player+0x7e)==1,eq2=eq==2;
    const unsigned slot=weapon_view_slot();
    // D63C: the detonator (equipment 1) put away on the throwables' track.
    const bool det_holster=eq==1 && upper==40 && back;
    const bool holster=(eq2 && switch_transition_anim(upper) && back) || (det_holster && (sw.det || sw.from_det || sw.phase==SwitchPhase::Hidden));
    const SwitchPhase was=sw.phase;
    switch(sw.phase) {
    case SwitchPhase::Idle: case SwitchPhase::Rise: case SwitchPhase::Settle:
        if(sw.phase==SwitchPhase::Idle && eq2 && slot<32) sw.slot=slot;
        if(holster) {
            if(was!=SwitchPhase::Idle) ++sw.turnarounds;
            if(det_holster) ++sw.det_aways; else sw.slot=slot;
            sw.asked=(psx_mod_read_word(player+0x224)&4)!=0 && !input_auto_stow_pending();
            sw.from_det=det_holster;sw.det=false;switch_begin(SwitchPhase::Away);++sw.aways;switch_log("holster");
        } else if(!eq2 && !(sw.det && eq==1)) {
            // Empty hands without a holster track: a throw (the next stick
            // is the original's redraw) or a direct swap by a traversal.
            sw.thrown=sw.slot>=12 && sw.slot<=14 && was==SwitchPhase::Idle ? sw.slot : 255;
            std::memset(sw.pose,0,sizeof sw.pose);sw.phase=SwitchPhase::Hidden;sw.switching=false;sw.dep=0;sw.det=false;switch_log("empty");
        }
        break;
    case SwitchPhase::Away:
        if(!eq2 && !(det_holster || (eq==1 && sw.from_det))) {
            if(switch_rpg())++sw.retracts;for(int i=0;i<6;++i) sw.pose[i]=T.away[i];sw.phase=SwitchPhase::Hidden;sw.thrown=255;sw.dep=0;
            sw.switching=psx_mod_read_byte(player+0x3ba)!=0;sw.hidden_ms=sw.clock_ms;sw.beat_until=0;sw.from_det=false;sw.empty_settled=false;sw.empty_quiet=0;switch_log("gone");
        }
        // Still in hand without a holster track (the same weapon chosen
        // again, a canceled stow): bring it back up from where it is.
        // A different weapon in hand (a direct swap between guns that share
        // their holster type, no empty hands): it rises as the new one
        // (D63A: the RPG then deploys from retracted).
        else if(!holster && eq2 && sw.t<T.away_s*T.swap_done && slot<32 && (slot!=sw.slot || sw.from_det)) {
            // D63C: a direct swap to another item before the drop is nearly
            // done (it would rise from the old item's half-lowered pose):
            // hidden below the view for a beat, then the normal rise.
            for(int i=0;i<6;++i) sw.pose[i]=T.away[i];
            sw.phase=SwitchPhase::Hidden;sw.thrown=255;sw.dep=0;sw.switching=false;sw.from_det=false;
            sw.hidden_ms=sw.clock_ms;sw.beat_until=sw.clock_ms+T.beat_s*1000;++sw.beats;switch_log("early swap");
        }
        else if(!holster && (eq2 || eq==1)) {
            if(eq2 && slot<32 && (slot!=sw.slot || sw.from_det)) {sw.slot=slot;sw.dep=0;sw.empty=switch_rpg() && switch_rpg_ammo()<=0;sw.last_appear_ms=sw.clock_ms;}
            if(eq==1) sw.det=sw.from_det;   // the detonator kept (put-away canceled)
            sw.from_det=false;switch_begin(SwitchPhase::Rise);++sw.rises;++sw.turnarounds;switch_log("turned back");
        }
        break;
    case SwitchPhase::Hidden:
        // A held item (equipment 1) in the hand the gun dropped out of: the
        // original's pose, so the item and the arm holding it are in view.
        static const bool items=[]{const char* t=std::getenv("DNTTK_FP_SWITCH_ITEMS");return !t || std::strcmp(t,"0");}();
        if(eq==1 && upper==40 && !back && sw.pose[4]>=T.away[4]-1 && sw.thrown==255) {
            // D63C: the detonator drawn after a drop rises like a gun.
            for(int i=0;i<6;++i) sw.pose[i]=T.rise[i];
            sw.slot=12;sw.det=true;sw.switching=false;sw.dep=0;sw.beat_until=0;
            switch_begin(SwitchPhase::Rise);++sw.rises;++sw.det_rises;sw.last_appear_ms=sw.clock_ms;switch_log("detonator up");
            break;
        }
        if(det_holster && sw.pose[4]==0 && sw.pose[3]==0 && sw.pose[0]==0) {
            // D63C: the detonator shown natively (after a throw) put away.
            sw.slot=12;sw.from_det=true;switch_begin(SwitchPhase::Away);++sw.aways;++sw.det_aways;switch_log("holster");
            break;
        }
        if(items && eq==1 && (sw.pose[3]!=0 || sw.pose[4]!=0 || sw.pose[0]!=0)) {
            std::memset(sw.pose,0,sizeof sw.pose);++switch_items;switch_log("item in hand");
        }
        if(eq2 && slot<32 && sw.clock_ms<sw.beat_until && !fire) break;   // D63C: the beat below the view
        if(eq2 && slot<32) {
            sw.slot=slot;sw.switching=false;sw.beat_until=0;
            if(sw.thrown==slot) {
                // D63 lock-in: the redraw after a throw stays native.
                std::memset(sw.pose,0,sizeof sw.pose);sw.phase=SwitchPhase::Idle;sw.thrown=255;++sw.native_redraws;switch_log("native redraw");
            } else {
                for(int i=0;i<6;++i) sw.pose[i]=T.rise[i];
                sw.dep=0;sw.empty=switch_rpg() && switch_rpg_ammo()<=0;   // drawn empty: it stays folded (0x8004013c)
                switch_begin(SwitchPhase::Rise);++sw.rises;sw.last_appear_ms=sw.clock_ms;switch_log("appear");
            }
        }
        break;
    }
    // Step the active phase.
    const double w=switch_weight(sw.slot);
    if(sw.phase==SwitchPhase::Away) {
        sw.t+=dt;const double k=ease_in2(sw.t/T.away_s);
        for(int i=0;i<6;++i) sw.pose[i]=sw.from[i]+(T.away[i]-sw.from[i])*k;
        sw.dep=std::min(sw.dep_from,1.0)*(1-ease_in2(sw.t/T.deploy_away_s));
    } else if(sw.phase==SwitchPhase::Rise) {
        if(fire && sw.rise_s-sw.t>T.quick_s) {switch_begin(SwitchPhase::Rise);sw.rise_s=T.quick_s;++sw.quick;}
        sw.t+=dt;const double u=sw.t/sw.rise_s,k=ease_out3(u);
        for(int i=0;i<6;++i) sw.pose[i]=sw.from[i]*(1-k);
        // D63A: the tubes start out once the gun is part way up (less of a
        // wait when they are already part out), seated as the rise ends.
        const double from=std::clamp(sw.dep_from,0.0,1.0),lead=T.deploy_delay*(1-from);
        const double v=std::clamp((u-lead)/(1-lead),0.0,1.0);   // smoothstep: the tubes accelerate out and stop in the lock
        sw.dep=sw.empty ? 0 : from+(1-from)*v*v*(3-2*v);
        if(u>=1) {if(switch_rpg() && !sw.empty)++sw.deploys;sw.phase=SwitchPhase::Settle;sw.t=0;sw.settle=1;std::memset(sw.pose,0,sizeof sw.pose);switch_log("in place");}
    }
    if(sw.phase==SwitchPhase::Settle) {
        // A shot (the flash bit) cuts the settle short.
        if(psx_mod_read_word(player)&8) {if(sw.settle>0.3)++sw.cuts;sw.settle=std::min(sw.settle,0.0);}
        sw.t+=dt;const double d=T.settle_s*w,u=sw.t/d;
        std::memset(sw.pose,0,sizeof sw.pose);
        if(u>=1 || sw.settle<=0) {sw.phase=SwitchPhase::Idle;++sw.settles;switch_log("settled");}
        else {const double s=std::sin(3.14159265358979*u)*sw.settle/w;sw.pose[0]=T.settle_pitch*s;sw.pose[4]=T.settle_y*s;
            if(!sw.empty) sw.dep=1+T.deploy_clack*std::sin(3.14159265358979*std::min(1.0,2*u))*sw.settle;}   // the lock
        if(sw.phase==SwitchPhase::Idle && !sw.empty) sw.dep=1;
    }
    if(sw.phase==SwitchPhase::Idle && switch_rpg()) {
        // Rockets picked up while drawn empty: deploy now (the original
        // stays folded until the next draw).
        if(sw.empty && switch_rpg_ammo()>0) sw.empty=false;
        const double target=sw.empty?0:1;
        sw.dep+=std::clamp(target-sw.dep,-dt/T.deploy_fill_s,dt/T.deploy_fill_s);
    } else if(sw.phase==SwitchPhase::Idle) sw.dep=1;
    // D63C: the hold key stays after a rise until the native clip 40 and the
    // channel's blend from its last frame into clip 39 are over (previous
    // and current channel frames equal), at most 600 ms.
    if(sw.phase==SwitchPhase::Away || sw.phase==SwitchPhase::Rise) {sw.hold=true;sw.hold_ms=sw.clock_ms;}
    else if(sw.hold) {
        const bool blending=upper==40 || (upper==39 && psx_mod_read_half(player+0x78)!=psx_mod_read_half(player+0x7a));
        if(!blending || sw.phase==SwitchPhase::Hidden || sw.clock_ms-sw.hold_ms>600) sw.hold=false;
    }
    // D36U: after a drop the empty hands settle when the upper channel
    // stops moving (its previous and current frames equal for 3 updates),
    // at most 700 ms after the drop.
    if(sw.phase==SwitchPhase::Hidden && !sw.empty_settled) {
        sw.empty_quiet=psx_mod_read_half(player+0x78)==psx_mod_read_half(player+0x7a) ? sw.empty_quiet+1 : 0;
        if(sw.empty_quiet>=3 || sw.clock_ms-sw.hidden_ms>700) sw.empty_settled=true;
    }
    sw.last_eq2=eq2;
    switch_publish(true);
}
// D36U: hide the native empty hands at the eye between a drop and the next
// draw (they reach over the shoulder for the next gun, past the eye) and,
// after a put-away to empty hands, until they have settled; a draw from
// empty hands (a request pending) hides them too. Throws keep theirs.
static bool switch_empty_hide_now() {
    static const int on=ttk_env_switch("DNTTK_FP_SWITCH_GRIP");
    if(!on || sw.thrown!=255 || !(sw.asked || sidearm_lower_live())) return false;   // D08AK9: down inside a climb
    // The drop: the game empties the hands during an update after this
    // layer has stepped, so the frame that shows them first still carries
    // this update's phase.
    if(sw.phase==SwitchPhase::Away) return !sw.from_det;
    if(sw.phase!=SwitchPhase::Hidden) return false;
    return sw.switching || !sw.empty_settled || psx_mod_read_byte(player+0x3ba)!=0;
}
static bool switch_hides_climb_hands() {
    return switch_fp_live() && (render_override ? override_switch_pose : switch_pose_live)[9]>1.5 && psx_mod_read_byte(player+0x3b8)==0;
}
static bool switch_hides_empty_hands() {
    return switch_fp_live() && (render_override ? override_switch_pose : switch_pose_live)[9]>0.5;
}
// D63C: the eye view's throwable hand (first_person.inc) holds clip 39's key
// through a drop or rise of a throwable or the detonator.
static bool switch_holds_throwable() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_FP_SWITCH_HOLD");return !t || std::strcmp(t,"0");}();
    if(!on || !switch_fp_live() || (sw.phase!=SwitchPhase::Away && sw.phase!=SwitchPhase::Rise && !sw.hold)) return false;
    const unsigned eq=psx_mod_read_byte(player+0x3b8),w=psx_mod_read_byte(player+0x3b9);
    const unsigned upper=psx_mod_read_half(player+0x74);
    return (upper==40 || upper==39) && (eq==1 || (eq==2 && w>=12 && w<=14));
}
// Speed factor for the original upper track in the transition hook: 0 =
// leave it to the existing rules. Holsters the player asked for (request
// flag 4, not an E stow) end within the 170 ms drop; the empty hands between
// a drop and the next draw pass at 4x (the most the original's events take,
// D08J6A);
// every gun draw in the eye view is in hand within the 200 ms rise, including
// redraws after a traversal. Throwables reach equipment 2 only when their
// draw ends (the ignition, D08A12), so their tracks keep the existing rules
// and the redraw after a throw is untouched.
static double switch_track_factor(unsigned upper) {
    if(!switch_fp_live()) return 0;
    const unsigned eq=psx_mod_read_byte(player+0x3b8);
    const bool back=psx_mod_read_half(player+0x7e)==1;
    const bool request=(psx_mod_read_word(player+0x224)&4)!=0;
    if(switch_transition_anim(upper) && back && eq==2) {
        if(!request || input_auto_stow_pending()) return 0;
        // D63C: the throwables' holster (40) ends after the 170 ms drop.
        return upper==6 || upper==7 || upper==13 || upper==40 ? 1.5 : 3.0;
    }
    // The holster's end clears flag 4 (0x8004d8a0) before the empty-hands
    // blend (anim 1, then 0 for two-handed guns), so key on the drop instead.
    if((upper==0 || upper==1) && eq==0 && sw.phase==SwitchPhase::Hidden && sw.switching &&
       sw.clock_ms-sw.hidden_ms<1500 && psx_mod_read_byte(player+0x3ba)!=0 && !input_auto_stow_pending()) return 4.0;
    if(switch_transition_anim(upper) && !back && eq==2) {
        return upper==21 || upper==22 ? 2.5 : upper==36 ? 2.0 : 1.5;
    }
    return 0;
}
// Render side: the pose to add about the grip, and whether to draw full size.
static void switch_view(double* out) {
    const double* p=render_override ? override_switch_pose : switch_pose_live;
    for(int i=0;i<6;++i) out[i]=p[i];
}
static bool switch_full_size() {return (render_override ? override_switch_pose : switch_pose_live)[6]>0.5;}
static const char* switch_debug_json() {
    static char buf[896];
    std::snprintf(buf,sizeof buf,"{\"modern\":%s,\"live\":%s,\"phase\":\"%s\",\"slot\":%u,\"t\":%.3f,\"aways\":%llu,\"rises\":%llu,\"settles\":%llu,\"native_redraws\":%llu,\"cuts\":%llu,\"quick\":%llu,\"turnarounds\":%llu,\"beats\":%llu,\"det_aways\":%llu,\"det_rises\":%llu,\"hold_hands\":%llu,\"track_boosts\":%llu,\"items\":%llu,\"rpg\":{\"owned\":%s,\"dep\":%.3f,\"empty\":%s,\"deploys\":%llu,\"retracts\":%llu,\"draws\":%llu,\"copy\":%u,\"source\":%u},\"appear_ms\":%.0f,\"full\":%s,\"pose\":[%.2f,%.2f,%.2f,%.1f,%.1f,%.1f]}",
        weapon_switch_modern()?"true":"false",switch_fp_live()?"true":"false",switch_phase_name(sw.phase),sw.slot,sw.t,
        (unsigned long long)sw.aways,(unsigned long long)sw.rises,(unsigned long long)sw.settles,(unsigned long long)sw.native_redraws,
        (unsigned long long)sw.cuts,(unsigned long long)sw.quick,(unsigned long long)sw.turnarounds,(unsigned long long)sw.beats,(unsigned long long)sw.det_aways,(unsigned long long)sw.det_rises,(unsigned long long)switch_hold_hands,(unsigned long long)switch_track_boosts,(unsigned long long)switch_items,switch_pose_live[7]>0.5?"true":"false",sw.dep,sw.empty?"true":"false",(unsigned long long)sw.deploys,(unsigned long long)sw.retracts,(unsigned long long)rpg_deploy_draws,rpg_copy,rpg_copy_source,sw.last_appear_ms,
        switch_pose_live[6]>0.5?"true":"false",switch_pose_live[0],switch_pose_live[1],switch_pose_live[2],switch_pose_live[3],switch_pose_live[4],switch_pose_live[5]);
    return buf;
}
// The debug server's fp_motion object with the switch state added.
static const char* fp_motion_debug_json() {
    static char buf[4096];
    const char* m=motion_debug_json();const size_t n=std::strlen(m);
    if(n<2 || n+800>sizeof buf) return m;
    std::snprintf(buf,sizeof buf,"%.*s,\"switch\":%s}",(int)(n-1),m,switch_debug_json());
    return buf;
}
