// D12G the crouched kick in third person (documentation note 686): the
// kneeling boot, clip 53, while the crouch walk owns Duke (CROUCH MODERN).
// - The left leg kicks as standing (tp_kick.inc: times, hits, sound, chain).
// - The hips turn about the right hip joint, so a kneeling Duke's right leg does
//   not move at all: its world pose is the live one and the pelvis is shifted
//   by the difference (hop.shift, added in hop_root). Presentation only.
// - Moving, the right boot steps under the kick and stays on its floor point
//   (tp_kick_hop.inc), at the crouch's full pace, in any direction.
// - The crouch walk leans the chest over the knees; it comes up for the kick so
//   the leg clears it. Arms and head keep their world directions, so the aim
//   does not move. Firing, the aim owns the chest: its lean is eased instead
//   (tp_low_lean, crouch_walk.inc).
static constexpr double tp_low_raise=46,tp_low_up=90,tp_low_down=130;   // degrees, ms
static PSX_RL_OBJ HopV tp_cancel_shift;
PSX_RL_COPY(tp_cancel_shift)
static PSX_RL double tp_low_chest;                 // 0..1, linear in time
PSX_RL_COPY(tp_low_chest)
static PSX_RL uint64_t tp_low_kicks;
PSX_RL_COPY(tp_low_kicks)
static bool tp_kick_low() {
    return crouch_walk_owning.load() && psx_mod_read_half(player+0x60)==178 && crouch_ground_state();
}
// The chest's way up: held between chained kicks, down with the recovery.
static void tp_low_chest_step(bool up) {
    const double ms=psx_mod_read_half(player+0xba)*(1000.0/600);
    tp_low_chest=std::clamp(tp_low_chest+(up?ms/tp_low_up:-ms/tp_low_down),0.0,1.0);
    tp_low_lean=1-0.6*hop_ease(tp_low_chest);
}
// The right leg as it stands in the world under the turned pelvis, and the
// shift that keeps its hip joint in place. leg: joints 5, 6, 7 before the kick.
static void tp_low_support(uint32_t desc,const CrouchQuat& live,const CrouchQuat& now,CrouchQuat (&leg)[3]) {
    hop_live_pelvis=live;hop_live_leg[0]=leg[0];hop_live_leg[1]=leg[1];
    HopV hip;for(int k=0;k<3;++k)hip[k]=(int32_t)psx_mod_read_word(crouch_joint_record(desc,5)+0x10+4*k);
    const HopV d=hop_add(hop_mv(hop_matrix(live),hip),hop_mv(hop_matrix(now),hip),-1);
    const double a=(psx_mod_read_half(player+0x1c)&4095)*6.283185307179586/4096;
    hop.shift={std::cos(a)*d[0]+std::sin(a)*d[2],d[1],-std::sin(a)*d[0]+std::cos(a)*d[2]};
    leg[0]=crouch_qnorm(crouch_qmul(crouch_qmul(leg[0],live),crouch_qinv(now)));
}
// Chest up, arms and head as they were in the world.
static void tp_low_upper(uint32_t desc,const CrouchQuat& chest_live,const CrouchQuat& pelvis_live,const CrouchQuat& pelvis_now) {
    if(psx_mod_read_word(player+0x224)&0x100) return;   // the aim sets the chest and shoulders
    const uint32_t chest_r=crouch_joint_record(desc,9);
    const CrouchQuat before=crouch_qmul(chest_live,pelvis_live);
    // World pitch about Duke's side axis; his chest leans top forward.
    const double h=tp_low_raise*hop_ease(tp_low_chest)*crouch_fire_weight*3.141592653589793/360;
    const CrouchQuat after=crouch_qmul(before,CrouchQuat{-std::sin(h),0,0,std::cos(h)});
    crouch_record_write(chest_r,crouch_qnorm(crouch_qmul(after,crouch_qinv(pelvis_now))));
    for(unsigned j:{10u,13u,16u}) if(const uint32_t r=crouch_joint_record(desc,j))
        crouch_record_write(r,crouch_qnorm(crouch_qmul(crouch_qmul(crouch_record_q(r),before),crouch_qinv(after))));
}
