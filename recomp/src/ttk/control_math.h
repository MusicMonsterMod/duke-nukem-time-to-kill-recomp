#pragma once
#include <algorithm>
#include <cmath>
namespace ttk {
constexpr double tau = 6.2831853071795864769;
struct Vec2 { double x, z; };
inline Vec2 movement(double yaw, double right, double forward) {
    double magnitude = std::max(1.0, std::hypot(right, forward));
    return {(std::sin(yaw)*forward + std::cos(yaw)*right)/magnitude,
            (std::cos(yaw)*forward - std::sin(yaw)*right)/magnitude};
}
inline Vec2 redirect(double x, double z, Vec2 direction) {
    double length = std::hypot(x,z);
    return {length*direction.x, length*direction.z};
}
struct LookAccumulator {
    bool valid=false;
    unsigned long long epoch=0;
    double x=0,y=0;
    Vec2 consume(unsigned long long next_epoch,double total_x,double total_y) {
        Vec2 delta{};
        if (valid && epoch==next_epoch) delta={total_x-x,total_y-y};
        valid=true;epoch=next_epoch;x=total_x;y=total_y;
        return delta;
    }
    void reset() {valid=false;}
};
inline double wrap_yaw(double yaw) {return std::remainder(yaw,tau);}
inline double clamp_pitch(double pitch) {return std::clamp(pitch,-tau/6,tau/6);}
// D09E: the surface stroke for a stick direction. The original has four, each
// along one body axis; the body heading carries the rest of the angle, so the
// stroke only decides the clip. Forward and back take the wide sectors, as
// their clips suit a turned body; the held stroke keeps 7.5 degrees more on
// each side, so a thumb on a line does not flicker.
enum class SwimStroke {None,Forward,Back,Left,Right};
inline double swim_stroke_axis(SwimStroke s) {
    return s==SwimStroke::Back?tau/2:s==SwimStroke::Left?-tau/4:s==SwimStroke::Right?tau/4:0;
}
inline SwimStroke swim_stroke(double right,double forward,SwimStroke held) {
    if(!right && !forward)return SwimStroke::None;
    const double angle=std::atan2(right,forward);
    auto inside=[&](SwimStroke s,double extra) {
        const double half=(s==SwimStroke::Left || s==SwimStroke::Right)?tau/16:tau*3/16;
        return std::fabs(std::remainder(angle-swim_stroke_axis(s),tau))<=half+extra;
    };
    if(held!=SwimStroke::None && inside(held,tau/48))return held;
    for(auto s:{SwimStroke::Forward,SwimStroke::Back,SwimStroke::Left})if(inside(s,0))return s;
    return SwimStroke::Right;
}
// D08Z air steering step: move the horizontal velocity at most accel toward
// the requested direction at the flight's speed cap. The path stays inside
// the cap, so steering never gains speed, and a turn finishes in finite time.
inline Vec2 air_steer(Vec2 v,Vec2 wish,double cap,double accel) {
    const double dx=wish.x*cap-v.x,dz=wish.z*cap-v.z,distance=std::hypot(dx,dz);
    if(distance<=accel)return {wish.x*cap,wish.z*cap};
    return {v.x+dx*accel/distance,v.z+dz*accel/distance};
}
}
