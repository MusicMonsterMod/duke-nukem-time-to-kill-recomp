// D35I4: the pole and chain climb at ladder pace (Modernized, LADDER CLIMBING
// MODERN; job D35I4, note 624). The original hang-climb 194/195 rises about
// 640 units a second, the ladder about 740. The original handler still owns
// the climb (its strokes, sounds, the top exit, the step-off, letting go);
// the host
//  * adds pole_ladder_pace - 1 of the height the original moved Duke this
//    update, up or down (about 3 units an update), measured from where the
//    host left him, so the climb runs at ladder pace;
//  * writes the authored pose (tools/local/ttk_pole_climb.py style A, chosen
//    by the user: hand over hand, the feet pinching the pole; host clip 73 in
//    ttk-anim.pack) between the two nearest keys of a phase that follows the
//    distance Duke actually climbs, so the holding hand stays on the pole at
//    any pace, the pose waits when he stops and climbing down plays the
//    cycle backwards. Written at 0x800411b8 after every channel blend, eased
//    in and out over wall_climb_ease updates around the catches, mounts and
//    exits; a sidearm out on the pole (D08J6A) keeps its arm.
// Developer: DNTTK_POLE_CLIMB=original keeps the original climb; DNTTK_POLE_PACE
// overrides the pace multiplier.
static constexpr unsigned pole_climb_clip=73;
static constexpr double pole_climb_cycle=518.0;   // ttk_pole_climb.py: the ladder strokes 299 + 219
static PSX_RL double pole_climb_w,pole_climb_phase;
PSX_RL_COPY(pole_climb_w) PSX_RL_COPY(pole_climb_phase)
static PSX_RL_OBJ struct {bool valid;uint32_t object;int32_t y;} pole_pace_last;
PSX_RL_COPY(pole_pace_last)
static PSX_RL unsigned pole_climb_writes,pole_climb_missing,pole_pace_steps;
PSX_RL_COPY(pole_climb_writes) PSX_RL_COPY(pole_climb_missing) PSX_RL_COPY(pole_pace_steps)
static bool pole_climb_wanted() {
    const char* compare=std::getenv("DNTTK_POLE_CLIMB");
    if(compare && !std::strcmp(compare,"original"))return false;
    if(!ladder_climbing_modern() || psx_mod_replay_active())return false;
    const unsigned a=psx_mod_read_half(player+0x60);
    return psx_mod_read_byte(player+0x22c)==3 && a>=192 && a<=195 &&
        pole_object(object_type_flags(psx_mod_read_word(player+0x17c)));
}
// Once per player update at 0x8005a210, after climb_catch_update.
static void pole_pace_update() {
    static const double pace=[]{const char* t=std::getenv("DNTTK_POLE_PACE");const double v=t?std::atof(t):0;return v>0?v:740.0/640.0;}();
    const uint32_t object=psx_mod_read_word(player+0x17c);
    int32_t y=(int32_t)psx_mod_read_word(player+8);
    if(!pole_climb_wanted() || !identity() || climb_ease.active) {pole_pace_last={false,0,y};return;}
    if(pole_pace_last.valid && pole_pace_last.object==object) {
        const int32_t moved=y-pole_pace_last.y;
        // One update of the climb is about 21 units; anything larger is a
        // placement (a mount, a step-off), not the climb.
        if(moved && std::abs(moved)<=64) {
            const int32_t extra=int32_t(std::lround(moved*(pace-1)));
            if(extra) {y+=extra;psx_mod_write_word(player+8,uint32_t(y));++pole_pace_steps;}
            pole_climb_phase-=moved+extra;   // up is -y
        }
    }
    pole_pace_last={true,object,y};
}
static void pole_climb_pose(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    const bool want=pole_climb_wanted();
    pole_climb_w=std::clamp(pole_climb_w+(want?1.0:-1.0)/wall_climb_ease,0.0,1.0);
    if(pole_climb_w<=0) {if(!want)pole_climb_phase=0;return;}
    const uint32_t desc=duke_model();
    std::array<CrouchQuat,17> q{};uint32_t mask=0;
    if(!desc || !wall_climb_sample(pole_climb_clip,pole_climb_phase,pole_climb_cycle,q,mask)) {++pole_climb_missing;return;}
    const double w=pole_climb_w*pole_climb_w*(3-2*pole_climb_w);
    const bool armed=climb_weapon_ready();
    for(unsigned j=0;j<=16;++j) {
        if(!(mask>>j&1) || (armed && j>=13 && j<=15))continue;
        const uint32_t r=crouch_joint_record(desc,j);
        if(!r)continue;
        crouch_record_write(r,crouch_slerp(crouch_record_q(r),q[j],w));
    }
    ++pole_climb_writes;
}
static const char* pole_climb_debug_json() {
    static char buffer[192];
    std::snprintf(buffer,sizeof buffer,"{\"w\":%.2f,\"phase\":%.0f,\"writes\":%u,\"missing\":%u,\"pace_steps\":%u}",
        pole_climb_w,pole_climb_phase,pole_climb_writes,pole_climb_missing,pole_pace_steps);
    return buffer;
}
