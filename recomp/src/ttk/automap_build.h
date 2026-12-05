// D70: the level map's data, built from a level's own room meshes in guest
// RAM (documentation/612-d70-automap.md). Nothing here is tied to a shipped
// level: any level the game loads in its room format (a custom map included)
// gets its map from its rooms, floors, walls and portals, as Duke 3D builds
// its overhead map from whatever sectors a map has.
#pragma once
#include "ttk_automap.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace ttk {
struct AutomapGeo {
    uint32_t level=0,table=0,count=0;
    std::vector<float> floors;   // TTK_AUTOMAP_FLOOR_FLOATS per vertex
    std::vector<float> lines;    // TTK_AUTOMAP_LINE_FLOATS per line
    std::vector<std::vector<uint16_t>> portals;   // per room: target rooms (any state)
    uint32_t gen=0;
    double build_ms=0;
    unsigned faces=0,floor_tris=0,walls=0,ceilings=0;
    unsigned wall_lines=0,ledge_lines=0,step_lines=0,frontier_lines=0;
};
// ram: the 2 MB of main RAM (0x80000000..), a copy taken in play. Returns
// null when the room table is not a plausible one. step_height: a drop under
// this is a stair (a faint line), above it a ledge.
std::shared_ptr<AutomapGeo> automap_build(const uint8_t* ram,uint32_t level,double step_height);
// D70C: the highest floor of the map straight under (x, z) that is not above
// `top` (y is down: a floor at y >= top), as the floor Duke would land on.
// Sets y and the floor's room; false when no floor lies under that point.
bool automap_floor_under(const AutomapGeo& g,double x,double z,double top,double& y,int& room);
}
