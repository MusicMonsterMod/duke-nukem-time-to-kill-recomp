#pragma once
// D09F: a stick let go springs past its center, and for a few hundredths of a
// second reads as a small push the other way. One such reading made Duke take
// a whole stride against the flick. StickSpring takes every report of the
// stick and tells that rebound from a push:
//  - a reading on the far side of the center (against the push that ended at
//    most `fall_ms` ago) and under `share` of that push is the rebound;
//  - until `ring_ms` after it began, readings that small count as rest (it
//    swings back and forth);
//  - a larger one is a real reversal and counts at once, as does everything
//    that did not cross the center that fast.
// Measured on a PlayStation 3 pad (note 701): rebounds reach 0.67 of a full
// push and are under 0.2 again after 20 ms; quick reversals pass 0.8 within
// 10 to 20 ms of crossing the center.
// Values are in -1..1; times in ms, never decreasing.
#include <algorithm>
#include <cmath>
namespace ttk {
struct StickSpring {
    static constexpr double fall_ms=60, ring_ms=50, share=0.8;
    void feed(double t,double x,double y,double deadzone) {
        // A stick held still reports nothing: the last value lasted until now.
        if(count) at(count-1).until=std::max(at(count-1).until,t);
        const double length=std::hypot(x,y);
        if(ringing && (t>=ring_end || length>share*ring_push)) {
            ringing=false;
            count=0;   // what follows is judged afresh, not against the old push
        }
        if(!ringing && length>deadzone) {
            for(unsigned i=0,n=std::min(count,kept);i<n;++i) {
                const Reading& r=at(count-1-i);
                if(t-r.until>fall_ms) break;
                const double push=std::hypot(r.x,r.y);
                if(push>deadzone && r.x*x+r.y*y<0 && length<=share*std::min(1.0,push)) {
                    ringing=true;ring_end=t+ring_ms;ring_push=std::min(1.0,std::max(ring_push_now(t),push));   // a square gate reads past 1 at the corners
                    break;
                }
            }
        }
        at(count++)={t,x,y};
        now_x=x;now_y=y;
    }
    // The stick as the game should see it at time t.
    void read(double t,double& x,double& y) const {
        const bool rest=ringing && t<ring_end;
        x=rest?0:now_x;y=rest?0:now_y;
    }
    void reset() {*this=StickSpring{};}
private:
    struct Reading {double until=0,x=0,y=0;};
    static constexpr unsigned kept=32;
    Reading ring[kept];
    unsigned count=0;
    bool ringing=false;
    double ring_end=0,ring_push=0,now_x=0,now_y=0;
    Reading& at(unsigned i) {return ring[i%kept];}
    double ring_push_now(double t) {   // the strongest push within fall_ms
        double most=0;
        for(unsigned i=0,n=std::min(count,kept);i<n && t-at(count-1-i).until<=fall_ms;++i)
            most=std::max(most,std::hypot(at(count-1-i).x,at(count-1-i).y));
        return most;
    }
};
}
