#pragma once
#include "control_math.h"
#include "jump_momentum.h"   // D08AM
#include <cmath>
namespace ttk {
// D08AH: horizontal air control shared by the jetpack's fall (D08AH2) and the
// jumps. One step of an exponential approach, the rule EDuke32 uses on the
// ground and in the air: the velocity closes 90 percent of the gap to
// wish * pace in t90 seconds, whatever the frame rate. No side effects.
//   v      horizontal velocity (any unit; pace and the result use the same)
//   wish   requested direction, length 0..1 (control_math.h movement())
//   pace   speed at full wish
//   t90    seconds to close 90 percent of the gap; 0 or less acts at once
//   dt     seconds since the last step; 0 or less changes nothing
//   brake  with no wish: true slows down at the same rate, false keeps v
inline Vec2 air_drive(Vec2 v,Vec2 wish,double pace,double t90,double dt,bool brake) {
    if(!(dt>0) || (!brake && wish.x==0 && wish.z==0))return v;
    const double k=t90>0?1.0-std::exp(-2.3/t90*dt):1.0;
    return {v.x+(wish.x*pace-v.x)*k,v.z+(wish.z*pace-v.z)*k};
}
}
