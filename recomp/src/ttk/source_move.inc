// D08AK3: the SOURCE play style's motion (Modernized; both rows unset or
// "original" leave every path below untouched). ground_drive.h has the rules,
// documentation/710-d08ak-source-style-build.md the measurements.
//
// DNTTK_GROUND=source. Originally Duke's speed on the ground is his clip's root
// motion (player +0xfc/+0x100, written by the track runner 0x80059db0), and the
// run and walk handlers look at the keys only when the clip reaches its next
// half: a tap is a whole stride, a release runs on at full speed for up to
// 0.23 s (walking 0.53 s) and then stops dead. Here the host keeps a velocity,
// drives it once per player update at the ground dispatcher and hands the
// original handlers this update's step in the same two fields, so their probe,
// walls, steps, drops, objects, water and the position add are the original's:
//  - gaits 72..79: the walk and run handlers 0x80053404 / 0x80053500, their
//    probe steered along the motion;
//  - 96, 105, 106 and 176 (takeoff crouch, landings, crouch): their own root
//    step 0x80052fb8, which moves only where its probe is clear;
//  - the stance 63 with speed left: that same root step, called from here;
//  - the crouch walk 178: crouch_walk.inc, through source_crouch_step.
// A clip never adds travel; its rate follows the speed instead.
//
// DNTTK_JUMP_WEIGHT=heavy. The original flight, played 1.2 times faster: the
// time step +0xba of the ballistic update 0x8003ebf4 is scaled, as D08Z12 does
// for steroids. Velocities in memory, the path, the landing speed and so fall
// damage and savestates keep the original's values. A jump higher than the
// running one (source_jump) falls up to 1.17 times faster still. Only jumps;
// walking off an edge falls as before. DNTTK_JUMP_WEIGHT=source (D08AL3) is the
// same with Half-Life 2's gravity, 1.36 times faster, up and down alike.
static bool source_ground_on() {
    const char* v=ttk_live_env("DNTTK_GROUND");
    return v && !std::strcmp(v,"source") && input_modernized() && independent_camera();
}
// JUMP MANUAL with this ground: a jump leaves at once (pc_input keeps its press longer).
bool source_takeoffs() {return source_ground_on() && manual_jump();}
static bool source_weight_full() {return stand_setting("DNTTK_JUMP_WEIGHT","source");}
static bool source_weight_on() {return stand_setting("DNTTK_JUMP_WEIGHT","heavy") || source_weight_full();}
static double crouch_walk_speed();                   // crouch_walk.inc
static double land_walk_speed();                     // walk_pace.inc (D08AL)
static bool crouch_walk_modern();
static constexpr double source_stance_speed=800;    // under this a stop is shown in the stance
static PSX_RL_OBJ struct {
    bool live;                 // v is Duke's, as of the last update
    bool gait;                 // this update's walk or run handler takes step
    bool asked;                // step was given to the original last update
    bool driven,rest;          // this update's step is worked out; and given
    bool rated,tempo;          // the clip rate is set; this flight is a jump
    Vec2 v,carry,heading;      // units a second; the part of a unit not moved yet; unit direction of step
    int32_t dx,dz;             // this update's step
    bool seen;int32_t px,pz;   // position at the last player update
    Vec2 drift;                // speed over the last update, however he moved
    double air_ratio,air_carry;
    double over;               // the last flight's real speed over HEAVY's in the same place; 0: the same
    bool landed;               // the last update was a flight
    bool hopped;               // the last flight was a jump
    bool launched,falling;     // a takeoff to be given its speeds; past the top
    double share;              // its speed over the run's
    double hover;              // how far over his standing place it starts
    Vec2 drift_from;           // and the speed itself
    uint64_t loads;
} source;
PSX_RL_COPY(source)
static PSX_RL unsigned source_drives,source_starts,source_stops,source_slides,source_edges,source_glides,source_bumps,source_blocks,source_air_steps;
PSX_RL_COPY(source_drives) PSX_RL_COPY(source_starts) PSX_RL_COPY(source_stops) PSX_RL_COPY(source_slides) PSX_RL_COPY(source_edges)
static PSX_RL unsigned source_jumps;
PSX_RL_COPY(source_jumps)
PSX_RL_COPY(source_glides) PSX_RL_COPY(source_bumps) PSX_RL_COPY(source_blocks) PSX_RL_COPY(source_air_steps)
static int source_ticks() {return (int)std::clamp<uint32_t>(psx_mod_read_word(0x800d21fc),1,30);}
static double source_rate() {   // steroids run the clip, and so Duke, faster
    const unsigned rate=psx_mod_read_half(player+0xb0);
    return (steroid_flags()&2) && (int16_t)psx_mod_read_half(player+0x366)>0 && rate>0x1000 && rate<=0x2000?rate/4096.0:1.0;
}
static bool source_moving() {return source.live && source_ground_on();}
// The speed out of a flight, as HEAVY's would be: a hop and a landing go as far with either weight.
static Vec2 source_landing() {return source.over>0?Vec2{source.drift.x/source.over,source.drift.z/source.over}:source.drift;}
static double source_speed() {return std::hypot(source.v.x,source.v.z);}
// First of the player update's helpers (0x8005a210).
static void source_update() {
    const int32_t x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    const double perS=ground_ticks/source_ticks();
    if(psx_mod_savestate_loads()!=source.loads) {
        // Nothing of this is in a savestate: the last step is.
        const unsigned a=psx_mod_read_half(player+0x60);
        source={};source.loads=psx_mod_savestate_loads();
        if(psx_mod_read_byte(player+0x22c)==0 && a>=72 && a<=79) {
            source.live=true;
            source.v={(int16_t)psx_mod_read_half(player+0xfc)*perS,(int16_t)psx_mod_read_half(player+0x100)*perS};
        }
        source.air_ratio=1;source.share=1;                   // a flight goes on as it is
    } else {
        const Vec2 got{source.seen?double(x-source.px):0,source.seen?double(z-source.pz):0};
        const bool step=std::hypot(got.x,got.z)<400;         // farther is a teleport
        source.drift=step?Vec2{got.x*perS,got.z*perS}:Vec2{0,0};
        if(source.asked) {
            const double kept=ground_kept({double(source.dx),double(source.dz)},step?got:Vec2{0,0});
            if(kept<1) {source.v.x*=kept;source.v.z*=kept;source.carry={0,0};++source_blocks;}
        }
    }
    source.seen=true;source.px=x;source.pz=z;
    source.asked=source.gait=source.rated=source.driven=source.rest=false;
    if(psx_mod_read_byte(player+0x22c)==9) {
        const double k=source.air_ratio*ground_ticks/1024;
        source.drift={(int32_t)psx_mod_read_word(player+0x1f4)*k,(int32_t)psx_mod_read_word(player+0x1fc)*k};
        source.landed=true;source.live=false;
        const unsigned a=psx_mod_read_half(player+0x60);
        if(a==97 || a==98 || a==103 || a==104 || a==109)source.hopped=true;
    } else {
        source.tempo=source.falling=false;source.share=1;
        // The flight ended in a hang, a climb, on a ladder or in water: no
        // landing, so no hop with the key still held, and no speed to keep.
        if(psx_mod_read_byte(player+0x22c)!=0)source.landed=source.hopped=false;
        // A press during a climb waits for its end.
        if(psx_mod_read_byte(player+0x22c)==8 && source_takeoffs())input_keep_jump();
    }
}
static void source_step(Vec2 moved) {
    const double x=moved.x+source.carry.x,z=moved.z+source.carry.z,n=std::hypot(moved.x,moved.z);
    source.dx=(int32_t)std::lround(x);source.dz=(int32_t)std::lround(z);
    source.carry={x-source.dx,z-source.dz};
    if(n>0)source.heading={moved.x/n,moved.z/n};
}
static void source_write_step() {
    psx_mod_write_half(player+0xfc,source.rest?0:(uint16_t)(int16_t)source.dx);psx_mod_write_half(player+0x100,source.rest?0:(uint16_t)(int16_t)source.dz);
    source.asked=true;
}
static void source_pose(unsigned animation) {
    psx_mod_write_half(player+0x60,animation);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
}
static void source_stop() {source.v=source.carry={0,0};source.dx=source.dz=0;}
// Taking over: a landing keeps the flight's speed; any other motion that ends
// with a direction held (a roll, a wade, a climb) hands on what it had.
static void source_enter(bool keys,double speed) {
    if(source.live)return;
    source.live=true;source.carry={0,0};
    const double n=std::hypot(source.drift.x,source.drift.z);
    if(source.landed)source.v=source_landing();
    else if(keys && n>0) {const double k=std::min(1.0,speed/n);source.v={source.drift.x*k,source.drift.z*k};}
    else source.v={0,0};
}
// The step while in a stance, whose own handler has no horizontal one.
static void source_glide(CPUState* cpu) {
    const uint16_t fc=psx_mod_read_half(player+0xfc),fe=psx_mod_read_half(player+0xfe),hz=psx_mod_read_half(player+0x100);
    source_write_step();psx_mod_write_half(player+0xfe,0);
    original_call(cpu,0x80052fb8,0);
    psx_mod_write_half(player+0xfc,fc);psx_mod_write_half(player+0xfe,fe);psx_mod_write_half(player+0x100,hz);
    ++source_glides;
}
// A jump leaves the ground in the update that sees it. The original winds up
// first (96), waits for the end of the landing run 78, the landing pose 105 and
// the bump 94/95, and drops a press made meanwhile. Here any ground state goes
// straight to the flight's own animation; its initializer 0x800493a4 (same
// update) sets the original's launch speed, and the flight integrates at once.
//  - running at half speed or more: the running jump 103/104, at the speed he
//    has and as much higher as he is slower (ground_drive.h);
//  - else the standing jump 97, which keeps his speed and goes where he pushes
//    (AIR PUSH STRONG, standing_jump.inc). Without AIR PUSH a direction takes the
//    walking jump 98, if the original's forward clearance lets it;
//  - up against something (the original's forward clearance refuses the running
//    jump), or at a ledge only the standing jump reaches (HIGH LEDGES AUTO's
//    test): 97 at its full height, whatever his speed.
// Space held through a flight jumps again on touch-down (D08Z11). A ceiling
// lower than the original's jumps need leaves the press to the original.
static void crouch_walk_release();
// How far Duke is over his standing place: 0 when he has settled. +0x1c8 is the height of
// what he stands on, the room's floor or a crate's top (measured: 503 under his root on both);
// +0x1c4 is only how far that is over the room's floor. On an object the room's query just
// made answers for the floor below, so the object is asked.
static double source_hover(CPUState* cpu) {
    static constexpr double stand=503,one_step=256;                    // his root over his floor; no fall ends higher
    if(psx_mod_read_word(player+0x174))(void)original_call(cpu,0x80077748,player+4);
    const double h=(int32_t)psx_mod_read_word(player+0x1c8)-stand-(int32_t)psx_mod_read_word(player+8);
    return h>0 && h<one_step?h:0;
}
// The share of a running jump in a takeoff at this speed. D08AL: WALK's faster
// walks jump as high as the original walk does, or he would miss ledges he
// reached before. Only out of the walk: a run, one slowing down to the walk and
// a hop out of a landing go by their speed alone.
static double source_jump_share(double speed) {
    const double rate=source_rate(),pace=land_walk_speed()*rate;
    if(!input_running() && !source.landed && speed<=pace*1.02)speed*=source_walk_speed*rate/pace;
    return std::min(1.0,speed/(source_run_speed*rate));
}
static bool source_jump(CPUState* cpu,const InputFrame& f) {
    const unsigned a=psx_mod_read_half(player+0x60);
    if(!source_ground_on() || !manual_jump() || !f.active || psx_mod_read_byte(player+0x22c)!=0)return false;
    const bool pose=a==96 || a==105 || a==106 || a==94 || a==95,up=a>=176 && a<=178 && crouch_owned;
    if(!(pose || up || land_gait_anim(a) || original_step_anim(a) || (a>=64 && a<=71)))return false;
    if(f.held[original_aim] || (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x202002c1) || in_water_early() ||
       (psx_mod_read_word(player+0x20c) && !grounded_water_modern()) || !lease_ready(true) || !player_identity_ready())return false;
    input_jump_late();
    const bool again=source.landed && source.hopped && f.held[jump];
    if(!again && a!=96 && !input_jump_pending())return false;
    const unsigned jet=psx_mod_read_half(player+0x358);
    if((jet&3)==3 && (int16_t)psx_mod_read_half(player+0x35a)>=(int32_t)psx_mod_read_word(0x800d21fc))return false;
    int32_t clearance=0;
    if(!original_call(cpu,0x8007765c,player+4,&clearance) || clearance<0x370 || (up && !crouch_stand_room(cpu)))return false;
    const double hover=again?source_hover(cpu):0;
    Vec2 dir=movement(view_yaw(),f.move_x,f.move_y);
    const double push=std::hypot(dir.x,dir.z);
    const Vec2 v=source.landed?source_landing():source.live?source.v:Vec2{0,0};
    const double run=source_run_speed*source_rate(),pace=std::hypot(v.x,v.z);
    // D08AM: with a side alone a hop goes on the way he moves; the flight does the steering.
    if(momentum_steers(f) && pace>0.5*run) {
        const MomentumAxes m=momentum_axes(v,view_yaw(),f.move_x);
        if(m.a>=0 || momentum_turns(m))dir={v.x/pace*push,v.z/pace*push};
    }
    source.share=source_jump_share(pace);source.drift_from=v;
    unsigned next=97;
    bool steered=false;                                 // the original's directional takeoff
    if(push>0) {
        dir.x/=push;dir.z/=push;
        const bool high=high_ledges_auto() && (f.held[interact] || grab_auto()) && high_ledge_ahead(dir,source_jump_height(source.share));
        const bool fast=input_running() && v.x*dir.x+v.z*dir.z>0.5*run;
        int32_t result=0,floor=0;
        const bool clear=terrain_probe(cpu,0x800797f4,dir,result,floor) && result==0;
        steered=!high && clear && (fast || !air_push_strong());
        if(steered)next=!fast?98:a==76?104:103;
        if(high || !clear || next==98)source.share=0;    // up against something: the full height, as the original
    }
    input_take_jump();
    intent=takeoff_intent=dir;movement_frame=takeoff_frame=f.sequence;intent_epoch=takeoff_epoch=f.epoch;
    had_movement=push>0;takeoff_direction=steered;takeoff_valid=true;takeoff_obstacle=false;
    flight_valid=short_fall=fall_velocity_pending=small_landing=delayed_takeoff=walk_hold=false;landing_until=0;
    if(up) {crouch_walk_release();crouch_owned=false;}
    source_pose(next);
    // D08AK6: a held jump leaves before he has settled, from where the fall's last
    // step ended. That height is part of the jump, not added to it.
    source.hover=hover;
    source.hopped=false;source.launched=next!=98;++source_jumps;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-source jump %u -> %u share=%.2f again=%d hover=%.0f\n",a,next,source.share,again,hover);
    return true;
}
// The initializer's speeds become this takeoff's: the height for its speed, and
// 1.2 times that speed (the heavy flight's reach needs it), never more than a
// running jump's. Hop after hop holds that and gains nothing.
static void source_launch_height(double native) {
    const double k=std::sqrt((source_jump_height(source.share)-source.hover)/native);source.hover=0;
    psx_mod_write_word(player+0x1f8,(uint32_t)(int32_t)std::lround((int32_t)psx_mod_read_word(player+0x1f8)*k));
}
static void source_launch() {
    if(!source.launched || !source_ground_on())return;
    source.launched=false;
    source_launch_height(source_low);
    for(uint32_t at:{0x1f4u,0x1fcu})
        psx_mod_write_word(player+at,(uint32_t)(int32_t)std::lround((int32_t)psx_mod_read_word(player+at)*source.share*source_reach));
}
// The same for the standing jump: the horizontal speed it takes along.
static Vec2 source_takeoff() {
    if(!source.launched || !source_ground_on())return {0,0};
    source.launched=false;
    source_launch_height(source_high_native);
    const Vec2 v=source.drift_from;
    const double k=1024/ground_ticks/source_rate();
    return {v.x*k,v.z*k};
}
// The ground dispatcher 0x80048410 (ra 0x8004b634), after the landing helpers
// and before this update's handler.
static void source_dispatch(CPUState* cpu,uint32_t ra,const InputFrame& f) {
    if(cpu->gpr[4]!=player || ra!=0x8004b634)return;
    unsigned a=psx_mod_read_half(player+0x60);
    // crouch_walk.inc moves him crouched, but for the update he got there in.
    if(a==178 && source.driven)return;
    const bool kneel=a==178 && source.live && crouch_owned && crouch_walk_modern();
    const bool pose=a==96 || a==105 || a==106 || a==176,bump=a==94 || a==95,gait=a==63 || (a>=72 && a<=79);
    const bool ready=source_ground_on() && f.active && (pose || bump || gait || kneel) && !f.held[original_aim] && psx_mod_read_byte(player+0x22c)==0 &&
        !(psx_mod_read_word(player)&0x20002) && !(psx_mod_read_word(player+0x224)&0x202002c1) &&
        (!psx_mod_read_word(player+0x20c) || grounded_water_modern()) &&
        (gait?movement_ready():lease_ready(true) && player_identity_ready());
    if(!ready) {source.live=false;return;}
    // A clip that ends inside an update brings the dispatcher round again for
    // the rest of it: the step is the update's, once.
    if(source.driven) {
        source.rest=true;source.gait=gait && a!=63;
        if(pose)source_write_step();
        return;
    }
    source.driven=true;
    const bool keys=(f.move_x || f.move_y) && a!=105 && a!=106;
    Vec2 dir=movement(view_yaw(),f.move_x,f.move_y);
    const double push=std::hypot(dir.x,dir.z);
    if(push>0) {dir.x/=push;dir.z/=push;}
    const int ticks=source_ticks();
    const double speed=!keys?0:push*(a==176 || kneel?crouch_walk_speed():(input_running()?source_run_speed:land_walk_speed())*source_rate());
    source_enter(keys,speed);source.landed=false;
    ++source_drives;
    // The original plays its bump for 20 fields against a wall and takes no
    // key meanwhile. The thud stays; the keys count again at once.
    if(bump) {source_stop();source_pose(63);a=63;++source_bumps;}
    if(a==96) {                                             // leaving the ground: no friction
        source_step({source.v.x*ticks/ground_ticks,source.v.z*ticks/ground_ticks});source_write_step();return;
    }
    const Vec2 moved=ground_drive(source.v,dir,speed,ticks);
    source_step(moved);
    if(pose) {source_write_step();return;}
    if(kneel) {source_glide(cpu);return;}
    const bool still=source_speed()<1;
    if(!keys && (still || source_speed()<source_stance_speed || input_jump_pending())) {
        if(a!=63) {source_pose(63);a=63;++source_stops;}
        if(still) {source_stop();return;}
    }
    if(still)return;
    wall_slide_plan(cpu,source.heading,f.held[interact]);
    const int ahead=wall_slide_ahead;
    if(wall_slide_live) {
        const double along=ground_wall_speed(source.v,wall_slide_dir,dir,speed);
        source.v={wall_slide_dir.x*along,wall_slide_dir.z*along};source.carry={0,0};
        source_step({source.v.x*ticks/ground_ticks,source.v.z*ticks/ground_ticks});++source_slides;
    } else if(ahead==1 || ahead==3 || ahead==4) {
        // Held: the original answers (mantle, push, climb, bump). Let go, or
        // still in the stance: he stands.
        if(!keys || a==63) {source_stop();if(a!=63)source_pose(63);return;}
    } else if(!keys && ahead==6) {
        // Let go near an edge: he does not slide off it.
        source_stop();if(a!=63)source_pose(63);++source_edges;return;
    }
    if(a==63 && keys) {
        // The same update as the key; the original starts on the next one.
        source_pose(input_running()?76:72);a=psx_mod_read_half(player+0x60);++source_starts;
    }
    if(a==63) {
        source_glide(cpu);return;                           // the last of a stop
    }
    source.gait=true;
}
// The walk, run and stride-end handlers' entry: their step for this update.
static bool source_handler_step(const InputFrame& f) {
    if(!source.gait)return false;
    source_write_step();
    // What a departure over an edge goes by (terrain.inc).
    stride_speed=source_speed()*1024/ground_ticks;stride_epoch=f.epoch;
    return true;
}
// A run-off leaves with the speed and direction he has, within the original
// falls' range (a walk 2048, a run 10000).
static void source_departure(Vec2& direction,double& speed,bool& slow) {
    const double n=source_speed();
    if(!source_ground_on() || n<1)return;
    direction={source.v.x/n,source.v.z/n};
    speed=std::clamp(n*1024/ground_ticks/source_rate(),2048.0,10000.0);slow=false;
}
// One update of the crouch walk: the step to try, at speed units a second.
static Vec2 source_crouch_step(Vec2 dir,double speed) {
    const double n=std::hypot(dir.x,dir.z);
    if(n>0) {dir.x/=n;dir.z/=n;}
    source_enter(speed>0,speed);source.landed=false;source.driven=true;
    source_step(ground_drive(source.v,dir,speed,source_ticks()));
    if(source_speed()<1)source_stop();
    return {double(source.dx),double(source.dz)};
}
static void source_crouch_blocked(bool x,bool z) {if(x)source.v.x=source.carry.x=0;if(z)source.v.z=source.carry.z=0;}
// The lower track's runner 0x80059db0 from the player update (see
// manual_quick_takeoff): the gait's clip keeps step with the speed, its
// footsteps too.
static void source_clip_rate(CPUState* cpu,uint32_t ra) {
    if(source.rated || !source_moving() || ra!=0x8005a3d4 || cpu->gpr[4]!=player+0x60 || cpu->gpr[5]!=player ||
       cpu->gpr[7]!=0 || cpu->gpr[6]!=weapon_update_sp-0x30 || psx_mod_read_byte(player+0x22c)!=0)return;
    const unsigned a=psx_mod_read_half(player+0x60);
    if(a<72 || a>79)return;
    const int delta=(int16_t)psx_mod_read_half(cpu->gpr[6]);
    if(delta<=0 || delta>4096)return;
    source.rated=true;
    const double pace=((a>=76)?source_run_speed:source_walk_speed)*source_rate();
    psx_mod_write_half(cpu->gpr[6],(uint16_t)std::max(1L,std::lround(delta*std::clamp(source_speed()/pace,0.4,1.25))));
}
// Air steering in the flight's own units, for dt of its ticks.
static double source_air_accel(double dt) {return source_air_accelerate*1024/ground_ticks/source_tempo*dt/(ground_ticks*source_tempo);}
static double source_air_floor() {return source_air_speed*1024/ground_ticks/source_tempo;}
// The ballistic update's entry, before every other hook there but D08Z12's.
static void source_air_time(CPUState* cpu,uint32_t ra) {
    if(cpu->gpr[4]!=player || (ra!=0x80055934 && ra!=0x80055bc4) || psx_mod_read_byte(player+0x22c)!=9)return;
    const unsigned a=psx_mod_read_half(player+0x60),dt=psx_mod_read_half(player+0xba);
    if(!dt || dt>64)return;
    if(!source_weight_on() || jetpack_flying_early() || !player_identity_ready())source.tempo=false;
    else if(a==97 || a==98 || a==103 || a==104) {
        if(!source.tempo) {source.tempo=true;source.air_carry=0;}
    }
    if(source.tempo) {
        // Over the top the higher jumps play faster still. The flight's own
        // numbers stay (landing speed, damage); only the way along is evened out.
        if(!source.falling && (int32_t)psx_mod_read_word(player+0x1f8)>=0) {
            source.falling=true;
            const double k=1/source_fall_tempo(source.share);
            for(uint32_t at:{0x1f4u,0x1fcu})psx_mod_write_word(player+at,(uint32_t)(int32_t)std::lround((int32_t)psx_mod_read_word(player+at)*k));
            if(stand.active) {stand.vx*=k;stand.vz*=k;}
            air_cap*=k;air_carry*=k;air_way={air_way.x*k,air_way.z*k};
        }
        const double heavy=source_tempo*source_rate()*(source.falling?source_fall_tempo(source.share):1);
        const bool full=source_weight_full();
        const double pace=full?source_tempo_full*source_rate():heavy;
        source.over=full?pace/heavy:0;
        // A clip that ends inside an update brings the flight round again: the
        // least step then, taken off the next update's.
        const int n=source_air_ticks(source.driven?0:source_ticks()*pace,source.air_carry);
        psx_mod_write_half(player+0xba,(uint16_t)n);++source_air_steps;
        source.air_ratio=pace;source.driven=true;
    } else {source.air_ratio=double(dt)/source_ticks();source.over=0;}
}
static const char* source_debug_json() {
    static char out[420];
    std::snprintf(out,sizeof out,"{\"ground\":%s,\"weight\":%s,\"live\":%s,\"speed\":%.0f,\"drives\":%u,\"starts\":%u,\"stops\":%u,\"slides\":%u,\"edges\":%u,\"glides\":%u,\"bumps\":%u,\"blocks\":%u,\"air_steps\":%u,\"jumps\":%u}",
        source_ground_on()?"true":"false",source_weight_on()?"true":"false",source.live?"true":"false",source_speed(),
        source_drives,source_starts,source_stops,source_slides,source_edges,source_glides,source_bumps,source_blocks,source_air_steps,source_jumps);
    return out;
}
