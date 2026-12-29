// D08AH10, chains, poles and climbing walls: what "toward it" means. Pure, tested by itself (pole_grab_native.cpp).
#pragma once
#include <algorithm>
#include <cmath>
namespace ttk {
// A pole or chain has no face of its own to be square at: toward it is toward its axis. The push has to point within
// 45 degrees of the axis, as at a ladder, and its line has to pass the pole closer than a ladder's edge may be missed
// (120), so Duke would brush it with his body; a pole he only passes is not meant.
inline constexpr double pole_aim_edge=120,pole_aim_facing=0.7;
struct PoleAim {bool ok;double dist,x,z;};   // to its surface; the heading for the catch
// (rx, rz): from Duke to the axis; (dx, dz): the push, of length 1; half: half its width; yaw: its box, radians.
// The original's line-up (0x8007ec4c) wants the heading within 45 degrees of the box face it meets, which a heading at
// the axis gives from everywhere but the corners, where rounding decides: there it is turned 3 degrees to one face,
// other to the second.
inline PoleAim pole_aim(double rx,double rz,double dx,double dz,double half,double yaw,bool other,double edge=pole_aim_edge,double least=pole_aim_facing) {
    const double far=std::hypot(rx,rz);
    if(far<half+32)return {false,0,0,0};
    const double tx=rx/far,tz=rz/far,facing=tx*dx+tz*dz;
    if(facing<least || far*std::sqrt(std::max(0.0,1-facing*facing))>half+edge)return {false,0,0,0};
    constexpr double quarter=1.57079632679489662,corner=quarter/2,near=0.035,turn=0.052;
    double h=std::atan2(tx,tz),off=std::remainder(h-yaw,quarter);
    if(corner-std::abs(off)<near) {
        const bool up=(off>0)==other;                       // off>0: the nearer face is at a smaller angle
        h+=up?turn:-turn;
    }
    return {true,far-half,std::sin(h),std::cos(h)};
}
// A climbing wall is a panel, as a ladder is. (rx, rz): from Duke to the middle of the face; (nx, nz): the way into it;
// half: half its width. side: how far he has to move across to stand before it (to the left of the way in).
struct WallAim {bool ok;double dist,side;};
inline WallAim wall_aim(double rx,double rz,double dx,double dz,double nx,double nz,double half) {
    const double dist=rx*nx+rz*nz,facing=dx*nx+dz*nz;
    if(dist<40 || facing<pole_aim_facing)return {false,0,0};
    const double lateral=-(rx*nz-rz*nx),drift=dist/facing*(dx*nz-dz*nx);
    if(std::min(std::abs(lateral),std::abs(lateral+drift))>half+120)return {false,0,0};
    const double inside=std::max(0.0,half-60);
    return {true,dist,std::clamp(lateral,-inside,inside)-lateral};
}
}
