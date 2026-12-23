#pragma once
// D26O: dnunlock, all locks toggled (unlock.inc, note 675). Pure data and
// rules, so the native tests check them without the game.
//
// The locks, switches and puzzles of the campaign are not data: each level's
// overlay has one use handler that switches on the object's slot (0x34, the
// level object table 0x800d2550) and starts what that slot opens. This table
// is what those handlers say, read from the owned disc's overlays: which slot
// opens which objects, and the state the handler leaves behind. A number is a
// slot of the level object table.
#include <cstdint>

namespace ttk::unlock_rules {
// How the thing that opens is run.
//   Swing  the door class 32 (0x80093444): state 0 shut, 1 open, 2/3 moving.
//   Slide  the mover class 43 (0x80093bcc): bit 0 of its record's halfword 2
//          is set while it rests where the level put it, clear at the far end.
//   Wall   a piece taken out of its room and put back (0x80092d20/0x80092c34):
//          state 0 there, 1 gone.
enum class Kind : uint8_t {Swing,Slide,Wall};
struct Door {uint8_t slot;Kind kind;};
// A lock or switch that is set once and stays set: its state byte becomes 1,
// its mesh the type's second one where the handler changes it, and the
// handler's bits go into the level's progress word 0x800dd878.
struct Solve {uint8_t slot;bool model;uint32_t flags;};
struct Level {
    unsigned level;
    const Door* doors;unsigned door_count;
    const Solve* solves;unsigned solve_count;
};
constexpr Kind Sw=Kind::Swing,Sl=Kind::Slide,Wa=Kind::Wall;

// TIME TO KILL: locks 42, 43; switches 38 (doors 35, 36) and 20 (door 17).
inline constexpr Door doors0[]={{31,Sw},{32,Sw},{33,Sw},{34,Sw},{35,Sw},{36,Sw},{17,Sw}};
inline constexpr Solve solves0[]={{42,true,0},{43,true,0},{38,true,0},{20,true,0}};
// DUKE HILL: lock 6; switches 24 (17), 27 (5), 36 (the gates in turn); 23 opens
// on its own flag (4); 30 shuts behind Duke.
inline constexpr Door doors1[]={{2,Sw},{3,Sw},{17,Sw},{5,Sw},{23,Sw},{30,Sw},{1,Sw},{31,Sw},{37,Sw},{38,Sw},
                                {28,Sw},{29,Sw},{4,Sw},{32,Sw},{33,Sw},{34,Sw},{35,Sw}};
inline constexpr Solve solves1[]={{6,true,0},{24,false,0}};
// MINER 69ER: lock 10; switch 21 (18); the panels 5, 6, 7 swap four walls.
inline constexpr Door doors2[]={{8,Sw},{9,Sw},{18,Sw},{1,Wa},{2,Wa},{3,Wa},{4,Wa}};
inline constexpr Solve solves2[]={{10,true,0},{21,false,0},{5,false,0},{6,false,0},{7,false,0}};
// GOLD AND GUNS: the three guns (switches 5, 8, 9: bits 1, 2, 4), the elevator
// switch 28 that wants all three (14, 17), the doors all three open (18, 19:
// bit 0x10) and switch 32 (30, 31).
inline constexpr Door doors3[]={{14,Sw},{17,Sw},{18,Sw},{19,Sw},{30,Sw},{31,Sw}};
inline constexpr Solve solves3[]={{5,false,1},{8,false,2},{9,false,4|0x10},{28,false,0},{32,false,0}};
// OBEY OR DIE: lock 20 (16); the conveyor switch 6 (5); the power slot 1
// (15, 30), which keeps no state: it holds a crystal, not a lock.
inline constexpr Door doors5[]={{16,Sl},{5,Sl},{15,Sl},{30,Sl}};
inline constexpr Solve solves5[]={{20,true,0}};
// FAMILY JEWELS: locks 5 and 27 (6, 7); switches 23 (4), 24 (8), 3 (25, 26);
// the jewel wheel 22 (20, 21).
inline constexpr Door doors6[]={{6,Sw},{7,Sw},{4,Sw},{8,Sw},{25,Sw},{26,Sw},{20,Sw},{21,Sw}};
inline constexpr Solve solves6[]={{5,true,0},{27,true,0},{23,false,0},{24,false,0},{3,false,0}};
// RESISTANCE IS FEUDAL: lock 14 (10, 12); reader 25 (21-24); wheels 13 (11, drains) and 19
// (18, drains); the pair 26, 27 (17); the cage switch 7 (the bars in turn).
inline constexpr Door doors7[]={{10,Sw},{12,Sw},{11,Sw},{18,Sw},{17,Sw},{21,Sl},{22,Sl},{23,Sl},{24,Sl},
                                {1,Sw},{2,Sw},{3,Sw},{4,Sw},{5,Sw},{6,Sw},{15,Sw},{16,Sw}};
inline constexpr Solve solves7[]={{14,true,0},{25,false,0},{26,false,0},{27,false,0},{13,false,4},{19,false,2}};
// HOLY TERROR: switches 10 (7), 15 (8, 9), 17 (2). The levers are in unlock.inc.
inline constexpr Door doors8[]={{7,Sw},{8,Sw},{9,Sw},{2,Sw}};
inline constexpr Solve solves8[]={{10,false,0},{15,false,0},{17,false,0}};
// PIG FACTORY: lock 18 (16, 17); switch 26 (25); wheel 5 (8); the wall socket
// (10). The wheels' water, lock 22 and switch 30 are in unlock.inc.
inline constexpr Door doors9[]={{16,Sw},{17,Sw},{25,Sw},{8,Sw},{10,Sw}};
inline constexpr Solve solves9[]={{18,true,0},{26,true,0}};
// HOG HEAVEN: locks 20 (21) and 19 (22); switches 37 (36) and 38 (3, 4).
inline constexpr Door doors10[]={{21,Sw},{22,Sw},{36,Sw},{3,Sw},{4,Sw}};
inline constexpr Solve solves10[]={{20,true,0},{19,true,0},{37,false,0},{38,false,0}};
// LET THE GAMES BEGIN: lock 17 (13, 14); the three switches 1, 2, 3 (door 4,
// bit 8); the ambush doors (bit 1: started, so they do not shut again).
inline constexpr Door doors11[]={{13,Sw},{14,Sw},{4,Sw},{15,Sw},{16,Sw},{5,Sw},{6,Sw},{7,Sw},{8,Sw},{9,Sw},{10,Sw},{18,Sw},{19,Sw}};
inline constexpr Solve solves11[]={{17,true,0},{1,false,0},{2,false,0},{3,false,8|1}};

template<unsigned D,unsigned S> constexpr Level row(unsigned level,const Door (&d)[D],const Solve (&s)[S]) {return {level,d,D,s,S};}
inline constexpr Level levels[]={
    row(0,doors0,solves0),row(1,doors1,solves1),row(2,doors2,solves2),row(3,doors3,solves3),row(5,doors5,solves5),
    row(6,doors6,solves6),row(7,doors7,solves7),row(8,doors8,solves8),row(9,doors9,solves9),row(10,doors10,solves10),
    row(11,doors11,solves11)};
// The level's locks, or nullptr: a level without any (the challenge stages,
// the boss levels and BLOOD BATHS).
inline const Level* find(unsigned level) {
    for(const Level& l:levels) if(l.level==level)return &l;
    return nullptr;
}

enum class Rest : uint8_t {Shut,Open,Moving};
inline Rest swing_rest(unsigned state,bool listed) {return listed || state>1?Rest::Moving:state?Rest::Open:Rest::Shut;}
inline Rest slide_rest(unsigned bits,bool listed) {return listed?Rest::Moving:(bits&1)?Rest::Shut:Rest::Open;}
inline Rest wall_rest(unsigned state) {return state?Rest::Open:Rest::Shut;}
// Which doors a use runs: every shut one while any is shut, else every open
// one. (EDuke32 runs every door each time, so one already open shuts; here the
// first use always leaves the whole level open.) Moving doors are left alone,
// and nothing is shut while one still moves (Moving: no door runs), so uses in
// quick succession never leave the level half open.
inline Rest target(unsigned shut,unsigned moving) {return shut?Rest::Shut:moving?Rest::Moving:Rest::Open;}

// The message, as Duke 3D has it (quote 100 of duke3d.grp).
inline constexpr const char* notice="ALL LOCKS TOGGLED";
}
