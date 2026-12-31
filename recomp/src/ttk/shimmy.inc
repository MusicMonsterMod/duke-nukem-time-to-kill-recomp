// D08AJ3, D08AJ5: the host-driven shimmy (Modernized): along a ledge, round its
// corners, and under a climbable ceiling. Notes 696 and 697.
//
// The original moves Duke sideways by the root keys of clips 152 / 153: 0.9
// seconds a step, a wait before the first and after every one, and a stretch of
// each going backward. Here the original stays in its hang idle (149) all the
// time, the one state in which it reads pull-up, drop and grab, and this
// file moves the root at the user's chosen pace. shimmy_pose.inc poses him.
//
// Where Duke may go is still the original's own ledge test (0x8007e340: a
// top to hold, clear above, a drop below, the height within a step), asked for
// a hand every shimmy_grid units along the lip, ahead of him. The wall he runs
// against is a ray's. A corner is taken only when the original's test holds
// both hands on the new face as well.
//
// Duke's place is a function of `t`, the distance gone along the lip, plus
// an offset that eases away (a catch above the ledge, a hang not yet squared).
// Vanilla never gets here. DNTTK_SHIMMY=fluid|original (live): SHIMMY on CUSTOMIZE STYLE.
static constexpr double shimmy_top=600,shimmy_gentle=250,shimmy_fast=1.25;   // units a second (user's picks)
static constexpr double shimmy_start_s=.12,shimmy_stop_s=.10,shimmy_turn_s=.15;
static constexpr double shimmy_away=107;    // root to the wall in a settled hang
static constexpr double shimmy_hand=100;    // a resting hand from the root, along the lip
static constexpr double shimmy_body=140;    // root to a wall across the way
static constexpr double shimmy_round=220;   // a corner is rounded over this much of each face
static constexpr double shimmy_seen=450;    // the lip is known this far ahead of the root
static constexpr int shimmy_grid=32;
struct ShimmyHold {uint32_t object=0;uint16_t box=0xffff;int32_t ledge=0;};
struct ShimmySpot {bool ok=false;ShimmyHold hold;};
struct ShimmyFace {double x=0,z=0,t=0;uint16_t yaw=0;};   // the lip point at distance t, and Duke's yaw there
struct ShimmyCorner {bool on=false;double x=0,z=0,t=0;uint16_t yaw[2]{};ShimmyHold hold[2];};   // [0] the face left of it
static PSX_RL_OBJ struct {
    bool on=false,due=false,ceiling=false,carried=false;   // carried: his ledge moves, the original's own steps then
    double t=0,v=0;int want=0;
    ShimmyFace face;ShimmyCorner corner;
    std::map<int,ShimmySpot> spots;          // by grid step along the face from face.t
    double end[2]={1e9,1e9};                 // the last place on this face a hand can hold, left (as -t) and right
    double wall[2]={1e9,1e9};                // the root's own limit by a wall, the same way
    double refused[2]={0,0};                 // seconds before a corner there is tried again
    double off[3]={0,0,0};int yaw_off=0;     // eases to 0
    int32_t wrote[3]={0,0,0};uint32_t hold=0;int32_t hold_at[4]={0,0,0,0};
    int side=0;bool front=false;             // the held direction, as the camera saw it at the press
    double vx=0,vz=0,travel_yaw=0;bool settling=false;   // ceiling
    uint32_t loads=0;bool loaded=false;      // from a savestate, until he is taken over or is off the ledge
    unsigned updates=0,takes=0,corners=0,refusals=0,probes=0,heals=0,stops=0;int why=0;
} shimmy_now;
PSX_RL_COPY(shimmy_now)
static bool first_person_seen();   // first_person.inc
static bool shimmy_enabled() {const char* v=ttk_live_env("DNTTK_SHIMMY");return !v || (std::strcmp(v,"original") && std::strcmp(v,"0"));}
static bool shimmy_hanging() {
    return shimmy_enabled() && input_modern_controls() && !psx_mod_replay_active() && gameplay_context() &&
        psx_mod_read_byte(player+0x22c)==6 && psx_mod_read_byte(player+0x22d)==6 && psx_mod_read_half(player+0x60)==149 &&
        (traversal_state_ready() || hang_weapon_ready());
}
static bool shimmy_overhead() {
    return shimmy_enabled() && input_modern_controls() && !psx_mod_replay_active() && gameplay_context() &&
        psx_mod_read_byte(player+0x22d)==7 && psx_mod_read_half(player+0x60)==149 && ceiling_hang_state() &&
        (traversal_state_ready() || ceiling_weapon_ready());
}
static void shimmy_reset() {const uint32_t loads=shimmy_now.loads;shimmy_now={};shimmy_now.loads=loads;shimmy_now.loaded=true;}
// For pc_input: Left / Right are this file's; between two faces Up and Cross too.
// From the catch on: a direction held through it (or a save made in the original's
// step) would otherwise start 152 / 153 and keep them going.
bool shimmy_owns_sides() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return shimmy_enabled() && input_modern_controls() && !psx_mod_replay_active() && !shimmy_now.carried &&
        psx_mod_read_byte(player+0x22c)==6 && ((a>=147 && a<=149) || a==152 || a==153) && traversal_input_ready();
}
// From the catch's own update on (D08J4A), or a direction held through it goes to the original.
bool shimmy_overhead_owns() {
    if(!traversal_input_ready())return false;
    if(psx_mod_read_byte(player+0x22c)==7 && psx_mod_read_byte(player+0x22d)==9)
        return shimmy_enabled() && input_modern_controls() && !psx_mod_replay_active() && ceiling_hang_state();
    return shimmy_now.on && shimmy_now.ceiling && shimmy_overhead();
}
bool shimmy_between_faces() {
    const auto& s=shimmy_now;
    return s.on && !s.ceiling && s.corner.on && std::abs(s.t-s.corner.t)<shimmy_round-1 && shimmy_hanging();
}
static double shimmy_yaw(double yaw) {return yaw*tau/4096;}
// The update's own time: 10 ticks at 30 updates a second (measured in the hang;
// the clip clock +0xba runs a tenth faster).
static double shimmy_seconds() {return std::clamp(double(psx_mod_read_word(0x800d21fc)),1.0,40.0)/300;}
static bool shimmy_object_moved() {
    auto& s=shimmy_now;const uint32_t o=psx_mod_read_word(player+0x17c);
    const bool valid=o>=0x80010000u && o<=0x801fff00u && !(o&3);
    int32_t at[4]={0,0,0,0};
    if(valid) {for(int k=0;k<3;++k)at[k]=(int32_t)psx_mod_read_word(o+4+4*k);at[3]=psx_mod_read_half(o+0x1c);}
    const bool moved=o==s.hold && !std::equal(at,at+4,s.hold_at);
    s.hold=o;std::copy(at,at+4,s.hold_at);
    return moved;
}
// How fast the player asks him to go, signed along the held way.
static double shimmy_pace(const InputFrame& f) {
    const bool fast=f.push>0?f.held[walk]:input_running();   // keys: ALWAYS RUN, Caps Lock and Shift (D09G)
    // Keys give the whole of the pace; a stick what it leans, and at its rim the fast one.
    double pace=shimmy_top;
    if(const double lean=f.push;lean>0) {
        pace=shimmy_gentle+(shimmy_top-shimmy_gentle)*std::clamp((lean-.05)/.80,0.0,1.0);
        pace*=1+(shimmy_fast-1)*std::clamp((lean-.90)/.07,0.0,1.0);
    }
    return fast?shimmy_top*shimmy_fast:pace;
}
static double shimmy_speed(double v,double goal,double dt) {
    const double rate=v*goal<0?2*shimmy_top/shimmy_turn_s:std::abs(goal)>std::abs(v)?shimmy_top/shimmy_start_s:shimmy_top/shimmy_stop_s;
    return v+std::clamp(goal-v,-rate*dt,rate*dt);
}
static bool shimmy_firing(const InputFrame& f) {
    return f.held[fire] && !f.held[holster] && !f.held[interact] && climb_fire_hold_ready();
}

// The original's tests read the posed hands: they get hands of their own.
struct ShimmyHands {
    uint32_t at[2]{},saved[2][3]{};bool ok=false;
    ShimmyHands() {
        const uint32_t model=psx_mod_read_word(player+0x40),mats=psx_mod_read_word(player+0x3c);
        if(model<0x80010000 || model>0x801fff00 || mats<0x80010000 || mats>0x801fe000)return;
        for(int i=0;i<2;++i) {
            at[i]=mats+32*psx_mod_read_byte(model+0x24+(i?15:12))+0x14;
            for(int k=0;k<3;++k)saved[i][k]=psx_mod_read_word(at[i]+4*k);
        }
        ok=true;
    }
    void put(double x,double y,double z) {
        const int32_t p[3]={int32_t(std::lround(x)),int32_t(std::lround(y)),int32_t(std::lround(z))};
        for(int i=0;i<2;++i)for(int k=0;k<3;++k)psx_mod_write_word(at[i]+4*k,uint32_t(p[k]));
    }
    ~ShimmyHands() {if(ok)for(int i=0;i<2;++i)for(int k=0;k<3;++k)psx_mod_write_word(at[i]+4*k,saved[i][k]);}
};
// One question to the original, everything it writes put back.
struct ShimmyKeep {
    HullState hull=hull_save();uint32_t ledge=psx_mod_read_word(player+0x1c8);
    uint16_t yaw[2]={psx_mod_read_half(player+0x1c),psx_mod_read_half(player+0x24)};
    uint16_t root[3]={psx_mod_read_half(player+0xfc),psx_mod_read_half(player+0xfe),psx_mod_read_half(player+0x100)};
    ~ShimmyKeep() {
        hull_restore(hull);psx_mod_write_word(player+0x1c8,ledge);
        psx_mod_write_half(player+0x1c,yaw[0]);psx_mod_write_half(player+0x24,yaw[1]);
        for(int k=0;k<3;++k)psx_mod_write_half(player+0xfc+2*k,root[k]);
    }
};
static void shimmy_take_hold(const ShimmyHold& h) {
    psx_mod_write_word(player+0x17c,h.object);psx_mod_write_half(player+0x180,h.box);psx_mod_write_word(player+0x1c8,uint32_t(h.ledge));
}
static ShimmyHold shimmy_hold() {return {psx_mod_read_word(player+0x17c),psx_mod_read_half(player+0x180),(int32_t)psx_mod_read_word(player+0x1c8)};}
// Can a hand hold the lip point (x,z) of a face Duke looks at with `yaw`, coming from `from`?
static ShimmySpot shimmy_ask(CPUState* cpu,ShimmyHands& hands,double x,double z,uint16_t yaw,const ShimmyHold& from) {
    const ShimmyKeep keep;ShimmySpot r;++shimmy_now.probes;
    const double a=shimmy_yaw(yaw);
    shimmy_take_hold(from);
    psx_mod_write_half(player+0x1c,yaw);psx_mod_write_half(player+0x24,yaw);
    for(int k=0;k<3;++k)psx_mod_write_half(player+0xfc+2*k,0);
    hands.put(x-std::sin(a)*88,from.ledge,z-std::cos(a)*88);
    int32_t blocked=1;
    r.ok=original_call(cpu,0x8007e340,3,&blocked,0) && !(blocked&0xffff);
    if(r.ok)r.hold=shimmy_hold();
    return r;
}
static void shimmy_lip(const ShimmyFace& f,double t,double& x,double& z) {
    const double a=shimmy_yaw(f.yaw);x=f.x+std::cos(a)*(t-f.t);z=f.z-std::sin(a)*(t-f.t);
}
static const ShimmySpot& shimmy_spot(CPUState* cpu,ShimmyHands& hands,int k) {
    auto& s=shimmy_now;
    const auto found=s.spots.find(k);
    if(found!=s.spots.end())return found->second;
    ShimmySpot spot;
    ShimmyHold from=shimmy_hold();bool asked=true;
    if(k) {const ShimmySpot& near=shimmy_spot(cpu,hands,k>0?k-1:k+1);asked=near.ok;from=near.hold;}
    if(asked) {double x,z;shimmy_lip(s.face,s.face.t+k*shimmy_grid,x,z);spot=shimmy_ask(cpu,hands,x,z,s.face.yaw,from);}
    return s.spots[k]=spot;
}
// Look along the lip to `reach` past the root on this side; an end is found to 4 units.
static void shimmy_look(CPUState* cpu,ShimmyHands& hands,int side,double reach) {
    auto& s=shimmy_now;double& end=s.end[side>0];
    if(end<1e8)return;
    const int from=int(std::floor((s.t-s.face.t)/shimmy_grid)),to=int(std::ceil((s.t-s.face.t+side*reach)/shimmy_grid));
    for(int k=from;side>0?k<=to:k>=to;k+=side) {
        if(shimmy_spot(cpu,hands,k).ok)continue;
        const ShimmySpot& last=shimmy_spot(cpu,hands,k-side);
        double good=(k-side)*shimmy_grid,bad=k*shimmy_grid;
        if(last.ok)while(std::abs(bad-good)>4) {
            const double mid=(good+bad)/2;double x,z;shimmy_lip(s.face,s.face.t+mid,x,z);
            (shimmy_ask(cpu,hands,x,z,s.face.yaw,last.hold).ok?good:bad)=mid;
        }
        end=side*(s.face.t+good);
        return;
    }
}
// A free line: 1 clear, 0 blocked (`hit` is where), -1 unknown.
static int shimmy_line(CPUState* cpu,double x0,double y0,double z0,double x1,double y1,double z1,double* hit=nullptr) {
    const double a[3]={x0,y0,z0},b[3]={x1,y1,z1};double h[3];int kind=0;
    if(!camera_segment_query(cpu,a,b,h,kind,0,nullptr))return -1;
    if(hit)std::copy(h,h+3,hit);
    return kind==0;
}
// The ways across which the body cannot go: his chest and his boots.
static void shimmy_side_wall(CPUState* cpu,int side,double reach) {
    auto& s=shimmy_now;const double a=shimmy_yaw(s.face.yaw),rx=std::cos(a)*side,rz=-std::sin(a)*side;
    double x,z;shimmy_lip(s.face,s.t,x,z);x-=std::sin(a)*shimmy_away;z-=std::cos(a)*shimmy_away;
    const double ledge=(int32_t)psx_mod_read_word(player+0x1c8);double free=1e9;
    for(double y:{60.0,k_hang_drop+300.0}) {
        double hit[3];
        if(shimmy_line(cpu,x,ledge+y,z,x+rx*reach,ledge+y,z+rz*reach,hit)==0)free=std::min(free,(hit[0]-x)*rx+(hit[2]-z)*rz);
    }
    s.wall[side>0]=free<1e8?side*s.t+free-shimmy_body:1e9;
}
// Duke's root at distance t round a corner.
static void shimmy_corner_at(const ShimmyCorner& c,double t,double& x,double& z,double& yaw) {
    const double a=shimmy_yaw(c.yaw[0]),turn=wrap_yaw(shimmy_yaw(c.yaw[1])-a),b=a+turn,e=t-c.t;
    auto on=[&](double h,double along,double& px,double& pz) {
        px=c.x+std::cos(h)*along-std::sin(h)*shimmy_away;pz=c.z-std::sin(h)*along-std::cos(h)*shimmy_away;
    };
    if(std::abs(e)>=shimmy_round) {yaw=e<0?a:b;on(yaw,e,x,z);return;}
    if(turn<0) {
        // Outside: round the edge at the wall's distance, his turn spread wider.
        const double arc=shimmy_away*-turn,u=(e+shimmy_round)/(2*shimmy_round),along=u*(2*shimmy_round+arc),q=std::clamp((u-.1)/.8,0.0,1.0);
        if(along<shimmy_round)on(a,along-shimmy_round,x,z);
        else if(along>shimmy_round+arc)on(b,along-shimmy_round-arc,x,z);
        else on(a-(along-shimmy_round)/shimmy_away,0,x,z);
        yaw=a+turn*q*q*(3-2*q);return;
    }
    // Inside: off both faces by the same distance, where their two lines cross.
    const double k=shimmy_away/(1+std::cos(turn)),mx=c.x-(std::sin(a)+std::sin(b))*k,mz=c.z-(std::cos(a)+std::cos(b))*k;
    const double u=(e+shimmy_round)/(2*shimmy_round),p=(1-u)*(1-u),q=2*u*(1-u),r=u*u;
    double ax,az,bx,bz;on(a,-shimmy_round,ax,az);on(b,shimmy_round,bx,bz);
    x=ax*p+mx*q+bx*r;z=az*p+mz*q+bz*r;yaw=a+turn*u*u*(3-2*u);
}
// The face round the corner on this side, and whether he can go there.
static bool shimmy_corner_find(CPUState* cpu,ShimmyHands& hands,int side,ShimmyCorner& c) {
    auto& s=shimmy_now;const auto no=[&](int why){s.why=why;return false;};   // for the debug port
    const double a=shimmy_yaw(s.face.yaw),fx=std::sin(a),fz=std::cos(a),rx=std::cos(a)*side,rz=-std::sin(a)*side;
    const ShimmyHold here=shimmy_hold();const double y=here.ledge+40;
    double lx,lz;shimmy_lip(s.face,s.t,lx,lz);
    const double end=side>0?s.end[1]-s.t:s.end[0]+s.t,wall=(side>0?s.wall[1]-s.t:s.wall[0]+s.t)+shimmy_body;
    const bool inside=wall<end+60;
    double p[2][3];
    if(inside) {
        for(int i=0;i<2;++i) {
            const double back=shimmy_away+60*i,x=lx-fx*back,z=lz-fz*back;
            if(shimmy_line(cpu,x,y,z,x+rx*(wall+80),y,z+rz*(wall+80),p[i])!=0)return no(1);
        }
    } else {
        const double out=end+170;
        for(int i=0;i<2;++i) {
            const double in=50+60*i,x=lx+rx*out,z=lz+rz*out;
            if(i==0 && (shimmy_line(cpu,lx-fx*shimmy_away,y,lz-fz*shimmy_away,x-fx*shimmy_away,y,z-fz*shimmy_away)!=1 ||
                shimmy_line(cpu,x-fx*shimmy_away,y,z-fz*shimmy_away,x+fx*200,y,z+fz*200)!=1))return no(2);
            if(shimmy_line(cpu,x+fx*in,y,z+fz*in,x+fx*in-rx*400,y,z+fz*in-rz*400,p[i])!=0)return no(3);
        }
    }
    // The new face's line through the two points, met with this one's lip.
    double dx=p[1][0]-p[0][0],dz=p[1][2]-p[0][2];const double length=std::hypot(dx,dz);
    if(length<30 || length>140)return no(4);
    dx/=length;dz/=length;
    const double cross=rx*dz-rz*dx;
    if(std::abs(cross)<.5)return no(5);
    const double at=((p[0][0]-lx)*dz-(p[0][2]-lz)*dx)/cross;
    if(at<0 || at>shimmy_seen+200)return no(6);
    // Into the new wall: back along the way for an outside corner, on along it for an inside one.
    double nx=dz,nz=-dx;
    if((nx*rx+nz*rz>0)!=inside) {nx=-nx;nz=-nz;}
    const uint16_t yaw=uint16_t(int(std::lround(std::atan2(nx,nz)*4096/tau))&4095);
    const double turn=std::abs(wrap_yaw(shimmy_yaw(yaw)-a));
    if(turn<tau/6 || turn>tau/3)return no(7);   // 60 to 120 degrees
    c={};c.on=true;c.x=lx+rx*at;c.z=lz+rz*at;c.t=s.t+side*at;
    const int fresh=side>0,old=1-fresh;
    c.yaw[old]=s.face.yaw;c.yaw[fresh]=yaw;c.hold[old]=here;
    // Every place a hand needs there, asked of the original from his own ledge.
    const double w=shimmy_yaw(yaw);ShimmyHold from=here;
    for(double e=shimmy_round-shimmy_hand;e<=shimmy_round+shimmy_hand+1;e+=25) {
        const ShimmySpot spot=shimmy_ask(cpu,hands,c.x+std::cos(w)*side*e,c.z-std::sin(w)*side*e,yaw,from);
        if(!spot.ok || std::abs(spot.hold.ledge-here.ledge)>32)return no(8);
        from=spot.hold;
    }
    c.hold[fresh]=from;
    // Room for him all the way, and nothing to stand on below.
    double px=0,pz=0;
    for(int i=0;i<=8;++i) {
        double x,z,h;shimmy_corner_at(c,c.t+side*shimmy_round*(i/4.0-1),x,z,h);
        if(i)for(double up:{60.0,double(k_hang_drop)-100,k_hang_drop+300.0})
            if(shimmy_line(cpu,px,here.ledge+up,pz,x,here.ledge+up,z)!=1)return no(9);
        if(i>4 && shimmy_line(cpu,x,here.ledge+60,z,x,here.ledge+1000,z)!=1)return no(10);   // a floor 1024 below is the least the original hangs over
        px=x;pz=z;
    }
    return true;
}
static void shimmy_on_face(const ShimmyFace& f) {
    auto& s=shimmy_now;s.face=f;s.spots.clear();s.end[0]=s.end[1]=s.wall[0]=s.wall[1]=1e9;s.refused[0]=s.refused[1]=0;
}
// Take over a settled hang: the wall in front of him, or (a save made between
// two faces) the nearest one the original lets him hold.
static bool shimmy_take(CPUState* cpu,ShimmyHands& hands) {
    auto& s=shimmy_now;const uint16_t yaw=psx_mod_read_half(player+0x1c)&4095;
    const double x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    const ShimmyHold hold=shimmy_hold();const double y=hold.ledge+40;
    for(int turn:{0,256,-256,512,-512,768,-768,1024,-1024}) {
        const double a=shimmy_yaw(yaw+turn),fx=std::sin(a),fz=std::cos(a),rx=fz,rz=-fx;double p[3][3];
        uint16_t squared=yaw;double lx=x+fx*shimmy_away,lz=z+fz*shimmy_away;bool wall=true;
        for(int i=0;i<3 && wall;++i) {
            const double o=i==2?0:i?30:-30;
            wall=shimmy_line(cpu,x+rx*o,y,z+rz*o,x+rx*o+fx*400,y,z+rz*o+fz*400,p[i])==0;
        }
        // Three points in line are a wall; round a corner's edge they are not.
        const bool flat=wall && std::hypot(p[2][0]-(p[0][0]+p[1][0])/2,p[2][2]-(p[0][2]+p[1][2])/2)<5;
        if((turn || (s.loaded && wall)) && !flat)continue;
        if(wall) {
            const double nx=-(p[1][2]-p[0][2]),nz=p[1][0]-p[0][0],s1=nx*fx+nz*fz<0?-1:1;
            const uint16_t normal=uint16_t(int(std::lround(std::atan2(nx*s1,nz*s1)*4096/tau))&4095);
            // Hanging a little askew (a save made as he came round): square to it.
            if(turn || s.loaded || std::abs(((normal-yaw+2048)&4095)-2048)<300)squared=normal;
        }
        if(wall) {
            // Straight ahead of him on the wall he is squared to.
            const double b=shimmy_yaw(squared),d=(p[2][0]-x)*std::sin(b)+(p[2][2]-z)*std::cos(b);
            if(d<40 || d>300) {if(turn)continue;}
            else {lx=x+std::sin(b)*d;lz=z+std::cos(b)*d;}
        }
        ShimmyFace f{lx,lz,0,squared};double shift=0;bool ok=false;
        const double b=shimmy_yaw(squared);
        for(double o:{0.0,60.0,-60.0,120.0,-120.0,200.0,-200.0}) {
            if(o!=0 && !turn && !s.loaded)break;   // in play the original put him there
            ok=true;
            for(double h:{-shimmy_hand,shimmy_hand})
                ok=ok && shimmy_ask(cpu,hands,lx+std::cos(b)*(o+h),lz-std::sin(b)*(o+h),squared,hold).ok;
            shift=o;
            if(ok)break;
        }
        if(!ok && turn==0 && !s.loaded) {ok=true;shift=0;}
        if(!ok)continue;
        if(turn || shift!=0)++s.heals;
        const auto counts=s;s={};
        s.updates=counts.updates;s.takes=counts.takes+1;s.corners=counts.corners;s.refusals=counts.refusals;s.probes=counts.probes;s.heals=counts.heals;s.stops=counts.stops;
        s.hold=counts.hold;std::copy(counts.hold_at,counts.hold_at+4,s.hold_at);s.side=counts.side;s.front=counts.front;
        s.on=true;s.loads=psx_mod_savestate_loads();
        shimmy_on_face(f);s.t=shift;
        const double rx1=lx+std::cos(b)*shift-std::sin(b)*shimmy_away,rz1=lz-std::sin(b)*shift-std::cos(b)*shimmy_away;
        s.off[0]=x-rx1;s.off[1]=(int32_t)psx_mod_read_word(player+8)-(hold.ledge+k_hang_drop);s.off[2]=z-rz1;
        s.yaw_off=((yaw-squared+2048)&4095)-2048;
        return true;
    }
    s.loaded=false;   // nothing to square him to: where he hangs is where he stays
    return false;
}
static int shimmy_side(const InputFrame& f) {
    auto& s=shimmy_now;const int held=int(f.held[move_right])-int(f.held[move_left]);
    // Which of Duke's sides that is, is settled at the press: a corner turns him under a held key.
    // Seen from right beside him (as after a corner) the last answer stands, so the same key still goes on.
    if(held!=s.side) {
        s.side=held;
        const double off=std::abs(wrap_yaw(view_yaw()-shimmy_yaw(psx_mod_read_half(player+0x1c)&4095)))-tau/4;
        if(std::abs(off)>tau/18)s.front=off>0;
    }
    return s.front?-held:held;
}
static void shimmy_step(CPUState* cpu) {
    auto& s=shimmy_now;const auto& f=input_snapshot(Context::Gameplay);const double dt=shimmy_seconds();
    ++s.updates;
    ShimmyHands hands;
    const bool moved=shimmy_object_moved();
    s.carried=moved;
    if(!hands.ok || moved) {s.on=false;return;}
    const int32_t at[3]={(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12)};
    // Put somewhere else, or a new hang: start over from there.
    if(s.on && (s.ceiling || s.loads!=psx_mod_savestate_loads() || std::hypot(at[0]-s.wrote[0],at[2]-s.wrote[2])>64))s.on=false;
    if(!s.on && !shimmy_take(cpu,hands))return;
    hang_settling=false;
    const bool free=traversal_input_ready() && !(psx_mod_read_word(player+0x224)&0x20200241u) &&
        !(psx_mod_read_word(0x800c2824+4*std::min<unsigned>(psx_mod_read_half(player+0x74),279))&8);
    const int asked=shimmy_side(f);
    const bool stop=!free || shimmy_firing(f) || f.held[jump] || f.held[move_back];
    double goal=stop?0:asked*shimmy_pace(f);
    auto& c=s.corner;
    const auto between=[&]{return c.on && std::abs(s.t-c.t)<shimmy_round;};
    // Between two faces there is no hang to rest in: on to the nearer one.
    if(between() && goal==0) {const double e=s.t-c.t;goal=(e!=0?(e>0?1:-1):s.v<0?-1:1)*std::max(400.0,std::min(shimmy_top,std::abs(s.v)));}
    s.want=goal>0?1:goal<0?-1:0;
    const double was=s.v;s.v=shimmy_speed(s.v,goal,dt);
    const int side=s.v>0?1:s.v<0?-1:0;
    for(double& r:s.refused)r=std::max(0.0,r-dt);
    double next=s.t+(was+s.v)/2*dt;
    if(!between() && side) {
        shimmy_look(cpu,hands,side,shimmy_seen);shimmy_side_wall(cpu,side,shimmy_seen+shimmy_body);
        const double hand_limit=s.end[side>0]-shimmy_hand,limit=std::min(hand_limit,s.wall[side>0]);
        const bool toward=c.on && (c.t-s.t)*side>0;
        if(!toward && limit-side*s.t<shimmy_seen-shimmy_hand && s.refused[side>0]<=0 && !stop) {
            ShimmyCorner n;
            if(shimmy_corner_find(cpu,hands,side,n)) {c=n;++s.corners;}
            else {s.refused[side>0]=.5;++s.refusals;}
        }
        if(!(c.on && (c.t-s.t)*side>0)) {
            // Brake into the end of the way, and never past it.
            const double room=std::max(0.0,limit-side*s.t),most=std::sqrt(2*room*shimmy_top/shimmy_stop_s);
            if(std::abs(s.v)>most) {s.v=side*most;next=s.t+s.v*dt;if(room<1)++s.stops;}
            if(side*next>limit)next=room>0?side*limit:s.t;
        }
    }
    const double before=s.t;s.t=next;
    double x,z,yaw;const double e=s.t-c.t;
    if(c.on && (between() || (std::abs(before-c.t)<shimmy_round))) {
        shimmy_corner_at(c,s.t,x,z,yaw);
        shimmy_take_hold(c.hold[e>0]);
        if(!between()) {
            // On a face again; the original's hold and height there.
            const int now=e>0;const double a=shimmy_yaw(c.yaw[now]);
            shimmy_on_face({c.x+std::cos(a)*e,c.z-std::sin(a)*e,s.t,c.yaw[now]});
        }
    } else {
        yaw=shimmy_yaw(s.face.yaw);shimmy_lip(s.face,s.t,x,z);x-=std::sin(yaw)*shimmy_away;z-=std::cos(yaw)*shimmy_away;
        if(s.t!=before) {
            const double g=(s.t-s.face.t)/shimmy_grid;const int k=int(std::floor(g));
            const ShimmySpot p=shimmy_spot(cpu,hands,k),q=shimmy_spot(cpu,hands,k+1);
            if(p.ok || q.ok) {
                ShimmyHold h=!q.ok || (p.ok && g-k<.5)?p.hold:q.hold;
                if(p.ok && q.ok)h.ledge=int32_t(std::lround(p.hold.ledge+(q.hold.ledge-p.hold.ledge)*(g-k)));
                shimmy_take_hold(h);
            }
        }
        if(c.on && std::abs(e)>shimmy_seen+250)c={};
    }
    shimmy_object_moved();   // the hold may be another object now: its place is noted
    // What is left of the way in: a catch settles as before (D08X), the rest gently.
    for(int k:{0,2})s.off[k]*=std::exp(-10*dt);
    s.yaw_off=int(s.yaw_off*std::exp(-10*dt));
    double& oy=s.off[1];
    if(std::abs(oy)>900)s.on=false;   // not this ledge
    else if(std::abs(oy)<=24)oy=0;else oy-=oy>0?std::max(oy/3,24.0):std::min(oy/3,-24.0);
    if(!s.on)return;
    const int32_t ledge=(int32_t)psx_mod_read_word(player+0x1c8);
    s.wrote[0]=int32_t(std::lround(x+s.off[0]));s.wrote[1]=int32_t(std::lround(ledge+k_hang_drop+oy));s.wrote[2]=int32_t(std::lround(z+s.off[2]));
    for(int k=0;k<3;++k)if(at[k]!=s.wrote[k])psx_mod_write_word(player+4+4*k,uint32_t(s.wrote[k]));
    const uint16_t heading=uint16_t((int(std::lround(yaw*4096/tau))+s.yaw_off)&4095);
    // Seen through his eyes the view comes round the corner with him; the
    // mouse still looks where it likes. In third person the camera stays free.
    if(first_person_seen()) {
        const double come=wrap_yaw(shimmy_yaw(heading-int(psx_mod_read_half(player+0x1c)&4095)));
        if(come!=0 && std::abs(come)<.5) {ttk::yaw=wrap_yaw(ttk::yaw+come);carried_yaw+=come;}
    }
    psx_mod_write_half(player+0x1c,heading);psx_mod_write_half(player+0x24,heading);
}
// Under the bars: his own velocity over the grates, each step asked of the original.
static bool shimmy_grate(CPUState* cpu,ShimmyHands& hands,double dx,double dz,bool commit) {
    const HullState hull=hull_save();const ShimmyHold hold=shimmy_hold();
    uint16_t root[3];for(int k=0;k<3;++k)root[k]=psx_mod_read_half(player+0xfc+2*k);
    hands.put((int32_t)psx_mod_read_word(player+4),hold.ledge,(int32_t)psx_mod_read_word(player+12));
    psx_mod_write_half(player+0xfc,uint16_t(int16_t(std::lround(dx))));psx_mod_write_half(player+0xfe,0);psx_mod_write_half(player+0x100,uint16_t(int16_t(std::lround(dz))));
    int32_t blocked=1;++shimmy_now.probes;
    const bool ok=original_call(cpu,0x8007e6f8,4,&blocked,0) && !(blocked&0xffff);
    for(int k=0;k<3;++k)psx_mod_write_half(player+0xfc+2*k,root[k]);
    if(!ok || !commit) {hull_restore(hull);shimmy_take_hold(hold);}
    return ok;
}
// Where the original's hang idle 149 settles under the bars (its hands at them).
static constexpr int32_t k_bars_drop=427;
static void shimmy_overhead_step(CPUState* cpu) {
    auto& s=shimmy_now;const auto& f=input_snapshot(Context::Gameplay);const double dt=shimmy_seconds();
    ++s.updates;
    const int32_t at[3]={(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12)};
    const bool moved=shimmy_object_moved();
    {
        ShimmyHands hands;
        if(!hands.ok || moved) {s.on=false;return;}
        if(s.on && (!s.ceiling || s.loads!=psx_mod_savestate_loads() || std::hypot(at[0]-s.wrote[0],at[2]-s.wrote[2])>64))s.on=false;
        if(!s.on) {
            const uint32_t hold=s.hold;int32_t hold_at[4];std::copy(s.hold_at,s.hold_at+4,hold_at);
            const unsigned takes=s.takes,updates=s.updates,probes=s.probes;s={};s.takes=takes+1;s.updates=updates;s.probes=probes;
            s.hold=hold;std::copy(hold_at,hold_at+4,s.hold_at);
            s.on=s.ceiling=true;s.loads=psx_mod_savestate_loads();
            // A catch out of a jump starts with the jump's arms and sinks to the
            // hang's height over the next updates (D08J4A).
            s.settling=true;s.wrote[1]=at[1];
            s.travel_yaw=psx_mod_read_half(player+0x1c)&4095;
        }
        const bool free=traversal_input_ready() && !(psx_mod_read_word(player+0x224)&0x20200241u);
        const double lean=std::min(1.0,std::hypot(double(f.move_x),double(f.move_y)));
        const bool go=free && lean>.05 && !shimmy_firing(f) && !f.held[crouch] && !f.held[jump];
        double gx=0,gz=0;
        if(go) {
            const auto dir=movement(view_yaw(),f.move_x,f.move_y);const double n=std::max(1e-6,std::hypot(double(dir.x),double(dir.z)));
            const int wanted=int(std::lround(std::atan2(dir.x,dir.z)*4096/tau))&4095,heading=psx_mod_read_half(player+0x1c)&4095;
            const int error=((wanted-heading+2048)&4095)-2048,rate=std::max(1,int(std::lround(ceiling_turn_rate*30*dt)));
            if(error) {const int turned=(heading+std::clamp(error,-rate,rate))&4095;psx_mod_write_half(player+0x1c,turned);psx_mod_write_half(player+0x24,turned);++ceiling_turns;}
            const double pace=shimmy_pace(f);gx=dir.x/n*pace;gz=dir.z/n*pace;
        }
        // The same start, stop and turn times, on both axes at once.
        const double dvx=gx-s.vx,dvz=gz-s.vz,dv=std::hypot(dvx,dvz);
        if(dv>0) {
            const double along=s.vx*gx+s.vz*gz,rate=(along<0?2*shimmy_top/shimmy_turn_s:go?shimmy_top/shimmy_start_s:shimmy_top/shimmy_stop_s)*dt,k=std::min(1.0,rate/dv);
            s.vx+=dvx*k;s.vz+=dvz*k;
        }
        const double speed=std::hypot(s.vx,s.vz);
        if(speed>1) {
            const double y=at[1],lead=140;
            auto open=[&](double dx,double dz) {
                const double n=std::hypot(dx,dz);if(n<1e-3)return true;
                const double ux=dx/n,uz=dz/n,reach=n+lead;
                return shimmy_grate(cpu,hands,ux*reach,uz*reach,false) &&
                    shimmy_line(cpu,at[0],y-300,at[2],at[0]+ux*reach,y-300,at[2]+uz*reach)==1 &&
                    shimmy_line(cpu,at[0],y+200,at[2],at[0]+ux*reach,y+200,at[2]+uz*reach)==1;
            };
            double dx=s.vx*dt+s.off[0],dz=s.vz*dt+s.off[2];
            // At the edge of the bars he slides along it.
            if(!open(s.vx*dt,s.vz*dt)) {
                const bool first=std::abs(s.vx)>=std::abs(s.vz);
                if(open(first?s.vx*dt:0,first?0:s.vz*dt)) {(first?s.vz:s.vx)=0;(first?dz:dx)=0;}
                else if(open(first?0:s.vx*dt,first?s.vz*dt:0)) {(first?s.vx:s.vz)=0;(first?dx:dz)=0;}
                else {s.vx=s.vz=dx=dz=0;++s.stops;}
            }
            const int32_t ix=int32_t(std::lround(dx)),iz=int32_t(std::lround(dz));
            if((ix || iz) && shimmy_grate(cpu,hands,ix,iz,true)) {
                psx_mod_write_word(player+4,uint32_t(at[0]+ix));psx_mod_write_word(player+12,uint32_t(at[2]+iz));
                s.t+=std::hypot(double(ix),double(iz));
            }
            s.off[0]=dx-ix;s.off[2]=dz-iz;
            if(std::hypot(s.vx,s.vz)>1)s.travel_yaw=std::atan2(s.vx,s.vz)*4096/tau;
        } else s.off[0]=s.off[2]=0;
        s.v=std::hypot(s.vx,s.vz);s.want=go;
        shimmy_object_moved();
    }
    // The original hangs him from his left hand's drawn place (0x80055178), so a
    // lifted hand would throw him up and down: his height is written over it.
    const int32_t y=(int32_t)psx_mod_read_word(player+0x1c8)+k_bars_drop;
    s.wrote[0]=(int32_t)psx_mod_read_word(player+4);s.wrote[2]=(int32_t)psx_mod_read_word(player+12);
    const int32_t down=y-s.wrote[1];
    if(std::abs(down)<=24)s.settling=false;
    const int32_t step=s.settling?std::max(std::abs(down)/3,24):24;   // on: no jump when the grates are at two heights
    s.wrote[1]+=std::clamp(down,-step,step);
    if(s.wrote[1]!=at[1])psx_mod_write_word(player+8,uint32_t(s.wrote[1]));
}
// 0x8005a210: a new player update. The hang handler can run twice in one.
static void shimmy_begin() {
    shimmy_now.due=true;
    if(!shimmy_hanging() && !shimmy_overhead()) {
        if(shimmy_now.on) {shimmy_now.on=false;shimmy_now.v=shimmy_now.vx=shimmy_now.vz=0;}
        shimmy_now.side=0;if(psx_mod_read_byte(player+0x22c)!=6)shimmy_now.loaded=false;
    }
}
// 0x80055e80, right after the original's own hang code (0x800471ec, 0x800476e0)
// has read pull-up, drop and grab: still hanging, he is moved.
static void shimmy_dispatch(CPUState* cpu) {
    if(cpu->gpr[4]!=player || guest_busy)return;
    if(!shimmy_now.due) {
        // The hang code ran again in the same update: what it wrote is put back.
        if(shimmy_now.on && (shimmy_now.ceiling?shimmy_overhead():shimmy_hanging()))
            for(int k=0;k<3;++k)psx_mod_write_word(player+4+4*k,uint32_t(shimmy_now.wrote[k]));
        return;
    }
    if(shimmy_hanging()) {shimmy_now.due=false;shimmy_step(cpu);}
    else if(shimmy_overhead()) {shimmy_now.due=false;shimmy_overhead_step(cpu);}
}
// 0x800411b8, before every late pose: what shimmy_pose.inc needs to know.
static void shimmy_tell_pose(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634u)return;
    auto& s=shimmy_now;ShimmyMotion m;m.dt=shimmy_seconds();
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    m.active=s.on && psx_mod_read_half(player+0x60)==149 && mode==(s.ceiling?7u:6u);
    if(!m.active) {shimmy_pose_update(m);return;}   // eases out over the pull-up or the drop
    m.want=s.want;m.speed=s.v;m.travel=s.t;
    m.gun_arm=psx_mod_read_byte(player+0x3b8)!=0 || (psx_mod_read_word(0x800c2824+4*std::min<unsigned>(psx_mod_read_half(player+0x74),279))&8);
    if(s.ceiling) {m.ceiling=true;m.travel_yaw=s.travel_yaw;m.yaw=psx_mod_read_half(player+0x1c)&4095;shimmy_pose_update(m);return;}
    const auto& c=s.corner;double x,z;
    const bool corner=c.on && std::abs(s.t-c.t)<shimmy_seen;
    if(corner && std::abs(s.t-c.t)<shimmy_round) {
        const int now=s.t>c.t;const double a=shimmy_yaw(c.yaw[now]),e=s.t-c.t;x=c.x+std::cos(a)*e;z=c.z-std::sin(a)*e;m.yaw=c.yaw[now];
    } else {shimmy_lip(s.face,s.t,x,z);m.yaw=s.face.yaw;}
    m.ledge[0]=x;m.ledge[1]=(int32_t)psx_mod_read_word(player+0x1c8)+s.off[1];m.ledge[2]=z;
    if(corner) {
        m.corner=true;m.corner_at[0]=c.x;m.corner_at[1]=m.ledge[1];m.corner_at[2]=c.z;
        m.yaw_left=c.yaw[0];m.yaw_right=c.yaw[1];m.corner_travel=c.t;
    }
    // A hand does not reach past the lip's end, unless it is a corner he takes.
    const bool left=corner && c.t<s.t,right=corner && c.t>s.t;
    if(!left && s.end[0]<1e8)m.room_left=std::max(shimmy_hand,s.end[0]+s.t)+28;
    if(!right && s.end[1]<1e8)m.room_right=std::max(shimmy_hand,s.end[1]-s.t)+28;
    shimmy_pose_update(m);
}
// A flow mantle starts from the pose shown last (mantle_flow.inc) and blends
// from there itself.
static void shimmy_pose_yield() {if(mflow.active && !shimmy_now.on)shimmy_pose_reset();}
static const char* shimmy_debug_json() {
    static char buffer[520];const auto& s=shimmy_now;
    std::snprintf(buffer,sizeof buffer,"{\"on\":%s,\"ceiling\":%s,\"t\":%.1f,\"v\":%.1f,\"want\":%d,\"end\":[%.0f,%.0f],\"wall\":[%.0f,%.0f],\"corner\":%s,\"corner_t\":%.0f,\"off\":[%.1f,%.1f,%.1f],\"updates\":%u,\"takes\":%u,\"corners\":%u,\"refusals\":%u,\"probes\":%u,\"heals\":%u,\"stops\":%u,\"why\":%d}",
        s.on?"true":"false",s.ceiling?"true":"false",s.t,s.v,s.want,std::min(s.end[0],99999.0),std::min(s.end[1],99999.0),std::min(s.wall[0],99999.0),std::min(s.wall[1],99999.0),s.corner.on?"true":"false",s.corner.t,s.off[0],s.off[1],s.off[2],
        s.updates,s.takes,s.corners,s.refusals,s.probes,s.heals,s.stops,s.why);
    return buffer;
}
