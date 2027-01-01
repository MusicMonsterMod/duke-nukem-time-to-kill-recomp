// D17BS: stray faces in the original level data, left out of the picture
// (documentation/616-d17bs-stray-fin.md). D17BV: a ceiling seam joined by
// moving three corners (below).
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

// D17BV: LEVEL 6 vault ceiling joined (documentation/621-d17bv-ceiling-gap.md).
//
// In rooms 7 and 41 two rows of the vault's ceiling cells meet along the
// crown line z 47104. Over x -19456..-18432 the southern row ends at height
// 5632 and the northern one at 5760 (one 128 step lower; heights grow
// downward), and the western cell of room 41 has the same mismatch at x
// -19456. The risers that should have closed the step are a collapsed
// triangle (room 7 face 44, all corners on one line) in room 7 and nothing
// in room 41, so a V notch opened onto the sky over the crown, seen by the
// independent first-person camera looking up.
//
// The seam is joined instead of walled: the three southern corners at 5632
// are drawn one step lower, at 5760, where the northern row's corners are,
// so the brick faces on both sides meet along one crooked crown line
// (5632 at x -20480, then 5760 from -19456 east), as the rest of the vault
// is built. Heights stay on the game's 128 grid; x and z do not move. The
// two risers in the seam then lie flat on it and draw nothing. Only the
// picture and the live-shadow mesh see the move: the level's data in guest
// RAM, savestates and collision are unchanged (the crown is far out of
// reach). Modernized only. Developer: DNTTK_VAULT_JOIN=0 keeps the notch.
//
// D17BU: Challenge 1 (level 21) passage lintel joined, the same way
// (documentation/617-d17br-level-geometry-guide.md, D17BU). In room 0 a
// passage two cells wide (z -6144..-4096) runs +x through the brick wall at
// x 10240. The wall's front faces end at height -2048 over the passage, but
// the passage's sloped ceiling starts 256 lower, at -1792 (rising to -1536
// at x 11264), and no lintel face closes the 256 between them: a black strip
// over the opening, under the original third-person camera's view but seen
// by the first-person view looking up. The ceiling's three front corners are
// drawn two steps higher, at -2048, so the ceiling meets the wall along its
// lower edge; its slope steepens (-2048 to -1536 over the cell) and the side
// walls of the passage reach up to it. The four vertex records are in two
// mesh pieces (the middle corner is in both). The arena's mirror passage
// through the wall at x -10240 has the same gap and is joined the same way.
// The only such stacked open edges on the level (an edge scan of all rooms).
//
// D17CR: level 26, the gate pillars (documentation/731-d17cr-gate-pillar-slots.md).
// In each gate (rooms 3 and 8) the upper half of both pillars is a box from
// height -5120 down to -4224, but the ledge it stands on is at -4096: a slot
// 128 high went right round it, with the sky behind. The box's eight lower
// corners a gate are drawn one step lower, on the ledge.
constexpr unsigned vault_join_most=8;   // moves in one mesh piece
struct VertexMove {uint32_t level,room;int x,y,z,to_y;};
constexpr VertexMove vault_join_moves[]={
    {6,7,-19456,5632,47104,5760},   // D17BV room 7 vertex 3 (faces 45, 47)
    {6,7,-18432,5632,47104,5760},   // D17BV room 7 vertex 11 (faces 46, 47, 50, 51)
    {6,41,-19456,5632,47104,5760},  // D17BV room 41 vertex 64 (face 140)
    {21,0,10240,-1792,-6144,-2048}, // D17BU room 0 piece 1 vertex 53 (faces 764, 809)
    {21,0,10240,-1792,-5120,-2048}, // D17BU room 0 vertex 60 / 20 (faces 809, 990)
    {21,0,10240,-1792,-4096,-2048}, // D17BU room 0 piece 2 vertex 26 (faces 955, 990)
    {21,0,-10240,-1792,-6144,-2048},  // D17BU mirror passage: vertex 24 (faces 159, 184)
    {21,0,-10240,-1792,-5120,-2048},  // D17BU vertex 31 / 9 (faces 184, 327)
    {21,0,-10240,-1792,-4096,-2048},  // D17BU vertex 15 (faces 298, 327)
    // D17CR, room 3 piece 1 and room 8 piece 2: x, z of the four lower corners of each box
    {26,3,8192,-4224,-2048,-4096},
    {26,3,8192,-4224,-1024,-4096},
    {26,3,9216,-4224,-2048,-4096},
    {26,3,9216,-4224,-1024,-4096},
    {26,3,11264,-4224,-2048,-4096},
    {26,3,11264,-4224,-1024,-4096},
    {26,3,12288,-4224,-2048,-4096},
    {26,3,12288,-4224,-1024,-4096},
    {26,8,8192,-4224,-29696,-4096},
    {26,8,8192,-4224,-28672,-4096},
    {26,8,9216,-4224,-29696,-4096},
    {26,8,9216,-4224,-28672,-4096},
    {26,8,11264,-4224,-29696,-4096},
    {26,8,11264,-4224,-28672,-4096},
    {26,8,12288,-4224,-29696,-4096},
    {26,8,12288,-4224,-28672,-4096},
};
// D17CI: MOLOCH THE GATEKEEPER (level 29) room 6, the grille dais in the
// middle of the arena (documentation/671-d17ci-moloch-ceiling-and-dais.md).
// Under the see-through grille platform and ramps (x -4096..4096, z
// -4096..3072, top at y -384) the level builds a tub: a pit down to y 3072
// around a hollow core, 249 single-sided faces in pieces 8, 14, 15, 16, 24,
// 31 and 32. Most of its walls and slopes are wound to be seen from outside
// the dais, not from above the grille, so looking down through the grille the
// far side and the core's funnel are culled and the structure's back
// disappears as Duke walks round it. Every face with all corners in the box
// is drawn from both sides (the face's own texture and paint, mirrored on the
// back), the grille's slab included: its panels on the far sides of the
// octagon face away from a viewer outside and culled too, so about half the
// sides' grating showed at any time (D17CI round 2). No
// back-to-back duplicates exist there to fight in depth. Picture only:
// collision (LEVELxx.COL) and the level's data are unchanged. Modernized,
// Polymorph. Developer: DNTTK_TWO_SIDED=0 keeps the original cull.
struct TwoSidedBox {uint32_t level,room;int x0,y0,z0,x1,y1,z1;};
constexpr TwoSidedBox two_sided_boxes[]={{29,6,-4096,-384,-4096,4096,3072,3072}};
// The levels with a move (the find below is skipped on every other level).
constexpr bool vault_join_level(uint32_t level) {
    for(const VertexMove& m:vault_join_moves) if(m.level==level) return true;
    return false;
}
// A move keeps the corner on the grid: its new height is a 128 step from the
// room origin when the old one is.
constexpr bool vertex_move_on_grid(const VertexMove& m) {return ((m.to_y-m.y)%128)==0 && m.to_y!=m.y;}
}

#if defined(TTK_STRAY_FACES_GUEST)
#include "sky_borrow.h"   // D17BW: grille_skip_face
#include "mod_plugins.h"
#include "pc_input.h"
#include <cstdio>
#include <cstdlib>
namespace ttk {
inline bool stray_fin_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_STRAY_FIN");return !(e && e[0]=='0');}();return on;}
// A world face record (8 bytes: corner indices, texture entry, flags) of the
// mesh piece `mesh`, with `corners` corners (3: GT3, 4: GT4): true when it is
// a stray face to leave out.
inline bool stray_world_face(uint32_t mesh,uint32_t record,unsigned corners) {
    if(grille_skip_face(record)) return true;   // D17BW: drawn as grille by the host (sky_borrow.h)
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
inline bool vault_join_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_VAULT_JOIN");return !(e && e[0]=='0');}();return on;}
// D17BV, D17BU: for a world mesh piece, the vertex moves that apply to it. Fills
// idx (vertex index) and word (its corner word with the new height byte);
// returns how many (0 for every other piece).
inline unsigned vault_join_find(uint32_t mesh,unsigned idx[vault_join_most],uint32_t word[vault_join_most]) {
    const uint32_t level=psx_mod_read_word(0x800be570u);
    if(!vault_join_level(level) || !input_modernized() || !vault_join_on()) return 0;
    const uint32_t table=psx_mod_read_word(0x800da454u),rooms=psx_mod_read_word(0x800da47cu);
    if(!rooms || rooms>512 || table<0x80010000u || table>0x801fff00u-88*rooms) return 0;
    const unsigned count=psx_mod_read_half(mesh+0x14);
    if(!count || count>256) return 0;
    unsigned n=0;uint32_t checked=~0u;
    for(const VertexMove& m:vault_join_moves) {
        if(m.level!=level || m.room>=rooms || m.room==checked) continue;
        const uint32_t rec=table+88*m.room,list=psx_mod_read_word(rec+0x40);const unsigned pieces=psx_mod_read_byte(rec+0x32);
        if(!pieces || list<0x80010000u || list>0x80200000u-4*pieces) continue;   // a byte: up to 255 (level 21 room 0 has 30)
        bool ours=false;for(unsigned i=0;i<pieces && !ours;++i) ours=psx_mod_read_word(list+4*i)==mesh;
        if(!ours) continue;
        checked=m.room;
        const int32_t ox=(int32_t)psx_mod_read_word(rec),oy=(int32_t)psx_mod_read_word(rec+4),oz=(int32_t)psx_mod_read_word(rec+8);
        for(const VertexMove& q:vault_join_moves) {
            if(q.level!=level || q.room!=m.room || n>=vault_join_most) continue;
            for(unsigned i=0;i<count;++i) {
                const uint32_t w0=psx_mod_read_word(mesh+0x1c+8*i);
                const int x=ox+(int16_t)(((w0&0xff)<<10)&0xffff),y=oy+(int16_t)((((w0>>8)&0xff)<<7)&0xffff),z=oz+(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
                if(x!=q.x || y!=q.y || z!=q.z) continue;
                const int byte=(int)((w0>>8)&0xff)+(q.to_y-q.y)/128;
                if(byte<0 || byte>255) break;
                idx[n]=i;word[n]=(w0&~0xff00u)|(uint32_t)byte<<8;++n;break;
            }
        }
    }
    return n;
}
inline bool two_sided_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_TWO_SIDED");return !(e && e[0]=='0');}();return on;}
// D17CI: the two-sided box for this level, or none. The lab switch
// DNTTK_TWO_SIDED_BOX="level room x0 y0 z0 x1 y1 z1" replaces the table (to
// try a region); DNTTK_TWO_SIDED=0 turns both off.
inline const TwoSidedBox* two_sided_box(uint32_t level) {
    static const TwoSidedBox lab=[] {TwoSidedBox b{~0u,0,0,0,0,0,0,0};
        if(const char* e=std::getenv("DNTTK_TWO_SIDED_BOX")) std::sscanf(e,"%u %u %d %d %d %d %d %d",&b.level,&b.room,&b.x0,&b.y0,&b.z0,&b.x1,&b.y1,&b.z1);
        return b;}();
    if(!two_sided_on()) return nullptr;
    if(lab.level!=~0u) return lab.level==level?&lab:nullptr;
    for(const TwoSidedBox& b:two_sided_boxes) if(b.level==level) return &b;
    return nullptr;
}
// The room origin of a world mesh piece when it belongs to `room` (false otherwise).
inline bool mesh_room_origin(uint32_t mesh,uint32_t room,int32_t org[3]) {
    const uint32_t table=psx_mod_read_word(0x800da454u),rooms=psx_mod_read_word(0x800da47cu);
    if(room>=rooms || rooms>512 || table<0x80010000u || table>0x801fff00u-88*rooms) return false;
    const uint32_t rec=table+88*room,list=psx_mod_read_word(rec+0x40);const unsigned pieces=psx_mod_read_byte(rec+0x32);
    if(!pieces || list<0x80010000u || list>0x80200000u-4*pieces) return false;
    bool ours=false;for(unsigned i=0;i<pieces && !ours;++i) ours=psx_mod_read_word(list+4*i)==mesh;
    if(!ours) return false;
    for(int k=0;k<3;++k) org[k]=(int32_t)psx_mod_read_word(rec+4*k);
    return true;
}
}
#endif
