#pragma once
#include "control_math.h"
#include <algorithm>
#include <cmath>
namespace ttk {
// D08AK3: the SOURCE play style's ground rule (Half-Life 2 and Counter-Strike:
// friction, then acceleration toward the wanted direction only, then the
// move), in level units and seconds. No game state here; source_move.inc feeds
// it. documentation/710-d08ak-source-style-build.md has the reasons.
//  - friction takes max(speed, stop_speed) * friction a second: a quick decay
//    first, then a steady brake to a real stop;
//  - acceleration only fills up the speed missing along the wish, so the
//    opposite key brakes with both and a diagonal is never faster.
constexpr double ground_ticks=300;               // the game's clock, ticks a second
struct GroundRule {
    double friction=10, accelerate=14, stop_speed=1500;
    double accelerate_floor=1469;                // so a walk beats the brake
};
constexpr double source_run_speed=2938, source_walk_speed=624;   // the original gaits' own means
// One tick. dir is a unit direction (any length when speed is 0).
inline Vec2 ground_tick(Vec2 v,Vec2 dir,double speed,const GroundRule& r,double dt) {
    const double s=std::hypot(v.x,v.z);
    if(s>0) {
        const double k=std::max(0.0,s-std::max(s,r.stop_speed)*r.friction*dt)/s;
        v.x*=k;v.z*=k;
    }
    if(speed>0) {
        const double missing=speed-(v.x*dir.x+v.z*dir.z);
        if(missing>0) {
            const double add=std::min(missing,r.accelerate*std::max(speed,r.accelerate_floor)*dt);
            const double was=std::hypot(v.x,v.z);
            v.x+=dir.x*add;v.z+=dir.z*add;
            // A turn adds the new direction before the old one is gone; it is
            // no way to run faster.
            const double now=std::hypot(v.x,v.z),most=std::max(was,speed);
            if(now>most) {v.x*=most/now;v.z*=most/now;}
        }
    }
    return v;
}
// One player update of ticks clock ticks. Returns the distance moved; stepping
// every tick keeps the result the same at 30 Hz, on a slow frame and on paper.
inline Vec2 ground_drive(Vec2& v,Vec2 dir,double speed,int ticks,const GroundRule& r={}) {
    Vec2 moved{0,0};
    for(int i=0;i<ticks;++i) {
        v=ground_tick(v,dir,speed,r,1/ground_ticks);
        moved.x+=v.x/ground_ticks;moved.z+=v.z/ground_ticks;
    }
    return moved;
}
// Along a wall: the part of the speed that runs along the unit tangent, and no
// more than the wish's own share of it (D71B's rule, so a wall never speeds
// Duke up as it does in Source). Without a wish only the slide is left.
inline double ground_wall_speed(Vec2 v,Vec2 tangent,Vec2 dir,double speed) {
    const double along=std::max(0.0,v.x*tangent.x+v.z*tangent.z);
    return speed>0?std::min(along,std::max(0.0,dir.x*tangent.x+dir.z*tangent.z)*speed):along;
}
// What is left of the speed after an update that was to move by asked and
// moved by got: all of it, unless something held him.
inline double ground_kept(Vec2 asked,Vec2 got) {
    const double a=asked.x*asked.x+asked.z*asked.z;
    if(a<16)return 1;
    const double r=(asked.x*got.x+asked.z*got.z)/a;
    return r>=0.5?1:std::max(0.0,r);
}
// JUMP WEIGHT: the original flight at 1.2 times its nominal speed: the same path,
// so every ledge and gap is met as before, 1.44 times the gravity and less time
// in the air. The original flies by its clip's advance, 3 to 16 ticks from
// update to update; here every update gets its even share, in whole ticks, and
// the rest is carried to the next one.
constexpr double source_tempo=1.2;
// D08AL3, JUMP WEIGHT SOURCE: Half-Life 2's gravity, 600 of its units, 7467 of ours,
// where the original's flight has 325 of them. Up and down alike, as there: no
// faster fall for the higher jumps. Steering and the horizontal speeds stay in
// the flight's own time, so the path is HEAVY's.
constexpr double source_tempo_full=1.3587324409735149;   // sqrt(600/325)
constexpr double source_air_speed=2250;          // what the keys can build up in the air
constexpr double source_air_accelerate=26442;    // units a second, per second
inline int source_air_ticks(double ticks,double& carry) {
    const double t=ticks+carry;
    const int n=std::max(1,(int)std::floor(t+1e-9));
    carry=t-n;
    return n;
}
// The takeoff: share is the speed at lift-off over the run's, 0 to 1. A jump from
// rest is as high as the original's standing jump, one at full speed as its
// running jump, and any other between them. The higher ones come down sooner.
// Whole updates cost the shorter flight a part of its last step; with this a
// running jump lands no nearer than the original's.
constexpr double source_reach=1.035;
constexpr double source_push=0.91;               // of AIR PUSH STRONG's pace (standing_jump.inc)
constexpr double source_high=1076,source_low=590;
// What the original's standing jump rises from an upright start. It starts from
// a crouched wind-up, some 150 units lower, and so tops out at source_high.
constexpr double source_high_native=1232;
inline double source_jump_height(double share) {return source_high-(source_high-source_low)*std::clamp(share,0.0,1.0);}
inline double source_fall_tempo(double share) {return std::sqrt(1+0.36*(1-std::clamp(share,0.0,1.0)));}
}
