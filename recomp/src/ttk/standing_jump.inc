// D08AH3 and D08AH4: the standing jump 97 with a real push and a quicker arc
// (Modernized with JUMP manual only; unset or "original" is the original).
//  * DNTTK_AIR_PUSH=strong: WASD drives Duke camera-relative through the whole
//    jump, the rise included, at up to 2350 units a second, 90 percent of it
//    in 0.28 s. No key held slows him at the same rate, so Space alone still
//    lands on the spot (D08Z14).
//  * DNTTK_STANDING_JUMP=quick: the same apex in 0.34 s up and 0.38 s down.
// Original: the handler 0x80055b68 integrates the jump (0x8003ebf4, called with
// ra 0x80055bc4), sweeps the horizontal step only with Up held and only on the
// way down, and always sweeps the vertical step on its own.
// Here, at that integration's entry:
//  * the horizontal step is this file's: the same swept query (0x8007a98c) on
//    Duke's own state, the motion into a wall removed (the D08Z1 rule, without
//    its bounce, stagger or sound), and the position moved as the handler does
//    after a clear sweep. The velocity is hidden from this one integration, so
//    the handler never adds a second step.
//  * the vertical velocity handed to the original integration is the one whose
//    step is the quick arc's. The original vertical sweep, ceiling stop and
//    landing are unchanged, and the global gravity is never written.
// Both velocities read true again as soon as the handler is done, at the
// update's next step (0x80055e80), so a savestate holds the true ones; the
// next player update hook is the fallback.
// Fall damage goes by the vertical speed. Below the takeoff height the quick
// fall holds its speed (19300, well under the 23665 that hurts) until a normal
// fall from the same jump would be as fast, then follows that: a long drop
// ends at the speed, and with the damage, it always had. A long drop leaves 97
// for the fall 108; the arc and the push go on through it.
static bool stand_setting(const char* name,const char* value) {
    const char* v=ttk_live_env(name);
    return v && !std::strcmp(v,value) && input_modernized() && manual_jump();
}
static bool air_push_strong() {return stand_setting("DNTTK_AIR_PUSH","strong");}
static bool standing_jump_quick() {return stand_setting("DNTTK_STANDING_JUMP","quick");}
static constexpr double stand_push_pace=1760.0*1024/stand_ticks,stand_push_t90=0.20;
static constexpr double stand_clip_out=128;                     // as wall_separation (D08Z1)
static PSX_RL_OBJ struct {
    bool active,push,quick,arced,hidden,high;   // hidden: the velocities are to be put back; high: D08AH8's; arced: this update's step was the quick arc's
    unsigned idle;                   // player updates without the integration
    double vx,vz,cx,cz;              // horizontal velocity, and the part of a unit not moved yet
    double vy;                       // the arc's vertical velocity
    int32_t expect;                  // what the original integration leaves in +0x1f8
    double y0;                       // takeoff height (+8)
    uint64_t loads;
} stand;
PSX_RL_COPY(stand)
static PSX_RL uint64_t stand_loads_seen;
PSX_RL_COPY(stand_loads_seen)
static PSX_RL unsigned stand_starts,stand_pushes,stand_clips,stand_blocks,stand_arcs,stand_releases,stand_adopts;
PSX_RL_COPY(stand_starts) PSX_RL_COPY(stand_pushes) PSX_RL_COPY(stand_clips) PSX_RL_COPY(stand_blocks)
PSX_RL_COPY(stand_arcs) PSX_RL_COPY(stand_releases) PSX_RL_COPY(stand_adopts)
// Gravity and terminal speed as 0x8003ebf4 reads them.
static double stand_gravity() {
    const int64_t x=(int64_t)(int32_t)((uint32_t)psx_mod_read_half(0x800c3d1a)<<20);
    return std::max(1.0,(double)(((x*0x1f11a4a5)>>32)>>20));
}
static StandArc stand_arc() {return {stand_gravity()};}
static bool stand_push_owned() {return stand.active && stand.push;}
static bool stand_high_owned() {return stand.active && stand.high;}
// This update's vertical velocity on the normal arc (terrain.inc's takeoff
// rules are written for it).
static int32_t stand_native_vy() {
    const int32_t vy=(int32_t)psx_mod_read_word(player+0x1f8);
    return stand.active && stand.quick?(int32_t)std::lround(stand_arc().normal_speed(vy,(int32_t)psx_mod_read_word(player+8)-stand.y0)):vy;
}
// Another jump or handler takes over: back on the normal arc from here.
static void stand_jump_release() {
    if(!stand.active)return;
    if(stand.quick && psx_mod_read_byte(player+0x22c)==9) {
        psx_mod_write_word(player+0x1f8,(uint32_t)stand_native_vy());++stand_releases;
    }
    stand.active=false;
}
static void stand_jump_begin(double vx,double vz,bool push) {
    stand={};
    stand.push=push || air_push_strong();stand.quick=standing_jump_quick();
    if(!stand.push && !stand.quick)return;
    stand.active=true;stand.loads=psx_mod_savestate_loads();momentum_begin({vx,vz});
    stand.vx=vx;stand.vz=vz;stand.y0=(int32_t)psx_mod_read_word(player+8);
    const int32_t vy=(int32_t)psx_mod_read_word(player+0x1f8);
    stand.vy=stand.quick && vy<0?vy*stand_arc().rise_speed()/stand_launch:vy;
    if(stand.push) {
        psx_mod_write_word(player+0x1f4,(uint32_t)(int32_t)std::lround(vx));
        psx_mod_write_word(player+0x1fc,(uint32_t)(int32_t)std::lround(vz));
    }
    if(stand.quick)psx_mod_write_word(player+0x1f8,(uint32_t)(int32_t)std::lround(stand.vy));
    stand.expect=(int32_t)std::lround(stand.vy);
    ++stand_starts;
}
// A savestate made inside a standing jump: the quick arc's vertical speed and
// the push's horizontal one are not the original's. Pick both up again, or,
// with a setting off by now (Vanilla too), put him on the normal arc with the
// original's own speed.
static constexpr double stand_native_drift=2730;
static void stand_jump_adopt() {
    stand.active=false;
    if(psx_mod_read_half(player+0x60)!=97 || psx_mod_read_byte(player+0x22c)!=9)return;
    const double t=(int32_t)psx_mod_read_word(player+0x200),v=(int32_t)psx_mod_read_word(player+0x1f8);
    const StandArc arc=stand_arc();const StandPhase phase=stand_phase(arc,t,v);
    const double vx=(int32_t)psx_mod_read_word(player+0x1f4),vz=(int32_t)psx_mod_read_word(player+0x1fc),pace=std::hypot(vx,vz);
    const bool quick=phase==StandPhase::quick || phase==StandPhase::hold;
    // D08AH8's jump has the push without the setting.
    const bool push=air_push_strong() || (pace>stand_native_drift+200 && stand_setting("DNTTK_HIGH_LEDGES","auto"));
    if(!push && pace>stand_native_drift) {
        psx_mod_write_word(player+0x1f4,(uint32_t)(int32_t)std::lround(vx*stand_native_drift/pace));
        psx_mod_write_word(player+0x1fc,(uint32_t)(int32_t)std::lround(vz*stand_native_drift/pace));
    }
    if(!quick && !push)return;
    stand={};stand.active=true;stand.quick=quick;stand.push=push;stand.loads=psx_mod_savestate_loads();
    stand.vx=vx;stand.vz=vz;stand.vy=v;stand.expect=(int32_t)v;
    stand.y0=(int32_t)psx_mod_read_word(player+8)-(quick?stand_phase_below(arc,phase,t,v):0);
    ++stand_adopts;
    if(quick && !standing_jump_quick()) {
        psx_mod_write_word(player+0x1f8,(uint32_t)stand_native_vy());++stand_releases;
        stand.quick=false;stand.vy=stand.expect=(int32_t)psx_mod_read_word(player+0x1f8);
        if(!push)stand.active=false;
    }
}
static void air_draw_loaded();                                      // air_draw.inc
static void grab_loaded();                                          // air_grab.inc
// The first player code after a savestate load, in any profile.
static void motion_loaded() {
    const uint64_t loads=psx_mod_savestate_loads();
    if(loads==stand_loads_seen)return;
    stand_loads_seen=loads;
    grab_loaded();air_draw_loaded();stand_jump_adopt();
}
static void stand_wall_note(Vec2 heading);                          // air_grab.inc
static double stand_pace() {return source_takeoffs()?stand_push_pace*source_push:stand_push_pace;}   // no wind-up: the push starts sooner; less of it keeps the reach (D08AK3)
// D08AM: one step of the push, and of the way he means to go beside it.
static Vec2 stand_drive(Vec2 v,const InputFrame& f,bool drive,double secs,bool brake) {
    if(momentum_keep())momentum_check(v);
    const Vec2 way=air_way;
    auto step=[&](Vec2 u) {
        const Vec2 wish=!drive?Vec2{0,0}:momentum_steers(f)?momentum_wish(way,view_yaw(),f.move_x,f.move_y,stand_pace()):movement(view_yaw(),f.move_x,f.move_y);
        return air_drive(u,wish,stand_pace(),stand_push_t90,secs,brake);
    };
    if(momentum_keep())air_way=step(air_way);
    return step(v);
}
// D08AH11 (air_grab.inc): under a ladder that hangs over him, no farther toward it than room until his hands are there.
static PSX_RL_OBJ struct {bool on;Vec2 toward;double room;} stand_under;
PSX_RL_COPY(stand_under)
// The horizontal step of one update of 97: swept, clipped, applied.
static void stand_jump_push(CPUState* cpu,const InputFrame& f,int dt) {
    const bool drive=f.active && !f.held[original_aim] && (f.move_x || f.move_y);
    Vec2 v=stand_drive({stand.vx,stand.vz},f,drive,dt/stand_ticks,stand.high || !source_weight_on());
    if(!drive && std::hypot(v.x,v.z)<120)v={0,0};
    if(stand_under.on) {
        const double into=v.x*stand_under.toward.x+v.z*stand_under.toward.z,over=into-std::max(0.0,stand_under.room*1024/dt);
        if(into>0 && over>0) {v.x-=over*stand_under.toward.x;v.z-=over*stand_under.toward.z;}
    }
    const Vec2 before=v;
    static uint32_t saved[0x8a4/4];
    for(unsigned i=0;i<0x8a4/4;++i)saved[i]=psx_mod_read_word(player+4*i);
    auto restore=[&]{for(unsigned i=0;i<0x8a4/4;++i)if(psx_mod_read_word(player+4*i)!=saved[i])psx_mod_write_word(player+4*i,saved[i]);};
    bool clear=false,wall=false;
    for(int pass=0;pass<4 && !clear;++pass) {
        const double mx=v.x*dt/1024+stand.cx,mz=v.z*dt/1024+stand.cz;
        const int dx=(int)std::lround(mx),dz=(int)std::lround(mz);
        if(!dx && !dz) {stand.cx=mx;stand.cz=mz;clear=true;break;}
        psx_mod_write_half(player+0xfc,(uint16_t)(int16_t)dx);psx_mod_write_half(player+0xfe,0);
        psx_mod_write_half(player+0x100,(uint16_t)(int16_t)dz);
        int32_t result=0;
        if(!original_call(cpu,0x8007a98c,0,&result)) {restore();v={0,0};break;}
        if(result==0) {
            psx_mod_write_word(player+4,saved[1]+(uint32_t)dx);psx_mod_write_word(player+12,saved[3]+(uint32_t)dz);
            stand.cx=mx-dx;stand.cz=mz-dz;clear=true;++stand_pushes;break;
        }
        const double nx=(int32_t)psx_mod_read_word(player+0x194),nz=(int32_t)psx_mod_read_word(player+0x19c),n=std::hypot(nx,nz);
        restore();stand.cx=stand.cz=0;
        if(result!=1 || n<64)break;                 // a floor, a ceiling: this update only the vertical step
        const double into=(v.x*nx+v.z*nz)/n;
        const double out=into<=-stand_clip_out?stand_clip_out-into:stand_clip_out*(2+2*pass);
        v.x+=out*nx/n;v.z+=out*nz/n;wall=true;++stand_clips;
    }
    if(!clear) {v={0,0};++stand_blocks;}
    if(wall && before.x*before.x+before.z*before.z>200*200)stand_wall_note(before);
    stand.vx=v.x;stand.vz=v.z;
}
// The vertical velocity to hand to the original integration.
static void stand_jump_arc(int dt) {
    const StandArc arc=stand_arc();
    bool normal=false;
    const double moved=arc.step(stand.vy,(int32_t)psx_mod_read_word(player+8)-stand.y0,dt,normal);
    // The original adds its own gravity to what it is given.
    const int32_t given=(int32_t)std::lround(moved/dt-arc.g*dt/2);
    psx_mod_write_word(player+0x1f8,(uint32_t)given);
    stand.expect=(int32_t)std::min(stand_terminal,given+arc.g*dt);
    stand.hidden=true;++stand_arcs;
    if(normal)stand.quick=false;     // as fast as a normal fall from here on: the original goes on alone
}
static void high_ledge_takeoff(CPUState* cpu,const InputFrame& f);   // high_ledge.inc
static Vec2 source_takeoff();                                          // source_move.inc
// Entry of 0x8003ebf4, after ttk.modern.controls' own hook and before the wall
// slide's (jump_walls.inc).
static void stand_jump_entry(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    if(cpu->gpr[4]==player && !guest_busy)motion_loaded();
    if(cpu->gpr[4]!=player || (ra!=0x80055bc4 && ra!=0x80055934) || guest_busy || !input_modernized() ||
       psx_mod_read_byte(player+0x22c)!=9)return;
    if(!identity())return;
    const auto& f=input_snapshot(Context::Gameplay);
    const unsigned animation=psx_mod_read_half(player+0x60),dt=psx_mod_read_half(player+0xba);
    const bool special=(psx_mod_read_word(player)&0x20002) || (psx_mod_read_word(player+0x224)&0x20000200);
    // The launch: the flight timer the jump initializer cleared. (Mode 9 after
    // 0 can last two updates.)
    const bool launch=psx_mod_read_byte(player+0x22d)==0 && !psx_mod_read_word(player+0x200);
    if(ra==0x80055bc4 && animation==97 && launch) {
        stand.active=false;
        const Vec2 along=source_takeoff();
        if(!special)stand_jump_begin(along.x,along.z,false);
    } else if(ra==0x80055934 && launch) {
        stand.active=false;
        if(!special)high_ledge_takeoff(cpu,f);
    }
    if(!stand.active || !dt || dt>64)return;
    stand.idle=0;
    // A ceiling stop, or anything else that wrote the vertical speed.
    const int32_t vy=(int32_t)psx_mod_read_word(player+0x1f8);
    if(vy!=stand.expect) {stand.vy=vy;stand.expect=vy;}
    if(stand.push && !special) {
        if(ra==0x80055bc4) {
            stand_jump_push(cpu,f,int(dt));
            psx_mod_write_word(player+0x1f4,0);psx_mod_write_word(player+0x1fc,0);stand.hidden=true;
        } else if(animation==108 && !short_fall) {
            // The fall after a long drop: the original handler sweeps it.
            const bool drive=f.active && !f.held[original_aim] && (f.move_x || f.move_y);
            const Vec2 v=stand_drive(flight_velocity(),f,drive,dt/stand_ticks,!source_weight_on());
            psx_mod_write_word(player+0x1f4,(uint32_t)(int32_t)std::lround(v.x));
            psx_mod_write_word(player+0x1fc,(uint32_t)(int32_t)std::lround(v.z));
        }
    }
    stand.arced=stand.quick;
    if(stand.quick)stand_jump_arc(int(dt));
}
// The handler is done: the velocities read true again (0x80055e80, the
// player update's step right after it).
static PSX_RL unsigned stand_reveals,stand_late;
PSX_RL_COPY(stand_reveals) PSX_RL_COPY(stand_late)
static void stand_jump_reveal() {
    if(!stand.active || !stand.hidden || psx_mod_savestate_loads()!=stand.loads || psx_mod_read_byte(player+0x22c)!=9)return;
    stand.hidden=false;++stand_reveals;
    if(stand.push && psx_mod_read_half(player+0x60)==97) {
        psx_mod_write_word(player+0x1f4,(uint32_t)(int32_t)std::lround(stand.vx));
        psx_mod_write_word(player+0x1fc,(uint32_t)(int32_t)std::lround(stand.vz));
    }
    const int32_t vy=(int32_t)psx_mod_read_word(player+0x1f8);
    if(stand.arced && std::abs(vy-stand.expect)<=2) {
        stand.expect=(int32_t)std::lround(stand.vy);psx_mod_write_word(player+0x1f8,(uint32_t)stand.expect);
    } else stand.vy=stand.expect=vy;
}
// Once per player update, first of the airborne helpers (0x8005a210).
static void stand_jump_update() {
    if(!stand.active)return;
    if(psx_mod_savestate_loads()!=stand.loads || psx_mod_read_byte(player+0x22c)!=9) {stand.active=false;return;}
    if(stand.hidden) {++stand_late;stand_jump_reveal();}
    if(++stand.idle>2)stand_jump_release();
}
static const char* stand_jump_debug_json() {
    static char buffer[320];
    std::snprintf(buffer,sizeof buffer,"{\"push\":%s,\"quick\":%s,\"active\":%s,\"starts\":%u,\"pushes\":%u,\"clips\":%u,\"blocks\":%u,\"arcs\":%u,\"releases\":%u,\"adopts\":%u,\"reveals\":%u,\"late\":%u}",
        air_push_strong()?"true":"false",standing_jump_quick()?"true":"false",stand.active?"true":"false",stand_starts,stand_pushes,stand_clips,stand_blocks,
        stand_arcs,stand_releases,stand_adopts,stand_reveals,stand_late);
    return buffer;
}
