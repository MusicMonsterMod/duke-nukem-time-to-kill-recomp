// D45A: MINER 69ER's exit tunnel leads somewhere
// (documentation/668-d45a-exit-tunnel.md).
//
// The level ends as Duke enters room 50 (an area exit, note 622): a straight
// 7 x 2 cell plank corridor behind the boarded door, every vertex painted
// 0x414141, so its rock back wall was lit as brightly as the doorway and the
// time slip held a view of a dead end. FAMILY JEWELS' exit (room 27) shows the
// game's own answer: light at the mouth, a floor ramping down, paint falling
// to black and no back wall.
//
// Modernized rebuilds the room as one world piece in the roof caps' block
// (sky_borrow.h), drawn with room 50 by host visibility, and leaves the
// original piece out of the host's draw and the live-shadow mesh:
// - every face of the room is copied with its texture entry, flags and corner
//   order; from cell 3 on, floor and ceiling step down 256 a cell (FAMILY
//   JEWELS' pitch), on the 128 grid;
// - the back wall is dropped; the last cell's faces repeat for extend_cells
//   more cells down the ramp, and the back wall closes the far end, far below
//   the doorway's sightline;
// - the paint falls from the room's 0x41 at the door to black by cell 5, with
//   a warm pool round two of the level's own wall lanterns (type 371, as in
//   room 22), which the game thread places on the side walls of cell 1
//   (CreateObject, exit_tunnel.inc) and the level's lamp file lights.
// Collision is not changed: the exit fires at the doorway, so Duke never walks
// the tunnel. Guest RAM of the level stays as built (savestates, logic); only
// the two lanterns are real objects of the level. Vanilla and the Classic
// renderer keep the original room. Developer: DNTTK_EXIT_TUNNEL=0 keeps it
// as built (no rebuild, no lanterns); DNTTK_SKY_SHAFT_TRACE=1 prints the build.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <vector>
#include "sky_borrow.h"
#include "mod_plugins.h"

namespace ttk {
struct ExitTunnel {
    uint32_t level,room;
    int32_t org[3],max[3];      // the room's box as built (identity check)
    unsigned ramp_from;         // the first cell whose far side steps down
    unsigned extend_cells;      // cells added past the back wall
    int32_t lantern_x,lantern_y,lantern_z[2];   // the two wall lanterns (world)
    uint16_t lantern_yaw[2];
};
inline constexpr ExitTunnel exit_tunnels[]={
    // MINER 69ER room 50; the lanterns hang 63 off the side walls at room 22's
    // lantern height, facing in as room 22's do.
    {2,50,{84992,11392,-12288},{92160,13312,-10240},3,4,86528,12534,{-12225,-10303},{1496,3545}},
};
constexpr uint16_t exit_tunnel_lantern_type=371;
inline bool exit_tunnel_on() {
    static const bool on=[]{const char* e=std::getenv("DNTTK_EXIT_TUNNEL");return !(e && e[0]=='0');}();
    return on;
}
inline const ExitTunnel* exit_tunnel_for(uint32_t level) {
    for(const auto& t:exit_tunnels) if(t.level==level) return &t;
    return nullptr;
}
// The rebuilt piece is preceded in the caps block by 16 bytes: this magic,
// the room, the original piece's address, 0.
constexpr uint32_t exit_tunnel_magic=0x41353444u;   // "D45A"
// The rebuilt tunnel pieces drawn with `room` (for the room mesh the bake lights).
inline std::vector<uint32_t> exit_tunnel_pieces(uint32_t room) {
    std::vector<uint32_t> out;
    if(!roof_cap_block) return out;
    for(unsigned i=0,n=roof_cap_count(psx_mod_read_word(0x800be570u));i<n;++i) {
        const uint32_t p=roof_cap_piece(i);
        if(roof_cap_room(i)==room && roof_cap_owns(p-16) && psx_mod_read_word(p-16)==exit_tunnel_magic) out.push_back(p);
    }
    return out;
}
// True when `piece` of `room` is an original piece the rebuilt tunnel stands in for.
inline bool exit_tunnel_hides(uint32_t room,uint32_t piece) {
    if(!roof_cap_block) return false;
    for(unsigned i=0,n=roof_cap_count(psx_mod_read_word(0x800be570u));i<n;++i) {
        if(roof_cap_room(i)!=room) continue;
        const uint32_t p=roof_cap_piece(i);
        if(!roof_cap_owns(p-16) || psx_mod_read_word(p-16)!=exit_tunnel_magic) continue;
        if(psx_mod_read_word(p-8)==piece) return true;
    }
    return false;
}
}
