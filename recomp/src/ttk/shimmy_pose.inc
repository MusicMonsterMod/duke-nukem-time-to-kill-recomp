// D08AJ4: the hand over hand pose of the ledge shimmy and the ceiling hang
// (Modernized; the style and its numbers were chosen by the user in the
// shimmy lab, note 696).
//
// The motion code moves Duke and fills a ShimmyMotion every player update;
// this file only poses him. All through the hang:
//  * a holding hand is locked to its place in the world on the grip line, so
//    it cannot slip at any pace, pause or reversal;
//  * the other hand lifts, passes and takes hold a reach further on. The
//    strokes are driven by the distance Duke travels; how long a hand is in
//    the air follows from his speed;
//  * the body is laid over the live guest pose (the hang idle 149): it rolls
//    over the holding hand, rises only as far as the arms need, the legs
//    trail as a damped pendulum and the head turns into the move. At rest all
//    of that goes to zero, and the guest's idle breathes under the hands.
// Two bone arms are solved from the live joint offsets, so every costume keeps
// its own proportions. The joint records are written at 0x800411b8, the last
// call before the model build; the rise goes in where the pelvis is composed
// (shimmy_pose_root, at 0x800b42ec, as hop_root). Duke's position, collision
// and camera never change. Drawn frames between updates blend the built joint
// matrices, which needs nothing from here.
//
// The state is host-only: a loaded save starts from the rest pose.
// Developer: DNTTK_SHIMMY_POSE=0 leaves the original pose.
//
// The first part (namespace shimmy) knows nothing of the guest, for
// tests/local/shimmy_pose_native.cpp, which defines SHIMMY_POSE_CORE_ONLY.
// World axes as in the game: x right, y DOWN, z ahead at yaw 0.

struct ShimmyMotion {
    bool active=false;       // hanging (the whole hang, also at rest)
    double weight=1;         // target weight of the pose, 0..1
    int want=0;              // the direction asked for: -1 left, 0 none, 1 right (ceiling: along travel_yaw)
    double speed=0;          // units a second along the ledge, + right
    double travel=0;         // signed distance gone along the EDGE, continuous (also round corners)
    double dt=0;             // seconds this update covers
    double yaw=0;            // game yaw (4096 a turn) of the wall Duke faces, the edge he is on
    double ledge[3]={0,0,0}; // world: the wall's lip straight ahead of Duke (y the ledge top)
    // The nearest corner he can go round, from about 400 units before it until
    // he is 250 past it. Edges by side: `yaw_left` is the wall left of the
    // corner, `yaw_right` the wall right of it.
    bool corner=false;
    double corner_at[3]={0,0,0};
    double yaw_left=0,yaw_right=0;
    double corner_travel=0;  // the value of `travel` at which Duke is level with the corner
    // How far the hands may go left and right of Duke along the edge.
    double room_left=1e9,room_right=1e9;
    bool ceiling=false;      // mode 7: an overhead grip, no wall
    double travel_yaw=0;     // ceiling: the way of positive travel (game yaw)
    bool gun_arm=false;      // the right arm belongs to climb_fire / climb_aim
};

namespace shimmy {
static constexpr double pi=3.141592653589793;
// The user's choices.
static constexpr double top_speed=600,reach_span=300,overlap=.25,lift_height=35,sway=13*pi/180,
    leg_lag=.12,head_turn=22*pi/180,bob=12,stop_time=.10;
// Clip 149 on its settled place: the wrists 32 under the ledge top and 88 out
// from the wall, Duke 456 under the ledge and 107 out from the wall.
static constexpr double grip_drop=32,grip_out=88;
static constexpr double pass_out=26;    // a moving fist stays clear of the wall and the other hand
static constexpr double fist_room=90;
static constexpr double most_rise=130;   // he pulls himself up no further than this
static constexpr double ease_in=.12,ease_out=.10,step_max=1.0/120;
struct V {
    double x=0,y=0,z=0;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(double s) const {return {x*s,y*s,z*s};}
    double dot(V b) const {return x*b.x+y*b.y+z*b.z;}
    V cross(V b) const {return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double len() const {return std::sqrt(dot(*this));}
    V unit() const {const double n=len();return n>1e-9?*this*(1/n):V{0,1,0};}
};
struct M {double m[3][3]={{1,0,0},{0,1,0},{0,0,1}};};
using Q=std::array<double,4>;   // game order x, y, z, w (unit)
static M mul(const M& a,const M& b) {M r;for(int i=0;i<3;++i)for(int j=0;j<3;++j){r.m[i][j]=0;for(int k=0;k<3;++k)r.m[i][j]+=a.m[i][k]*b.m[k][j];}return r;}
static M tr(const M& a) {M r;for(int i=0;i<3;++i)for(int j=0;j<3;++j)r.m[i][j]=a.m[j][i];return r;}
static V mv(const M& a,V v) {return {a.m[0][0]*v.x+a.m[0][1]*v.y+a.m[0][2]*v.z,a.m[1][0]*v.x+a.m[1][1]*v.y+a.m[1][2]*v.z,a.m[2][0]*v.x+a.m[2][1]*v.y+a.m[2][2]*v.z};}
static M rot(V axis,double angle) {   // right hand about a unit axis; about +y it is a game yaw
    const V a=axis.unit();const double c=std::cos(angle),s=std::sin(angle),t=1-c;
    return {{{t*a.x*a.x+c,t*a.x*a.y-s*a.z,t*a.x*a.z+s*a.y},{t*a.x*a.y+s*a.z,t*a.y*a.y+c,t*a.y*a.z-s*a.x},{t*a.x*a.z-s*a.y,t*a.y*a.z+s*a.x,t*a.z*a.z+c}}};
}
static M arc(V a,V b) {   // the shortest turn from a to b
    a=a.unit();b=b.unit();const V x=a.cross(b);const double s=x.len(),c=a.dot(b);
    if(s<1e-7)return c>0?M{}:rot(std::abs(a.y)<.9?a.cross({0,1,0}):a.cross({1,0,0}),pi);
    return rot(x,std::atan2(s,c));
}
static M matrix(const Q& q) {   // 0x8002a5ac: the transpose of the textbook matrix
    const double x=q[0],y=q[1],z=q[2],w=q[3];
    return {{{1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)},{2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)},{2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)}}};
}
static Q quat(const M& a,const Q& near) {   // the sign nearer to `near`
    const auto& m=a.m;Q q{};const double t=m[0][0]+m[1][1]+m[2][2];
    if(t>0) {const double s=2*std::sqrt(1+t);q={(m[1][2]-m[2][1])/s,(m[2][0]-m[0][2])/s,(m[0][1]-m[1][0])/s,s/4};}
    else {
        const int i=m[0][0]>=m[1][1] && m[0][0]>=m[2][2]?0:m[1][1]>=m[2][2]?1:2,j=(i+1)%3,k=(i+2)%3;
        const double s=2*std::sqrt(std::max(1e-12,1+m[i][i]-m[j][j]-m[k][k]));
        q[i]=s/4;q[j]=(m[i][j]+m[j][i])/s;q[k]=(m[i][k]+m[k][i])/s;q[3]=(m[j][k]-m[k][j])/s;
    }
    double n=0,d=0;for(int i=0;i<4;++i){n+=q[i]*q[i];d+=q[i]*near[i];}
    n=(d<0?-1:1)/std::sqrt(std::max(n,1e-12));for(double& v:q)v*=n;
    return q;
}
static double mix(double a,double b,double t) {return a+(b-a)*t;}
static double sm(double a,double b,double v) {const double t=std::clamp((v-a)/(b-a),0.0,1.0);return t*t*(3-2*t);}
static double sign(double v) {return v>0?1:v<0?-1:0;}
static double angle_of(double game_yaw) {return game_yaw*2*pi/4096;}
static double turn_to(double from,double to) {return std::remainder(to-from,2*pi);}
static V right_of(double a) {return {std::cos(a),0,-std::sin(a)};}
static V ahead_of(double a) {return {std::sin(a),0,std::cos(a)};}

// Duke as the guest poses him this update: ROT ids 0..16.
struct Skeleton {V at;double yaw=0;Q q[17];V offset[17];};
struct Hand {
    bool hold=true;double u=1;      // the stroke, 0..1
    double t=0,from=0,far=0,lift=0; // place on the edge (as `travel`), where it left, how far it went
    V p;double yaw=0;               // world: the wrist, and the heading it holds
};
struct State {
    bool on=false;double w=0;
    ShimmyMotion last;V at;double yaw=0;
    Hand h[2];
    int next=-1,go=0;double q=0,dir=1,ratio=0;
    double roll=0,rollv=0,leg=0,legv=0,leg2=0,leg2v=0,head=0,raise=0,raisev=0,gun=0,busy=0;int want=0;
    V drift[2];                     // the wrists from the guest's, in Duke's frame (leaving)
    double grip_y=0;                // ceiling: the wrists' height, from Duke's own pose
};
struct Result {Q q[17];double raise=0;V shift;double w=0;V wrist[2];double miss[2]={0,0};};

struct Body {M root,pelvis,chest;V up_chest;};   // the guest's pose, world matrices
static Body body_of(const Skeleton& k,double yaw) {
    Body b;b.root=rot({0,1,0},yaw);b.pelvis=mul(b.root,matrix(k.q[0]));b.chest=mul(b.pelvis,matrix(k.q[9]));return b;
}
// The guest's own wrist from Duke's place.
static V guest_wrist(const Skeleton& k,const Body& b,int hand) {
    const int s=hand?13:10;
    const M u=mul(b.chest,matrix(k.q[s])),f=mul(u,matrix(k.q[s+1]));
    return mv(b.pelvis,k.offset[9])+mv(b.chest,k.offset[s])+mv(u,k.offset[s+1])+mv(f,k.offset[s+2]);
}
struct Torso {M turn_pelvis,turn_chest;V shoulder[2];};   // without the rise
static Torso torso_of(const Skeleton& k,const Body& b,V at,double yaw,double roll,double turn) {
    Torso t;t.turn_pelvis=rot(ahead_of(yaw),-roll);
    t.turn_chest=mul(rot(mv(t.turn_pelvis,{0,1,0}),turn),t.turn_pelvis);
    const V chest=at+mv(mul(t.turn_pelvis,b.pelvis),k.offset[9]);
    const M c=mul(t.turn_chest,b.chest);
    t.shoulder[0]=chest+mv(c,k.offset[10]);t.shoulder[1]=chest+mv(c,k.offset[13]);
    return t;
}
static double arm_length(const Skeleton& k,int hand) {const int s=hand?13:10;return k.offset[s+1].len()+k.offset[s+2].len();}

// The grip line. Straight ahead of Duke, or round the corner, where a passing
// hand cuts the angle between the two walls.
struct Line {
    const ShimmyMotion& m;V at;double travel;
    double corner_clear() const {   // no hold nearer to the corner than this
        return turn_to(angle_of(m.yaw_left),angle_of(m.yaw_right))>0?grip_out+36:34;   // the right wall turned toward him: inside
    }
    double keep(double t) const {
        t=std::clamp(t,travel-m.room_left+28,std::max(travel-m.room_left+28,travel+m.room_right-28));
        if(m.corner) {const double e=t-m.corner_travel,c=corner_clear();if(std::abs(e)<c)t=m.corner_travel+(e>=0?c:-c);}
        return t;
    }
    double yaw(double t,double lift=0) const {   // a lifted hand goes round the corner in a wider bow
        if(!m.corner)return angle_of(m.yaw);
        const double a=angle_of(m.yaw_left),c=mix(corner_clear(),124,std::min(1.0,lift*1.5));
        return a+turn_to(a,angle_of(m.yaw_right))*sm(-c,c,t-m.corner_travel);
    }
    V point(double t,double lift) const {
        const double out=grip_out+lift*(lift_height*.75+pass_out),y=m.ledge[1]+grip_drop-lift*lift_height;
        const V n=ahead_of(yaw(t,lift))*-1;V p;
        if(m.corner) {
            const double e=t-m.corner_travel;
            p=V{m.corner_at[0],0,m.corner_at[2]}+right_of(angle_of(e<0?m.yaw_left:m.yaw_right))*e;
        } else p=V{m.ledge[0],0,m.ledge[2]}+right_of(angle_of(m.yaw))*(t-m.travel);
        p=p+n*out;p.y=y;return p;
    }
    // Where a held point is on the edge.
    double place(V p,double near) const {
        if(m.corner) {
            const bool right=near>=m.corner_travel;
            return m.corner_travel+(p-V{m.corner_at[0],0,m.corner_at[2]}).dot(right_of(angle_of(right?m.yaw_right:m.yaw_left)));
        }
        return m.travel+(p-V{m.ledge[0],0,m.ledge[2]}).dot(right_of(angle_of(m.yaw)));
    }
};
static double ease(double u) {u=std::clamp(u,0.0,1.0);return .5*(u*u*u*(u*(u*6-15)+10))+.25*(1-std::cos(pi*u));}
static void spring(double& x,double& v,double target,double w,double z,double dt) {v+=(w*w*(target-x)-2*z*w*v)*dt;x+=v*dt;}
static double air(const Hand& h) {return h.hold?0:std::sin(pi*h.u);}
static double lift_of(const Hand& h) {return h.hold?0:std::pow(std::sin(pi*std::clamp(h.u,0.0,1.0)),1.2)*std::clamp(h.far/90,0.0,1.0);}

static void place_at_rest(State& s,const ShimmyMotion& m,const Skeleton& k) {
    const Body b=body_of(k,k.yaw);const Line line{m,k.at,m.travel};
    s.grip_y=k.at.y+(guest_wrist(k,b,0).y+guest_wrist(k,b,1).y)/2;
    for(int i=0;i<2;++i) {
        Hand& h=s.h[i];h=Hand{};
        const V g=guest_wrist(k,b,i);
        if(m.ceiling) {h.p=k.at+g;h.p.y=s.grip_y;h.yaw=k.yaw;h.t=m.travel+g.dot(ahead_of(angle_of(m.travel_yaw)));}
        else {h.t=line.keep(m.travel+g.dot(right_of(k.yaw)));h.p=line.point(h.t,0);h.yaw=line.yaw(h.t);}
        h.from=h.t;
    }
}
// How far the body has to rise for the arms to reach.
static double rise_needed(const State& s,const Skeleton& k,const Torso& t,double full,bool all) {
    double need=-30;
    for(int i=0;i<2;++i) {
        if(i==1 && s.gun>0)continue;
        const Hand& h=s.h[i];if(!all && !h.hold)continue;
        const V d=h.p-t.shoulder[i];const double r=full*arm_length(k,i),a=std::hypot(d.x,d.z);
        const double n=-d.y-std::sqrt(std::max(400.0,r*r-a*a)),share=h.hold?1:sm(.25,.92,std::abs(2*h.u-1));
        need=std::max(need,mix(-30,n,share));
    }
    return std::clamp(need,-30.0,most_rise);
}
static void step(State& s,const ShimmyMotion& m,const Skeleton& k,const Body& b,V at,double yaw,double travel,double dt) {
    const double v=m.speed,pace=std::abs(v),ratio=std::clamp(pace/top_speed,0.0,1.3);
    const Line line{m,at,travel};
    const V along=m.ceiling?ahead_of(angle_of(m.travel_yaw)):right_of(yaw);
    if(m.want)s.dir=m.want;
    s.ratio=ratio;
    const double duty=.375+.5*overlap,dir=v?sign(v):s.dir;
    const double span=std::min(reach_span,235/(1-duty))*mix(.62,1,std::clamp(pace/top_speed,0.0,1.0));
    V guest[2];double natural[2];
    const M turned=rot({0,1,0},yaw-k.yaw);
    for(int i=0;i<2;++i) {
        guest[i]=mv(turned,guest_wrist(k,b,i));
        natural[i]=m.ceiling?guest[i].dot(along):guest[i].dot(right_of(yaw));
    }
    // How far a holding hand is from its natural place.
    auto off=[&](int i) {
        if(!m.ceiling)return std::abs(s.h[i].t-line.keep(travel+natural[i]));
        const V d=s.h[i].p-(at+guest[i]);return std::hypot(d.x,d.z);
    };
    const bool gun=s.gun>0;
    auto begin=[&](int i) {Hand& h=s.h[i];h.hold=false;h.u=0;h.from=h.t;h.far=0;s.next=1-i;s.q=.5;};
    int up=-1;for(int i=0;i<2;++i)if(!s.h[i].hold)up=i;
    const bool both_up=!s.h[0].hold && !s.h[1].hold;
    if(gun) {   // one hand: it only follows a Duke who is moved along
        if(s.h[0].hold && off(0)>120)begin(0);
    } else if(m.want) {
        if(pace>1e-6) {
            if(s.go!=m.want) {
                s.go=m.want;
                if(up>=0) {s.next=1-up;s.q=std::min(s.q,.5*(1-s.h[up].u));}
                else {
                    // The hand on the side he goes to; one behind the other, the rear one.
                    const bool side=std::abs(natural[1]-natural[0])>60;
                    s.next=side?((natural[1]>natural[0])==(m.want>0)?1:0):(s.h[1].t*m.want<s.h[0].t*m.want?1:0);s.q=0;
                }
            }
            s.q-=pace*dt/span;
            for(int i=0;i<2;++i)if(s.h[i].hold && up<0 && off(i)>165) {s.next=i;s.q=0;}
            if(s.next<0)s.next=0;
            const Hand& other=s.h[1-s.next];
            if(s.q<=0 && s.h[s.next].hold && !both_up && (up<0 || (duty>.5 && other.u>=.5/duty-.02)))begin(s.next);
        }
    } else {
        s.go=0;
        if(up<0 && pace<120) {const int i=off(1)>off(0)?1:0;if(off(i)>12)begin(i);}
    }
    for(int i=0;i<2;++i) {
        Hand& h=s.h[i];
        if(i==1 && gun) {h.hold=true;h.u=1;h.t=travel+natural[1];h.p=at+guest[1];h.yaw=yaw;continue;}
        if(h.hold)continue;
        // Quicker when the holding arm runs out.
        const double strain=s.h[1-i].hold && !gun?1+2*sm(120,185,off(1-i)):1;
        const double rate=std::min(1/.07,(m.want?std::clamp(pace/(duty*span),1/.40,1/.08):1/.18)*strain),T=1/rate,rest=(1-h.u)*T;
        const double land=m.want?dir*std::clamp((span-pace*T)/2,0.0,125.0):0;
        const double glide=v*(m.want?rest:std::min(rest,stop_time*.5));
        const double u=std::min(1.0,h.u+rate*dt),A=ease(h.u),B=ease(u),f=A<1?std::clamp((B-A)/(1-A),0.0,1.0):1;
        h.u=u;
        if(m.ceiling) {
            V target=at+guest[i]+along*(glide+land),d=(target-h.p)*f;d.y=0;
            const double n=d.len();if(n>3600*dt)d=d*(3600*dt/n);
            h.p=h.p+d;h.t=travel+(h.p-at).dot(along);h.far=std::max(h.far,std::abs(h.t-h.from));
            h.lift=lift_of(h);h.p.y=s.grip_y+h.lift*lift_height;   // under an overhead grip it drops away
            h.yaw+=turn_to(h.yaw,yaw)*f;
            if(u>=1) {h.hold=true;h.lift=0;h.p.y=s.grip_y;}
        } else {
            const double outward=(i?1:-1)*(m.want?10*std::min(1.0,ratio):0);
            double target=line.keep(travel+natural[i]+outward+glide+land);
            // Beside the hand that holds, never in it.
            if(const Hand& other=s.h[1-i];other.hold && !gun){
                const double apart=i?std::max(target,other.t+fist_room):std::min(target,other.t-fist_room);
                if(std::abs(line.keep(apart)-apart)<1e-9)target=apart;   // not onto the edge of a corner
            }
            // Stopped or turned back late in the stroke: take the time to go
            // there. 1-u has the same lift.
            if(s.want!=m.want && u>.5 && u<1 && std::abs(target-h.t)>40) {h.u=1-u;h.lift=lift_of(h);continue;}
            h.t+=std::clamp((target-h.t)*f,-3600*dt,3600*dt);h.far=std::max(h.far,std::abs(h.t-h.from));
            h.lift=lift_of(h);
            h.yaw+=turn_to(h.yaw,line.yaw(target))*f;
            if(u>=1) {
                if(std::abs(h.t-target)<1) {h.t=target;h.hold=true;h.lift=0;}
                else {h.u=.97;h.lift=lift_of(h);}   // not there yet
            }
            h.p=line.point(h.t,h.lift);
        }
    }
    auto apart=[&](int i) {const V d=s.h[i].p-(at+guest[i]);return sm(14,50,std::hypot(d.x,d.z));};
    const double busy=std::max({s.h[0].hold && s.h[1].hold?0:1.0,sm(20,150,pace),apart(0),gun?0:apart(1)});
    s.busy+=(busy-s.busy)*std::min(1.0,dt*7);   // the arms: 0 the guest's elbows, 1 ours
    s.want=m.want;
    // The body: weight over the holding hand, the legs trail and swing on.
    const double airs=air(s.h[1])-air(s.h[0]);
    const double sideways=m.ceiling?along.dot(right_of(yaw)):1;
    spring(s.roll,s.rollv,(airs*1.5+.22*sign(v)*sideways*std::min(1.0,ratio))*sway*std::min(1.0,.35+ratio)*(gun?0:1),17,.85,dt);
    const double trail=std::clamp(-v*leg_lag/470,-.42,.42)*1.15-s.roll*.55*sideways;
    spring(s.leg,s.legv,trail,10,.5,dt);spring(s.leg2,s.leg2v,s.leg,15,.5,dt);
    s.head+=(sign(v)*std::min(1.0,pace/200)*head_turn*sideways-s.head)*std::min(1.0,dt*9);
    const Torso t=torso_of(k,b,at,yaw,s.roll,s.head*.35),soon=torso_of(k,b,at+along*(v*.05),yaw,s.roll,s.head*.35);
    const double full=.985-.02*std::min(1.0,ratio*2),need=rise_needed(s,k,t,full,true);
    const double swing=std::max(air(s.h[0]),air(s.h[1]));
    spring(s.raise,s.raisev,std::max(0.0,std::max(need,rise_needed(s,k,soon,full,true)))-bob*(swing*2-1)*std::min(1.0,ratio*1.5),32,1,dt);
    if(s.raise<need-6) {const double e=std::min(need-6-s.raise,1100*dt);s.raise+=e;s.raisev=std::max(s.raisev,e/dt*.5);}
}
// Once per player update, with the guest's pose of that update.
static void update(State& s,const ShimmyMotion& m,const Skeleton& k) {
    const double dt=std::clamp(m.dt,0.0,.1);
    if(m.active) {
        if(!s.on || std::hypot(k.at.x-s.at.x,k.at.z-s.at.z)>400 || m.ceiling!=s.last.ceiling) {
            const double w=s.on?0:s.w;s=State{};s.w=w;s.on=true;place_at_rest(s,m,k);s.at=k.at;s.yaw=k.yaw;s.last=m;
        }
        const double target=std::clamp(m.weight,0.0,1.0);
        s.w=s.w<target?std::min(target,s.w+dt/ease_in):std::max(target,s.w-dt/ease_out);
        const double gun_was=s.gun;
        s.gun=std::clamp(s.gun+(m.gun_arm?1:-1)*dt/.12,0.0,1.0);
        if(gun_was>0 && s.gun<=0 && !m.ceiling) {Hand& h=s.h[1];h.t=Line{m,k.at,m.travel}.keep(h.t);h.p=Line{m,k.at,m.travel}.point(h.t,0);}
        const Line line{m,k.at,m.travel};
        if(!m.ceiling)for(Hand& h:s.h)if(h.hold)h.t=line.place(h.p,h.t);   // the same place, whatever counts the distance
        const Body b=body_of(k,k.yaw);
        const int n=std::max(1,int(std::ceil(dt/step_max-1e-9)));
        for(int i=1;i<=n && dt>0;++i) {
            const double f=double(i)/n,yaw=s.yaw+turn_to(s.yaw,k.yaw)*f;
            step(s,m,k,b,s.at+(k.at-s.at)*f,yaw,s.last.travel+(m.travel-s.last.travel)*f,dt/n);
        }
        s.at=k.at;s.yaw=k.yaw;s.last=m;
        for(int i=0;i<2;++i)s.drift[i]=mv(rot({0,1,0},-k.yaw),s.h[i].p-k.at-guest_wrist(k,b,i));
    } else {
        s.on=false;s.w=std::max(0.0,s.w-dt/ease_out);
        if(s.w<=0)s=State{};
    }
}
// The records for this update, laid over the guest's.
static Result solve(const State& s,const Skeleton& k) {
    Result r;for(int j=0;j<17;++j)r.q[j]=k.q[j];
    const double w=s.w*s.w*(3-2*s.w);r.w=w;
    if(w<=0)return r;
    const Body b=body_of(k,k.yaw);
    const V down{0,1,0},right=right_of(k.yaw),ahead=ahead_of(k.yaw);
    const double roll=s.roll*w,turn=s.head*.35*w;
    const Torso t=torso_of(k,b,k.at,k.yaw,roll,turn);
    const M pelvis=mul(t.turn_pelvis,b.pelvis),chest=mul(t.turn_chest,b.chest);
    r.q[0]=quat(mul(tr(b.root),pelvis),k.q[0]);r.q[9]=quat(mul(tr(pelvis),chest),k.q[9]);
    // The rise, and whatever a holding arm still lacks.
    r.raise=s.raise*w;
    V want[2];
    for(int i=0;i<2;++i) {
        const V guest=k.at+guest_wrist(k,b,i);
        const V own=s.on?s.h[i].p:guest+mv(b.root,s.drift[i]);
        want[i]=guest+(own-guest)*(i==1?w*(1-s.gun):w);
    }
    if(s.on)for(int i=0;i<2;++i) {
        if((i==1 && s.gun>0) || !s.h[i].hold)continue;
        const V d=want[i]-t.shoulder[i];const double most=.994*arm_length(k,i),a=std::hypot(d.x,d.z);
        r.raise=std::max(r.raise,std::min(most_rise,-d.y-std::sqrt(std::max(0.0,most*most-a*a))));
    }
    // Still short: he hangs back toward the hold for a moment.
    if(s.on)for(int n=0;n<4;++n)for(int i=0;i<2;++i) {
        if((i==1 && s.gun>0) || !s.h[i].hold)continue;
        const V d=want[i]-(t.shoulder[i]+r.shift-down*r.raise);const double most=.994*arm_length(k,i),a=std::hypot(d.x,d.z),
            room=std::sqrt(std::max(0.0,most*most-d.y*d.y));
        if(a>room)r.shift=r.shift+V{d.x,0,d.z}*((a-room)/a);
    }
    for(int i=0;i<2;++i) {
        const int j=i?13:10;
        if(i==1 && s.gun>=1)continue;   // the gun arm as climb_fire / climb_aim want it
        const V shoulder=t.shoulder[i]+r.shift-down*r.raise;
        const V up=k.offset[j+1],fore=k.offset[j+2];
        const M gu=mul(b.chest,matrix(k.q[j])),gf=mul(gu,matrix(k.q[j+1])),gh=mul(gf,matrix(k.q[j+2]));
        const M cu=mul(t.turn_chest,gu);
        V reach=want[i]-shoulder;
        const double l1=up.len(),l2=fore.len(),far=reach.len(),most=.997*(l1+l2),d=std::clamp(far,70.0,most);
        const V axis=reach.unit();
        // The elbow: the guest's own near its place, out and back as the arm folds.
        V own=mv(gu,up);own=own-axis*own.dot(axis);
        const double side=i?1:-1,above=sm(-60,60,want[i].y-shoulder.y),away=s.busy*w;
        const V lab=right*(side*(.95-.3*above))+down*mix(.35,-.1,above)-ahead*mix(.35,.7,above);
        V pole=own.unit()*(1-away)+lab.unit()*away;
        pole=pole-axis*pole.dot(axis);if(pole.len()<.05)pole=lab-axis*lab.dot(axis);
        const double x=(l1*l1-l2*l2+d*d)/(2*d),h=std::sqrt(std::max(0.0,l1*l1-x*x));
        const V elbow=axis*x+pole.unit()*h,wrist=axis*d;
        M u=mul(arc(mv(cu,up),elbow),cu);
        // The elbow is a hinge: turn the upper arm so that it folds the way the
        // guest's does.
        const V bend=wrist-elbow,ud=elbow.unit();
        const V f0=mv(matrix(k.q[j+1]),fore);
        V hinge=mv(u,up.unit().cross(f0)),plane=ud.cross(bend);
        hinge=hinge-ud*hinge.dot(ud);
        if(plane.len()>1e-6 && hinge.len()>1e-6) {
            const double twist=std::atan2(hinge.cross(plane).dot(ud),hinge.dot(plane));
            u=mul(rot(ud,std::clamp(twist,-1.5,1.5)*away),u);
        }
        const M cf2=mul(u,matrix(k.q[j+1]));
        const M f=mul(arc(mv(cf2,fore),bend),cf2);
        // The hand keeps the guest's grip, turned to the wall it holds; in the
        // air it hangs a little from the wrist.
        const Hand& hand=s.h[i];
        const double heading=s.on?turn_to(k.yaw,hand.yaw)*w:0,loose=s.on && !hand.hold?hand.lift*.35*w:0;
        const M g=mul(rot(down,heading),mul(rot(right,loose),gh));
        r.q[j]=quat(mul(tr(chest),u),k.q[j]);r.q[j+1]=quat(mul(tr(u),f),k.q[j+1]);r.q[j+2]=quat(mul(tr(f),g),k.q[j+2]);
        r.wrist[i]=shoulder+wrist;r.miss[i]=std::max(0.0,far-most);
    }
    // The head looks along the ledge, more level than the shoulders.
    {
        const M g=mul(b.chest,matrix(k.q[16])),h=mul(rot(down,s.head*.9*w),mul(rot(ahead,-roll*.3),g));
        r.q[16]=quat(mul(tr(chest),h),k.q[16]);
    }
    // The legs: a pendulum from the hips toward the way of travel. The knee
    // gives only a little sideways; the rest of its lag is a bend.
    const V along=s.last.ceiling?ahead_of(angle_of(s.last.travel_yaw)):right;
    const V about=down.cross(along);
    const double leaning=(s.last.ceiling?std::abs(along.dot(right)):1);
    for(int i=0;i<2;++i) {
        const int j=i?5:1;const double side=i?1:-1;
        const M gt=mul(b.pelvis,matrix(k.q[j])),gs=mul(gt,matrix(k.q[j+1])),gfoot=mul(gs,matrix(k.q[j+2]));
        const double q=(s.leg*(1+side*.16*s.dir)+s.roll*(.25+side*.16)*leaning)*w;
        const double lag=(s.leg2*1.35-s.leg)*w,across=std::clamp(lag,-.10,.10)*leaning,
            bent=std::min(.55,(std::abs(s.leg)*.55+std::abs(lag-across)*.9)*w+side*s.dir*(s.leg2-s.leg)*.5*w);
        const double fold=std::max(0.0,bent);
        const M thigh=mul(rot(about,q),mul(rot(right,fold*.45),gt));
        const M shin=mul(rot(about,q+across),mul(rot(right,-fold*.55),gs));
        const M foot=mul(rot(about,q+across*.5),mul(rot(right,-fold*.35),gfoot));
        r.q[j]=quat(mul(tr(pelvis),thigh),k.q[j]);r.q[j+1]=quat(mul(tr(thigh),shin),k.q[j+1]);r.q[j+2]=quat(mul(tr(shin),foot),k.q[j+2]);
    }
    return r;
}
} // namespace shimmy

#ifndef SHIMMY_POSE_CORE_ONLY
static PSX_RL_OBJ shimmy::State shimmy_state;
PSX_RL_COPY(shimmy_state)
static PSX_RL_OBJ ShimmyMotion shimmy_motion;
PSX_RL_COPY(shimmy_motion)
static PSX_RL bool shimmy_motion_fresh;
PSX_RL_COPY(shimmy_motion_fresh)
static PSX_RL double shimmy_root_shown[3],shimmy_miss_most;   // the pelvis from Duke's place, world axes
PSX_RL_COPY(shimmy_root_shown) PSX_RL_COPY(shimmy_miss_most)
static PSX_RL unsigned shimmy_pose_writes,shimmy_pose_missing,shimmy_pose_roots;
PSX_RL_COPY(shimmy_pose_writes) PSX_RL_COPY(shimmy_pose_missing) PSX_RL_COPY(shimmy_pose_roots)
static bool shimmy_pose_enabled() {
    static const bool on=[]{const char* v=std::getenv("DNTTK_SHIMMY_POSE");return !v || std::strcmp(v,"0");}();
    return on;
}
// A load, a new scene, a teleport: from rest at the next hang.
static void shimmy_pose_reset() {shimmy_state={};shimmy_motion={};shimmy_motion_fresh=false;for(double& v:shimmy_root_shown)v=0;}
static void shimmy_pose_update(const ShimmyMotion& m) {shimmy_motion=m;shimmy_motion_fresh=true;}
// At 0x800411b8 (ra 0x80042634), after every channel blend and with Duke where
// this update leaves him.
static void shimmy_pose_apply(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    static uint32_t loads=psx_mod_savestate_loads();
    if(loads!=psx_mod_savestate_loads()) {
        loads=psx_mod_savestate_loads();
        const ShimmyMotion m=shimmy_motion;const bool fresh=shimmy_motion_fresh;
        shimmy_pose_reset();shimmy_motion=m;shimmy_motion_fresh=fresh;
    }
    for(double& v:shimmy_root_shown)v=0;
    // An update without a call from the motion code is one without a hang.
    if(!shimmy_motion_fresh || !shimmy_pose_enabled() || !input_modern_controls() || psx_mod_replay_active()) {
        shimmy_motion.active=false;
        if(!shimmy_motion.dt)shimmy_motion.dt=1.0/30;
    }
    shimmy_motion_fresh=false;
    if(!shimmy_motion.active && shimmy_state.w<=0)return;
    const uint32_t desc=duke_model();
    if(!desc) {++shimmy_pose_missing;return;}
    shimmy::Skeleton k;uint32_t record[17];
    k.at={double((int32_t)psx_mod_read_word(player+4)),double((int32_t)psx_mod_read_word(player+8)),double((int32_t)psx_mod_read_word(player+12))};
    k.yaw=shimmy::angle_of(psx_mod_read_half(player+0x1c)&4095);
    for(unsigned j=0;j<=16;++j) {
        record[j]=crouch_joint_record(desc,j);
        if(!record[j] || duke_part_joint(desc,j)<0) {++shimmy_pose_missing;return;}
        k.q[j]=crouch_record_q(record[j]);
        k.offset[j]={double((int32_t)psx_mod_read_word(record[j]+0x10)),double((int32_t)psx_mod_read_word(record[j]+0x14)),double((int32_t)psx_mod_read_word(record[j]+0x18))};
    }
    shimmy::update(shimmy_state,shimmy_motion,k);
    const shimmy::Result r=shimmy::solve(shimmy_state,k);
    if(r.w<=0)return;
    for(unsigned j=0;j<=16;++j)if(j!=4 && j!=8 && !(j>=13 && j<=15 && shimmy_state.gun>=1))crouch_record_write(record[j],r.q[j]);
    shimmy_root_shown[0]=r.shift.x;shimmy_root_shown[1]=r.shift.y-r.raise;shimmy_root_shown[2]=r.shift.z;
    shimmy_miss_most=std::max(shimmy_miss_most,std::max(r.miss[0],r.miss[1]));
    ++shimmy_pose_writes;
}
// 0x800b42ec entry, beside hop_root: the pelvis composed under Duke's root.
static void shimmy_pose_root(CPUState* cpu) {
    if((shimmy_root_shown[0]==0 && shimmy_root_shown[1]==0 && shimmy_root_shown[2]==0) || (cpu->gpr[31]!=0x800988c8u && cpu->gpr[31]!=0x80097d74u) || cpu->gpr[21]!=player || cpu->gpr[4]!=0x1f800000u)return;
    for(unsigned i=0;i<3;++i)if(shimmy_root_shown[i]!=0)psx_mod_write_word(0x1f800014u+4*i,(uint32_t)(int32_t)std::lround(shimmy_root_shown[i]));
    ++shimmy_pose_roots;
}
static const char* shimmy_pose_debug_json() {
    static char buffer[320];
    const auto& s=shimmy_state;
    std::snprintf(buffer,sizeof buffer,"{\"on\":%s,\"w\":%.2f,\"hold\":[%d,%d],\"u\":[%.2f,%.2f],\"roll\":%.3f,\"leg\":%.3f,\"head\":%.3f,\"raise\":%.1f,\"gun\":%.2f,\"miss_most\":%.1f,\"writes\":%u,\"roots\":%u,\"missing\":%u}",
        s.on?"true":"false",s.w,s.h[0].hold,s.h[1].hold,s.h[0].u,s.h[1].u,s.roll,s.leg,s.head,-shimmy_root_shown[1],s.gun,shimmy_miss_most,shimmy_pose_writes,shimmy_pose_roots,shimmy_pose_missing);
    return buffer;
}
#endif
