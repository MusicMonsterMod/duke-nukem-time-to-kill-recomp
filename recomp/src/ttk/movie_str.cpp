// D18F: STR demultiplexing (movie_str.h, note 657).
#include "movie_str.h"
#include <cstring>

namespace ttk::media {
namespace {
uint16_t le16(const uint8_t* p) {return (uint16_t)(p[0]|p[1]<<8);}
uint32_t le32(const uint8_t* p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
}

StrSector str_classify(const uint8_t* raw,StrAudioInfo* audio) {
    if(!raw || raw[15]!=2) return StrSector::Other;                    // Mode 2 only
    const uint8_t* sub=raw+16;
    if(std::memcmp(sub,sub+4,4)) return StrSector::Corrupt;             // the subheader is stored twice
    if((sub[2]&0x64)==0x64) {                                           // Form 2, real time, audio
        if(audio) *audio={sub[0],sub[1],sub[3]};
        return StrSector::Audio;
    }
    if(sub[2]&0x20) return StrSector::Other;                            // other Form 2 data
    const uint8_t* d=raw+24;
    if(le16(d)!=0x0160 || le16(d+2)!=0x8001) return StrSector::Other;
    return StrSector::Video;
}

bool StrDemux::feed(const uint8_t* raw,int rel,StrFrame& out) {
    if(str_classify(raw)!=StrSector::Video) return false;
    const uint8_t* d=raw+24;
    const uint32_t chunk=le16(d+4),chunks=le16(d+6),number=le32(d+8),size=le32(d+12);
    const int w=le16(d+16),h=le16(d+18);
    if(!chunks || chunk>=chunks || chunks>32 || size>chunks*2016u || !size) return false;
    if(chunk==0 || number!=frame_.number || chunks!=expect_ || size!=size_) {
        if(chunk!=0) {reset(); return false;}                           // joined mid-frame: wait for the next
        frame_=StrFrame{}; frame_.number=number; frame_.width=w; frame_.height=h;
        frame_.first_sector=rel; frame_.data.assign(size,0);
        have_=0; expect_=chunks; size_=size;
    }
    const uint32_t at=chunk*2016u, n=at<size ? (size-at<2016u ? size-at : 2016u) : 0u;
    if(n) std::memcpy(frame_.data.data()+at,d+32,n);
    have_|=1u<<chunk;
    frame_.last_sector=rel;
    if(have_!=(expect_>=32 ? 0xffffffffu : (1u<<expect_)-1u)) return false;
    out=std::move(frame_);
    reset();
    return true;
}

}  // namespace ttk::media
