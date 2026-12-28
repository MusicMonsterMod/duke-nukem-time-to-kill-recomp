// D08J6B: the hang-and-aim pose on climbs, third person (note 377 stage B).
// Included from modern_controls.cpp after swim.inc. D08J6A draws the sidearm
// on a ladder, chain/pole or climbing wall. The original keeps the climb clip
// on the legs, the off-hand arm and the chest (channels 0, 2, 3) and puts the
// sidearm on the gun arm (channel 1), so the off hand already holds the
// climb. What it lacks: its aim build (0x80097c04) in modes 3/6/7 aims only
// the head (0x80097a44) and, in the aim poses 8/11, the gun shoulder
// (0x800978f8, the direction as the bone's Y axis), both along Duke's own
// heading +0x124, which faces the ladder, chain or wall; the chest never
// turns. Shots already follow the view (D08J6A), so the arm and the round
// disagreed.
//
// Modernized, view aiming, third person, sidearm out on a mode 3 climb (and
// D08J6D's hangs):
// - the chest turns toward the view within climb_chest_max (a yaw about the
//   world vertical at its composition, 0x800b42ec);
// - the off-hand shoulder keeps its climb-clip world orientation (the inverse
//   turn), so the arm and hand stay where the clip holds the rung, shifted
//   only by the turned shoulder's position;
// - the head looks toward the view within climb_head_max, firing or not;
// - while the original aims (firing), the head look-at and the one-arm aim
//   take the view direction clamped to the gun arm's arc (right of the
//   heading up to climb_gun_right, across the body to climb_gun_left). The
//   look-at's direction argument is replaced at its hook; the one-arm aim has
//   no entry hook (codegen-fixed), so Duke's aim vector +0x124 (set from the
//   heading, 0x8003fcc8) holds the direction only for the gun shoulder's
//   build and is restored at the next joint's composition (its forearm), or
//   at the first restore point after the build.
// Weight ramps over climb_aim_ramp_ms of real time (the same at 60/120/180),
// out again for the stow (upper 7). No game memory but the build's own
// scratch matrices and the aim direction arguments is written. D08J6D: the
// same pose in the settled ledge hang (mode 6, off hand on the lip) and under
// the ceiling monkey bars (mode 7, off hand on the bar); the original keeps
// the same channel split there. First person is D08J6C.
// DNTTK_CLIMB_AIM=0 keeps the D08J6A pose (developer A/B).
static constexpr double climb_aim_ramp_ms=160;
static PSX_RL double climb_chest_max=50*tau/360,climb_head_max=70*tau/360,
    climb_gun_right=110*tau/360,climb_gun_left=60*tau/360,climb_pitch_max=70*tau/360;
PSX_RL_COPY(climb_chest_max) PSX_RL_COPY(climb_head_max) PSX_RL_COPY(climb_gun_right) PSX_RL_COPY(climb_gun_left)
PSX_RL_COPY(climb_pitch_max)
static PSX_RL double climb_aim_weight,climb_aim_last_ms=-1;
PSX_RL_COPY(climb_aim_weight) PSX_RL_COPY(climb_aim_last_ms)
static PSX_RL bool climb_aim_set;
PSX_RL_COPY(climb_aim_set)
// The turn this build applies (radians, right positive) and the clamped aim.
static PSX_RL double climb_chest_yaw,climb_head_yaw,climb_aim_dir[3];
PSX_RL_COPY(climb_chest_yaw) PSX_RL_COPY(climb_head_yaw) PSX_RL_COPY(climb_aim_dir)
static PSX_RL double climb_view_delta;
PSX_RL_COPY(climb_view_delta)
static PSX_RL uint32_t climb_aim_vector;
PSX_RL_COPY(climb_aim_vector)
static PSX_RL int32_t climb_saved_aim[3];
PSX_RL_COPY(climb_saved_aim)
// Off-hand IK progress in the current build (0 idle, 1 shoulder solved, 2 forearm).
static PSX_RL bool climb_rf_valid;
PSX_RL_COPY(climb_rf_valid)
static PSX_RL int climb_ik_stage;
PSX_RL_COPY(climb_ik_stage)
static PSX_RL bool climb_aim_lent;
PSX_RL_COPY(climb_aim_lent)
static PSX_RL unsigned climb_aim_lends,climb_aim_returns;
PSX_RL_COPY(climb_aim_lends) PSX_RL_COPY(climb_aim_returns)
static void climb_aim_return() {
    if(!climb_aim_lent)return;
    climb_aim_lent=false;
    for(int i=0;i<3;++i)psx_mod_write_word(player+0x124+4*i,(uint32_t)climb_saved_aim[i]);
    ++climb_aim_returns;
}
static PSX_RL unsigned climb_aim_builds,climb_chest_turns,climb_offhand_holds,climb_head_turns,climb_look_aims;
PSX_RL_COPY(climb_aim_builds) PSX_RL_COPY(climb_chest_turns) PSX_RL_COPY(climb_offhand_holds)
PSX_RL_COPY(climb_head_turns) PSX_RL_COPY(climb_look_aims)
// Developer tuning, degrees: DNTTK_CLIMB_AIM_LIMITS=chest,head,gun_right,gun_left,pitch.
static void climb_aim_limits() {
    static bool read;
    if(read)return;
    read=true;
    const char* v=std::getenv("DNTTK_CLIMB_AIM_LIMITS");
    double l[5];
    if(v && std::sscanf(v,"%lf,%lf,%lf,%lf,%lf",&l[0],&l[1],&l[2],&l[3],&l[4])==5) {
        climb_chest_max=l[0]*tau/360;climb_head_max=l[1]*tau/360;climb_gun_right=l[2]*tau/360;
        climb_gun_left=l[3]*tau/360;climb_pitch_max=l[4]*tau/360;
    }
}
// D08J6F: swing out on the grip. On a ladder (186-189), a climbing wall
// (198-205) and in the ledge hang (mode 6) Duke faces the surface and cannot
// turn on it, so an aim past the chest and the gun arc swings the whole body
// out about the vertical through the off hand's contact (the hand stays on
// the hold), toward his gun side: up to climb_swing_max (further would put
// him into the surface), starting once the view is climb_swing_start right
// of his heading, eased at climb_swing_rate (real time, the same at
// 60/120/180). Across the body the arm reaches climb_swing_left. Every shot
// fires (user, 2026-11-07: Duke can reach in every direction); in the narrow band behind him between the two reaches he
// takes the nearer side (with hysteresis) and the arm stops a few degrees
// short. Chains, poles and the monkey bars turn Duke instead (D08J6E). The
// swing is applied to the build's root (scratch 0x1f800020 and its stored
// entry 0, written before the first child), so Duke's position, collision
// and the original's own state never change.
// DNTTK_CLIMB_SWING=0 is the D08J6B behavior;
// DNTTK_CLIMB_SWING_LIMITS=start,max,left,rate (degrees, deg/s).
static PSX_RL double climb_swing_start=90*tau/360,climb_swing_max=100*tau/360,climb_swing_left=130*tau/360,
    climb_swing_rate=360*tau/360;
PSX_RL_COPY(climb_swing_start) PSX_RL_COPY(climb_swing_max) PSX_RL_COPY(climb_swing_left) PSX_RL_COPY(climb_swing_rate)
static PSX_RL double climb_swing_angle,climb_swing_target,climb_swing_applied,climb_reach_error;
PSX_RL_COPY(climb_swing_angle) PSX_RL_COPY(climb_swing_target) PSX_RL_COPY(climb_swing_applied)
PSX_RL_COPY(climb_reach_error)
static PSX_RL bool climb_swing_family_now,climb_swing_root_done,climb_pivot_valid;
PSX_RL_COPY(climb_swing_family_now) PSX_RL_COPY(climb_swing_root_done) PSX_RL_COPY(climb_pivot_valid)
static PSX_RL double climb_pivot[3],climb_pivot_actor[3]; // world: the off hand's unswung contact, Duke's position then
PSX_RL_COPY(climb_pivot) PSX_RL_COPY(climb_pivot_actor)
// What the root build applied: a yaw about the pivot and (D08J11) a body offset T,
// x' = pv + R(x + T - pv); the off hand's contact takes both back out.
static PSX_RL double climb_root_yaw,climb_root_t[3];
PSX_RL_COPY(climb_root_yaw) PSX_RL_COPY(climb_root_t)
static PSX_RL unsigned climb_root_swings,climb_root_mismatches;
PSX_RL_COPY(climb_root_swings) PSX_RL_COPY(climb_root_mismatches)
static PSX_RL bool climb_root_transposed;
PSX_RL_COPY(climb_root_transposed)
static int climb_swing_enabled() {
    static int v=-1;
    if(v<0) {
        v=ttk_env_switch("DNTTK_CLIMB_SWING");
        const char* l=std::getenv("DNTTK_CLIMB_SWING_LIMITS");
        double x[4];
        if(l && std::sscanf(l,"%lf,%lf,%lf,%lf",&x[0],&x[1],&x[2],&x[3])==4) {
            climb_swing_start=x[0]*tau/360;climb_swing_max=x[1]*tau/360;climb_swing_left=x[2]*tau/360;
            climb_swing_rate=x[3]*tau/360;
        }
    }
    return v;
}
static bool climb_swing_family() {
    const unsigned mode=psx_mod_read_byte(player+0x22c),a=psx_mod_read_half(player+0x60);
    if(mode==6)return true;
    return mode==3 && ((a>=186 && a<=189) || (a>=198 && a<=205));
}
// The view's yaw right of the heading (radians), read on Duke's gun side
// (past 180) when that side is nearer: beyond the left reach, the band
// between the reaches splits at its middle, held 5 degrees toward the side
// he is on (swung out or not) so he never flips at the split.
static double climb_reach_delta(double delta,double swing) {
    const double right=climb_gun_right+climb_swing_max-tau; // the right reach, read left
    if(delta>=-climb_swing_left)return delta;
    const double split=(right-climb_swing_left)/2+(swing>climb_swing_max/2?5:-5)*tau/360;
    return delta<split ? delta+tau : delta;
}
// The arm's best direction for that view at a swing: the miss (radians).
static double climb_reach_miss(double delta_r,double swing) {
    return delta_r-(swing+std::clamp(delta_r-swing,-climb_swing_left,climb_gun_right));
}
static bool climb_aim_ready();
// Sidearm out on a climb, in a ledge hang or under a ceiling (D08J6D) under
// view aiming (the shots' own rule, climb_shot_ready, plus the presentation
// conditions of the ground aim).
// D08J8: and in a mantle 134-139 with the sidearm out (the host fires
// there, trav_fire_owned; the other climbs over a lip aim through the
// original's own build, trav_view_aim).
static bool climb_aim_ready() {
    const char* mode=ttk_live_env("DNTTK_WEAPON_AIM");
    return fp_blend==0 && (climb_weapon_ready() || trav_fire_owned()) &&
        psx_mod_read_byte(player+0x3b8)==2 && base_weapon(psx_mod_read_byte(player+0x3b9))==climb_sidearm &&
        independent_camera() && mode && !std::strcmp(mode,"view") &&
        !input_snapshot(Context::Gameplay).held[original_aim] && !(psx_mod_read_word(player+0x224)&0x80);
}
static void climb_view_forward(double* d) {
    for(int i=0;i<3;++i)d[i]=(int16_t)psx_mod_read_half(camera+12+2*i);
    if(free_look.active) {double eye[3];free_look_aim(eye,d);}
    const double n=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
    if(n>0)for(int i=0;i<3;++i)d[i]/=n;
}
// 0x800411b8 entry (ra 0x80042634), the last call before the build choice.
static void climb_aim_begin(CPUState* cpu,uint32_t ra) {
    climb_aim_return();climb_aim_set=false;climb_swing_root_done=false;climb_swing_applied=0;
    if(cpu->gpr[4]!=player || ra!=0x80042634)return;
    trav_aim_flag_set(); // D08J8D/C: the host-driven fire's aim build
    static const int enabled=ttk_env_switch("DNTTK_CLIMB_AIM");
    climb_aim_limits();
    const double now=input_clock_ms();
    const double dt=climb_aim_last_ms<0 ? 0 : std::clamp(now-climb_aim_last_ms,0.0,100.0);
    climb_aim_last_ms=now;
    const bool ready=enabled!=0 && climb_aim_ready() && duke_model();
    climb_ik_stage=0;
    if(!ready) {climb_aim_weight=0;climb_rf_valid=false;climb_swing_angle=climb_swing_target=climb_reach_error=0;climb_pivot_valid=false;return;}
    const bool stowing=psx_mod_read_half(player+0x74)==7;
    climb_aim_weight=std::clamp(climb_aim_weight+(stowing?-1:1)*dt/climb_aim_ramp_ms,0.0,1.0);
    if(climb_aim_weight<=0) {climb_swing_angle=climb_swing_target=climb_reach_error=0;return;}
    // The pivot is where the hand held last build; Duke stays put while armed.
    if(climb_pivot_valid) {
        double moved=0;
        for(int i=0;i<3;++i){const double d=(int32_t)psx_mod_read_word(player+4+4*i)-climb_pivot_actor[i];moved+=d*d;}
        if(moved>16*16)climb_pivot_valid=false;
    }
    double v[3];climb_view_forward(v);
    const double flat=std::sqrt(v[0]*v[0]+v[2]*v[2]);
    if(flat<1e-3)return;
    // Game yaw: +Z 0, +X 1024; positive turns toward +X, Duke's right.
    const double heading=(psx_mod_read_half(player+0x1c)&4095)*tau/4096;
    double delta=wrap_yaw(std::atan2(v[0],v[2])-heading);
    climb_view_delta=delta;
    const double w=climb_aim_weight;
    // D08J6F: the swing follows the view, idle or firing.
    double swing=0,left=climb_gun_left;
    climb_swing_family_now=climb_swing_enabled()!=0 && climb_swing_family();
    if(climb_swing_family_now) {
        delta=climb_reach_delta(delta,climb_swing_angle);
        // D08J11: the armed one-arm hang's side-on turn joins the law.
        climb_swing_target=armed_hang_swing(delta,std::clamp(delta-climb_swing_start,0.0,climb_swing_max));
        if(!climb_pivot_valid)climb_swing_target=0;
        const double step=climb_swing_rate*dt/1000,error=climb_swing_target-climb_swing_angle;
        // Full rate far off, eased over the last 10 degrees.
        const double ease=std::min(1.0,std::abs(error)/(10*tau/360));
        climb_swing_angle+=std::clamp(error,-step*std::max(.25,ease),step*std::max(.25,ease));
        if(std::abs(climb_swing_target-climb_swing_angle)<.002)climb_swing_angle=climb_swing_target;
        swing=climb_swing_angle*w;left=climb_swing_left;
        climb_reach_error=climb_reach_miss(delta,swing);
    } else {climb_swing_angle=climb_swing_target=climb_reach_error=0;}
    climb_swing_applied=swing;
    const double body=delta-swing;
    climb_chest_yaw=std::clamp(body,-climb_chest_max,climb_chest_max)*w;
    climb_head_yaw=std::clamp(body,-climb_head_max,climb_head_max)*w;
    const double gun=heading+swing+std::clamp(body,-left,climb_gun_right);
    const double pitch=std::clamp(std::atan2(v[1],flat),-climb_pitch_max,climb_pitch_max);
    climb_aim_dir[0]=std::sin(gun)*std::cos(pitch);
    climb_aim_dir[1]=std::sin(pitch);
    climb_aim_dir[2]=std::cos(gun)*std::cos(pitch);
    climb_aim_set=true;
    ++climb_aim_builds;
    // The one-arm aim (aim build, poses 8/11) reads +0x124 for the gun shoulder.
    const unsigned upper=psx_mod_read_half(player+0x74);
    if((psx_mod_read_word(player+0x224)&0x200100) && (upper==8 || upper==11)) {
        double n=0;
        for(int i=0;i<3;++i){climb_saved_aim[i]=(int32_t)psx_mod_read_word(player+0x124+4*i);n+=double(climb_saved_aim[i])*climb_saved_aim[i];}
        n=std::sqrt(n);
        if(n<16)return;
        for(int i=0;i<3;++i)psx_mod_write_word(player+0x124+4*i,(uint32_t)(int32_t)std::lround(climb_aim_dir[i]*n));
        climb_aim_lent=true;++climb_aim_lends;
    }
}
// Scratch matrices (row-major Q12 rotation, int32 translation at +0x14).
using ClimbM=std::array<std::array<double,3>,3>;
using ClimbV=contact_arm::Vec;
static ClimbM climb_m_read(uint32_t a) {
    ClimbM m{};
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)m[i][j]=(int16_t)psx_mod_read_half(a+2*(3*i+j))/4096.0;
    return m;
}
static void climb_m_write(uint32_t a,const ClimbM& m) {
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)
        psx_mod_write_half(a+2*(3*i+j),(uint16_t)(int16_t)std::lround(std::clamp(m[i][j],-1.0,1.0)*4096));
}
static ClimbV climb_t_read(uint32_t a) {
    return {double((int32_t)psx_mod_read_word(a)),double((int32_t)psx_mod_read_word(a+4)),double((int32_t)psx_mod_read_word(a+8))};
}
static ClimbM climb_mul(const ClimbM& a,const ClimbM& b) {
    ClimbM m{};
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)for(int k=0;k<3;++k)m[i][j]+=a[i][k]*b[k][j];
    return m;
}
static ClimbM climb_tr(const ClimbM& a) {
    ClimbM m{};
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)m[i][j]=a[j][i];
    return m;
}
static ClimbV climb_mv(const ClimbM& m,ClimbV v) {
    return {m[0][0]*v.x+m[0][1]*v.y+m[0][2]*v.z,m[1][0]*v.x+m[1][1]*v.y+m[1][2]*v.z,m[2][0]*v.x+m[2][1]*v.y+m[2][2]*v.z};
}
// Ry maps +Z to (sin, 0, cos): a turn about the world vertical.
static ClimbM climb_yaw_m(double yaw) {
    const double c=std::cos(yaw),s=std::sin(yaw);
    return ClimbM{{{c,0,s},{0,1,0},{-s,0,c}}};
}
// The smallest rotation taking direction a to direction b (Rodrigues).
static ClimbM climb_swing(ClimbV a,ClimbV b) {
    const double la=a.length(),lb=b.length();
    ClimbM id{{{1,0,0},{0,1,0},{0,0,1}}};
    if(la<1e-6 || lb<1e-6)return id;
    a=a*(1/la);b=b*(1/lb);
    const ClimbV k{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
    const double s=k.length(),c=a.dot(b);
    if(s<1e-9)return id;
    const ClimbV n=k*(1/s);
    const ClimbM K{{{0,-n.z,n.y},{n.z,0,-n.x},{-n.y,n.x,0}}};
    const ClimbM K2=climb_mul(K,K);
    ClimbM r=id;
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)r[i][j]+=s*K[i][j]+(1-c)*K2[i][j];
    return r;
}
// Off-hand arm hold, solved across its three compositions in one build.
// The forearm's local rotation comes from the previous build (the climb
// rests while armed); without it the shoulder only keeps its orientation.
static PSX_RL_OBJ ClimbM climb_rf,climb_ws_orig,climb_ws_new,climb_wf_orig,climb_wf_new;
PSX_RL_COPY(climb_rf) PSX_RL_COPY(climb_ws_orig) PSX_RL_COPY(climb_ws_new) PSX_RL_COPY(climb_wf_orig)
PSX_RL_COPY(climb_wf_new)
static PSX_RL_OBJ ClimbV climb_elbow,climb_target;
PSX_RL_COPY(climb_elbow) PSX_RL_COPY(climb_target)
static PSX_RL unsigned climb_ik_solves;
PSX_RL_COPY(climb_ik_solves)
static PSX_RL double climb_ik_reach;
PSX_RL_COPY(climb_ik_reach)
// D08J11: climb_ik_fit (ladder_armed_hang.inc), written by the off-hand solve.
static bool climb_arm_records(uint32_t model,int& fore,int& hand) {
    fore=duke_part_joint(model,part_left_shoulder+1);hand=duke_part_joint(model,part_left_shoulder+2);
    return fore>=0 && hand>=0 && psx_mod_read_byte(model+0x44+0x28*fore+2)==4 && psx_mod_read_byte(model+0x44+0x28*hand+2)==5;
}
static void climb_offhand_shoulder(uint32_t model,uint32_t parent,uint32_t local) {
    climb_ik_stage=0;
    const ClimbM Pn=climb_m_read(parent),Pc=climb_mul(climb_tr(climb_yaw_m(climb_chest_yaw)),Pn),Ls=climb_m_read(local);
    const ClimbM Ws=climb_mul(Pc,Ls);
    int fore,hand;
    if(!climb_rf_valid || !climb_arm_records(model,fore,hand)) {climb_m_write(local,climb_mul(climb_tr(Pn),Ws));return;}
    const ClimbV tc=climb_t_read(parent+0x14),ts=climb_t_read(local+0x14);
    const ClimbV tf=climb_t_read(model+0x44+0x28*fore+0x14),th=climb_t_read(model+0x44+0x28*hand+0x14);
    const ClimbV so=tc+climb_mv(Pc,ts),sn=tc+climb_mv(Pn,ts);
    const ClimbV eo=so+climb_mv(Ws,tf);
    ClimbV ho=eo+climb_mv(climb_mul(Ws,climb_rf),th);
    // D08J6F: the clip's contact before the swing (a rigid turn about the
    // pivot), so the hand stays on the hold; it is the next build's pivot.
    ClimbV actor{double((int32_t)psx_mod_read_word(player+4)),double((int32_t)psx_mod_read_word(player+8)),double((int32_t)psx_mod_read_word(player+12))};
    if(climb_swing_root_done) {
        const ClimbV pv=ClimbV{climb_pivot[0],climb_pivot[1],climb_pivot[2]}-actor;
        ho=pv+climb_mv(climb_tr(climb_yaw_m(climb_root_yaw)),ho-pv)-ClimbV{climb_root_t[0],climb_root_t[1],climb_root_t[2]};
    }
    ho=armed_hang_grip(ho,actor); // D08J11
    if(climb_swing_family_now) {
        const ClimbV wo=ho+actor;
        climb_pivot[0]=wo.x;climb_pivot[1]=wo.y;climb_pivot[2]=wo.z;
        climb_pivot_actor[0]=actor.x;climb_pivot_actor[1]=actor.y;climb_pivot_actor[2]=actor.z;
        climb_pivot_valid=true;
    }
    {   // D08J11: the drop that puts the hand at full reach (.98 of the arm),
        // from this build's shoulder and grip; down is +y, sn moves with the offset.
        const double reach=.98*(tf.length()+th.length()),v=sn.y-ho.y;
        const double hz=std::hypot(sn.x-ho.x,sn.z-ho.z);
        const double need=hz<reach?std::sqrt(reach*reach-hz*hz):0;
        climb_ik_fit=std::max(0.0,climb_root_t[1]*(climb_swing_root_done?1:0)+need-v);climb_ik_fit_valid=true;
    }
    contact_arm::Pose pose;
    if(!contact_arm::solve(sn,ho,eo+(sn-so),eo-so,tf.length(),th.length(),pose)) {climb_m_write(local,climb_mul(climb_tr(Pn),Ws));return;}
    const ClimbV upper=pose.elbow-sn;
    climb_elbow=sn+upper*(tf.length()/std::max(1.0,upper.length()));
    climb_target=ho;climb_ik_reach=pose.upper_scale;
    climb_ws_orig=Ws;
    climb_ws_new=climb_mul(climb_swing(climb_mv(Ws,tf),climb_elbow-sn),Ws);
    climb_m_write(local,climb_mul(climb_tr(Pn),climb_ws_new));
    climb_ik_stage=1;
}
// The stored entry is the scratch matrix transposed, its translation plus
// Duke's position (0x800987cc). Both are swung only if they agree.
static void climb_swing_root(uint32_t model) {
    (void)model;
    climb_swing_root_done=true;
    const uint32_t entry=psx_mod_read_word(player+0x3c);
    if(entry<0x80000000u || entry>0x801fffe0u) {++climb_root_mismatches;return;}
    const ClimbM S=climb_m_read(0x1f800020u),E=climb_m_read(entry);
    const ClimbV actor{double((int32_t)psx_mod_read_word(player+4)),double((int32_t)psx_mod_read_word(player+8)),double((int32_t)psx_mod_read_word(player+12))};
    const ClimbV ts=climb_t_read(0x1f800020u+0x14),te=climb_t_read(entry+0x14);
    bool transposed=true,same=true;
    for(int i=0;i<3;++i)for(int j=0;j<3;++j) {
        if(std::abs(S[i][j]-E[j][i])>.002)transposed=false;
        if(std::abs(S[i][j]-E[i][j])>.002)same=false;
    }
    if(!transposed && !same) {++climb_root_mismatches;climb_swing_root_done=false;return;}
    if((ts+actor-te).length()>2) {++climb_root_mismatches;climb_swing_root_done=false;return;}
    // D08J11: the armed hang's body offset, then the swing about the pivot.
    const bool rotate=std::abs(climb_swing_applied)>1e-4 && climb_pivot_valid;
    double off[3]={0,0,0};
    armed_hang_offset(off);
    climb_root_yaw=rotate?climb_swing_applied:0;
    for(int i=0;i<3;++i)climb_root_t[i]=off[i];
    const ClimbM R=climb_yaw_m(climb_root_yaw),Sn=climb_mul(R,S);
    const ClimbV pv=rotate?ClimbV{climb_pivot[0],climb_pivot[1],climb_pivot[2]}-actor:ClimbV{};
    const ClimbV tn=pv+climb_mv(R,ts+ClimbV{off[0],off[1],off[2]}-pv);
    climb_m_write(0x1f800020u,Sn);climb_m_write(entry,transposed?climb_tr(Sn):Sn);
    climb_root_transposed=transposed;
    const int32_t t[3]={(int32_t)std::lround(tn.x),(int32_t)std::lround(tn.y),(int32_t)std::lround(tn.z)};
    for(int i=0;i<3;++i) {
        psx_mod_write_word(0x1f800020u+0x14+4*i,(uint32_t)t[i]);
        psx_mod_write_word(entry+0x14+4*i,(uint32_t)(t[i]+(int32_t)std::lround(i==0?actor.x:i==1?actor.y:actor.z)));
    }
    ++climb_root_swings;
}
// 0x800b42ec entry (P, L, out), after swim_aim_arm; the first test must be cheap.
static void climb_aim_arm(CPUState* cpu) {
    // D08J11: the armed hang's offset also fades out past the aim lease.
    if((!climb_aim_set && armed_hang.w<=0) || (cpu->gpr[31]!=0x8009899cu && cpu->gpr[31]!=0x800980d0u) || cpu->gpr[21]!=player)return;
    const uint32_t model=duke_model(),record=cpu->gpr[cpu->gpr[31]==0x8009899cu?16:17];
    const uint32_t parent=cpu->gpr[4],local=cpu->gpr[5],out=cpu->gpr[6];
    if(!model || record<model+0x44 || (record-(model+0x44))%0x28 || local<0x1f800000u || local>0x1f8003e0u)return;
    const int index=(int)((record-(model+0x44))/0x28);
    // The gun shoulder (aimed, never composed) is built: give +0x124 back.
    if(climb_aim_lent && index>psx_mod_read_byte(model+0x31))climb_aim_return();
    // D08J6F: the first child's composition (record 1, depth 2): the root is
    // built and stored; swing both about the pivot before any child reads it.
    if(index==1 && !climb_swing_root_done && parent==0x1f800020u && out==0x1f800040u &&
       psx_mod_read_byte(record+2)==2 && ((std::abs(climb_swing_applied)>1e-4 && climb_pivot_valid) || armed_hang.w>0))climb_swing_root(model);
    if(!climb_aim_set)return;
    const int chest=duke_part_joint(model,part_spine),left=duke_part_joint(model,part_left_shoulder),
        head=duke_part_joint(model,part_neck);
    if(chest<0 || psx_mod_read_byte(model+0x44+0x28*chest+2)!=2)return;
    if(index==chest) {
        if(parent!=0x1f800020u || out!=0x1f800040u)return;
        climb_m_write(local,climb_mul(climb_mul(climb_tr(climb_m_read(parent)),climb_mul(climb_yaw_m(climb_chest_yaw),climb_m_read(parent))),climb_m_read(local)));
        ++climb_chest_turns;
        return;
    }
    int fore,hand;
    if(climb_arm_records(model,fore,hand) && (index==fore || index==hand)) {
        if(index==fore) {
            if(parent!=0x1f800060u || out!=0x1f800080u)return;
            const ClimbM Lf=climb_m_read(local);
            climb_rf=Lf;climb_rf_valid=true;
            if(climb_ik_stage!=1)return;
            // The forearm swings onto the hand's contact; the hand keeps its grip.
            climb_wf_orig=climb_mul(climb_ws_orig,Lf);
            const ClimbM base=climb_mul(climb_ws_new,Lf);
            const ClimbV th=climb_t_read(model+0x44+0x28*hand+0x14);
            climb_wf_new=climb_mul(climb_swing(climb_mv(base,th),climb_target-climb_elbow),base);
            climb_m_write(local,climb_mul(climb_tr(climb_ws_new),climb_wf_new));
            climb_ik_stage=2;
        } else {
            if(climb_ik_stage!=2 || parent!=0x1f800080u || out!=0x1f8000a0u)return;
            climb_m_write(local,climb_mul(climb_mul(climb_tr(climb_wf_new),climb_wf_orig),climb_m_read(local)));
            climb_ik_stage=0;++climb_ik_solves;
        }
        return;
    }
    // The off hand and the head hang from the (turned) chest, at depth 3.
    if((index!=left && index!=head) || index<chest || psx_mod_read_byte(record+2)!=3 ||
       parent!=0x1f800040u || out!=0x1f800060u)return;
    if(index==left) {climb_offhand_shoulder(model,parent,local);++climb_offhand_holds;}
    else {
        const ClimbM Pn=climb_m_read(parent);
        climb_m_write(local,climb_mul(climb_mul(climb_tr(Pn),climb_mul(climb_yaw_m(climb_head_yaw-climb_chest_yaw),Pn)),climb_m_read(local)));
        ++climb_head_turns;
    }
}
// The aim build's look-at (0x80097a44, the head) and one-arm aim (0x800978f8,
// the gun shoulder in poses 8/11): the clamped view direction replaces
// Duke's heading +0x124. Never the persistent aim state.
static bool climb_aim_direction(CPUState* cpu) {
    if(!climb_aim_set || cpu->gpr[18]!=player || cpu->gpr[5]!=player+0x124)return false;
    if(!climb_aim_vector)climb_aim_vector=psx_mod_alloc_guest_memory(16,16);
    if(!climb_aim_vector)return false;
    for(int i=0;i<3;++i)psx_mod_write_word(climb_aim_vector+4*i,(uint32_t)(int32_t)std::lround(climb_aim_dir[i]*4096));
    cpu->gpr[5]=climb_aim_vector;
    return true;
}
// D08J6E: armed on the ceiling monkey bars (mode 7, 149) or a pole or chain
// (mode 3, 192..195), Duke turns on the hold toward the view, as the
// holstered D08J4 travel turns him toward WASD. The original keeps him on
// the hold: under a ceiling it only stores the yaw; on a pole or chain it
// places him 225 units from the axis along his yaw every update, armed or not
// (D08J6E probe), so the turn circles him round it, facing it. Ladders and
// climbing walls have no turn (D08J6F). Same lease as the pose
// (climb_aim_ready: third person, view aiming, sidearm out, not stowing).
// The rate is per player update (the original's clock), eased in the last
// few degrees. DNTTK_CLIMB_TURN: follow (default) turns until he faces the
// view; arc only once the view leaves the chest clamp; 0 off (developer A/B).
// DNTTK_CLIMB_TURN_RATE (yaw units per update, 192 = about 17 degrees) and
// DNTTK_CLIMB_TURN_BIAS (degrees, chains only, 35) tune it. On a chain the
// view is kept that far to his gun side: facing it, the line of fire would
// run through the chain (its box is about 69 units each side of the axis).
static PSX_RL int climb_turn_rate,climb_turn_bias,climb_turn_mode; // mode 0 off, 1 follow, 2 arc
PSX_RL_COPY(climb_turn_rate) PSX_RL_COPY(climb_turn_bias) PSX_RL_COPY(climb_turn_mode)
static PSX_RL int climb_turn_error;
PSX_RL_COPY(climb_turn_error)
static PSX_RL unsigned climb_turn_updates,climb_turns,climb_turn_blocks;
PSX_RL_COPY(climb_turn_updates) PSX_RL_COPY(climb_turns) PSX_RL_COPY(climb_turn_blocks)
// Chains hang close to walls (the D35F chain is about 200 units from one), and
// the original places Duke from his yaw without a wall test: a turn step is
// taken only if the world is clear from Duke's chest to his new place, a body
// width further out and ahead (the round from inside a wall is rejected).
static constexpr double climb_turn_chest=256,climb_turn_clearance=96;
static bool climb_turn_clear(CPUState* cpu,int turned,int step) {
    if(psx_mod_read_byte(player+0x22c)!=3)return true;
    PoleAxis axis;
    if(!pole_axis(psx_mod_read_word(player+0x17c),axis))return false;
    const double px=(int32_t)psx_mod_read_word(player+4),pz=(int32_t)psx_mod_read_word(player+12),
        y=(int32_t)psx_mod_read_word(player+8)-climb_turn_chest;
    const double r=std::max(64.0,std::hypot(px-axis.x,pz-axis.z)),reach=r+climb_turn_clearance;
    // Duke sits at the axis minus r along his heading; look a body width on.
    const double h=(turned*tau/4096)+(step>0?1:-1)*climb_turn_clearance/r;
    const double from[3]={px,y,pz},to[3]={axis.x-reach*std::sin(h),y,axis.z-reach*std::cos(h)};
    double hit[3];int kind=0;
    return view_segment_query(cpu,from,to,hit,kind) && kind!=1;
}
static bool climb_turn_family() {
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    if(mode==7)return ceiling_weapon_ready();
    return mode==3 && a>=192 && a<=195 && pole_object(object_type_flags(psx_mod_read_word(player+0x17c)));
}
// Player update (0x8005a210), before the original climb or hang handler.
static void climb_turn_update(CPUState* cpu) {
    const char* v=std::getenv("DNTTK_CLIMB_TURN");
    climb_turn_mode=!v || !std::strcmp(v,"follow") ? 1 : !std::strcmp(v,"arc") ? 2 : 0;
    const char* r=std::getenv("DNTTK_CLIMB_TURN_RATE");
    climb_turn_rate=r ? std::clamp(std::atoi(r),16,1024) : 192;
    const char* b=std::getenv("DNTTK_CLIMB_TURN_BIAS");
    climb_turn_bias=(b ? std::clamp(std::atoi(b),-90,90) : 35)*4096/360;
    climb_aim_limits();
    climb_turn_error=0;
    if(!climb_turn_mode || !climb_aim_ready() || !climb_turn_family() || psx_mod_read_half(player+0x74)==7 ||
       !player_identity_ready())return;
    ++climb_turn_updates;
    const int view=static_cast<int>(std::lround(view_yaw()*4096/tau))&4095;
    const int heading=psx_mod_read_half(player+0x1c)&4095;
    const int bias=psx_mod_read_byte(player+0x22c)==3 ? climb_turn_bias : 0;
    int error=((view-bias-heading+2048)&4095)-2048;
    if(climb_turn_mode==2) {
        const int limit=static_cast<int>(std::lround(climb_chest_max*4096/tau));
        error=std::abs(error)<=limit ? 0 : error-(error>0?limit:-limit);
    }
    climb_turn_error=error;
    if(std::abs(error)<4)return;
    // Full rate far off, half the remaining error near the target.
    const int step=std::clamp(error/2+(error>0?1:-1),-climb_turn_rate,climb_turn_rate);
    const int turned=(heading+step)&4095;
    if(!climb_turn_clear(cpu,turned,step)) {++climb_turn_blocks;return;}
    psx_mod_write_half(player+0x1c,turned);psx_mod_write_half(player+0x24,turned);
    ++climb_turns;
}
static const char* climb_aim_debug_json() {
    static char buffer[1024];
    std::snprintf(buffer,sizeof buffer,"{\"set\":%s,\"weight\":%.3f,\"delta\":%.3f,\"chest_yaw\":%.3f,\"head_yaw\":%.3f,\"dir\":[%.3f,%.3f,%.3f],\"builds\":%u,\"chest_turns\":%u,\"offhand_holds\":%u,\"head_turns\":%u,\"look_aims\":%u,\"aim_lends\":%u,\"aim_returns\":%u,\"lent\":%s,\"ik_solves\":%u,\"ik_reach\":%.3f,\"ik_elbow\":[%.0f,%.0f,%.0f],\"ik_target\":[%.0f,%.0f,%.0f],\"turn_error\":%d,\"turn_updates\":%u,\"turns\":%u,\"turn_blocks\":%u,\"swing\":{\"family\":%s,\"angle\":%.3f,\"target\":%.3f,\"applied\":%.3f,\"miss\":%.3f,\"pivot\":%s,\"root_swings\":%u,\"root_mismatches\":%u,\"transposed\":%s}}",
        climb_aim_set?"true":"false",climb_aim_weight,climb_view_delta,climb_chest_yaw,climb_head_yaw,climb_aim_dir[0],climb_aim_dir[1],climb_aim_dir[2],
        climb_aim_builds,climb_chest_turns,climb_offhand_holds,climb_head_turns,climb_look_aims,climb_aim_lends,climb_aim_returns,climb_aim_lent?"true":"false",climb_ik_solves,climb_ik_reach,climb_elbow.x,climb_elbow.y,climb_elbow.z,climb_target.x,climb_target.y,climb_target.z,climb_turn_error,climb_turn_updates,climb_turns,climb_turn_blocks,
        climb_swing_family_now?"true":"false",climb_swing_angle,climb_swing_target,climb_swing_applied,climb_reach_error,climb_pivot_valid?"true":"false",
        climb_root_swings,climb_root_mismatches,climb_root_transposed?"true":"false");
    return buffer;
}
