// D45B: HOG HEAVEN's ending walks out into a court
// (documentation/669-d45b-hog-heaven-forecourt.md).
//
// HOG HEAVEN ends as Duke enters room 43 (an area exit, note 622): from the
// gold doors (room 38) a stone corridor runs to a stair landing whose porch
// ceiling was an open ring, over nothing but the sky's hill band and black.
// LET THE GAMES BEGIN starts in a corridor of the same size that opens on a
// sunlit court. Modernized builds that court round the landing from the
// level's own pieces (ttk-court.pack, laid out from the player's disc by
// tools/local/build_ttk_court.py) as world pieces in the roof caps' block
// (sky_borrow.h), drawn with room 43 by host visibility:
// - the far wall is room 39's column wall with its gold doors and emblem,
//   facing the corridor, carried on its column rhythm; the sides are its
//   niche arcade; the floor its cobbles, 1024 below the landing's foot;
// - risers close every landing edge over the court; the porch ceiling's hole
//   becomes a coffered recess;
// - the corridor's last cells (room 43's pieces 2 and 3) are drawn as copies
//   painted toward daylight from the exit's trigger to the mouth, as LET THE
//   GAMES BEGIN's own corridor is painted; the originals are left out.
// The game thread places the court's props (the gold doors, the emblem,
// cypresses) with the game's CreateObject (hog_forecourt.inc), and the same
// gold doors, closed, behind Duke at LET THE GAMES BEGIN's start, so the two
// levels meet on one corridor. Props are decoration: the closed leaves are
// type 491, the static leaf HOG HEAVEN's room 7 hangs, with no door controller.
// Collision is not changed: the exit fires as Duke enters room 43. Guest RAM
// of the level stays as built apart from the props. Vanilla and the Classic
// renderer keep the original. Developer: DNTTK_HOG_FORECOURT=0 builds nothing;
// DNTTK_SKY_SHAFT_TRACE=1 prints the build.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace ttk {
struct ForecourtFace {uint8_t piece,n;int8_t x[4];uint8_t y[4];int8_t z[4];int16_t tex;uint16_t flags;uint32_t rgb[4];};
// A prop: its type, place, yaw and pitch (compass, 4096 a turn) and light byte
// (the game lights an object from its floor cell, and leaves 0 off the room's grid).
struct ForecourtProp {uint32_t level,room;uint16_t type;int32_t x,y,z;uint16_t yaw,pitch;uint8_t light;};
struct ForecourtCourt {uint32_t pieces=0;std::vector<ForecourtFace> faces;};
const ForecourtCourt& forecourt_court();   // any thread; no faces without the pack
// The gold doors with closed leaves, the emblem and cypresses, placed as in
// room 39 and by the sides; the same doors behind Duke at LET THE GAMES
// BEGIN's start. Light: room 39's own values in the court, the corridor's 35 there.
// Leaves hang as room 7's: 134 in from their post, 149 out toward the viewer, 3 lower.
inline constexpr ForecourtProp forecourt_props[]={
    {10,43,492,-118073,128,-24720,1024,0,109},
    {10,43,492,-118073,128,-26453,3072,0,109},
    {10,43,493,-118073,-921,-25591,1024,0,109},
    {10,43,379,-117609,-2090,-25442,3072,1024,122},
    {10,43,951,-117248,187,-28068,1024,0,128},
    {10,43,951,-117248,187,-22878,1024,0,128},
    {10,43,951,-115712,187,-31184,0,0,128},
    {10,43,951,-115712,187,-20016,0,0,128},
    {10,43,491,-117924,125,-26319,3072,0,109},
    {10,43,491,-117924,125,-24854,1024,0,109},
    {11,0,492,157,-896,-153,0,0,35},
    {11,0,492,1891,-896,-153,2048,0,35},
    {11,0,493,1024,-1945,-153,0,0,35},
    {11,0,491,291,-899,-302,0,0,35},
    {11,0,491,1757,-899,-302,2048,0,35},
};
struct Forecourt {
    uint32_t level,room;
    int32_t org[3],max[3];       // room 43's box as built (identity check)
    int32_t trigger_x,mouth_x;   // the daylight ramp along the corridor
};
inline constexpr Forecourt hog_forecourt{10,43,{-113664,-3456,-30720},{-97280,0,-21504},-97280,-105472};
// The corridor's daylight: LET THE GAMES BEGIN's corridor paint near its mouth.
inline constexpr uint8_t forecourt_day[3]={0x86,0x88,0x84};
inline constexpr double forecourt_day_strength=0.85,forecourt_day_curve=1.6;
// The rooms the props stand in, as built (identity check before any is made):
// HOG HEAVEN room 43 and LET THE GAMES BEGIN room 0, the start corridor.
struct ForecourtPropRoom {uint32_t level,room;int32_t org[3],max[3];};
inline constexpr ForecourtPropRoom forecourt_prop_rooms[]={
    {10,43,{-113664,-3456,-30720},{-97280,0,-21504}},
    {11,0,{0,-2432,-14336},{2048,256,0}},
};
inline bool hog_forecourt_on() {
    static const bool on=[]{const char* e=std::getenv("DNTTK_HOG_FORECOURT");return !(e && e[0]=='0') && !forecourt_court().faces.empty();}();
    return on;
}
inline bool hog_forecourt_level(uint32_t level) {return level==hog_forecourt.level && hog_forecourt_on();}
}
