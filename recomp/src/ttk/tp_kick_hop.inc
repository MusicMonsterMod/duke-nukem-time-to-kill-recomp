// D12F the running kick (documentation note 684): the support leg of the
// third-person quick kick while Duke runs.
//
// The left leg kicks (tp_kick.inc) and the run keeps its full speed. The right
// boot lands under the strike, stays on its floor point while Duke passes over
// it, rolls up on its toe, lets go and swings through with the knee high to the
// next landing: one hop per kick. The hips sink over the planted boot and rise
// between hops, which is also what lets the leg reach the whole step.
// - The planted point is a WORLD point, never a clock: the toe cannot slide.
// - Everything here is presentation: the joint records of the right leg and a
//   height added where the model build composes the pelvis (0x800b42ec), so
//   Duke's position, floor, hull and camera are never touched.
// - Running in a direction the hop cannot face (sideways, backward) keeps the
//   live run on the right leg.
// Frames: x right, y down, z ahead; matrices as 0x8002a5ac builds them.
using HopV=std::array<double,3>;
using HopM=std::array<HopV,3>;
static constexpr double hop_land=133,hop_period=350,hop_low=223;   // ms in the kick: landing, one kick, hips lowest
static constexpr double hop_ahead=240,hop_behind=245,hop_side=60;  // ankle from the pelvis at the landing and the lift
static constexpr double hop_ankle=38,hop_hips=498,hop_bob=26,hop_arc=235;   // heights over the floor
static constexpr double hop_reach=0.985,hop_roll=1.05,hop_fade=80,hop_in=110;
static constexpr double hop_speed=5000;                            // a run, in the units of modern_run_pace
static constexpr double hop_facing=0.6;                            // cosine: travel within about 53 degrees of the heading
// D12G: the same boot under a crouched kick (tp_kick_low.inc), in any direction
// at the crouch's own pace: a short, low step whose length follows the speed.
static constexpr double hop_low_speed=300,hop_low_land=100,hop_low_side=56,hop_low_ahead_ms=90,hop_low_ahead_most=235;
static constexpr double hop_low_lift=325,hop_low_lift_run=295,hop_low_arc=45,hop_low_arc_run=75;
static PSX_RL bool hop_crouched;                 // this update: the kick is the crouched one
PSX_RL_COPY(hop_crouched)
static PSX_RL_OBJ struct {
    bool valid,running,facing,planted,lifted,landed;
    double run,face,from,period,height;   // weights 0..1; height added to the drawn pelvis (positive is down)
    HopV last,travel,toe,lift;            // lift: along the travel, side, height over the floor
    double lift_ms,lift_roll,roll;
    HopM boot;                            // the planted boot's heading
    bool settled;                         // the planted boot was shown at full weight
    double pace;                          // units a millisecond
    HopV shift;                           // the crouched kick's hip pivot, world, added with height
    double slip;                          // the solved toe from its floor point (0 while the leg reaches)
} hop;
PSX_RL_COPY(hop)
static PSX_RL double hop_drift;                  // debug: the farthest a planted toe was drawn from its floor point
PSX_RL_COPY(hop_drift)
static PSX_RL uint64_t hop_drift_checks;
PSX_RL_COPY(hop_drift_checks)
static PSX_RL uint64_t hop_plants,hop_lifts,hop_lets_go;
PSX_RL_COPY(hop_plants) PSX_RL_COPY(hop_lifts) PSX_RL_COPY(hop_lets_go)
static HopV hop_mv(const HopM& m,const HopV& v) {HopV o;for(int i=0;i<3;++i)o[i]=m[i][0]*v[0]+m[i][1]*v[1]+m[i][2]*v[2];return o;}
static HopM hop_mm(const HopM& a,const HopM& b) {HopM o{};for(int i=0;i<3;++i)for(int j=0;j<3;++j)for(int k=0;k<3;++k)o[i][j]+=a[i][k]*b[k][j];return o;}
static HopM hop_tr(const HopM& a) {HopM o;for(int i=0;i<3;++i)for(int j=0;j<3;++j)o[i][j]=a[j][i];return o;}
static HopV hop_add(const HopV& a,const HopV& b,double s=1) {return {a[0]+b[0]*s,a[1]+b[1]*s,a[2]+b[2]*s};}
static double hop_dot(const HopV& a,const HopV& b) {return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static double hop_len(const HopV& a) {return std::sqrt(hop_dot(a,a));}
static double hop_ease(double x) {x=std::clamp(x,0.0,1.0);return x*x*(3-2*x);}
static HopM hop_matrix(const CrouchQuat& q) {
    const double x=q[0],y=q[1],z=q[2],w=q[3];
    return {{{1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)},{2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)},{2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)}}};
}
static CrouchQuat hop_quat(const HopM& g) {
    const HopM m=hop_tr(g);
    const double tr=m[0][0]+m[1][1]+m[2][2];
    if(tr>0) {const double s=std::sqrt(tr+1)*2;return crouch_qnorm({(m[2][1]-m[1][2])/s,(m[0][2]-m[2][0])/s,(m[1][0]-m[0][1])/s,s/4});}
    const int i=m[0][0]>=m[1][1] && m[0][0]>=m[2][2]?0:m[1][1]>=m[2][2]?1:2,j=(i+1)%3,k=(i+2)%3;
    const double s=std::sqrt(std::max(1e-12,1+m[i][i]-m[j][j]-m[k][k]))*2;
    CrouchQuat q{};q[i]=s/4;q[j]=(m[j][i]+m[i][j])/s;q[k]=(m[k][i]+m[i][k])/s;q[3]=(m[k][j]-m[j][k])/s;
    return crouch_qnorm(q);
}
// The boot pitched a radians about its side axis, positive on its toe.
static HopM hop_pitch(double a) {const double c=std::cos(a),s=std::sin(a);return {{{1,0,0},{0,c,s},{0,-s,c}}};}
static HopM hop_basis(HopV a,HopV b) {   // columns a, b made square to a, a x b
    const double n=std::max(1e-9,hop_len(a));for(double& v:a)v/=n;
    b=hop_add(b,a,-hop_dot(a,b));const double m=std::max(1e-9,hop_len(b));for(double& v:b)v/=m;
    const HopV c{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
    return {{{a[0],b[0],c[0]},{a[1],b[1],c[1]},{a[2],b[2],c[2]}}};
}
struct HopLeg {HopV hip,thigh,shin,toe;};   // joint offsets of the right leg, from the live model
static double hop_leg_length(const HopLeg& l) {return hop_reach*(hop_len(l.thigh)+hop_len(l.shin));}
// Local hip, knee and ankle that put the ankle at a world point (or as near
// as the leg goes) with the boot turned to foot; the knee points ahead.
// Returns the ankle reached.
static HopV hop_solve(const HopLeg& l,const HopM& pelvis,const HopV& hip,const HopV& ankle,const HopV& ahead,const HopM& foot,HopM (&out)[3]) {
    HopV v=hop_add(ankle,hip,-1);
    const double most=hop_leg_length(l),far=std::max(1.0,hop_len(v)),d=std::clamp(far,120.0,most);
    for(double& x:v)x*=d/far;
    // The knee turns about x until the leg is d long; it only bends backward.
    auto bent=[&](double a){return hop_add(l.thigh,hop_mv(hop_pitch(a),l.shin));};
    const double back=hop_len(bent(1))<hop_len(bent(-1))?1:-1;
    double lo=0,hi=2.75;
    for(int i=0;i<30;++i) {const double mid=(lo+hi)/2;(hop_len(bent(back*mid))>d?lo:hi)=mid;}
    const HopM knee=hop_pitch(back*lo),thigh=hop_mm(hop_basis(v,ahead),hop_tr(hop_basis(bent(back*lo),l.thigh)));
    out[0]=hop_mm(hop_tr(pelvis),thigh);out[1]=knee;out[2]=hop_mm(hop_tr(hop_mm(thigh,knee)),foot);
    return hop_add(hip,v);
}
// Every player update, kick or not: how Duke travels.
static void hop_travel(bool ground) {
    // The model built last update: is the planted toe where it was put?
    if(hop.settled && hop.planted) if(const uint32_t desc=duke_model()) {
        const unsigned joint=psx_mod_read_byte(desc+0x24+8);
        const uint32_t m=psx_mod_read_word(player+0x3c)+0x20*joint+0x14;
        if(joint<duke_joints && m>=0x80010000u && m<0x801fff00u) {
            HopV t;for(int i=0;i<3;++i)t[i]=(int32_t)psx_mod_read_word(m+4*i);
            hop_drift=std::max(hop_drift,hop_len(hop_add(t,hop.toe,-1)));++hop_drift_checks;
        }
    }
    hop.settled=false;
    HopV at;for(int i=0;i<3;++i)at[i]=(int32_t)psx_mod_read_word(player+4+4*i);
    const HopV d{at[0]-hop.last[0],0,at[2]-hop.last[2]};
    const double step=hop_len(d);
    const unsigned dt=psx_mod_read_half(player+0xba);
    hop.running=hop.valid && ground && (hop_crouched || gait_running) && dt>0 && dt<=64 && step<600 && step*1024/dt>(hop_crouched?hop_low_speed:hop_speed);
    if(hop.running) {
        hop.travel={d[0]/step,0,d[2]/step};
        const double a=(psx_mod_read_half(player+0x1c)&4095)*6.283185307179586/4096;
        hop.facing=hop_crouched || hop.travel[0]*std::sin(a)+hop.travel[2]*std::cos(a)>hop_facing;
        hop.pace=step/(dt*(1000.0/600));
    }
    hop.last=at;hop.valid=true;
    // 10 units a field, 60 fields a second (note 80).
    const double fade=std::min(1.0,dt*(1000.0/600)/hop_fade);
    hop.run=std::clamp(hop.run+(hop.running?fade:-fade),0.0,1.0);
    hop.face=std::clamp(hop.face+(hop.running && hop.facing?fade:-fade),0.0,1.0);
}
static void hop_reset() {hop.planted=hop.lifted=hop.landed=false;hop.run=hop.face=hop.from=hop.height=hop.slip=0;hop.period=hop_period;}
// A kick starts; shown: the weight the hop had at that moment (a chained kick).
static void hop_start(double shown,double lasted) {
    if(hop.running) {hop.run=1;hop.face=hop.facing?1:0;}
    hop.from=shown;hop.landed=false;
    hop.period=lasted>=hop_period && lasted<=hop_period+100?lasted:hop_period;
    if(shown<=0) hop.planted=hop.lifted=false;
}
static PSX_RL_OBJ CrouchQuat hop_live_pelvis{0,0,0,1},hop_live_leg[2]{{0,0,0,1},{0,0,0,1}};   // the crouch walk's own right leg
PSX_RL_COPY(hop_live_pelvis) PSX_RL_COPY(hop_live_leg)
static double hop_floor(double x,double z,double here) {
    float y=0;
    return lamp_bake_floor_height(float(x),float(here-200),float(z),&y,nullptr,true) && std::abs(y-here)<=160 ? double(y) : here;
}
// The right leg at kick time e; pelvis: its local rotation this update; live:
// the leg as it stands. Returns the hop's weight and sets hop.height.
static double hop_pose(uint32_t desc,double e,double now,double fade,const CrouchQuat& pelvis,CrouchQuat (&leg)[3]) {
    const bool low=hop_crouched;
    const double land_ms=low?hop_low_land:hop_land;
    const double step_ahead=low?std::min(hop.pace*hop_low_ahead_ms,hop_low_ahead_most):hop_ahead;
    const double lift_ms=hop.pace>2?hop_low_lift_run:hop_low_lift;
    const double step_behind=low?std::max(20.0,hop.pace*(lift_ms-land_ms)-step_ahead):hop_behind;
    const double w=(low?1.0:std::max(hop.from,hop_ease(e/hop_in)))*hop.face*fade;
    hop.height=0;
    if(w<=0) {hop.planted=hop.lifted=false;return 0;}
    uint32_t r[4];HopLeg l;
    HopV* const offsets[4]={&l.hip,&l.thigh,&l.shin,&l.toe};
    for(unsigned i=0;i<4;++i) {
        r[i]=crouch_joint_record(desc,5+i);
        if(!r[i]) return 0;
        for(int k=0;k<3;++k)(*offsets[i])[k]=(int32_t)psx_mod_read_word(r[i]+0x10+4*k);
    }
    // The flat boot: the leg of the clip's first key, the standing pose.
    std::array<std::array<int32_t,4>,32> key{};uint32_t mask=0;
    if(!tp_kick_key(tp_kick_angled,0,key,mask) || (mask&0xe1)!=0xe1) return 0;
    HopM flat=hop_matrix({0,0,0,1});
    for(unsigned j:{0u,5u,6u,7u}) flat=hop_mm(flat,hop_matrix(crouch_qnorm({double(key[j][0]),double(key[j][1]),double(key[j][2]),double(key[j][3])})));
    const double a=(psx_mod_read_half(player+0x1c)&4095)*6.283185307179586/4096;
    const HopM turn={{{std::cos(a),0,std::sin(a)},{0,1,0},{-std::sin(a),0,std::cos(a)}}};
    const HopV ahead=hop.travel,right{hop.travel[2],0,-hop.travel[0]};
    // Crouched, Duke faces the view whichever way he goes: his knee and the
    // boot's place beside him follow the heading, the step the travel.
    const HopV knee=low?HopV{std::sin(a),0,std::cos(a)}:ahead,beside=low?HopV{std::cos(a),0,-std::sin(a)}:right;
    const double side_by=low?hop_low_side:hop_side;
    const double land_along=step_ahead+hop_dot(beside,ahead)*side_by,land_side=hop_dot(beside,right)*side_by;
    const double floor=(int32_t)psx_mod_read_word(player+0x1c8);
    HopV at=hop.last;
    if(low) for(int i=0;i<3;++i)at[i]+=hop.shift[i];
    const double live=floor-at[1];
    if(!low && live>400 && live<640) {
        hop.height=w*(live-(hop_hips-hop_bob*std::cos(6.283185307179586*(e-hop_low)/hop.period)));
        at[1]+=hop.height;
    }
    const HopM body=hop_mm(turn,hop_matrix(pelvis));
    const HopV hip=hop_add(at,hop_mv(body,l.hip));
    const double most=hop_leg_length(l);
    auto boot=[&](double roll,const HopM& heading){return hop_mm(heading,hop_mm(hop_pitch(roll),flat));};
    auto ankle_on_toe=[&](double roll){return hop_add(hop.toe,hop_mv(boot(roll,hop.boot),l.toe),-1);};
    if(!hop.planted && !hop.landed && e>=land_ms && e<hop_period-hop_land/2) {
        // As far ahead as the step goes, or as the leg reaches from this height.
        HopV p=hop_add(hop_add(at,right,land_side),ahead,land_along);
        p[1]=hop_floor(p[0],p[2],floor)-hop_ankle;
        const HopV from=hop_add(p,hip,-1);
        const double out=hop_dot(from,ahead),rest=hop_dot(from,from)-out*out,reach=std::sqrt(std::max(0.0,most*most-rest))-4;
        if(out>reach) p=hop_add(p,ahead,reach-out);
        hop.boot=turn;hop.toe=hop_add(p,hop_mv(boot(0,turn),l.toe));
        hop.planted=hop.landed=true;hop.lifted=false;++hop_plants;
    }
    HopV ankle{};double roll=0;
    if(hop.planted) {
        // Rolls up on its toe late in the step, sooner if the leg runs out.
        const double u=(land_along-hop_dot(hop_add(ankle_on_toe(0),at,-1),ahead))/(step_ahead+step_behind);
        roll=0.55*std::clamp((u-0.6)/0.4,0.0,1.0);
        while(roll<=hop_roll && hop_len(hop_add(ankle_on_toe(roll),hip,-1))>most) roll+=0.05;
        if(roll>hop_roll || (low?e>=lift_ms || e<land_ms:u>1.1)) {
            // Off the floor from where the boot was shown last.
            hop.planted=false;++hop_lifts;
            if(!low && u<0.9) ++hop_lets_go;
            const HopV off=hop_add(ankle_on_toe(std::min(roll,hop_roll)),at,-1);
            hop.lifted=true;hop.lift={hop_dot(off,ahead),hop_dot(off,right),floor-at[1]-off[1]-hop_ankle};
            hop.lift_ms=now;hop.lift_roll=std::min(roll,hop_roll);
        } else ankle=ankle_on_toe(roll);
    }
    if(!hop.planted) {
        const double kick=now-e;
        if(!hop.lifted) {   // the first kick: from behind, as after a step
            hop.lifted=true;hop.lift={-hop_behind,hop_side,55};hop.lift_roll=0.55;
            hop.lift_ms=kick+hop_land-(hop_period-hop_land);
            if(low) {   // from where the crouch walk has it
                HopM m=hop_mm(turn,hop_matrix(crouch_qnorm(hop_live_pelvis)));HopV p=hop_add(hop.last,hop_mv(m,l.hip));
                m=hop_mm(m,hop_matrix(hop_live_leg[0]));p=hop_add(p,hop_mv(m,l.thigh));
                m=hop_mm(m,hop_matrix(hop_live_leg[1]));p=hop_add(hop_add(p,hop_mv(m,l.shin)),at,-1);
                hop.lift={hop_dot(p,ahead),hop_dot(p,right),std::max(0.0,floor-at[1]-p[1]-hop_ankle)};
                hop.lift_ms=now;hop.lift_roll=0;
            }
        }
        const double land=kick+land_ms+(hop.landed?hop.period:0);
        const double u=std::clamp((now-hop.lift_ms)/std::max(1.0,land-hop.lift_ms),0.0,1.0),s=hop_ease(u);
        const double along=hop.lift[0]+(land_along-hop.lift[0])*(0.8*s+0.2*u),side=hop.lift[1]+(land_side-hop.lift[1])*s;
        const double up=hop.lift[2]*(1-u)+(low?(hop.pace>2?hop_low_arc_run:hop_low_arc):hop_arc)*std::sin(3.141592653589793*std::pow(u,0.75))*(1-0.35*u);
        roll=hop.lift_roll+(-0.12-hop.lift_roll)*u+(low?0.25:0.75)*std::sin(3.141592653589793*u)*(1-u);
        ankle=hop_add(hop_add(at,ahead,along),right,side);ankle[1]=floor-hop_ankle-up;
    }
    const HopM foot=boot(roll,hop.planted?hop.boot:turn);
    HopM local[3];
    const HopV reached=hop_solve(l,body,hip,ankle,knee,foot,local);
    hop.roll=roll;hop.slip=hop.planted?hop_len(hop_add(reached,ankle,-1)):0;
    hop.settled=hop.planted && w>=1;
    for(int i=0;i<3;++i)leg[i]=hop_quat(local[i]);
    return w;
}
// 0x800b42ec entry: the pelvis composed under Duke's root (0x800987cc, or
// 0x80097c04 while firing). The root's own offset is zero there.
static PSX_RL_OBJ HopV look_shift{};   // the walk's and the landing's own (walk_look.inc, D08AL)
PSX_RL_COPY(look_shift)
static void hop_root(CPUState* cpu) {
    if((hop.height==0 && hop.shift==HopV{} && look_shift==HopV{}) || (cpu->gpr[31]!=0x800988c8u && cpu->gpr[31]!=0x80097d74u) || cpu->gpr[21]!=player || cpu->gpr[4]!=0x1f800000u) return;
    for(unsigned i=0;i<3;++i) if(i==1 || hop.shift[i]+look_shift[i]!=0)
        psx_mod_write_word(0x1f800014u+4*i,(uint32_t)(int32_t)std::lround(hop.shift[i]+look_shift[i]+(i==1?hop.height:0)));
}
