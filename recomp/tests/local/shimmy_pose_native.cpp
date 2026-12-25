// D08AJ4: the hand over hand pose on its own (src/ttk/shimmy_pose.inc without
// the guest). Usage: shimmy_pose_native <skeleton.txt> [frames directory]
// skeleton.txt is local (made from the owned disc): 17 lines "rot x y z" of
// joint offsets, then the hang idle's keys, 17 quaternions each.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#define SHIMMY_POSE_CORE_ONLY
#include "../../src/ttk/shimmy_pose.inc"
using namespace shimmy;
static std::vector<std::array<Q,17>> idle;static V offsets[17];
static int failures;
#define CHECK(c,...) do{if(!(c)){++failures;std::printf("FAIL ");std::printf(__VA_ARGS__);std::printf("\n");}}while(0)
struct Fk {V p[17];M m[17];};
static Fk fk(V at,double yaw,const Q* q) {
    static const int parent[17]={-1,0,1,2,3,0,5,6,7,0,9,10,11,9,13,14,9};
    Fk f;
    for(int j:{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}) {
        if(!j) {f.m[0]=mul(rot({0,1,0},yaw),matrix(q[0]));f.p[0]=at;}
        else {f.m[j]=mul(f.m[parent[j]],matrix(q[j]));f.p[j]=f.p[parent[j]]+mv(f.m[parent[j]],offsets[j]);}
    }
    return f;
}
static double apart(const M& a,const M& b) {const M d=mul(tr(a),b);return std::acos(std::clamp((d.m[0][0]+d.m[1][1]+d.m[2][2]-1)/2,-1.0,1.0))*180/pi;}
struct World {   // a straight ledge, or one with a corner at x=0
    int kind=0;  // 0 straight, 1 outside corner, 2 inside corner
    static constexpr double round=220,away=107;
    double yaw2() const {return kind==1?-pi/2:kind==2?pi/2:0;}
    void edge(double t,V& p,double& yaw) const {yaw=kind && t>0?yaw2():0;p=right_of(yaw)*t;}
    void body(double t,V& p,double& yaw) const {
        if(kind && std::abs(t)<round) {
            const double u=(t+round)/(2*round),b=yaw2();
            if(kind==1) {   // round the edge at the wall's distance, as shimmy_corner_at
                const double turn=std::abs(b),arc=away*turn,along=u*(2*round+arc),h=b*sm(.1,.9,u);
                if(along<round)p=right_of(0)*(along-round)-ahead_of(0)*away;
                else if(along>round+arc)p=right_of(b)*(along-round-arc)-ahead_of(b)*away;
                else p=ahead_of(b*(along-round)/arc)*-away;
                yaw=h;return;
            }
            const V n1=ahead_of(0)*-1,n2=ahead_of(b)*-1,A=right_of(0)*-round+n1*away,B=right_of(b)*round+n2*away,C=(n1+n2)*away;
            p=A*((1-u)*(1-u))+C*(2*u*(1-u))+B*(u*u);yaw=b*sm(0,1,u);
        } else {edge(t,p,yaw);p=p+ahead_of(yaw)*-away;}
    }
};
struct Totals {double slip=0,line=0,miss=0,raise=0,low=0,turn[17]{},rest_pose=0;int elbow=0,knee=0,both_off=0,updates=0;double hinge=0,shift=0,twist=0;};
struct Run {
    World world;double hz=30;double t=0,v=0;State s;Totals n;double clock=0;std::FILE* out=nullptr;
    bool ceiling=false,gun=false;double face=0;   // ceiling: travel along z
    bool had=false;V held[2];bool holding[2]={false,false};Fk before;Result shown;Skeleton base;
    void pose_base() {
        const double k=clock/(150.0/330);const size_t a=size_t(k)%idle.size(),b=(a+1)%idle.size();const double f=k-std::floor(k);
        for(int j=0;j<17;++j) {Q q;double d=0;for(int i=0;i<4;++i)d+=idle[a][j][i]*idle[b][j][i];double l=0;for(int i=0;i<4;++i){q[i]=idle[a][j][i]*(1-f)+(d<0?-1:1)*idle[b][j][i]*f;l+=q[i]*q[i];}for(double& x:q)x/=std::sqrt(l);base.q[j]=q;base.offset[j]=offsets[j];}
    }
    void update(double goal,bool active=true) {
        const double dt=1/hz;clock+=dt;
        const double rate=!goal?600/.10:v*goal<0?1.9*600/.15:.9*600/.12;
        const double old=v;v+=std::clamp(goal-v,-rate*dt,rate*dt);t+=(v+old)/2*dt;
        pose_base();ShimmyMotion m;V p;double yaw;
        if(ceiling) {p=V{0,0,t};yaw=face;}
        else world.body(t,p,yaw);
        p.y=456;base.at={std::round(p.x),p.y,std::round(p.z)};
        base.yaw=std::round(yaw*4096/(2*pi))*2*pi/4096;
        m.active=active;m.want=int(sign(goal));m.speed=v;m.travel=t;m.dt=dt;m.gun_arm=gun;m.ceiling=ceiling;
        V e;double ey;world.edge(t,e,ey);m.yaw=ey*4096/(2*pi);m.ledge[0]=e.x;m.ledge[1]=0;m.ledge[2]=e.z;
        if(world.kind && std::abs(t)<450) {m.corner=true;m.yaw_left=0;m.yaw_right=world.yaw2()*4096/(2*pi);m.corner_travel=0;}
        shimmy::update(s,m,base);shown=solve(s,base);
        for(Q& q:shown.q)for(double& x:q)x=std::round(x*4096)/4096;   // as the records hold them
        check();
    }
    void check() {
        const V at=base.at+V{std::round(shown.shift.x),-std::round(shown.raise),std::round(shown.shift.z)};
        n.shift=std::max(n.shift,shown.shift.len());
        const Fk f=fk(at,base.yaw,shown.q),g=fk(base.at,base.yaw,base.q);
        ++n.updates;n.raise=std::max(n.raise,shown.raise);n.low=std::min(n.low,shown.raise);
        if(s.on && s.w>=1)for(int i=0;i<2;++i) {
            const V w=f.p[i?15:12];const Hand& h=s.h[i];
            if(i==1 && gun) {holding[1]=false;continue;}
            if(h.hold) {
                if(holding[i])n.slip=std::max(n.slip,(w-held[i]).len());else held[i]=w;
                if(!ceiling) {V e;double y;world.edge(h.t,e,y);const V c=e-ahead_of(y)*grip_out;n.line=std::max(n.line,std::hypot(std::hypot(w.x-c.x,w.z-c.z),w.y-grip_drop));}
                else n.line=std::max(n.line,std::abs(w.y-s.grip_y));
            }
            holding[i]=h.hold;n.miss=std::max(n.miss,(w-h.p).len());
        }
        if(s.on && !s.h[0].hold && !s.h[1].hold)++n.both_off;
        for(int j=1;had && j<17;++j) {
            double a=apart(before.m[j],f.m[j]);
            if(j==10 || j==11 || j==13 || j==14) {   // where the bone points; its turn about itself apart
                const V o=mv(before.m[j],offsets[j+1]).unit(),w=mv(f.m[j],offsets[j+1]).unit();
                n.twist=std::max(n.twist,apart(mul(arc(o,w),before.m[j]),f.m[j])*hz);
                if(std::getenv("SHOW") && a*hz>900)std::printf("  t %.3f joint %d turn %.0f twist %.0f u %.2f %.2f hold %d %d fold %.0f v %.0f\n",clock,j,a,apart(mul(arc(o,w),before.m[j]),f.m[j]),s.h[0].u,s.h[1].u,s.h[0].hold,s.h[1].hold,
                    std::acos(std::clamp(mv(f.m[j<13?10:13],offsets[j<13?11:14]).unit().dot(mv(f.m[j<13?11:14],offsets[j<13?12:15]).unit()),-1.0,1.0))*180/pi,v);
                a=std::acos(std::clamp(o.dot(w),-1.0,1.0))*180/pi;
            }
            n.turn[j]=std::max(n.turn[j],a*hz);
        }
        // Folds as hinges: the lower bone, in the upper one's frame.
        for(int j:{11,14,2,6}) {
            const V up=offsets[j].unit(),a=mv(matrix(base.q[j]),offsets[j+1]),b=mv(matrix(shown.q[j]),offsets[j+1]);
            V pa=a-up*a.dot(up),pb=b-up*b.dot(up);const double fold=std::atan2(pb.len(),b.dot(up))*180/pi;
            if(fold<14)continue;
            const double c=pa.unit().dot(pb.unit());
            if(j>=11)n.hinge=std::max(n.hinge,std::acos(std::clamp(c,-1.0,1.0))*180/pi);
            if(c<.2 && std::getenv("SHOW"))std::printf("  t %.3f fold joint %d by %.0f c %.2f travel %.0f at %.0f %.0f hands %.0f %.0f want %.0f %.0f %.0f from %.0f %.0f %.0f\n",clock,j,fold,c,t,base.at.x,base.at.z,s.h[0].t,s.h[1].t,s.h[j==14].p.x,s.h[j==14].p.y,s.h[j==14].p.z,f.p[j-1].x,f.p[j-1].y,f.p[j-1].z);
            if(c<.2)++(j>=11?n.elbow:n.knee);
        }
        if(s.on && !v) {double worst=0;for(int j=0;j<17;++j)worst=std::max(worst,apart(f.m[j],g.m[j]));n.rest_pose=worst;}
        before=f;had=true;
        if(out) {
            std::fprintf(out,"%.3f %.1f %.4f %.1f %.1f %.1f %d %d",clock,t,base.yaw,at.x,at.y,at.z,s.h[0].hold,s.h[1].hold);
            for(const Q& q:shown.q)for(double x:q)std::fprintf(out," %.5f",x);
            std::fprintf(out,"\n");
        }
    }
};
static const char* directory;
static void report(const char* name,const Run& r,double turn_limit=1300) {
    const Totals& n=r.n;double most=0;int which=0;for(int j=1;j<17;++j)if(n.turn[j]>most){most=n.turn[j];which=j;}
    std::printf("%-26s slip %4.1f line %4.1f miss %4.1f raise %4.0f..%3.0f shift %3.0f turn %4.0f deg/s (%d) twist %4.0f hinge %3.0f elbow %d knee %d both off %d rest %4.1f deg\n",name,n.slip,n.line,n.miss,n.low,n.raise,n.shift,most,which,n.twist,n.hinge,n.elbow,n.knee,n.both_off,n.rest_pose);
    CHECK(n.slip<5,"%s: a holding hand moved %.1f",name,n.slip);
    CHECK(n.line<5,"%s: a hand held %.1f off the line",name,n.line);
    CHECK(most<turn_limit,"%s: joint %d turned %.0f deg/s",name,which,most);
    CHECK(!n.elbow && !n.knee,"%s: a joint folded the wrong way (%d, %d)",name,n.elbow,n.knee);
}
static Run begin(const char* name,int kind,double at,double hz=30) {
    Run r;r.world.kind=kind;r.t=at;r.hz=hz;
    if(directory && name)r.out=std::fopen((std::string(directory)+"/"+name+".txt").c_str(),"w");
    for(int i=0;i<int(hz/2);++i)r.update(0);
    return r;
}
static void run(Run& r,double goal,double seconds) {for(int i=0;i<int(seconds*r.hz+.5);++i)r.update(goal);}
int main(int argc,char** argv) {
    if(argc<2) {std::puts("usage: shimmy_pose_native skeleton.txt [frames]");return 2;}
    directory=argc>2?argv[2]:nullptr;
    std::ifstream in(argv[1]);int id;
    for(int j=0;j<17;++j)in>>id>>offsets[j].x>>offsets[j].y>>offsets[j].z;
    std::array<Q,17> key;
    for(;;) {bool ok=true;for(Q& q:key){double l=0;for(double& x:q){ok=bool(in>>x);l+=x*x;}for(double& x:q)x/=std::sqrt(l);}if(!ok)break;idle.push_back(key);}
    if(idle.size()<2) {std::puts("no skeleton");return 2;}
    offsets[0]={};
    {   // quaternions there and back, and rest = the guest's pose
        double worst=0;for(const auto& k:idle)for(const Q& q:k)worst=std::max(worst,apart(matrix(q),matrix(quat(matrix(q),q))));
        CHECK(worst<.01,"quaternion round trip %.3f",worst);
    }
    for(double hz:{30.0,60.0})for(double goal:{600.0,-600.0,250.0,-250.0,750.0,-750.0}) {
        char name[64];std::snprintf(name,sizeof name,"straight_%s%.0f",goal<0?"left":"right",std::abs(goal));
        Run r=begin(hz==30?name:nullptr,0,0,hz);run(r,goal,2.2);run(r,0,1);
        std::snprintf(name,sizeof name,"straight %.0f at %.0f",goal,hz);report(name,r);
        CHECK(r.n.rest_pose<9,"%s: %.1f degrees from the idle at rest",name,r.n.rest_pose);
        if(r.out)std::fclose(r.out);
    }
    {   // stop, start and reverse at random phases
        Run r=begin("random",0,0);std::srand(7);
        for(int i=0;i<900;++i) {const int k=std::rand()%5;const double g[5]={600,-600,0,250,-750};run(r,g[k],.034*(1+std::rand()%22));}
        run(r,0,1);report("random 900 changes",r,2800);
    }
    for(int kind:{1,2})for(double goal:{600.0,-600.0,250.0,-250.0,750.0}) {
        char name[64];std::snprintf(name,sizeof name,"%s_%s%.0f",kind==1?"outside":"inside",goal<0?"left":"right",std::abs(goal));
        Run r=begin(name,kind,goal<0?700:-700);run(r,goal,1400/std::abs(goal));run(r,0,1);report(name,r);
        if(r.out)std::fclose(r.out);
    }
    for(int kind:{1,2}) {   // stop and turn back on the corner
        Run r=begin(nullptr,kind,-300);std::srand(3);
        for(int i=0;i<600;++i) {double g=std::rand()%4?(r.t>0?-1:1)*(std::rand()%3?600:250):0;run(r,g,.034*(1+std::rand()%24));}
        run(r,0,1);report(kind==1?"outside corner, random":"inside corner, random",r,2800);
    }
    {Run r=begin("ceiling_ahead",0,0);r=Run{};r.ceiling=true;if(directory)r.out=std::fopen((std::string(directory)+"/ceiling_ahead.txt").c_str(),"w");run(r,0,.5);run(r,600,2);run(r,-600,1);run(r,0,1);report("ceiling ahead and back",r);if(r.out)std::fclose(r.out);}
    {Run r;r.ceiling=true;r.face=-pi/2;run(r,0,.5);run(r,600,2);run(r,0,1);report("ceiling sideways",r);}
    {   // the gun arm is left alone
        Run r=begin(nullptr,0,0);run(r,600,1.03);r.gun=true;run(r,0,.6);
        double worst=0;for(int j=13;j<16;++j)for(int i=0;i<4;++i)worst=std::max(worst,std::abs(r.shown.q[j][i]-r.base.q[j][i]));
        CHECK(worst<.001,"the gun arm was posed");r.gun=false;run(r,0,.6);run(r,-600,1);report("gun out after a move",r);
    }
    {   // leaving in mid-stroke: back to the guest's pose
        Run r=begin(nullptr,0,0);run(r,600,1.2);
        for(int i=0;i<6;++i)r.update(600,false);
        CHECK(r.shown.w==0,"still posed after leaving");report("leaving in mid-stroke",r);
    }
    {   // the same input gives the same pose; a reset starts from rest
        Run a=begin(nullptr,0,0),b=begin(nullptr,0,0);run(a,600,1.3);run(b,600,1.3);bool same=true;
        for(int j=0;j<17;++j)same&=a.shown.q[j]==b.shown.q[j];
        CHECK(same,"not deterministic");
        a.s=State{};a.had=false;a.holding[0]=a.holding[1]=false;a.v=0;run(a,0,.5);run(a,-600,1);report("reset in mid-stroke",a);
    }
    std::printf(failures?"%d failures\n":"shimmy pose: all checks pass\n",failures);
    return failures?1:0;
}
