// D19Z13: slot_picture.h (previews in their true proportions) and hud_frame.h's
// open_box, on synthetic pixels.
#include <cassert>
#include <cstdio>
#include <vector>
#include "slot_picture.h"
#include "hud_frame.h"
constexpr int W=128,H=96;
int main() {
    using namespace ttk;
    // A disc drawn 1.6 times too wide, as the old cut stored it, low in the picture.
    auto disc=[](double wide) {
        std::vector<uint32_t> p(W*H,0xff112233u);
        for(int y=0;y<H;++y)for(int x=0;x<W;++x) {const double dx=(x+.5-64)/wide,dy=y+.5-66;if(dx*dx+dy*dy<20*20)p[y*W+x]=0xffd1c3b7u;}
        return p;
    };
    auto extent=[](const std::vector<uint32_t>& p,int& w,int& h) {
        int x0=W,x1=-1,y0=H,y1=-1;
        for(int y=0;y<H;++y)for(int x=0;x<W;++x)if((p[y*W+x]>>16&255)>0x70){x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);}
        w=x1-x0+1;h=y1-y0+1;
    };
    int w,h;
    auto p=disc(1.6);extent(p,w,h);assert(w>h*3/2);
    slot_picture::correct(p.data(),W,H,false);extent(p,w,h);
    assert(std::abs(w-h)<=2 && w>=62);
    for(uint32_t c:p)assert(c>>24==255);
    // A marked picture, and one of the game's own 15-bit colors, stay as they are.
    auto good=disc(1);const auto before=good;
    slot_picture::correct(good.data(),W,H,true);assert(good==before);
    for(auto& c:good){uint32_t v=0xff000000u;for(int s=0;s<24;s+=8){const uint32_t f=(c>>s&255)>>3;v|=(f<<3|f>>2)<<s;}c=v;}
    assert(slot_picture::native_colors(good.data(),good.size()));
    const auto native=good;slot_picture::correct(good.data(),W,H,false);assert(good==native);
    assert(!slot_picture::native_colors(before.data(),before.size()));
    // The page frame: a closed rim in the menu's orange, a dark line inside, open within.
    constexpr int fw=40,fh=30;std::vector<uint32_t> f(fw*fh,0);
    auto put=[&](int x,int y,uint32_t c){assert(x>=0&&y>=0&&x<fw&&y<fh);f[y*fw+x]=c;};
    hud_frame::open_box(put,fw,fh,hud_frame::Metal::menu);
    for(int y=0;y<fh;++y)for(int x=0;x<fw;++x) {
        const int d=std::min({x,y,fw-1-x,fh-1-y});const uint32_t c=f[y*fw+x];
        if(d<hud_frame::rim){assert(c>>24==255 && (c>>16&255)>(c>>8&255) && (c>>8&255)>=(c&255));}
        else if(d==hud_frame::rim)assert(c==hud_frame::ink);
        else assert(c==0);
    }
    std::puts("slot picture and page frame: PASS");
}
