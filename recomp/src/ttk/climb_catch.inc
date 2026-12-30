// D35I3 - climb straight from the catch on climbing walls, poles and chains
// (Modernized, LADDER CLIMBING MODERN, as D08J10 does for plain ladders;
// Classic and Vanilla keep the original). Measured offscreen (note 623), W
// held, fields at 60 a second from the catch to the first climb step:
//  * walls: the jump catch 147/148, then the transfer 155 (about 35 fields)
//    into the wall idle 199: 65-70; from the floor the mount 197: 74;
//  * poles and chains: 147/148, the transfer 154 (about 24 fields) into the
//    hang-climb 194: 53-56; from the floor the mount 191: 90;
//  * Modern ladders (D08J10): 10-18.
// The catch's thud (about 230 units down as the hands take the weight, 11-14
// fields) is the same on every surface and stays. Then, as on ladders:
//  * a catch hands over once the swing bottoms out (the root stops going down,
//    from the second update; at most DNTTK_LADDER_CATCH_MAX updates). A wall
//    goes to its idle 198 where Duke hangs (the catch already holds him on the
//    climbing line, about 230 from the panel, where 155 leaves him too), and
//    the D35I2 climb moves him from there. A pole or chain goes to the climb
//    step 194 (the rest 192 when W is not held), lifted to where the
//    original's climb would have started: 74 below the catch height after the
//    running catch 148, 117 above it after the standing catch 147 (both
//    measured the same on a pole and a chain). Only ever up.
//  * a mount from the floor converts on its first update, before a frame is
//    drawn: a wall into 198, a pole or chain into 194, which lifts him (the
//    original places him on the pole from his heading every update).
//  * the wall idle's first update moves Duke onto its own resting line in one
//    step (55-95 units toward the wall measured here; the original's corner
//    hand-off snaps 170): the host spreads that step over the settle updates,
//    so the original still chooses the line and nothing jumps.
// Not changed: the D08J5 pole top mount (154 from E at the top, pole_mount),
// D36S's corner hand-off (207/210 on a wall), the step-offs and exits.
static constexpr unsigned climb_wall_idle=198,climb_pole_step=194,climb_pole_rest=192;
static PSX_RL unsigned climb_catch_last_mode;
PSX_RL_COPY(climb_catch_last_mode)
static PSX_RL_OBJ struct {uint32_t object;int32_t y,y0;unsigned ticks,clip;} climb_catch;
PSX_RL_COPY(climb_catch)
static PSX_RL_OBJ struct {bool active;double dy,done;unsigned ticks,updates;} climb_ease;
PSX_RL_COPY(climb_ease)
// The wall idle's placement step, spread out: stage 0 waits for it (one
// update), then the step is taken back and given again over the settle.
// Run at 0x800411b8 (after the animation runner, before the model build), so
// the step is measured and spread before any frame shows it (a hand-over made
// in that hook itself is measured at the next update's).
static PSX_RL_OBJ struct {bool active;unsigned stage,ticks,updates;int32_t x0,z0;double dx,dz,offx,offz;} climb_follow; PSX_RL_COPY(climb_follow)
static PSX_RL unsigned climb_wall_catches,climb_wall_mounts,climb_pole_catches,climb_pole_mounts,climb_late_mounts;
PSX_RL_COPY(climb_wall_catches) PSX_RL_COPY(climb_wall_mounts) PSX_RL_COPY(climb_pole_catches)
PSX_RL_COPY(climb_pole_mounts) PSX_RL_COPY(climb_late_mounts)
static bool climb_wall_object(uint32_t flags) {return (flags&0x700u)==0x100u;}
static bool climb_catch_enabled() {
    if(!ladder_climbing_modern() || !player_identity_ready() || mount.active || pole_mount.active)return false;
    return true;
}
// The wall climb needs the modern wall motion (wall_climb.inc) to move Duke
// from the idle; without it the original's own transfer stays.
static bool climb_wall_enabled() {
    const char* compare=std::getenv("DNTTK_WALL_MOTION");
    return input_modern_controls() && !(compare && !std::strcmp(compare,"original"));
}
static void climb_trace(const char* what,uint32_t object) {
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-climb-catch %s object=%08x y=%d\n",what,object,(int32_t)psx_mod_read_word(player+8));
}
static void climb_set_clip(unsigned clip) {
    psx_mod_write_byte(player+0x22c,3);psx_mod_write_byte(player+0x22d,3);
    psx_mod_write_half(player+0x60,clip);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    for(uint32_t v:{0x1f4u,0x1f8u,0x1fcu})psx_mod_write_word(player+v,0);
}
static bool climb_w_held() {
    const auto& f=input_snapshot(Context::Gameplay);
    return f.active && f.move_y>0;
}
static unsigned climb_settle_updates() {return unsigned(ladder_env_long("DNTTK_LADDER_SETTLE",ladder_entry_keys,1,30));}
// Ease the height by dy over the settle, on top of whatever the climb itself
// does (in steps, as ladder_settle_write).
static void climb_ease_start(double dy) {climb_ease={true,dy,0,0,climb_settle_updates()};}
static bool climb_wall_easing() {return climb_follow.active;}   // air_grab.inc
static void climb_follow_update() {
    auto& m=climb_follow;
    if(!m.active)return;
    if(psx_mod_read_byte(player+0x22c)!=3 || !identity() || !wall_climb_state()) {m.active=false;return;}
    const int32_t x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    if(m.stage==0) {
        m.dx=x-m.x0;m.dz=z-m.z0;m.stage=1;
        if(std::hypot(m.dx,m.dz)<4 || std::hypot(m.dx,m.dz)>400) {m.active=false;return;}
    }
    ++m.ticks;
    const double u=std::min(1.0,double(m.ticks-1)/m.updates),keep=1-u*u*(3-2*u);
    const double ox=-m.dx*keep,oz=-m.dz*keep;
    psx_mod_write_word(player+4,x+int32_t(std::lround(ox-m.offx)));
    psx_mod_write_word(player+12,z+int32_t(std::lround(oz-m.offz)));
    m.offx=std::lround(ox-m.offx)+m.offx;m.offz=std::lround(oz-m.offz)+m.offz;
    if(keep<=0)m.active=false;
}
static void climb_ease_update() {
    auto& m=climb_ease;
    if(!m.active)return;
    if(psx_mod_read_byte(player+0x22c)!=3 || !identity()) {m.active=false;return;}
    ++m.ticks;
    const double u=std::min(1.0,double(m.ticks)/m.updates),e=u*u*(3-2*u);
    const double step=std::lround(m.dy*e)-m.done;
    if(step){psx_mod_write_word(player+8,(int32_t)psx_mod_read_word(player+8)+int32_t(step));m.done+=step;}
    if(m.ticks>=m.updates)m.active=false;
}
static void climb_wall_hand_over(uint32_t object,bool mount) {
    climb_set_clip(climb_wall_idle);
    wall_last_direction=99;   // the wall dispatch picks the stroke afresh
    climb_follow={true,0,0,climb_settle_updates(),(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+12),0,0,0,0};
    if(mount){++climb_wall_mounts;climb_trace("wall-mount",object);}
    else {++climb_wall_catches;climb_trace("wall-catch",object);}
}
static void climb_pole_hand_over(uint32_t object,double dy,bool mount) {
    psx_mod_write_half(player+0x180,0);psx_mod_write_word(player+0x1c4,0);
    climb_set_clip(climb_w_held()?climb_pole_step:climb_pole_rest);
    if(dy)climb_ease_start(dy);
    if(mount){++climb_pole_mounts;climb_trace("pole-mount",object);}
    else {++climb_pole_catches;climb_trace("pole-catch",object);}
}
// A mount from the floor, on its first update (mode 8 after the floor).
static bool climb_mount_convert(unsigned a,unsigned mode,unsigned last) {
    if(mode!=8 || last!=0)return false;
    const uint32_t object=psx_mod_read_word(player+0x17c);
    const uint32_t flags=object_type_flags(object);
    if(a==197 && climb_wall_object(flags) && climb_wall_enabled()) {climb_wall_hand_over(object,true);return true;}
    if(a==191 && pole_object(flags)) {climb_pole_hand_over(object,0,true);return true;}
    return false;
}
// Once per player update, at 0x8005a210 next to ladder_entry_update.
static void climb_catch_update() {
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c),last=climb_catch_last_mode;
    climb_catch_last_mode=mode;
    climb_ease_update();
    const uint32_t object=psx_mod_read_word(player+0x17c);
    const bool catching=mode==3 && (a==147 || a==148);
    if(!catching)climb_catch={0,0,0,0,0};
    if(!climb_catch_enabled())return;
    if(climb_mount_convert(a,mode,last))return;
    if(!catching)return;
    const uint32_t flags=object_type_flags(object);
    const bool wall=climb_wall_object(flags) && climb_wall_enabled(),pole=pole_object(flags);
    if(!wall && !pole)return;
    const int32_t y=(int32_t)psx_mod_read_word(player+8)-grab_pull_height();
    if(climb_catch.object!=object) {climb_catch={object,y,y,0,a};return;}
    ++climb_catch.ticks;
    // Down is +y. The swing has bottomed out once the root stops going down.
    const bool rising=climb_catch.ticks>=2 && y<=climb_catch.y;
    climb_catch.y=y;
    if(!rising && climb_catch.ticks<unsigned(ladder_env_long("DNTTK_LADDER_CATCH_MAX",10,1,40)))return;
    if(wall)climb_wall_hand_over(object,false);
    else {
        const double target=climb_catch.y0+(climb_catch.clip==147?-117:74);
        climb_pole_hand_over(object,std::clamp(target-y,-300.0,0.0),false);
    }
    climb_catch={0,0,0,0,0};
}
// The original sets the mounts after the animation update, so the update hook
// would see them one update late, after a frame drawn in the mount's first
// pose. Checked again at 0x800411b8 (before the model build), as
// ladder_entry_late.
static void climb_catch_late(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    climb_follow_update();
    if(climb_catch_last_mode!=0)return;
    const unsigned a=psx_mod_read_half(player+0x60);
    if((a!=197 && a!=191) || !climb_catch_enabled())return;
    if(climb_mount_convert(a,psx_mod_read_byte(player+0x22c),0)) {climb_catch_last_mode=3;++climb_late_mounts;}
}
static const char* pole_climb_debug_json();
static const char* climb_exit_debug_json();
static const char* climb_catch_debug_json() {
    static char buffer[640];
    std::snprintf(buffer,sizeof buffer,"{\"wall_catch\":%u,\"wall_mount\":%u,\"pole_catch\":%u,\"pole_mount\":%u,\"late\":%u,\"ease\":%s,\"follow\":%s,\"pole_climb\":%s,\"climb_exit\":%s}",
        climb_wall_catches,climb_wall_mounts,climb_pole_catches,climb_pole_mounts,climb_late_mounts,climb_ease.active?"true":"false",climb_follow.active?"true":"false",pole_climb_debug_json(),climb_exit_debug_json());
    return buffer;
}
