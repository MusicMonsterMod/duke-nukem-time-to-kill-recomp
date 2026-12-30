#pragma once
#include "control_math.h"
#include <algorithm>
#include <cmath>
namespace ttk {
// D08AM, JUMP MOMENTUM KEEP: left or right alone steers a jump and takes
// nothing of its forward speed; letting go of forward changes nothing.
// documentation/728-d08am-jump-momentum.md. Pure steps, no game state: v is
// the horizontal velocity in any unit, yaw the view's, x the sideways push.
// In the view's own axes: a along the pushed side, f forward.
constexpr double momentum_lean_share=0.70710678118654752;   // of the speed: forward and a side together
// Left or right without forward or back. A stick counts from a little back of it up to
// the diagonal, which is forward and a side together: less forward never goes farther than more.
inline bool momentum_side(double x,double y) {return std::fabs(x)>0.15 && y>=-0.38*std::fabs(x) && y<0.98*std::fabs(x);}
struct MomentumAxes {double sn,cs,side,a,f;};
inline MomentumAxes momentum_axes(Vec2 v,double yaw,double x) {
    const double sn=std::sin(yaw),cs=std::cos(yaw),side=x<0?-1:1;
    return {sn,cs,side,(v.x*cs-v.z*sn)*side,v.x*sn+v.z*cs};
}
inline Vec2 momentum_back(const MomentumAxes& m,double a,double f) {return {m.cs*m.side*a+m.sn*f,m.cs*f-m.sn*m.side*a};}
// Is his motion one the push turns? Not when he goes the other way sideways: that is a brake.
inline bool momentum_turns(const MomentumAxes& m) {return std::fabs(m.f)>=(m.a<0?0.35:0.9)*std::fabs(m.a);}
// One step of a flight with a speed cap (air_steer's place): the push acts to the
// side alone, until the flight leans far enough, and turns the speed he has. carry is
// the speed the flight had by itself: what comes back forward when he swaps sides.
// Never over cap, never more than carry out of a swap.
inline Vec2 momentum_steer(Vec2 v,double yaw,double x,double y,double cap,double accel,double carry) {
    const MomentumAxes m=momentum_axes(v,yaw,x);
    // A stick partly forward asks for some of it: today's steering while that is more than he has.
    if(y>0 && std::fabs(x)>0 && cap*y/std::max(1.0,std::hypot(x,y))>m.f)return air_steer(v,movement(yaw,x,y),cap,accel);
    const double aim=std::max(momentum_lean_share*cap,std::sqrt(std::max(0.0,cap*cap-m.f*m.f)))*std::min(1.0,std::hypot(x,y));
    if(m.a>=aim)return v;
    const double a=std::min(aim,m.a+accel);double f=m.f;
    if(momentum_turns(m)) {
        const double keep=std::min(cap,std::max(std::hypot(m.f,a),std::min(std::hypot(m.a,m.f),carry)));
        f=std::copysign(std::sqrt(std::max(0.0,keep*keep-a*a)),m.f);
    }
    const double n=std::hypot(a,f),k=n>cap?cap/n:1;
    return momentum_back(m,a*k,f*k);
}
// The standing jump's push (air_drive's wish): the way to go at pace that leaves
// the forward speed he has, up to forward and a side held together.
inline Vec2 momentum_wish(Vec2 v,double yaw,double x,double y,double pace) {
    const MomentumAxes m=momentum_axes(v,yaw,x);
    const double n=std::min(1.0,std::hypot(x,y)),had=std::clamp(m.f/pace,-momentum_lean_share,momentum_lean_share);
    const double f=y>0?std::max(had,y/std::max(1.0,std::hypot(x,y))):had;
    return momentum_back(m,std::sqrt(1-f*f)*n,f);
}
// A flight a wall slowed, back toward the way it was going by at most accel: as with
// forward held, he presses on at a ledge instead of sliding off along it.
// was and way: the way he was going before this step and after it; in open air v is was, and becomes way.
inline Vec2 momentum_toward(Vec2 v,Vec2 was,Vec2 way,double cap,double accel) {
    const double dx=was.x-v.x,dz=was.z-v.z,d=std::hypot(dx,dz);
    if(d<=accel)return way;
    const double left=1-accel/d,x=way.x-dx*left,z=way.z-dz*left,n=std::hypot(x,z),k=n>cap?cap/n:1;
    return {x*k,z*k};
}
// What of it a wall cannot take is the way forward; sideways he goes as he goes.
inline Vec2 momentum_kept(Vec2 v,Vec2 way,double yaw,double x) {
    return momentum_back(momentum_axes(v,yaw,x),momentum_axes(v,yaw,x).a,momentum_axes(way,yaw,x).f);
}
// A real bounce, not a wall's little push back.
inline bool momentum_bounced(Vec2 v,Vec2 way) {
    const double a=std::hypot(v.x,v.z),b=std::hypot(way.x,way.z);
    return a>1024 && b>1024 && v.x*way.x+v.z*way.z<-0.5*a*b;
}
// Where he means to go, for what asks the keys (ledges, ladders, chains): forward
// counts as held by as much as he is flying forward. least: slower is no flight.
inline Vec2 momentum_heading(Vec2 v,double yaw,double x,double y,double least) {
    const MomentumAxes m=momentum_axes(v,yaw,x);
    const double s=std::hypot(m.a,m.f),f=s<least?0:std::clamp(m.f/(momentum_lean_share*s),-1.0,1.0);
    return movement(yaw,x,y>0?std::max(y,f*std::fabs(x)):f*std::fabs(x));
}
}
