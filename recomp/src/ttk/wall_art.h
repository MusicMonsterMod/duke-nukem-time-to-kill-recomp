// D17CK: wall textures laid wrongly in the original levels, drawn right
// (documentation/688-d17ck-wall-art.md).
//
// DUKE HILL and HOG HEAVEN lay some wall tiles wrongly: parapets with stray
// texels or an opaque black background, a gable built from the wrong tiles, a
// lintel with its logs on the slant, a tree with its top drawn twice, walls
// whose brick courses and columns break at a cell's edge. D17CN: the first alley
// (levels 0, 5, 9, 13) has one cell without the curb of its neighbors, a tunnel
// of level 0 one without its rail (documentation/723-d17cn-alley-curb.md). The build step
// tools/local/build_ttk_walls.py repairs those tiles from the owned disc and
// lists the faces that take them (ttk-walls.pack; wall_art.cpp loads it and
// paints the tiles into the second texture bank, x 256-447, y 256-479).
//
// A face is known by its record's offset from the level's room table and by
// the record's own eight bytes (corners, texture entry, flags): another build of
// the level, or a changed record, is left as it is. Only the picture changes:
// page, palette and texture corners of the face, in the Polymorph world path
// (near_clip.cpp). Geometry, paint, light, collision and the level's data in
// guest RAM are the game's. Modernized only. Developer: DNTTK_WALL_ART=0.
//
// near_clip.cpp is linked into the native tests without wall_art.cpp, so the
// table's pointer lives here; it is set once, before the first level, and
// only read after that (the redraw workers too).
#pragma once
#include <cstddef>
#include <cstdint>

namespace ttk {
struct WallArtFace {uint32_t offset,word[2];uint16_t tpage,clut;uint8_t uv[8];uint32_t bank;};
static_assert(sizeof(WallArtFace)==28,"the pack's face record");
struct WallArtLevel {uint32_t level;const WallArtFace* faces;size_t count;};   // sorted by offset
inline const WallArtLevel* wall_art_levels=nullptr;
inline size_t wall_art_level_count=0;
inline const WallArtLevel* wall_art_level(uint32_t level) {
    for(size_t i=0;i<wall_art_level_count;++i) if(wall_art_levels[i].level==level) return &wall_art_levels[i];
    return nullptr;
}
// The face at `offset` holding these two words, or none.
inline const WallArtFace* wall_art_face(const WallArtLevel& l,uint32_t offset,uint32_t w0,uint32_t w1) {
    size_t a=0,b=l.count;
    while(a<b) {const size_t m=(a+b)/2;if(l.faces[m].offset<offset) a=m+1;else b=m;}
    if(a>=l.count || l.faces[a].offset!=offset) return nullptr;
    const WallArtFace& f=l.faces[a];
    return f.word[0]==w0 && f.word[1]==w1?&f:nullptr;
}
// Loads the pack (once) and paints its tiles into the second bank.
void wall_art_paint_bank(uint16_t* bank);
}
