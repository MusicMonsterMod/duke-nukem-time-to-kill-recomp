#pragma once
// D08A60: the Glass HUD box, the frame of the mission strip, its item card and
// the gadget switcher's selection, and (D19Z13) of the picture on the save,
// load and level pages in the menu lettering's orange (game_menu.cpp, its own texel size). It is built the way the game builds its own
// HUD boxes (the 46x16 record 0x800c44a4): one lit metal rim whose gleam wanders
// along it, a dark liner inside it and shared dividers between the cells. The
// pixels are original: the light is the formula below, on the project's ramps.
//
// Everything is painted in texels, one texel being 2x2 overlay pixels, the grid
// of the 16x16 icons. `put(x,y,argb)` replaces one texel.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
namespace ttk::hud_frame {
constexpr int rim=2;                // rim weight in texels (the user's choice)
constexpr int cell=20;              // a slot's clear inside: the icon and 2 around it
constexpr int box=cell+1+2*rim;     // one framed cell, liner and both rims
constexpr int pitch=cell+1+rim;     // slot to slot: neighbors share a divider
constexpr int strip_h=3*rim+31;     // cells, divider, label line
constexpr int card_w=296,card_h=box;
constexpr int gadget_w=27,gadget_h=31;
constexpr uint32_t ink=0xff080808u,glass=0x9e0c0e14u;   // the strip's 62% backing

enum class Metal {gray,steel,orange,menu};
inline constexpr uint32_t gray_ramp[]={0x080808,0x101010,0x181818,0x212121,0x292929,0x393939,0x424242,
    0x525252,0x636363,0x737373,0x848484,0x949494,0xa5a5a5,0xb5b5b5};
inline constexpr uint32_t steel_ramp[]={0x0c0c18,0x14182c,0x202840,0x405080,0x5c70a0,0x7088b4,0x84a4cc,
    0x94b0d8,0xa4c4e4,0xb4d4f4,0xbcdcfc};   // Console steel
inline constexpr uint32_t orange_ramp[]={0x341c00,0x442800,0x583000,0x6c3800,0x804000,0x904800,0xa45000,
    0xb45404,0xcc6818,0xd47430,0xd88444};   // the old tile0020 colors
inline constexpr uint32_t menu_ramp[]={0x2e1b00,0x472b00,0x633a00,0x7b4a00,0x8c5800,0x9d6300,0xc67b00,
    0xdd8900,0xec9305,0xff9d00,0xffae19};   // the menu font's own orange
inline uint32_t shade(Metal metal,double light) {
    const uint32_t* ramp=metal==Metal::gray?gray_ramp:metal==Metal::steel?steel_ramp:metal==Metal::menu?menu_ramp:orange_ramp;
    const int last=int(metal==Metal::gray?std::size(gray_ramp):std::size(steel_ramp))-1;
    return 0xff000000u|ramp[std::clamp(int(std::floor(light*last+.5)),0,last)];
}
inline double fade(double a,double b,double t) {return a+(b-a)*std::clamp(t,0.,1.);}
inline double glint(double u,double center,double width) {const double d=(u-center)/width;return std::exp(-d*d);}
// Bright from the top left, a gleam on the top edge, a second one low on the
// bottom edge, dying away at the lower corners. u and v run 0..1 along an edge.
inline double light_top(double u) {return fade(.8,.3,(u-.3)/.6)+.22*glint(u,.2,.1);}
inline double light_left(double v) {return fade(.86,.05,(v-.25)/.6);}
inline double light_right(double v) {return fade(.32,.05,(v-.6)/.35)+.22*glint(v,.45,.18);}
inline double light_bottom(double u) {return .08+.52*glint(u,.66,.1);}

template<class Put> void rect(Put& put,int x,int y,int w,int h,uint32_t c) {
    for(int j=0;j<h;++j)for(int i=0;i<w;++i)put(x+i,y+j,c);
}
template<class Put> void metal_rim(Put& put,int x,int y,int w,int h,Metal metal) {
    for(int j=0;j<h;++j)for(int i=0;i<w;++i) {
        const int d=std::min({i,j,w-1-i,h-1-j});
        if(d>=rim)continue;
        // Steps of two texels along the edge, so the gleam reads as painted.
        const double u=double(i&~1)/(w-1),v=double(j&~1)/(h-1);
        double light=j==d?light_top(u):i==d?light_left(v):i==w-1-d?light_right(v):light_bottom(u);
        if(metal!=Metal::gray)light=.24+.8*light;   // a selected cell stays lit all the way round
        put(x+i,y+j,shade(metal,light-d*.13));
    }
}
// The strip: `slots` cells (an empty panel passes 0 and shows one) centered in
// `width` texels, over a label line. `selected` is framed in steel, -1 for none.
inline int strip_width(int slots) {return std::max(slots,1)*pitch+rim;}
inline int strip_cell(int slots,int width,int slot) {return (width-strip_width(slots))/2+rim+1+slot*pitch;}
template<class Put> void strip(Put& put,int slots,int width,int selected) {
    const int n=std::max(slots,1),x0=(width-strip_width(slots))/2,floor_y=rim+cell+1;
    rect(put,rim,rim,width-2*rim,strip_h-2*rim,glass);
    metal_rim(put,0,0,width,strip_h,Metal::gray);
    for(int s=0;s<=n;++s) {
        const int x=x0+s*pitch;
        if(x<rim || x+rim>width-rim)continue;   // the panel's own rim
        for(int j=0;j<cell+1;++j) {
            for(int b=0;b<rim;++b)put(x+b,rim+j,shade(Metal::gray,fade(.72,.12,double(j)/(cell+1))-b*.13));
            put(x+rim,rim+j,ink);
        }
    }
    for(int i=rim;i<width-rim;++i) {
        for(int b=0;b<rim;++b)
            put(i,floor_y+b,shade(Metal::gray,fade(.6,.24,double(i&~1)/width)+.2*glint(double(i)/width,.3,.1)-b*.13));
        put(i,rim,ink);put(i,floor_y+rim,ink);
    }
    for(int j=rim;j<strip_h-rim;++j)put(rim,j,0xff181818u);
    if(selected>=0)metal_rim(put,strip_cell(slots,width,selected)-1-rim,0,box,box,Metal::steel);
}
// The item card: the item's steel cell, then one open pane (no status divider).
template<class Put> void card(Put& put) {
    rect(put,rim,rim,card_w-2*rim,card_h-2*rim,glass);
    metal_rim(put,0,0,card_w,card_h,Metal::gray);
    for(int i=rim;i<card_w-rim;++i)put(i,rim,ink);
    metal_rim(put,0,0,box,card_h,Metal::steel);
    for(int j=rim;j<card_h-rim;++j){put(rim,j,ink);put(box,j,ink);}
}
// A bare frame around a picture: the rim and a dark line inside it.
template<class Put> void open_box(Put& put,int w,int h,Metal metal) {
    metal_rim(put,0,0,w,h,metal);
    for(int i=rim;i<w-rim;++i){put(i,rim,ink);put(i,h-1-rim,ink);}
    for(int j=rim;j<h-rim;++j){put(rim,j,ink);put(w-1-rim,j,ink);}
}
// The gadget switcher's selection: the same box around an icon and its percent.
template<class Put> void gadget(Put& put) {
    rect(put,rim,rim,gadget_w-2*rim,gadget_h-2*rim,glass);
    metal_rim(put,0,0,gadget_w,gadget_h,Metal::orange);
    for(int i=rim;i<gadget_w-rim;++i)put(i,rim,ink);
    for(int j=rim;j<gadget_h-rim;++j)put(rim,j,ink);
}
}
