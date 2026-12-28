// D35I2: the new wall climb (note 232), one climb for every climbable wall.
// The pose is the ladder's two strokes in the wall's X frame
// (tools/local/ttk_wall_climb.py, host clip 71 in ttk-anim.pack): wall_climb_keys
// keys spaced evenly over the cycle's rise. wall_climb_dispatch advances
// wall_climb_phase by the distance Duke actually climbs, so the pose follows
// distance, not time: the holding hand stays on the frame at any pace, the
// pose waits when Duke stops, and the climb down is the cycle backwards.
// Written at 0x800411b8 after every channel blend, as the other host poses;
// eased in and out over wall_climb_ease updates around the native mounts,
// catches and exits. Modernized with the modern wall motion only.
static constexpr unsigned wall_climb_up_clip=71,wall_climb_side_clip=72,wall_climb_keys=32,wall_climb_ease=4;
static constexpr double wall_climb_cycle=518.0;        // ttk_wall_climb.py: strokes 299 + 219
static constexpr double wall_climb_side_cycle=340.0;   // ttk_wall_climb.py STYLES[STYLE] step (D, swing)
static PSX_RL double wall_climb_side_w;   // wall_climb_w is in wall_climb.inc
PSX_RL_COPY(wall_climb_side_w)
// The pose between the two keys around phase in a cycle of a host clip.
static bool wall_climb_sample(unsigned clip,double phase,double cycle,std::array<CrouchQuat,17>& out,uint32_t& mask) {
    uint32_t first,count;
    if(!ttk::anim_extra_clip(clip,first,count) || count!=wall_climb_keys+1)return false;
    phase=std::fmod(phase,cycle);
    if(phase<0)phase+=cycle;
    const double at=phase/cycle*wall_climb_keys;
    const unsigned k0=unsigned(at)%wall_climb_keys,k1=(k0+1)%wall_climb_keys;
    const double f=at-std::floor(at);
    std::array<std::array<int32_t,4>,32> a{},b{};uint32_t ma=0,mb=0;
    if(!crouch_frame_quats(first+1+k0,a,ma) || !crouch_frame_quats(first+1+k1,b,mb))return false;
    mask=ma&mb;
    for(unsigned j=0;j<=16;++j) if(mask>>j&1)
        out[j]=crouch_slerp(crouch_qnorm({double(a[j][0]),double(a[j][1]),double(a[j][2]),double(a[j][3])}),
                            crouch_qnorm({double(b[j][0]),double(b[j][1]),double(b[j][2]),double(b[j][3])}),f);
    return true;
}
static PSX_RL unsigned wall_climb_writes,wall_climb_missing,wall_climb_armed;
PSX_RL_COPY(wall_climb_writes) PSX_RL_COPY(wall_climb_missing) PSX_RL_COPY(wall_climb_armed)
static bool wall_climb_pose_wanted() {
    const char* compare=std::getenv("DNTTK_WALL_MOTION");
    if(compare && !std::strcmp(compare,"original"))return false;
    return input_modern_controls() && !psx_mod_replay_active() && wall_climb_state();
}
static void wall_climb_pose(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    const bool want=wall_climb_pose_wanted();
    wall_climb_w=std::clamp(wall_climb_w+(want?1.0:-1.0)/wall_climb_ease,0.0,1.0);
    if(wall_climb_w<=0) {if(!want){wall_climb_phase=wall_climb_side_phase=0;wall_climb_last_axis=0;wall_climb_side_w=0;}return;}
    const uint32_t desc=duke_model();
    std::array<CrouchQuat,17> up{},side{};uint32_t mu=0,ms=0;
    if(!desc || !wall_climb_sample(wall_climb_up_clip,wall_climb_phase,wall_climb_cycle,up,mu)) {++wall_climb_missing;return;}
    // The shimmy takes over while Duke last moved only sideways (eased over
    // wall_climb_ease updates both ways); a diagonal climbs.
    const bool side_ok=wall_climb_sample(wall_climb_side_clip,wall_climb_side_phase,wall_climb_side_cycle,side,ms);
    wall_climb_side_w=std::clamp(wall_climb_side_w+(side_ok && wall_climb_last_axis==2?1.0:-1.0)/wall_climb_ease,0.0,1.0);
    const double sw=wall_climb_side_w*wall_climb_side_w*(3-2*wall_climb_side_w);
    const double w=wall_climb_w*wall_climb_w*(3-2*wall_climb_w);
    // A sidearm out on the wall (D08J6A) owns the gun arm (ROT 13-15, its own
    // channel), and climb_aim.inc aims it and turns the chest at composition:
    // the pose leaves that arm to them, or the gun pointed up the frame.
    const bool armed=climb_weapon_ready();
    if(armed)++wall_climb_armed;
    for(unsigned j=0;j<=16;++j) {
        if(!(mu>>j&1))continue;
        if(armed && j>=13 && j<=15)continue;
        const uint32_t r=crouch_joint_record(desc,j);
        if(!r)continue;
        const CrouchQuat target=(sw>0 && (ms>>j&1))?crouch_slerp(up[j],side[j],sw):up[j];
        crouch_record_write(r,crouch_slerp(crouch_record_q(r),target,w));
    }
    ++wall_climb_writes;
}
