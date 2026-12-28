// D24J: loads ttk-palettes.pack (disc_palettes.h). Developer:
// DNTTK_PALETTES_PACK names another file (a missing one: the original looks).
#include "disc_palettes.h"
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

namespace ttk {
namespace {
void load() {
    std::string path;
    if(const char* p=std::getenv("DNTTK_PALETTES_PACK")) path=p;
    else if(auto base=ttk_base_path()) {
        path=std::string(base)+"ttk-palettes.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    } else return;
    // magic, version 1, palette count 4, then 16 words each (little endian):
    // the pad's disc, its frame A and B, the ridge.
    unsigned char b[16+4*32+1];
    std::ifstream file(path,std::ios::binary);
    if(file) file.read(reinterpret_cast<char*>(b),sizeof b);
    static const unsigned char head[16]={'T','T','K','P','A','L','S','1',1,0,0,0,4,0,0,0};
    if(!file.is_open() || file.gcount()!=sizeof b-1 || std::memcmp(b,head,16)) {
        std::fprintf(stderr,"[TTK palettes] no usable %s: teleporter pads and the ridge keep the original look\n",path.c_str());
        return;
    }
    uint16_t* const to[4]={disc_palettes.pad_disc,disc_palettes.pad_frame[0],disc_palettes.pad_frame[1],disc_palettes.ridge};
    for(int p=0;p<4;++p) for(int i=0;i<16;++i) {
        const unsigned char* w=b+16+32*p+2*i;
        to[p][i]=uint16_t(w[0]|w[1]<<8);
    }
    disc_palettes_loaded.store(true,std::memory_order_release);
}
}
bool disc_palettes_load() {
    static std::once_flag once;
    std::call_once(once,load);
    return disc_palettes_ready();
}
}
