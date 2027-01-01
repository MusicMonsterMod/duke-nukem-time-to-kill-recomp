// D61B: textures for the hidden levels' untextured models. See
// documentation/561-d61b-hidden-levels.md.
//
// Models of True Grit (4) and Modern 4 (13) load with faces whose texture
// the level's set does not have: the model loader leaves CLUT 0xffff on page
// 0x20 and the face draws the frame buffer (True Grit's striped totem wings,
// Modern 4's magenta bar fronts and crates). build-local/ttk-look.pack
// (build_ttk_look.py, from the owned disc and recomp/assets/hidden-levels)
// names, per level, the model, its faces and the texture each takes: a block
// copied from the same model in a shipped level, a texture the level already
// has, or the project's own painting, with the VRAM blocks and CLUTs to put in
// free places of the level's texture VRAM. Once the level is in play (Duke's
// update, 0x8005a210) and a listed face still names CLUT 0xffff, this uploads
// the level's blocks with the GPU's own CPU-to-VRAM copy (GP0 0xa0) and gives
// those faces the CLUT, page and UVs (shifted onto the block). Faces already
// textured, and models whose vertex and face counts are not the disc's, are
// left alone.
//
// Modernized only; no pack, Vanilla or another level: nothing changes. VRAM
// and RAM are both in a savestate. Models load with each level, so this runs
// again after every load. Developer: DNTTK_HIDDEN_LOOK=0 off.
#include "psx_replay_local.h"
#include "ttk_register.h"
#include "base_path.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "mod_memory.h"
#include "pc_input.h"
#include "gpu.h"
#if defined(PSX_SDL3)
#include <SDL3/SDL.h>
#else
#include <SDL.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace {
constexpr uint32_t player=0x800d7198u,level_word=0x800be570u,models_word=0x800ddb18u;

struct Fix {uint16_t model=0,verts=0,total=0,clut=0;uint8_t page=0,du=0,dv=0,every=0;std::vector<uint16_t> faces;std::vector<uint16_t> uvs;};   // every: 0 listed, 1 all untextured, 2 explicit UVs (4 a face)
struct Upload {uint16_t x=0,y=0,w=0,h=0;std::vector<uint16_t> words;};
struct Level {uint32_t level=0;std::vector<Fix> fixes;std::vector<Upload> uploads;};
std::vector<Level> pack;
std::once_flag pack_once;
uint64_t fixed_faces=0,uploads_sent=0;


void load_pack() {
    std::string path;
    if(const char* p=std::getenv("DNTTK_LOOK_PACK")) path=p;
    else if(auto base=ttk_base_path()) {
        path=std::string(base)+"ttk-look.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    } else return;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>256*1024) return;
    std::vector<uint8_t> b(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(b.data()),b.size())) return;
    size_t o=0;
    auto need=[&](size_t n){return o+n<=b.size();};
    auto u16=[&](){const uint16_t v=uint16_t(b[o]|b[o+1]<<8);o+=2;return v;};
    auto u32=[&](){const uint32_t v=uint32_t(b[o])|uint32_t(b[o+1])<<8|uint32_t(b[o+2])<<16|uint32_t(b[o+3])<<24;o+=4;return v;};
    if(std::memcmp(b.data(),"TTKLOOK2",8)) return;
    o=8;
    if(u32()!=2) return;
    const uint32_t levels=u32();
    if(levels>16) return;   // D63A2: the challenge stages joined the hidden levels
    std::vector<Level> out(levels);
    for(auto& l:out) {
        if(!need(12)) return;
        l.level=u32();const uint32_t fixes=u32(),uploads=u32();
        if(fixes>64 || uploads>64) return;
        for(uint32_t i=0;i<fixes;++i) {
            if(!need(16)) return;
            Fix f;f.model=u16();f.verts=u16();f.total=u16();f.clut=u16();
            f.page=b[o];f.du=b[o+1];f.dv=b[o+2];f.every=b[o+3];o+=4;
            const uint32_t n=u32();
            if(n>256 || !need(2*n) || f.page>0x1f || !f.model || f.model>=4096) return;
            for(uint32_t k=0;k<n;++k) f.faces.push_back(u16());
            if(f.every==2) {
                if(!need(8*n)) return;
                for(uint32_t k=0;k<4*n;++k) f.uvs.push_back(u16());
            } else if(f.every>2) return;
            l.fixes.push_back(std::move(f));
        }
        for(uint32_t i=0;i<uploads;++i) {
            if(!need(8)) return;
            Upload u;u.x=u16();u.y=u16();u.w=u16();u.h=u16();
            const size_t n=size_t(u.w)*u.h;
            if(!u.w || !u.h || u.x<512 || u.x+u.w>1024 || u.y+u.h>512 || !need(2*n)) return;
            for(size_t k=0;k<n;++k) u.words.push_back(u16());
            l.uploads.push_back(std::move(u));
        }
    }
    if(o!=b.size()) return;
    pack=std::move(out);
    std::fprintf(stderr,"[TTK look] hidden-level look pack %s (%zu levels)\n",path.c_str(),pack.size());
}

bool ram(uint32_t a,uint32_t n) {return a>=0x80010000u && a+n<=0x80200000u && !(a&3);}

uint32_t record_size(uint32_t type) {
    switch(type) {
        case 0x20: case 0x28: return 8;
        case 0x30: case 0x38: return 12;
        case 0x24: case 0x2c: return 16;
        case 0x34: case 0x3c: return 20;
        default: return 0;
    }
}
// The model's textured faces (0x24 FT3, 0x2c FT4) in polygon-list order, and
// its vertex count; false when the mesh or its list is not readable.
bool textured_faces(uint16_t id,std::vector<std::pair<uint32_t,uint32_t>>& out,unsigned& verts) {
    out.clear();
    const uint32_t table=psx_mod_read_word(models_word);
    if(!ram(table,4*4096)) return false;
    const uint32_t mesh=psx_mod_read_word(table+4*id);
    if(!ram(mesh,0x18)) return false;
    verts=psx_mod_read_byte(mesh+6);
    uint32_t cur=psx_mod_read_word(mesh+0x14);
    for(unsigned guard=0;guard<64;++guard) {
        if(!ram(cur,4)) return false;
        const uint32_t header=psx_mod_read_word(cur);cur+=4;
        const uint32_t type=header&0xffff,n=header>>16,size=record_size(type);
        if(type==0xff) return true;
        if(!size || !n || n>1024 || !ram(cur,n*size)) return false;
        if(type==0x24 || type==0x2c) for(uint32_t k=0;k<n;++k) out.push_back({cur+size*k,type});
        cur+=n*size;
    }
    return false;
}

void upload(const Upload& u) {
    gpu_write_gp0(0xa0000000u);
    gpu_write_gp0(uint32_t(u.y)<<16|u.x);
    gpu_write_gp0(uint32_t(u.h)<<16|u.w);
    const size_t n=u.words.size();
    for(size_t i=0;i<n;i+=2) gpu_write_gp0(uint32_t(u.words[i])|(i+1<n ? uint32_t(u.words[i+1])<<16 : 0u));
    ++uploads_sent;
}

uint32_t shift(uint32_t uv,const Fix& f) {
    return (uv&~0xffffu) | (((uv>>8)&0xff)+f.dv)<<8 | ((uv&0xff)+f.du);
}

// True Grit's totem poles (type 81, model 87). Their object +0x44 is the mesh
// (the draw's mesh and the collision box list at once): header +4's low byte
// is the box count, +8 points at the boxes (16 bytes each: min x, y, z, the
// radius across, max x, y, z, the corner radius; shipped props use up to 3).
// The disc gives the pole one box, its whole bounds: x -339..229, z -853..847,
// wings and beak included, so Duke met a wall under the wings and stopped well
// short of the pole (user 2026-11-26). The pole is a hexagonal prism (corners
// (+-228, +-132) and (0, +-264) from the floor to y -629, (+-156, +-90) and
// (0, +-180) up to -1364; the wings, from -1285 up, and the head clear Duke's
// 1280). Two boxes per section cover each hexagon (core and points), so
// nothing stands out more than a few units past the faces. The boxes live in
// mod memory (the draw never reads +8; the mesh header's radius, +2, stays),
// rewritten while in use, since a savestate restores mod memory as saved.
constexpr int16_t pole_boxes[4][8]={
    {-228,-629,-132,263,228,0,132,682},
    {-114,-629,-198,228,114,0,198,669},
    {-156,-1364,-90,180,156,-629,90,1376},
    {-78,-1364,-135,156,78,-629,135,1373},
};
uint32_t pole_array=0;uint64_t pole_writes=0;
void write_pole_boxes() {
    for(int b=0;b<4;++b) for(int k=0;k<8;++k) psx_mod_write_half(pole_array+16*b+2*k,uint16_t(pole_boxes[b][k]));
}
void totem_collision() {
    const uint32_t table=psx_mod_read_word(models_word);
    if(!ram(table,4*4096)) return;
    const uint32_t mesh=psx_mod_read_word(table+4*87);
    if(!ram(mesh,0x18) || psx_mod_read_byte(mesh+6)!=81) return;
    const uint32_t boxes=psx_mod_read_word(mesh+8);
    if(pole_array && boxes==pole_array) {   // ours: keep the contents right
        write_pole_boxes();
        return;
    }
    if(!ram(boxes,16) || (psx_mod_read_half(mesh+4)&0xff)!=1) return;
    // The disc's single box (or D61B's first in-place pole box): replace.
    const int16_t z0=int16_t(psx_mod_read_half(boxes+4));
    if(int16_t(psx_mod_read_half(boxes+2))!=-1671 || (z0!=-853 && z0!=-264)) return;
    if(!pole_array) {
        if(psx_mod_replay_active()) return;
        pole_array=psx_mod_alloc_guest_memory(64,16);
        if(!pole_array) return;
    }
    write_pole_boxes();
    psx_mod_write_word(mesh+8,pole_array);
    psx_mod_write_half(mesh+4,uint16_t((psx_mod_read_half(mesh+4)&0xff00u)|4u));
    ++pole_writes;
}

// D66A: Pig Factory's valve wheel (model 482, rooms 40 and 53). Its hub is a
// hexagonal tube (vertices 12-23, z 2 to 77, faces 0-5) with its far end open:
// seen through the wheel's open texture it read as a lone rim. Once those
// faces carry their texture, the hub's end behind the front face (vertices
// 18-23, seen through the wheel's open texture) is closed with the rim's own
// yellow stripes (face 9's texture), drawn one way round (two coplanar copies
// fought over the same pixels; the other end sits inside the pipe). The
// mesh's polygon list is copied to mod memory with the cap appended; a
// savestate restores both as saved. Developer: DNTTK_WHEEL_CAP=0 off.
uint32_t wheel_list=0;uint64_t wheel_caps=0;
constexpr uint32_t wheel_list_bytes=4+15*16+4+2*16+4+2*16+4;
bool wheel_copy_layout(uint32_t list) {
    const uint32_t t=list+4+15*16;
    return psx_mod_read_word(list)==(0x2cu|15u<<16) && psx_mod_read_word(t)==(0x24u|2u<<16) &&
           psx_mod_read_word(t+4+32)==(0x2cu|2u<<16) && (psx_mod_read_word(t+4+32+4+32)&0xffffu)==0xffu;
}
void wheel_cap() {
    // 0 off, 1 or 2: which way round the cap is drawn (2 the reverse winding).
    static const int mode=[]{const char* t=std::getenv("DNTTK_WHEEL_CAP");return t?std::atoi(t):4;}();
    if(mode<=0) return;
    const uint32_t table=psx_mod_read_word(models_word);
    if(!ram(table,4*4096)) return;
    const uint32_t mesh=psx_mod_read_word(table+4*482);
    if(!ram(mesh,0x18) || psx_mod_read_byte(mesh+6)!=24) return;
    const uint32_t list=psx_mod_read_word(mesh+0x14),vlist=psx_mod_read_word(mesh+0x10);
    if(wheel_list && list==wheel_list) return;   // ours
    // D22H2: a savestate made after the cap keeps the mesh on our copy in mod
    // memory (restored with it, the Expansion 1 range), but this process
    // starts with wheel_list 0: the copy failed the game-RAM test below, so
    // near_clip did not own it and the wheel went to the native draw (the
    // D66A flicker after a load). Our copy is recognized by its layout (the
    // disc's 15 quads and 2 triangles, then the cap's 2 quads, then the end).
    if(list>=0x9f000000u && list+wheel_list_bytes<=0x9f800000u && !(list&3) && wheel_copy_layout(list)) {
        wheel_list=list;++wheel_caps;
        std::fprintf(stderr,"[TTK look] level 9: the valve wheel's closed hub taken back from the savestate (D66A)\n");
        return;
    }
    if(!ram(list,4) || !ram(vlist,8*24)) return;
    // The disc's list: 15 textured quads then 2 textured triangles.
    if(psx_mod_read_word(list)!=(0x2cu|15u<<16)) return;
    const uint32_t tris=list+4+15*16;
    // The end marker's low half is 0xff (its high half is kept as found).
    if(!ram(tris,4+2*16+4) || psx_mod_read_word(tris)!=(0x24u|2u<<16) || (psx_mod_read_word(tris+4+32)&0xffffu)!=0xffu) return;
    const uint32_t end_word=psx_mod_read_word(tris+4+32);
    auto rec=[&](unsigned i){return i<15 ? list+4+16*i : tris+4+16*(i-15);};
    if((psx_mod_read_word(rec(0)+4)>>16)==0xffffu) return;   // the hub's texture first (look_update)
    auto vx=[&](unsigned i,int k){return (double)(int16_t)psx_mod_read_half(vlist+8*i+2*k);};
    if(vx(12,0)!=51 || vx(12,2)!=77 || vx(0,2)!=0) return;
    if(psx_mod_replay_active()) return;
    if(!wheel_list) {wheel_list=psx_mod_alloc_guest_memory(wheel_list_bytes,16);if(!wheel_list) return;}
    // The texture: the rim's side band (face 9: the solid yellow stripes), its
    // four corners laid on each half of the hub's end hexagon.
    const uint32_t clut=psx_mod_read_word(rec(9)+4)>>16,page=psx_mod_read_word(rec(9)+8)>>16;
    const uint32_t side[4]={psx_mod_read_word(rec(9)+4)&0xffff,psx_mod_read_word(rec(9)+8)&0xffff,psx_mod_read_word(rec(9)+12)&0xffff,psx_mod_read_word(rec(9)+12)>>16};
    uint32_t cur=wheel_list;
    for(uint32_t k=0;k<4+15*16+4+2*16;k+=4) psx_mod_write_word(cur+k,psx_mod_read_word(list+k));
    cur+=4+15*16+4+2*16;
    psx_mod_write_word(cur,0x2cu|2u<<16);cur+=4;
    // GT4 corners run 0 1 3 2 round the quad: the hub's outer end (12-17) in
    // two halves, 12-13-14-15 and 15-16-17-12, one way round only (two
    // coplanar copies fought over the same pixels).
    // mode 1/2: the outer end (12-17), 3/4: the end behind the front face (18-23).
    const unsigned quads[4][2][4]={{{12,13,15,14},{15,16,12,17}},{{15,14,12,13},{12,17,15,16}},
                                   {{18,19,21,20},{21,22,18,23}},{{21,20,18,19},{18,23,21,22}}};
    for(const auto& q:quads[std::clamp(mode,1,4)-1]) {
        psx_mod_write_word(cur,q[0]|q[1]<<8|q[2]<<16|q[3]<<24);
        psx_mod_write_word(cur+4,side[0]|clut<<16);
        psx_mod_write_word(cur+8,side[1]|page<<16);
        psx_mod_write_word(cur+12,side[2]|side[3]<<16);
        cur+=16;
    }
    psx_mod_write_word(cur,end_word);
    psx_mod_write_word(mesh+0x14,wheel_list);
    ++wheel_caps;
    std::fprintf(stderr,"[TTK look] level 9: the valve wheel's hub closed (model 482, behind the front face, D66A)\n");
}

// D17CG: the LA street lamp post (prop type 160; levels 0, 5 and 9, the shared
// LA street block; D57I, note 540) was modeled for the original third-person
// camera, which never looks down on it: the pole's top (vertices 12, 13, 16,
// 17), the arm's top (16-19) and the lamp head's top (18, 19, 24, 25) have no
// faces, so from the jetpack or a vista the post shows its own inside. Those
// three quads are added on the model's own vertices, textured with the
// post's own tiles (the pole's olive metal, face 5; the arm's gray band, face
// 2, mapped as the arm's underside). As D66A's wheel: the polygon list is
// copied to mod memory with the caps appended and the mesh points at the
// copy; a savestate's copy is taken back by its layout. Every post of every
// level shares the one model. Developer: DNTTK_LAMP_CAP=0 off.
PSX_RL uint32_t lamp_list=0; PSX_RL_COPY(lamp_list)
uint64_t lamp_caps=0;
constexpr uint32_t lamp_quads=17,lamp_tris=6,lamp_cap_count=3;
constexpr uint32_t lamp_disc_bytes=4+lamp_quads*16+4+lamp_tris*16;   // without the end marker
constexpr uint32_t lamp_list_bytes=lamp_disc_bytes+4+lamp_cap_count*16+4;
bool lamp_copy_layout(uint32_t list) {
    const uint32_t tris=list+4+lamp_quads*16,caps=list+lamp_disc_bytes;
    return psx_mod_read_word(list)==(0x2cu|lamp_quads<<16) && psx_mod_read_word(tris)==(0x24u|lamp_tris<<16) &&
           psx_mod_read_word(caps)==(0x2cu|lamp_cap_count<<16) && (psx_mod_read_word(caps+4+lamp_cap_count*16)&0xffffu)==0xffu;
}
void street_lamp_cap() {
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_LAMP_CAP");return !t || std::strcmp(t,"0");}();
    if(!enabled) return;
    constexpr uint32_t lamp_type=160,type_count=0x7428/28;
    const uint32_t types=psx_mod_read_word(0x800d2660u),table=psx_mod_read_word(models_word);
    if(!ram(types,28*type_count) || !ram(table,4*4096) || !(psx_mod_read_word(types+28*lamp_type)&2)) return;
    const uint32_t model=psx_mod_read_half(types+28*lamp_type+16);
    if(model>=4096) return;
    const uint32_t mesh=psx_mod_read_word(table+4*model);
    if(!ram(mesh,0x18) || psx_mod_read_byte(mesh+6)!=26) return;
    const uint32_t list=psx_mod_read_word(mesh+0x14),vp=psx_mod_read_word(mesh+0x10);
    if(lamp_list && list==lamp_list) return;   // ours
    // The post (prop_lights.cpp street_lamp_mesh): first vertex (-71, 1462,
    // -611), the last (75, -1446, 611).
    if(!ram(vp,8*26) || psx_mod_read_word(vp)!=0x05b6ffb9u || psx_mod_read_half(vp+4)!=0xfd9du ||
       psx_mod_read_word(vp+8*25)!=0xfa5a004bu || psx_mod_read_half(vp+8*25+4)!=0x0263u) return;
    if(list>=0x9f000000u && list+lamp_list_bytes<=0x9f800000u && !(list&3) && lamp_copy_layout(list)) {
        lamp_list=list;++lamp_caps;
        std::fprintf(stderr,"[TTK look] the street lamp post's closed top taken back from the savestate (D17CG)\n");
        return;
    }
    // The disc's list: 17 textured quads, 6 textured triangles, the end.
    const uint32_t tris=list+4+lamp_quads*16;
    if(!ram(list,lamp_disc_bytes+4) || psx_mod_read_word(list)!=(0x2cu|lamp_quads<<16) ||
       psx_mod_read_word(tris)!=(0x24u|lamp_tris<<16) || (psx_mod_read_word(list+lamp_disc_bytes)&0xffffu)!=0xffu) return;
    if(psx_mod_replay_active()) return;
    if(!lamp_list) {lamp_list=psx_mod_alloc_guest_memory(lamp_list_bytes,16);if(!lamp_list) return;}
    const uint32_t end_word=psx_mod_read_word(list+lamp_disc_bytes);
    auto rec=[&](unsigned i){return list+4+16*i;};   // quads only
    const uint32_t pole_clut=psx_mod_read_word(rec(5)+4)>>16,pole_page=psx_mod_read_word(rec(5)+8)>>16;
    const uint32_t arm_clut=psx_mod_read_word(rec(2)+4)>>16,arm_page=psx_mod_read_word(rec(2)+8)>>16;
    for(uint32_t k=0;k<lamp_disc_bytes;k+=4) psx_mod_write_word(lamp_list+k,psx_mod_read_word(list+k));
    uint32_t cur=lamp_list+lamp_disc_bytes;
    psx_mod_write_word(cur,0x2cu|lamp_cap_count<<16);cur+=4;
    // GT4 corners run 0 1 3 2 round the quad, wound to face up (+y down).
    struct Cap {uint8_t v[4];uint8_t uv[4][2];bool pole;};
    static constexpr Cap caps[lamp_cap_count]={
        {{13,12,16,17},{{11,222},{3,222},{11,230},{3,230}},true},          // the pole's top, 67 square: 8 texels, as its sides
        {{16,17,19,18},{{64,192},{64,199},{87,192},{87,198}},false},       // the arm's top, as its underside (face 2)
        {{19,18,25,24},{{64,192},{64,199},{87,192},{87,199}},false}};      // the lamp head's top
    for(const auto& c:caps) {
        const uint32_t clut=c.pole?pole_clut:arm_clut,page=c.pole?pole_page:arm_page;
        auto uv=[&](int i){return uint32_t(c.uv[i][0])|uint32_t(c.uv[i][1])<<8;};
        psx_mod_write_word(cur,c.v[0]|c.v[1]<<8|c.v[2]<<16|uint32_t(c.v[3])<<24);
        psx_mod_write_word(cur+4,uv(0)|clut<<16);
        psx_mod_write_word(cur+8,uv(1)|page<<16);
        psx_mod_write_word(cur+12,uv(2)|uv(3)<<16);
        cur+=16;
    }
    psx_mod_write_word(cur,end_word);
    psx_mod_write_word(mesh+0x14,lamp_list);
    ++lamp_caps;
    std::fprintf(stderr,"[TTK look] the street lamp post's top closed (type 160, model %u, D17CG)\n",model);
}

// D17CM: the skull in TIME TO KILL's shopping cart (type 223, room 48) is
// placed with its face to the cage wall, where Duke cannot stand. It is turned
// to the open corner (+x, +z), so the face shows. Only that object, at its own
// place and with the disc's heading (0); position and tilt
// stay (its box, 108 x 128 and centered, turns with it inside the cart). Developer: DNTTK_CART_SKULL_TURN=0 off.
constexpr uint32_t skull_room=48,skull_type=223;
constexpr int32_t skull_place[3]={11696,-6415,90383};
constexpr uint16_t skull_yaw=2560;   // 4096 a turn
void cart_skull_turn() {
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_CART_SKULL_TURN");return !t || std::strcmp(t,"0");}();
    if(!enabled) return;
    const uint32_t rooms=psx_mod_read_word(0x800da454u);
    if(psx_mod_read_word(0x800da47cu)<=skull_room || !ram(rooms,88*(skull_room+1))) return;
    for(uint32_t head:{0x48u,0x4cu}) {
        uint32_t node=psx_mod_read_word(rooms+88*skull_room+head);
        for(unsigned guard=0;guard<256 && ram(node,12);++guard,node=psx_mod_read_word(node+4)) {
            const uint32_t o=psx_mod_read_word(node+8);
            if(!ram(o,0x60) || psx_mod_read_half(o+0x2c)!=skull_type) continue;
            bool placed=true;for(int k=0;k<3;++k) placed&=int32_t(psx_mod_read_word(o+4+4*k))==skull_place[k];
            if(!placed || psx_mod_read_half(o+0x1c)!=0) continue;
            psx_mod_write_half(o+0x1c,skull_yaw);
            std::fprintf(stderr,"[TTK look] level 0: the cart's skull turned to face the room (D17CM)\n");
        }
    }
}

void look_update(CPUState* cpu,uint32_t) {
    if(cpu->gpr[4]!=player || !ttk::input_modernized()) return;
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_HIDDEN_LOOK");return !t || std::strcmp(t,"0");}();
    if(!enabled) return;
    if(psx_mod_read_word(level_word)==4) totem_collision();
    if(psx_mod_read_word(level_word)==9) wheel_cap();
    if(psx_mod_read_word(level_word)==0) cart_skull_turn();
    street_lamp_cap();   // D17CG: levels 0, 5 and 9 (wherever the post's model is loaded)
    std::call_once(pack_once,load_pack);
    if(pack.empty()) return;
    const uint32_t level=psx_mod_read_word(level_word);
    const Level* l=nullptr;
    for(const auto& p:pack) if(p.level==level) l=&p;
    if(!l) return;
    // The faces to change this time: listed (or, every=1, all), still CLUT 0xffff.
    struct Edit {uint32_t at,type;const Fix* fix;int slot;};
    std::vector<Edit> edits;
    auto claimed=[&](uint32_t at){for(const auto& e:edits) if(e.at==at) return true;return false;};
    std::vector<std::pair<uint32_t,uint32_t>> faces;
    for(const auto& f:l->fixes) {
        unsigned verts=0;
        if(!textured_faces(f.model,faces,verts) || verts!=f.verts || faces.size()!=f.total) continue;
        auto open=[&](const std::pair<uint32_t,uint32_t>& face){return (psx_mod_read_word(face.first+4)>>16)==0xffffu && !claimed(face.first);};
        if(f.every==2) {   // explicit UVs: until the face names this fix's CLUT and page
            for(size_t k=0;k<f.faces.size();++k) {
                const uint16_t i=f.faces[k];
                if(i>=faces.size()) continue;
                const uint32_t at=faces[i].first;
                const bool done=(psx_mod_read_word(at+4)>>16)==f.clut && ((psx_mod_read_word(at+8)>>16)&0x1fu)==f.page;
                if(!done) edits.push_back({at,faces[i].second,&f,int(k)});
                else edits.push_back({at,0,nullptr,-1});   // claimed, nothing to write
            }
        } else if(f.every) {for(const auto& face:faces) if(open(face)) edits.push_back({face.first,face.second,&f,-1});}
        else for(uint16_t i:f.faces) if(i<faces.size() && open(faces[i])) edits.push_back({faces[i].first,faces[i].second,&f,-1});
    }
    size_t todo=0;
    for(const auto& e:edits) todo+=e.fix!=nullptr;
    if(!todo) return;
    for(const auto& u:l->uploads) upload(u);
    for(const auto& e:edits) {
        if(!e.fix) continue;
        const Fix& f=*e.fix;
        if(e.slot>=0) {
            const uint16_t* uv=&f.uvs[4*size_t(e.slot)];
            const uint32_t w2=psx_mod_read_word(e.at+8),w3=psx_mod_read_word(e.at+12);
            psx_mod_write_word(e.at+4,uint32_t(uv[0])|uint32_t(f.clut)<<16);
            psx_mod_write_word(e.at+8,uint32_t(uv[1])|((((w2>>16)&~0x1fu)|f.page)<<16));
            psx_mod_write_word(e.at+12,uint32_t(uv[2])|(e.type==0x2c ? uint32_t(uv[3])<<16 : w3&0xffff0000u));
            ++fixed_faces;continue;
        }
        const uint32_t w1=psx_mod_read_word(e.at+4),w2=psx_mod_read_word(e.at+8),w3=psx_mod_read_word(e.at+12);
        const uint32_t page=((w2>>16)&~0x1fu)|f.page;
        psx_mod_write_word(e.at+4,(shift(w1,f)&0xffffu)|uint32_t(f.clut)<<16);
        psx_mod_write_word(e.at+8,(shift(w2,f)&0xffffu)|page<<16);
        const uint32_t uv3=e.type==0x2c ? (shift(w3>>16,f)&0xffffu) : (w3>>16);
        psx_mod_write_word(e.at+12,(shift(w3,f)&0xffffu)|uv3<<16);
        ++fixed_faces;
    }
    std::fprintf(stderr,"[TTK look] level %u: %zu faces textured, %zu VRAM blocks (D61B)\n",level,todo,l->uploads.size());
}

// The water (D61B). The renderer 0x8002ef90 textures its tiles from the
// material table *0x800c597c: materials 0, 1 and 4 are water, and the word at
// +0x20 of each 36-byte record points to six halves (corner UV 0, CLUT, UV 1,
// page, UV 2, UV 3) that the game rewrites every tick from the water's frame
// list. A shipped level's frames are 32x32 caustic tiles (16 of them on page
// 0x1f). True Grit's and Modern 4's are an earlier set: 64x64 boxes of which
// only the top-left 32x32 holds a caustic tile (the rest of the box is flat
// light gray in VRAM, drawn as a bright sheet), and some frames are all zero
// (the water then sampled the frame buffer for a tick: the flashing stripes
// and flat slabs). At the renderer's entry, in those two levels only, a 64x64
// frame is narrowed to its caustic tile and an all-zero frame keeps the last
// good one, so the water draws as the shipped levels' water. The game's frame
// list and timing are untouched. Developer: DNTTK_HIDDEN_WATER=0 off.
constexpr uint32_t materials_word=0x800c597cu;
constexpr unsigned water_materials[3]={0,1,4};
// D24M: the hook runs in redraws too, so each redraw thread has its own.
PSX_RL uint16_t water_last[3][6];PSX_RL bool water_have[3];PSX_RL uint32_t water_level=~0u;PSX_RL uint64_t water_loads=~0ull;
PSX_RL_COPY(water_last) PSX_RL_COPY(water_have) PSX_RL_COPY(water_level) PSX_RL_COPY(water_loads)
PSX_RL uint64_t water_narrowed=0,water_held=0;
void water_fix(CPUState*,uint32_t) {
    if(!ttk::input_modernized()) return;
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_HIDDEN_WATER");return !t || std::strcmp(t,"0");}();
    if(!enabled) return;
    const uint32_t level=psx_mod_read_word(level_word);
    if(level!=4 && level!=13) return;
    const uint64_t loads=psx_mod_savestate_loads();
    if(level!=water_level || loads!=water_loads) {water_level=level;water_loads=loads;std::memset(water_have,0,sizeof water_have);}
    const uint32_t table=psx_mod_read_word(materials_word);
    if(!ram(table,36*5)) return;
    for(unsigned i=0;i<3;++i) {
        const uint32_t d=psx_mod_read_word(table+36*water_materials[i]+0x20);
        if(!ram(d,12)) continue;
        uint16_t h[6];bool zero=true;
        for(unsigned k=0;k<6;++k) {h[k]=psx_mod_read_half(d+2*k);zero&=!h[k];}
        if(zero) {
            if(!water_have[i]) continue;
            for(unsigned k=0;k<6;++k) psx_mod_write_half(d+2*k,water_last[i][k]);
            ++water_held;continue;
        }
        const unsigned u0=h[0]&0xff,v0=h[0]>>8,u1=h[2]&0xff,v2=h[4]>>8;
        if(u1>u0+31 && v2>v0+31 && u0+31<256 && v0+31<256) {
            h[2]=uint16_t(v0<<8|(u0+31));h[4]=uint16_t((v0+31)<<8|u0);h[5]=uint16_t((v0+31)<<8|(u0+31));
            for(unsigned k:{2u,4u,5u}) psx_mod_write_half(d+2*k,h[k]);
            ++water_narrowed;
        }
        std::memcpy(water_last[i],h,sizeof h);water_have[i]=true;
    }
}
// D22H2: PIG FACTORY's Atomic Health room (31: x 57344-58368, y -15360 to
// -14336) opens off the top of the shaft (28) through one doorway (the plane
// x 58368) and has no water polygon. The valve floods the shaft to its
// ceiling, -15360, the room's ceiling too, so the room should fill; in the
// original it stays dry behind a wall of water (and the D22H2 soft lock began
// at that doorway). The game's water query 0x8005b85c(flag, &root, room,
// &depth, &poly) searches the room's own water polygons. For room 31 it now
// searches room 28 at the doorway's far side (the root's x moved just past
// the plane, y and z kept): the shaft's rising surface, so the room stays dry
// until the water passes its floor and is full once the shaft is. Every
// caller sees it (Duke's swim, the camera's underwater look, objects).
// Modernized only; Vanilla floods as the original. Developer:
// DNTTK_FLOODED_ROOM=0 off.
//
// D22H12: BLOOD BATHS' big pool (room 23) has a fountain standing on four feet
// in the middle. The space between the feet, height 9088 to 10112 on the
// pool's floor, is open to the water on every side, but the room's four water
// boxes only go round it: Duke walked there as on dry land, 2000 under the
// surface, and a step back into the water counted as entering it, which put
// him on the surface. LEVEL 6's moat (room 20) has a pit whose water box ends
// at 11904, 1100 to 1400 above its floor: a swim down it ended in the dry. A
// point in such a hole now asks at the nearest point of the water beside it,
// so each is one body of water
// (documentation/732-d22h12-blood-baths-fountain.md). Same switch.
struct WaterHole {uint32_t level,room;int32_t lo[3],hi[3],water_lo[3],water_hi[3];};
constexpr WaterHole water_holes[]={
    {12,23,{14336,9088,-34816},{18432,10112,-30720},{14336+64,7168,-30720+64},{18432-64,10112,-28672-64}},
    {6,20,{27648,11904,5120},{28672,13312,11264},{27648+1,8192,5120+1},{28672-1,11904-64,11264-1}},
};
constexpr uint32_t flooded_room=31,flood_source=28;
constexpr int32_t flood_doorway_x=58368+64;
// D24M (TH08): a redraw asks too (an object in room 31). It has its own copy of
// the live game's address and never makes the block; without one it draws that
// picture with the original's answer.
PSX_RL uint32_t flood_root=0;PSX_RL uint64_t flood_queries=0;PSX_RL_COPY(flood_root) PSX_RL_COPY(flood_queries)
void flooded_room_query(CPUState* cpu,uint32_t) {
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_FLOODED_ROOM");return !t || std::strcmp(t,"0");}();
    if(!enabled) return;
    const uint32_t room=cpu->gpr[6],level=psx_mod_read_word(level_word);
    const WaterHole* hole=nullptr;
    for(const WaterHole& h:water_holes) if(h.room==room && h.level==level) hole=&h;
    if((!hole && (room!=flooded_room || level!=9)) || !ttk::input_modernized()) return;
    const uint32_t root=cpu->gpr[5];
    if(!ram(root,12) && !(root>=0x9f000000u && root+12<=0x9f800000u)) return;
    int32_t at[3];
    for(unsigned k=0;k<3;++k) at[k]=(int32_t)psx_mod_read_word(root+4*k);
    if(hole) {
        for(unsigned k=0;k<3;++k) if(at[k]<hole->lo[k] || at[k]>hole->hi[k]) return;
        for(unsigned k=0;k<3;++k) at[k]=std::clamp(at[k],hole->water_lo[k],hole->water_hi[k]);
    } else at[0]=std::max(at[0],flood_doorway_x);
    if(!flood_root) {flood_root=psx_mod_alloc_guest_memory(16,16);if(!flood_root) return;}
    for(unsigned k=0;k<3;++k) psx_mod_write_word(flood_root+4*k,(uint32_t)at[k]);
    if(hole) {cpu->gpr[5]=flood_root;return;}
    cpu->gpr[5]=flood_root;cpu->gpr[6]=flood_source;
    if(!flood_queries++ && !psx_mod_replay_active()) std::fprintf(stderr,"[TTK look] level 9: the Atomic Health room (31) takes the shaft's water (room 28, D22H2)\n");
}
}


namespace ttk {
// D22K1: at a savestate load, before the guest runs on. The model table keeps
// pointers into three of the blocks above. Where this session's blocks lie in
// another order the saved bytes are not at those addresses, so they are copied
// into this session's own block and the model points there. A list that did
// come back in place stays (taken back by its layout, above). The poles' boxes
// have no such check, and another block of their size could own the address by
// now: they always move. A state saved after such a bad load holds another
// block's bytes: its list becomes an empty one (the model is not drawn).
void hidden_look_after_load() {
    const uint32_t level=psx_mod_read_word(level_word),table=psx_mod_read_word(models_word);
    if(!ram(table,4*4096)) return;
    auto move=[&](uint32_t model,uint32_t field,uint32_t bytes,uint32_t& ours,bool (*list_ok)(uint32_t)) {
        const uint32_t mesh=model<4096?psx_mod_read_word(table+4*model):0u;
        if(!ram(mesh,0x18)) return;
        const uint32_t from=psx_mod_read_word(mesh+field);
        std::vector<uint8_t> b(bytes);
        const int saved=psx_mod_memory_saved_guest_bytes(from,b.data(),bytes);
        if(!saved || (saved==1 && (list_ok ? list_ok(from) : from==ours))) return;
        if(!ours && !(ours=psx_mod_alloc_guest_memory(bytes,16))) return;
        for(uint32_t i=0;i<bytes;++i) psx_mod_write_byte(ours+i,b[i]);
        if(list_ok && !list_ok(ours)) psx_mod_write_word(ours,0xffu);
        psx_mod_write_word(mesh+field,ours);
        std::fprintf(stderr,"[TTK look] level %u: model %u's block moved from the savestate's %08x to %08x (D22K1)\n",level,model,from,ours);
    };
    if(level==4) move(87,8,64,pole_array,nullptr);
    if(level==9) move(482,0x14,wheel_list_bytes,wheel_list,wheel_copy_layout);
    const uint32_t types=psx_mod_read_word(0x800d2660u);
    if((level==0 || level==5 || level==9) && ram(types,28*161)) move(psx_mod_read_half(types+28*160+16),0x14,lamp_list_bytes,lamp_list,lamp_copy_layout);
}
// D66A: near_clip host-draws a model only from game RAM or a known copy: the
// valve wheel's list in mod memory is one (else it went to the native draw).
bool wheel_list_owns(uint32_t list) {return wheel_list && list==wheel_list;}
// D17CG: the street lamp post's capped list, likewise (near_clip, prop_lights).
bool street_lamp_list_owns(uint32_t list) {return lamp_list && list==lamp_list;}
}

TTK_REGISTER(register_ttk_hidden_level_look, TTK_RANK_HIDDEN_LEVEL_LOOK) {
    psx_mod_register_function_entry_plugin("ttk.hidden.level.look",0x8005a210u,look_update);
    psx_mod_register_function_entry_plugin("ttk.hidden.level.look",0x8002ef90u,water_fix);
    psx_mod_register_function_entry_plugin("ttk.hidden.level.look",0x8005b85cu,flooded_room_query); // D22H2
}
