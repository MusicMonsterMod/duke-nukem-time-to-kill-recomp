// D24W3: the first-person eye stays in open space.
//
// The eye is placed over Duke's body at standing height (first_person.inc),
// and he can be where that point is inside the level: pulling himself onto a
// crate under a doorway's lintel (LEVEL00 room 47, rooms 48 and 55 beside it)
// put the eye up to 330 units into the wall above the doorway, where the
// crate room was drawn as sky and black; jumping under a ceiling put it 14
// units below it, inside the near plane, which cut the ceiling away.
//
// Rule, from the level's own collision (collision_view.h), for every level:
// start at the body, which the game keeps in open space; go up to the eye's
// height under that ceiling, across to the eye, stopping at a wall, and up
// again under the ceiling there; keep eye_clear_units from the walls and
// ceilings around it, or the middle where there is less room than that. An eye
// that is already clear is not touched; a body that is not in open space (a
// scripted move through the level) gives no answer.
//
// Pure functions over a collision; tested by tests/local/test_eye_clear.py.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "collision_view.h"

namespace ttk {
// The near plane (16) reaches 56 units from the eye in its corners at the
// widest field of view (120) on a 21:9 picture.
constexpr double eye_clear_units=64;

// The open layer of a point: its floor and ceiling. False when it is in solid.
template<class Mem> bool eye_layer(const colview::Collision<Mem>& col,const double* p,double& floor,double& ceiling) {
    colview::Layer l[16];
    const int n=col.layers((int32_t)std::floor(p[0]),(int32_t)std::floor(p[2]),l,16);
    for(int i=0;i<n;++i) if(p[1]>=l[i].ceiling && p[1]<=l[i].floor) {floor=l[i].floor;ceiling=l[i].ceiling;return true;}
    return false;
}
// Y grows downward. solid: no answer, the eye as it was.
enum class EyeSpace {solid,clear,held};
template<class Mem> EyeSpace eye_clear(const colview::Collision<Mem>& col,const double* body,double* eye) {
    constexpr double clear=eye_clear_units,half=0.70710678118654752;
    static constexpr double ring[8][2]={{1,0},{-1,0},{0,1},{0,-1},{half,half},{half,-half},{-half,half},{-half,-half}};
    double floor=0,ceiling=0,t=1;
    double e[3]={body[0],body[1],body[2]};
    if(!col.sane() || !eye_layer(col,e,floor,ceiling)) return EyeSpace::solid;
    // Room to stand clear of a ceiling, or halfway in a low space.
    auto under=[&](double y,double room) {return std::max(y,std::min(ceiling+room,(ceiling+floor)/2));};
    // A line from open space: how much of it is clear. A start on the very edge
    // of a solid cell answers 2, met at once.
    auto reach=[&](const double* a,const double* b) {const int met=col.ray(a,b,t);return met==2 ? 0.0 : met ? t : 1.0;};
    // Walls: back from each, at most to the middle between it and the next one.
    auto off_walls=[&] {
        for(const auto& d:ring) {
            const double to[3]={e[0]+d[0]*clear,e[1],e[2]+d[1]*clear};
            const double near=reach(e,to)*clear;
            if(near>=clear) continue;
            const double away[3]={e[0]-d[0]*2*clear,e[1],e[2]-d[1]*2*clear};
            const double room=reach(e,away)*2*clear;
            const double back=std::min(clear-near,std::max(0.0,(room-near)/2));
            e[0]-=d[0]*back;e[2]-=d[1]*back;
        }
    };
    e[1]=under(eye[1],clear);
    if(e[1]<col.lo[1]) return EyeSpace::clear; // open sky over the level's box: no walls there
    const double across[3]={eye[0],e[1],eye[2]};
    // Stop two units short of a wall: the queries round to whole units.
    const double length=std::hypot(across[0]-e[0],across[2]-e[2]),free=reach(e,across);
    const double part=free<1 ? std::max(0.0,free-2/std::max(length,1.0)) : 1;
    for(int k=0;k<3;k+=2) e[k]+=(across[k]-e[k])*part;
    off_walls();
    if(eye_layer(col,e,floor,ceiling)) e[1]=under(eye[1],clear);
    off_walls();
    // The ceilings over it and beside it (a lintel's edge), as a sphere meets them.
    if(eye_layer(col,e,floor,ceiling)) e[1]=under(e[1],clear);
    for(const auto& d:ring) for(const double r:{clear*0.33,clear*0.67}) {
        const double beside[3]={e[0]+d[0]*r,e[1],e[2]+d[1]*r};
        if(eye_layer(col,beside,floor,ceiling)) e[1]=under(e[1],std::sqrt(clear*clear-r*r));
    }
    // A clear eye stays as it was, to the bit.
    if(std::fabs(e[0]-eye[0])+std::fabs(e[1]-eye[1])+std::fabs(e[2]-eye[2])<0.5) return EyeSpace::clear;
    std::copy(e,e+3,eye);
    return EyeSpace::held;
}
// How the eye comes back after it was held: what is left of the last camera
// update's hold, so it does not jump up from under a lintel.
inline double eye_clear_left(double held) {return std::fabs(held)<1 ? 0 : held*0.7;}
}
