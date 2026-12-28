// D08A59: thrown pipe bombs and Dynamite tumble in flight and come to rest at
// natural angles; the Holy Hand Grenade wobbles and rocks back upright.
// Included in modern_controls.cpp after hhg_look.inc. Modernized only (Vanilla
// never runs it). Note 632.
//
// The projectile draw loop 0x8006d08c draws a round through 0x8003177c (round
// in s3, model in s2): the rotation from the angles at round +0x24 (three
// shorts, 4096 a turn, 0x8002afe4), the translation the round's position
// (+4), loaded by 0x800292a0 (return 0x80031900). The matrix is stored by
// rows and the draw takes its transpose: row r is model axis r in the world.
// Thrown pipe bombs (type 4) and Dynamite (12) keep angles 0,0,0 from the
// first tick to rest, so both fly and lie along the world z axis whatever the
// throw's direction: perfectly level and all pointing one way. The grenade
// (11) stands upright the same way. Models: pipe bomb 443 (x -19..13, y
// 15..48, z -57..81: a pipe along z, its origin 48 above its underside),
// Dynamite 947 (z -67..81), grenade 944 (y -189..0, origin at its base; the
// D08A47 look rewrites its mesh and bounds in place).
//
// Here, at that transform load and before the frame replay records or
// substitutes it, the stack copy of the matrix takes a pose of our own:
//   pipe bomb, Dynamite: turned to the throw's heading, tumbling end over end
//     about the model's center (rate from the throw speed), slower and given
//     a little roll and heading change on each bounce, then laid down to the
//     nearest lying pose and aligned with the floor's slope once on the
//     ground (a varied resting heading: the throw's plus the bounces' turns);
//   grenade: a light wobble in flight, a tilt on each bounce that rocks back
//     to upright on the ground.
// A floor guard (the D41S floor grid, lamp_bake_floor_height) lifts the drawn
// model so no corner of its bounds sits deeper in the floor than the native
// pose's. Only the draw's transform copy changes: the round's record (angles,
// position, physics, fuse, pickup, detonation) is untouched.
//
// The pose advances once a game frame (frame counter 0x800bcba4) on the live
// thread; each drawn round's matrix and offset of the newest frame ship to the
// redraw workers in the render state (TumbleView), which apply them when the
// frame replay has no in-between copy (its substitution replaces the matrix
// otherwise, from the recorded posed matrices; a turn stays well under the
// replay's 120-degree cut).
// Developer: DNTTK_THROWN_TUMBLE=0 off, DNTTK_THROWN_WOBBLE=0 the grenade
// without its rock, DNTTK_TUMBLE_TRACE=1 a line per pose update.
constexpr uint32_t tumble_draw_ret=0x80031900u,tumble_pool=0x800da978u,tumble_frame_counter=0x800bcba4u;
constexpr int tumble_slots=96,tumble_view_max=16;
struct TumbleView {
    struct Entry {uint32_t round; int16_t m[9]; int16_t pad; int32_t dt[3];};
    Entry e[tumble_view_max];
    int n;
};
PSX_RL_OBJ TumbleView tumble_view{};      // newest live frame's posed rounds (worker: the job's)
PSX_RL_COPY(tumble_view)
PSX_RL uint32_t tumble_view_counter=0;
PSX_RL_COPY(tumble_view_counter)
struct TumbleState {
    bool live=false,launched=false;
    uint8_t type=0;
    uint32_t counter=0,seed=0;
    int32_t start[3]{};
    double pos[3]{},vel[3]{};
    double psi=0,psi_target=0,theta=0,omega=0,phi=0,phi_vel=0;
    double wob_amp=0,wob_phase=0,slope_blend=0;
    int ground=0,still=0,bounces=0;
    bool righting=false;   // grenade: small hops, rights itself
    bool floor=false; float floor_y=0,slope[2]{};   // trace
    bool have_pose=false;
    int16_t m[9]{};
    int32_t dt[3]{};
};
PSX_RL_OBJ TumbleState tumble_state[tumble_slots];
PSX_RL_COPY(tumble_state)
PSX_RL uint64_t tumble_posed=0,tumble_worker_applied=0;
PSX_RL_COPY(tumble_posed) PSX_RL_COPY(tumble_worker_applied)

bool thrown_tumble_enabled() {
    if(!input_modernized()) return false;
    const char* v=ttk_live_env("DNTTK_THROWN_TUMBLE");
    return !(v && v[0]=='0' && !v[1]);
}
bool thrown_wobble_enabled() {
    const char* v=ttk_live_env("DNTTK_THROWN_WOBBLE");
    return !(v && v[0]=='0' && !v[1]);
}

namespace tumble {
constexpr double pi=3.14159265358979323846,deg=pi/180.0;
struct M3 {double a[9];};
inline M3 mul(const M3& x,const M3& y) {
    M3 r;
    for(int i=0;i<3;++i) for(int j=0;j<3;++j) r.a[3*i+j]=x.a[3*i]*y.a[j]+x.a[3*i+1]*y.a[3+j]+x.a[3*i+2]*y.a[6+j];
    return r;
}
inline M3 ident() {return M3{{1,0,0,0,1,0,0,0,1}};}
// Rotation by angle t about the unit axis (x,y,z), acting on column vectors.
inline M3 axis(double x,double y,double z,double t) {
    const double c=std::cos(t),s=std::sin(t),k=1-c;
    return M3{{c+x*x*k,x*y*k-z*s,x*z*k+y*s,
               y*x*k+z*s,c+y*y*k,y*z*k-x*s,
               z*x*k-y*s,z*y*k+x*s,c+z*z*k}};
}
inline double hash01(uint32_t s) {
    s^=s>>16;s*=0x7feb352du;s^=s>>15;s*=0x846ca68bu;s^=s>>16;
    return (s&0xffffffu)/16777216.0;
}
inline double wrap(double a) {while(a>pi) a-=2*pi;while(a<-pi) a+=2*pi;return a;}
inline double approach(double v,double target,double step) {
    const double d=target-v;
    return std::fabs(d)<=step ? target : v+(d>0?step:-step);
}
} // namespace tumble

// One game frame of the pose (live thread only).
void tumble_step(TumbleState& s,uint32_t slot,uint32_t round,uint32_t counter) {
    using namespace tumble;
    const uint8_t type=psx_mod_read_byte(round+0x30);
    int32_t start[3],p[3];
    for(int k=0;k<3;++k) {start[k]=(int32_t)psx_mod_read_word(round+0x14+4*k);p[k]=(int32_t)psx_mod_read_word(round+4+4*k);}
    const uint32_t gap=counter-s.counter;
    if(!s.live || s.type!=type || std::memcmp(s.start,start,sizeof start) || gap>90u) {
        s=TumbleState{};
        s.live=true;s.type=type;std::memcpy(s.start,start,sizeof start);
        s.seed=slot*2654435761u^counter*40503u^(uint32_t)start[0]*7u^(uint32_t)start[2]*13u;
        for(int k=0;k<3;++k) s.pos[k]=p[k];
        s.counter=counter;
        return;
    }
    if(!gap) return;
    s.counter=counter;
    const double frames=gap>4u ? 4.0 : (double)gap;
    double v[3];
    for(int k=0;k<3;++k) {v[k]=(p[k]-s.pos[k])/frames;s.pos[k]=p[k];}
    const double speed=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]),hs=std::hypot(v[0],v[2]);
    // Contact: falling turned to rising (y grows downward), or the
    // horizontal travel reversed (a wall).
    const bool floor_hit=s.vel[1]>3.0 && v[1]<-0.5;
    const double ph=std::hypot(s.vel[0],s.vel[2]);
    const bool wall_hit=ph>4.0 && hs>2.0 && (s.vel[0]*v[0]+s.vel[2]*v[2])<-0.2*ph*hs;
    const bool flat=std::fabs(v[1])<1.5 && std::fabs(s.vel[1])<1.5;
    s.ground=flat ? s.ground+1 : 0;
    s.still=speed<0.5 ? s.still+1 : 0;
    std::memcpy(s.vel,v,sizeof v);
    const uint32_t r=s.seed+(uint32_t)s.bounces*977u;
    if(floor_hit || wall_hit) ++s.bounces;
    if(!s.launched && hs>4.0) {
        s.launched=true;
        s.psi=s.psi_target=std::atan2(v[0],v[2]);
        // Forward end over end: the top end leads (y grows downward).
        s.omega=-std::clamp(speed*(type==11?0.18:0.22),9.0,type==11?26.0:32.0)*deg*(0.85+0.3*hash01(s.seed));
        s.wob_amp=0;s.wob_phase=hash01(s.seed+5)*2*pi;
    }
    if(!s.launched) return;
    const bool on_ground=s.ground>=2 || s.still>=1;
    if(type==11) {
        // Grenade: end over end in flight like the others (a little slower,
        // a heavier orb), slowed on each bounce; on the ground it rights
        // itself (a weighted base, nearest upright turn) and the bounce
        // kicks rock it back to rest.
        // A big hop keeps most of the spin (at least 7 degrees a frame); once
        // the hops are small (rebound under 40 a frame) it rights itself.
        if(floor_hit) {
            s.omega*=0.65+0.15*hash01(r+2);
            if(v[1]>-40.0) s.righting=true;
            else if(std::fabs(s.omega)<7.0*deg) s.omega=(s.omega<0?-7.0:7.0)*deg;
        }
        if(wall_hit) s.omega=-s.omega*0.7;
        if(floor_hit || wall_hit) s.wob_amp=std::min(s.wob_amp+(10.0+6.0*hash01(r+1))*deg,22.0*deg);
        if(on_ground || s.righting) {
            const double target=std::round(s.theta/(2*pi))*(2*pi);
            const double step=std::max(std::fabs(s.omega),6.0*deg);
            s.theta=approach(s.theta,target,std::min(step,14.0*deg));
            s.omega*=0.6;
            if(on_ground) s.wob_amp*=s.still ? 0.84 : 0.9;
            else s.wob_amp=approach(s.wob_amp,0.0,0.5*deg);
        } else {
            s.theta+=s.omega;
            s.wob_amp=approach(s.wob_amp,0.0,1.0*deg);
        }
        if(s.wob_amp<0.3*deg) s.wob_amp=0;
        s.wob_phase=wrap(s.wob_phase+(on_ground?42.0:26.0)*deg);
        s.slope_blend=approach(s.slope_blend,on_ground?1.0:0.0,0.25);
        if(std::fabs(s.theta)>8*pi) s.theta=std::fmod(s.theta,2*pi);
        return;
    }
    if(floor_hit) {
        s.omega*=0.4+0.2*hash01(r+2);
        s.psi_target+=(hash01(r+3)-0.5)*70.0*deg;
        s.phi_vel=std::clamp(s.phi_vel+(hash01(r+4)-0.5)*24.0*deg,-12.0*deg,12.0*deg);
    }
    if(wall_hit) {
        s.omega=-s.omega*0.5;
        s.phi_vel=std::clamp(s.phi_vel+(hash01(r+6)-0.5)*20.0*deg,-12.0*deg,12.0*deg);
    }
    if(on_ground) {
        // Lay it down: the nearest lying pose (the long axis level).
        const double target=std::round(s.theta/pi)*pi;
        const double step=std::max(std::fabs(s.omega),5.0*deg);
        s.theta=approach(s.theta,target,std::min(step,20.0*deg));
        s.omega*=0.6;
        // Both cross-sections are about square (23 x 23 and 32 x 33): the
        // roll about the long axis settles onto the nearest face.
        s.phi_vel=0;
        s.phi=approach(s.phi,std::round(s.phi/(pi/2))*(pi/2),8.0*deg);
        s.slope_blend=approach(s.slope_blend,1.0,0.25);
    } else {
        s.theta+=s.omega;
        s.phi_vel*=0.97;
        s.slope_blend=approach(s.slope_blend,0.0,0.25);
    }
    s.phi=wrap(s.phi+s.phi_vel);
    s.psi=approach(s.psi,s.psi_target,6.0*deg);
    if(std::fabs(s.theta)>8*pi) {const double t=std::fmod(s.theta,2*pi);s.theta=t;}
}

// The posed matrix for the stack copy at m (live: from the state; returns
// false when the native pose stays).
bool tumble_pose(TumbleState& s,uint32_t round,uint32_t model,uint32_t m,int16_t out[9],int32_t dt[3]) {
    using namespace tumble;
    if(!s.launched) return false;
    const uint8_t type=s.type;
    // Native rows (model axis r in the world) and translation.
    M3 W0;
    for(int r=0;r<3;++r) for(int c=0;c<3;++c) W0.a[3*c+r]=(int16_t)psx_mod_read_half(m+2*(3*r+c))/4096.0;
    double t[3];
    for(int k=0;k<3;++k) t[k]=(int32_t)psx_mod_read_word(m+0x14+4*k);
    double lo[3],hi[3];
    for(int k=0;k<3;++k) {lo[k]=(int16_t)psx_mod_read_half(model+0x18+2*k);hi[k]=(int16_t)psx_mod_read_half(model+0x20+2*k);}
    if(!(hi[0]>lo[0] && hi[1]>lo[1] && hi[2]>lo[2]) || hi[0]-lo[0]>4096 || hi[1]-lo[1]>4096 || hi[2]-lo[2]>4096) return false;
    const double c[3]={(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,(lo[2]+hi[2])/2};
    M3 R;
    if(type==11) {
        // The tumble about the horizontal axis across the heading, then the
        // rock: a tilt about that axis and a smaller one along the heading
        // (an ellipse: a weighted base rocking).
        const double cp=std::cos(s.psi),sp=std::sin(s.psi);
        const double w=thrown_wobble_enabled() ? s.wob_amp : 0.0;
        const double a1=w*std::sin(s.wob_phase),a2=0.5*w*std::cos(s.wob_phase);
        R=mul(mul(axis(cp,0,-sp,a1),axis(sp,0,cp,a2)),axis(cp,0,-sp,s.theta));
    } else {
        R=mul(axis(0,1,0,s.psi),mul(axis(1,0,0,s.theta),axis(0,0,1,s.phi)));
    }
    // The floor under the model's center: its height and slope.
    double cw[3];
    for(int k=0;k<3;++k) cw[k]=t[k]+W0.a[3*k]*c[0]+W0.a[3*k+1]*c[1]+W0.a[3*k+2]*c[2];
    float fy=0,sl[2]={0,0};
    const bool floor=lamp_bake_floor_height((float)cw[0],(float)(cw[1]-160.0),(float)cw[2],&fy,sl,true) && fy-cw[1]<1200.0;
    s.floor=floor;s.floor_y=fy;s.slope[0]=sl[0];s.slope[1]=sl[1];
    if(floor && s.slope_blend>0) {
        // Turn the world's up onto the floor's normal (y grows downward).
        double nx=sl[0],ny=-1.0,nz=sl[1];
        const double nn=std::sqrt(nx*nx+ny*ny+nz*nz);nx/=nn;ny/=nn;nz/=nn;
        // axis = up x n, up = (0,-1,0)
        double ax=-nz,az=nx;
        const double an=std::hypot(ax,az),ang=std::acos(std::clamp(-ny,-1.0,1.0));
        if(an>1e-6 && ang<40.0*deg) R=mul(axis(ax/an,0,az/an,ang*s.slope_blend),R);
    }
    const M3 W=mul(R,W0);
    // Keep the native center: t' = t + W0 c - W c.
    double tn[3];
    for(int k=0;k<3;++k) tn[k]=t[k]+(W0.a[3*k]*c[0]+W0.a[3*k+1]*c[1]+W0.a[3*k+2]*c[2])-(W.a[3*k]*c[0]+W.a[3*k+1]*c[1]+W.a[3*k+2]*c[2]);
    // Floor guard: no corner deeper in the floor than the native pose's.
    double pen_new=-1e9,pen_old=-1e9;
    for(int i=0;i<8;++i) {
        const double v[3]={(i&1)?hi[0]:lo[0],(i&2)?hi[1]:lo[1],(i&4)?hi[2]:lo[2]};
        double wn[3],wo[3];
        for(int k=0;k<3;++k) {
            wn[k]=tn[k]+W.a[3*k]*v[0]+W.a[3*k+1]*v[1]+W.a[3*k+2]*v[2];
            wo[k]=t[k]+W0.a[3*k]*v[0]+W0.a[3*k+1]*v[1]+W0.a[3*k+2]*v[2];
        }
        const double pn=floor ? fy+sl[0]*(wn[0]-cw[0])+sl[1]*(wn[2]-cw[2]) : 0.0;
        const double po=floor ? fy+sl[0]*(wo[0]-cw[0])+sl[1]*(wo[2]-cw[2]) : 0.0;
        pen_new=std::max(pen_new,wn[1]-pn);
        pen_old=std::max(pen_old,wo[1]-po);
    }
    // Without a floor, only on the ground: the native underside's height.
    double lift=0;
    if(floor) lift=std::max(0.0,pen_new-std::max(0.0,pen_old));
    else if(s.ground>=1 || s.still>=1) lift=std::max(0.0,pen_new-pen_old);
    tn[1]-=std::min(lift,400.0);
    for(int r=0;r<3;++r) for(int col=0;col<3;++col)
        out[3*r+col]=(int16_t)std::clamp(std::lround(W.a[3*col+r]*4096.0),-32768L,32767L);
    for(int k=0;k<3;++k) dt[k]=(int32_t)std::lround(tn[k]-t[k]);
    (void)round;
    return true;
}

void tumble_write(uint32_t m,const int16_t mm[9],const int32_t dt[3]) {
    for(int i=0;i<9;++i) psx_mod_write_half(m+2*i,(uint16_t)mm[i]);
    for(int k=0;k<3;++k) psx_mod_write_word(m+0x14+4*k,(uint32_t)((int32_t)psx_mod_read_word(m+0x14+4*k)+dt[k]));
}

// 0x800292a0 entry (before the frame replay's record/substitute step).
void thrown_pose(CPUState* cpu) {
    if(cpu->gpr[31]!=tumble_draw_ret) return;
    const uint32_t round=cpu->gpr[19],model=cpu->gpr[18],m=cpu->gpr[5];
    if(round<tumble_pool || round>=tumble_pool+tumble_slots*0x60u || (round-tumble_pool)%0x60u) return;
    const uint8_t type=psx_mod_read_byte(round+0x30);
    if(type!=4 && type!=11 && type!=12) return;
    if(!((m>=0x80010000u && m+0x20u<=0x80200000u) || (m&0x1fffffffu)>=0x1f800000u)) return;
    if(!(model>=0x80010000u && model+0x28u<=0x80200000u) && !(model>=0x80400000u)) return;
    if(psx_mod_replay_active()) {
        for(int i=0;i<tumble_view.n && i<tumble_view_max;++i) if(tumble_view.e[i].round==round) {
            tumble_write(m,tumble_view.e[i].m,tumble_view.e[i].dt);
            ++tumble_worker_applied;
            return;
        }
        return;
    }
    if(!thrown_tumble_enabled()) {tumble_view.n=0;return;}
    const uint32_t counter=psx_mod_read_word(tumble_frame_counter);
    if(counter!=tumble_view_counter) {tumble_view_counter=counter;tumble_view.n=0;}
    const uint32_t slot=(round-tumble_pool)/0x60u;
    TumbleState& s=tumble_state[slot];
    const bool fresh=s.counter!=counter || !s.live;
    if(fresh) {
        tumble_step(s,slot,round,counter);
        s.have_pose=tumble_pose(s,round,model,m,s.m,s.dt);
        static const bool trace=std::getenv("DNTTK_TUMBLE_TRACE")!=nullptr;
        if(trace) std::fprintf(stderr,"[tumble] c=%u slot=%u type=%u pos=%.0f,%.0f,%.0f vel=%.1f,%.1f,%.1f psi=%.1f theta=%.1f omega=%.1f phi=%.1f wob=%.1f slope=%.2f ground=%d still=%d bounces=%d pose=%d dt=%d,%d,%d floor=%d %.0f %.3f,%.3f\n",
            counter,slot,s.type,s.pos[0],s.pos[1],s.pos[2],s.vel[0],s.vel[1],s.vel[2],s.psi/tumble::deg,s.theta/tumble::deg,s.omega/tumble::deg,s.phi/tumble::deg,
            s.wob_amp/tumble::deg,s.slope_blend,s.ground,s.still,s.bounces,s.have_pose?1:0,s.dt[0],s.dt[1],s.dt[2],s.floor?1:0,s.floor_y,s.slope[0],s.slope[1]);
    }
    if(!s.have_pose) return;
    tumble_write(m,s.m,s.dt);
    ++tumble_posed;
    bool listed=false;
    for(int i=0;i<tumble_view.n;++i) listed|=tumble_view.e[i].round==round;
    if(!listed && tumble_view.n<tumble_view_max) {
        auto& e=tumble_view.e[tumble_view.n++];
        e.round=round;std::memcpy(e.m,s.m,sizeof e.m);e.pad=0;std::memcpy(e.dt,s.dt,sizeof e.dt);
    }
}
