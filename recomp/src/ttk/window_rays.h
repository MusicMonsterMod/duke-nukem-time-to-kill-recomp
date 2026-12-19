// D57X: stained-glass window rays fitted to their glass (prop_lights.cpp
// draws them, club_lights.inc lights the floor where they land). See
// documentation/660-d57x-nave-light.md.
//
// HOLY TERROR's nave (level 8, room 43) has three purple light rays and its
// altar chamber (room 44) a fourth, each a hand-built additive wedge (prop
// type 476, model 875: 18 vertices, 14 quads and 2 triangles; room 44's a
// 24-vertex build of it) hanging from the top edge of a stained-glass window (prop
// type 363, model 741: a 1024-wide strip leaning out of the clerestory) down
// to the floor across the nave. Only the wedge's top edge touches the glass:
// its back is a vertical face down the pillar line, so from most places the
// light seems to come out of the stone under the window.
//
// The fit, from the level's own data: the ray's direction is the wedge's own
// (from its top edge to the far edge of its foot); its glass is the window
// whose top edge meets the wedge's top edge. The shaft is the pane pushed
// along that direction to the floor under each corner. Both models are found
// by their data, so every copy in any level takes part. Game thread and draw
// threads read guest RAM only; nothing is written.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "mod_plugins.h"

namespace ttk {
// The ray, in two builds: the nave's (18 vertices, list header 0x000e002c, 14
// textured quads; vertex 0 (-511, 3576, -3835), vertex 4 (-512, -3576, 3829)
// its top edge) and the altar chamber's (room 44: 24 vertices, 0x0012002c, a
// longer stepped top; vertex 0 (-511, 3578, -4854), vertex 7 (-512, -3578,
// 2806) its top edge). Both hang from a window's top edge to the floor.
inline unsigned window_ray_vertices(uint32_t mesh) {
    if(mesh<0x80010000u || mesh>0x801ffff0u || (mesh&3)) return 0;
    const unsigned n=psx_mod_read_byte(mesh+6);
    if(n!=18 && n!=24) return 0;
    const uint32_t vp=psx_mod_read_word(mesh+0x10),list=psx_mod_read_word(mesh+0x14);
    if(vp<0x80010000u || vp>0x801fff00u || (vp&3) || list<0x80010000u || list>0x801fff00u || (list&3)) return 0;
    if(n==18) return psx_mod_read_word(list)==0x000e002cu && psx_mod_read_word(vp)==0x0df8fe01u && psx_mod_read_half(vp+4)==0xf105u &&
                     psx_mod_read_word(vp+8*4)==0xf208fe00u && psx_mod_read_half(vp+8*4+4)==0x0ef5u ? 18u : 0u;
    return psx_mod_read_word(list)==0x0012002cu && psx_mod_read_word(vp)==0x0dfafe01u && psx_mod_read_half(vp+4)==0xed0au &&
           psx_mod_read_word(vp+8*7)==0xf206fe00u && psx_mod_read_half(vp+8*7+4)==0x0af6u ? 24u : 0u;
}
inline bool window_ray_mesh(uint32_t mesh) {return window_ray_vertices(mesh)!=0;}
// The stained-glass window: 6 vertices, list header 0x0002002c, first vertex
// (512, 1664, -1023), the last (-512, -1664, 1023): a pane 1024 wide, its
// bottom edge at model y 1664, z -1023 and its top at y -1664, z 1023.
inline bool stained_window_mesh(uint32_t mesh) {
    if(mesh<0x80010000u || mesh>0x801ffff0u || (mesh&3) || psx_mod_read_byte(mesh+6)!=6) return false;
    const uint32_t vp=psx_mod_read_word(mesh+0x10),list=psx_mod_read_word(mesh+0x14);
    if(vp<0x80010000u || vp>0x801fff00u || (vp&3) || list<0x80010000u || list>0x801fff00u || (list&3)) return false;
    return psx_mod_read_word(list)==0x0002002cu && psx_mod_read_word(vp)==0x06800200u && psx_mod_read_half(vp+4)==0xfc01u &&
           psx_mod_read_word(vp+8*5)==0xf980fe00u && psx_mod_read_half(vp+8*5+4)==0x03ffu;
}
// Model space to world, as the game turns props (yaw +0x1c, 4096 a turn).
inline void window_ray_place(double out[3],const double p[3],double yaw,const double m[3]) {
    const double ca=std::cos(yaw),sa=std::sin(yaw);
    out[0]=p[0]+m[0]*ca+m[2]*sa;out[1]=p[1]+m[1];out[2]=p[2]-m[0]*sa+m[2]*ca;
}
// And back.
inline void window_ray_unplace(double out[3],const double p[3],double yaw,const double w[3]) {
    const double ca=std::cos(yaw),sa=std::sin(yaw),dx=w[0]-p[0],dz=w[2]-p[2];
    out[0]=dx*ca-dz*sa;out[1]=w[1]-p[1];out[2]=dx*sa+dz*ca;
}
// The height (y, down positive) of the nearest flat face of the room at or
// under y0 at (x, z); false when there is none. (D57B's floor_below.)
inline bool room_floor_below(uint32_t room,double x,double z,double y0,double& out) {
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(room>=rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return false;
    const uint32_t a=table+88*room;
    const double org[3]={(double)(int32_t)psx_mod_read_word(a),(double)(int32_t)psx_mod_read_word(a+4),(double)(int32_t)psx_mod_read_word(a+8)};
    const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
    if(!n || list<0x80010000u || list>0x80200000u-n*4 || (list&3)) return false;
    bool found=false;
    for(unsigned i=0;i<n;++i) {
        const uint32_t piece=psx_mod_read_word(list+4*i);
        if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
        const unsigned count=psx_mod_read_half(piece+0x14);
        if(!count || count>2048 || piece+0x1c+8*count>0x80200000u) continue;
        uint32_t cursor=piece+psx_mod_read_word(piece+0x18);
        if(cursor<0x80010000u || cursor>0x801ffff0u) continue;
        for(unsigned guard=0;guard<=256;++guard) {
            const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
            const uint32_t type=header&0xffff,m=header>>16;
            if(type==0xff || (type!=0x60 && type!=0x61) || !m || m>4096 || cursor+m*8>0x80200000u) break;
            for(uint32_t k=0;k<m;++k,cursor+=8) {
                const uint32_t word=psx_mod_read_word(cursor);const unsigned nc=type==0x60?3u:4u;
                double c[4][3];bool ok=true,flat=true;
                for(unsigned j=0;j<nc && ok;++j) {
                    const unsigned idx=(word>>(8*j))&0xff;
                    if(idx>=count) {ok=false;break;}
                    const uint32_t w0=psx_mod_read_word(piece+0x1c+8*idx);
                    c[j][0]=org[0]+(int16_t)(((w0&0xff)<<10)&0xffff);c[j][1]=org[1]+(int16_t)((((w0>>8)&0xff)<<7)&0xffff);c[j][2]=org[2]+(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
                    if(j) flat&=c[j][1]==c[0][1];
                }
                if(!ok || !flat || c[0][1]<y0-16 || (found && c[0][1]>=out)) continue;
                // Inside the face (xz)? A GT4 is the triangles 0 1 2 and 1 3 2.
                auto inside=[&](int p,int q,int r) {
                    const double d1=(x-c[q][0])*(c[p][2]-c[q][2])-(c[p][0]-c[q][0])*(z-c[q][2]);
                    const double d2=(x-c[r][0])*(c[q][2]-c[r][2])-(c[q][0]-c[r][0])*(z-c[r][2]);
                    const double d3=(x-c[p][0])*(c[r][2]-c[p][2])-(c[r][0]-c[p][0])*(z-c[p][2]);
                    return !((d1<0 || d2<0 || d3<0) && (d1>0 || d2>0 || d3>0));
                };
                if(inside(0,1,2) || (nc==4 && inside(1,3,2))) {out=c[0][1];found=true;}
            }
        }
    }
    return found;
}
// One ray's fit, in world space: the pane's corners (0, 1 the top edge, 2, 3
// the bottom edge; 0 and 2 on one side), the unit direction of the light,
// each corner's length along it to the floor, the window prop, and the
// middle of the lit floor.
struct WindowRayFit {double glass[4][3],dir[3],len[4],pool[3];uint32_t window;};
// The fit of the ray prop o in room; false when its window is not found.
inline bool window_ray_fit(uint32_t o,uint32_t room,WindowRayFit& f) {
    const uint32_t mesh=psx_mod_read_word(o+0x44);
    const unsigned nv=window_ray_vertices(mesh);
    if(!nv) return false;
    const uint32_t vp=psx_mod_read_word(mesh+0x10);
    double p[3];for(int k=0;k<3;++k) p[k]=(int32_t)psx_mod_read_word(o+4+4*k);
    const double yaw=(int16_t)psx_mod_read_half(o+0x1c)*(2*3.14159265358979/4096);
    // The wedge's top edge (the vertices at its least y) and the far edge of
    // its foot (of the vertices at its greatest y, those farthest from the top).
    double v[24][3];double lo=1e9,hi=-1e9;
    for(unsigned i=0;i<nv;++i) {for(int k=0;k<3;++k) v[i][k]=(int16_t)psx_mod_read_half(vp+8*i+2*k);lo=std::min(lo,v[i][1]);hi=std::max(hi,v[i][1]);}
    double top[3]={0,0,0},foot[3]={0,0,0};int nt=0;
    for(unsigned i=0;i<nv;++i) if(const double* c=v[i];c[1]<=lo+32) {for(int k=0;k<3;++k) top[k]+=c[k];++nt;}
    if(!nt) return false;
    for(double& c:top) c/=nt;
    double far=-1;
    for(unsigned i=0;i<nv;++i) if(const double* c=v[i];c[1]>=hi-64) far=std::max(far,std::hypot(c[0]-top[0],c[2]-top[2]));
    int nf=0;
    for(unsigned i=0;i<nv;++i) if(const double* c=v[i];c[1]>=hi-64 && std::hypot(c[0]-top[0],c[2]-top[2])>=far-64) {for(int k=0;k<3;++k) foot[k]+=c[k];++nf;}
    if(!nf) return false;
    for(double& c:foot) c/=nf;
    double wt[3],wf[3];window_ray_place(wt,p,yaw,top);window_ray_place(wf,p,yaw,foot);
    double d[3]={wf[0]-wt[0],wf[1]-wt[1],wf[2]-wt[2]};
    const double dl=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
    if(dl<256 || d[1]<=0) return false;
    for(double& c:d) c/=dl;
    // The window whose top edge meets the wedge's (within 600 units).
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return false;
    double best=600;bool found=false;
    for(uint32_t r=0;r<rooms;++r) for(uint32_t head_at:{0x48u,0x4cu}) {
        uint32_t node=psx_mod_read_word(table+88*r+head_at);
        for(unsigned guard=0;node && guard<1024;++guard) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3)) break;
            const uint32_t w=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(w<0x80010000u || w>0x801fff00u || (w&3) || psx_mod_read_byte(w+0x14)!=1) continue;
            const uint32_t wm=psx_mod_read_word(w+0x44);
            if(!stained_window_mesh(wm)) continue;
            double q[3];for(int k=0;k<3;++k) q[k]=(int32_t)psx_mod_read_word(w+4+4*k);
            const double wyaw=(int16_t)psx_mod_read_half(w+0x1c)*(2*3.14159265358979/4096);
            const uint32_t wv=psx_mod_read_word(wm+0x10);
            // Its corners: vertices 5, 4 (top edge), 1, 0 (bottom edge).
            double c[4][3];const unsigned at[4]={5,4,1,0};
            for(int i=0;i<4;++i) {
                double m[3];for(int k=0;k<3;++k) m[k]=(int16_t)psx_mod_read_half(wv+8*at[i]+2*k);
                window_ray_place(c[i],q,wyaw,m);
            }
            const double tc[3]={(c[0][0]+c[1][0])/2,(c[0][1]+c[1][1])/2,(c[0][2]+c[1][2])/2};
            const double gap=std::sqrt((tc[0]-wt[0])*(tc[0]-wt[0])+(tc[1]-wt[1])*(tc[1]-wt[1])+(tc[2]-wt[2])*(tc[2]-wt[2]));
            if(gap>=best) continue;
            best=gap;found=true;f.window=w;
            // Corner 0 and 2 on one side (the top's vertex 5 and the bottom's 1 share model x -512).
            for(int i=0;i<4;++i) for(int k=0;k<3;++k) f.glass[i][k]=c[i][k];
        }
    }
    if(!found) return false;
    for(int k=0;k<3;++k) f.dir[k]=d[k];
    // Each corner to the floor under where it lands (first guess: the wedge's foot).
    const double guess=p[1]+hi;
    double pool[3]={0,0,0};
    for(int i=0;i<4;++i) {
        double t=(guess-f.glass[i][1])/d[1];
        double fl;
        if(room_floor_below(room,f.glass[i][0]+d[0]*t,f.glass[i][2]+d[2]*t,guess-768,fl)) t=(fl-f.glass[i][1])/d[1];
        f.len[i]=std::max(256.0,t);
        for(int k=0;k<3;++k) pool[k]+=(f.glass[i][k]+d[k]*f.len[i])/4;
    }
    for(int k=0;k<3;++k) f.pool[k]=pool[k];
    return true;
}
}  // namespace ttk
