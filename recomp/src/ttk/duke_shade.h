// D41AF: the light Duke stands in, from the level around him
// (documentation/687-d41af-duke-shade.md).
//
// The original lights Duke with one byte of the collision cell under him
// (entry byte 5), however far below him that floor is, and each 1024-unit
// cell has a single value. On a ladder in a lit shaft over a black cellar
// floor he was drawn pure black, and at a cell's edge his light jumped.
//
// Here the floor's light is blended between the four cells around him (their
// own value at each cell's center, as the original), leaving out cells behind
// a wall. A floor far below his feet counts less and less, and the painted
// light of the walls around him takes its place. Units: 128 = as painted.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include "collision_view.h"

namespace ttk::duke_shade {
constexpr double feet_below=512;          // Duke's origin above his feet
constexpr double near_floor=384;          // a floor this far under the feet counts in full (a jump),
constexpr double far_floor=1536;          // and this far not at all
constexpr double paint_reach=700;         // softening of the wall paint's distance weight
constexpr double ease=0.2;                // per game tick (about 150 ms)

inline double smooth(double a,double b,double x) {
    const double t=std::clamp((x-a)/(b-a),0.0,1.0);return t*t*(3-2*t);
}

struct FloorLight { double light=0,trust=0; };   // trust 0..1: how much the floors count

// p: Duke's origin (y grows down).
template<class Mem> FloorLight floors(const colview::Collision<Mem>& c,const int32_t p[3]) {
    using colview::cell;
    const double gx=double(p[0]-c.lo[0])/cell-0.5,gz=double(p[2]-c.lo[2])/cell-0.5;
    const int ix=(int)std::floor(gx),iz=(int)std::floor(gz);
    const double fx=gx-ix,fz=gz-iz;
    const int ox=(p[0]-c.lo[0])>>10,oz=(p[2]-c.lo[2])>>10;   // his own cell
    double sum=0,part=0,all=0;
    for(int k=0;k<4;++k) {
        const int cx=ix+(k&1),cz=iz+(k>>1);
        const double w=((k&1)?fx:1-fx)*((k>>1)?fz:1-fz);
        if(w<=0) continue;
        const bool own=cx==ox && cz==oz;
        const int32_t mx=c.lo[0]+cx*cell+cell/2,mz=c.lo[2]+cz*cell+cell/2;
        colview::Layer l[16];
        const int n=own?c.layers(p[0],p[2],l,16):c.layers(mx,mz,l,16);
        int at=0;while(at<n && l[at].ceiling>p[1]) ++at;
        if(at==n || l[at].floor<p[1]-256) continue;   // no space there, or a floor above his chest
        if(!own) {
            // From his cell's center, so that a neighbor is in or out for
            // the whole cell; a split cell can have no space there.
            const double to[3]={double(mx),double(p[1]),double(mz)};
            const double mid[3]={double(c.lo[0]+ox*cell+cell/2),double(p[1]),double(c.lo[2]+oz*cell+cell/2)};
            const double here[3]={double(p[0]),double(p[1]),double(p[2])};
            double t;int r=c.ray(mid,to,t);
            if(r==2) r=c.ray(here,to,t);
            if(r) continue;
        }
        const double trust=1-smooth(near_floor,far_floor,l[at].floor-(p[1]+feet_below));
        sum+=w*trust*c.m.u8(l[at].entry+5);part+=w*trust;all+=w;
    }
    return {part>0?sum/part:0,all>0?part/all:0};
}

// The painted light around him: vertices weighted by nearness.
struct Paint {
    double sum=0,weight=0;
    void add(const int32_t p[3],const int32_t v[3],uint32_t rgb) {
        double d=paint_reach*paint_reach;
        for(int k=0;k<3;++k) {const double e=double(v[k])-p[k];d+=e*e;}
        const double w=1/(d*d);
        sum+=w*std::max({rgb&0xff,(rgb>>8)&0xff,(rgb>>16)&0xff});weight+=w;
    }
};

// No floor and no paint to go by: the original's byte.
inline double target(const FloorLight& f,const Paint& paint,double native) {
    if(paint.weight<=0) return f.trust>0?f.light:native;
    return f.light*f.trust+paint.sum/paint.weight*(1-f.trust);
}

// A ladder's light by height. The original gives the whole ladder the light of
// the one floor it stands on; its top takes the floor it leads up to, and that
// light is gone ladder_fade units down (a dark cellar stays dark).
constexpr double ladder_fade=768;
// The light of the floors around a ladder's top (x, z its center, top its
// highest point); false when it leads to no floor.
template<class Mem> bool ladder_top_light(const colview::Collision<Mem>& c,int32_t x,int32_t z,int32_t top,double& light) {
    double sum=0,trust=0;
    for(const auto& o:{std::pair{300,0},{-300,0},{0,300},{0,-300}}) {
        const int32_t p[3]={x+o.first,top-int32_t(feet_below),z+o.second};
        const FloorLight f=floors(c,p);
        sum+=f.light*f.trust;trust+=f.trust;
    }
    if(trust<0.5) return false;
    light=sum/trust;return true;
}
inline double ladder_light(double foot,double head,double below_top) {
    return foot+(head-foot)*(1-smooth(0,ladder_fade,below_top));
}

// The value over time. The original's own flashes (a power-up, a hit) are
// writes its update does not explain (it halves the way to the cell's byte
// each tick): their excess is kept on top and fades as fast as there.
struct Shown {
    bool valid=false;double base=0,flash=0;int last=0;int32_t at[3]{};
    void reset() {*this=Shown{};}
    int value() const {return (int)std::lround(std::clamp(base+flash,0.0,255.0));}
    // held: the game holds the byte itself (a teleporter's glow): shown as is.
    void tick(const int32_t p[3],double goal,int native,int cell_light,bool held) {
        const int64_t dx=int64_t(p[0])-at[0],dy=int64_t(p[1])-at[1],dz=int64_t(p[2])-at[2];
        const bool cut=!valid || dx*dx+dy*dy+dz*dz>int64_t(3000)*3000;
        if(held) {base=native;flash=0;}
        else {
            base=cut?goal:base+(goal-base)*ease;
            const int expected=(last+cell_light)>>1;
            flash*=0.5;if(flash<0.5) flash=0;
            if(!cut && native!=last && native>expected+8) flash=std::max(flash,double(native-expected));
        }
        valid=true;last=native;for(int k=0;k<3;++k) at[k]=p[k];
    }
};
}
