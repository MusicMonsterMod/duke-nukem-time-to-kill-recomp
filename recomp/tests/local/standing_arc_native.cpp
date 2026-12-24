// D08AH4: the quick standing jump against the game's own integration.
#include "../../src/ttk/standing_arc.h"
#include <cassert>
#include <cstdio>
using namespace ttk;
struct Fall {double top=0,up=0,ticks=0,v=0;};
// Until drop units under the takeoff height, dt ticks an update.
static Fall quick(double drop,int dt) {
    const StandArc arc;Fall r;double v=-arc.rise_speed(),y=0;bool normal=false;
    for(int n=0;n<4000;++n) {
        const double before=v;
        y+=arc.step(v,y,dt,normal)/1024;r.ticks+=dt;
        if(before<0 && v>=0)r.up=r.ticks;
        r.top=std::min(r.top,y);r.v=v;
        if(v>0 && y>=drop)return r;
    }
    assert(false);return r;
}
static double normal(double drop) {return std::min(stand_terminal,std::sqrt(stand_launch*stand_launch+2*46*1024*drop));}
int main() {
    const StandArc arc;
    for(int dt:{5,10,11,20}) {
        const Fall flat=quick(0,dt);
        std::printf("dt=%d top=%.0f up=%.0f ticks=%.0f v=%.0f\n",dt,flat.top,flat.up,flat.ticks,flat.v);
        assert(std::abs(-flat.top-arc.height()/1024)<12);                       // one height at every update rate
        assert(std::abs(flat.up-stand_rise_ticks)<=dt+1);
        assert(std::abs(flat.ticks-stand_rise_ticks-stand_fall_ticks)<=2*dt);
        assert(flat.v<stand_damage);
        // Short drops never hurt; long ones end as fast as they always did.
        for(double drop:{500.0,1500.0,3000.0,4500.0})assert(quick(drop,dt).v<stand_damage || normal(drop)>stand_damage*0.97);
        for(double drop:{5200.0,5600.0,6000.0,7000.0,12000.0}) {
            const Fall f=quick(drop,dt);
            std::printf("  drop %.0f: quick %.0f normal %.0f\n",drop,f.v,normal(drop));
            assert(std::abs(f.v-normal(drop+60))<46.0*dt+150);
        }
    }
    // Back on the normal arc at any height: the same climb is left.
    for(double v:{-20000.0,-9000.0,-1000.0}) {
        const double left=v*v/(2*arc.rise_gravity()),n=arc.normal_speed(v);
        assert(std::abs(n*n/(2*arc.g)*stand_height_gain-left)<1e-3*left+1);
    }
    // The approach to a ladder: 200 left after 0.3 s, unless a clamp holds.
    for(double dist:{300.0,650.0,800.0,1200.0}) {
        const double v0=stand_approach_speed(dist,200,0.3,1760,0.20);
        assert(v0>=1760/4.0 && v0<=1760);
        double v=v0,x=0;
        for(int k=0;k<300;++k) {x+=v*.001;v+=(1760-v)*(1-std::exp(-2.3/0.20*.001));}
        if(v0>1760/4.0 && v0<1760)assert(std::abs(dist-x-200)<5);
    }
    // A savestate anywhere in a jump names its arc and its takeoff height.
    for(int dt:{5,10,11,16,20}) {
        double v=-arc.rise_speed(),y=0;bool normal=false;
        for(int t=dt;t<700;t+=dt) {
            y+=arc.step(v,y,dt,normal)/1024;if(normal)break;
            const StandPhase p=stand_phase(arc,t,std::lround(v));
            const bool hold=t>stand_rise_ticks+stand_fall_ticks+dt+2;
            assert(p==StandPhase::quick || p==StandPhase::hold);
            if(hold)assert(p==StandPhase::hold);
            assert(std::abs(stand_phase_below(arc,p,t,std::lround(v))-y)<110);
        }
        double n=-stand_launch;
        for(int t=dt;t<700;t+=dt) {n+=arc.g*dt;assert(stand_phase(arc,t,n)==StandPhase::normal);}
        // A fall that no jump started is not taken for one below the takeoff.
        for(int t=dt;t<700;t+=dt)assert(stand_phase(arc,t,arc.g*t)!=StandPhase::quick);
    }
    // Put on the normal arc, the hold's speed is a normal fall's from there.
    assert(std::abs(arc.normal_speed(22260,1000)-arc.normal_fall(1000))<1 && arc.normal_speed(9000,5000)==9000);
    // D08AH10: which flights reach a face by themselves (units, seconds).
    const double up=arc.rise_gravity(),down=arc.fall_gravity();
    const GrabArc jump{-arc.rise_speed(),up,down,0,1760,0.20};
    // His root leaves the floor 163 low, crouched.
    const auto ledge=[&](GrabArc a,double dist,double top) {return grab_in_reach(a,dist,top+163,430,451,1187,true);};
    assert(ledge(jump,850,1920) && !ledge(jump,1700,1920));   // near enough, too far
    assert(!ledge(jump,850,2600));                            // too high at the apex
    assert(!ledge(jump,600,400));                             // over it by himself
    assert(ledge(jump,1050,1024));                             // falls short of its top, blocked, caught
    assert(!ledge({9000,46,46,0,0,0},800,900));               // straight down, away from it
    assert(!grab_in_reach({-9268,46,46,800,0,0},500,250,330,256,1216,true)); // clears a low crate
    // D08AH8: a ladder behind a pit, a wall or a ledge is not this jump's.
    assert(!grab_way_open(true,300,900,1200) && grab_way_open(true,900,890,1200) && grab_way_open(true,860,900,1200));
    assert(grab_way_open(false,0,900,1200) && !grab_way_open(false,0,1300,1200));
    std::puts("standing arc ok");
}
