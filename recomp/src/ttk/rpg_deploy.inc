// D63A: the RPG's deploy in the eye view (Modernized, WEAPON SWITCH modern).
//
// The original RPG (records 8 and 29) is a folding launcher: it is drawn as
// one of seven meshes picked by player+0x850 (0..6, table 0x800c2790: meshes
// 1080-1085 fold poses, 124 armed; 0x80035280). The holster folds it from 6
// (0x8004f55c, 0x800401c0) and the draw end unfolds it from 0 (0x8005079c,
// 0x8004013c), one mesh per game update (0x800401f0), so in the eye view it
// was a 30 Hz flipbook that ran after the draw, its mid-fold meshes spanning
// the view. The fold meshes share no vertex set, so they cannot be blended.
//
// Here the eye view always draws the armed mesh, from a guest copy whose
// tubes are posed by the switch layer's deploy amount (switch_motion.inc,
// published with the render state and blended by the redraw workers): at 0
// each pod's front collar is slid back over its body and the pod is swung in
// about its rear; at 1 it is the original armed mesh. The pods are vertices
// 0-15 (left) and 16-31 (right) of mesh 124, identical to fold state 5's; the
// faces joining them to the block stretch with the swing. The copy's header
// (0x18 bytes: the drawer 0x80010000 reads byte 6, +0x10 vertices and +0x14
// primitives) points at its own vertex array and shares the primitives.
// Third person, Vanilla and WEAPON SWITCH classic keep the original meshes.
// Developer: DNTTK_FP_RPG_DEPLOY=0 (native flipbook, A/B);
// DNTTK_FP_RPG_DEPLOY_FORCE=u (hold the deploy amount, tuning);
// DNTTK_FP_RPG_DEPLOY_LOG=1 (one line per draw, live or redraw);
// DNTTK_FP_RPG_DEPLOY_SHAPE=slide,yaw,pitch,roll (retracted pose: collar
// slide in model units, pod angles in degrees).

struct RpgDeployShape {double slide=220, yaw=0, pitch=16, roll=0;};   // retracted: collars in, pods dipped below the view
static const RpgDeployShape& rpg_deploy_shape() {
    static RpgDeployShape v;
    static const bool parsed=[]{
        const char* t=std::getenv("DNTTK_FP_RPG_DEPLOY_SHAPE");double a[4];
        if(t && std::sscanf(t,"%lf,%lf,%lf,%lf",&a[0],&a[1],&a[2],&a[3])==4) v={a[0],a[1],a[2],a[3]};
        return true;
    }();
    (void)parsed;return v;
}
static bool rpg_deploy_enabled() {static const int on=ttk_env_switch("DNTTK_FP_RPG_DEPLOY");return on!=0;}
static double rpg_deploy_force() {
    static const double v=[]{const char* t=std::getenv("DNTTK_FP_RPG_DEPLOY_FORCE");return t ? std::clamp(std::atof(t),0.0,1.2) : -1.0;}();
    return v;
}
static constexpr unsigned rpg_armed_state=6, rpg_vertices=60;
// The deploy owns the eye-view launcher (the switch layer is live, RPG drawn; render-safe).
static bool rpg_deploy_owned() {
    return rpg_deploy_enabled() && (render_override ? override_switch_pose : switch_pose_live)[7]>0.5;
}
static PSX_RL int16_t rpg_rest[rpg_vertices][4];
PSX_RL_COPY(rpg_rest)
// The front collar of a pod (left pod numbering; the right pod is +16).
static bool rpg_collar(unsigned i) {i&=15;return i<2 || (i>=4 && i<=7) || i==12 || i==13;}
static bool rpg_deploy_prepare() {
    const uint32_t mt=psx_mod_read_word(0x800ddb18);
    if(mt<0x80000000u || mt>=0x80200000u) return false;
    const uint32_t src=psx_mod_read_word(mt+4*psx_mod_read_word(0x800c2790+4*rpg_armed_state));
    if(src<0x80000000u || src>=0x801ffff0u || psx_mod_read_byte(src+6)!=rpg_vertices) return false;
    const uint32_t verts=psx_mod_read_word(src+0x10);
    if(verts<0x80000000u || verts>=0x801ffe00u) return false;
    if(!rpg_copy) {rpg_copy=psx_mod_alloc_guest_memory(0x18+8*rpg_vertices,16);rpg_deploy_block=rpg_copy;rpg_deploy_block_size=rpg_copy?0x18+8*rpg_vertices:0;}
    if(!rpg_copy) return false;
    if(src!=rpg_copy_source) {
        for(uint32_t o=0;o<0x18;o+=4) psx_mod_write_word(rpg_copy+o,psx_mod_read_word(src+o));
        psx_mod_write_word(rpg_copy+0x10,rpg_copy+0x18);
        for(unsigned i=0;i<rpg_vertices;++i) for(unsigned k=0;k<4;++k) rpg_rest[i][k]=(int16_t)psx_mod_read_half(verts+8*i+2*k);
        rpg_copy_source=src;
    }
    return true;
}
// Pose the copy's vertices for deploy amount d (1 = the armed mesh; above 1
// the collars slide a little past, the lock).
static void rpg_deploy_pose(double d) {
    const RpgDeployShape& S=rpg_deploy_shape();
    const double r=1-d,deg=3.14159265358979/180;
    for(unsigned pod=0;pod<2;++pod) {
        // Hinge: the pod's rear center (x center of its body, behind its rear ring).
        const double hx=pod?76:-250,hy=30,hz=180,side=pod?-1:1;   // side: swing both fronts toward the middle
        const double a=S.yaw*r*deg*side,b=S.pitch*r*deg,c=S.roll*r*deg*side;
        const double ca=std::cos(a),sa=std::sin(a),cb=std::cos(b),sb=std::sin(b),cc=std::cos(c),sc=std::sin(c);
        for(unsigned j=0;j<16;++j) {
            const unsigned i=16*pod+j;
            double x=rpg_rest[i][0],y=rpg_rest[i][1],z=rpg_rest[i][2];
            if(rpg_collar(i)) y+=S.slide*std::max(r,-0.25);   // y runs muzzle (-) to rear (+)
            x-=hx;y-=hy;z-=hz;
            // Yaw about the model z axis, then pitch about x, then roll about y.
            double x1=x*ca-y*sa,y1=x*sa+y*ca,z1=z;
            double y2=y1*cb-z1*sb,z2=y1*sb+z1*cb,x2=x1;
            double x3=x2*cc+z2*sc,z3=-x2*sc+z2*cc,y3=y2;
            const long v[3]={std::lround(x3+hx),std::lround(y3+hy),std::lround(z3+hz)};
            for(unsigned k=0;k<3;++k) psx_mod_write_half(rpg_copy+0x18+8*i+2*k,(uint16_t)(int16_t)std::clamp(v[k],-32768L,32767L));
            psx_mod_write_half(rpg_copy+0x18+8*i+6,(uint16_t)rpg_rest[i][3]);
        }
    }
    for(unsigned i=32;i<rpg_vertices;++i) for(unsigned k=0;k<4;++k) psx_mod_write_half(rpg_copy+0x18+8*i+2*k,(uint16_t)rpg_rest[i][k]);
}
// The weapon mesh draw (0x80033e40 from Duke's draw): a1 is the mesh the
// original picked for this fold state; the eye view draws the posed copy.
static void rpg_deploy_draw(CPUState* cpu) {
    if(!rpg_deploy_enabled() || weapon_view_slot()!=8) return;
    const double* p=render_override ? override_switch_pose : switch_pose_live;
    const double force=rpg_deploy_force();
    if(p[7]<0.5 && force<0) return;
    if(!rpg_deploy_prepare()) return;
    const double d=force>=0 ? force : std::clamp(p[8],0.0,1.2);
    rpg_deploy_pose(d);
    static const bool log=std::getenv("DNTTK_FP_RPG_DEPLOY_LOG")!=nullptr;
    if(log) std::fprintf(stderr,"[TTK rpg deploy] %s %.4f t=%u\n",render_override?"redraw":"live",d,ttk_draw_clock_ms());
    cpu->gpr[5]=rpg_copy;++rpg_deploy_draws;
}
