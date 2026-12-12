// D17BT1: the level collision (LEVELxx.COL) as the `collision` developer view
// reads it, and the walking rule it draws walls with.
//
// The format and the queries are D17BT's decode (note 617 section 1.9;
// recomp/tools/local/level_collision.py and level_trace.py, both checked
// against the game's own code): a 0x2c-byte header (the collision box, the
// floor and ceiling slope counts, the slope tables' offset), 160 X columns of
// {address, cells, entries}, per column sorted cells {Z cell, first entry}
// and 7-byte entries (floor and ceiling in 128-unit steps up from the box's
// max y, a slope index each, floor flags, light, split and stack flags).
//
// Walls are not stored: a wall is a cell edge the walking Duke cannot cross.
// The rule drawn here is the one D17BT measured (note 617, "How Duke walks
// into walls"; 56 of 56 predicted walls stopped him): at the probe point
// beyond the edge the floor query must find a layer, its floor may rise at
// most 256 over Duke's feet, and it must leave 880 of headroom over the
// higher of the two floors. Where the next cell has several layers, the
// layer taken is the lowest whose ceiling is at or above the top of a step
// (Duke's feet less 256), as the game's query takes the first whose ceiling
// is not below the point.
//
// Pure functions over a memory accessor (guest RAM in game, a file buffer in
// the unit test tests/local/test_collision_view.py); nothing is written.
#pragma once
#include <cstdint>

namespace ttk::colview {

constexpr int columns=160,cell=1024,step=128;
constexpr int32_t step_up=256,headroom=880;

// Floor flag bits (byte 4; note 617): 0x01 floor grab use, 0x02 trigger
// floor, 0x08 moving floor, 0x10 and 0x20 LEVEL 5 only (D17BT1 part B).
constexpr uint8_t flag_grab=0x01,flag_trigger=0x02,flag_moving=0x08,flag_10=0x10,flag_20=0x20;

struct Layer { int32_t floor,ceiling; uint32_t entry; };

enum class Block : uint8_t { open, missing, step, low };

// Mem: u8(a), s16(a), s32(a) at an address, and
// column(k, &cells_at, &ncells, &entries_at) for X column k.
template<class Mem> struct Collision {
    const Mem& m;
    uint32_t base=0;
    int32_t lo[3]{},hi[3]{};
    int32_t n_floor=0,n_ceil=0;
    uint32_t slopes=0;
    explicit Collision(const Mem& mem,uint32_t at):m(mem),base(at) {
        for(int k=0;k<3;++k) {lo[k]=m.s32(at+4*k);hi[k]=m.s32(at+0x10+4*k);}
        n_floor=m.s32(at+0x20);n_ceil=m.s32(at+0x24);slopes=at+(uint32_t)m.s32(at+0x28);
    }
    bool sane() const {
        return lo[0]<hi[0] && lo[1]<hi[1] && lo[2]<hi[2] && hi[0]-lo[0]<=columns*cell+cell &&
               n_floor>=0 && n_ceil>=0 && n_floor<4096 && n_ceil<4096;
    }
    bool inside_xz(int32_t x,int32_t z) const {return x>=lo[0] && x<=hi[0] && z>=lo[2] && z<=hi[2];}
    // The first entry of the stack of cell (cx, cz) from the box's min corner, 0 if none.
    uint32_t stack(int cx,int cz) const {
        if(cx<0 || cx>=columns || cz<0 || cz>255) return 0;
        uint32_t cells=0,entries=0;int n=0;
        if(!m.column(cx,&cells,&n,&entries) || n<=0) return 0;
        // Sorted by Z cell (0x8005bfe0 searches it): binary search.
        int a=0,b=n-1;
        while(a<=b) {
            const int mid=(a+b)/2;const int z=m.u8(cells+2*mid);
            if(z==cz) return entries+7u*m.u8(cells+2*mid+1);
            if(z<cz) a=mid+1; else b=mid-1;
        }
        return 0;
    }
    uint32_t stack_at(int32_t x,int32_t z) const {
        if(!inside_xz(x,z)) return 0;
        return stack((x-lo[0])>>10,(z-lo[2])>>10);
    }
    static int triangle(int32_t x,int32_t z,uint8_t flags) {
        const int32_t fx=x&0x3ff,fz=z&0x3ff;
        if((flags>>5)&1) return fx+fz<0x400?1:3;
        return fz>=fx?2:0;
    }
    // 0x8005cd4c: the floor or ceiling height at (x, z) for entry e, in the
    // game's integer arithmetic (level_collision.py height()).
    int32_t height(int32_t x,int32_t z,uint32_t e,bool floor) const {
        const int32_t base_y=hi[1]-int32_t(m.u8(e+(floor?0:2)))*step;
        const int slope=m.u8(e+(floor?1:3));
        if(!slope) return base_y;
        if(slope>=(floor?n_floor:n_ceil)) return base_y;
        const uint32_t t=slopes+6u*uint32_t((floor?0:n_floor)+slope);
        const int64_t nx=m.s16(t),ny=m.s16(t+2),nz=m.s16(t+4);
        int64_t px,pz;
        if(((m.u8(e+6)>>5)&3)==3) {px=x|0x3ff;pz=z|0x3ff;} else {px=x&~0x3ff;pz=z&~0x3ff;}
        const int64_t sy=base_y-1024;
        const int64_t denom=(ny*2048)>>12;
        if(!denom) return base_y;
        const int64_t numer=((nx*(px-x))>>12)+((ny*(base_y-sy))>>12)+((nz*(pz-z))>>12);
        const int64_t q=2048*numer;
        return int32_t(sy+q/denom);   // truncating, as the decode
    }
    // Every layer of the point's triangle, lowest first; returns the count.
    int layers(int32_t x,int32_t z,Layer* out,int max) const {
        uint32_t e=stack_at(x,z);
        if(!e) return 0;
        const uint8_t first=m.u8(e+6);
        const bool split=first&0x80;
        const int tri=split?triangle(x,z,first):-1;
        int n=0;
        for(int guard=0;guard<64;++guard,e+=7) {
            const uint8_t fl=m.u8(e+6);
            if(!split || ((fl>>5)&3)==tri) {
                if(n<max) out[n++]={height(x,z,e,true),height(x,z,e,false),e};
            }
            if(fl&1) break;
        }
        return n;
    }
    // The walking rule at a point just across an edge, for feet at height
    // feet (y grows down). open: Duke walks on; missing: no cell or no
    // layer; step: a floor more than 256 over his feet; low: under 880 of
    // headroom over the higher floor.
    Block walk(int32_t x,int32_t z,int32_t feet) const {
        Layer l[16];const int n=layers(x,z,l,16);
        if(!n) return Block::missing;
        const int32_t top=feet-step_up;
        for(int i=0;i<n;++i) {
            if(l[i].ceiling>top) continue;   // its ceiling is below a step's top: not this layer
            if(feet-l[i].floor>step_up) return Block::step;
            const int32_t up=l[i].floor<feet?l[i].floor:feet;
            return up-l[i].ceiling<headroom?Block::low:Block::open;
        }
        // Every layer's ceiling is lower than a step's top: no room above
        // the floor here (a crawl space or a solid block).
        for(int i=0;i<n;++i) if(feet-l[i].floor>step_up) return Block::step;
        return Block::low;
    }
};

}
