// D45: MINER 69ER's drill pit, remastered (documentation/666-d45-drill-pit.md).
// Shared by the game thread (drill_pit.inc: the lamps, the events, the
// sounds) and the draw threads (prop_lights.cpp: the glows).
//
// The pit (level 2, room 38) is a 10 x 14 cell cavern round a giant drill:
// a cutter head (prop type 336) and its column (424) turning together, four
// cutter lobes (337) orbiting them over the churned floor, a gantry of beams
// (754) overhead and eight wall lamps (760) round the walls. The pit had no
// lamps: the drill read as a dark lump on brown rock. The models are found by
// their data, so any copy of the drill in any level is a pit. Nothing here
// writes guest RAM.
#pragma once
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "psx_replay_local.h"
#include "mod_plugins.h"

namespace ttk {
inline bool drill_mesh_is(uint32_t mesh,unsigned count,uint32_t w0,uint16_t h0,uint32_t wl,uint16_t hl) {
    if(mesh<0x80010000u || mesh>0x801ffff0u || (mesh&3) || psx_mod_read_byte(mesh+6)!=count) return false;
    const uint32_t vp=psx_mod_read_word(mesh+0x10);
    if(vp<0x80010000u || vp>0x801fff00u-8*count || (vp&3)) return false;
    return psx_mod_read_word(vp)==w0 && psx_mod_read_half(vp+4)==h0 &&
           psx_mod_read_word(vp+8*(count-1))==wl && psx_mod_read_half(vp+8*(count-1)+4)==hl;
}
// The cutter head: 76 vertices, 6650 x 4046 x 6700 (model y -2023..2023:
// its foot on the floor at +2023), first vertex (2208, -657, -803), the last
// (-288, -2023, 330).
inline bool drill_head_mesh(uint32_t mesh) {return drill_mesh_is(mesh,76,0xfd6f08a0u,0xfcdd,0xf819fee0u,0x014a);}
// A cutter lobe: 26 vertices, 3533 x 1523 x 3533 (model y -491..1032, its
// underside on the floor), first vertex (0, -487, 0), the last (0, 1032, 0).
inline bool drill_lobe_mesh(uint32_t mesh) {return drill_mesh_is(mesh,26,0xfe190000u,0x0000,0x04080000u,0x0000);}
// The wall lamp: 25 vertices, a flat disc 920 across (model z -64..64: its
// face looks along model z), first vertex (277, -114, 64), the last (103,
// 460, 63).
inline bool pit_globe_mesh(uint32_t mesh) {return drill_mesh_is(mesh,25,0xff8e0115u,0x0040,0x01cc0067u,0x003f);}
// A gantry beam (the monkey bars): 28 vertices, 1024 x 128 x 6144, first
// vertex (-512, 64, -3072), the last (-512, -64, 3072).
inline bool pit_beam_mesh(uint32_t mesh) {return drill_mesh_is(mesh,28,0x0040fe00u,0xf400,0xffc0fe00u,0x0c00);}

// A world point drawn with a static prop of the pit (a beam or a wall lamp):
// the prop record and the point in its model space.
struct DrillAnchor {
    std::atomic<uint32_t> o{0};
    std::atomic<float> at[3]{};
};
// Live levels the game thread sets each tick and the glows read (0-1 unless
// noted). heat: the cutter's glow (1 = working, up to about 1.8 in a surge);
// grit: dust falling from the roof (an event shaking the pit).
struct DrillFx {
    std::atomic<bool> on{true};          // console "drill off|on" (session)
    std::atomic<bool> found{false};      // a pit in this level
    std::atomic<float> heat{1},surge{0},alarm{0},flash{0},alarm_phase{0},grit{0};
    DrillAnchor shaft,blast;             // the shaft's light column (its bottom), the blast's flare
    // The drill's glows (prop_lights.cpp drill_glows): the head's place and
    // the cutter lobes' records (their places are read as they move).
    std::atomic<float> head_at[3]{};
    std::atomic<unsigned> lobes{0};
    std::atomic<uint32_t> lobe[4]{};
    std::atomic<float> shaft_h{5000};    // the column's height
};
inline PSX_RL_OBJ DrillFx drill_fx;
PSX_RL_COPY_INLINE(drill_fx)
// Developer: DNTTK_DRILL_PARTS, the parts that run ("lamps,glows,events,ambience" by
// default), for A/B tests.
inline bool drill_part(const char* part) {
    static const char* const parts=std::getenv("DNTTK_DRILL_PARTS");
    return !parts || std::strstr(parts,part)!=nullptr;
}
}
