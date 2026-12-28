// D17CK: loads ttk-walls.pack (tools/local/build_ttk_walls.py) for wall_art.h.
#include "wall_art.h"
#include "base_path.h"
#if defined(PSX_SDL3)
#include <SDL3/SDL.h>
#else
#include <SDL.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace ttk {
namespace {
// The bank's free area the pack may write (sky_borrow.cpp ttk_foreign_vram).
constexpr unsigned area_x=256,area_y=256,area_w=192,area_h=224;
struct Tile {unsigned x,y,w,h;std::vector<uint16_t> texels;};
struct Store {std::vector<Tile> tiles;std::vector<std::vector<WallArtFace>> faces;std::vector<WallArtLevel> levels;} store;
std::once_flag once;
uint32_t rd32(const std::vector<uint8_t>& b,size_t o) {return b[o]|b[o+1]<<8|b[o+2]<<16|(uint32_t)b[o+3]<<24;}
bool parse(const std::vector<uint8_t>& b,Store& s) {
    if(b.size()<16 || std::memcmp(b.data(),"TTKWALL1",8)) return false;
    size_t o=8;
    const uint32_t tiles=rd32(b,o);o+=4;
    if(tiles>256) return false;
    for(uint32_t i=0;i<tiles;++i) {
        if(o+8>b.size()) return false;
        uint16_t r[4];std::memcpy(r,&b[o],8);o+=8;
        const size_t n=size_t(r[2])*r[3];
        if(!n || r[0]<area_x || r[1]<area_y || r[0]+r[2]>area_x+area_w || r[1]+r[3]>area_y+area_h || o+2*n>b.size()) return false;
        Tile t{r[0],r[1],r[2],r[3],std::vector<uint16_t>(n)};
        std::memcpy(t.texels.data(),&b[o],2*n);o+=2*n;s.tiles.push_back(std::move(t));
    }
    if(o+4>b.size()) return false;
    const uint32_t levels=rd32(b,o);o+=4;
    if(levels>32) return false;
    for(uint32_t i=0;i<levels;++i) {
        if(o+8>b.size()) return false;
        const uint32_t level=rd32(b,o),n=rd32(b,o+4);o+=8;
        if(!n || n>16384 || o+n*sizeof(WallArtFace)>b.size()) return false;
        std::vector<WallArtFace> f(n);std::memcpy(f.data(),&b[o],n*sizeof(WallArtFace));o+=n*sizeof(WallArtFace);
        for(uint32_t k=1;k<n;++k) if(f[k-1].offset>=f[k].offset) return false;
        s.faces.push_back(std::move(f));s.levels.push_back({level,nullptr,n});
    }
    for(size_t i=0;i<s.levels.size();++i) s.levels[i].faces=s.faces[i].data();
    return o==b.size();
}
void load() {
    if(const char* e=std::getenv("DNTTK_WALL_ART");e && e[0]=='0') return;
    std::string path;
    if(const char* p=std::getenv("DNTTK_WALL_PACK")) path=p;
    else if(auto base=ttk_base_path()) {
        path=std::string(base)+"ttk-walls.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    } else return;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>1024*1024) return;
    std::vector<uint8_t> b(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    Store s;
    if(!file.read(reinterpret_cast<char*>(b.data()),b.size()) || !parse(b,s)) {
        std::fprintf(stderr,"[TTK walls] %s is not a wall pack; the original textures stay\n",path.c_str());return;
    }
    store=std::move(s);   // the vectors' storage, and so the levels' pointers, move with it
}
}
void wall_art_paint_bank(uint16_t* bank) {
    std::call_once(once,load);
    if(store.levels.empty()) return;
    for(const Tile& t:store.tiles) for(unsigned y=0;y<t.h;++y) for(unsigned x=0;x<t.w;++x)
        if(bank[size_t(t.y+y)*1024+t.x+x]) {
            // Another user took this area: the faces would show its texels.
            std::fprintf(stderr,"[TTK walls] the bank's area is in use at %u,%u; the original textures stay\n",t.x+x,t.y+y);return;
        }
    for(const Tile& t:store.tiles) for(unsigned y=0;y<t.h;++y)
        std::memcpy(&bank[size_t(t.y+y)*1024+t.x],&t.texels[size_t(y)*t.w],size_t(t.w)*2);
    wall_art_level_count=store.levels.size();wall_art_levels=store.levels.data();
    size_t faces=0;for(const auto& f:store.faces) faces+=f.size();
    std::fprintf(stderr,"[TTK walls] %zu repaired tiles, %zu faces on %zu levels\n",store.tiles.size(),faces,store.levels.size());
}
}
