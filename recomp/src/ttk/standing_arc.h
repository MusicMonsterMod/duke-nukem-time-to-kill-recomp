#pragma once
#include <algorithm>
#include <cmath>
namespace ttk {
// D08AH4: the quick standing jump's vertical arc, in the game's own units: a
// velocity v moves v * dt / 1024 a player update, dt in ticks of 1/300 s, down
// is positive. No game state here; standing_jump.inc feeds it.
constexpr double stand_ticks=300;
constexpr double stand_rise_ticks=0.34*stand_ticks,stand_fall_ticks=0.38*stand_ticks;
constexpr double stand_launch=10740;      // 97's own launch speed (0x8003e2d0)
constexpr double stand_terminal=33678;    // 0x8003ebf4's cap
constexpr double stand_damage=23665;      // a landing faster than this hurts
// The original's rise gains 3.5 to 6 percent over its own integration (whole
// units, rounded up at each update); the quick one about 3 with fewer updates.
constexpr double stand_height_gain=1.012;
// D08AH8: the speed (units a second) to start a pushed high jump with toward a
// ladder: under the push he is still left units short of it after secs, when
// his weapon is away and his hands are high. Never under a quarter of the push.
inline double stand_approach_speed(double dist,double left,double secs,double pace,double t90) {
    const double tau=t90/2.3,gain=tau*(1-std::exp(-secs/tau));
    return std::clamp(pace-(pace*secs-(dist-left))/gain,pace/4,pace);
}
struct StandArc {
    double g=46;                          // the game's gravity, velocity units a tick
    // The climb, in velocity units times ticks.
    double height() const {return stand_height_gain*stand_launch*stand_launch/(2*g);}
    double rise_speed() const {return 2*height()/stand_rise_ticks;}
    double rise_gravity() const {return rise_speed()/stand_rise_ticks;}
    double fall_gravity() const {return 2*height()/(stand_fall_ticks*stand_fall_ticks);}
    // The speed of a normal fall from the same jump, below units under its takeoff.
    double normal_fall(double below) const {
        return std::min(stand_terminal,std::sqrt(stand_launch*stand_launch+2*g*1024*std::max(0.0,below)));
    }
    // The normal arc's speed at the height where the quick one has v (below
    // units under the takeoff).
    double normal_speed(double v,double below=0) const {
        if(v>=0 && below>0)return std::min(v,normal_fall(below));
        return v<0?v*stand_launch/rise_speed():v*std::sqrt(g/fall_gravity());
    }
    // One player update from speed v, below units under the takeoff height
    // (negative: above it). Returns the distance moved times 1024; normal is
    // set when the whole update was a normal fall, from where the original can
    // go on alone.
    double step(double& v,double below,int dt,bool& normal) const {
        double moved=0;normal=true;
        for(int k=0;k<dt;++k) {
            const double depth=below+moved/1024;
            double a;
            if(v<0)a=rise_gravity();
            else if(depth<=0)a=fall_gravity();
            else a=v>normal_fall(depth)?0:g;         // hold until a normal fall is as fast
            if(v<0 || depth<=0 || a!=g)normal=false;
            moved+=v+a/2;v=std::min(v+a,stand_terminal);
        }
        return moved;
    }
};
// A standing jump found in a savestate, from its flight time (ticks) and its
// vertical speed alone: the two arcs' speeds at one time are never the same.
enum class StandPhase {other,normal,quick,hold};
inline StandPhase stand_phase(const StandArc& a,double t,double v) {
    if(t<=0 || t>700)return StandPhase::other;
    const double normal=std::abs(v-std::min(stand_terminal,a.g*t-stand_launch));
    const double quick=std::abs(v-(t<stand_rise_ticks?a.rise_gravity():a.fall_gravity())*(t-stand_rise_ticks));
    if(normal<=40 && normal<=quick)return StandPhase::normal;
    if(quick<=100 && quick<normal && t<=stand_rise_ticks+stand_fall_ticks+40)return StandPhase::quick;
    // Below the takeoff it holds the speed it got there with.
    return t>stand_rise_ticks+80 && t<430 && v>16500 && v<23800 && v<a.fall_gravity()*(t-stand_rise_ticks)?StandPhase::hold:StandPhase::other;
}
// How far under the takeoff that jump is (negative: above it).
inline double stand_phase_below(const StandArc& a,StandPhase p,double t,double v) {
    if(p==StandPhase::hold)return (t-stand_rise_ticks-v/a.fall_gravity())*v/1024;
    const double up=p==StandPhase::quick?a.rise_gravity():a.g,down=p==StandPhase::quick?a.fall_gravity():a.g;
    return (v*v/(2*(v<0?up:down))-(p==StandPhase::quick?a.height():stand_launch*stand_launch/(2*a.g)))/1024;
}
// D08AH8: the ladder counts only with nothing in the way: the look along the
// same line met something (stopped, at that distance) at its panel or past it,
// or nothing within reach.
inline bool grab_way_open(bool stopped,double at,double ladder,double reach) {
    return stopped?ladder<=at+64:ladder<=reach;
}
// D08AH10: does Duke get within near of a face (dist away) while its top, up
// over his feet, is between low and high over them? He rises at vy (down is
// positive) under up_g and down_g, and moves at v units a second toward it,
// or, pushed, from v toward pace. A solid face stops him, unless his feet are
// over the top when he gets there: that jump goes over by itself.
struct GrabArc {double vy,up_g,down_g,v,pace,t90;};
inline bool grab_in_reach(GrabArc a,double dist,double up,double near,double low,double high,bool solid) {
    constexpr int dt=6;constexpr double touch=290;
    const double k=a.t90>0?1-std::exp(-2.3/a.t90*dt/stand_ticks):0;
    bool reached=false,touched=false;
    for(int t=0;t<360;t+=dt) {
        if(solid && dist<=touch) {
            if(up<=16)return false;
            touched=true;
        }
        if(dist<=near && up>=low && up<=high)reached=true;
        if(reached && (touched || !solid))return true;
        if(up>high && a.vy>0)break;
        const double g=a.vy<0?a.up_g:a.down_g;
        up+=(a.vy+g*dt/2)*dt/1024;a.vy=std::min(a.vy+g*dt,stand_terminal);
        a.v+=(a.pace-a.v)*k;dist=std::max(solid?touch:0.0,dist-a.v*dt/stand_ticks);
    }
    return reached;
}
}
