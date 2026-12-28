// D17AO1: Duke Hill's sky behind painted skylights (sky_borrow.h). See
// documentation/398-d17ao1-borrowed-sky.md.
//
// The composition 0x80026164 calls 0x8001fc44(0) (ra 0x800265c4) and then the
// sky routine 0x800388e4 only when the render requested sky (sky_widescreen
// sky_background forces that request while a painted face was left out); it
// calls 0x8002e850 next (ra 0x800265d4). For that one sky call the routine's
// level words are swapped: the four layer selectors and the fill color
// (0x800da344..0x800da46c, note 92) take Duke Hill's values and the model
// table pointer 0x800ddb18 points just before a guest copy of Duke Hill's
// four meshes, so its entries for 0x611..0x614 are those meshes. All six
// words are restored before 0x8002e850, so a savestate or any other code never
// sees them; the routine, its timer, matrices and draw calls are unchanged.
// The near-clip host path draws the copy's polygons with host vertices marked
// for the runtime's second texture bank (psx_mod_gpu_host_vertex_foreign):
// Duke Hill's VRAM image from the pack, not the level's own textures. Retail
// packets can never carry that mark (an earlier CLUT bit 15 marker could:
// level 3's own models set it).
//
// The meshes come from build-local/ttk-sky.pack (build_ttk_sky.py, from the
// owned disc). No pack, Vanilla, two players, a level with its own sky or an
// unauthenticated routine: nothing changes. DNTTK_SKY_BORROW=0 (developer)
// turns it off.
#include "disc_palettes.h"
#include "psx_replay_local.h"
#include "teleport_pads.h"   // D36P
#include "base_path.h"
#include "sky_borrow.h"
#include "exit_tunnel.h"   // D45A
#include "wall_art.h"   // D17CK
#include "hog_forecourt.h"   // D45B
#include "live_env.h"
#include "near_clip.h"   // D17BW: the VRAM snapshot
#include "ttk_register.h"
#include "security_monitor.h"
#include "challenge_era.h"   // D18E
namespace ttk {bool automap_full_frame();}   // automap.cpp (D17CE2)
#include "prop_lights.h"
#include "sky_render.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "pc_input.h"
#include "modern_controls.h"
#if defined(PSX_SDL3)
#include <SDL3/SDL.h>
#else
#include <SDL.h>
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <numeric>
#include <tuple>
#include <mutex>
#include <set>
#include <string>
#include <vector>

extern "C" PSX_RL uint8_t *g_psx_ram;
extern "C" PSX_RL uint32_t g_dirty_ram_code_gen;

namespace ttk {
bool host_visibility_room_shown(uint32_t room);   // D17AT6 (host_visibility.inc)
namespace {
// D17BP: the rooms with an open shaft top, found from the level's mesh once a
// level (and after a load). A world face's corners: room origin + grid bytes
// (x and z << 10, y << 7), as level_lights.inc decodes them. An edge used by
// one face only is an opening's edge; it is a shaft rim when it is level (both
// ends at one height) and its face is a wall (every corner in the edge's
// vertical plane) going down from it. A room with shaft_rim_min such edges at
// one height, at the room's top, has an open shaft top: the borrowed sky is
// drawn while it is shown. Developer: DNTTK_SKY_SHAFT_TRACE=1 lists them.
constexpr unsigned shaft_rim_min=3;
PSX_RL_OBJ std::vector<uint8_t> shaft_rooms;   // 1: the room has an open shaft top
PSX_RL_COPY(shaft_rooms)
PSX_RL uint32_t shaft_level=~0u,shaft_loads=~0u;
PSX_RL_COPY(shaft_level) PSX_RL_COPY(shaft_loads)
// D17BP rev 2: roof gaps closed with rock. A gap in a roof (a loop of
// unshared edges, near level, in the upper quarter of its room, every corner
// on the room's grid, round one missing grid point: GOLD AND GUNS room 16, a
// missing cell of the cavern roof) is filled by a cap piece in mod memory,
// in the game's own world-piece format: the gap's corners plus that grid
// point (at their mean height), a fan of triangles each within one 1024
// tile, each textured like the roof face across its edge (an entry of the
// level's texture table with the same page and palette whose corners fit the
// tile) and painted with the roof's own vertex colors. host_visibility.inc
// draws a room's caps with its pieces (Polymorph); Classic and Vanilla are
// unchanged. Developer: DNTTK_ROOF_CAPS=0 leaves the gaps open.
// D17BQ developer switch: DNTTK_ROOF_RESHAPE=0 leaves the off-center gables as built.
bool reshape_off() {static const bool off=std::getenv("DNTTK_ROOF_RESHAPE") && !std::strcmp(std::getenv("DNTTK_ROOF_RESHAPE"),"0");return off;}
// D18E: open tops closed with the level's own ceiling (user decision
// 2026-12-15). E2C1's two halls (rooms 2 and 3) end in an octagonal rim at
// y -6144 with nothing over the columns; every other room of the stage has a
// flat coffered wooden ceiling, one tile per cell (room 6: entry 128, page 8,
// palette 0x11f8). E2C2's two towers (rooms 8 and 9) end in a rim at -5120;
// its own ceiling is entry 58 (room 14 at the same height). The room's open
// level loop at its top (wall tops, on the grid) is filled cell by cell at
// the rim's height: a whole cell inside takes a GT4 laid exactly as the
// source face of that entry is (corner order, so the winding and the tile's
// orientation), a cell the rim cuts on its diagonal takes the inner half as a
// GT3 with an entry of the level's table that carries the same texels at
// those corners; cells closed by a smaller loop (the columns going on up)
// are left out. Corners are shared grid points; one on the rim keeps the
// paint of the room's own vertex there, the others take the rim's mean, so
// the light continues from the walls. Drawn with its room (host visibility).
// Developer: DNTTK_HALL_CEILINGS=0 leaves them open.
struct CeilingFill {uint32_t level,room;int16_t tex;};
constexpr CeilingFill ceiling_fills[]={{23,2,128},{23,3,128},{24,8,58},{24,9,58}};
bool ceilings_off() {static const bool off=std::getenv("DNTTK_HALL_CEILINGS") && !std::strcmp(std::getenv("DNTTK_HALL_CEILINGS"),"0");return off;}
bool ceiling_level(uint32_t level) {for(const auto& c:ceiling_fills) if(c.level==level) return !ceilings_off();return false;}
// D17CI: a strip of ceiling tiles the level leaves out, filled with the tile
// at one end of the strip (documentation/671-d17ci-moloch-ceiling-and-dais.md).
// MOLOCH THE GATEKEEPER (level 29) room 6: the north row of the arena's rim,
// z -15360..-14336, has its flat ceiling at y -3072 only in the two end cells
// (x -5120 and x 3072, entries 278 and 467: one tile of page 0x18, palette
// 0x1bf8); the seven cells between are open to the sky, between the wall
// top at z -15360 and the sloped ceiling rising from z -14336. Each missing
// cell takes the source cell's face shifted along the row (entry, corner
// order and so winding and texture orientation, flags); each corner takes
// the paint of the room's own vertex there (the wall tops and the slope's
// foot), so the light continues. Checked against the data at each load:
// the source must be a whole downward-facing tile at that height, and a cell
// that already has a face there is left as it is. Drawn with its room (host
// visibility, Polymorph). Developer: DNTTK_CEILING_STRIP=0 leaves it open.
struct CeilingStrip {uint32_t level,room;int32_t y,x0,z0,x1,z1,src_x,src_z;};
constexpr CeilingStrip ceiling_strips[]={{29,6,-3072,-4096,-15360,3072,-14336,-5120,-15360}};
bool ceiling_strip_off() {static const bool off=std::getenv("DNTTK_CEILING_STRIP") && !std::strcmp(std::getenv("DNTTK_CEILING_STRIP"),"0");return off;}
bool ceiling_strip_level(uint32_t level) {for(const auto& c:ceiling_strips) if(c.level==level) return !ceiling_strip_off();return false;}
// D45A: an exit room rebuilt as a tunnel going down into the dark (exit_tunnel.h).
// One piece at the caps block's end (after `block_end`), preceded by its
// 16-byte marker; false when the room is not as built or does not fit.
static bool build_exit_tunnel(const ExitTunnel& et,uint32_t table,uint32_t rooms,std::vector<std::pair<uint32_t,uint32_t>>& caps,uint32_t& block_end,bool trace) {
    auto say=[&](const char* why){if(trace) std::fprintf(stderr,"[TTK sky] D45A level %u room %u: tunnel not built (%s)\n",et.level,et.room,why);return false;};
    if(et.room>=rooms) return say("no such room");
    const uint32_t a=table+88*et.room;
    for(int k=0;k<3;++k) if((int32_t)psx_mod_read_word(a+4*k)!=et.org[k] || (int32_t)psx_mod_read_word(a+0x20+4*k)!=et.max[k]) return say("its box differs");
    if(psx_mod_read_byte(a+0x32)!=1) return say("not one piece");
    const uint32_t list=psx_mod_read_word(a+0x40);
    if(list<0x80010000u || list>0x801ffffcu || (list&3)) return say("no piece list");
    const uint32_t src=psx_mod_read_word(list);
    if(src<0x80010000u || src>0x801f0000u || (src&3)) return say("no piece");
    const unsigned count=psx_mod_read_half(src+0x14);
    if(!count || count>256) return say("vertex count");
    const unsigned last=(unsigned)((et.max[0]-et.org[0])>>10);   // the back wall's x grid byte
    const unsigned far=last+et.extend_cells;
    if(far>31) return say("too long for the grid bytes");
    struct G {uint8_t x,y,z;};
    std::vector<G> vg(count);
    for(unsigned i=0;i<count;++i) {const uint32_t w0=psx_mod_read_word(src+0x1c+8*i);vg[i]={uint8_t(w0),uint8_t(w0>>8),uint8_t(w0>>16)};}
    struct F {unsigned n;G c[4];int16_t tex;uint16_t flags;};
    std::vector<F> keep,lastcell,back;
    uint32_t cur=src+psx_mod_read_word(src+0x18);
    for(unsigned guard=0;guard<4;++guard) {
        const uint32_t h=psx_mod_read_word(cur);cur+=4;
        const uint32_t type=h&0xffff,m=h>>16;
        if(type==0xff) break;
        if((type!=0x60 && type!=0x61) || !m || m>512) return say("face list");
        for(uint32_t k=0;k<m;++k,cur+=8) {
            const uint32_t word=psx_mod_read_word(cur);
            F f{type==0x61?4u:3u,{},(int16_t)psx_mod_read_half(cur+4),psx_mod_read_half(cur+6)};
            bool all_last=true,in_last=true;
            for(unsigned j=0;j<f.n;++j) {
                const unsigned i=(word>>(8*j))&0xff;if(i>=count) return say("corner index");
                f.c[j]=vg[i];all_last&=f.c[j].x==last;in_last&=f.c[j].x+1>=last;
            }
            if(all_last) {back.push_back(f);continue;}   // the back wall: moved to the far end
            keep.push_back(f);
            if(in_last) lastcell.push_back(f);
        }
    }
    if(back.empty() || lastcell.empty()) return say("no back wall or last cell");
    // The last cell repeats down the ramp, then the back wall closes the far end.
    for(unsigned e=1;e<=et.extend_cells;++e) for(F f:lastcell) {for(unsigned j=0;j<f.n;++j) f.c[j].x=uint8_t(f.c[j].x+e);keep.push_back(f);}
    for(F f:back) {for(unsigned j=0;j<f.n;++j) f.c[j].x=uint8_t(far);keep.push_back(f);}
    // Corners: stepped down from ramp_from (two 128 steps a cell), painted by place.
    auto drop=[&](unsigned x){return x>et.ramp_from?2*(x-et.ramp_from):0u;};
    // The room's own light at the door (its 0x41), falling to black past the
    // ramp's crest. The lanterns' light is the bake's, as on every wall.
    auto paint=[&](const G& g)->uint32_t{
        static const double ramp[]={1.0,0.8,0.45,0.16,0.04,0.0};
        const double fade=g.x>=5?0.0:ramp[g.x];
        const double rgb[3]={65*fade,65*fade,65*fade};
        uint32_t out=0;for(int c=0;c<3;++c) out|=(uint32_t)std::clamp((int)std::lround(rgb[c]),0,255)<<(8*c);
        return out;
    };
    std::map<uint32_t,unsigned> index;std::vector<uint32_t> w0s,rgbs;
    auto corner=[&](G g)->unsigned{
        const G moved{g.x,uint8_t(g.y+drop(g.x)),g.z};
        const uint32_t w0=moved.x|moved.y<<8|(uint32_t)moved.z<<16;
        auto it=index.find(w0);if(it!=index.end()) return it->second;
        const unsigned i=(unsigned)w0s.size();index[w0]=i;w0s.push_back(w0);rgbs.push_back(paint(g));return i;
    };
    std::vector<std::array<uint8_t,4>> idx(keep.size());
    for(size_t f=0;f<keep.size();++f) for(unsigned j=0;j<keep[f].n;++j) idx[f][j]=(uint8_t)corner(keep[f].c[j]);
    const unsigned nv=(unsigned)w0s.size(),read_v=(nv+2)/3*3;
    if(read_v>255) return say("over one piece's corner bytes");
    unsigned quads=0,tris=0;for(const F& f:keep) (f.n==4?quads:tris)++;
    const uint32_t list_off=(0x1c+8*read_v+15)&~15u,bytes=list_off+(quads?4+8*quads:0)+(tris?4+8*tris:0)+4;
    if(caps.size()>=roof_cap_table_max || block_end+16+bytes>roof_cap_block_size) return say("caps block full");
    const uint32_t mark=roof_cap_block+block_end,piece=mark+16;block_end=(block_end+16+bytes+15)&~15u;
    psx_mod_write_word(mark,exit_tunnel_magic);psx_mod_write_word(mark+4,et.room);psx_mod_write_word(mark+8,src);psx_mod_write_word(mark+12,0);
    for(uint32_t k=0;k<0x1c;k+=4) psx_mod_write_word(piece+k,psx_mod_read_word(src+k));
    int32_t lo[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi[3]={INT32_MIN,INT32_MIN,INT32_MIN};
    for(uint32_t w0:w0s) {
        const int32_t v[3]={(int16_t)(((w0&0xff)<<10)&0xffff),(int16_t)((((w0>>8)&0xff)<<7)&0xffff),(int16_t)((((w0>>16)&0xff)<<10)&0xffff)};
        for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],v[k]);hi[k]=std::max(hi[k],v[k]);}
    }
    for(int k=0;k<3;++k) {psx_mod_write_half(piece+4+2*k,(uint16_t)(int16_t)lo[k]);psx_mod_write_half(piece+12+2*k,(uint16_t)(int16_t)hi[k]);}
    psx_mod_write_half(piece+0x14,(uint16_t)read_v);psx_mod_write_word(piece+0x18,list_off);
    for(unsigned k=0;k<read_v;++k) {const unsigned s=k<nv?k:nv-1;psx_mod_write_word(piece+0x1c+8*k,w0s[s]);psx_mod_write_word(piece+0x20+8*k,rgbs[s]);}
    uint32_t out=piece+list_off;
    for(unsigned kind=4;kind>=3;--kind) {
        const unsigned n=kind==4?quads:tris;if(!n) continue;
        psx_mod_write_word(out,(kind==4?0x61u:0x60u)|n<<16);out+=4;
        for(size_t f=0;f<keep.size();++f) if(keep[f].n==kind) {
            uint32_t word=0;for(unsigned j=0;j<kind;++j) word|=(uint32_t)idx[f][j]<<(8*j);
            psx_mod_write_word(out,word);psx_mod_write_half(out+4,(uint16_t)keep[f].tex);psx_mod_write_half(out+6,keep[f].flags);out+=8;
        }
    }
    psx_mod_write_word(out,0xffu);
    caps.push_back({et.room,piece});
    if(trace) std::fprintf(stderr,"[TTK sky] D45A level %u room %u: exit tunnel rebuilt: %zu faces (%zu back wall moved %u cells on, %zu repeated), %u corners, down from cell %u, piece %08x stands for %08x\n",
                           et.level,et.room,keep.size(),back.size(),et.extend_cells,lastcell.size()*et.extend_cells,nv,et.ramp_from,piece,src);
    return true;
}
#include "hog_forecourt_build.inc"   // D45B
void find_shafts(uint32_t level,bool gaps,bool reshape,bool ceilings,bool tunnel,bool strips) {
    const auto t0=std::chrono::steady_clock::now();
    shaft_rooms.clear();
    std::vector<std::pair<uint32_t,uint32_t>> caps;   // room, piece
    const bool build=roof_cap_block && !psx_mod_replay_active();   // the live game thread only
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    const uint32_t textures=psx_mod_read_word(0x800d67a8u+0x58);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) {if(build) psx_mod_write_word(roof_cap_block,~0u);return;}
    shaft_rooms.assign(rooms,0);
    struct P {int32_t x,y,z;bool operator<(const P& o) const {return x!=o.x?x<o.x:y!=o.y?y<o.y:z<o.z;}bool operator==(const P& o) const {return x==o.x && y==o.y && z==o.z;}};
    struct Edge {P a,b;unsigned face;};
    struct FaceInfo {int16_t tex;uint16_t flags;uint32_t piece;};
    std::vector<int16_t> level_tex;   // every texture index the level's faces use
    std::vector<bool> tex_seen(65536,false);
    struct Pending {uint32_t room;int32_t org[3];std::vector<P> ring;std::vector<int16_t> tex;std::vector<uint16_t> flags;std::vector<uint32_t> rgb;uint32_t header_from;std::vector<std::pair<P,P>> rim;};
    std::vector<Pending> pending;
    // D66C: a flat ring of missing whole tiles (level 9 room 26: two roof
    // tiles of a barn): each tile copies the roof tile across its edge, moved
    // one tile over (texture, corner order and painted colors kept).
    struct TilePending {uint32_t room;int32_t org[3];uint32_t header_from;std::vector<std::array<P,4>> tiles;std::vector<int16_t> tex;std::vector<uint16_t> flags;std::vector<std::array<uint32_t,4>> rgb;std::vector<std::pair<P,P>> rim;};
    std::vector<TilePending> tile_pending;
    // D18E: a filled open top (see ceiling_fills): shared corners, quads, triangles.
    struct CeilPending {uint32_t room;int32_t org[3];uint32_t header_from;std::vector<P> verts;std::vector<uint32_t> rgb;
        std::vector<std::array<uint8_t,4>> quads;std::vector<std::array<uint8_t,3>> tris;std::vector<int16_t> qtex,ttex;std::vector<uint16_t> qflags,tflags;
        // A half tile's corners in each of its three rotations (same winding) and
        // the texels each wants; its entry is found once the level's are all seen.
        struct Half {std::array<std::array<uint8_t,3>,3> order;std::array<std::array<uint32_t,3>,3> want;};
        std::vector<Half> halves;uint32_t clut=0,page=0;uint16_t flags=0;int32_t y=0;unsigned columns=0;int16_t tex=0;};
    std::vector<CeilPending> ceil_pending;
    // D17BQ: off-center gable roofs rebuilt on the grid (see reshape_gable).
    std::vector<TilePending> reshaped;
    std::vector<TilePending> strip_tiles;   // D17CI (ceiling_strips)
    // D22H5: every room's face edges (ends ordered), with the room. A gap whose
    // rim is also an edge of another room's face is a passage between rooms
    // (level 9 room 24: the opening under the secret room 48, closed by a
    // shootable grate, type 973), which the original leaves open: never capped.
    struct RoomEdge {P a,b;uint32_t room;};
    std::vector<RoomEdge> level_edges;
    const bool caps_on=build && !(std::getenv("DNTTK_ROOF_CAPS") && !std::strcmp(std::getenv("DNTTK_ROOF_CAPS"),"0"));
    const bool trace=std::getenv("DNTTK_SKY_SHAFT_TRACE")!=nullptr;
    for(uint32_t r=0;r<rooms;++r) {
        const uint32_t a=table+88*r;
        const int32_t org[3]={(int32_t)psx_mod_read_word(a),(int32_t)psx_mod_read_word(a+4),(int32_t)psx_mod_read_word(a+8)};
        const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
        if(!n || list<0x80010000u || list>0x80200000u-n*4 || (list&3)) continue;
        std::vector<Edge> edges;std::vector<std::array<P,4>> faces;std::vector<unsigned> corners;std::vector<FaceInfo> info;
        std::vector<std::pair<P,uint32_t>> colour;   // a corner's painted color (w1)
        uint32_t first_piece=0;
        for(unsigned i=0;i<n;++i) {
            const uint32_t piece=psx_mod_read_word(list+4*i);
            if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
            const unsigned count=psx_mod_read_half(piece+0x14);
            if(!count || count>2048 || piece+0x1c+8*count>0x80200000u) continue;
            if(!first_piece) first_piece=piece;
            uint32_t cursor=piece+psx_mod_read_word(piece+0x18);
            if(cursor<0x80010000u || cursor>0x801ffff0u) continue;
            for(unsigned guard=0;guard<=256;++guard) {
                const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
                const uint32_t type=header&0xffff,m=header>>16;
                if(type==0xff || (type!=0x60 && type!=0x61) || !m || m>4096 || cursor+m*8>0x80200000u) break;
                for(uint32_t k=0;k<m;++k,cursor+=8) {
                    const uint32_t word=psx_mod_read_word(cursor);const unsigned nc=type==0x60?3u:4u;
                    std::array<P,4> f{};bool ok=true;
                    for(unsigned j=0;j<nc;++j) {
                        const unsigned idx=(word>>(8*j))&0xff;
                        if(idx>=count) {ok=false;break;}
                        const uint32_t w0=psx_mod_read_word(piece+0x1c+8*idx);
                        f[j]={org[0]+(int16_t)(((w0&0xff)<<10)&0xffff),org[1]+(int16_t)((((w0>>8)&0xff)<<7)&0xffff),org[2]+(int16_t)((((w0>>16)&0xff)<<10)&0xffff)};
                        colour.push_back({f[j],psx_mod_read_word(piece+0x20+8*idx)&0xffffffu});
                    }
                    if(!ok) continue;
                    const unsigned id=(unsigned)faces.size();faces.push_back(f);corners.push_back(nc);
                    const int16_t tex=(int16_t)psx_mod_read_half(cursor+4);
                    info.push_back({tex,psx_mod_read_half(cursor+6),piece});
                    if(!tex_seen[(uint16_t)tex]) {tex_seen[(uint16_t)tex]=true;level_tex.push_back(tex);}
                    // Around the face: a GT4's corners run 0 1 3 2.
                    const unsigned ring[4]={0,1,nc==4?3u:2u,2};
                    for(unsigned e=0;e<nc;++e) {
                        P p=f[ring[e]],q=f[ring[(e+1)%nc]];
                        if(p==q) continue;
                        if(q<p) std::swap(p,q);
                        edges.push_back({p,q,id});
                    }
                }
            }
        }
        std::sort(edges.begin(),edges.end(),[](const Edge& x,const Edge& y){return x.a<y.a || (x.a==y.a && x.b<y.b);});
        for(const Edge& e:edges) level_edges.push_back({e.a,e.b,r});
        std::vector<std::pair<int32_t,unsigned>> rims;   // height, edges
        std::vector<Edge> open;   // unshared edges that are not shaft rims
        for(size_t i=0;i<edges.size();) {
            size_t j=i+1;while(j<edges.size() && edges[j].a==edges[i].a && edges[j].b==edges[i].b) ++j;
            const Edge& e=edges[i];
            bool rim=false;
            if(j==i+1 && e.a.y==e.b.y) {
                // Its face a wall going down from the edge?
                const auto& f=faces[e.face];bool wall=true,below=false;
                const double dx=e.b.x-e.a.x,dz=e.b.z-e.a.z,len=std::sqrt(dx*dx+dz*dz);
                for(unsigned c=0;c<corners[e.face] && wall;++c) {
                    const double cross=(f[c].x-e.a.x)*dz-(f[c].z-e.a.z)*dx;
                    wall=len>0 && std::fabs(cross)/len<=64;
                    if(f[c].y<e.a.y) wall=false;   // nothing of the face above the rim (up is -y)
                    below|=f[c].y>e.a.y;
                }
                if(wall && below) {
                    rim=true;bool found=false;
                    for(auto& h:rims) if(h.first==e.a.y) {++h.second;found=true;}
                    if(!found) rims.push_back({e.a.y,1});
                }
            }
            if(j==i+1 && !rim) open.push_back(e);
            i=j;
        }
        // A shaft top is the room's highest point (a rim at the floor is a pit going down).
        int32_t top=INT32_MAX,bottom=INT32_MIN;
        for(size_t i=0;i<faces.size();++i) for(unsigned c=0;c<corners[i];++c) {top=std::min(top,faces[i][c].y);bottom=std::max(bottom,faces[i][c].y);}
        for(const auto& h:rims) if(h.second>=shaft_rim_min && h.first<=top+256) {
            shaft_rooms[r]=1;
            if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: open shaft top at y %d (%u rim edges)\n",level,r,h.first,h.second);
        }
        if(caps_on && strips) for(const CeilingStrip& cs:ceiling_strips) {
            // D17CI: the missing cells of a ceiling row (see ceiling_strips).
            if(cs.level!=level || cs.room!=r) continue;
            // The whole flat 1024 tiles at the strip's height, by their minimum corner.
            auto tile_at=[&](int32_t x,int32_t z)->int{
                for(size_t fi=0;fi<faces.size();++fi) {
                    if(corners[fi]!=4) continue;
                    int32_t lx=INT32_MAX,hx=INT32_MIN,lz=INT32_MAX,hz=INT32_MIN;bool flat=true;
                    for(unsigned k=0;k<4;++k) {const P& q=faces[fi][k];flat&=q.y==cs.y;lx=std::min(lx,q.x);hx=std::max(hx,q.x);lz=std::min(lz,q.z);hz=std::max(hz,q.z);}
                    if(flat && lx==x && lz==z && hx==x+1024 && hz==z+1024) return (int)fi;
                }
                return -1;
            };
            const int src=tile_at(cs.src_x,cs.src_z);
            // A ceiling: corners 0, 1, 2 turn positive in (x, z) (the level's floors turn negative).
            const int64_t cr=src<0?0:(int64_t)(faces[(size_t)src][1].x-faces[(size_t)src][0].x)*(faces[(size_t)src][2].z-faces[(size_t)src][0].z)
                                     -(int64_t)(faces[(size_t)src][1].z-faces[(size_t)src][0].z)*(faces[(size_t)src][2].x-faces[(size_t)src][0].x);
            if(src<0 || cr<=0) {if(trace) std::fprintf(stderr,"[TTK sky] D17CI level %u room %u: no downward source tile at %d %d %d, left open\n",level,r,cs.src_x,cs.y,cs.src_z);continue;}
            const std::array<P,4> sf=faces[(size_t)src];
            TilePending tp{};tp.room=r;std::copy(org,org+3,tp.org);tp.header_from=first_piece;unsigned kept=0;
            for(int32_t x=cs.x0;x<cs.x1;x+=1024) for(int32_t z=cs.z0;z<cs.z1;z+=1024) {
                if(tile_at(x,z)>=0) {++kept;continue;}
                std::array<P,4> t{};std::array<uint32_t,4> c{};
                for(unsigned k=0;k<4;++k) {
                    t[k]={sf[k].x-cs.src_x+x,sf[k].y,sf[k].z-cs.src_z+z};
                    c[k]=0x808080;bool own=false;
                    for(const auto& pc:colour) if(pc.first==t[k]) {c[k]=pc.second;own=true;break;}
                    if(!own) for(const auto& pc:colour) if(pc.first==sf[k]) {c[k]=pc.second;break;}
                }
                tp.tiles.push_back(t);tp.tex.push_back(info[(size_t)src].tex);tp.flags.push_back(info[(size_t)src].flags);tp.rgb.push_back(c);
            }
            if(trace) std::fprintf(stderr,"[TTK sky] D17CI level %u room %u: ceiling strip at y %d, entry %d: %zu tiles filled, %u already there\n",level,r,cs.y,info[(size_t)src].tex,tp.tiles.size(),kept);
            if(!tp.tiles.empty()) strip_tiles.push_back(std::move(tp));
        }
        if(caps_on && reshape) {
            // D17BQ: a gable roof one grid cell off its room's center. Tiles of
            // 1024 sloped along one axis only, every row alike, one ridge line,
            // one pitch, one side a cell shorter than the other (an odd width:
            // the grid has no line in the middle), and the short side's eave
            // open (a pitch higher than the long side's, over walls built to
            // the long side's eave: LEVEL 10 room 7's strip of sky). Rebuilt
            // on the grid as a flat crown one cell wide with the same pitch on
            // both sides: the short side and the ridge come down one pitch, so
            // both eaves meet their walls. The new tiles copy the old faces'
            // texture entries, corner order and painted colors; the old faces
            // stay where they were, above the new roof.
            for(int axis=0;axis<2;++axis) {
                auto along=[axis](const P& q){return axis?q.z:q.x;};
                auto across=[axis](const P& q){return axis?q.x:q.z;};
                std::map<std::pair<int32_t,int32_t>,unsigned> cells;   // (along, across) cell -> face
                std::map<int32_t,int32_t> height;bool ok=true;
                for(size_t fi=0;fi<faces.size() && ok;++fi) {
                    if(corners[fi]!=4) continue;
                    const auto& f=faces[fi];
                    int32_t a0=INT32_MAX,a1=INT32_MIN,c0=INT32_MAX,c1=INT32_MIN;
                    for(const P& q:f) {a0=std::min(a0,along(q));a1=std::max(a1,along(q));c0=std::min(c0,across(q));c1=std::max(c1,across(q));}
                    if(a1-a0!=1024 || c1-c0!=1024) continue;
                    int32_t y0=INT32_MIN,y1=INT32_MIN;bool slope=true;
                    for(const P& q:f) {int32_t& y=along(q)==a0?y0:y1;if(y==INT32_MIN) y=q.y;else slope&=y==q.y;}
                    if(!slope || y0==y1) continue;
                    // A roof in this room's upper half only (its ridge at the top, below).
                    if(std::max(y0,y1)>top+(bottom-top)/2) continue;
                    for(auto [g,y]:{std::pair<int32_t,int32_t>{a0,y0},{a1,y1}}) {
                        auto it=height.find(g);
                        if(it==height.end()) height[g]=y;else ok&=it->second==y;
                    }
                    cells[{a0,c0}]=(unsigned)fi;
                }
                if(!ok || height.size()<4) continue;
                std::vector<int32_t> gx;for(const auto& h:height) gx.push_back(h.first);
                std::set<int32_t> rows;for(const auto& c:cells) rows.insert(c.first.second);
                bool full=true;
                for(size_t k=0;k+1<gx.size() && full;++k) {
                    full&=gx[k+1]-gx[k]==1024;
                    for(int32_t row:rows) full&=cells.count({gx[k],row})!=0;
                }
                if(!full || rows.size()<2) continue;
                size_t ridge=0;for(size_t k=1;k<gx.size();++k) if(height[gx[k]]<height[gx[ridge]]) ridge=k;
                const int32_t pitch=height[gx[ridge==0?1:ridge-1]]-height[gx[ridge]];
                bool gable=pitch>0 && pitch%128==0 && ridge>0 && ridge+1<gx.size() && height[gx[ridge]]==top;
                for(size_t k=0;k<gx.size() && gable;++k) gable&=height[gx[k]]==height[gx[ridge]]+pitch*(int32_t)(k>ridge?k-ridge:ridge-k);
                const size_t left=ridge,right=gx.size()-1-ridge;
                if(!gable || (left+1!=right && right+1!=left)) continue;
                const bool short_low=left<right;   // the short side is the low-coordinate one
                const int32_t eave=short_low?gx.front():gx.back();
                // Its eave edges are open (shared by no other face of the room).
                unsigned open_eave=0;
                for(const Edge& e:open) if(along(e.a)==eave && along(e.b)==eave && e.a.y==e.b.y && e.a.y==height[eave]) ++open_eave;
                if(open_eave!=rows.size()) {
                    if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: gable %d|%d with a closed short eave, left as built\n",level,r,(int)left,(int)right);
                    continue;
                }
                TilePending tp{};tp.room=r;std::copy(org,org+3,tp.org);tp.header_from=first_piece;
                auto lowered=[&](int32_t g){return short_low?g<=gx[ridge]:g>=gx[ridge];};
                for(const auto& c:cells) {
                    const unsigned fi=c.second;std::array<P,4> t{};std::array<uint32_t,4> col{};
                    bool moved=false;
                    for(unsigned k=0;k<4;++k) {
                        t[k]=faces[fi][k];
                        if(lowered(along(t[k]))) {t[k].y+=pitch;moved=true;}
                        col[k]=0x808080;for(const auto& pc:colour) if(pc.first==faces[fi][k]) {col[k]=pc.second;break;}
                    }
                    if(!moved) continue;
                    tp.tiles.push_back(t);tp.tex.push_back(info[fi].tex);tp.flags.push_back((uint16_t)(info[fi].flags|0x200));tp.rgb.push_back(col);
                }
                if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: off-center gable %d|%d (pitch %d, %zu rows) rebuilt as %d|1|%d, %zu tiles\n",
                                       level,r,(int)left,(int)right,pitch,rows.size(),(int)std::min(left,right),(int)std::min(left,right),tp.tiles.size());
                if(!tp.tiles.empty()) reshaped.push_back(tp);
            }
        }
        if(build && ceilings) for(const auto& cf:ceiling_fills) if(cf.level==level && cf.room==r) {
            // The source: a flat face of the level with this entry, facing down (a ceiling).
            const uint32_t se=textures+(uint32_t)(cf.tex*12);
            int lay[4][2]={};bool have=false;uint16_t sflags=0;
            for(uint32_t r2=0;r2<rooms && !have;++r2) {
                const uint32_t a2=table+88*r2;const unsigned n2=psx_mod_read_byte(a2+0x32);const uint32_t l2=psx_mod_read_word(a2+0x40);
                if(!n2 || l2<0x80010000u || l2>0x80200000u-n2*4 || (l2&3)) continue;
                for(unsigned i2=0;i2<n2 && !have;++i2) {
                    const uint32_t pc=psx_mod_read_word(l2+4*i2);
                    if(pc<0x80010000u || pc>0x801f0000u || (pc&3)) continue;
                    const unsigned cnt=psx_mod_read_half(pc+0x14);uint32_t cur=pc+psx_mod_read_word(pc+0x18);
                    if(!cnt || cnt>256 || cur<0x80010000u || cur>0x801ffff0u) continue;
                    for(unsigned g=0;g<4 && !have;++g) {
                        const uint32_t hd=psx_mod_read_word(cur);cur+=4;const uint32_t ty=hd&0xffff,m=hd>>16;
                        if((ty!=0x60 && ty!=0x61) || !m || m>4096) break;
                        for(uint32_t k=0;k<m;++k,cur+=8) {
                            if(ty!=0x61 || (int16_t)psx_mod_read_half(cur+4)!=cf.tex) continue;
                            const uint32_t word=psx_mod_read_word(cur);int bx[4],by[4],bz[4];bool ok2=true;
                            for(int j=0;j<4;++j) {const unsigned idx=(word>>(8*j))&0xff;if(idx>=cnt){ok2=false;break;}
                                const uint32_t w0=psx_mod_read_word(pc+0x1c+8*idx);bx[j]=w0&0xff;by[j]=(w0>>8)&0xff;bz[j]=(w0>>16)&0xff;}
                            if(!ok2 || by[0]!=by[1] || by[0]!=by[2] || by[0]!=by[3]) continue;
                            const int mx=std::min({bx[0],bx[1],bx[2],bx[3]}),mz=std::min({bz[0],bz[1],bz[2],bz[3]});
                            bool unit=true;for(int j=0;j<4;++j) {lay[j][0]=bx[j]-mx;lay[j][1]=bz[j]-mz;unit&=lay[j][0]<=1 && lay[j][1]<=1;}
                            // Facing down (y grows down): the first half's xz winding.
                            const int cr=(lay[1][0]-lay[0][0])*(lay[2][1]-lay[0][1])-(lay[1][1]-lay[0][1])*(lay[2][0]-lay[0][0]);
                            if(!unit || !cr) continue;
                            have=true;sflags=psx_mod_read_half(cur+6);
                        }
                    }
                }
            }
            const int src_cross=have?(lay[1][0]-lay[0][0])*(lay[2][1]-lay[0][1])-(lay[1][1]-lay[0][1])*(lay[2][0]-lay[0][0]):0;
            // The rim: this room's unshared level edges at its top, as closed loops.
            std::vector<std::pair<P,P>> top_edges;
            for(size_t i=0;i<edges.size();) {
                size_t j=i+1;while(j<edges.size() && edges[j].a==edges[i].a && edges[j].b==edges[i].b) ++j;
                if(j==i+1 && edges[i].a.y==top && edges[i].b.y==top) top_edges.push_back({edges[i].a,edges[i].b});
                i=j;
            }
            std::vector<std::vector<P>> loops;std::vector<bool> taken(top_edges.size(),false);
            for(size_t s0=0;s0<top_edges.size();++s0) {
                if(taken[s0]) continue;
                std::vector<P> ring{top_edges[s0].first};P at=top_edges[s0].second;taken[s0]=true;bool closed=false;
                for(unsigned guard=0;guard<256;++guard) {
                    if(at==ring[0]) {closed=true;break;}
                    ring.push_back(at);size_t nx=top_edges.size();unsigned deg=0;
                    for(size_t k=0;k<top_edges.size();++k) if(!taken[k] && (top_edges[k].first==at || top_edges[k].second==at)) {++deg;nx=k;}
                    if(deg!=1) break;
                    taken[nx]=true;at=top_edges[nx].first==at?top_edges[nx].second:top_edges[nx].first;
                }
                if(closed && ring.size()>=3) loops.push_back(ring);
            }
            size_t outer=loops.size();double best=0;
            auto area=[](const std::vector<P>& L){double a=0;for(size_t i=0,j=L.size()-1;i<L.size();j=i++) a+=(double)L[j].x*L[i].z-(double)L[i].x*L[j].z;return std::fabs(a)/2;};
            for(size_t k=0;k<loops.size();++k) if(area(loops[k])>best) {best=area(loops[k]);outer=k;}
            bool grid=outer<loops.size() && have;
            if(grid) for(const P& q:loops[outer]) grid&=(q.x-org[0])%1024==0 && (q.z-org[2])%1024==0 && (q.y-org[1])%128==0;
            if(!grid) {if(trace) std::fprintf(stderr,"[TTK sky] D18E level %u room %u: no on-grid open top%s, left open\n",level,r,have?"":" (no source face)");continue;}
            const std::vector<P>& ring=loops[outer];
            // Inside or on the rim (x, z), with the boundary counted as inside.
            auto on_seg=[](const P& u,const P& w,double px,double pz){
                const double cr=(w.x-u.x)*(pz-u.z)-(w.z-u.z)*(px-u.x);
                return std::fabs(cr)<1e-6 && px>=std::min(u.x,w.x)-1e-6 && px<=std::max(u.x,w.x)+1e-6 && pz>=std::min(u.z,w.z)-1e-6 && pz<=std::max(u.z,w.z)+1e-6;};
            auto inside=[&](const std::vector<P>& L,double px,double pz,bool edge_in){bool in=false;
                for(size_t a2=0,b2=L.size()-1;a2<L.size();b2=a2++) {
                    const P& u=L[a2];const P& w=L[b2];
                    if(on_seg(u,w,px,pz)) return edge_in;
                    if((u.z>pz)!=(w.z>pz) && px<(double)(w.x-u.x)*(pz-u.z)/(double)(w.z-u.z)+u.x) in=!in;}
                return in;};
            int32_t lo2[2]={INT32_MAX,INT32_MAX},hi2[2]={INT32_MIN,INT32_MIN};
            for(const P& q:ring) {lo2[0]=std::min(lo2[0],q.x);hi2[0]=std::max(hi2[0],q.x);lo2[1]=std::min(lo2[1],q.z);hi2[1]=std::max(hi2[1],q.z);}
            CeilPending cp{};cp.room=r;std::copy(org,org+3,cp.org);cp.header_from=first_piece;
            std::map<P,unsigned> index;
            auto vert=[&](int32_t x,int32_t z)->unsigned{const P q{x,top,z};auto it=index.find(q);if(it!=index.end()) return it->second;
                const unsigned k=(unsigned)cp.verts.size();index[q]=k;cp.verts.push_back(q);return k;};
            // The texels the source entry puts at a cell corner (ax, az).
            const uint32_t s1=psx_mod_read_word(se),s2=psx_mod_read_word(se+4),s3=psx_mod_read_word(se+8);
            const uint32_t suv[4]={s1&0xffff,s2&0xffff,s3&0xffff,s3>>16},sclut=s1>>16,spage=s2>>16;
            auto uv_at=[&](int ax,int az)->uint32_t{for(int j=0;j<4;++j) if(lay[j][0]==ax && lay[j][1]==az) return suv[j];return 0;};
            unsigned skipped=0;
            for(int32_t x=lo2[0];x<hi2[0];x+=1024) for(int32_t z=lo2[1];z<hi2[1];z+=1024) {
                const double cx=x+512.0,cz=z+512.0;
                // A smaller loop round this cell (a column going on up): left open.
                bool column=false;
                for(size_t k=0;k<loops.size() && !column;++k) if(k!=outer && inside(loops[k],cx,cz,false)) column=true;
                if(column) {++skipped;continue;}
                bool in[4];int count=0;const int ca[4][2]={{0,0},{1,0},{0,1},{1,1}};
                for(int j=0;j<4;++j) {in[j]=inside(ring,x+1024.0*ca[j][0],z+1024.0*ca[j][1],true);count+=in[j];}
                if(count==4 && inside(ring,cx,cz,false)) {
                    std::array<uint8_t,4> qd{};for(int j=0;j<4;++j) qd[j]=(uint8_t)vert(x+1024*lay[j][0],z+1024*lay[j][1]);
                    cp.quads.push_back(qd);cp.qtex.push_back(cf.tex);cp.qflags.push_back(sflags);
                } else if(count==3) {
                    // The inner half of a cell cut on its diagonal.
                    int c3[3],m=0;for(int j=0;j<4;++j) if(in[j]) c3[m++]=j;
                    const double tx=(ca[c3[0]][0]+ca[c3[1]][0]+ca[c3[2]][0])/3.0,tz=(ca[c3[0]][1]+ca[c3[1]][1]+ca[c3[2]][1])/3.0;
                    if(!inside(ring,x+1024*tx,z+1024*tz,false)) continue;
                    int cr=(ca[c3[1]][0]-ca[c3[0]][0])*(ca[c3[2]][1]-ca[c3[0]][1])-(ca[c3[1]][1]-ca[c3[0]][1])*(ca[c3[2]][0]-ca[c3[0]][0]);
                    if((cr>0)!=(src_cross>0)) std::swap(c3[1],c3[2]);
                    CeilPending::Half hf{};
                    for(int rot=0;rot<3;++rot) {
                        const int o[3]={c3[rot],c3[(rot+1)%3],c3[(rot+2)%3]};
                        for(int k=0;k<3;++k) {hf.want[rot][k]=uv_at(ca[o[k]][0],ca[o[k]][1]);hf.order[rot][k]=(uint8_t)vert(x+1024*ca[o[k]][0],z+1024*ca[o[k]][1]);}
                    }
                    cp.halves.push_back(hf);
                }
            }
            if(cp.verts.size()+2>256 || cp.quads.empty()) {if(trace) std::fprintf(stderr,"[TTK sky] D18E level %u room %u: %zu corners, left open\n",level,r,cp.verts.size());continue;}
            // Paint: the room's own vertex at a rim corner, the rim's mean elsewhere.
            uint32_t sum[3]={0,0,0},nsum=0;
            for(const P& q:ring) for(const auto& pc:colour) if(pc.first==q) {for(int k=0;k<3;++k) sum[k]+=(pc.second>>(8*k))&0xff;++nsum;break;}
            const uint32_t mean=nsum?(sum[0]/nsum)|(sum[1]/nsum)<<8|(sum[2]/nsum)<<16:0x232323u;
            for(const P& q:cp.verts) {uint32_t c=mean;for(const auto& pc:colour) if(pc.first==q) {c=pc.second;break;}cp.rgb.push_back(c);}
            cp.clut=sclut;cp.page=spage;cp.flags=sflags;cp.y=top;cp.columns=skipped;cp.tex=cf.tex;
            ceil_pending.push_back(std::move(cp));
        }
        if(!caps_on || !gaps) continue;
        // Roof gaps: closed loops of the open edges (every corner on two of them).
        std::vector<bool> used(open.size(),false);
        for(size_t s0=0;s0<open.size();++s0) {
            if(used[s0]) continue;
            std::vector<P> ring{open[s0].a};std::vector<size_t> loop{s0};used[s0]=true;
            P at=open[s0].b;bool closed=false;
            for(unsigned guard=0;guard<16;++guard) {
                if(at==ring[0]) {closed=true;break;}
                ring.push_back(at);
                size_t next=open.size();unsigned degree=0;
                for(size_t k=0;k<open.size();++k) if(!used[k] && (open[k].a==at || open[k].b==at)) {++degree;next=k;}
                if(degree!=1) break;
                used[next]=true;loop.push_back(next);at=open[next].a==at?open[next].b:open[next].a;
            }
            if(!closed || ring.size()<3) continue;
            int32_t lo[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi[3]={INT32_MIN,INT32_MIN,INT32_MIN};double my=0;bool grid=true;
            for(const P& q:ring) {
                const int32_t v[3]={q.x,q.y,q.z};
                for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],v[k]);hi[k]=std::max(hi[k],v[k]);}
                grid&=(q.x-org[0])%1024==0 && (q.z-org[2])%1024==0 && (q.y-org[1])%128==0;my+=q.y;
            }
            my/=ring.size();
            const bool roof=grid && hi[1]-lo[1]<=1024 && hi[0]-lo[0]>=1024 && hi[2]-lo[2]>=1024 && my<=top+0.25*(bottom-top);
            // The missing grid point: the ring's middle, snapped; every corner within one tile of it.
            const int32_t cx=org[0]+(int32_t)std::lround(((hi[0]+lo[0])/2.0-org[0])/1024.0)*1024,cz=org[2]+(int32_t)std::lround(((hi[2]+lo[2])/2.0-org[2])/1024.0)*1024;
            bool ring_ok=roof;
            for(const P& q:ring) ring_ok&=std::abs(q.x-cx)<=1024 && std::abs(q.z-cz)<=1024 && !(q.x==cx && q.z==cz);
            if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: open loop of %zu edges, x %d..%d y %d..%d z %d..%d: %s\n",level,r,ring.size(),lo[0],hi[0],lo[1],hi[1],lo[2],hi[2],
                                   ring_ok?"a roof gap, capped":roof?"a roof gap, not round one grid point (left open)":"not a roof gap");
            if(!ring_ok && roof && hi[1]==lo[1]) {
                // Point in the ring (x, z), the cell centers.
                auto inside=[&](double px,double pz){bool in=false;for(size_t a2=0,b2=ring.size()-1;a2<ring.size();b2=a2++){
                    const P& u=ring[a2];const P& w=ring[b2];
                    if((u.z>pz)!=(w.z>pz) && px<(double)(w.x-u.x)*(pz-u.z)/(double)(w.z-u.z)+u.x) in=!in;}return in;};
                TilePending tp{};tp.room=r;std::copy(org,org+3,tp.org);tp.header_from=first_piece;bool tiles_ok=true;
                for(size_t e:loop) tp.rim.push_back({open[e].a,open[e].b});
                for(int32_t x=lo[0];x<hi[0] && tiles_ok;x+=1024) for(int32_t z=lo[2];z<hi[2] && tiles_ok;z+=1024) {
                    if(!inside(x+512.0,z+512.0)) continue;
                    // A ring edge on this cell's border, and the whole-tile quad across it.
                    bool got=false;
                    for(size_t e=0;e<loop.size() && !got;++e) {
                        const Edge& oe=open[loop[e]];
                        const bool on_x=(oe.a.x==oe.b.x) && (oe.a.x==x || oe.a.x==x+1024) && std::min(oe.a.z,oe.b.z)>=z && std::max(oe.a.z,oe.b.z)<=z+1024;
                        const bool on_z=(oe.a.z==oe.b.z) && (oe.a.z==z || oe.a.z==z+1024) && std::min(oe.a.x,oe.b.x)>=x && std::max(oe.a.x,oe.b.x)<=x+1024;
                        if(!on_x && !on_z) continue;
                        const unsigned fi=oe.face;
                        if(corners[fi]!=4) continue;
                        int32_t fx0=INT32_MAX,fx1=INT32_MIN,fz0=INT32_MAX,fz1=INT32_MIN;bool flat=true;
                        for(unsigned k=0;k<4;++k) {fx0=std::min(fx0,faces[fi][k].x);fx1=std::max(fx1,faces[fi][k].x);fz0=std::min(fz0,faces[fi][k].z);fz1=std::max(fz1,faces[fi][k].z);flat&=faces[fi][k].y==lo[1];}
                        if(!flat || fx1-fx0!=1024 || fz1-fz0!=1024) continue;
                        std::array<P,4> t{};std::array<uint32_t,4> c{};
                        for(unsigned k=0;k<4;++k) {
                            t[k]={faces[fi][k].x-fx0+x,faces[fi][k].y,faces[fi][k].z-fz0+z};
                            c[k]=0x808080;for(const auto& pc:colour) if(pc.first==faces[fi][k]) {c[k]=pc.second;break;}
                        }
                        tp.tiles.push_back(t);tp.tex.push_back(info[fi].tex);tp.flags.push_back((uint16_t)(info[fi].flags|0x200));tp.rgb.push_back(c);got=true;
                    }
                    tiles_ok&=got;
                }
                if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: flat tile gap, %zu tiles %s\n",level,r,tp.tiles.size(),tiles_ok && !tp.tiles.empty()?"filled":"left open (no whole tile across an edge)");
                if(tiles_ok && !tp.tiles.empty()) tile_pending.push_back(tp);
                continue;
            }
            if(!ring_ok) continue;
            Pending pd{};pd.room=r;std::copy(org,org+3,pd.org);pd.ring=ring;pd.header_from=first_piece;
            for(size_t e:loop) pd.rim.push_back({open[e].a,open[e].b});
            for(size_t e=0;e<ring.size();++e) {
                const Edge& oe=open[loop[e]];   // edge ring[e] -> ring[e+1]
                pd.tex.push_back(info[oe.face].tex);pd.flags.push_back(info[oe.face].flags);
            }
            for(const P& q:ring) {uint32_t c=0x808080;for(const auto& pc:colour) if(pc.first==q) {c=pc.second;break;}pd.rgb.push_back(c);}
            pending.push_back(pd);
        }
    }
    // D22H5: drop the gaps that open into another room (see level_edges).
    if(!pending.empty() || !tile_pending.empty()) {
        std::sort(level_edges.begin(),level_edges.end(),[](const RoomEdge& x,const RoomEdge& y){return x.a<y.a || (x.a==y.a && (x.b<y.b || (x.b==y.b && x.room<y.room)));});
        auto passage=[&](uint32_t room,const std::vector<std::pair<P,P>>& rim)->bool{
            for(const auto& e:rim) {
                auto it=std::lower_bound(level_edges.begin(),level_edges.end(),e,[](const RoomEdge& x,const std::pair<P,P>& y){return x.a<y.first || (x.a==y.first && x.b<y.second);});
                for(;it!=level_edges.end() && it->a==e.first && it->b==e.second;++it) if(it->room!=room) {
                    if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: gap rim shared with room %u: a passage, left open\n",level,room,it->room);
                    return true;
                }
            }
            return false;
        };
        pending.erase(std::remove_if(pending.begin(),pending.end(),[&](const Pending& pd){return passage(pd.room,pd.rim);}),pending.end());
        tile_pending.erase(std::remove_if(tile_pending.begin(),tile_pending.end(),[&](const TilePending& tp){return passage(tp.room,tp.rim);}),tile_pending.end());
    }
    tile_pending.insert(tile_pending.end(),reshaped.begin(),reshaped.end());
    tile_pending.insert(tile_pending.end(),strip_tiles.begin(),strip_tiles.end());   // D17CI
    // Build the caps (mod memory, kept for the level).
    uint32_t block_end=0x100;   // D18E: the end of what the builders below wrote
    for(const Pending& pd:pending) {
        const size_t nr=pd.ring.size();
        int64_t sy=0;for(const P& q:pd.ring) sy+=q.y;
        const int32_t cy=pd.org[1]+(int32_t)std::lround(((double)sy/nr-pd.org[1])/128.0)*128;
        int32_t cxz[2]={0,0};
        {   int32_t lo[2]={INT32_MAX,INT32_MAX},hi[2]={INT32_MIN,INT32_MIN};
            for(const P& q:pd.ring) {lo[0]=std::min(lo[0],q.x);hi[0]=std::max(hi[0],q.x);lo[1]=std::min(lo[1],q.z);hi[1]=std::max(hi[1],q.z);}
            cxz[0]=pd.org[0]+(int32_t)std::lround(((hi[0]+lo[0])/2.0-pd.org[0])/1024.0)*1024;
            cxz[1]=pd.org[2]+(int32_t)std::lround(((hi[1]+lo[1])/2.0-pd.org[2])/1024.0)*1024;}
        std::vector<P> verts=pd.ring;verts.push_back({cxz[0],cy,cxz[1]});
        std::vector<uint32_t> rgb=pd.rgb;
        {uint32_t s[3]={0,0,0};for(uint32_t c:pd.rgb) for(int k=0;k<3;++k) s[k]+=(c>>(8*k))&0xff;rgb.push_back((s[0]/nr)|(s[1]/nr)<<8|(s[2]/nr)<<16);}
        // Encode a corner (room-relative grid bytes); false when it does not decode back.
        auto encode=[&](const P& q,uint32_t& w0)->bool{
            const int32_t rx=q.x-pd.org[0],ry=q.y-pd.org[1],rz=q.z-pd.org[2];
            const uint32_t xb=((uint32_t)rx>>10)&0xff,yb=((uint32_t)ry>>7)&0xff,zb=((uint32_t)rz>>10)&0xff;
            w0=xb|yb<<8|zb<<16;
            return (int16_t)((xb<<10)&0xffff)==rx && (int16_t)((yb<<7)&0xffff)==ry && (int16_t)((zb<<10)&0xffff)==rz;
        };
        bool ok=true;std::vector<uint32_t> w0s;
        for(const P& q:verts) {uint32_t w;ok&=encode(q,w);w0s.push_back(w);}
        // Each triangle (center, ring[e], ring[e+1]) is three corners of one tile:
        // find a texture entry with the neighbor's page and palette whose first
        // three corners are the tile corners these take (any mirror of the tile).
        struct Tri {uint8_t i[3];int16_t tex;uint16_t flags;};
        std::vector<Tri> tris;
        const unsigned c=(unsigned)nr;
        for(size_t e=0;e<nr && ok;++e) {
            const unsigned vi[3]={c,(unsigned)e,(unsigned)((e+1)%nr)};
            const int16_t nt=pd.tex[e];
            const uint32_t ne=textures+(uint32_t)(nt*12);
            const uint32_t n1=psx_mod_read_word(ne),n2=psx_mod_read_word(ne+4),n3=psx_mod_read_word(ne+8);
            const uint32_t clut=n1>>16,page=n2>>16,nuv[4]={n1&0xffff,n2&0xffff,n3&0xffff,n3>>16};
            int umin=255,umax=0,vmin=255,vmax=0;
            for(int q3=0;q3<3;++q3) {const uint32_t q=nuv[q3];   // a triangle's entry has no fourth corner (0)
                umin=std::min<int>(umin,q&0xff);umax=std::max<int>(umax,q&0xff);vmin=std::min<int>(vmin,q>>8);vmax=std::max<int>(vmax,q>>8);}
            int32_t tx0=INT32_MAX,tz0=INT32_MAX;for(unsigned k:vi) {tx0=std::min(tx0,verts[k].x);tz0=std::min(tz0,verts[k].z);}
            bool found=false;Tri t{};
            for(int variant=0;variant<8 && !found;++variant) {
                uint32_t want[3];
                for(int k=0;k<3;++k) {
                    int ax=(verts[vi[k]].x-tx0)/1024,az=(verts[vi[k]].z-tz0)/1024;   // 0 or 1
                    if(variant&4) std::swap(ax,az);
                    if(variant&1) ax^=1;
                    if(variant&2) az^=1;
                    want[k]=(uint32_t)(ax?umax:umin)|(uint32_t)(az?vmax:vmin)<<8;
                }
                static const int perm[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
                for(int16_t cand:level_tex) {
                    const uint32_t ce=textures+(uint32_t)(cand*12);
                    const uint32_t c1=psx_mod_read_word(ce),c2=psx_mod_read_word(ce+4),c3=psx_mod_read_word(ce+8);
                    if((c1>>16)!=clut || (c2>>16)!=page) continue;
                    const uint32_t cuv[3]={c1&0xffff,c2&0xffff,c3&0xffff};
                    // Within 2 texels: tiles are painted 0..62 or 0..63 wide.
                    auto near=[](uint32_t x,uint32_t y){return std::abs((int)(x&0xff)-(int)(y&0xff))<=2 && std::abs((int)(x>>8)-(int)(y>>8))<=2;};
                    for(const auto& pm:perm) if(near(cuv[0],want[pm[0]]) && near(cuv[1],want[pm[1]]) && near(cuv[2],want[pm[2]])) {
                        for(int k=0;k<3;++k) t.i[k]=(uint8_t)vi[pm[k]];
                        t.tex=cand;t.flags=(uint16_t)(pd.flags[e]|0x200);found=true;break;
                    }
                    if(found) break;
                }
            }
            if(!found) {ok=false;if(trace) std::fprintf(stderr,"[TTK sky] room %u cap: no texture entry fits the tile of edge %zu (texture %d: page %x clut %x uv %04x %04x %04x %04x; corners %d,%d %d,%d %d,%d)\n",
                pd.room,e,nt,page,clut,nuv[0],nuv[1],nuv[2],nuv[3],verts[vi[0]].x,verts[vi[0]].z,verts[vi[1]].x,verts[vi[1]].z,verts[vi[2]].x,verts[vi[2]].z);break;}
            tris.push_back(t);
        }
        if(!ok) continue;
        // The piece: header from one of the room's own pieces, bounds, corners
        // (two spare records: the vertex pass reads in threes), the list.
        const unsigned nv=(unsigned)verts.size(),read_v=(nv+2)/3*3;
        const uint32_t list_off=(0x1c+8*read_v+15)&~15u,bytes=list_off+4+8*(uint32_t)tris.size()+4;
        static uint32_t cap_used=0;
        if(caps.empty()) cap_used=0x100;
        if(caps.size()>=roof_cap_table_max || cap_used+bytes>roof_cap_block_size) break;
        const uint32_t piece=roof_cap_block+cap_used;cap_used+=(bytes+15)&~15u;block_end=std::max(block_end,cap_used);
        for(uint32_t k=0;k<0x1c;k+=4) psx_mod_write_word(piece+k,pd.header_from?psx_mod_read_word(pd.header_from+k):0);
        int32_t lo[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi[3]={INT32_MIN,INT32_MIN,INT32_MIN};
        for(const P& q:verts) {const int32_t v[3]={q.x-pd.org[0],q.y-pd.org[1],q.z-pd.org[2]};for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],v[k]);hi[k]=std::max(hi[k],v[k]);}}
        for(int k=0;k<3;++k) {psx_mod_write_half(piece+4+2*k,(uint16_t)(int16_t)lo[k]);psx_mod_write_half(piece+12+2*k,(uint16_t)(int16_t)hi[k]);}
        psx_mod_write_half(piece+0x14,(uint16_t)nv);psx_mod_write_word(piece+0x18,list_off);
        for(unsigned k=0;k<read_v;++k) {
            const unsigned src=k<nv?k:nv-1;
            psx_mod_write_word(piece+0x1c+8*k,w0s[src]);psx_mod_write_word(piece+0x20+8*k,rgb[src]);
        }
        uint32_t cur=piece+list_off;
        psx_mod_write_word(cur,0x60u|(uint32_t)tris.size()<<16);cur+=4;
        for(const Tri& t:tris) {
            psx_mod_write_word(cur,t.i[0]|t.i[1]<<8|t.i[2]<<16);psx_mod_write_half(cur+4,(uint16_t)t.tex);psx_mod_write_half(cur+6,t.flags);cur+=8;
        }
        psx_mod_write_word(cur,0xffu);
        caps.push_back({pd.room,piece});
        if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: roof gap capped (%u corners, %zu triangles, piece %08x)\n",level,pd.room,nv,tris.size(),piece);
    }
    uint32_t tiles_end=0;
    for(const TilePending& tp:tile_pending) {
        const unsigned nt=(unsigned)tp.tiles.size(),nv=4*nt,read_v=(nv+2)/3*3;
        if(nv+2>256) {if(trace) std::fprintf(stderr,"[TTK sky] room %u: %u tiles is over one piece's corner bytes, left as built\n",tp.room,nt);continue;}
        auto encode=[&](const P& q,uint32_t& w0)->bool{
            const int32_t rx=q.x-tp.org[0],ry=q.y-tp.org[1],rz=q.z-tp.org[2];
            const uint32_t xb=((uint32_t)rx>>10)&0xff,yb=((uint32_t)ry>>7)&0xff,zb=((uint32_t)rz>>10)&0xff;
            w0=xb|yb<<8|zb<<16;
            return (int16_t)((xb<<10)&0xffff)==rx && (int16_t)((yb<<7)&0xffff)==ry && (int16_t)((zb<<10)&0xffff)==rz;
        };
        std::vector<uint32_t> w0s,rgbs;bool ok=true;
        for(unsigned t=0;t<nt;++t) for(unsigned k=0;k<4;++k) {uint32_t w;ok&=encode(tp.tiles[t][k],w);w0s.push_back(w);rgbs.push_back(tp.rgb[t][k]);}
        if(!ok) {if(trace) std::fprintf(stderr,"[TTK sky] room %u tile cap: a corner off the room grid\n",tp.room);continue;}
        const uint32_t list_off=(0x1c+8*read_v+15)&~15u,bytes=list_off+4+8*nt+4;
        static uint32_t tile_used_note=0;(void)tile_used_note;
        // D17BQ: a rebuilt roof is a large piece; the next one starts after its real end.
        uint32_t used_now=0x100;for(const auto& cp:caps) used_now=std::max(used_now,cp.second-roof_cap_block+0x400u);
        used_now=std::max(used_now,tiles_end);
        if(caps.size()>=roof_cap_table_max || used_now+bytes>roof_cap_block_size) break;
        const uint32_t piece=roof_cap_block+(caps.empty()?0x100u:used_now);
        for(uint32_t k=0;k<0x1c;k+=4) psx_mod_write_word(piece+k,tp.header_from?psx_mod_read_word(tp.header_from+k):0);
        int32_t lo3[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi3[3]={INT32_MIN,INT32_MIN,INT32_MIN};
        for(const auto& t:tp.tiles) for(const P& q:t) {const int32_t v[3]={q.x-tp.org[0],q.y-tp.org[1],q.z-tp.org[2]};for(int k=0;k<3;++k) {lo3[k]=std::min(lo3[k],v[k]);hi3[k]=std::max(hi3[k],v[k]);}}
        for(int k=0;k<3;++k) {psx_mod_write_half(piece+4+2*k,(uint16_t)(int16_t)lo3[k]);psx_mod_write_half(piece+12+2*k,(uint16_t)(int16_t)hi3[k]);}
        psx_mod_write_half(piece+0x14,(uint16_t)nv);psx_mod_write_word(piece+0x18,list_off);
        for(unsigned k=0;k<read_v;++k) {const unsigned src=k<nv?k:nv-1;psx_mod_write_word(piece+0x1c+8*k,w0s[src]);psx_mod_write_word(piece+0x20+8*k,rgbs[src]);}
        uint32_t cur=piece+list_off;
        psx_mod_write_word(cur,0x61u|nt<<16);cur+=4;
        for(unsigned t=0;t<nt;++t) {
            const unsigned b=4*t;
            psx_mod_write_word(cur,b|(b+1)<<8|(b+2)<<16|(b+3)<<24);psx_mod_write_half(cur+4,(uint16_t)tp.tex[t]);psx_mod_write_half(cur+6,tp.flags[t]);cur+=8;
        }
        psx_mod_write_word(cur,0xffu);
        tiles_end=(piece-roof_cap_block+bytes+15)&~15u;block_end=std::max(block_end,tiles_end);
        caps.push_back({tp.room,piece});
        if(trace) std::fprintf(stderr,"[TTK sky] level %u room %u: tile gap filled (%u tiles, piece %08x)\n",level,tp.room,nt,piece);
    }
    // D18E: the ceilings, each one piece of its room.
    for(CeilPending& cp:ceil_pending) {
        unsigned missing=0;
        for(const auto& hf:cp.halves) {
            bool found=false;
            for(int rot=0;rot<3 && !found;++rot) for(int16_t cand:level_tex) {
                const uint32_t ce=textures+(uint32_t)(cand*12);
                const uint32_t c1=psx_mod_read_word(ce),c2=psx_mod_read_word(ce+4),c3=psx_mod_read_word(ce+8);
                if((c1>>16)!=cp.clut || (c2>>16)!=cp.page) continue;
                const uint32_t cuv[3]={c1&0xffff,c2&0xffff,c3&0xffff};
                auto near=[](uint32_t p1,uint32_t p2){return std::abs((int)(p1&0xff)-(int)(p2&0xff))<=2 && std::abs((int)(p1>>8)-(int)(p2>>8))<=2;};
                if(near(cuv[0],hf.want[rot][0]) && near(cuv[1],hf.want[rot][1]) && near(cuv[2],hf.want[rot][2])) {
                    cp.tris.push_back(hf.order[rot]);cp.ttex.push_back(cand);cp.tflags.push_back(cp.flags);found=true;break;
                }
            }
            missing+=!found;
        }
        auto encode=[&](const P& q,uint32_t& w0)->bool{
            const int32_t rx=q.x-cp.org[0],ry=q.y-cp.org[1],rz=q.z-cp.org[2];
            const uint32_t xb=((uint32_t)rx>>10)&0xff,yb=((uint32_t)ry>>7)&0xff,zb=((uint32_t)rz>>10)&0xff;
            w0=xb|yb<<8|zb<<16;
            return (int16_t)((xb<<10)&0xffff)==rx && (int16_t)((yb<<7)&0xffff)==ry && (int16_t)((zb<<10)&0xffff)==rz;
        };
        const unsigned nv=(unsigned)cp.verts.size(),read_v=(nv+2)/3*3,nq=(unsigned)cp.quads.size(),nt=(unsigned)cp.tris.size();
        std::vector<uint32_t> w0s;bool ok=true;
        for(const P& q:cp.verts) {uint32_t w;ok&=encode(q,w);w0s.push_back(w);}
        const uint32_t list_off=(0x1c+8*read_v+15)&~15u,bytes=list_off+4+8*nq+(nt?4+8*nt:0)+4;
        if(!ok || caps.size()>=roof_cap_table_max || block_end+bytes>roof_cap_block_size) {
            if(trace) std::fprintf(stderr,"[TTK sky] D18E level %u room %u: ceiling not built (%s)\n",level,cp.room,ok?"cap block full":"a corner off the room grid");
            continue;
        }
        const uint32_t piece=roof_cap_block+block_end;block_end=(block_end+bytes+15)&~15u;
        for(uint32_t k=0;k<0x1c;k+=4) psx_mod_write_word(piece+k,cp.header_from?psx_mod_read_word(cp.header_from+k):0);
        int32_t lo3[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi3[3]={INT32_MIN,INT32_MIN,INT32_MIN};
        for(const P& q:cp.verts) {const int32_t v[3]={q.x-cp.org[0],q.y-cp.org[1],q.z-cp.org[2]};for(int k=0;k<3;++k) {lo3[k]=std::min(lo3[k],v[k]);hi3[k]=std::max(hi3[k],v[k]);}}
        for(int k=0;k<3;++k) {psx_mod_write_half(piece+4+2*k,(uint16_t)(int16_t)lo3[k]);psx_mod_write_half(piece+12+2*k,(uint16_t)(int16_t)hi3[k]);}
        psx_mod_write_half(piece+0x14,(uint16_t)read_v);psx_mod_write_word(piece+0x18,list_off);
        for(unsigned k=0;k<read_v;++k) {const unsigned src=k<nv?k:nv-1;psx_mod_write_word(piece+0x1c+8*k,w0s[src]);psx_mod_write_word(piece+0x20+8*k,cp.rgb[src]);}
        uint32_t cur=piece+list_off;
        psx_mod_write_word(cur,0x61u|nq<<16);cur+=4;
        for(unsigned t=0;t<nq;++t) {
            const auto& q=cp.quads[t];
            psx_mod_write_word(cur,q[0]|q[1]<<8|q[2]<<16|(uint32_t)q[3]<<24);psx_mod_write_half(cur+4,(uint16_t)cp.qtex[t]);psx_mod_write_half(cur+6,cp.qflags[t]);cur+=8;
        }
        if(nt) {
            psx_mod_write_word(cur,0x60u|nt<<16);cur+=4;
            for(unsigned t=0;t<nt;++t) {
                const auto& q=cp.tris[t];
                psx_mod_write_word(cur,q[0]|q[1]<<8|q[2]<<16);psx_mod_write_half(cur+4,(uint16_t)cp.ttex[t]);psx_mod_write_half(cur+6,cp.tflags[t]);cur+=8;
            }
        }
        psx_mod_write_word(cur,0xffu);
        caps.push_back({cp.room,piece});
        if(trace) std::fprintf(stderr,"[TTK sky] D18E level %u room %u: ceiling at y %d, entry %d: %u tiles, %u halves, %u columns left open, %u halves without an entry (piece %08x)\n",
                               level,cp.room,cp.y,cp.tex,nq,nt,cp.columns,missing,piece);
    }
    // D45A: the exit tunnel, after every other builder.
    if(tunnel && build) if(const ExitTunnel* et=exit_tunnel_for(level)) build_exit_tunnel(*et,table,rooms,caps,block_end,trace);
    if(tunnel && build && hog_forecourt_level(level)) build_hog_forecourt(table,rooms,caps,block_end,trace);   // D45B
    if(build) {
        psx_mod_write_word(roof_cap_block+4,(uint32_t)caps.size());
        for(size_t i=0;i<caps.size();++i) {psx_mod_write_word(roof_cap_block+8+8*(uint32_t)i,caps[i].first);psx_mod_write_word(roof_cap_block+12+8*(uint32_t)i,caps[i].second);}
        psx_mod_write_word(roof_cap_block,level);
    }
    if(trace) {
        unsigned k=0;for(uint8_t v:shaft_rooms) k+=v;
        std::fprintf(stderr,"[TTK sky] level %u: %u rooms with an open shaft top, %zu roof gaps capped (%.2f ms)\n",level,k,caps.size(),
                     std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
    }
}
// Is a room with a shaft top shown (by the host's walk, or the game's own
// portal walk bitset 0x800e1f10 when the host did not walk: Classic)?
bool shaft_shown() {
    static const bool trace=std::getenv("DNTTK_SKY_SHAFT_TRACE")!=nullptr;
    static unsigned last=~0u;
    for(uint32_t r=0;r<shaft_rooms.size();++r) {
        if(!shaft_rooms[r]) continue;
        const unsigned how=host_visibility_room_shown(r)?1u:r<128 && ((psx_mod_read_word(0x800e1f10u+4u*(r>>5))>>(r&31))&1u)?2u:0u;
        if(how) {
            if(trace && last!=(r<<2|how)) {last=r<<2|how;std::fprintf(stderr,"[TTK sky] shaft room %u shown (%s)\n",r,how==1?"host walk":"game walk");}
            return true;
        }
    }
    if(trace && last!=0) {last=0;std::fprintf(stderr,"[TTK sky] no shaft room shown\n");}
    return false;
}
constexpr uint32_t level_index=0x800be570u,table_pointer=0x800ddb18u,players=0x800c27bcu;
// The routine's level words (note 92): fixed ring, slow band, backdrop, fill
// color, fast band. Duke Hill's values, read from LEVEL01 on a private run.
constexpr uint32_t sky_words[5]={0x800da344u,0x800da45cu,0x800da464u,0x800da468u,0x800da46cu};
constexpr uint32_t duke_hill_words[5]={0x612u,0x613u,0x611u,0x00661f29u,0x614u};
constexpr uint32_t first_id=0x611u,mesh_count=4;

// D61B: TIME TO KILL's sky (backdrop and cloud bands) for Modern 4, whose own
// bands load with unresolved textures; its words for the routine.
constexpr uint32_t modern_words[5]={0u,0x619u,0x61bu,0u,0x61au};
constexpr uint32_t modern_first=0x619u,modern_count=3;
struct BankRect {uint16_t x,y,w,h;std::vector<uint16_t> words;};
struct Pack {
    bool ok=false,modern_ok=false;
    uint32_t ids[mesh_count]={};
    std::vector<uint8_t> meshes[mesh_count];
    std::vector<uint16_t> vram;   // 1024x512, Duke Hill's x 512..1023
    std::vector<uint8_t> modern[modern_count];
    std::vector<BankRect> modern_rects;   // second-bank texels and CLUTs, x < 512
    // D17CE1: DUKE HILL's mountain ring for the lent sky's horizon, as a night
    // copy (its faces' CLUTs moved to night_clut_x/y rows of the bank) and the
    // source and bank CLUT words of each of its CLUTs.
    std::vector<uint8_t> night_ring;
    std::vector<std::pair<uint16_t,uint16_t>> night_cluts;
    // D17CE2: the city horizon (the ring on the skyline's tiles) and its
    // second-bank texels and CLUT.
    std::vector<uint8_t> city_ring;
    std::vector<BankRect> city_rects;
};
// D61B: hidden levels whose own sky layers load untextured (CLUT 0xffff on
// page 0x20, drawing the frame buffer: True Grit's striped band, Modern 4's
// magenta) draw a borrowed set whenever the game draws its sky: True Grit
// Duke Hill's (the same layer ids, the same Old West set), Modern 4 TIME TO
// KILL's (user 2026-11-26: borrow a modern sky).
struct Restored {uint32_t level;int set;};
constexpr Restored restored_skies[]={{4,0},{13,1}};
// D17CE: boss arenas that load no sky of their own (black above the walls)
// are lent one, drawn whenever the game draws its sky (user decision
// 2026-12-13: the Los Angeles sky, TIME TO KILL's set, for THE REAPER and
// MOLOCH THE GATEKEEPER; WING'ED DEATH has its own). The other candidate, the
// Old West sky (DUKE HILL's set 0), stays one switch away for an A/B look:
// DNTTK_BOSS_SKY=west (la, the default; off: black as the original).
// D18E: the challenge stages open to the sky in their era's set (user
// mapping 2026-12-14): E1C1 (21), E1C2 (22) and E3C2 (26) take the same Los
// Angeles night sky. Its horizon follows the stage's era (D17CE2,
// city_horizon_levels, user decision 2026-12-16): the city skyline on E1C1
// (Los Angeles), the night range on E1C2 (Old West) and E3C2 (Rome). E2C1 (23) and E2C2 (24) close
// their open tops with the stage's own wooden ceiling instead (ceiling_fills,
// user decision 2026-12-15); E3C1 (25) has no open ceiling.
constexpr Restored lent_skies[]={{27,1},{29,1},{21,1},{22,1},{26,1}};
int lent_sky_set(int planned) {
    const char* v=ttk_live_env("DNTTK_BOSS_SKY");
    if(v && !std::strcmp(v,"west")) return 0;
    if(v && !std::strcmp(v,"off")) return -1;
    return planned;
}
// D17CE1: a mountain horizon for the lent Los Angeles sky. TIME TO KILL's set
// selects no fixed horizon ring (its word 0x800da344 is zero), so the cloud
// bands end in a flat line above the arena walls, with the black fill below.
// The lent set takes DUKE HILL's ring (0x612, 36 FT4: the Old West range,
// y -83..0, its top on the bands' lowest ring at -83) in that slot, drawn by
// the routine's own fixed-ring path as on DUKE HILL. By night: its CLUTs are
// remapped to a moonlit ramp (each entry's brightness, relative to the CLUT's
// brightest, to the power night_gamma, times night_moon) written into the second bank at
// (night_clut_x, night_clut_y + k), beside the modern set's CLUTs; texels and
// UVs are DUKE HILL's own. Developer switch DNTTK_BOSS_HORIZON: night
// (default), day (the ring as on DUKE HILL), off (the flat line, as D17CE).
//
// D17CE2: the Los Angeles levels take the city skyline instead (the
// project's own band, recomp/assets/sky/la-skyline.png, on the same ring
// geometry; build_ttk_sky.py; user decision 2026-12-16): the lent sky of
// E1C1 (21) and MOLOCH THE GATEKEEPER (29, whose lair the cut MODERN 4 puts
// in Los Angeles), and TIME TO KILL (0), OBEY OR DIE (5) and PIG FACTORY (9),
// which draw their own Los Angeles sky with an empty ring slot: there the
// level's own bands stay and only the ring is added (ring_only). OPTIONS >
// ADVANCED > GRAPHICS > LA HORIZON (DNTTK_LA_HORIZON, read live): SKYLINE
// (default) or ORIGINAL, the Los Angeles sky as the game draws it (its bands
// end in a flat line; no ring). Developer switch DNTTK_BOSS_HORIZON: off,
// day and night apply to every lent sky and the city levels, city puts the
// skyline on every lent sky (A/B).
enum class Horizon {off,day,night,city};
constexpr uint32_t city_horizon_levels[]={0,5,9,21,29};
constexpr uint32_t ring_id=0x612u,lent_first=ring_id,lent_count=modern_first+modern_count-ring_id;
constexpr uint16_t night_clut_x=448,night_clut_y=413;   // free: the modern CLUTs end at y 412
constexpr float night_moon[3]={52.0f,50.0f,84.0f};   // the ramp's top, 8-bit RGB
constexpr float night_gamma=1.3f;   // deeper shadows down the slopes
float clut_lum(uint16_t c) {return 0.299f*(c&31)+0.587f*((c>>5)&31)+0.114f*((c>>10)&31);}
uint16_t night_word(uint16_t w,float top) {
    if(!(w&0x7fffu)) return w;   // clear (0) or opaque black (0x8000) as they are
    const float t=top>0?std::pow(std::min(1.0f,clut_lum(w)/top),night_gamma):0.0f;
    uint16_t out=w&0x8000u;
    for(int k=0;k<3;++k) out|=uint16_t(std::lround(night_moon[k]*t*31.0f/255.0f))<<(5*k);
    return out;
}
Pack pack;
Horizon lent_horizon(uint32_t level) {
    const char* v=ttk_live_env("DNTTK_BOSS_HORIZON");
    if(v && !std::strcmp(v,"off")) return Horizon::off;
    if(v && !std::strcmp(v,"day")) return Horizon::day;
    if(v && !std::strcmp(v,"night")) return Horizon::night;
    bool city=v && !std::strcmp(v,"city");
    for(uint32_t l:city_horizon_levels) city|=l==level;
    if(!city) return Horizon::night;
    const char* look=ttk_live_env("DNTTK_LA_HORIZON");
    if(look && !std::strcmp(look,"original")) return Horizon::off;
    return pack.city_ring.empty()?Horizon::off:Horizon::city;   // never the mountains on a city level
}
bool city_level(uint32_t level) {for(uint32_t l:city_horizon_levels) if(l==level) return true;return false;}
std::once_flag pack_once;

uint32_t rd32(const std::vector<uint8_t>& b,size_t o) {return b[o]|b[o+1]<<8|b[o+2]<<16|(uint32_t)b[o+3]<<24;}
uint32_t record_size(uint32_t type);
// A mesh blob as the pack stores it, with a valid polygon list.
bool mesh_valid(const std::vector<uint8_t>& m) {
    const uint32_t n=(uint32_t)m.size(),list=rd32(m,0x14);
    for(uint32_t at=list;;) {
        if(at+4>n) return false;
        const uint32_t header=rd32(m,at),type=header&0xffff,k=header>>16;at+=4;
        if(type==0xff) return true;
        const uint32_t size=record_size(type);
        if(!size || !k || at+k*size>n) return false;
        at+=k*size;
    }
}

// Object mesh records (near_clip.cpp object_record_size).
uint32_t record_size(uint32_t type) {
    switch(type) {
        case 0x20: case 0x28: return 8;
        case 0x30: case 0x38: return 12;
        case 0x24: case 0x2c: return 16;
        case 0x34: case 0x3c: return 20;
        default: return 0;
    }
}
void load_pack() {
    std::string path;
    if(const char* p=std::getenv("DNTTK_SKY_PACK")) path=p;
    else if(auto base=ttk_base_path()) {
        path=std::string(base)+"ttk-sky.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    } else return;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>1024*1024) return;
    std::vector<uint8_t> b(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(b.data()),b.size())) return;
    if(std::memcmp(b.data(),"TTKSKY1\0",8) || rd32(b,8)!=1 || rd32(b,12)!=mesh_count) return;
    size_t o=16;
    for(uint32_t i=0;i<mesh_count;++i) {
        if(o+8>b.size()) return;
        const uint32_t id=rd32(b,o),n=rd32(b,o+4);o+=8;
        if(id!=first_id+i || n<0x18 || n>0x4000 || o+n>b.size()) return;
        std::vector<uint8_t> m(b.begin()+o,b.begin()+o+n);o+=n;
        if(!mesh_valid(m)) return;
        pack.ids[i]=id;pack.meshes[i]=std::move(m);
    }
    constexpr size_t a_bytes=448*256*2,b_bytes=512*256*2;
    if(o+a_bytes+b_bytes>b.size()) return;
    pack.vram.assign(1024*512,0);
    for(int y=0;y<256;++y) {
        std::memcpy(&pack.vram[y*1024+512],&b[o+y*448*2],448*2);
        std::memcpy(&pack.vram[(256+y)*1024+512],&b[o+a_bytes+y*512*2],512*2);
    }
    o+=a_bytes+b_bytes;
    // D61B: the modern set (optional).
    auto modern=[&]()->bool{
        if(o+12>b.size() || std::memcmp(&b[o],"TTKSKYM1",8) || rd32(b,o+8)!=modern_count) return false;
        o+=12;
        for(uint32_t i=0;i<modern_count;++i) {
            if(o+8>b.size()) return false;
            const uint32_t id=rd32(b,o),n=rd32(b,o+4);o+=8;
            if(id!=modern_first+i || n<0x18 || n>0x4000 || o+n>b.size()) return false;
            pack.modern[i].assign(b.begin()+o,b.begin()+o+n);o+=n;
            if(!mesh_valid(pack.modern[i])) return false;
        }
        if(o+4>b.size()) return false;
        const uint32_t rects=rd32(b,o);o+=4;
        if(!rects || rects>4) return false;
        for(uint32_t r=0;r<rects;++r) {
            if(o+8>b.size()) return false;
            BankRect q;q.x=uint16_t(b[o]|b[o+1]<<8);q.y=uint16_t(b[o+2]|b[o+3]<<8);q.w=uint16_t(b[o+4]|b[o+5]<<8);q.h=uint16_t(b[o+6]|b[o+7]<<8);o+=8;
            const size_t words=size_t(q.w)*q.h;
            if(!q.w || !q.h || q.x+q.w>512 || q.y+q.h>512 || o+2*words>b.size()) return false;
            q.words.resize(words);
            for(size_t k=0;k<words;++k) q.words[k]=uint16_t(b[o+2*k]|b[o+2*k+1]<<8);
            o+=2*words;
            pack.modern_rects.push_back(std::move(q));
        }
        return o==b.size() || (o+8<=b.size() && !std::memcmp(&b[o],"TTKSKYC1",8));
    };
    // D17CE2: the city horizon (optional): the ring's bytes with its faces on
    // the skyline's tiles, then its bank rectangles (texels at x 192-255, y
    // 256-511, sixteen tiles; the CLUT at x 448, y 417).
    auto city=[&]()->bool{
        if(o+12>b.size() || std::memcmp(&b[o],"TTKSKYC1",8)) return false;
        const uint32_t n=rd32(b,o+8);o+=12;
        const auto& ring=pack.meshes[ring_id-first_id];
        if(n!=ring.size() || o+n>b.size()) return false;
        pack.city_ring.assign(b.begin()+o,b.begin()+o+n);o+=n;
        if(!mesh_valid(pack.city_ring)) return false;
        if(o+4>b.size()) return false;
        const uint32_t rects=rd32(b,o);o+=4;
        if(rects!=2) return false;
        for(uint32_t r=0;r<rects;++r) {
            if(o+8>b.size()) return false;
            BankRect q;q.x=uint16_t(b[o]|b[o+1]<<8);q.y=uint16_t(b[o+2]|b[o+3]<<8);q.w=uint16_t(b[o+4]|b[o+5]<<8);q.h=uint16_t(b[o+6]|b[o+7]<<8);o+=8;
            const size_t words=size_t(q.w)*q.h;
            // Only the bank's free areas: page 0x13 and the CLUT row.
            const bool texels=q.x>=192 && q.x+q.w<=256 && q.y>=256 && q.y+q.h<=512;
            const bool clut=q.x==448 && q.y==417 && q.w==16 && q.h==1;
            if(!(texels || clut) || o+2*words>b.size()) return false;
            q.words.resize(words);
            for(size_t k=0;k<words;++k) q.words[k]=uint16_t(b[o+2*k]|b[o+2*k+1]<<8);
            o+=2*words;
            pack.city_rects.push_back(std::move(q));
        }
        return o==b.size();
    };
    if(o!=b.size()) {
        pack.modern_ok=modern();
        if(!pack.modern_ok) {pack.modern_rects.clear();for(auto& m:pack.modern) m.clear();}
        if(pack.modern_ok && !city()) {pack.city_ring.clear();pack.city_rects.clear();}
    }
    // D17CE1: the night ring, its FT4 faces' CLUTs moved to the night rows.
    if(pack.modern_ok) {
        std::vector<uint8_t> ring=pack.meshes[ring_id-first_id];
        for(uint32_t at=rd32(ring,0x14);at+4<=ring.size();) {
            const uint32_t header=rd32(ring,at),type=header&0xffff,k=header>>16,size=record_size(type);at+=4;
            if(type==0xff || !size) break;
            for(uint32_t i=0;i<k && (type==0x2c || type==0x24);++i) {
                const uint32_t r=at+i*size+6;
                const uint16_t clut=uint16_t(ring[r]|ring[r+1]<<8);
                auto it=std::find_if(pack.night_cluts.begin(),pack.night_cluts.end(),[clut](const auto& c){return c.first==clut;});
                if(it==pack.night_cluts.end()) {
                    if(pack.night_cluts.size()>=4) {pack.night_cluts.clear();ring.clear();break;}
                    const uint16_t y=uint16_t(night_clut_y+pack.night_cluts.size());
                    pack.night_cluts.push_back({clut,uint16_t(y<<6|night_clut_x>>4)});
                    it=pack.night_cluts.end()-1;
                }
                ring[r]=uint8_t(it->second);ring[r+1]=uint8_t(it->second>>8);
            }
            if(ring.empty()) break;
            at+=k*size;
        }
        if(!ring.empty() && !pack.night_cluts.empty()) pack.night_ring=std::move(ring);
        else pack.night_cluts.clear();
    }
    pack.ok=true;
    std::fprintf(stderr,"[TTK sky] borrowed sky pack %s%s%s\n",path.c_str(),pack.modern_ok?" (with TIME TO KILL's sky)":"",pack.city_ring.empty()?"":" (with the city horizon)");
}
bool pack_ok() {std::call_once(pack_once,load_pack);return pack.ok;}

PSX_RL uint32_t copy=0;         // guest copy of the meshes (allocated live, never in a worker)
PSX_RL_COPY(copy)
PSX_RL uint32_t mesh_at[mesh_count]={};
PSX_RL_COPY(mesh_at)
PSX_RL uint32_t modern_table=0,modern_at[modern_count]={};   // D61B: the modern set, after Duke Hill's
PSX_RL_COPY(modern_table) PSX_RL_COPY(modern_at)
PSX_RL uint32_t lent_table=0,lent_ring=0;   // D17CE1: ids 0x612..0x61b (the ring, then the modern set)
PSX_RL_COPY(lent_table) PSX_RL_COPY(lent_ring)
PSX_RL bool injected=false;
PSX_RL_COPY(injected)
PSX_RL uint32_t saved[6];
PSX_RL_COPY(saved)
PSX_RL uint64_t injections=0;
PSX_RL_COPY(injections)

bool enabled() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_SKY_BORROW");return !(t && !std::strcmp(t,"0"));}();
    return on;
}
bool own_sky() {
    for(uint32_t a:sky_words) if(psx_mod_read_word(a)&(a==0x800da468u?0xffffffu:0xffffffffu)) return true;
    return false;
}
bool allocate() {
    if(copy) return true;
    if(psx_mod_replay_active()) return false;
    uint32_t bytes=0;
    for(uint32_t i=0;i<mesh_count;++i) {mesh_at[i]=bytes;bytes+=(uint32_t)(pack.meshes[i].size()+3)&~3u;}
    // D61B: the modern set's table (16 bytes) and meshes follow, when packed.
    const uint32_t modern_from=bytes;
    uint32_t modern_bytes=0;
    if(pack.modern_ok) {
        modern_bytes=16;
        for(uint32_t i=0;i<modern_count;++i) {modern_at[i]=modern_from+modern_bytes;modern_bytes+=(uint32_t)(pack.modern[i].size()+3)&~3u;}
    }
    // D17CE1: the lent sky's table and ring copy (inside the copy: borrowed).
    const uint32_t lent_from=bytes+modern_bytes;
    uint32_t lent_bytes=0;
    if(pack.modern_ok) lent_bytes=4*lent_count+((uint32_t)(pack.meshes[ring_id-first_id].size()+3)&~3u);
    // Table words for ids 0x611..0x614 first, then the meshes.
    copy=psx_mod_alloc_guest_memory(16+bytes+modern_bytes+lent_bytes,16);
    if(!copy) return false;
    for(auto& m:mesh_at) m+=copy+16;
    if(pack.modern_ok) {
        modern_table=copy+16+modern_from;
        for(auto& m:modern_at) m+=copy+16;
        lent_table=copy+16+lent_from;lent_ring=lent_table+4*lent_count;
    }
    sky_borrow_copy=copy;sky_borrow_copy_end=copy+16+bytes+modern_bytes+lent_bytes;
    return true;
}
// Rewritten on every use: a savestate load restores mod memory to the saved
// image, which may predate the copy.
// D61B: an open sky shows the cloud bands as the game draws them, a ring
// round the horizon under the plain backdrop; the cloud deck (D17AO1, the
// bands' second polygon group) is only for GOLD AND GUNS' skylights, which see
// straight up. Without it the list ends after the bands' own group.
void end_after_first_group(uint32_t at,const std::vector<uint8_t>& m) {
    const uint32_t list=rd32(m,0x14),header=rd32(m,list),size=record_size(header&0xffff);
    if(!size) return;
    const uint32_t next=list+4+size*(header>>16);
    if(next+4<=m.size() && (rd32(m,next)&0xffff)!=0xff) psx_mod_write_word(at+next,0xffu);
}
PSX_RL bool sky_open=false;   // this injection restores a level's own sky (no deck)
PSX_RL_COPY(sky_open)
void write_set(uint32_t table,const uint32_t* at_list,const uint32_t* ids,const std::vector<uint8_t>* meshes,uint32_t count) {
    for(uint32_t i=0;i<count;++i) {
        const auto& m=meshes[i];const uint32_t at=at_list[i];
        psx_mod_write_word(table+4*i,at);
        for(size_t o=0;o+4<=m.size();o+=4) psx_mod_write_word(at+(uint32_t)o,rd32(m,o));
        for(size_t o=m.size()&~size_t(3);o<m.size();++o) psx_mod_write_byte(at+(uint32_t)o,m[o]);
        psx_mod_write_half(at,(uint16_t)ids[i]);
        psx_mod_write_word(at+0xc,0);
        for(uint32_t f:{0x8u,0x10u,0x14u}) psx_mod_write_word(at+f,at+rd32(m,f));
        if(sky_open && (ids[i]==0x613u || ids[i]==0x614u)) end_after_first_group(at,m);
    }
}
const std::vector<uint8_t>* ring_mesh(Horizon horizon) {
    return horizon==Horizon::night?&pack.night_ring:horizon==Horizon::city?&pack.city_ring:&pack.meshes[ring_id-first_id];
}
void write_copy(int set,Horizon horizon) {
    if(set==1) {
        const uint32_t ids[modern_count]={modern_first,modern_first+1,modern_first+2};
        write_set(modern_table,modern_at,ids,pack.modern,modern_count);
        if(horizon!=Horizon::off) {   // D17CE1: the ring, and a table for 0x612..0x61b
            const uint32_t id=ring_id;
            write_set(lent_table,&lent_ring,&id,ring_mesh(horizon),1);
            for(uint32_t i=1;i<lent_count;++i)
                psx_mod_write_word(lent_table+4*i,lent_first+i>=modern_first?modern_at[lent_first+i-modern_first]:0u);
        }
    } else write_set(copy,mesh_at,pack.ids,pack.meshes,mesh_count);
}
// D61B: the level's own cloud band has textured faces and every one names
// CLUT 0xffff (the model loader found no texture for it).
bool own_bands_unresolved() {
    const uint32_t id=psx_mod_read_word(0x800da45cu),table=psx_mod_read_word(table_pointer);
    if(!id || id>=4096 || table<0x80010000u || table>0x801f0000u) return false;
    const uint32_t mesh=psx_mod_read_word(table+4*id);
    if(mesh<0x80010000u || mesh>0x801f0000u || (mesh&3)) return false;
    uint32_t cur=psx_mod_read_word(mesh+0x14);
    if(cur<0x80010000u || cur>0x801f0000u || (cur&3)) return false;
    unsigned textured=0;
    for(unsigned guard=0;guard<16;++guard) {
        const uint32_t header=psx_mod_read_word(cur);cur+=4;
        const uint32_t type=header&0xffff,n=header>>16,size=record_size(type);
        if(type==0xff) return textured>0;
        if(!size || !n || n>1024) return false;
        if(type==0x24 || type==0x2c)
            for(uint32_t k=0;k<n;++k,++textured) if((psx_mod_read_word(cur+size*k+4)>>16)!=0xffffu) return false;
        cur+=n*size;
    }
    return false;
}
PSX_RL int active_set=0;
PSX_RL_COPY(active_set)
PSX_RL bool ring_only=false;   // D17CE2: the level's own sky, with the city ring added
PSX_RL_COPY(ring_only)
PSX_RL_OBJ Horizon active_horizon=Horizon::off;   // D17CE1: a lent sky's horizon this composition
PSX_RL_COPY(active_horizon)
// D17CD: in a level with a painted sky the routine runs only where the
// composition sees the opening, in the render workers (Polymorph's host
// walk), whose RAM is thrown away: the live sky phase counter 0x800c0c64
// never moved, so the borrowed clouds stood still. After a live composition
// that did not run the routine, the counter advances as the routine's own
// first lines do (0x80038908-0x80038934: unless the halves 0x800be568 or
// 0x800d2540 are set, add the game delta 0x800d21fc). Nothing but that
// routine reads it (note 92).
PSX_RL bool live_ran=false;
PSX_RL_COPY(live_ran)
void advance_sky_phase() {
    if(psx_mod_read_half(0x800be568u) || psx_mod_read_half(0x800d2540u)) return;
    psx_mod_write_word(0x800c0c64u,psx_mod_read_word(0x800c0c64u)+psx_mod_read_word(0x800d21fcu));
}
void restore() {
    if(!injected) return;
    for(int i=0;i<5;++i) psx_mod_write_word(sky_words[i],saved[i]);
    psx_mod_write_word(table_pointer,saved[5]);
    injected=false;
}

#include "grille_bands.inc"   // D17BW
PSX_RL bool ring_hidden=false; PSX_RL_COPY(ring_hidden)
PSX_RL uint32_t ring_saved=0;   // D17CE2: the full map's ring word
PSX_RL_COPY(ring_saved)
void inject(CPUState* cpu);

void hook(CPUState* cpu,uint32_t address) {
    forecourt_court();disc_palettes_load();   // before anything of the first composition is drawn
    if(address==0x80026164u) {
        restore();
        // D17BP: the roof caps' block, on the first live frame (no worker forked yet).
        if(!roof_cap_block && !psx_mod_replay_active() && input_modernized()) {
            roof_cap_block=psx_mod_alloc_guest_memory(roof_cap_block_size,16);
            if(roof_cap_block) {psx_mod_write_word(roof_cap_block,~0u);psx_mod_write_word(roof_cap_block+4,0);}
        }
        const uint32_t level=psx_mod_read_word(level_index);
        bool painted=false;
        for(const auto& s:painted_skies) painted|=s.level==level;
        int restore=-1;
        for(const auto& r:restored_skies) if(r.level==level) restore=r.set;
        static PSX_RL_OBJ SkyRenderIdentity identity;
        const bool common=enabled() && input_modernized() && psx_mod_read_word(players)==1 && pack_ok();
        if(restore>=0 && !(common && (restore==0 || pack.modern_ok) && own_bands_unresolved())) restore=-1;
        active_horizon=Horizon::off;
        if(restore<0 && !painted && common) for(const auto& r:lent_skies)
            if(r.level==level && !own_sky()) {
                const int set=lent_sky_set(r.set);
                if(set==0 || (set==1 && pack.modern_ok)) restore=set;
                if(set==1 && pack.modern_ok && !pack.night_ring.empty()) active_horizon=lent_horizon(level);
            }
        // D17CE2: a Los Angeles level with its own sky (TIME TO KILL's words:
        // no ring, the bands 0x619..0x61b) keeps it and gains the ring.
        ring_only=false;
        if(restore<0 && !painted && common && pack.modern_ok && city_level(level) && own_sky() &&
           !psx_mod_read_word(sky_words[0]) && psx_mod_read_word(sky_words[1])) {
            const Horizon h=lent_horizon(level);
            if(h!=Horizon::off) {active_horizon=h;ring_only=true;}
        }
        sky_borrow_ready=((painted && common && !own_sky()) || restore>=0 || ring_only) && allocate() &&
            identity.valid(input_host_frame(),g_dirty_ram_code_gen,g_psx_ram);
        sky_borrow_always.store(sky_borrow_ready && (restore>=0 || ring_only),std::memory_order_relaxed);
        active_set=restore>0?restore:0;
        sky_borrow_level=level;
        painted&=sky_borrow_ready && restore<0;
        if(!psx_mod_replay_active()) {   // D17CD: the clouds turn
            if(painted && !live_ran) advance_sky_phase();
            live_ran=false;
        }
        // D17BP: what this composition may open onto (see sky_borrow_wanted).
        sky_borrow_face_left_prev.store(sky_borrow_face_left.exchange(false,std::memory_order_relaxed),std::memory_order_relaxed);
        // D66C: levels whose roofs have gaps but no painted sky: the caps only.
        static constexpr uint32_t cap_levels[]={9};
        // D17BQ: levels whose off-center gable roofs are rebuilt (LEVEL 10's hall, room 7).
        static constexpr uint32_t reshape_levels[]={10};
        bool caps_only=false,reshape=false;
        for(uint32_t l:cap_levels) caps_only|=l==level && input_modernized() && roof_cap_block;
        for(uint32_t l:reshape_levels) reshape|=l==level && input_modernized() && roof_cap_block && !reshape_off();
        const bool ceilings=ceiling_level(level) && input_modernized() && roof_cap_block;   // D18E
        const bool tunnel=((exit_tunnel_for(level) && exit_tunnel_on()) || hog_forecourt_level(level)) && input_modernized() && roof_cap_block;   // D45A, D45B
        const bool strips=ceiling_strip_level(level) && input_modernized() && roof_cap_block;   // D17CI
        if(painted || caps_only || reshape || ceilings || tunnel || strips) {
            const uint32_t loads=psx_mod_savestate_loads();
            if(level!=shaft_level || loads!=shaft_loads) {shaft_level=level;shaft_loads=loads;find_shafts(level,painted || caps_only,reshape,ceilings,tunnel,strips);}
            sky_borrow_shaft_shown.store(painted && shaft_shown(),std::memory_order_relaxed);
        } else {
            sky_borrow_shaft_shown.store(false,std::memory_order_relaxed);
            shaft_level=~0u;   // D17BP: a level without a painted sky (its caps table names another level)
        }
        grille_bands::tick(level,painted || caps_only || reshape || ceilings || tunnel || strips);   // D17BW
        return;
    }
    if(address==0x8001fc44u) {
        inject(cpu);
        // D17CE2: the full map (automap.cpp) empties the world's
        // ordering-table buckets, but pieces of the fixed horizon ring still
        // showed at the map's edges (a lent ring on E1C1, E1C2, E3C2). A
        // full-map frame draws no ring: its word is zero for the sky call,
        // set back before 0x8002e850 (and before the lent words are).
        if(cpu->gpr[31]==0x800265c4u && cpu->gpr[4]==0 && !ring_hidden && input_modernized() && automap_full_frame()) {
            ring_saved=psx_mod_read_word(sky_words[0]);
            if(ring_saved) {psx_mod_write_word(sky_words[0],0);ring_hidden=true;}
        }
        return;
    }
    if(address==0x8002e850u && cpu->gpr[31]==0x800265d4u) {
        if(ring_hidden) {psx_mod_write_word(sky_words[0],ring_saved);ring_hidden=false;}
        restore();
    }
}
// The lent or borrowed sky's words for this composition's sky call.
void inject(CPUState* cpu) {
    if(cpu->gpr[31]!=0x800265c4u || cpu->gpr[4]!=0 || injected || !sky_borrow_wanted() || !copy) return;
    for(int i=0;i<5;++i) saved[i]=psx_mod_read_word(sky_words[i]);
    saved[5]=psx_mod_read_word(table_pointer);
    sky_open=sky_borrow_always.load(std::memory_order_relaxed);
    if(ring_only) {   // D17CE2: the ring in the lent table, the level's own meshes for the rest
        const uint32_t id=ring_id,own=saved[5];
        write_set(lent_table,&lent_ring,&id,ring_mesh(active_horizon),1);
        for(uint32_t i=1;i<lent_count;++i) psx_mod_write_word(lent_table+4*i,psx_mod_read_word(own+4*(lent_first+i)));
        psx_mod_write_word(sky_words[0],ring_id);
        psx_mod_write_word(table_pointer,lent_table-4*lent_first);
        injected=true;++injections;
        if(!psx_mod_replay_active()) live_ran=true;
        return;
    }
    const Horizon horizon=active_set==1?active_horizon:Horizon::off;
    write_copy(active_set,horizon);
    const uint32_t* words=active_set==1?modern_words:duke_hill_words;
    for(int i=0;i<5;++i) psx_mod_write_word(sky_words[i],words[i]);
    if(horizon!=Horizon::off) psx_mod_write_word(sky_words[0],ring_id);   // D17CE1: the fixed ring
    psx_mod_write_word(table_pointer,horizon!=Horizon::off?lent_table-4*lent_first:active_set==1?modern_table-4*modern_first:copy-4*first_id);
    injected=true;++injections;
    if(!psx_mod_replay_active()) live_ran=true;   // D17CD
}
}

// Second texture bank for the OpenGL renderer (near_clip marks the borrowed
// meshes' polygons with psx_mod_gpu_host_vertex_foreign).
// The second bank: Duke Hill at x 512..1023 when the sky pack is there, and
// D53's security TV atlas at x 0..255 (security_monitor.cpp), D41L's prop
// lights at x 256 (rows 0-31; D57X's floor glass at x 256-319, y 32-95), D08A46's key card palettes at x 256-287,
// y 480, D08A45's jewel palettes at x 256-447, y 481 and D36P's pad disc
// and frame palettes at x 256-463, y 482 and D17CF's ridge ramp at x 256-271,
// y 483, D18E's era Dukes at x 0-191, y 256-511 and their palettes at x
// 256-447, y 160-255, and D17CE2's city skyline at x 192-255, y 256-511 with
// its CLUT at x 448, y 417, and D17CK's wall tiles at x 256-447, y 256-479
// (wall_art.cpp). Built once, on
// the renderer's first upload.
extern "C" const uint16_t* ttk_foreign_vram(void) {
    static std::vector<uint16_t> bank;
    static std::once_flag once;
    std::call_once(once,[]{
        const bool sky=pack_ok();
        bank=sky?pack.vram:std::vector<uint16_t>(1024*512,0);
        if(sky) for(const auto& q:pack.modern_rects)   // D61B: TIME TO KILL's sky at x 448-511
            for(uint32_t j=0;j<q.h;++j) std::memcpy(&bank[(q.y+j)*1024+q.x],&q.words[j*q.w],q.w*2);
        if(sky) for(const auto& q:pack.city_rects)   // D17CE2: the skyline at x 192-255, y 256-511, its CLUT at x 448, y 417
            for(uint32_t j=0;j<q.h;++j) std::memcpy(&bank[(q.y+j)*1024+q.x],&q.words[j*q.w],q.w*2);
        if(sky) for(const auto& c:pack.night_cluts) {   // D17CE1: the night ring's CLUTs at x 448, y 413
            const uint16_t* from=&pack.vram[size_t(c.first>>6)*1024+(c.first&0x3fu)*16];
            uint16_t* to=&bank[size_t(c.second>>6)*1024+(c.second&0x3fu)*16];
            float top=0;for(int i=0;i<16;++i) top=std::max(top,clut_lum(from[i]));
            for(int i=0;i<16;++i) to[i]=night_word(from[i],top);
        }
        if(security_tv_paint_bank) security_tv_paint_bank(bank.data());
        if(prop_light_paint_bank) prop_light_paint_bank(bank.data());   // D41L: flames, halos, embers at x 256
        keycard_paint_bank(bank.data());   // D08A46: red and yellow key card palettes at x 256-287, y 480
        jewel_paint_bank(bank.data());   // D08A45: blue, green and red jewel palettes at x 256-447, y 481
        costume_paint_bank(bank.data());   // D18E: the era Dukes' texels at x 0-191, y 256-511, palettes at x 256-447, y 160-255
        if(disc_palettes_load()) {
            teleport_pad_paint_bank(bank.data());   // D36P: the teleporter disc and frame palettes at x 256-463, y 482
            for(int i=0;i<16;++i) bank[size_t(ridge_clut_y)*1024+ridge_clut_x+i]=ridge_edge_word(disc_palettes.ridge[i]);   // D17CF: FAMILY JEWELS' ridge ramp at x 256, y 483
        }
        wall_art_paint_bank(bank.data());   // D17CK: repaired wall tiles at x 256-447, y 256-479 (after every other user)
        bool any=sky;for(size_t i=0;!any && i<bank.size();++i) any=bank[i]!=0;
        if(!any) bank.clear();
    });
    return bank.empty()?nullptr:bank.data();
}
}

TTK_REGISTER(register_ttk_sky_borrow, TTK_RANK_SKY_BORROW) {
    for(uint32_t address:{0x80026164u,0x8001fc44u,0x8002e850u})
        psx_mod_register_function_entry_plugin("ttk.sky.borrow",address,ttk::hook);
}
