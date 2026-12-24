// D17CL: a room with a ceiling over all of its floor is never seen over a wall
// (documentation/689-d17cl-roofed-rooms.md).
//
// The over-the-walls rule (D17AQ, D17BB; draw_distance.inc, host_visibility.inc)
// offers rooms with the sky bit (flags bit 3) that stand higher than the camera
// room's walls. The level data sets that bit on some fully roofed rooms too
// (LET THE GAMES BEGIN: the two halls beside the courtyard and nine passages).
// World faces are single-sided and a ceiling has no outer side, so such a room
// showed its inside over the wall: the raised middle of the hall's ceiling
// stood on the courtyard wall as a dark box. The original draws the hall only
// through its door.
//
// Roofed: every grid cell of the room that has a floor has a ceiling above its
// highest floor. An outside roof (a face that faces up on top of the ceiling)
// counts as the highest floor, so a room built to be seen from outside is not
// roofed here. In the 21 levels this splits the 98 sky-bit rooms cleanly: 19 are
// roofed over every cell, the next has 12 of 132 cells open.
#pragma once
#include <climits>
#include <cstdint>

namespace ttk {
// Mem: u8, u16, u32 over guest addresses. `record`: the 88-byte room record.
// False for anything malformed, and for a room without a floor.
template<class Mem> bool room_is_roofed(const Mem& m,uint32_t record) {
    const auto valid=[](uint32_t a,uint32_t bytes) {return a>=0x80010000u && !(a&3) && bytes<=0x1f0000u && a<=0x80200000u-bytes;};
    const unsigned pieces=m.u8(record+0x32);
    const uint32_t list=m.u32(record+0x40);
    if(!pieces || !valid(list,4*pieces)) return false;
    // Highest floor and ceiling per cell, in 1/12 of a height step (y grows downward).
    int floor[32][32],ceiling[32][32];
    for(auto& row:floor) for(int& v:row) v=INT_MAX;
    for(auto& row:ceiling) for(int& v:row) v=INT_MAX;
    for(unsigned p=0;p<pieces;++p) {
        const uint32_t piece=m.u32(list+4*p);
        if(!valid(piece,0x1c)) return false;
        const unsigned count=m.u16(piece+0x14);
        const uint32_t groups=m.u32(piece+0x18);
        if(!count || count>256 || groups>0x10000u || !valid(piece+groups,4)) return false;
        uint32_t at=piece+groups;
        for(unsigned group=0;;++group) {
            if(group>8 || !valid(at,4)) return false;
            const uint32_t head=m.u32(at);at+=4;
            const unsigned type=head&0xffff,faces=head>>16;
            if(type==0xff) break;
            if((type!=0x60 && type!=0x61) || !valid(at,8*faces)) return false;
            const unsigned n=type==0x61?4:3;
            for(unsigned f=0;f<faces;++f,at+=8) {
                int x[4],y[4],z[4];
                for(unsigned k=0;k<n;++k) {
                    const unsigned i=m.u8(at+k);
                    if(i>=count) return false;
                    const uint32_t w=m.u32(piece+0x1c+8*i);
                    x[k]=w&0xff;y[k]=w>>8&0xff;z[k]=w>>16&0xff;
                    if(x[k]>31 || z[k]>31) return false;
                }
                // The y part of the normal: above 0 a floor, below 0 a ceiling (note 617, 1.7).
                const auto up=[&](unsigned a,unsigned b,unsigned c) {return (z[b]-z[a])*(x[c]-x[a])-(x[b]-x[a])*(z[c]-z[a]);};
                int facing=up(0,1,2);
                if(!facing && n==4) facing=up(1,2,3);
                if(!facing) continue;   // a wall
                int x0=x[0],x1=x[0],z0=z[0],z1=z[0],height=0;
                for(unsigned k=0;k<n;++k) {
                    if(x[k]<x0) x0=x[k];
                    if(x[k]>x1) x1=x[k];
                    if(z[k]<z0) z0=z[k];
                    if(z[k]>z1) z1=z[k];
                    height+=y[k]*int(12/n);
                }
                auto& top=facing>0?floor:ceiling;
                for(int cx=x0;cx<x1;++cx) for(int cz=z0;cz<z1;++cz) if(height<top[cx][cz]) top[cx][cz]=height;
            }
        }
    }
    bool any=false;
    for(int cx=0;cx<32;++cx) for(int cz=0;cz<32;++cz) {
        if(floor[cx][cz]==INT_MAX) continue;
        any=true;
        if(ceiling[cx][cz]>=floor[cx][cz]) return false;
    }
    return any;
}
}
