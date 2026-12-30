#pragma once
// D19AO: the left stick as a menu's d-pad. The menus read each axis for itself
// past a tenth of its travel, with one line for press and release: a push down
// that leaned pressed left or right too and changed the row's value, a stick
// near the line pressed again and again, and the spring back past the center
// stepped back. MenuStick takes every report of the stick and holds one
// direction at most:
//  - it presses when an axis passes `press` and is the stronger one (left and
//    right, which change values, must be stronger by `sideways`);
//  - it stays, whatever the other axis does, until its own axis falls under
//    `release`;
//  - the rebound of a stick let go is not a push (stick_spring.h).
// The numbers come from recorded pushes of a real pad (note 722).
// Values are in -1..1, x right and y down; times in ms, never decreasing.
#include "stick_spring.h"
namespace ttk {
struct MenuStick {
    enum Dir {none,up,down,left,right};
    static constexpr double press=0.5, release=0.3, sideways=1.25;
    void feed(double t,double x,double y) {
        spring.feed(t,x,y,release);
        spring.read(t,x,y);
        const double along=held==up ? -y : held==down ? y : held==left ? -x : held==right ? x : 0;
        if(held!=none && along>release) return;
        held=none;
        const double ax=std::abs(x),ay=std::abs(y);
        if(waiting) {
            if(ax>release || ay>release) return;
            waiting=false;
        }
        if(ay>=press && ay>=ax) held=y<0 ? up : down;
        else if(ax>=press && ax>=ay*sideways) held=x<0 ? left : right;
        if(held!=none) pushed=held;
    }
    // The direction for this menu read. A push that came and went since the
    // last read counts once.
    Dir take() {
        const Dir d=held!=none ? held : pushed;
        pushed=none;
        return d;
    }
    // A stick already pushed (Duke running as the menu opens) counts only
    // after it was let go.
    void wait_for_rest() {held=pushed=none;waiting=true;}
private:
    StickSpring spring;
    Dir held=none,pushed=none;
    bool waiting=true;
};
}
