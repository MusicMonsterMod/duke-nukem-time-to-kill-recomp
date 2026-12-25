// D22I1: the box of open air a spawned flyer is held to (src/ttk/flight_box.h).
#undef NDEBUG
#include "flight_box.h"
#include <cassert>
#include <cstdio>
#include <functional>
using namespace ttk;

static constexpr double quarter=1.5707963267948966;
static int asked=0;
static bool grow(double view,const std::function<FlightCell(int,int)>& cell,FlightBox& b,int32_t x=500,int32_t y=-500,int32_t z=500) {
    asked=0;
    return flight_grow(x,y,z,0,0,view,[&](int dx,int dz){++asked;return cell(dx,dz);},b);
}
int main() {
    FlightBox b;
    const FlightCell room{true,0,-4000},wall{};
    // An open field: five cells each way, kept off the walls, the floor and the height limit.
    assert(grow(0,[&](int,int){return room;},b));
    assert(b.lo[0]==-5*1024+160 && b.hi[0]==6*1024-160 && b.lo[2]==-5*1024+160 && b.hi[2]==6*1024-160);
    assert(b.hi[1]==-160 && b.lo[1]==-3160 && b.has(500,-500,500));
    assert(asked==121);   // each cell once
    // A corridor along +Z one cell wide.
    assert(grow(0,[&](int dx,int){return dx?wall:room;},b));
    assert(b.lo[0]==160 && b.hi[0]==864 && b.hi[2]==6*1024-160);
    // The view leads: the same L-shaped place gives the arm Duke looks into.
    const auto corner=[&](int dx,int dz){return (dx==0 && dz>=0) || (dz==0 && dx>=0)?room:wall;};
    assert(grow(0,corner,b) && b.hi[2]>5000 && b.hi[0]<1024);
    assert(grow(quarter,corner,b) && b.hi[0]>5000 && b.hi[2]<1024);
    // A step up is reached over by a higher bottom, never entered by the box.
    assert(grow(0,[&](int,int dz){return FlightCell{true,dz>0?-200:0,-4000};},b));
    assert(b.hi[2]>5000 && b.hi[1]<=-200-160);
    // A low doorway stops a tall box, and the box never reaches its lintel.
    assert(grow(0,[&](int,int dz){return FlightCell{true,0,dz==1?-900:-4000};},b));
    for(int dz=0;dz<6;++dz) if(dz==1 && b.hi[2]>1024) assert(b.lo[1]>=-900+200);
    // Duke against the wall is still inside, so a flyer attacks him.
    assert(grow(0,[&](int dx,int){return dx?wall:room;},b,40) && b.has(40,-500,500));
    // Nowhere to fly: solid, or a crawl space.
    assert(!grow(0,[&](int,int){return wall;},b));
    assert(!grow(0,[&](int,int){return FlightCell{true,0,-800};},b));
    // Cells left of the origin.
    assert(flight_cell_of(-1,0)==-1 && flight_cell_of(-1024,0)==-1 && flight_cell_of(1023,0)==0 && flight_cell_of(-9207,-20480)==11);
    std::puts("PASS: D22I1 flight boxes: field, corridor, view, step, doorway, wall, no room");
}
