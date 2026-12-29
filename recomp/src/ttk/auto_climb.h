#pragma once
#include <cmath>
namespace ttk {
// D24W5: when a held direction becomes a climb (GRAB: AUTO CLIMB). One update a
// player update (30 a second), then at most one contact: the original would
// climb what Duke is pushed into. No side effects; auto_climb.inc has the game.
struct AutoClimb {
    static constexpr unsigned hold=6;        // updates of pushing before he climbs, 0.2 s
    static constexpr unsigned gap=3;         // updates a contact may be missing (the bump, a turn on the spot)
    static constexpr unsigned rest_landed=12;   // after the air, a climb or a hang, 0.4 s
    static constexpr unsigned rest_busy=15;     // after fire, aiming, a kick or a grab, 0.5 s
    static constexpr double drift=96;        // units he may slide along the face meanwhile
    struct Step {
        bool active=false;      // gameplay has the input
        bool pushed=false;      // a direction, firmly
        bool busy=false;        // firing, aiming, grabbing: something else than going there
        bool grounded=false;    // on foot under the normal rules
        bool dropped=false;     // he just let go of a ledge or ladder
        bool stale=false;       // the input is from before a menu, a load or a new level
    };
    unsigned held=0,missing=0,rest=0;
    bool spent=true;            // this push does not count: it has to be let go first
    double x=0,z=0,floor=0,top=0;
    void step(const Step& s) {
        if(!s.active || s.stale || s.dropped)spent=true;
        else if(!s.pushed)spent=false;
        const unsigned want=!s.grounded?rest_landed:s.busy?rest_busy:0;
        if(rest)--rest;
        if(want>rest)rest=want;
        if(!s.pushed || spent || s.busy || !s.grounded || (held && ++missing>gap))held=0;
        if(held)++held;
    }
    // Duke at (px, pz) on the floor pf, pushed into something with its top at pt.
    // True once he has been for long enough. What moves (a lift, a platform, the
    // block itself) or slides past starts again.
    bool contact(double px,double pz,double pf,double pt) {
        if(spent)return false;
        if(!held || std::hypot(px-x,pz-z)>drift || std::fabs(pf-floor)>2 || std::fabs(pt-top)>2) {
            held=1;x=px;z=pz;floor=pf;top=pt;
        }
        missing=0;
        return held>hold && !rest;
    }
};
}
