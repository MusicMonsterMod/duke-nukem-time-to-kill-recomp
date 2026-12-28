// D45B, D24J: loads ttk-court.pack (hog_forecourt.h). Developer:
// DNTTK_COURT_PACK names another file (a missing one: the original end).
#include "hog_forecourt.h"
#include "base_path.h"
#if defined(PSX_SDL3)
#include <SDL3/SDL.h>
#else
#include <SDL.h>
#endif
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

namespace ttk {
namespace {
constexpr size_t head_size=20,face_size=34;
ForecourtCourt load() {
    ForecourtCourt court;
    std::string path;
    if(const char* p=std::getenv("DNTTK_COURT_PACK")) path=p;
    else if(auto base=ttk_base_path()) {
        path=std::string(base)+"ttk-court.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    } else return court;
    // The layout: tools/local/build_ttk_court.py. All little endian.
    std::ifstream file(path,std::ios::binary);
    const std::string data{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
    const auto* b=reinterpret_cast<const uint8_t*>(data.data());
    const auto word=[&](size_t at){return uint32_t(b[at])|uint32_t(b[at+1])<<8|uint32_t(b[at+2])<<16|uint32_t(b[at+3])<<24;};
    const bool head=data.size()>head_size && !std::memcmp(b,"TTKCORT1",8) && word(8)==1;
    const uint32_t pieces=head?word(12):0,faces=head?word(16):0;
    bool good=pieces && pieces<=64 && faces && faces<=4096 && data.size()==head_size+face_size*faces;
    if(good) court.faces.reserve(faces);
    for(uint32_t k=0;good && k<faces;++k) {
        const uint8_t* f=b+head_size+face_size*k;
        ForecourtFace face{f[0],f[1],{},{},{},int16_t(f[14]|f[15]<<8),uint16_t(f[16]|f[17]<<8),{}};
        for(int j=0;j<4;++j) {
            face.x[j]=int8_t(f[2+j]);face.y[j]=f[6+j];face.z[j]=int8_t(f[10+j]);
            face.rgb[j]=word(size_t(f-b)+18+4*j);
        }
        good=face.piece<pieces && (face.n==3 || face.n==4) && face.tex>=0;
        court.faces.push_back(face);
    }
    if(!good) {
        std::fprintf(stderr,"[TTK sky] no usable %s: HOG HEAVEN keeps its original end\n",path.c_str());
        return {};
    }
    court.pieces=pieces;
    return court;
}
}
const ForecourtCourt& forecourt_court() {
    static const ForecourtCourt court=load();   // once, by whichever thread asks first; read-only afterward
    return court;
}
}
