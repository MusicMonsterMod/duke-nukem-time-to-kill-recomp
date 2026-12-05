// D17BS: stray faces in the original level data, left out of the picture
// (documentation/616-d17bs-stray-fin.md).
//
// LEVEL 6 (the channel past the start, room 3, mesh piece 0x8018dad0 in the
// user's saves): one triangle, texture entry 415 (used by no other face on the
// level), hangs from the channel's west wall in the plane where room 3 meets
// the next room. Its corners: two on the wall (x -22528, heights 8192 and
// 10240, the water surface and 2048 below it) and one a cell across the
// channel at the lower height (x -21504, height 10240), a corner no other face
// of the level uses. It closes nothing: the next room carries the channel on
// through the same plane, the channel floor is 1024 lower still, and the
// game's collision (LEVELxx.COL) has nothing there (Duke swims through it).
// The independent first-person camera wades and dives up to it, where it
// stands as a dark fin across the water (D17AS measured it in 2026-11).
//
// The face is recognized by its level, its texture entry and its shape on the
// game's grid (corner bytes: x and z in 1024 steps, height in 128 steps), not
// by address. It is left out where the host draws the world (the Polymorph
// near-clip world path) and of the live-shadow mesh, so it neither shows nor
// casts a shadow. The level's data in guest RAM is not changed, so savestates
// and the game's own logic see the level as built. Modernized only; Vanilla
// and the Classic renderer keep it. Developer: DNTTK_STRAY_FIN=0 keeps it.
#pragma once
#include <cstdint>

namespace ttk {
// Corner grid bytes of a GT3 face, in its record's corner order: b[k][0] x
// (1024 units), b[k][1] height (128 units, down positive), b[k][2] z (1024).
// True for the D17BS fin's shape: all corners in one z plane; two on one x
// line (the wall) 16 height steps (2048) apart; the third one cell off that
// line at the lower wall corner's height.
constexpr bool stray_fin_shape(const uint8_t b[3][3]) {
    if(b[0][2]!=b[1][2] || b[1][2]!=b[2][2]) return false;
    for(unsigned c=0;c<3;++c) {   // c: the corner off the wall
        const unsigned a=(c+1)%3,d=(c+2)%3;
        if(b[a][0]!=b[d][0]) continue;
        const unsigned hi=b[a][1]<b[d][1]?a:d,lo=hi==a?d:a;   // hi: the upper wall corner (smaller height byte)
        if(b[lo][1]-b[hi][1]!=16) return false;
        const int dx=int(b[c][0])-int(b[a][0]);
        return (dx==1 || dx==-1) && b[c][1]==b[lo][1];
    }
    return false;
}
constexpr int16_t stray_fin_texture=415;
constexpr uint32_t stray_fin_level=6;
}

#if defined(TTK_STRAY_FACES_GUEST)
#include "mod_plugins.h"
#include "pc_input.h"
#include <cstdlib>
namespace ttk {
inline bool stray_fin_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_STRAY_FIN");return !(e && e[0]=='0');}();return on;}
// A world face record (8 bytes: corner indices, texture entry, flags) of the
// mesh piece `mesh`, with `corners` corners (3: GT3, 4: GT4): true when it is
// a stray face to leave out.
inline bool stray_world_face(uint32_t mesh,uint32_t record,unsigned corners) {
    if(corners!=3 || (int16_t)psx_mod_read_half(record+4)!=stray_fin_texture) return false;
    if(psx_mod_read_word(0x800be570u)!=stray_fin_level || !input_modernized() || !stray_fin_on()) return false;
    const uint32_t word=psx_mod_read_word(record);const unsigned count=psx_mod_read_half(mesh+0x14);
    uint8_t b[3][3];
    for(unsigned k=0;k<3;++k) {
        const unsigned idx=(word>>(8*k))&0xff;
        if(idx>=count) return false;
        const uint32_t w0=psx_mod_read_word(mesh+0x1c+8*idx);
        b[k][0]=uint8_t(w0);b[k][1]=uint8_t(w0>>8);b[k][2]=uint8_t(w0>>16);
    }
    return stray_fin_shape(b);
}
}
#endif
