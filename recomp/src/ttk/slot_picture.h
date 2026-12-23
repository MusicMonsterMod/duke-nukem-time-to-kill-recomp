#pragma once
// D19Z13: a save's preview picture in its true proportions.
//
// From D17AR3 (2026-10-30) a preview taken while redraws were shown was cut
// from the presented image by its height (4/3 of 960 lines: 1280 columns) while
// the game's 4:3 picture is 2048 columns wide (512 by 240 pixels, at 4x). It
// kept the middle 5/8 of the width and drew it across the whole picture: all
// 1.6 times too wide. New previews are cut right and carry a mark.
//
// An unmarked one tells its source by its colors: the other path reads the
// game's own 15-bit picture, whose channels only take 32 values, and was always
// right. Of the rest the lost sides cannot come back, so the picture keeps its
// width and the lower 5/8 of its height (Duke, the weapon and the floor are
// there), which is 4:3 again. Files are never rewritten.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace ttk::slot_picture {
// True when every channel is a 5-bit value widened to 8 bits.
inline bool native_colors(const uint32_t* argb,size_t count) {
    for(size_t i=0;i<count;++i) for(int s=0;s<24;s+=8) {
        const unsigned v=argb[i]>>s&255,five=v>>3;
        if(v!=(five<<3) && v!=(five<<3|five>>2)) return false;
    }
    return true;
}
// The lower 5/8 across the whole height, linear between rows.
inline void unstretch(uint32_t* argb,int w,int h) {
    const std::vector<uint32_t> from(argb,argb+size_t(w)*h);
    const double keep=h*5/8.0,first=h-keep;
    for(int y=0;y<h;++y) {
        const double at=std::clamp(first+(y+.5)*keep/h-.5,0.0,double(h-1));
        const int a=int(at),b=std::min(a+1,h-1);const double t=at-a;
        for(int x=0;x<w;++x) {
            uint32_t c=0xff000000u;
            for(int s=0;s<24;s+=8) {
                const double p=from[size_t(a)*w+x]>>s&255,q=from[size_t(b)*w+x]>>s&255;
                c|=uint32_t(p+(q-p)*t+.5)<<s;
            }
            argb[size_t(y)*w+x]=c;
        }
    }
}
inline void correct(uint32_t* argb,int w,int h,bool marked) {
    if(!marked && !native_colors(argb,size_t(w)*h)) unstretch(argb,w,h);
}
}
