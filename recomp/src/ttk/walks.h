#pragma once
#include <algorithm>
#include <cmath>
namespace ttk {
// D08AL: the upright walks of CUSTOMIZE STYLE > WALK, and the numbers that tie
// a walk clip to the original's walk track. No game state here; walk_pace.inc
// and walk_look.inc feed it. documentation/726-d08al-walks-and-jump-look.md.
//
// 1 unit of a Source engine game is 12.45 of ours (note 709): 100 and 150.
constexpr double walk_brisk_speed=1245,walk_source_speed=1868;   // units a second
enum class WalkGait {original,brisk,source};
enum WalkWay {walk_ahead=1,walk_back,walk_right,walk_left};       // clip numbers in the pack
// The distance of one whole cycle (two steps) when the pack does not say.
inline double walk_cycle_default(WalkGait g) {return g==WalkGait::source?1400:1070;}
// The original's walk is two clips of 200 ticks, 72 then 74, and its footstep
// events fire at tick 150 of each: the left boot's in 72, the right one's in
// 74. Our clips start with the left boot landing. The run's are 76 and 78, 90
// ticks each, the same boots landing at tick 60.
constexpr int walk_track=400,walk_track_half=200,walk_track_land=150;
constexpr int run_track=180,run_track_half=90,run_track_land=60;
inline double walk_wrap(double p) {return p-std::floor(p);}
inline double walk_near(double d,double period) {return d-period*std::floor(d/period+0.5);}   // the shortest way round
inline double walk_phase_of_track(double tick) {return walk_wrap((tick-walk_track_land)/walk_track);}
inline double walk_phase_of_run(double tick) {return walk_wrap((tick-run_track_land)/run_track);}
inline double walk_track_of_phase(double phase) {return walk_wrap(phase+double(walk_track_land)/walk_track)*walk_track;}
// The run clip whose first frame is nearest to where the boots are: 76 or 78.
inline bool walk_run_second(double phase) {
    return std::abs(walk_near(phase-walk_phase_of_run(run_track_half),1))<std::abs(walk_near(phase-walk_phase_of_run(0),1));
}
// How many ticks the walk track is to move so that it stands at phase next:
// whole ticks, never back and never more than a quarter cycle at once.
inline int walk_track_step(double tick,double next) {
    return (int)std::clamp(std::lround(walk_near(walk_track_of_phase(next)-tick,walk_track)),1L,(long)walk_track/4);
}
// Which clip shows travel at angle a (radians, 0 ahead, positive to his
// right), and how far the hips turn from it. A clip in use is kept a little
// past the middle, so a turn does not flicker between two.
inline WalkWay walk_way(double a,int now) {
    const double f=std::cos(a),s=std::sin(a),keep=1.12;
    const bool along=std::abs(f)*(now==walk_ahead || now==walk_back?keep:1/keep)>=std::abs(s)-1e-9;
    return along?(f>=0?walk_ahead:walk_back):(s>0?walk_right:walk_left);
}
inline double walk_turn(double a,WalkWay way) {
    constexpr double pi=3.141592653589793;
    return walk_near(a-(way==walk_ahead?0:way==walk_back?pi:way==walk_right?pi/2:-pi/2),2*pi);
}
}
