// D10J: a static prop's box in the world, and what a third-person view asks
// of it (documentation/685-d10j-see-through-walls-research.md).
//
// - occluder_hides_body: does the prop lie between the lens and Duke? The
//   game fades every prop nearer than Duke whose screen rectangle overlaps
//   his, so a hatch under his feet or a door beside him turned nearly
//   invisible. Only a prop that a line from the lens to his body crosses hides
//   him.
// - solid_panel: is the prop a closed cover the lens may not pass (a door, a
//   hatch, a shutter)? Judged from its shape and its texture's see-through
//   texels, never from a list, so later and custom levels work: bars, grates,
//   glass and crates let the lens through.
//
// Header-only and free of host state, so the portable tests run it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "mod_plugins.h"

namespace ttk {
// center and half sizes along three axes; axis[k] is the box's k direction.
struct PropBox {double center[3]{},axis[3][3]{},half[3]{};};

// Object +4 position, +0x1c three angles (4096 a turn), +0x22 scale (4096: 1),
// +0x4c the model's box (three halves low, the radius, three high). The rotation is
// the game's own (0x8002afe4): Ry(angle 0) * Rx(angle 1) * Rz(angle 2).
inline bool prop_box(uint32_t o,PropBox& b) {
    auto half=[&](uint32_t at){return (double)(int16_t)psx_mod_read_half(o+at);};
    constexpr double turn=2*3.14159265358979323846/4096;
    const double y=half(0x1c)*turn,x=half(0x1e)*turn,z=half(0x20)*turn;
    const double sy=std::sin(y),cy=std::cos(y),sx=std::sin(x),cx=std::cos(x),sz=std::sin(z),cz=std::cos(z);
    const double m[3][3]={{cy*cz+sy*sx*sz,-cy*sz+sy*sx*cz,sy*cx},{cx*sz,cx*cz,-sx},{-sy*cz+cy*sx*sz,sy*sz+cy*sx*cz,cy*cx}};
    const double scale=half(0x22)/4096;
    if(!(scale>0)) return false;
    double mid[3];
    for(int k=0;k<3;++k) {
        const double lo=half(0x4c+2*k),hi=half(0x54+2*k);
        if(hi<lo) return false;
        mid[k]=(lo+hi)/2*scale;b.half[k]=(hi-lo)/2*scale;
    }
    for(int r=0;r<3;++r) {
        b.center[r]=(int32_t)psx_mod_read_word(o+4+4*r);
        for(int k=0;k<3;++k) {b.center[r]+=m[r][k]*mid[k];b.axis[k][r]=m[r][k];}
    }
    return true;
}
// Where from->to enters the box, 0..1 (0: from is inside); 2 when it misses.
inline double prop_box_enter(const PropBox& b,const double* from,const double* to,double grow=0) {
    double t0=0,t1=1;
    for(int k=0;k<3;++k) {
        double p=0,d=0;
        for(int i=0;i<3;++i) {p+=(from[i]-b.center[i])*b.axis[k][i];d+=(to[i]-from[i])*b.axis[k][i];}
        const double h=std::max(0.0,b.half[k]+grow);
        if(std::abs(d)<1e-9) {if(std::abs(p)>h) return 2;continue;}
        double a=(-h-p)/d,c=(h-p)/d;if(a>c) std::swap(a,c);
        t0=std::max(t0,a);t1=std::min(t1,c);
        if(t0>t1) return 2;
    }
    return t0;
}
// Lines from the lens to Duke's body: head, chest, hips and feet, at the
// middle and at both shoulders. body: his position (his feet are 505 lower; y
// grows downward). The lowest point stays above the floor he stands on.
inline bool occluder_hides_body(const PropBox& b,const double* lens,const double* body) {
    const double dx=body[0]-lens[0],dz=body[2]-lens[2],flat=std::sqrt(dx*dx+dz*dz);
    const double rx=flat>1?dz/flat:1,rz=flat>1?-dx/flat:0;
    for(double up:{-420.0,-150.0,150.0,440.0}) for(double side:{0.0,-130.0,130.0}) {
        const double to[3]={body[0]+rx*side,body[1]+up,body[2]+rz*side};
        if(prop_box_enter(b,lens,to)<=1) return true;
    }
    return false;
}
// Shape of a cover: thin, and wide enough to close an opening. The thin axis,
// or -1. A flat one (hatch) needs a whole cell, so table tops do not count.
inline int panel_axis(const PropBox& b) {
    int k=0;for(int i=1;i<3;++i) if(b.half[i]<b.half[k]) k=i;
    const double a=b.half[(k+1)%3],c=b.half[(k+2)%3];
    const bool lying=std::abs(b.axis[k][1])>0.7;
    const double least=std::min(a,c);
    return b.half[k]<=160 && least>=(lying?500:320) && b.half[k]*3<=least ? k : -1;
}
// The share of the panel's face that is drawn solid: its mesh (+0x44) sampled
// on a grid across the thin axis. A see-through texel (palette color 0) or a
// blended face does not count. vram: 1024 x 512 halfwords. -1: not readable.
inline double panel_solid_share(uint32_t o,int thin,const uint16_t* vram) {
    auto ram=[](uint32_t a,uint32_t n){return a>=0x80010000u && a<=0x80200000u-n && !(a&3);};
    const uint32_t mesh=psx_mod_read_word(o+0x44);
    if(!ram(mesh,0x18) || !vram || thin<0) return -1;
    const unsigned count=psx_mod_read_byte(mesh+6);
    const uint32_t vp=psx_mod_read_word(mesh+0x10);uint32_t cur=psx_mod_read_word(mesh+0x14);
    if(count<3 || !ram(vp,8*count) || !ram(cur,4)) return -1;
    const int a=thin==0?1:0,b=thin==2?1:2;
    std::vector<double> pa(count),pb(count);
    double lo[2]={1e9,1e9},hi[2]={-1e9,-1e9};
    for(unsigned i=0;i<count;++i) {
        pa[i]=(int16_t)psx_mod_read_half(vp+8*i+2*a);pb[i]=(int16_t)psx_mod_read_half(vp+8*i+2*b);
        lo[0]=std::min(lo[0],pa[i]);hi[0]=std::max(hi[0],pa[i]);lo[1]=std::min(lo[1],pb[i]);hi[1]=std::max(hi[1],pb[i]);
    }
    if(hi[0]-lo[0]<1 || hi[1]-lo[1]<1) return -1;
    constexpr int n=32;
    std::vector<bool> solid(n*n,false);
    auto at=[&](int x,int y){return vram[(size_t)(y&511)*1024+(x&1023)];};
    for(unsigned guard=0;guard<64;++guard) {
        if(!ram(cur,4)) return -1;
        const uint32_t header=psx_mod_read_word(cur);cur+=4;
        const unsigned type=header&0xffff,faces=header>>16;
        if(type==0xff) break;
        if(type<0x20 || type>0x3f || !faces || faces>256) return -1;
        const bool quad=type&8,textured=type&4,gouraud=type&0x10,blended=type&2;
        const unsigned size=8+(gouraud?4:0)+(textured?8:0);
        if(!ram(cur,faces*size)) return -1;
        for(unsigned f=0;f<faces;++f,cur+=size) {
            if(blended) continue;
            const uint32_t word=psx_mod_read_word(cur);
            uint32_t uv[4]{},clut=0,page=0;
            if(textured) {
                const uint32_t t1=psx_mod_read_word(cur+4),t2=psx_mod_read_word(cur+8),t3=psx_mod_read_word(cur+12);
                clut=t1>>16;page=t2>>16;uv[0]=t1&0xffff;uv[1]=t2&0xffff;uv[2]=t3&0xffff;uv[3]=t3>>16;
            }
            for(unsigned half=0;half<(quad?2u:1u);++half) {
                const unsigned c[3]={half?1u:0u,half?3u:1u,2u};
                unsigned v[3];bool ok=true;
                for(int i=0;i<3;++i) {v[i]=(word>>(8*c[i]))&0xff;ok&=v[i]<count;}
                if(!ok) return -1;
                const double x0=pa[v[0]],y0=pb[v[0]],x1=pa[v[1]]-x0,y1=pb[v[1]]-y0,x2=pa[v[2]]-x0,y2=pb[v[2]]-y0,d=x1*y2-x2*y1;
                if(std::abs(d)<1) continue;   // edge on
                for(int j=0;j<n;++j) for(int i=0;i<n;++i) {
                    if(solid[j*n+i]) continue;
                    const double x=lo[0]+(hi[0]-lo[0])*(i+0.5)/n-x0,y=lo[1]+(hi[1]-lo[1])*(j+0.5)/n-y0;
                    const double s=(x*y2-x2*y)/d,t=(x1*y-x*y1)/d;
                    if(s<-1e-6 || t<-1e-6 || s+t>1+1e-6) continue;
                    bool opaque=true;
                    if(textured) {
                        auto mix=[&](int shift){auto e=[&](int q){return (double)((uv[c[q]]>>shift)&0xff);};return (int)(e(0)+(e(1)-e(0))*s+(e(2)-e(0))*t);};
                        const int u=mix(0),w=mix(8),px=(page&0xf)*64,py=((page>>4)&1)*256,depth=(page>>7)&3,cx=(clut&0x3f)*16,cy=(clut>>6)&0x1ff;
                        const uint16_t texel=depth==0?at(cx+((at(px+u/4,py+w)>>(4*(u&3)))&0xf),cy):depth==1?at(cx+((at(px+u/2,py+w)>>(8*(u&1)))&0xff),cy):at(px+u,py+w);
                        opaque=texel!=0;
                    }
                    if(opaque) solid[j*n+i]=true;
                }
            }
        }
    }
    return (double)std::count(solid.begin(),solid.end(),true)/(n*n);
}
// Arched and paneled doors leave a corner open; bars and grates leave much more.
constexpr double panel_solid_least=0.85;
}
