#pragma once
// D22I1: a flight zone's box of open air, found on the level's collision grid.
// The grid's cells are 1024 units square, each with its own floor and ceiling
// (documentation/617-d17br-level-geometry-guide.md), so open air is a
// rectangle of cells whose floors all lie below the box and whose ceilings all
// lie above it. No guest access here: spawn_places.inc reads the cells,
// tests/local/flight_box_native.cpp makes them up.
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <cstdint>

namespace ttk {
struct FlightBox {
    int32_t lo[3],hi[3];
    bool has(double x,double y,double z) const {return x>=lo[0] && x<=hi[0] && y>=lo[1] && y<=hi[1] && z>=lo[2] && z<=hi[2];}
};
struct FlightCell {bool open=false;int32_t floor=0,ceiling=0;};   // y grows down
// flight_inset keeps the creature's body out of the walls, flight_floor and
// flight_ceiling off the ground and the roof.
inline constexpr int32_t flight_cell=1024,flight_inset=160,flight_floor=160,flight_ceiling=200;
inline constexpr int32_t flight_low=640,flight_tall=3000;   // least and most height of a box
inline constexpr int flight_reach=5;                        // cells a box reaches from Duke's
inline int flight_cell_of(int32_t v,int32_t origin) {return int(std::floor((double(v)-origin)/flight_cell));}

// The largest open box around the point, grown along the view first (0 = +Z, a
// quarter turn = +X). cell(dx, dz) is the cell that many steps from the
// point's; each is asked once. False when there is no room to fly there.
template<class Cells> bool flight_grow(int32_t x,int32_t y,int32_t z,int32_t origin_x,int32_t origin_z,double view,Cells cell,FlightBox& best) {
    constexpr int side=2*flight_reach+1;
    std::array<FlightCell,side*side> cells;std::array<bool,side*side> known{};
    const auto at=[&](int dx,int dz)->const FlightCell& {
        const int i=(dx+flight_reach)*side+dz+flight_reach;
        if(!known[i]) {known[i]=true;cells[i]=cell(dx,dz);}
        return cells[i];
    };
    const FlightCell home=at(0,0);
    if(!home.open) return false;
    const double lead[4]={std::sin(view),-std::sin(view),std::cos(view),-std::cos(view)};   // +x, -x, +z, -z
    int order[4]={0,1,2,3};
    std::stable_sort(order,order+4,[&](int a,int b){return lead[a]>lead[b];});
    double most=0;
    for(const int32_t lift:{0,160,320}) {   // a higher bottom reaches over steps and slopes
        const int32_t bottom=home.floor-flight_floor-lift;
        if(bottom<y) break;   // the point itself must stay inside
        for(const int32_t tall:{flight_tall,flight_tall/2,flight_low}) {
            const int32_t top=std::max(home.ceiling+flight_ceiling,bottom-tall);
            if(bottom-top<flight_low || top>y) continue;
            int r[4]={0,0,0,0};
            const auto clear=[&](int dx,int dz) {
                const FlightCell& c=at(dx,dz);
                return c.open && c.floor>=bottom+flight_floor && c.ceiling<=top-flight_ceiling;
            };
            const auto step=[&](int d) {
                if(r[d]>=flight_reach) return false;
                const int to=(r[d]+1)*(d&1?-1:1);
                if(d<2) {for(int k=-r[3];k<=r[2];++k) if(!clear(to,k)) return false;}
                else for(int k=-r[1];k<=r[0];++k) if(!clear(k,to)) return false;
                ++r[d];return true;
            };
            for(int k=1;k<flight_reach && step(order[0]);++k) {}
            for(bool more=true;more;) {more=false;for(const int d:order) more|=step(d);}
            const int cx=flight_cell_of(x,origin_x),cz=flight_cell_of(z,origin_z);
            FlightBox b;
            b.lo[0]=origin_x+(cx-r[1])*flight_cell+flight_inset;b.hi[0]=origin_x+(cx+r[0]+1)*flight_cell-flight_inset;
            b.lo[2]=origin_z+(cz-r[3])*flight_cell+flight_inset;b.hi[2]=origin_z+(cz+r[2]+1)*flight_cell-flight_inset;
            // Duke against a wall stands inside the inset; the attack needs him in the box.
            b.lo[0]=std::min(b.lo[0],x);b.hi[0]=std::max(b.hi[0],x);b.lo[2]=std::min(b.lo[2],z);b.hi[2]=std::max(b.hi[2],z);
            b.lo[1]=top;b.hi[1]=bottom;
            const double size=double(b.hi[0]-b.lo[0])*(b.hi[2]-b.lo[2])*(bottom-top);
            if(size>most) {most=size;best=b;}
        }
    }
    return most>0;
}
}
