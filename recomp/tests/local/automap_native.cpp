// D70: the level map's builder (automap_build.cpp) on a synthetic level:
// two rooms in the game's room format, no retail data. Build: cmake --build
// build-local --target ttk-automap-test, then run build-local/ttk-automap-test.
#include "automap_build.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
std::vector<uint8_t> ram(0x200000);
void w32(uint32_t a,uint32_t v) {std::memcpy(&ram[a&0x1fffff],&v,4);}
void w16(uint32_t a,uint16_t v) {std::memcpy(&ram[a&0x1fffff],&v,2);}
struct Piece {std::vector<uint32_t> verts;std::vector<std::vector<int>> quads;};
// A piece at `at`: vertices (grid bytes x, y, z), then one GT4 group.
uint32_t put_piece(uint32_t at,const Piece& p) {
    w16(at+0x14,uint16_t(p.verts.size()));
    for(size_t j=0;j<p.verts.size();++j) {w32(at+0x1c+8*j,p.verts[j]);w32(at+0x1c+8*j+4,0x808080);}
    const uint32_t list=0x1c+8*uint32_t(p.verts.size())+16;
    w32(at+0x18,list);
    uint32_t cur=at+list;
    w32(cur,0x61u|uint32_t(p.quads.size())<<16);cur+=4;
    for(auto& q:p.quads) {w32(cur,uint32_t(q[0])|q[1]<<8|q[2]<<16|uint32_t(q[3])<<24);w16(cur+4,0);w16(cur+6,0);cur+=8;}
    w32(cur,0xff);
    return cur+16;
}
uint32_t v(int x,int y,int z) {return uint32_t(x)|uint32_t(y)<<8|uint32_t(z)<<16;}
}

int main() {
    const uint32_t table=0x80100000u,textures=0x80110000u;
    w32(0x800da454u,table);w32(0x800da47cu,2);
    w32(0x800d67a8u+0x58,textures);
    w32(textures,0x7fc0u<<16|0x0000);w32(textures+4,0x0085u<<16|0x00ff);w32(textures+8,0xffffu<<16|0xff00);
    // Room 0 at (0, -1024, 0): a 2048 floor at y 0 and a wall rising on x = 0.
    // Room 1 at (2048, -1024, 0): its floor beside it (a frontier at x 2048),
    // a 512 drop at x 4096 to a lower floor (a ledge), and a 128 step down at
    // x 6144 (a stair).
    const uint32_t rooms[2][3]={{0,uint32_t(-1024),0},{2048,uint32_t(-1024),0}};
    Piece p0{{v(0,8,0),v(0,8,2),v(2,8,0),v(2,8,2),v(0,0,0),v(0,0,2)},{{0,1,2,3},{4,5,0,1}}};
    Piece p1{{v(0,8,0),v(0,8,2),v(2,8,0),v(2,8,2),v(2,12,0),v(2,12,2),v(4,12,0),v(4,12,2),v(4,13,0),v(4,13,2),v(5,13,0),v(5,13,2)},
             {{0,1,2,3},{2,3,4,5},{4,5,6,7},{6,7,8,9},{8,9,10,11}}};
    uint32_t at=0x80120000u;
    for(int k=0;k<2;++k) {
        const uint32_t r=table+88*k;
        w32(r,rooms[k][0]);w32(r+4,rooms[k][1]);w32(r+8,rooms[k][2]);
        ram[(r+0x32)&0x1fffff]=1;w32(r+0x40,at);w32(at,at+16);
        at=put_piece(at+16,k?p1:p0);
        ram[(r+0x30)&0x1fffff]=1;w32(r+0x38,at);w16(at+6,0);w16(at+14,uint16_t(1-k));at+=48;
    }
    auto g=ttk::automap_build(ram.data(),7,300);
    assert(g);
    std::printf("faces %u floors %u walls %u ceilings %u | lines wall %u ledge %u step %u frontier %u\n",
                g->faces,g->floor_tris,g->walls,g->ceilings,g->wall_lines,g->ledge_lines,g->step_lines,g->frontier_lines);
    assert(g->floor_tris==8 && g->walls==6 && g->ceilings==0);
    assert(g->ledge_lines==1 && g->step_lines==1 && g->frontier_lines==1 && g->wall_lines==10);
    assert(g->portals[0].size()==1 && g->portals[0][0]==1 && g->portals[1][0]==0);
    // Floor vertices carry their texture: page 0x85 (x 320, y 0, 8-bit), CLUT 0x7fc0 (x 0, y 511).
    const float* f=g->floors.data();
    assert(f[9]==0 && f[10]==511 && f[11]==320 && f[12]==0 && f[13]==1);
    assert(f[1]==0 && f[5]==0);   // y 0 (origin -1024 + 8 * 128), room 0
    // The ledge line lies on the upper floor's edge (y 0), the step's on the upper step (y 512).
    for(size_t i=0;i<g->lines.size();i+=TTK_AUTOMAP_LINE_FLOATS) {
        const float* L=&g->lines[i];
        if(L[6]==TTK_AUTOMAP_LINE_LEDGE) assert(L[0]==4096 && L[1]==0);
        if(L[6]==TTK_AUTOMAP_LINE_STEP) assert(L[0]==6144 && L[1]==512);
        if(L[6]==TTK_AUTOMAP_LINE_FRONTIER) assert(L[0]==2048 && ((L[7]==0 && L[8]==1) || (L[7]==1 && L[8]==0)));
    }
    // D70C: the floor under a point, the highest one not above `top` (y down).
    {
        double y=0;int room=-1;
        assert(ttk::automap_floor_under(*g,1000,1000,-5000,y,room) && y==0 && room==0);
        assert(ttk::automap_floor_under(*g,3000,1500,-5000,y,room) && y==0 && room==1);
        assert(ttk::automap_floor_under(*g,5000,500,-5000,y,room) && y==512 && room==1);   // past the ledge
        assert(ttk::automap_floor_under(*g,6500,1999,0,y,room) && y==640);                  // past the stair
        assert(!ttk::automap_floor_under(*g,1000,1000,1,y,room));      // under the floor: none
        assert(!ttk::automap_floor_under(*g,9000,1000,-5000,y,room));  // off the map
        assert(!ttk::automap_floor_under(*g,1000,3000,-5000,y,room));
    }
    // A room table that is not one gives no map.
    w32(0x800da47cu,0);
    assert(!ttk::automap_build(ram.data(),7,300));
    std::printf("automap builder: ok\n");
    return 0;
}
