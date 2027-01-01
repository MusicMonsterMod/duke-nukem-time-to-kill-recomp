#include "psx_replay_local.h"
#include <chrono>
#include "ttk_register.h"
// D11B: near clipping for the Modernized eye view.
//
// Two hand-written mesh renderers draw the level:
// - 0x80011020, the world renderer (rooms, walls, floors; callers ra
//   0x80037344/0x80037c54/0x80062db8). It projects vertices with RTPT, drops a
//   polygon when any vertex has SZ 0 (at or behind the eye) and projects
//   vertices nearer than H/2 with the GTE divide saturated. Its screen-space
//   subdivision (0x80012960) reuses those points.
// - 0x80010000, the object renderer (props and actor joints). It drops a
//   polygon only when every vertex is nearer than H, so a polygon with some
//   vertices nearer than H/2 is drawn with saturated coordinates.
// In first person that tears or removes walls, floors and props beside the eye.
//
// While the near path is live (Modernized eye view, third person and
// widescreen), polygons are drawn here instead: clipped against the view
// frustum in view space and emitted with the original colors, fog, light
// table, texture animation, command bits, packet arena and ordering-table
// rule of their renderer, with host depth. The original routine then runs on
// a copy of the mesh without those polygons. Since D17AM3 (unified geometry)
// that is every world, prop and actor polygon at every distance; the sky,
// the first-person layer and a mesh a frame cannot afford keep the earlier
// rule, where only polygons with an unsafe vertex (divide saturated, IR
// clamped, or projected outside +-1000) or within the near boundary are taken
// and the rest stay on the original path. Vanilla never reaches this code,
// and Duke's own model is left to the original (D12).
//
// World mesh (0x80011020): +0x14 vertex count (half), +0x18 offset of the
// polygon list, +0x1c vertices (8 bytes: x/y/z grid bytes and a color index
// byte, then an RGBC word). The vertex pass reads vertices in threes, so up
// to two records past the count are read (and may get their color index
// nibble cleared); the copy keeps those bytes in place. Groups are a word
// (type | count << 16), 0x60 GT3 / 0x61 GT4 8-byte records, 0xff ends.
// Object mesh (0x80010000): +6 vertex count (byte), +0x10 vertex pointer
// (SVECTOR, followed by a color word table), +0x14 polygon list pointer.
// Record sizes: 0x20 F3 8, 0x28 F4 8, 0x30 G3 12, 0x38 G4 12, 0x24 FT3 16,
// 0x2c FT4 16, 0x34 GT3 20, 0x3c GT4 20. The top 7 bits of the flags word are
// double-sided, flat-color source, OT -1, OT +1, semi-transparent, animated.
// Render context 0x800d67a8: +0 packet cursor, +4 arena start, +8 arena end,
// +0x48/+0x4c command/tpage bits, +0x50 flags, +0x54/+0x5c flat colors,
// +0x58 texture table, +0x60 animation table, +0x68 light table, +0x6c fog
// start, +0x78 OT depth limit. Ordering table 0x800d27a0 (2048 head/tail
// pairs) and its bitmap 0x800d26a0.
#include "near_clip.h"
#include "prop_box.h"
#include "sky_render.h"
#include "sky_borrow.h"
#include "security_monitor.h"
#include "challenge_era.h"   // D18E
#include "lamp_bake_map.h"
#include "prop_lights.h"
#include "teleport_pads.h"   // D36P
#include "bio_mask_mesh.h"
#include "bio_mask_atlas.h"
#include "pgxp.h"
#include "enemy_pool.h"
#include "modern_controls.h"
#include "pc_input.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "code_identity.h"
#include "live_env.h"
#define TTK_STRAY_FACES_GUEST
#include "stray_faces.h"
#include "wall_art.h"   // D17CK
#include "guest_collision.h"   // D17BT1
#include "duke_shade.h"   // D41AF
#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <new>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <cstdlib>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <sstream>
#include <iomanip>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#if defined(__linux__) || defined(__APPLE__)
#include <sys/mman.h>
#endif
#endif

extern "C" PSX_RL uint8_t *g_psx_ram;
extern "C" PSX_RL uint32_t g_dirty_ram_code_gen;
namespace ttk {
bool wheel_list_owns(uint32_t list);   // D66A (hidden_level_look.cpp)
bool street_lamp_list_owns(uint32_t list);   // D17CG (hidden_level_look.cpp)
// D17AT6 (host_visibility.inc): rooms Polymorph showed this frame.
bool host_visibility_room_shown(uint32_t room);
namespace {
struct Guard { uint32_t address, size; const char* digest; };
const Guard near_guards[]={
    {0x80026164,0x16c,"2f7723597bd0c04e95aaf4be6eacfa8504cdd5b05632a7aa2edad1af86a17f38"},
    {0x80010000,0xd18,"cf197784e09dc094b6c5552df68f71230c5b90ac416612abf3788a811e038acd"},
    {0x80011020,0xd4c,"f5a4dfa2c0f306b1c3d3250a160717afec9244d79fd5e321f39e767df1587e75"},
    {0x8002ee50,0x140,"51137c3bebd7496a800d365fab7182a782adf13dd118c13ed37862d88bd4246d"},
    {0x80031fa0,0xe0,"1b0716bbbd34f60bef3a25c3dd0d6c5ffc05b0c5aac3790876d97901e89afb47"},
    {0x8003226c,0x1c,"1099921f82b3198498a863d215b859610e50600def43159cace74903a7091f47"},
};
constexpr uint32_t context=0x800d67a8, ordering=0x800d27a0, bitmap=0x800d26a0;
constexpr uint32_t color_table=0x800c37e4;
constexpr uint32_t copy_size=0x10000;
// Guard band (angular ratio vx/vz or vy/vz) and near plane. Expressed as a
// ratio so the threshold is independent of the GTE H register (FOV). The
// values 3.0 and 1.5 are guard_x/h_native = 480/160 and guard_y/h_native =
// 240/160, preserving the native-FOV guard exactly while widening it for
// larger H values (wider FOV). A triangle inside stays within the GPU's
// 1023x511 primitive limit at any FOV.
constexpr double guard_xr=3.0, guard_yr=1.5, near_z=16;
int env_int(const char* name,int fallback,int lo,int hi) {
    const char* t=std::getenv(name);char* end=nullptr;const long v=t?std::strtol(t,&end,10):0;
    return t && end && !*end && v>=lo && v<=hi ? (int)v : fallback;
}
// Developer tuning (not saved preferences).
// D17A: host prop pieces outside unified geometry (the sky, and meshes a
// frame cannot afford) sort four OT slots (128 units) nearer than their
// average depth. Props stand flush against world walls (the apartment
// wardrobe); with both surfaces subdivided and sorted by average depth, wall
// pieces behind otherwise won the sort in a comb pattern. Actors keep no
// bias. DNTTK_NEAR_OBJECT_BIAS overrides.
int object_bias() {static const int v=env_int("DNTTK_NEAR_OBJECT_BIAS",-4,-8,8);return v;}
// DNTTK_NEAR_TINT=1 (developer): host world pieces red, object pieces blue.
bool tint() {static const bool v=env_int("DNTTK_NEAR_TINT",0,0,1)==1;return v;}
// D17A host precise vertices: every emitted piece carries exact positions
// that follow the original renderer's edges, plus per-vertex depth and
// texture coordinates, so the GPU maps it with correct perspective. Pieces
// outside unified geometry are split only to keep their sort depth local.
PSX_RL uint64_t precise_triangles;
PSX_RL_COPY(precise_triangles)
PSX_RL uint64_t baked_corners;   // D41M: world corners emitted with a baked surface
PSX_RL_COPY(baked_corners)
// D41P2 census (developer, DNTTK_BAKE_CENSUS=1): lit polygons by how they
// take the fixed lamps, per process every 5 s: world faces with their own
// bake, world faces without one, flat object faces, models over a baked
// floor, models with no floor found.
PSX_RL uint64_t bake_census[6];
PSX_RL_COPY(bake_census)
void bake_census_count(unsigned k) {
    static const bool on=std::getenv("DNTTK_BAKE_CENSUS")!=nullptr;if(!on) return;
    static thread_local auto t0=std::chrono::steady_clock::now();
    ++bake_census[k];
    const auto t=std::chrono::steady_clock::now();
    if(t-t0<std::chrono::seconds(5)) return;
    t0=t;
    std::fprintf(stderr,"[TTK bake census] pid %ld world baked %llu world unbaked %llu object flat %llu floor under polygon %llu model on floor %llu model no floor %llu\n",
        
#ifdef _WIN32
        (long)_getpid(),
#else
        (long)getpid(),
#endif
        (unsigned long long)bake_census[0],(unsigned long long)bake_census[1],(unsigned long long)bake_census[2],(unsigned long long)bake_census[5],(unsigned long long)bake_census[3],(unsigned long long)bake_census[4]);
    std::memset(bake_census,0,sizeof bake_census);
}
double precise_split_pixels() {static const double v=env_int("DNTTK_NEAR_SPLIT_PX",192,32,1024);return v;}
double precise_depth_ratio() {static const double v=env_int("DNTTK_NEAR_SPLIT_RATIO",150,105,400)/100.0;return v;}
// D17AM unified geometry (Modernized default since D17AM3, notes 324-326):
// every world, prop and actor polygon is drawn here at every distance, with
// one rule set: each piece in its source polygon's native ordering slot (no
// per-piece keys, object bias or depth-locality splits), unclipped quads as
// one packet on the native 1-2 diagonal (clipped ones as their two native
// halves), one prop contact allowance, the D17W coplanar rank, and
// translucent faces painter-only (no depth). Sky meshes, water tiles and the
// first-person layer keep their paths; a mesh the frame cannot afford is
// drawn with the earlier near-boundary rules (below) and scene depth.
// DNTTK_UNIFIED_GEOMETRY=0 (developer) restores those rules everywhere.
// D40: otherwise the live renderer decides (Classic: off).
bool unified() {
    static const int v=ttk_env_switch("DNTTK_UNIFIED_GEOMETRY");
    return (v<0 ? !ttk_world_classic() : v==1) && input_modernized();
}
// The vertex pass of the mesh renderer (0x80011170) clears the color-index
// nibble of every vertex it reads (vertex groups of three). Lights such as the
// muzzle flash set it on the vertices they reach, so a mesh that is never
// drawn keeps its light.
void clear_color_index(uint32_t mesh,unsigned count) {
    const unsigned read_verts=(count+2)/3*3;
    for(unsigned i=0;i<read_verts;++i) {
        const uint32_t b=mesh+0x1c+8*i+3;const uint8_t v=psx_mod_read_byte(b);
        if(v&0xf) psx_mod_write_byte(b,v&0xf0);
    }
}
constexpr unsigned max_depth=12;
// Packet arena (D17R1). Host packets have their own arena in the GPU DMA
// aperture (24-bit OT links reach it), never the game's render ring (ctx+4..+8,
// 139744 bytes). Sharing that ring capped host packets at 60% of it per frame,
// and with the extended draw distance the game alone fills 61% in the medieval
// canal: every later mesh, the sky last of all, fell back to the original path,
// whose near rejection left stair-stepped holes in the clouds. The arena is
// one 512 KB allocation (unchanged since D17R1, so savestates keep their
// layout and the D20C mirror word after it). D17AR2: it is split into two
// 256 KB regions, one per frame in turn (D17R1 had four of 128 KB). The GPU
// walks a frame's list serially after that frame is built, so frame N's list
// is done before frame N+1's starts, and its region is rewritten only while
// frame N+2 is built. Host world visibility at jetpack height over the level-6
// moat needs about 230 KB a frame; the distant pieces that did not fit went
// back to the original renderer, which drew them black. Short of budget,
// pieces stop splitting, and a mesh that cannot be afforded stays entirely on
// the original path.
constexpr uint32_t arena_bytes=512*1024, host_regions=2, host_frame_bytes=arena_bytes/host_regions;
constexpr uint32_t split_reserve=8*1024, takeover_reserve=6*1024;
// Outside unified geometry (the sky, unaffordable meshes and the developer
// comparison), polygons with a corner this near are drawn here. The PS1 maps textures
// affinely; where an original polygon meets a subdivided one the shared edge
// would map differently and the texture kinks. Past this depth the difference
// is below a pixel or two on 1024-unit cells.
constexpr uint32_t perspective_z=1536;
// Props are taken over further out: an original prop polygon sorts by its
// whole average depth, and a host wall piece beside it could cover it (the
// apartment wardrobe's inner door, about 2000 units away).
constexpr uint32_t object_perspective_z=3072;
struct Frame;
bool unified_scene(const Frame& f);
// Per-frame demand (bytes emit wanted, written or not) and host hook time.
PSX_RL uint32_t frame_demand_bytes,demand_peak; PSX_RL_COPY(frame_demand_bytes) PSX_RL_COPY(demand_peak)
PSX_RL uint64_t demand_frames,demand_over,demand_total;
PSX_RL_COPY(demand_frames) PSX_RL_COPY(demand_over) PSX_RL_COPY(demand_total)
PSX_RL uint64_t frame_hook_us,hook_us_peak,hook_us_total,hook_frames,frame_emits,emits_peak;
PSX_RL_COPY(frame_hook_us) PSX_RL_COPY(hook_us_peak) PSX_RL_COPY(hook_us_total) PSX_RL_COPY(hook_frames)
PSX_RL_COPY(frame_emits) PSX_RL_COPY(emits_peak)
// Demand by owner: world, prop (and water), actor, sky, first-person layer.
PSX_RL uint32_t frame_kind_bytes[5],kind_peak[5]; PSX_RL_COPY(frame_kind_bytes) PSX_RL_COPY(kind_peak)
PSX_RL uint64_t kind_total[5];
PSX_RL_COPY(kind_total)
// D17AR2: the packets the props and actors (which follow the room walk) drew
// last frame plus what the meshes refused the host path would have needed (a
// quad each): a reserve sized from what they drew alone would shrink once
// they were squeezed.
PSX_RL uint32_t frame_after_missed=0,last_after_walk_bytes=0;
PSX_RL_COPY(frame_after_missed) PSX_RL_COPY(last_after_walk_bytes)
void measure_rollover() {
    if(frame_demand_bytes || frame_hook_us) {
        ++demand_frames;demand_total+=frame_demand_bytes;demand_peak=std::max(demand_peak,frame_demand_bytes);
        demand_over+=frame_demand_bytes>host_frame_bytes;
        ++hook_frames;hook_us_total+=frame_hook_us;hook_us_peak=std::max(hook_us_peak,frame_hook_us);
        emits_peak=std::max(emits_peak,frame_emits);
        for(int k=0;k<5;++k){kind_peak[k]=std::max(kind_peak[k],frame_kind_bytes[k]);kind_total[k]+=frame_kind_bytes[k];}
    }
    if(frame_demand_bytes) last_after_walk_bytes=frame_kind_bytes[1]+frame_kind_bytes[2]+frame_after_missed;
    frame_after_missed=0;
    for(auto& b:frame_kind_bytes) b=0;
    frame_demand_bytes=0;frame_hook_us=0;frame_emits=0;
}

struct Stats { uint64_t seen,taken,polys,culled,triangles,budget_hits,skipped; };
PSX_RL_OBJ Stats world_stats,object_stats;
PSX_RL_COPY(world_stats) PSX_RL_COPY(object_stats)
PSX_RL uint64_t refused,copy_overflows,duke_skips,fades_skipped,fade_tests;
PSX_RL_COPY(refused) PSX_RL_COPY(copy_overflows) PSX_RL_COPY(duke_skips) PSX_RL_COPY(fades_skipped)
PSX_RL_COPY(fade_tests)
PSX_RL uint32_t empty_rect;
PSX_RL_COPY(empty_rect)
PSX_RL uint32_t copy_base;
PSX_RL_COPY(copy_base)
PSX_RL int32_t last_zsf3;
PSX_RL_COPY(last_zsf3)
PSX_RL uint32_t arena_size; PSX_RL_COPY(arena_size)
PSX_RL uint64_t packet_skips,mesh_fallbacks;
PSX_RL_COPY(packet_skips) PSX_RL_COPY(mesh_fallbacks)
// Frame accounting: a frame starts when the OT bitmap is still empty.
PSX_RL uint32_t frame_first_cursor,frame_host_bytes,frame_used_peak,host_bytes_peak;
PSX_RL_COPY(frame_first_cursor) PSX_RL_COPY(frame_host_bytes) PSX_RL_COPY(frame_used_peak) PSX_RL_COPY(host_bytes_peak)
PSX_RL uint32_t mask_arena;
PSX_RL_COPY(mask_arena)
PSX_RL uint64_t mask_draws,mask_triangles;
PSX_RL_COPY(mask_draws) PSX_RL_COPY(mask_triangles)
// Keep the accepted 1174-triangle capacity for asset rollback. Four regions
// coexist with the 512 KiB world arena and 320 KiB animation overrides.
// Reserve before any savestate load: importing a saved allocation tail must
// not fill the aperture while this process still has a null mask_arena.
constexpr uint32_t mask_frame_bytes=47*1024;
// The Bio Mask allocation keeps its four blocks (savestate layout); each
// region takes two neighboring ones (94 KB) after its host block.
constexpr uint32_t mask_blocks=4, region_mask_bytes=mask_frame_bytes*(mask_blocks/host_regions);
static_assert(mask_blocks%host_regions==0,"regions share the Bio Mask blocks evenly");
// D08A53 round 3: rank 0 for the quick/door kick leg, 1 for the weapon, hands
// and arms; the leg is drawn first, so the guns and hands always cover it (the
// user: the kick always stays below his hands and the guns).
struct HeldPacket { uint32_t prim,tag; double z; uint8_t rank; };
PSX_RL_OBJ std::vector<HeldPacket> held_packets;
PSX_RL_COPY(held_packets)
PSX_RL uint32_t held_frame;
PSX_RL_COPY(held_frame)
// D20C: the region in use is mirrored in the word after the arena (mod memory,
// which savestates carry with the arena). A loaded frame's ordering table links
// into the region it was built in, so after a load the next frame moves on from
// that one rather than from this process's, which could be the same region and
// overwrite it. A state without mod memory reads an end-of-list fill: any region.
// D17AR2: the mirror holds the region plus mirror_tag, so a state saved with
// the four 128 KB regions (values 0-3) is told apart from one saved with the
// two 256 KB regions (values 4-5); the next region after a load is the one its
// frame's packets do not occupy, in either layout.
constexpr uint32_t mirror_tag=4;
PSX_RL uint32_t host_arena_base,host_region,region_mirror,region_loads;
PSX_RL_COPY(host_arena_base) PSX_RL_COPY(host_region) PSX_RL_COPY(region_mirror) PSX_RL_COPY(region_loads)
// A displayed frame's packets all go in one region (see the arena above).
// Besides the composition, a pass that starts on an empty OT (the world
// renderer called from 0x80037c54 and the object filter from 0x80038c94 in
// the level-0 club, D17AR3) also resets the frame; rotating at each of them
// took three regions a frame there, so with two the frame's last pass
// overwrote its first before the GPU drew it (garbage lines, then GP0 0x1F /
// 0xFD halts). The first reset after a flip picks the frame's region; later
// ones keep appending to it. Cleared by near_clip_flip().
PSX_RL bool region_chosen=false;
PSX_RL_COPY(region_chosen)
void region_mirror_store() {if(region_mirror) psx_mod_write_word(region_mirror,host_region+mirror_tag);}
uint32_t region_after(uint32_t mirrored) {
    if(mirrored>=mirror_tag && mirrored<mirror_tag+host_regions) return (mirrored-mirror_tag+1)%host_regions;
    if(mirrored<4) return (mirrored*128*1024/host_frame_bytes+1)%host_regions; // D17R1 layout
    return 0;
}
// Reserved at startup (see the constructor below), not at the first packet: a
// state loaded before that would find the aperture unmapped, and the loaded
// ordering table's links into it would fold into main RAM and draw garbage.
// A zeroed mirror reads as D17R1 region 0, whose packets lie in region 0, so
// a load moves on to region 1.
// D17AX: each region also gets 1 MB of the second GPU DMA aperture after
// its host and Bio Mask blocks (the first aperture is full), about 1.35 MB a
// frame. The jetpack vista over the level-6 moat filled the 350 KB region in
// about half its frames, and the distant pieces that did not fit went back to
// the original renderer, which drew them dark: they flickered between the
// two. The vista peaks near 480 KB. Savestates carry that aperture as an
// optional tail and the first aperture's layout is unchanged, so existing
// saves load. The two regions take alternate 64 KB chunks of it, so what a
// frame uses sits at the start of the aperture for either region: replay
// images and savestates copy only the part ever written. Developer
// DNTTK_EXTRA_ARENA=0: without it.
constexpr uint32_t extra_region_bytes=1024*1024,extra_chunk=64*1024;
PSX_RL uint32_t extra_arena=0;
PSX_RL_COPY(extra_arena)
uint32_t host_arena() {
    if(!host_arena_base) {
        host_arena_base=psx_mod_alloc_gpu_dma_memory(arena_bytes+16,16);
        if(host_arena_base) region_mirror=host_arena_base+arena_bytes;
    }
    static const bool extra=env_int("DNTTK_EXTRA_ARENA",1,0,1)!=0;
    if(extra && !extra_arena) extra_arena=psx_mod_alloc_gpu_dma_extra_memory(extra_region_bytes*host_regions,16);
    return host_arena_base;
}
// D20H: a state is usually saved part way through drawing a frame, and the
// loaded game resumes that frame. Its ordering table links into the packets
// already written to the mirrored region, while this process's cursor came
// from whatever it drew before the load. Continuing at that cursor (until the
// next frame boundary, where this used to be checked) could overwrite those
// packets in the same region, so the GPU followed links into the middle of
// new packets: garbage commands that corrupted VRAM (the extreme colors)
// and could halt on an unknown GP0 command. Checked at every hook and packet,
// the rest of a loaded frame goes to the next region from its start, and
// first-person packets held from before the load are dropped.
void scene_depth_cancel();
void region_after_load() {
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads==region_loads || psx_mod_replay_active()) return;
    region_loads=loads;
    held_packets.clear();scene_depth_cancel();
    if(!region_mirror) return;
    host_region=region_after(psx_mod_read_word(region_mirror));
    frame_host_bytes=0;region_chosen=true;
    region_mirror_store();
}
// A new frame's packets start a fresh region; an unused one is kept. Later
// resets before the next flip continue in the same region.
void measure_rollover();
void host_frame_reset() {
    measure_rollover();
    if(region_chosen) return;
    if(frame_host_bytes) host_region=(host_region+1)%host_regions;
    frame_host_bytes=0;region_chosen=true;
    region_mirror_store();
}
// D17AM2: a frame's region is its host block plus its Bio Mask space (one
// 47 KB block then; since D17AR2 a 256 KB block and two Bio Mask blocks),
// filled through one cursor (frame_host_bytes). The two GPU DMA allocations,
// their order and the D20C mirror word are unchanged, so savestates keep their
// layout. No packet straddles the two parts.
constexpr uint32_t base_region_bytes=host_frame_bytes+region_mask_bytes;
uint32_t region_bytes() {return base_region_bytes+(extra_arena?extra_region_bytes:0);}
uint32_t region_address(uint32_t offset) {
    const uint32_t r=host_region%host_regions;
    if(offset<host_frame_bytes) return host_arena()+r*host_frame_bytes+offset;
    if(offset<base_region_bytes) return mask_arena+r*region_mask_bytes+(offset-host_frame_bytes);
    const uint32_t o=offset-base_region_bytes;
    return extra_arena+((o/extra_chunk)*host_regions+r)*extra_chunk+o%extra_chunk;
}
// D12 first-person weapon. Every polygon of the hand, weapon, flash and held
// item meshes is drawn here while first_person_weapon_drawing(). Their packets
// are written as usual but linked only when Duke's draw ends: sorted by depth
// and appended to ordering-table slot 1, drawn after everything but slot 0
// (the HUD and geometry nearer than 32 units), so a wall between the eye and
// the weapon cannot cover or cut it.
// Slot 1, not 0: the HUD (health and ammo boxes) is in slot 0 and must stay
// on top of the weapon.
constexpr uint32_t viewmodel_slot=1;

PSX_RL uint64_t viewmodel_meshes,viewmodel_packets,viewmodel_discards,cursor_restarts;
PSX_RL_COPY(viewmodel_meshes) PSX_RL_COPY(viewmodel_packets) PSX_RL_COPY(viewmodel_discards)
PSX_RL_COPY(cursor_restarts)
PSX_RL uint64_t game_view_drops;   // D52: object faces left to the original in a game-owned view
PSX_RL_COPY(game_view_drops)
PSX_RL uint64_t security_tv_fallbacks;   // D53: TV meshes the host path left; the TTK monitor was drawn
PSX_RL_COPY(security_tv_fallbacks)

// DNTTK_NEAR_CLIP (developer A/B, not a saved preference): 0 off, "world" or
// "object" for one renderer only; anything else, or unset, both.
unsigned renderers() {
    static const unsigned value=[]{
        const char* t=std::getenv("DNTTK_NEAR_CLIP");
        if(!t) return 3u;
        const std::string_view v(t);
        return v=="0"?0u:v=="world"?1u:v=="object"?2u:3u;
    }();
    return value;
}
bool enabled() {return renderers()!=0;}
bool identity() {
    static PSX_RL_OBJ std::array<std::vector<uint32_t>,std::size(near_guards)> expected;
    static PSX_RL_OBJ IdentityMemo memo;
    const uint64_t frame=input_host_frame();
    if(!memo.valid(frame,g_dirty_ram_code_gen))
        memo.set(frame,g_dirty_ram_code_gen,code_identity(near_guards,expected,psx_mod_read_word,g_psx_ram));
    return memo.ok;
}
int32_t clamp(int64_t v,int64_t lo,int64_t hi){return (int32_t)std::min(hi,std::max(lo,v));}
// Hardware divide (psx-spx UNR), as the runtime's gte_divide.
// Built by the compiler (D24M): a once-only fill would reach only one thread's copy.
struct DivTable {
    uint8_t v[0x101];
    constexpr DivTable():v{} {
        for(uint32_t d=0x8000;d<0x10000;d+=0x80) {
            uint32_t xa=512;
            for(unsigned i=1;i<5;++i) xa=(xa*(1024u*512u-((d>>7)*xa)))>>18;
            v[(d>>7)&0xff]=(uint8_t)(((xa+1)>>1)-0x101);
        }
        v[0x100]=v[0xff];
    }
};
constexpr DivTable div_table;
int32_t gte_divide(uint16_t h,uint16_t sz) {
    if((uint32_t)sz*2<=h) return 0x1ffff;
    unsigned shift=0;while(shift<16 && !(sz&(0x8000u>>shift)))++shift;
    const uint32_t n=(uint32_t)h<<shift,d=(uint32_t)sz<<shift;
    const uint16_t dd=(uint16_t)(d|0x8000);
    const int32_t x=0x101+div_table.v[((dd&0x7fff)+0x40)>>7];
    const int32_t t=(((int32_t)dd*-x)+0x80)>>8;
    const int32_t r=((x*(131072+t))+0x80)>>8;
    const uint32_t q=(uint32_t)(((uint64_t)n*(uint32_t)r+32768)>>16);
    return (int32_t)std::min<uint32_t>(q,0x1ffff);
}
NearGte read_gte(const CPUState* cpu) {
    NearGte g{};
    const uint32_t* c=cpu->gte_ctrl;
    g.r[0][0]=(int16_t)c[0];g.r[0][1]=(int16_t)(c[0]>>16);g.r[0][2]=(int16_t)c[1];
    g.r[1][0]=(int16_t)(c[1]>>16);g.r[1][1]=(int16_t)c[2];g.r[1][2]=(int16_t)(c[2]>>16);
    g.r[2][0]=(int16_t)c[3];g.r[2][1]=(int16_t)(c[3]>>16);g.r[2][2]=(int16_t)c[4];
    for(int i=0;i<3;++i){g.tr[i]=(int32_t)c[5+i];g.fc[i]=(int32_t)c[21+i];}
    g.ofx=(int32_t)c[24];g.ofy=(int32_t)c[25];g.h=(uint16_t)c[26];
    return g;
}

// e: the GTE's integer screen position minus the true projection (original
// corners); new points carry it interpolated along their edge, so a piece's
// edge runs exactly where the original renderer's neighboring polygon has it.
// n (D41H): world-space shading normal of a lit model corner (0: none).
struct Vertex { double p[3],uv[2],rgb[3]; int original; double ex=0,ey=0; double n[3]={0,0,0}; };
// One polygon to draw here: attributes resolved as its renderer would.
struct Poly {
    uint32_t source=0;
    bool phone_back=false;
    bool desk_contact=false;   // D17CH: the counter desk's faces (desk_contact_shift)
    bool lab_mark=false;   // D36O lab (DNTTK_VIEWMODEL_CULL=mark): drawn first, magenta
    bool native_order=false;int native_slot=-1;
    unsigned count;int idx[4];uint32_t colors[4],uv[4],clut,tpage,command;bool textured;int bias;
    // D41H: smoothed world normal per corner (zero: the face's own) and
    // whether the face is seen from both sides (light from either side).
    float n[4][3]{};bool two_sided=false;
    bool glow=false; // D41K: a neon sign face (glow_faces): gives light, never lit
    uint32_t surface=0; // D41M: its baked lamp surface (lamp_bake_map; 0 none)
    bool foreign=false; // D41L: textured from the second bank (prop flames and glows)
    bool glow_depth=false; // D57X: a host glow that tests the scene's depth (a window's light shaft)
    bool clut_bank=false; // D08A46: texels from VRAM, palette (clut) from the second bank
    bool shade=false;   // D41S: a planar model shadow: translucent, yet depth-tested and written
    bool base=false;    // D17BY: lies on its prop's own bottom plane (base_vertices)
    bool actor;
    // Shared source depth for world polygons and coplanar prop groups.
    double key_z;
    NearDepthPlane depth_plane;
    // D17W: coplanar overlapping faces of the same mesh the original paints
    // over this one (rank_coplanar).
    unsigned coplanar_rank=0;
    // Units the depth plane moves away from the eye (near water tiles).
    double depth_push=0;
    // D17AT3: test depth but never write it (water surfaces).
    bool depth_test_only=false;
    // D17AT5: write depth without color (the depth pass of a decal).
    bool depth_only=false;
    // D17AT6: raster depth from the unshifted plane, then scaled (below 1:
    // nearer). Moving a plane toward the eye by s scales every depth on it by
    // 1 - s/|d|; doing it after the raster fallback keeps a decal's two
    // passes in their order even where a shifted plane would fall back.
    double depth_scale=1;
    // D17BN: a decal (a flat model face lying on a surface): its lighting
    // position is lifted off the surface toward the eye (emit).
    bool decal=false;
    // D17AU: corners at the exact projection of their view positions, not
    // the game's GTE screen positions (see model_link).
    bool exact_screen=false;
};
struct Frame {
    bool biomask=false;
    // D17AM2: world/prop/actor geometry the unified rules apply to (not the
    // sky, first-person layer, fixed-projection limbs, Bio Mask or water).
    bool scene=false;
    bool trace=false;uint64_t trace_call=0;uint32_t mesh=0,instance=0,caller=0;
    // D17BI: a static prop whose vertices all lie on one plane (flat_mesh).
    bool flat_prop=false;
    // D17CJ: a flat prop whose plane is upright in its model (flat_mesh).
    bool sheet_prop=false;
    // D17BY: per vertex, on the prop's bottom plane (base_vertices; empty: none).
    std::vector<uint8_t> base;
    int glow_slot=-1;   // D56B: the ordering slot a power-up coin's glow takes (just nearer than the coin)
    double coverage=1.0;
    bool far=false; // scene mesh with every vertex at least far_z away
    NearGte g;bool object,viewmodel;bool kick_leg=false;bool sky=false;bool sky_ring=false;bool borrowed=false;uint32_t far_limit,zsf3,zsf4;
    // D41C: a primary-Duke presentation draw (first-person weapon layer,
    // display or contact limbs) that takes the frame's lights.
    bool duke_lit=false,duke_model=false;   // duke_model (D57X): Duke's own model, either view
    double light_scale=1.0;   // D66F: view offsets to world scale for the light (first-person model)
    bool nv_glow=false;   // D08A44: a night-vision creature (renderer remap)
    bool glow=false; // D41D1: a neon sign prop: gives light, never lit
    int64_t floor_surf=-1;   // D41P: the baked floor under this mesh's origin (-1 not looked up)
    bool hanging=false;      // D57F: a prop hanging far over its floor: no floor bake (D17CE2: a roof cap too)
    bool no_emitter=false;   // D41AC: a model that is not a light fixture: never an emitter in the shader
    bool exact_origin=false;int32_t origin[3]={0,0,0};   // D17BO: a static prop's own position
    bool static_prop=false;   // D17BX: drawn by the game's static prop loop (0x80032288)
    std::vector<NearProjected> verts;unsigned emitted;Stats* stats;
};

bool unified_scene(const Frame& f) {return f.scene && unified();}

// D17L diagnostic only: opt in with DNTTK_PRIMITIVE_TRACE=/absolute/prefix.
// Create prefix.enable to record, remove it to stop. Each process has a separate
// append-only JSONL file, including frozen workers; no inherited buffered writes.
// Records identify source decisions, not proof of native GPU submission/visibility.
long trace_pid() {
#ifdef _WIN32
    return _getpid();
#else
    return getpid();
#endif
}
const char* trace_path() {static const char* p=std::getenv("DNTTK_PRIMITIVE_TRACE");return p;}
void trace_record(const Frame& f,const char* event,uint32_t face,const std::string& extra={}) {
    if(!f.trace) return;
    static long owner=0;static FILE* out=nullptr;static unsigned count=0;
    const long pid=trace_pid();
    if(owner!=pid) {
        if(out) std::fclose(out);
        owner=pid;count=0;
        const std::string path=std::string(trace_path())+"."+std::to_string(pid)+".jsonl";
        out=std::fopen(path.c_str(),"a");
        if(out) std::setvbuf(out,nullptr,_IONBF,0);
    }
    static const unsigned limit=env_int("DNTTK_PRIMITIVE_TRACE_LIMIT",200000,1,2000000);
    if(!out || count>=limit) return;
    ++count;
    std::ostringstream line;
    line << "{\"event\":\"" << event << "\",\"pid\":" << pid
         << ",\"call\":" << f.trace_call << ",\"host_frame\":" << input_host_frame()
         << ",\"load_epoch\":" << psx_mod_savestate_loads()
         << ",\"replay\":" << psx_mod_replay_active() << ",\"frame_cursor\":" << frame_first_cursor
         << ",\"mesh\":" << f.mesh << ",\"instance\":" << f.instance
         << ",\"caller\":" << f.caller << ",\"object\":" << f.object
         << ",\"face\":" << face << extra << "}\n";
    const std::string text=line.str();std::fwrite(text.data(),1,text.size(),out);
    if(count==limit) std::fputs("{\"event\":\"limit\"}\n",out);
}
void trace_begin(Frame& f,const CPUState* cpu) {
    if(!trace_path() || !*trace_path()) return;
    const std::string enable=std::string(trace_path())+".enable";
    FILE* gate=std::fopen(enable.c_str(),"r");if(!gate) return;std::fclose(gate);
    f.mesh=cpu->gpr[4];f.caller=cpu->gpr[31];
    // s2 identifies the static instance only at this authenticated caller.
    f.instance=f.object && f.caller==0x80032288 ? cpu->gpr[18] : 0;
    static const uint32_t filter=[] {const char* p=std::getenv("DNTTK_PRIMITIVE_TRACE_MESH");return p?(uint32_t)std::strtoul(p,nullptr,0):0u;}();
    if(filter && filter!=f.mesh) return;
    static uint64_t serial=0;f.trace_call=++serial;f.trace=true;
    std::ostringstream x;x << ",\"context_flags\":" << psx_mod_read_word(context+0x50)
      << ",\"command_bits\":" << psx_mod_read_word(context+0x48)
      << ",\"limits\":[" << psx_mod_read_word(context+0x6c) << ',' << psx_mod_read_word(context+0x70) << ','
      << psx_mod_read_word(context+0x74) << ',' << psx_mod_read_word(context+0x78) << "],\"rect\":[" << (int16_t)psx_mod_read_half(context+0x18) << ','
      << (int16_t)psx_mod_read_half(context+0x1a) << ',' << (int16_t)psx_mod_read_half(context+0x1c) << ','
      << (int16_t)psx_mod_read_half(context+0x1e) << "],\"gte\":[";
    for(int i=0;i<32;++i) {if(i)x<<',';x<<cpu->gte_ctrl[i];}x<<']';
    trace_record(f,"mesh",0,x.str());
}
void trace_vertices(const Frame& f) {
    if(!f.trace) return;
    std::ostringstream x;x << std::setprecision(12) << ",\"vertices\":[";
    for(size_t i=0;i<f.verts.size();++i) {
        if(i)x<<',';const auto& v=f.verts[i];
        x<<'['<<(int16_t)v.sxy<<','<<(int16_t)(v.sxy>>16)<<','<<v.sz<<','<<v.safe;
        for(double p:v.view)x<<','<<p;x<<']';
    }
    x<<']';trace_record(f,"vertices",0,x.str());
}
void trace_face(const Frame& f,uint32_t face,unsigned corners,const char* decision) {
    if(!f.trace) return;
    std::ostringstream x;x<<",\"decision\":\""<<decision<<"\",\"indices\":[";
    const uint32_t w=psx_mod_read_word(face);
    for(unsigned i=0;i<corners;++i){if(i)x<<',';x<<((w>>(8*i))&255);}x<<']';
    trace_record(f,"face",face,x.str());
}

// The GPU skips a primitive wider than 1023 or taller than 511 pixels, so a
// polygon whose corners project safely can still vanish when it fills the
// view up close (the apartment wardrobe). Such polygons are drawn here.
bool oversize(const Frame& f,const int* idx,unsigned corners) {
    int x0=4096,x1=-4096,y0=4096,y1=-4096;
    for(unsigned j=0;j<corners;++j) {
        const uint32_t p=f.verts[idx[j]].sxy;const int x=(int16_t)p,y=(int16_t)(p>>16);
        x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
    }
    return x1-x0>1023 || y1-y0>511;
}
// Bytes still available to host packets this frame.
// Bio Mask worn: the flags its draw tests (first_person.inc), read from guest
// RAM so live frames and in-between images reserve alike.
bool mask_worn() {
    constexpr uint32_t player=0x800d7198u;
    return (psx_mod_read_half(player+0x35c)&2) && psx_mod_read_half(player+0x35e);
}
// Cursor limit for a packet's owner. Current renderer: host pieces and the
// weapon keep the host block as before; the mask and frozen tint use the
// rest. Unified: everything but the mask leaves the mask what the built mesh
// needs while it is worn (one packet per triangle; the tint's otherwise); all
// but the first-person layer leave it 8 KB; all but the sky and that layer
// leave 32 KB for the sky, which is drawn last (the medieval canal's sky
// peaks near 25 KB at FOV 120).
// D17AM3: a scene mesh whose nearest vertex is at least far_z away leaves
// 48 KB for nearer ones. In the heaviest view found (level 28 at FOV 120:
// world 114 KB, props 30 KB, actors 5.5 KB) meshes drawn first otherwise
// took the scene budget and near props and walls later in the frame fell
// back whole to the original renderer, without near clipping. Now distant
// meshes are downgraded first: they have no polygon near enough to be drawn
// here, so they stay native with scene depth (the accepted D17AE renderer).
// DNTTK_UNIFIED_FAR_RESERVE_KB (developer) overrides the 48 KB.
constexpr uint32_t viewmodel_reserve=8*1024, sky_reserve=32*1024, tint_reserve=256, far_z=4096;
uint32_t far_reserve() {static const uint32_t v=1024u*env_int("DNTTK_UNIFIED_FAR_RESERVE_KB",48,0,96);return v;}
// D17AR2: the host world pass draws its pieces nearest first, so each of
// them, near or distant, leaves room only for what is drawn after the room
// walk: the props and actors (the sky and first-person layer keep their own
// reserves). Without it the wider world selection could take the whole frame
// and every prop fell back.
// It leaves what they asked for last frame plus a quarter, two meshes' takeover
// allowance (each mesh is admitted only with its own) and 4 KB, between 24 and
// 64 KB. Before, distant pieces went back to
// the original renderer once a frame held about 80 KB, and it drew them black.
// In such a frame the props and actors themselves no longer leave the far
// reserve: the world already left them their share.
PSX_RL bool host_piece=false,host_frame=false;
PSX_RL_COPY(host_piece) PSX_RL_COPY(host_frame)
uint32_t after_walk_reserve() {
    return std::clamp<uint32_t>(last_after_walk_bytes+last_after_walk_bytes/4+2*takeover_reserve+4096,24*1024,64*1024);
}
constexpr uint32_t mask_reserve=(uint32_t)std::size(bio_mask_mesh)*0x28+tint_reserve;
static_assert(mask_reserve<=mask_frame_bytes,"Bio Mask mesh exceeds its block");
uint32_t cursor_limit(const Frame& f) {
    if(f.biomask) return region_bytes();
    if(!unified()) return host_frame_bytes;
    return region_bytes()-(mask_worn()?mask_reserve:tint_reserve)-(f.viewmodel?0:viewmodel_reserve)-(f.viewmodel || f.sky?0:sky_reserve)-(host_piece?after_walk_reserve():f.far && !(host_frame && f.object)?far_reserve():0);
}
uint32_t budget(const Frame& f) {
    if(!host_arena() || !mask_arena) return 0;
    const uint32_t limit=cursor_limit(f);
    return frame_host_bytes<limit?limit-frame_host_bytes:0;
}
// One packet's address in this frame's region, or 0 when it does not fit.
uint32_t packet_alloc(const Frame& f,uint32_t size) {
    region_after_load();
    uint32_t at=frame_host_bytes;
    if(at<host_frame_bytes && at+size>host_frame_bytes) at=host_frame_bytes;
    if(at<base_region_bytes && at+size>base_region_bytes) at=base_region_bytes;
    if(at>=base_region_bytes && (at-base_region_bytes)/extra_chunk!=(at+size-1-base_region_bytes)/extra_chunk)
        at=base_region_bytes+((at-base_region_bytes)/extra_chunk+1)*extra_chunk;
    if(!host_arena() || !mask_arena || at+size>cursor_limit(f)) return 0;
    frame_host_bytes=at+size;host_bytes_peak=std::max(host_bytes_peak,frame_host_bytes);
    return region_address(at);
}
void screen(const Frame& f,const Vertex& v,double& x,double& y) {
    x=f.g.ofx/65536.0+f.g.h*v.p[0]/v.p[2];y=f.g.ofy/65536.0+f.g.h*v.p[1]/v.p[2];
}
// New corners are floored like the GTE (the host vertex carries the exact
// sub-pixel position). Original corners keep the GTE value.
uint32_t packed_xy(const Frame& f,const Vertex& v) {
    if(v.original>=0) return f.verts[v.original].sxy;
    double x,y;screen(f,v,x,y);x+=v.ex;y+=v.ey;
    const int32_t sx=clamp((int64_t)std::floor(x),-0x400,0x3ff),sy=clamp((int64_t)std::floor(y),-0x400,0x3ff);
    return (uint32_t)(uint16_t)sx | (uint32_t)(uint16_t)sy<<16;
}
// D23AK (developer): DNTTK_LEAN_BISECT=mask turns single PSX_RW_LEAN cuts back
// off, to find which one a difference follows: 1 emit's batched writes, 2
// world's batched record reads, 4 the lean shape, 8 subdivide's early emit, 16
// the inline lround; 32 the settings cache (live_env.cpp); 64 smooth normals'
// face lengths once; 128 the clip planes' guard ratios once a polygon.
// PSX_RW_LEAN read once here as the framework reads it (psx_rw_lean); its
// developer check suspends the cuts for a reference run (g_psx_rw_lean_suspend).
extern "C" PSX_RL int g_psx_rw_lean_suspend;
const bool lean_env=[]{const char* e=std::getenv("PSX_RW_LEAN");return e && e[0]=='1';}();
const unsigned lean_off=[]{const char* t=std::getenv("DNTTK_LEAN_BISECT");return t?(unsigned)std::strtoul(t,nullptr,0):0u;}();
inline bool lean_cut(unsigned bit) {return lean_env && !g_psx_rw_lean_suspend && !(lean_off&bit);}
// D23AK (developer PSX_RW_LEAN=1): std::lround without the library call. For
// finite |x| < 2^52 the fraction x - trunc(x) is exact, so rounding half away
// from zero from it is lround's result; anything else goes to std::lround.
inline long lround_exact(double x) {
    if(!lean_cut(16) || !(std::fabs(x)<4503599627370496.0)) return std::lround(x);
    double t=std::trunc(x);const double d=x-t;
    if(d>=0.5) t+=1.0; else if(d<=-0.5) t-=1.0;
    return (long)t;
}
PSX_RL bool tint_object;
PSX_RL_COPY(tint_object)
uint32_t rgb_word(const Vertex& v) {
    if(tint()) return tint_object?0xc04020u:0x2040c0u;
    uint32_t w=0;
    for(int i=0;i<3;++i) w|=(uint32_t)clamp(lround_exact(v.rgb[i]),0,255)<<(8*i);
    return w;
}
uint32_t uv_word(const Vertex& v) {
    return (uint32_t)clamp(lround_exact(v.uv[0]),0,255) | (uint32_t)clamp(lround_exact(v.uv[1]),0,255)<<8;
}
// Ordering-table slot: world 0x800117d0 (source maximum SZ >> 5), object 0x800104a8
// (AVSZ3 >> 3 with the polygon's +-1 bias). -1 when past the depth limit.
int slot_index(const Frame& f,const Poly& poly,const Vertex* v) {
    if(poly.native_order) return poly.native_slot;
    uint32_t sz[3];
    for(int i=0;i<3;++i) sz[i]=(uint32_t)clamp(lround_exact(poly.key_z>0?poly.key_z:v[i].p[2]),1,0xffff);
    if(!f.object) {
        const uint32_t nearest=(sz[0]+sz[1]+sz[2])/3;
        if((int32_t)(nearest>>2)>=(int32_t)f.far_limit) return -1;
        return (int)std::min<uint32_t>(nearest>>5,0x7ff);
    }
    const int32_t otz=clamp(((int64_t)f.zsf3*(sz[0]+sz[1]+sz[2]))>>12,0,0xffff);
    if(otz>=(int32_t)f.far_limit) return -1;
    return clamp((otz>>3)+poly.bias+(poly.actor?0:object_bias()),0,0x7ff);
}
// D41A: view to world (relative to the eye) for lit corners: v = M d / 4096,
// so d = 4096 M^-1 v. Set by the host walk each frame, cleared at its start.
PSX_RL bool light_frame=false,light_smooth=false; PSX_RL_COPY(light_frame) PSX_RL_COPY(light_smooth)
PSX_RL double light_inv[9];
PSX_RL_COPY(light_inv)
PSX_RL bool light_eye_valid=false; PSX_RL_COPY(light_eye_valid)
PSX_RL double light_eye[3];   // D41P
PSX_RL_COPY(light_eye)
PSX_RL double light_m[9];   // D41S: view = light_m (world - eye) / 4096
PSX_RL_COPY(light_m)
PSX_RL uint32_t image_serial=0;   // D41S: images composed (glows once per image)
PSX_RL_COPY(image_serial)
// D41P2: polygon floors for meshes without one and flat object faces;
// developer DNTTK_POLY_FLOOR=0 keeps D41P's mesh-origin floors alone.
const bool model_bake_floors=[]{const char* t=std::getenv("DNTTK_POLY_FLOOR");return !(t && t[0]=='0');}();
// D41F (DNTTK_SHADOW_PROBE=1, developer): unclipped world corners as emitted
// (eye-relative), for light_shadows.inc to compare with the shadow mesh.
std::mutex shadow_probe_lock;std::vector<std::array<float,3>> shadow_probe_samples;
void shadow_probe_corner(float x,float y,float z) {
    static const bool on=std::getenv("DNTTK_SHADOW_PROBE")!=nullptr;if(!on) return;
    std::lock_guard<std::mutex> g(shadow_probe_lock);
    if(shadow_probe_samples.size()<4096) shadow_probe_samples.push_back({x,y,z});
}

// D41C: Duke's own layers too (weapon, held item, display arms and legs):
// their view-space corners are where they appear before the eye, so world
// lights reach them where the player sees them. The first-person layer's
// translucent faces (the muzzle flash itself) keep their own color.
// D57F: a point for the bake's floor lookup, from the view back to the world,
// carries the view's rounding (under a unit). A model on a 128-unit cell
// line (the LA time portal's pad at x 23552, z 48128, a cell corner) took a
// different floor's light from frame to frame as the eye moved, and its
// lighting flickered. Snapped to 8 units, the same point always finds the
// same cell.
inline float bake_snap(double v) {return (float)(std::floor(v/8.0+0.5)*8.0);}
// D17BO: static props look up their floor from their own position (Frame
// exact_origin). DNTTK_EXACT_ORIGIN=0 (developer) keeps the view's snapped one.
PSX_RL uint64_t exact_origin_used=0,exact_origin_far=0;
PSX_RL_COPY(exact_origin_used) PSX_RL_COPY(exact_origin_far)
bool exact_origin_on() {static const bool v=env_int("DNTTK_EXACT_ORIGIN",1,0,1)!=0;return v;}
// D66F: Duke's first-person model is drawn in its own enlarged view space
// (its pieces' origins 2000-2500 units from the eye), so for the light it
// stood that far ahead, under the floor: no floor bake, the room's lamps out
// of reach, and the gun lost the colored light Duke's body takes. For the
// light only (screen and depth unchanged), its view offsets are scaled so the
// piece's origin sits at arm's length; DNTTK_VIEWMODEL_LIGHT_AT=0 A/B.
double viewmodel_light_scale(const Frame& f) {
    static const int at=env_int("DNTTK_VIEWMODEL_LIGHT_AT",260,0,4000);
    if(!f.viewmodel || at<=0) return 1.0;
    const double t=std::sqrt((double)f.g.tr[0]*f.g.tr[0]+(double)f.g.tr[1]*f.g.tr[1]+(double)f.g.tr[2]*f.g.tr[2]);
    return t>at ? at/t : 1.0;
}
bool lit_frame(const Frame& f,const Poly& poly) {
    if(!light_frame || f.sky || f.biomask || poly.depth_only || f.glow || poly.glow) return false;
    if(f.duke_lit) return unified() && !(f.viewmodel && (poly.command&0x02000000u));
    return unified_scene(f) && !f.viewmodel;
}
// D41K: DNTTK_LIGHT_PROBE=1 (developer): the shader's light terms evaluated
// per lit corner (vertex color, normal kind, N.L, falloff, gain after the
// light limit), summed by owner (world, prop, actor) and by prop mesh, with
// why prop polygons went unlit (sky, glow face, ...) and the image's lights,
// logged every 120 images, to compare how one light reaches walls and props.
struct LightProbe { double n=0,base=0,add=0,gain=0,nl=0,reach=0,one=0,two=0,flat=0; };
PSX_RL_OBJ std::vector<uint32_t> glow_faces; // D41D1/D41K, sorted face records (near_clip_set_glow_faces)
PSX_RL_COPY(glow_faces)
PSX_RL_OBJ std::vector<uint32_t> glow_meshes; // D41AC, sorted meshes of glowing static props (near_clip_set_glow_meshes)
PSX_RL_COPY(glow_meshes)
bool light_probe_on() {static const bool v=std::getenv("DNTTK_LIGHT_PROBE")!=nullptr;return v;}
unsigned light_probe_why[8];std::mutex light_probe_lock;PSX_RL_OBJ LightProbe light_probe[3]; PSX_RL_COPY(light_probe)
PSXModLight light_probe_l[PSX_MOD_MAX_LIGHTS];int light_probe_n=0;float light_probe_amb=1;unsigned light_probe_frames=0;
double probe_limit(double m) {return m>0.35?0.35+0.65*(1.0-std::exp(-(m-0.35)/0.65)):m;}   // gpu_gl_renderer.c lit_col (D41K)
std::unordered_map<uint32_t,LightProbe> light_probe_mesh;std::unordered_map<uint32_t,std::array<unsigned,2>> light_probe_polys;thread_local uint32_t light_probe_cur;
void light_probe_corner(int kind,uint32_t mesh,const double rgb[3],const float w[3],const double fnrm[3],const double* nv) {
    double nn[3]={nv[0],nv[1],nv[2]};const double nl2=nn[0]*nn[0]+nn[1]*nn[1]+nn[2]*nn[2];
    const bool smooth=nl2>0.05*0.05,one=nl2>0.36;
    if(!smooth) {nn[0]=fnrm[0];nn[1]=fnrm[1];nn[2]=fnrm[2];}
    const double len=std::sqrt(nn[0]*nn[0]+nn[1]*nn[1]+nn[2]*nn[2]);if(len<=1e-9) return;
    for(double& x:nn) x/=len;
    const double base=std::max(rgb[0],std::max(rgb[1],rgb[2]))/255.0;
    double add=0,nlsum=0,reach=0;
    for(int i=0;i<light_probe_n;++i) {
        const PSXModLight& L=light_probe_l[i];
        const double d[3]={L.x-w[0],L.y-w[1],L.z-w[2]},dist=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
        if(dist>=L.radius || dist<1e-3) continue;
        double a=1-dist/L.radius;a*=a;
        const double dot=(nn[0]*d[0]+nn[1]*d[1]+nn[2]*d[2])/dist;
        const double nl=one?std::clamp((dot+0.25)/1.25,0.0,1.0):std::fabs(dot);
        const double c=std::max(L.r,std::max(L.g,L.b));
        add+=c*a*(nl*0.85+0.15);nlsum+=nl;reach+=a;
    }
    if(reach<=0) return;
    std::lock_guard<std::mutex> g(light_probe_lock);
    for(LightProbe* pp:{&light_probe[kind],kind>=1?&light_probe_mesh[mesh|(kind==2?1u:0u)]:nullptr}) {
        if(!pp) continue;LightProbe& p=*pp;
        p.n+=1;p.base+=base;p.add+=add;p.nl+=nlsum;p.reach+=reach;
        const double b0=base*light_probe_amb;
        p.gain+=b0>1e-4?(b0+probe_limit(add))/b0:0;
        (one?p.one:smooth?p.two:p.flat)+=1;
    }
}
void light_probe_frame() {
    std::lock_guard<std::mutex> g(light_probe_lock);
    if(++light_probe_frames%120) return;
    static const char* names[3]={"world","prop","actor"};
    for(int k=0;k<3;++k) {
        const LightProbe& p=light_probe[k];
        if(p.n>0) std::fprintf(stderr,"[TTK light probe] %s corners %.0f base %.3f add %.3f gain %.2fx nl %.2f falloff %.3f normals one %.0f two %.0f flat %.0f lights %d\n",
            names[k],p.n,p.base/p.n,p.add/p.n,p.gain/p.n,p.nl/p.n,p.reach/p.n,p.one,p.two,p.flat,light_probe_n);
        light_probe[k]=LightProbe{};
    }
    std::fprintf(stderr,"[TTK light probe] prop polys lit %u sky %u biomask %u depth %u glow %u not-scene %u not-unified %u other %u glow-faces %zu\n",
        light_probe_why[0],light_probe_why[1],light_probe_why[2],light_probe_why[3],light_probe_why[4],light_probe_why[5],light_probe_why[6],light_probe_why[7],glow_faces.size());
    std::memset(light_probe_why,0,sizeof light_probe_why);
    for(int j=0;j<light_probe_n;++j) {const PSXModLight& L=light_probe_l[j];std::fprintf(stderr,"[TTK light probe] light %d at %.0f %.0f %.0f r %.0f rgb %.2f %.2f %.2f flags %.0f\n",j,L.x,L.y,L.z,L.radius,L.r,L.g,L.b,L.flags);}
    std::vector<std::pair<uint32_t,LightProbe>> ms(light_probe_mesh.begin(),light_probe_mesh.end());
    std::sort(ms.begin(),ms.end(),[](const auto& a,const auto& b){return a.second.n>b.second.n;});
    for(size_t i=0;i<ms.size() && i<12;++i) {const LightProbe& p=ms[i].second;
        std::fprintf(stderr,"[TTK light probe]   mesh %08x corners %.0f base %.3f add %.3f gain %.2fx nl %.2f falloff %.3f one %.0f two %.0f\n",
            ms[i].first,p.n,p.base/p.n,p.add/p.n,p.gain/p.n,p.nl/p.n,p.reach/p.n,p.one,p.two);}
    light_probe_mesh.clear();
    {std::string t;char buf[48];for(const auto& kv:light_probe_polys) {std::snprintf(buf,sizeof buf," %08x:%u/%u",kv.first,kv.second[0],kv.second[1]);t+=buf;}
     std::fprintf(stderr,"[TTK light probe] prop meshes lit/unlit:%s\n",t.c_str());light_probe_polys.clear();}
}
// D41C: Duke's third-person body is host-drawn (like the screen-door body)
// while this image carries lights, so it takes them and the dimmed painted
// light. DNTTK_DUKE_LIGHT=0 (developer) leaves him to the original renderer.
bool duke_light_on() {static const bool v=env_int("DNTTK_DUKE_LIGHT",1,0,1)!=0;return v;}
// Packet allocation (0x800117a8/0x80010480) and single-packet OT insert.
// n is 3, or 4 for a quad in PS1 corner order (the GPU draws 0-1-2, 1-2-3).
void emit(Frame& f,const Poly& poly,const Vertex* v,unsigned n=3) {
    tint_object=f.object;
    const int index=f.viewmodel?0:slot_index(f,poly,v);
    if(index<0) {trace_record(f,"far_reject",poly.source);return;}
    const uint32_t size=n==4?(poly.textured?0x34:0x24):(poly.textured?0x28:0x1c);
    if(!f.biomask) {
        frame_demand_bytes+=size;++frame_emits;
        frame_kind_bytes[f.viewmodel?4:f.sky?3:!f.object?0:poly.actor?2:1]+=size;
    }
    const uint32_t prim=packet_alloc(f,size);
    if(!prim) {++packet_skips;trace_record(f,"packet_budget",poly.source);return;}
    // Gouraud packets: color, position and (textured) CLUT/TPAGE/UV per corner.
    const uint32_t stride=poly.textured?12:8,quad=n==4?0x08000000u:0;
    // D23AK (developer PSX_RW_LEAN=1): the corner words in one batched write,
    // the same words in the same order; when it took the batched path the
    // screen words below are the ones just written (no read back).
    const bool lean=lean_cut(1);
    uint32_t colors[4];
    for(unsigned i=0;i<n;++i) colors[i]=rgb_word(v[i]);
    uint32_t lean_words[12];bool lean_written=false;
    if(lean) {
        const uint32_t per=stride/4;
        for(unsigned i=0;i<n;++i) {
            lean_words[per*i]=(i?0:poly.command|quad)|colors[i];
            lean_words[per*i+1]=packed_xy(f,v[i]);
            if(poly.textured) lean_words[per*i+2]=(i==0?poly.clut<<16:i==1?poly.tpage<<16:0)|uv_word(v[i]);
        }
        lean_written=psx_mod_write_words(prim+4,lean_words,per*n)!=0;
    } else
    for(unsigned i=0;i<n;++i) {
        const uint32_t at=prim+4+stride*i;
        psx_mod_write_word(at,(i?0:poly.command|quad)|colors[i]);
        psx_mod_write_word(at+4,packed_xy(f,v[i]));
        if(poly.textured) psx_mod_write_word(at+8,(i==0?poly.clut<<16:i==1?poly.tpage<<16:0)|uv_word(v[i]));
    }
    const uint32_t slot=ordering+(uint32_t)index*8,head=psx_mod_read_word(slot),tag=((size>>2)-1)<<24;
    if(f.viewmodel) {
        double z=0;for(unsigned i=0;i<n;++i) z+=v[i].p[2]/n;
        if(poly.lab_mark) z=1e30;
        held_packets.push_back({prim,tag,z,uint8_t(f.kick_leg || poly.lab_mark?0:1)});
    } else if(!head) {
        psx_mod_write_word(prim,tag);psx_mod_write_word(slot,prim);psx_mod_write_word(slot+4,prim);
        const uint32_t word=bitmap+((uint32_t)index>>5)*4;
        psx_mod_write_word(word,psx_mod_read_word(word)|(0x80000000u>>(index&31)));
    } else {
        psx_mod_write_word(slot,prim);psx_mod_write_word(prim,tag|(head&0xffffff));
    }
    // Host precise vertices (D17A): new corners at their exact sub-pixel
    // position, original mesh corners at the GTE's integer one (they meet the
    // original renderer's neighboring polygons exactly), every corner with its
    // view depth so the GPU maps the texture with correct perspective instead
    // of the PS1's affine warp across a polygon beside the eye.
    double trace_raster[4][4];
    // D17AM2: translucent faces keep painter order (no depth test or write).
    // D36O: the held weapon and arms are depth-tested among themselves
    // (Modernized). Painted farthest-first alone, two nearly equally deep
    // faces that overlap on screen (the Energy Weapon's white bracket and the
    // housing face above Duke's right hand) swapped order between the game's
    // frames and the redraws and a corner blinked while walking and turning
    // (user video 2026-11-28 15:20). Their view depth is compressed into a
    // thin slice just beyond the depth curve's 16 (1 - 16/z: about 0.0003 to
    // 0.003), nearer than the room, so they stay in front of it as before and
    // their own faces meet per pixel, the same in every frame (the classic
    // viewmodel depth range). Translucent faces test without writing; the
    // kick leg stays painted first, behind (D08A53), the Bio Mask last, in
    // front (D08A26); lab marks stay first.
    // DNTTK_VIEWMODEL_DEPTH=0 (developer) keeps painter order alone.
    static const bool vm_depth_on=env_int("DNTTK_VIEWMODEL_DEPTH",1,0,1)!=0;
    const bool vm_depth=f.viewmodel && vm_depth_on && input_modernized() && !f.kick_leg && !f.biomask && !poly.lab_mark;
    const bool vm_test_only=vm_depth && (poly.command&0x02000000u);
    // D17BX: a static prop's own translucent faces (a glow sheet set in a
    // window recess, LEVEL 7's vats) test the scene's depth without writing
    // it: in painter order alone the game's slot put the sheet after the vat
    // in front of it, and the glow showed through the vat's side. The host's
    // glows (second bank) and planar shadows keep their rules.
    // DNTTK_PROP_TRANSLUCENT_DEPTH=0 (developer) keeps painter order alone.
    // D53I: only the game's own prop meshes; a host copy drawn from the
    // second bank (f.borrowed: D53's security TV, whose glow ring keeps its
    // own slot rule) stays out, as the host glows do.
    static const bool prop_tl_depth=env_int("DNTTK_PROP_TRANSLUCENT_DEPTH",1,0,1)!=0;
    const bool prop_test_only=(poly.glow_depth && unified_scene(f)) || (prop_tl_depth && f.static_prop && !f.viewmodel && !f.borrowed && !poly.foreign && !poly.shade &&
        (poly.command&0x02000000u) && unified_scene(f));
    const bool painter=!prop_test_only && ((f.viewmodel && !vm_depth) || f.sky || (unified_scene(f) && (poly.command&0x02000000u) && !poly.shade));
    const bool lit=lit_frame(f,poly);
    if(light_probe_on() && light_frame && f.object && !f.viewmodel) {
        std::lock_guard<std::mutex> g(light_probe_lock);
        const int why=lit?0:f.sky?1:f.biomask?2:poly.depth_only?3:(f.glow||poly.glow)?4:!f.scene?5:!unified()?6:7;
        ++light_probe_why[why];
        ++light_probe_polys[light_probe_cur|(poly.actor?1u:0u)][lit?0:1];
    }
    {
        uint32_t poly_floor=0;float poly_fn[3]={0,0,0};   // D41P2
        // D17BN: a decal lies on its surface (blood on a floor: within a few
        // units, some slightly inside it), and the shader lights a model
        // fragment from a floor's bake on the side of the floor plane the
        // fragment is on (D41P). On the plane that test is decided by the
        // rounding of world positions recomputed from the view every frame:
        // straight-edged parts of a pool switched between the lit top and
        // the unlit side while the view moved. The lighting position of a
        // decal's corners (only that: the polygon and its depth stay where
        // they are) is lifted decal_light_lift units off its face toward the
        // eye, the visible side. Developer DNTTK_DECAL_LIGHT_LIFT=0.
        double decal_lift[3]={0,0,0};
        if(lit && poly.decal && n>=3) {
            static const double lift_units=env_int("DNTTK_DECAL_LIGHT_LIFT",16,0,64);
            const double* a=v[0].p;const double* b=v[1].p;const double* c=v[2].p;
            const double e1[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]},e2[3]={c[0]-a[0],c[1]-a[1],c[2]-a[2]};
            double fn[3]={e1[1]*e2[2]-e1[2]*e2[1],e1[2]*e2[0]-e1[0]*e2[2],e1[0]*e2[1]-e1[1]*e2[0]};
            const double l=std::sqrt(fn[0]*fn[0]+fn[1]*fn[1]+fn[2]*fn[2]);
            if(l>1e-9 && lift_units>0) {
                const double s=(fn[0]*a[0]+fn[1]*a[1]+fn[2]*a[2])>0 ? -lift_units/l : lift_units/l;   // toward the eye (view origin)
                const double* m=light_inv;
                for(int k=0;k<3;++k) decal_lift[k]=(m[3*k]*fn[0]+m[3*k+1]*fn[1]+m[3*k+2]*fn[2])*s;
            }
        }
        for(unsigned i=0;i<n;++i) {
            const uint32_t addr=prim+8+stride*i,word=lean_written?lean_words[stride/4*i+1]:psx_mod_read_word(addr);
            int32_t x16=(int32_t)(int16_t)word*65536,y16=(int32_t)(int16_t)(word>>16)*65536;
            if(pgxp_mesh_geometry() && v[i].original>=0) {
                x16=f.verts[v[i].original].x16;y16=f.verts[v[i].original].y16;
            } else if(v[i].original<0) {
                double x,y;screen(f,v[i],x,y);x+=v[i].ex;y+=v[i].ey;
                const double fx=std::floor(x),fy=std::floor(y);
                if(fx==(double)(int16_t)word && fy==(double)(int16_t)(word>>16)) {
                    x16=(int32_t)std::lround(x*65536.0);y16=(int32_t)std::lround(y*65536.0);
                }
            }
            // The first-person weapon is drawn last on purpose (D12): exact
            // perspective, but never depth-tested against the room.
            // Screen snapping moves a corner along the source plane, not in Z.
            // Re-evaluate depth at that raster position so independent floor /
            // prop subdivisions cannot turn a shared plane into intersecting
            // triangles. Keep texture perspective and visible PS1 snapping.
            static const bool depth_fix=env_int("DNTTK_PLANE_DEPTH",1,0,1)!=0;
            const double depth=vm_depth ? 16.0+v[i].p[2]*1e-4 : (depth_fix ? near_raster_depth(poly.depth_plane,f.g,x16/65536.0,y16/65536.0,v[i].p[2]) : v[i].p[2])*poly.depth_scale;
            if(f.trace) {trace_raster[i][0]=x16/65536.0;trace_raster[i][1]=y16/65536.0;trace_raster[i][2]=v[i].p[2];trace_raster[i][3]=painter?-v[i].p[2]:depth;}
            // D53I: the depth mode and the texture bank are independent: a
            // second-bank face that tests depth only still samples the second
            // bank (it once fell back to retail VRAM at the same coordinates).
            const uint32_t depth_mode=poly.depth_only?2u:(poly.depth_test_only || vm_test_only || prop_test_only)?1u:0u;
            const uint32_t bank=(f.borrowed || poly.foreign)?PSX_MOD_HOST_BANK:0u;
            if(f.nv_glow || poly.clut_bank || (bank && depth_mode)) {
                // D08A44: the same modes as below, plus the night-vision remap;
                // D08A46: plus a key card's palette from the second bank.
                const uint32_t mode=depth_mode|bank|
                    (f.nv_glow?PSX_MOD_HOST_REMAP:0u)|(poly.clut_bank?PSX_MOD_HOST_CLUT_BANK:0u);
                psx_mod_gpu_host_vertex_mode(addr,word,x16,y16,(float)v[i].p[2],poly.textured?(float)std::clamp(v[i].uv[0],0.0,255.0):-1.0f,poly.textured?(float)std::clamp(v[i].uv[1],0.0,255.0):-1.0f,(float)(painter?-v[i].p[2]:depth),(float)f.coverage,mode);
            } else
            (poly.depth_only?psx_mod_gpu_host_vertex_depth_only:(poly.depth_test_only || vm_test_only || prop_test_only)?psx_mod_gpu_host_vertex_test_only:(f.borrowed || poly.foreign)?psx_mod_gpu_host_vertex_foreign:psx_mod_gpu_host_vertex_coverage)(addr,word,x16,y16,(float)v[i].p[2],poly.textured?(float)std::clamp(v[i].uv[0],0.0,255.0):-1.0f,poly.textured?(float)std::clamp(v[i].uv[1],0.0,255.0):-1.0f,(float)(painter?-v[i].p[2]:depth), (float)f.coverage);
            if(lit) {
                const double ls=viewmodel_light_scale(f);
                const double ps[3]={v[i].p[0]*ls,v[i].p[1]*ls,v[i].p[2]*ls};
                const double* p=ps;const double* m=light_inv;
                const float wx=(float)(m[0]*p[0]+m[1]*p[1]+m[2]*p[2]+decal_lift[0]),wy=(float)(m[3]*p[0]+m[4]*p[1]+m[5]*p[2]+decal_lift[1]),wz=(float)(m[6]*p[0]+m[7]*p[1]+m[8]*p[2]+decal_lift[2]);
                const double* nv=v[i].n;
                if(light_probe_on() && n>=3) {
                    double q[3][3];
                    for(int c=0;c<3;++c) {const double* r=v[c].p;for(int k=0;k<3;++k) q[c][k]=m[3*k]*r[0]+m[3*k+1]*r[1]+m[3*k+2]*r[2];}
                    const double e1[3]={q[1][0]-q[0][0],q[1][1]-q[0][1],q[1][2]-q[0][2]},e2[3]={q[2][0]-q[0][0],q[2][1]-q[0][1],q[2][2]-q[0][2]};
                    const double fn[3]={e1[1]*e2[2]-e1[2]*e2[1],e1[2]*e2[0]-e1[0]*e2[2],e1[0]*e2[1]-e1[1]*e2[0]};
                    const float w3[3]={wx,wy,wz};
                    light_probe_corner(!f.object?0:poly.actor?2:1,light_probe_cur,v[i].rgb,w3,fn,nv);
                }
                if(!f.object && v[i].original>=0) shadow_probe_corner(wx,wy,wz);   // D41F developer probe
                // D41P: a model takes the fixed lamps from the bake of the floor
                // under its mesh's origin (the GTE translation), as Quake's
                // R_LightPoint; none found: the live lamps, as before.
                if(f.floor_surf<0) {
                    f.floor_surf=0;
                    if(light_eye_valid) {
                        const double t[3]={(double)f.g.tr[0]*ls,(double)f.g.tr[1]*ls,(double)f.g.tr[2]*ls};
                        double o[3];for(int k=0;k<3;++k) o[k]=m[3*k]*t[0]+m[3*k+1]*t[1]+m[3*k+2]*t[2]+light_eye[k];
                        // D17BO: from the view back to the world, the origin
                        // carries the view's rounding (under a unit), and the
                        // eye differs between a live image and its redraws.
                        // The subway train's origin (z 39932) lies on the
                        // snap's own boundary (half way between 39928 and
                        // 39936, a cell line): it took two floors' light in
                        // turn, image by image, and blinked as Duke walked.
                        // A static prop takes its exact position instead (when
                        // it agrees with the view's to 16 units).
                        bool exact=false;
                        if(f.exact_origin) {
                            exact=true;
                            for(int k=0;k<3;++k) exact&=std::abs(o[k]-(double)f.origin[k])<16.0;
                            if(exact) for(int k=0;k<3;++k) o[k]=(double)f.origin[k];
                            ++(exact?exact_origin_used:exact_origin_far);
                            // Developer DNTTK_EXACT_ORIGIN_TRACE=1: fallbacks and a tally (per process).
                            static const bool eo_trace=std::getenv("DNTTK_EXACT_ORIGIN_TRACE")!=nullptr;
                            if(eo_trace && ((!exact && exact_origin_far<=64) || (exact_origin_used+exact_origin_far)%20000==0))
                                std::fprintf(stderr,"[TTK exact origin] %s mesh %08x record %d %d %d view %.1f %.1f %.1f used %llu far %llu\n",exact?"tally":"far",
                                    f.mesh,f.origin[0],f.origin[1],f.origin[2],o[0],o[1],o[2],(unsigned long long)exact_origin_used,(unsigned long long)exact_origin_far);
                        }
                        // D57F: the time machine's top hangs 2450-4200 units
                        // over its pad, whose lamp lit it from the floor as if
                        // beside it: it takes the live lamps (f.hanging).
                        if(!f.hanging)
                        f.floor_surf=exact ? lamp_bake_floor((float)o[0],(float)o[1],(float)o[2]) : lamp_bake_floor(bake_snap(o[0]),(float)o[1],bake_snap(o[2]));
                        // Developer: DNTTK_FLOOR_TRACE_MESH=<hex mesh> logs its lookups.
                        if(static const uint32_t tm=[]{const char* e=std::getenv("DNTTK_FLOOR_TRACE_MESH");return e?(uint32_t)std::strtoul(e,nullptr,16):0u;}();tm && light_probe_cur==tm)
                            std::fprintf(stderr,"[TTK floor] mesh %08x origin %.2f %.2f %.2f floor %lld\n",tm,o[0],o[1],o[2],(long long)f.floor_surf);
                        if(!f.floor_surf && std::getenv("DNTTK_BAKE_CENSUS")) {static thread_local unsigned k;if(k++%400==0) std::fprintf(stderr,"[TTK bake census] no floor: mesh %08x object %d viewmodel %d duke %d at %.0f %.0f %.0f\n",f.mesh,(int)f.object,(int)f.viewmodel,(int)f.duke_lit,o[0],o[1],o[2]);}
                    }
                }
                // D41P2: a mesh whose origin finds no floor (a door or lift at its
                // room's corner, a prop beside a ledge) and flat object faces take
                // the floor under the polygon's own center; a flat face is sent
                // with its face normal (two-sided, as the shader derives it), so
                // the shader reads the floor's lit side as for a model.
                const bool smooth=nv[0]!=0 || nv[1]!=0 || nv[2]!=0;
                if(i==0) {
                    poly_floor=0;
                    if(model_bake_floors && light_eye_valid && !poly.surface && !f.hanging && (!smooth || f.floor_surf==0)) {
                        if(!smooth && f.floor_surf>0) poly_floor=(uint32_t)f.floor_surf;   // a prop: its own floor first
                        else {
                            double c[3]={0,0,0};
                            for(unsigned j=0;j<n;++j) for(int k=0;k<3;++k) c[k]+=ls*(m[3*k]*v[j].p[0]+m[3*k+1]*v[j].p[1]+m[3*k+2]*v[j].p[2])/n;
                            poly_floor=lamp_bake_floor(bake_snap(c[0]+light_eye[0]),(float)(c[1]+light_eye[1]),bake_snap(c[2]+light_eye[2]));
                        }
                        if(poly_floor && !smooth && n>=3) {
                            double q[3][3];
                            for(int c2=0;c2<3;++c2) for(int k=0;k<3;++k) q[c2][k]=m[3*k]*v[c2].p[0]+m[3*k+1]*v[c2].p[1]+m[3*k+2]*v[c2].p[2];
                            const double e1[3]={q[1][0]-q[0][0],q[1][1]-q[0][1],q[1][2]-q[0][2]},e2[3]={q[2][0]-q[0][0],q[2][1]-q[0][1],q[2][2]-q[0][2]};
                            double fn[3]={e1[1]*e2[2]-e1[2]*e2[1],e1[2]*e2[0]-e1[0]*e2[2],e1[0]*e2[1]-e1[1]*e2[0]};
                            const double l=std::sqrt(fn[0]*fn[0]+fn[1]*fn[1]+fn[2]*fn[2]);
                            if(l>1e-9) for(int k=0;k<3;++k) poly_fn[k]=(float)(0.3*fn[k]/l);   // under 0.6: two-sided
                            else poly_floor=0;
                        }
                    }
                    bake_census_count(smooth ? (f.floor_surf>0?3u:poly_floor?5u:4u) : poly.surface ? 0u : poly_floor ? 5u : f.object ? 2u : 1u);
                }
                // D41AC: the no-emitter mark rides the surface word.
                // D57X: Duke and his weapon take the models-only lights (a
                // window shaft's light on him, prop_lights.cpp shaft_light).
                const uint32_t ne=(f.object && f.no_emitter ? PSX_MOD_SURF_NO_EMITTER : 0u)|(f.duke_model || f.duke_lit ? PSX_MOD_SURF_MODEL_LIGHTS : 0u);
                if(!smooth && poly_floor) psx_mod_gpu_host_vertex_world_normal_surface(addr,word,wx,wy,wz,poly_fn[0],poly_fn[1],poly_fn[2],poly_floor|ne);
                else if(smooth && f.floor_surf<=0 && poly_floor) psx_mod_gpu_host_vertex_world_normal_surface(addr,word,wx,wy,wz,(float)nv[0],(float)nv[1],(float)nv[2],poly_floor|ne);
                else if((nv[0]!=0 || nv[1]!=0 || nv[2]!=0) && f.floor_surf>0) psx_mod_gpu_host_vertex_world_normal_surface(addr,word,wx,wy,wz,(float)nv[0],(float)nv[1],(float)nv[2],(uint32_t)f.floor_surf|ne);
                else if(nv[0]!=0 || nv[1]!=0 || nv[2]!=0) {
                    if(ne) psx_mod_gpu_host_vertex_world_normal_surface(addr,word,wx,wy,wz,(float)nv[0],(float)nv[1],(float)nv[2],ne);
                    else psx_mod_gpu_host_vertex_world_normal(addr,word,wx,wy,wz,(float)nv[0],(float)nv[1],(float)nv[2]);
                }
                else if(poly.surface) {psx_mod_gpu_host_vertex_world_surface(addr,word,wx,wy,wz,poly.surface|ne);++baked_corners;}   // D41M
                else if(ne) psx_mod_gpu_host_vertex_world_surface(addr,word,wx,wy,wz,ne);
                else psx_mod_gpu_host_vertex_world(addr,word,wx,wy,wz);
            }
        }
        ++precise_triangles;
    }
    if(f.trace) {
        std::ostringstream x;x<<std::setprecision(12)<<",\"packet\":"<<prim<<",\"slot\":"<<index
          <<",\"command\":"<<poly.command<<",\"rank\":"<<poly.coplanar_rank;
        if(poly.textured) x<<",\"clut\":"<<poly.clut<<",\"tpage\":"<<poly.tpage<<",\"uv\":["<<poly.uv[0]<<','<<poly.uv[1]<<','<<poly.uv[2]<<','<<poly.uv[3]<<']';
        x<<",\"xy_depth\":[";
        for(unsigned i=0;i<n;++i) {
            if(i)x<<',';x<<'[';for(int j=0;j<4;++j){if(j)x<<',';x<<trace_raster[i][j];}x<<']';
        }
        x<<']';trace_record(f,"emit",poly.source,x.str());
    }
    ++f.emitted;f.stats->triangles+=n-2;
}
Vertex mid(const Vertex& a,const Vertex& b,double t) {
    Vertex m{};
    for(int i=0;i<3;++i){m.p[i]=a.p[i]+(b.p[i]-a.p[i])*t;m.rgb[i]=a.rgb[i]+(b.rgb[i]-a.rgb[i])*t;}
    for(int i=0;i<2;++i) m.uv[i]=a.uv[i]+(b.uv[i]-a.uv[i])*t;
    for(int i=0;i<3;++i) m.n[i]=a.n[i]+(b.n[i]-a.n[i])*t;
    // The snap error is linear along the edge on screen: screen parameter from
    // the view-space one (perspective) where both ends are in front of the eye.
    const double den=a.p[2]+t*(b.p[2]-a.p[2]);
    const double sp=a.p[2]>0 && b.p[2]>0 && den>0 ? t*b.p[2]/den : t;
    m.ex=a.ex+(b.ex-a.ex)*sp;m.ey=a.ey+(b.ey-a.ey)*sp;
    m.original=-1;return m;
}
// Screen extent past which the GPU would skip a primitive (1023x511), with
// a margin for corner snapping.
bool unified_oversize(const Frame& f,const Vertex* v,size_t n) {
    double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
    for(size_t i=0;i<n;++i) {double x,y;screen(f,v[i],x,y);x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);}
    return x1-x0>1000 || y1-y0>500;
}
// Split in view space, so each piece is perspective-correct at its corners
// and sorts by its own depth.
void subdivide(Frame& f,const Poly& poly,const Vertex* v,unsigned depth) {
    // D23AK (developer PSX_RW_LEAN=1): unified geometry decides on the size
    // limit alone, so a piece that is not split is emitted before the edge
    // lengths and depth range below are computed (they are read only for a
    // split); the split itself takes the unchanged path.
    if(lean_cut(8) && unified_scene(f)) {
        const bool wanted=unified_oversize(f,v,3);
        if(!wanted || depth>=max_depth || budget(f)<split_reserve) {
            if(wanted) ++f.stats->budget_hits;
            emit(f,poly,v);return;
        }
    }
    double sx[3],sy[3];
    for(int i=0;i<3;++i) screen(f,v[i],sx[i],sy[i]);
    int longest=0;double length=0;
    for(int i=0;i<3;++i) {
        const int j=(i+1)%3;const double l=std::hypot(sx[j]-sx[i],sy[j]-sy[i]);
        if(l>length){length=l;longest=i;}
    }
    double zmin=v[0].p[2],zmax=v[0].p[2];
    for(int i=1;i<3;++i){zmin=std::min(zmin,v[i].p[2]);zmax=std::max(zmax,v[i].p[2]);}
    // The GPU maps textures with correct perspective, so pieces outside
    // unified geometry are split only to keep their sort depth local
    // (a long wall must not sort as one polygon against what stands by it).
    // D17AM2: pieces share their source's ordering slot, so the only reason
    // left to split is the GPU's primitive size limit.
    const bool wanted=unified_scene(f) ? unified_oversize(f,v,3)
        : length>precise_split_pixels() || (zmax>zmin*precise_depth_ratio() && length>32);
    if(!wanted || depth>=max_depth || budget(f)<split_reserve) {
        if(wanted) ++f.stats->budget_hits;
        emit(f,poly,v);return;
    }
    const int a=longest,b=(longest+1)%3,c=(longest+2)%3;
    // Split where the edge's dominant texture coordinate is a whole texel:
    // packets carry integer UVs, and near the eye one texel spans many
    // pixels, so a rounded midpoint would kink straight texture lines.
    double t=0.5;
    const int axis=std::abs(v[b].uv[0]-v[a].uv[0])>=std::abs(v[b].uv[1]-v[a].uv[1])?0:1;
    const double span=v[b].uv[axis]-v[a].uv[axis];
    if(std::abs(span)>=2) t=std::clamp((std::round(v[a].uv[axis]+span/2)-v[a].uv[axis])/span,0.25,0.75);
    const Vertex m=mid(v[a],v[b],t);
    const Vertex first[3]={v[a],m,v[c]},second[3]={m,v[b],v[c]};
    subdivide(f,poly,first,depth+1);subdivide(f,poly,second,depth+1);
}
// The point where edge a-b crosses a plane, computed from the edge's
// lexicographically smaller end. Two polygons sharing an edge walk it in
// opposite directions; mid(a,b,t) and mid(b,a,1-t) differ in the last bits,
// and after flooring to whole pixels the shared corner could land one pixel
// apart: a hairline crack that moved with the camera (D17 showed it on most
// in-between images beside door frames and wall corners).
bool vertex_less(const Vertex& a,const Vertex& b) {
    for(int i=0;i<3;++i) if(a.p[i]!=b.p[i]) return a.p[i]<b.p[i];
    return false;
}
Vertex edge_cut(const Vertex& a,const Vertex& b,double da,double db) {
    if(vertex_less(b,a)) return mid(b,a,db/(db-da));
    return mid(a,b,da/(da-db));
}
// Inside when >= 0: near plane and the four guard-band planes.
// Guard planes use angular ratios (see guard_xr/guard_yr), but never less
// than the native 480x240-pixel band: at wide FOVs H is small (92 at FOV 120)
// and the ratio alone ended near the 4:3 edge, so host pieces in the 16:9
// margins were clipped away (D17AM2).
double plane(const Vertex& v,int k,double h) {
    const double gx=std::max(guard_xr,480/h),gy=std::max(guard_yr,240/h);
    switch(k) {
        case 0: return v.p[2]-near_z;
        case 1: return gx*v.p[2]-v.p[0];
        case 2: return gx*v.p[2]+v.p[0];
        case 3: return gy*v.p[2]-v.p[1];
        default: return gy*v.p[2]+v.p[1];
    }
}
// D23AK (developer PSX_RW_LEAN=1, bit 128): plane() with its two guard ratios
// computed once per polygon instead of at every call (the same expressions).
inline double plane_g(const Vertex& v,int k,double gx,double gy) {
    switch(k) {
        case 0: return v.p[2]-near_z;
        case 1: return gx*v.p[2]-v.p[0];
        case 2: return gx*v.p[2]+v.p[0];
        case 3: return gy*v.p[2]-v.p[1];
        default: return gy*v.p[2]+v.p[1];
    }
}
double det(const double* a,const double* b,const double* c) {
    return a[0]*(b[1]*c[2]-b[2]*c[1])-a[1]*(b[0]*c[2]-b[2]*c[0])+a[2]*(b[0]*c[1]-b[1]*c[0]);
}
// Clip and draw one polygon. Quads are PS1 order (v0 v1 v2 v3 = two rows),
// so the outline is 0 1 3 2.
// World and object matrices quantize their translations independently.
// Resolve the resulting contact uncertainty in favor of static props,
// matching their existing foreground OT priority, within two game units
// along the surface normal. Never give actors or weapons this tolerance.
// D17AC: the retail payphone's textured back is embedded about 10-11 world
// units in its mounting wall. Preserve its raster/UV geometry and native
// ordering, but allow that verified panel 16 units of contact depth from the
// open side only. It still loses to nearer occluders.
// D17AL: host pieces and scene-depth native packets share this rule, so a
// prop's depth does not change where it moves between the two paths.
// D17BI: a flat prop (every vertex on one plane: the OBEY OR DIE apartment
// magazines on their desk, papers, posters) is a decal on whatever it lies
// on, often another prop with the same allowance. The magazines' corners are
// exactly on the desk top, so the two tied and the depth test picked by
// rounding as the view moved: they broke up and flickered. The original
// paints the small prop after the surface it lies on; a flat prop takes
// twice the allowance, so it wins over its surface (prop or world) by two
// units, and anything nearer still hides it. Developer:
// DNTTK_FLAT_PROP_CONTACT=2 restores the plain prop rule.
// Returns the amount to subtract from a view-space plane distance d.
// D17CH: the counter desk (backless_model) stands turned about 5 degrees
// against its room's wall, one corner 7 units from it and the other 37. The
// user saw the wall break through the desk's lower left side for a frame
// while stepping back and forth in front of it (not reproduced in the lab).
// Its faces take 32 units of contact depth from either side, and two slots
// of lead in painter order, so the wall it nearly touches stays behind it.
// It still loses to anything nearer than that. Developer:
// DNTTK_DESK_CONTACT=0 keeps the plain prop rule.
bool desk_contact_on() {static const bool v=env_int("DNTTK_DESK_CONTACT",1,0,1)!=0;return v;}
constexpr int desk_contact_units=32,desk_slot_lead=2;
// D17CJ: an upright flat prop is a sheet on a wall (a sliding secret door, a
// poster, a ladder). DUKE HILL's open bookcase door stands 3 units behind
// the shelf wall it slid over, which the original paints it on; the room and
// the prop are rounded to the GTE's grid separately, so the gap between the
// two planes moves with the view and at times used up the 4 units a flat
// prop had: the whole sheet swapped with the wall as Duke turned. Developer:
// DNTTK_SHEET_PROP_CONTACT=4 restores the flat rule.
double prop_contact_shift(double d,bool phone_back,bool flat=false,bool desk=false,bool sheet=false) {
    static const int contact=env_int("DNTTK_PROP_CONTACT",2,0,2);
    static const int flat_contact=env_int("DNTTK_FLAT_PROP_CONTACT",4,0,16);
    static const int sheet_contact=env_int("DNTTK_SHEET_PROP_CONTACT",8,0,16);
    static const bool phone_depth=env_int("DNTTK_PHONE_BACK_DEPTH",1,0,1)!=0;
    const int allowance=desk && desk_contact_on() ? desk_contact_units :
        phone_back && phone_depth && d>0 ? 16:sheet && contact ? sheet_contact:flat && contact ? flat_contact:contact;
    return std::copysign(std::min((double)allowance,std::abs(d)*0.5),d);
}
// D17AV: smooth quad shading (draw). The break shows as a change of slope
// along the diagonal, which the eye picks out even when small: slot 8's left
// panel breaks at a twist of 7 (corner 0x39 against 0x32), clearly visible.
// Below 2 (one color step) there is nothing to see.
constexpr int smooth_quad_twist=2;
PSX_RL uint64_t smooth_quad_count=0,smooth_quad_joins=0;
PSX_RL_COPY(smooth_quad_count) PSX_RL_COPY(smooth_quad_joins)
// Developer console "smoothquads [on|off|default]" overrides it for the
// session in live frames (A/B shots at 60 Hz; redraw workers keep the
// switch).
std::atomic<int> smooth_quads_override{-1};
// D23AR: the break is a change of slope across the face; on a quad only a
// few pixels across the four-triangle blend changes nothing anyone can see
// and costs three more triangles (43% of the world's emission at the
// GOLD AND GUNS top-level view, most of it far faces). A quad is blended
// only when its screen extent (the larger of width and height, native GTE
// pixels) reaches smooth_quad_min_px. Developer DNTTK_SMOOTH_MIN_PX=0 blends
// every quad, as before; console "smoothquads min <px>" for the session
// (live frames; the redraw workers keep the starting value).
std::atomic<int> smooth_min_override{-1};
double smooth_quad_min_px() {
    static const int v=env_int("DNTTK_SMOOTH_MIN_PX",8,0,256);
    const int o=smooth_min_override.load(std::memory_order_relaxed);
    return o<0 ? v : o;
}
PSX_RL uint64_t smooth_quad_small=0;
PSX_RL_COPY(smooth_quad_small)
PSX_RL uint64_t small_models=0;
PSX_RL_COPY(small_models)
template<class Shape> bool smooth_quad_large(const Frame& f,const Shape& shape) {
    const double min=smooth_quad_min_px();
    if(min<=0) return true;
    double x0=1e18,x1=-1e18,y0=1e18,y1=-1e18;
    for(const auto& v:shape) {
        if(v.p[2]<=0) return true;
        double x,y;screen(f,v,x,y);
        x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
    }
    if(std::max(x1-x0,y1-y0)>=min) return true;
    ++smooth_quad_small;return false;
}
bool smooth_quads() {
    static const bool on=env_int("DNTTK_SMOOTH_QUADS",1,0,1)!=0;
    const int o=smooth_quads_override.load(std::memory_order_relaxed);
    return o<0 ? on : o!=0;
}
bool smooth_twist(const uint32_t* colors) {
    for(int c=0;c<3;++c) {
        auto ch=[&](int k) {return (int)((colors[k]>>(8*c))&0xff);};
        if(std::abs(ch(0)+ch(3)-ch(1)-ch(2))>=smooth_quad_twist) return true;
    }
    return false;
}
// D17AV: whether corner s's texture coordinates follow from triangle p q r's
// map over their plane (within half a texel): then any split of the four
// corners shows the same texture.
bool one_texture_map(const Vertex& p,const Vertex& q,const Vertex& r,const Vertex& s) {
    double u[3],v[3],w[3];
    for(int k=0;k<3;++k) {u[k]=q.p[k]-p.p[k];v[k]=r.p[k]-p.p[k];w[k]=s.p[k]-p.p[k];}
    auto dot=[](const double* a,const double* b) {return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
    const double uu=dot(u,u),uv=dot(u,v),vv=dot(v,v),wu=dot(w,u),wv=dot(w,v),den=uu*vv-uv*uv;
    if(std::abs(den)<1e-9) return false;
    const double alpha=(wu*vv-wv*uv)/den,beta=(wv*uu-wu*uv)/den;
    for(int k=0;k<2;++k)
        if(std::abs(p.uv[k]+alpha*(q.uv[k]-p.uv[k])+beta*(r.uv[k]-p.uv[k])-s.uv[k])>=0.5) return false;
    return true;
}
// D17AV: a flat square the level builds from two triangles has the same
// break along their shared edge (slot 8's left panel: (60,79,78) and
// (60,79,61), corner 60 lit). Two opaque triangles of one world mesh that
// share an edge, lie in one plane, form a convex quad, carry one texture
// mapping (the fourth corner's texture coordinates follow from the other
// triangle's) and the same rank are drawn as that quad, so draw() shades it
// smoothly; only when the colors would break. polys: one mesh's, ranked.
void join_smooth_pairs(const Frame& f,std::vector<Poly>& polys) {
    std::vector<bool> gone(polys.size(),false);
    auto sub=[](const double* a,const double* b,double* o) {for(int k=0;k<3;++k) o[k]=a[k]-b[k];};
    auto dot=[](const double* a,const double* b) {return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
    auto cross=[](const double* a,const double* b,double* o) {o[0]=a[1]*b[2]-a[2]*b[1];o[1]=a[2]*b[0]-a[0]*b[2];o[2]=a[0]*b[1]-a[1]*b[0];};
    for(size_t i=0;i<polys.size();++i) {
        Poly& a=polys[i];
        if(gone[i] || a.count!=3 || (a.command&0x02000000u)) continue;
        for(size_t j=i+1;j<polys.size();++j) {
            const Poly& b=polys[j];
            if(gone[j] || b.count!=3 || b.coplanar_rank!=a.coplanar_rank || b.command!=a.command || b.textured!=a.textured
               || (a.textured && (b.clut!=a.clut || b.tpage!=a.tpage)) || b.depth_push!=a.depth_push) continue;
            // Shared edge: corners of a found in b.
            int in_b[3],shared=0,lone_a=-1;
            for(int x=0;x<3;++x) {
                in_b[x]=-1;for(int y=0;y<3;++y) if(a.idx[x]==b.idx[y]) in_b[x]=y;
                if(in_b[x]>=0) ++shared; else lone_a=x;
            }
            if(shared!=2) continue;
            int lone_b=-1;for(int y=0;y<3;++y) if(b.idx[y]!=a.idx[(lone_a+1)%3] && b.idx[y]!=a.idx[(lone_a+2)%3]) lone_b=y;
            bool same=true;
            for(int x=0;x<3;++x) if(in_b[x]>=0) same&=a.colors[x]==b.colors[in_b[x]] && (!a.textured || a.uv[x]==b.uv[in_b[x]]);
            if(!same) continue;
            const int ip=lone_a,iq=(lone_a+1)%3,ir=(lone_a+2)%3;
            const double* P=f.verts[a.idx[ip]].view;const double* Q=f.verts[a.idx[iq]].view;
            const double* R=f.verts[a.idx[ir]].view;const double* S=f.verts[b.idx[lone_b]].view;
            double u[3],v[3],w[3],n[3];sub(Q,P,u);sub(R,P,v);sub(S,P,w);cross(u,v,n);
            const double len=std::sqrt(dot(n,n));
            if(len<1e-9 || std::abs(dot(n,w))/len>1e-3) continue;
            // Convex: P and S on opposite sides of the shared edge Q-R.
            double e[3],pq[3],sq[3],c1[3],c2[3];sub(R,Q,e);sub(P,Q,pq);sub(S,Q,sq);cross(e,pq,c1);cross(e,sq,c2);
            if(dot(c1,c2)>=0) continue;
            // S = P + alpha*u + beta*v; its texture coordinates must follow.
            const double uu=dot(u,u),uv=dot(u,v),vv=dot(v,v),wu=dot(w,u),wv=dot(w,v),den=uu*vv-uv*uv;
            if(std::abs(den)<1e-9) continue;
            const double alpha=(wu*vv-wv*uv)/den,beta=(wv*uu-wu*uv)/den;
            if(a.textured) {
                bool follows=true;
                for(int k=0;k<2;++k) {
                    auto t=[&](uint32_t word) {return (double)((word>>(8*k))&0xff);};
                    const double want=t(a.uv[ip])+alpha*(t(a.uv[iq])-t(a.uv[ip]))+beta*(t(a.uv[ir])-t(a.uv[ip]));
                    follows&=std::abs(want-t(b.uv[lone_b]))<0.5;
                }
                if(!follows) continue;
            }
            // PS1 quad order: v0 v1 v2 v3 with outline 0 1 3 2: P Q R S.
            Poly q=a;q.count=4;
            const int from[4]={ip,iq,ir,-1};
            for(int k=0;k<3;++k) {q.idx[k]=a.idx[from[k]];q.colors[k]=a.colors[from[k]];q.uv[k]=a.uv[from[k]];}
            q.idx[3]=b.idx[lone_b];q.colors[3]=b.colors[lone_b];q.uv[3]=b.uv[lone_b];
            if(!smooth_twist(q.colors)) continue;
            q.native_slot=std::max(a.native_slot,b.native_slot);q.key_z=std::max(a.key_z,b.key_z);
            a=q;gone[j]=true;++smooth_quad_joins;
            break;
        }
    }
    size_t out=0;
    for(size_t i=0;i<polys.size();++i) if(!gone[i]) polys[out++]=polys[i];
    polys.resize(out);
}
// At most four corners plus one per clip plane: no heap per polygon. A quad that
// crosses itself can gain more (13 seen in 1.5 million random ones); what does
// not fit is left out, never written past the end (D24M).
constexpr unsigned shape_corners=16;
struct ShapeFull {
    Vertex v[shape_corners];unsigned n=0;
    size_t size() const {return n;}
    Vertex* data() {return v;}
    Vertex* begin() {return v;} Vertex* end() {return v+n;}
    const Vertex* begin() const {return v;} const Vertex* end() const {return v+n;}
    Vertex& operator[](size_t i) {return v[i];}
    const Vertex& operator[](size_t i) const {return v[i];}
    void push_back(const Vertex& x) {if(n<shape_corners) v[n++]=x;}
    Vertex& next() {Vertex& x=v[n++];x=Vertex{};return x;}
    void clear() {n=0;}
};
// D23AK (developer PSX_RW_LEAN=1): the same shape without initializing or
// copying the unused corners (a Vertex is 112 bytes; only the first n are
// ever read).
static_assert(std::is_trivially_copyable<Vertex>::value,"Vertex is copied as bytes");
struct ShapeLean {
    alignas(Vertex) unsigned char raw[shape_corners*sizeof(Vertex)];unsigned n=0;
    ShapeLean() {}
    ShapeLean(const ShapeLean& o):n(o.n) {std::memcpy(raw,o.raw,n*sizeof(Vertex));}
    ShapeLean& operator=(const ShapeLean& o) {n=o.n;std::memcpy(raw,o.raw,n*sizeof(Vertex));return *this;}
    Vertex* v() {return reinterpret_cast<Vertex*>(raw);}
    const Vertex* v() const {return reinterpret_cast<const Vertex*>(raw);}
    size_t size() const {return n;}
    Vertex* data() {return v();}
    Vertex* begin() {return v();} Vertex* end() {return v()+n;}
    const Vertex* begin() const {return v();} const Vertex* end() const {return v()+n;}
    Vertex& operator[](size_t i) {return v()[i];}
    const Vertex& operator[](size_t i) const {return v()[i];}
    // The polygon's own three or four corners always fit, and are made in their place. Made elsewhere and copied, the copy
    // reads 16 bytes at once of what was just written as 8 and 8, and the processor waits for that: two thirds of the time
    // of draw_shape in the pause menu (D24I).
    Vertex& next() {return *new(raw+n++*sizeof(Vertex)) Vertex{};}
    void push_back(const Vertex& x) {if(n>=shape_corners) return;std::memcpy(raw+n*sizeof(Vertex),&x,sizeof(Vertex));++n;}
    void clear() {n=0;}
};
template<class Shape> void draw_shape(Frame& f,const Poly& poly);
void draw(Frame& f,const Poly& poly) {
    if(lean_cut(4)) draw_shape<ShapeLean>(f,poly); else draw_shape<ShapeFull>(f,poly);
}
template<class Shape> void draw_shape(Frame& f,const Poly& poly) {
    ++f.stats->polys;
    const bool lean_planes=lean_cut(128) || poly.glow_depth;   // D41AG1: pgx below
    // D41AG1: a packet's x ends at 1023 and at a narrow field of view the guard
    // band reaches past it (386 * 3 = 1158): a corner there was pulled in to
    // the limit, and a light's sheet running past the lens lost a sliver, a
    // dark streak in the light. A light's sheet is clipped inside the limit.
    const bool in_packet=poly.glow_depth;
    const double pgx0=std::max(guard_xr,480/(double)f.g.h),pgy=std::max(guard_yr,240/(double)f.g.h);
    const double pgx=in_packet ? std::min(pgx0,(1020-std::fabs(f.g.ofx/65536.0))/f.g.h) : pgx0;
    static const bool source_order=env_int("DNTTK_SOURCE_ORDER",1,0,1)!=0;
    Shape shape;
    static const int order3[3]={0,1,2},order4[4]={0,1,3,2};
    const int* order=poly.count==3?order3:order4;
    for(unsigned j=0;j<poly.count;++j) {
        const int k=order[j],i=poly.idx[k];
        Vertex& v=shape.next();
        for(int a=0;a<3;++a){v.p[a]=f.verts[i].view[a];v.rgb[a]=(poly.colors[k]>>(8*a))&0xff;}
        v.uv[0]=poly.uv[k]&0xff;v.uv[1]=(poly.uv[k]>>8)&0xff;
        for(int a=0;a<3;++a) v.n[a]=poly.n[k][a];
        v.original=f.verts[i].safe && !poly.exact_screen?i:-1;
        if(v.original>=0 && v.p[2]>0) {
            double x,y;screen(f,v,x,y);
            v.ex=(pgxp_mesh_geometry()?f.verts[i].x16/65536.0:(int16_t)f.verts[i].sxy)-x;
            v.ey=(pgxp_mesh_geometry()?f.verts[i].y16/65536.0:(int16_t)(f.verts[i].sxy>>16))-y;
        }
    }
    Poly local=poly;
    local.depth_plane=near_depth_plane(shape[0].p,shape[1].p,shape[2].p);
    // A warped quad is two PS1 triangles, not one plane. Preserve its native
    // 1-2 diagonal before clipping; otherwise fan triangulation changes the
    // surface and disabling plane depth lets snapped pieces intersect floors.
    bool warped=false;
    for(const auto& v:shape) {
        const auto& p=local.depth_plane;
        warped|=std::abs(p.n[0]*v.p[0]+p.n[1]*v.p[1]+p.n[2]*v.p[2]-p.d)>1e-5;
    }
    static const bool warped_split=env_int("DNTTK_WARPED_QUADS",1,0,1)!=0;
    // D17Z: even a planar world quad can have non-affine UVs. The native
    // renderer uses the 1-2 diagonal; clipping its perimeter and fanning
    // from corner 0 instead changes the texture map (and changes it again
    // at takeover). Preserve the native halves before clipping, including
    // their attributes. Original textures retain their existing path.
    const bool world_texture_split=!f.object && poly.textured && pgxp_mesh_textures();
    // D17AM2: a quad wholly inside the clip planes and the GPU size limit is
    // one packet, which the GPU draws on the native diagonal; any other quad
    // is drawn as its two native halves.
    // D17AP: so is a warped quad, as D17X requires. As one packet it had no
    // depth plane, so its snapped corners took raw vertex depth and the grave
    // soil's corners cut into the floor (slot 9) again.
    // D17AV: the GPU shades a quad as two triangles on its 1-2 diagonal, so
    // a quad with one lit corner shows a hard-edged bright triangle (slot 8's
    // wall panels; the original does the same). A flat world quad whose
    // corner colors do not blend evenly is drawn as four triangles meeting
    // at its center, which takes the average of the four corner colors: the
    // break along one diagonal becomes a blend across the whole face.
    // DNTTK_SMOOTH_QUADS=0 (developer) keeps the two-triangle shading.
    bool smooth=false;
    // Only where one texture map covers the quad (corner 3's coordinates
    // follow from corners 0-2): otherwise its two halves map the texture
    // differently (D17Z) and a center corner would move it.
    if(smooth_quads() && unified_scene(f) && !f.object && poly.count==4 && !warped && smooth_twist(poly.colors) && smooth_quad_large(f,shape))
        smooth=!poly.textured || one_texture_map(shape[0],shape[1],shape[3],shape[2]);
    bool whole=false;
    // DNTTK_UNIFIED_QUADS=0 (developer) draws every quad as its two halves.
    static const bool quads=env_int("DNTTK_UNIFIED_QUADS",1,0,1)!=0;
    if(quads && unified_scene(f) && poly.count==4 && !smooth) {
        whole=!unified_oversize(f,shape.data(),shape.size());
        for(const auto& v:shape) for(int k=0;k<5 && whole;++k) whole=(lean_planes?plane_g(v,k,pgx,pgy):plane(v,k,f.g.h))>=0;
    }
    const bool halves=!smooth && (unified_scene(f)?!whole || (warped && warped_split):world_texture_split || (warped && warped_split));
    if(halves && poly.count==4) {
        --f.stats->polys; // each native half is counted by its recursive draw
        static const int triangles[2][3]={{0,1,2},{2,1,3}};
        for(const auto& indices:triangles) {
            Poly tri=poly;tri.count=3;
            for(unsigned j=0;j<3;++j) {
                tri.idx[j]=poly.idx[indices[j]];
                tri.colors[j]=poly.colors[indices[j]];
                tri.uv[j]=poly.uv[indices[j]];
                for(int a=0;a<3;++a) tri.n[j][a]=poly.n[indices[j]][a];
            }
            // Keep the source world's maximum-depth key across both halves.
            if(!f.object && source_order)
                for(unsigned j=0;j<4;++j) tri.key_z=std::max(tri.key_z,(double)f.verts[poly.idx[j]].sz);
            draw(f,tri);
        }
        return;
    }
    if(warped) local.depth_plane={};
    if(f.object && !poly.actor && !f.viewmodel) {
        auto& p=local.depth_plane;
        p.d-=prop_contact_shift(p.d,poly.phone_back,f.flat_prop || poly.base,poly.desk_contact,f.sheet_prop);
    }
    // D17W: push a face the original paints over slightly behind its plane
    // (about 0.8 units at 3400), so the depth test keeps the original's winner.
    if(poly.coplanar_rank) local.depth_plane.d*=1+poly.coplanar_rank/4096.0;
    // Positive moves the plane away from the eye, negative toward it.
    if(poly.depth_push) local.depth_plane.d+=(local.depth_plane.d<0?-1:1)*poly.depth_push;
    if(whole) {const Vertex quad[4]={shape[0],shape[1],shape[3],shape[2]};emit(f,local,quad,4);return;}
    // Keep the original world polygon's farthest-corner ordering key.
    // 0x80011654/0x80011684/0x800116b4 skip smaller depths, so this is
    // a maximum, not a minimum. Sorting subdivisions individually lets a
    // near floor piece overwrite native decals/props that were ordered in
    // front of the whole floor. Host depth still resolves host-host overlap.
    if(source_order && !f.object) {
        for(unsigned j=0;j<poly.count;++j)
            local.key_z=std::max(local.key_z,(double)f.verts[poly.idx[j]].sz);
    }
    Shape pieces[4];unsigned piece_count=1;
    if(smooth) {
        // shape is the outline (corners 0 1 3 2). The center of a flat quad
        // is the mean of its corners in position, texture and color; it
        // follows the corners' snap to the GTE's integer positions.
        Vertex centre{};centre.original=-1;
        for(const auto& v:shape) {
            for(int a=0;a<3;++a) {centre.p[a]+=v.p[a]/4;centre.rgb[a]+=v.rgb[a]/4;centre.n[a]+=v.n[a]/4;}
            centre.uv[0]+=v.uv[0]/4;centre.uv[1]+=v.uv[1]/4;centre.ex+=v.ex/4;centre.ey+=v.ey/4;
        }
        for(unsigned i=0;i<4;++i) {pieces[i].push_back(shape[i]);pieces[i].push_back(shape[(i+1)%4]);pieces[i].push_back(centre);}
        piece_count=4;++smooth_quad_count;
    } else pieces[0]=shape;
    for(unsigned piece=0;piece<piece_count;++piece) {
    Shape& shape=pieces[piece];
    for(int k=0;k<5 && shape.size()>=3;++k) {
        // Most compact props are wholly inside the guard band. Preserve their
        // vertices directly instead of allocating/copying five temporary
        // polygons per source polygon. Mixed edges use the exact old clipper.
        bool inside=false,outside=false;
        for(const auto& v:shape) {if((lean_planes?plane_g(v,k,pgx,pgy):plane(v,k,f.g.h))>=0) inside=true;else outside=true;}
        if(!outside) continue;
        if(!inside) {shape.clear();break;}
        Shape out;
        for(size_t i=0;i<shape.size();++i) {
            const Vertex& a=shape[i];const Vertex& b=shape[(i+1)%shape.size()];
            const double da=lean_planes?plane_g(a,k,pgx,pgy):plane(a,k,f.g.h),db=lean_planes?plane_g(b,k,pgx,pgy):plane(b,k,f.g.h);
            if(da>=0) out.push_back(a);
            if((da>=0)!=(db>=0)) out.push_back(edge_cut(a,b,da,db));
        }
        shape=out;
    }
    if(shape.size()<3) {++f.stats->culled;trace_record(f,"clip_reject",poly.source);continue;}
    if(f.trace) trace_record(f,"clip",poly.source,",\"corners\":"+std::to_string(shape.size()));
    for(size_t i=1;i+1<shape.size();++i) {
        const Vertex tri[3]={shape[0],shape[i],shape[i+1]};
        subdivide(f,local,tri,0);
    }
    }
}
// NCLIP's sign equals the sign of det(v0,v1,v2) in view space.
bool front_facing(const Frame& f,const Poly& poly,uint32_t flags,bool second_triangle) {
    const double* v0=f.verts[poly.idx[0]].view;const double* v1=f.verts[poly.idx[1]].view;const double* v2=f.verts[poly.idx[2]].view;
    const double sign=(flags&0x400)?-1:1;
    if(sign*det(v0,v1,v2)>0) return true;
    // World quads with 0x400 clear also accept a front-facing (v3,v1,v2).
    return second_triangle && poly.count==4 && !(flags&0x400) && -det(f.verts[poly.idx[3]].view,v1,v2)>0;
}
// D17AE/D17AK scene depth. Since D17AM3 this covers only what unified
// geometry does not draw itself: a mesh a frame cannot afford, and every mesh
// under DNTTK_UNIFIED_GEOMETRY=0. The original has no depth buffer: it paints world
// faces by their farthest corner and props by their average, so a distant
// prop can sort in front of a nearer world face (the club's exterior sign
// post over the door header) and adjacent panels can swap at some angles.
// Every opaque packet the original draws for a world or scenery mesh is given
// its corners' view depth through the host-vertex channel, so the depth test
// resolves real overlap. Packets, ordering slots, UVs and colors stay
// native. Translucent packets, sprites, sky, water and the first-person
// layer keep painter order. A mesh's packets are matched by their integer
// corner positions after it is drawn; ambiguous or unmatched packets keep
// painter order. DNTTK_SCENE_DEPTH=0 (developer) disables.
// D17AL: prop packets take the same contact allowance as host prop pieces
// (prop_contact_shift), including the verified payphone back; otherwise an
// embedded prop is hidden by its wall at a distance and appears only once
// the near path takes it over. DNTTK_SCENE_PROP_CONTACT=0 (developer)
// gives prop packets exact depth for comparison.
bool scene_depth() {static const bool v=env_int("DNTTK_SCENE_DEPTH",1,0,1)!=0;return v;}
struct SceneDepthMesh { bool live=false,prop=false,phone=false,flat=false,desk=false,sheet=false;uint32_t cursor=0;std::vector<NearProjected> verts;std::vector<uint8_t> base;std::vector<std::pair<uint32_t,uint16_t>> keys; };
PSX_RL_OBJ SceneDepthMesh scene_pending;
PSX_RL_COPY(scene_pending)
void scene_depth_cancel() {scene_pending.live=false;}
PSX_RL uint64_t scene_depth_meshes,scene_depth_packets,scene_depth_ambiguous,scene_depth_wraps,scene_depth_polygons,scene_depth_unmatched,scene_depth_breaks;
PSX_RL_COPY(scene_depth_meshes) PSX_RL_COPY(scene_depth_packets) PSX_RL_COPY(scene_depth_ambiguous)
PSX_RL_COPY(scene_depth_wraps) PSX_RL_COPY(scene_depth_polygons) PSX_RL_COPY(scene_depth_unmatched)
PSX_RL_COPY(scene_depth_breaks)
void scene_depth_flush() {
    if(!scene_pending.live) return;
    scene_pending.live=false;
    const uint32_t from=scene_pending.cursor,to=psx_mod_read_word(context);
    const uint32_t start=psx_mod_read_word(context+4),end=psx_mod_read_word(context+8);
    if(to==from) return;
    if(!(end>start && from>=start && from<end && to>from && to<=end)) {++scene_depth_wraps;return;}
    const auto& keys=scene_pending.keys;const auto& verts=scene_pending.verts;
    const bool geometry=pgxp_mesh_geometry(),textures=pgxp_mesh_textures();
    for(uint32_t p=from,guard=0;p<to && guard<16384;++guard) {
        const uint32_t n=psx_mod_read_word(p)>>24;
        if(!n || n>12 || p+4*(n+1)>to) {++scene_depth_breaks;break;}
        const uint32_t cmd=psx_mod_read_word(p+4),op=cmd>>24;
        const uint32_t packet=p;p+=4*(n+1);
        if(op<0x20 || op>0x3f || (op&2)) continue;
        ++scene_depth_polygons;
        const bool quad=op&8,textured=op&4,gouraud=op&0x10;
        const unsigned corners=quad?4:3;
        if(n!=1+corners*(1+(textured?1:0))+(gouraud?corners-1:0)) continue;
        uint32_t addr[4];int index[4];bool ok=true;
        for(unsigned k=0,w=2;k<corners && ok;++k) {
            if(gouraud && k) ++w;
            addr[k]=packet+4*w;
            const uint32_t word=psx_mod_read_word(addr[k]);
            auto it=std::lower_bound(keys.begin(),keys.end(),std::make_pair(word,(uint16_t)0));
            if(it==keys.end() || it->first!=word) {ok=false;++scene_depth_unmatched;break;}
            index[k]=it->second;
            for(auto j=it+1;j!=keys.end() && j->first==word;++j)
                if(std::abs(verts[j->second].view[2]-verts[index[k]].view[2])>verts[index[k]].view[2]*0.01) {ok=false;++scene_depth_ambiguous;break;}
            w+=1+(textured?1:0);
        }
        if(!ok) continue;
        // Moving the plane by a fixed distance along its normal scales every
        // point's depth along its eye ray by the same factor. The plane uses
        // the host piece's corner order (0,1,3 for quads); warped quads, like
        // host pieces, get no allowance. Perspective weights stay exact.
        double scale=1;
        if(scene_pending.prop) {
            const NearDepthPlane plane=near_depth_plane(verts[index[0]].view,verts[index[1]].view,verts[index[quad?3:2]].view);
            bool warped=false;
            if(quad) {const double* q=verts[index[2]].view;warped=std::abs(plane.n[0]*q[0]+plane.n[1]*q[1]+plane.n[2]*q[2]-plane.d)>1e-5;}
            const bool phone_back=scene_pending.phone && quad && textured && !gouraud &&
                index[0]==0 && index[1]==4 && index[2]==2 && index[3]==6;
            bool base=!scene_pending.base.empty();
            for(unsigned k=0;k<corners && base;++k) base=scene_pending.base[index[k]];
            if(!warped && std::abs(plane.d)>1e-9) scale=1-prop_contact_shift(plane.d,phone_back,scene_pending.flat || base,scene_pending.desk,scene_pending.sheet)/plane.d;
        }
        for(unsigned k=0;k<corners;++k) {
            const NearProjected& v=verts[index[k]];
            const uint32_t word=psx_mod_read_word(addr[k]);
            const int32_t x16=geometry?v.x16:(int32_t)(int16_t)word*65536,y16=geometry?v.y16:(int32_t)(int16_t)(word>>16)*65536;
            psx_mod_gpu_host_vertex_coverage(addr[k],word,x16,y16,textures?(float)v.view[2]:1.0f,-1.0f,-1.0f,(float)(v.view[2]*scale),1.0f);
        }
        ++scene_depth_packets;
    }
}
// prop: a non-actor object mesh (host pieces of it take the contact
// allowance); phone: the verified payphone shape at the static-prop caller.
void scene_depth_begin(const Frame& f,bool prop=false,bool phone=false,bool desk=false) {
    scene_depth_flush();
    if(!scene_depth() || !input_modernized()) return;
    auto& m=scene_pending;
    static const bool prop_contact=env_int("DNTTK_SCENE_PROP_CONTACT",1,0,1)!=0;
    m.verts=f.verts;m.keys.clear();m.prop=prop && prop_contact;m.phone=phone;m.desk=desk;m.flat=f.flat_prop;m.sheet=f.sheet_prop;m.base=f.base;
    for(size_t i=0;i<f.verts.size();++i)
        if(f.verts[i].safe && f.verts[i].view[2]>16) m.keys.push_back({f.verts[i].sxy,(uint16_t)i});
    std::sort(m.keys.begin(),m.keys.end());
    m.cursor=psx_mod_read_word(context);m.live=!m.keys.empty();
    scene_depth_meshes+=m.live;
}
bool begin(Frame& f,CPUState* cpu,bool object) {
    f.g=read_gte(cpu);f.object=object;f.stats=object?&object_stats:&world_stats;
    f.far_limit=psx_mod_read_word(context+0x78);f.zsf3=(uint32_t)(int32_t)(int16_t)cpu->gte_ctrl[29];last_zsf3=(int32_t)f.zsf3;
    f.zsf4=(uint32_t)(int32_t)(int16_t)cpu->gte_ctrl[30];
    return f.g.h>=64;
}
uint32_t guest_copy() {
    if(!copy_base) copy_base=psx_mod_alloc_guest_memory(copy_size,16);
    return copy_base;
}
// Group writer for the filtered polygon list in the copy.
struct Group { uint32_t header,record_size; std::vector<uint32_t> kept; };
uint32_t list_bytes(const std::vector<Group>& groups) {
    uint32_t n=4;for(const auto& g:groups) n+=4+g.record_size*(uint32_t)g.kept.size();return n;
}
void write_list(uint32_t out,const std::vector<Group>& groups) {
    for(const auto& g:groups) {
        psx_mod_write_word(out,(g.header&0xffff)|(uint32_t)g.kept.size()<<16);out+=4;
        for(uint32_t r:g.kept) for(uint32_t i=0;i<g.record_size;i+=4){psx_mod_write_word(out,psx_mod_read_word(r+i));out+=4;}
    }
    psx_mod_write_word(out,0xff);
}
// Texture animation for textured polygons (world 0x80011c60, object 0x800105d0).
bool animate(uint32_t& t1,uint32_t& t2,uint32_t& t3,bool object) {
    const uint32_t anim=psx_mod_read_word(context+0x60);
    if(!anim) return false;
    const uint32_t frame=object?psx_mod_read_word(anim+(t1>>16)*16+8):psx_mod_read_word(anim+(t1>>16)*4);
    const uint32_t s1=psx_mod_read_word(frame),s2=psx_mod_read_word(frame+4),s4=s1&0xffff;
    const uint32_t bits=object?((t2>>21)&3)<<21:0;
    t2=(t2&0xffff)+((s2&0xffff0000u)|s4);t1=(t1&0xffff)+s1;t3=t3+((s4<<16)|s4);
    t2|=bits;
    return true;
}

void rank_coplanar(const Frame& f,std::vector<Poly>& polys);
void rank_coplanar_world(const Frame& f,std::vector<Poly>& polys,uint32_t mesh,uint64_t sig,const std::vector<uint32_t>& taken);
extern PSX_RL uint64_t coplanar_hits,coplanar_builds;
inline uint64_t coplanar_mix(uint64_t h,uint32_t w);
PSX_RL uint64_t unified_downgrades,fallback_kind[3],near_fallbacks;
PSX_RL_COPY(unified_downgrades) PSX_RL_COPY(fallback_kind) PSX_RL_COPY(near_fallbacks)
PSX_RL uint32_t last_object_animation; // D41D1
PSX_RL_COPY(last_object_animation)
// Bytes a mesh's taken faces are expected to need before it is taken over.
// Unified scene geometry: about one packet per face (most are unclipped quads).
// D17AR2: a distant host piece (every vertex 4096+ away) is never cut by the
// near plane, so it needs about its packets: a quad each, with half again for
// faces the screen edges split.
uint32_t mesh_need(const Frame& f,size_t faces) {
    if(host_piece && f.far && unified_scene(f)) return 512+(uint32_t)faces*0x34*3/2;
    return takeover_reserve+(uint32_t)faces*(unified_scene(f)?0x34:0x28*3);
}
// D17AR2 host visibility: a piece drawn from the host world pass
// (near_clip_host_world_piece) is either drawn here whole or left untouched,
// never downgraded part way, since the game's walk that would draw the rest
// is emptied. host_walk_kept: the pieces the game's own walk still draws.
PSX_RL bool host_walk_filter=false;
PSX_RL_COPY(host_walk_filter)
PSX_RL_OBJ std::vector<uint32_t> host_walk_kept;
PSX_RL_COPY(host_walk_kept)
PSX_RL uint64_t host_world_pieces=0,host_world_left=0,host_walk_nulled=0,host_left_far=0,host_left_near=0;
PSX_RL_COPY(host_world_pieces) PSX_RL_COPY(host_world_left) PSX_RL_COPY(host_walk_nulled) PSX_RL_COPY(host_left_far)
PSX_RL_COPY(host_left_near)
// D17AV: a quad record that repeats a corner draws one triangle: of the
// GPU's two halves (0 1 2) and (1 2 3), the one with three corners. The
// world cull (front_facing) accepts a quad seen from either side when its
// second half faces the eye, so such a triangle showed from behind too:
// slot 8's left panel showed a back-side triangle, with the back's texture
// tile and palette, over half of its front. Polymorph draws it as that
// triangle, culled by its own winding.
bool repeated_corner_triangle(Poly& p) {
    if(p.count!=4) return false;
    static const int halves[2][3]={{0,1,2},{1,2,3}};
    for(const auto& h:halves) {
        const int a=p.idx[h[0]],b=p.idx[h[1]],c=p.idx[h[2]];
        if(a==b || b==c || a==c) continue;
        int repeats=0;for(int j=0;j<4;++j) for(int k=0;k<j;++k) repeats+=p.idx[j]==p.idx[k];
        if(!repeats) return false;
        Poly t=p;t.count=3;
        for(int j=0;j<3;++j) {t.idx[j]=p.idx[h[j]];t.colors[j]=p.colors[h[j]];t.uv[j]=p.uv[h[j]];}
        p=t;return true;
    }
    return false;
}
// 0x80011020 entry: a0 mesh, a1 ordering table, a2 render context, a3 bitmap.
void scene_glows(CPUState* cpu);   // D41S (after prop_glows)
void collision_view(CPUState* cpu);   // D17BT1 (collision_view.inc)
void skylight_rays(CPUState* cpu,uint32_t mesh);   // D41AG (skylight_rays.inc)
// D57O: the one corner of GOLD AND GUNS' lava pit (UI slot 10, room 49)
// whose striped texture is laid slanted (user, 2026-11-24: only that one
// texture in that exact spot). The sloped corner triangle (texture entry
// 1782, used by no other face on level 3) carries u along its level top edge,
// but its bottom corner copied the far end's u, so the stripes ran along the
// diagonal. Like the lava band's corner triangle to its right (entry 1784),
// the bottom corner now takes the u of the top corner straight above it in x
// (u 0), so the stripes run down the slope as on the sloped band beside it,
// seamless along their shared edge (user: turned further counter-clockwise).
// Developer: DNTTK_SLANT_FIX=0 leaves it.
bool slant_fix_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_SLANT_FIX");return !(e && e[0]=='0');}();return on;}
void upright_slanted_triangle(uint32_t mesh,int16_t tex,Poly& p) {
    if(p.count!=3 || tex!=1782 || psx_mod_read_word(0x800be570u)!=3 || !slant_fix_on() || !input_modernized()) return;
    int x[3],y[3];
    for(unsigned k=0;k<3;++k) {
        const uint32_t w0=psx_mod_read_word(mesh+0x1c+8*p.idx[k]);
        x[k]=(int)((w0&0xff)<<10);y[k]=(int)(((w0>>8)&0xff)<<7);
    }
    for(unsigned c=0;c<3;++c) {   // c: the corner off the level edge
        const unsigned a=(c+1)%3,b=(c+2)%3;
        if(y[a]!=y[b] || y[c]==y[a]) continue;
        const unsigned above=x[a]==x[c]?a:x[b]==x[c]?b:3u;
        if(above<3) p.uv[c]=(p.uv[c]&0xff00)|(p.uv[above]&0xff);
        return;
    }
}
// D22H5: PIG FACTORY (level 9). The shaft under the secret room's shootable
// ceiling grate (room 48, x 52224..54272, z 37888..38912, y -15360..-14848)
// was built with three side walls; the fourth, at x 52224, is missing in the
// level data, so from the secret room a gap opens beside the shaft onto the
// empty space above the atrium's sloped ceiling. That wall is drawn here from
// the piece's own corners, with the texture of the shaft's other walls
// (entry 1853), seen from either side. Only this one spot (the user's report);
// Modernized and the Polymorph world path only. Developer: DNTTK_PIT_WALL=0.
bool pit_wall_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_PIT_WALL");return !(e && e[0]=='0');}();return on;}
bool pit_wall_find(uint32_t mesh,unsigned count,int idx[4]) {
    if(psx_mod_read_word(0x800be570u)!=9 || !pit_wall_on() || !input_modernized()) return false;
    const uint32_t table=psx_mod_read_word(0x800da454u),rooms=psx_mod_read_word(0x800da47cu);
    constexpr uint32_t room=48;
    if(rooms<=room || table<0x80010000u || table>0x801fff00u-88*rooms) return false;
    const uint32_t rec=table+88*room,list=psx_mod_read_word(rec+0x40);const unsigned pieces=psx_mod_read_byte(rec+0x32);
    if(!pieces || pieces>16 || list<0x80010000u || list>0x801ffff0u) return false;
    bool ours=false;for(unsigned i=0;i<pieces && !ours;++i) ours=psx_mod_read_word(list+4*i)==mesh;
    if(!ours) return false;
    const int32_t ox=(int32_t)psx_mod_read_word(rec),oy=(int32_t)psx_mod_read_word(rec+4),oz=(int32_t)psx_mod_read_word(rec+8);
    // Corners, in the order of the shaft's opposite wall (x 54272, entry 1853).
    static const int want[4][3]={{52224,-14848,37888},{52224,-14848,38912},{52224,-15360,37888},{52224,-15360,38912}};
    int found=0;for(int k=0;k<4;++k) idx[k]=-1;
    for(unsigned i=0;i<count && found<4;++i) {
        const uint32_t w0=psx_mod_read_word(mesh+0x1c+8*i);
        const int x=ox+(int16_t)(((w0&0xff)<<10)&0xffff),y=oy+(int16_t)((((w0>>8)&0xff)<<7)&0xffff),z=oz+(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
        for(int k=0;k<4;++k) if(idx[k]<0 && x==want[k][0] && y==want[k][1] && z==want[k][2]) {idx[k]=(int)i;++found;}
    }
    return found==4;
}
void pit_wall_add(Frame& f,uint32_t mesh,unsigned count,uint32_t flags,uint32_t textures,const std::vector<uint32_t>& colors,std::vector<Poly>& polys) {
    if(!unified_scene(f)) return;
    int idx[4];if(!pit_wall_find(mesh,count,idx)) return;
    constexpr int16_t tex=1853;
    const uint32_t entry=textures+(uint32_t)(tex*12);
    const uint32_t t1=psx_mod_read_word(entry),t2=psx_mod_read_word(entry+4),t3=psx_mod_read_word(entry+8);
    Poly p{};p.count=4;p.textured=true;p.command=0x34000000u;p.actor=false;
    p.clut=t1>>16;p.tpage=t2>>16;
    const uint32_t uv[4]={t1&0xffff,t2&0xffff,t3&0xffff,t3>>16};
    // Seen from either side: the corner order that faces the eye.
    static const int face_in[4]={1,0,3,2},face_out[4]={0,1,2,3};
    for(const int* order:{face_in,face_out}) {
        for(int k=0;k<4;++k) {p.idx[k]=idx[order[k]];p.uv[k]=uv[k];p.colors[k]=colors[idx[order[k]]]&0xffffff;}
        if(front_facing(f,p,flags,true)) break;
    }
    p.native_order=true;
    uint32_t zmax=0;for(int k=0;k<4;++k) zmax=std::max<uint32_t>(zmax,f.verts[p.idx[k]].sz);
    p.native_slot=(zmax>>2)>=f.far_limit?-1:(int)std::min<uint32_t>(zmax>>5,0x7ff);
    polys.push_back(p);
}
void world(CPUState* cpu) {
    const uint32_t mesh=cpu->gpr[4],ra=cpu->gpr[31];
    if(ra!=0x80037344 && ra!=0x80037c54 && ra!=0x80062db8) return;
    ++world_stats.seen;
    const unsigned count=psx_mod_read_half(mesh+0x14);
    if(!count || count>256) return;
    if(unified()) {scene_glows(cpu);skylight_rays(cpu,mesh);collision_view(cpu);}   // D41S, D41AG (at its room's first piece), D17BT1: once per image, at its first room piece
    Frame f{};if(!begin(f,cpu,false)) return;
    f.scene=true;
    trace_begin(f,cpu);
    const uint32_t flags=psx_mod_read_word(context+0x50);
    const int32_t fog=(int32_t)psx_mod_read_word(context+0x6c);
    std::vector<uint32_t> colors(count);
    f.verts.resize(count);
    bool any=false;
    // Vertex positions and the polygon list, hashed as they are read
    // (rank_coplanar_world). The color-index nibble is not geometry.
    uint64_t sig=coplanar_mix(0xcbf29ce484222325ull,count);
    // D23AK (developer PSX_RW_LEAN=1): the vertex records in one batched read.
    const bool lean=lean_cut(2);
    uint32_t lean_rec[512];
    const bool lean_read=lean && psx_mod_read_words(mesh+0x1c,lean_rec,2*count)!=0;
    // D17BV, D17BU: level seams joined by vertex moves (stray_faces.h).
    unsigned join_idx[vault_join_most];uint32_t join_word[vault_join_most];const unsigned joins=vault_join_find(mesh,join_idx,join_word);
    if(joins) trace_record(f,"vault_join",0);
    for(unsigned i=0;i<count;++i) {
        const uint32_t record=mesh+0x1c+8*i,w1=lean_read?lean_rec[2*i+1]:psx_mod_read_word(record+4);
        uint32_t w0=lean_read?lean_rec[2*i]:psx_mod_read_word(record);
        for(unsigned k=0;k<joins;++k) if(join_idx[k]==i) w0=join_word[k];   // D17BV
        sig=coplanar_mix(sig,w0&0xf0ffffffu);
        const uint32_t xy=((w0&0xff)<<10)|((w0&0xff00)<<15);
        f.verts[i]=near_project(f.g,(int16_t)xy,(int16_t)(xy>>16),(int16_t)((((w0>>16)&0xff)<<10)&0xffff));
        any|=!f.verts[i].safe || f.verts[i].sz<std::max<uint32_t>(perspective_z,2048);
        uint32_t c=w1;
        if(flags&2) c=(w1&0xff000000u)|(psx_mod_read_word(context+0x54)&0xffffff);
        else if(const uint32_t nibble=(w0>>24)&0xf) c=(w1&0xff000000u)|(psx_mod_read_word(color_table+nibble*4)&0xffffff);
        const int32_t d=(int32_t)f.verts[i].sz-fog;
        colors[i]=d>0?near_dpcs(f.g,c,(int16_t)d):c;
    }
    f.far=true;for(const auto& v:f.verts) f.far&=v.sz>=far_z;
    trace_vertices(f);
    // Unified geometry draws every face here, leaving the original no
    // packets to give depth; only a downgraded mesh needs scene depth.
    bool forced=unified();
    if(forced) scene_depth_flush(); else scene_depth_begin(f);
    if(!any && !forced) {trace_record(f,"native_mesh",0);if(!f.trace) return;}
    const uint32_t list=mesh+psx_mod_read_word(mesh+0x18);
    std::vector<Group> groups;std::vector<uint32_t> taken;
    // D17AM2: a mesh the frame cannot afford whole is downgraded: drawn as
    // the earlier renderer would (its near polygons here, the rest native
    // with scene depth), never left wholly to the original near the eye.
    uint64_t list_sig=sig;
    for(;;) {
    groups.clear();taken.clear();list_sig=sig;
    uint32_t cursor=list;
    for(unsigned guard=0;;++guard) {
        if(guard>256) return;
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        list_sig=coplanar_mix(list_sig,header);
        const uint32_t type=header&0xffff,n=header>>16;
        if(type==0xff) break;
        if((type!=0x60 && type!=0x61) || !n || n>4096) return;
        Group group{type,8,{}};
        const unsigned corners=type==0x60?3:4;
        for(uint32_t k=0;k<n;++k,cursor+=8) {
            const uint32_t word=psx_mod_read_word(cursor);
            list_sig=coplanar_mix(list_sig,word);
            bool unsafe=forced;uint32_t zmin=0xffff;int idx[4];
            for(unsigned j=0;j<corners;++j) {
                const unsigned i=(word>>(8*j))&0xff;if(i>=count) return;idx[j]=(int)i;
                unsafe|=!f.verts[i].safe;zmin=std::min<uint32_t>(zmin,f.verts[i].sz);
            }
            unsafe|=oversize(f,idx,corners) || zmin<perspective_z;
            trace_face(f,cursor,corners,(any || forced) && unsafe?"host_candidate":"native_kept");
            if(unsafe && (any || forced)) taken.push_back(cursor|(type==0x61)); else group.kept.push_back(cursor);
        }
        if(!group.kept.empty()) groups.push_back(std::move(group));
    }
    if(forced && budget(f)<mesh_need(f,taken.size())) {
        if(host_piece) {++(f.far?host_left_far:host_left_near);trace_record(f,"host_piece_left",0);return;}
        forced=false;f.scene=false;++unified_downgrades;trace_record(f,"unified_downgrade",0);
        scene_depth_begin(f);
        if(!any) return;
        continue;
    }
    break;
    }
    if(taken.empty()) return;
    if(budget(f)<mesh_need(f,taken.size())) {++mesh_fallbacks;++fallback_kind[0];near_fallbacks+=!f.far;trace_record(f,"mesh_budget_fallback",0);return;}
    const uint32_t copy=guest_copy();
    const unsigned read_verts=(count+2)/3*3;
    const uint32_t head_size=0x1c+8*read_verts,list_offset=(head_size+15)&~15u;
    if(!copy || list_offset+list_bytes(groups)>copy_size) {++copy_overflows;return;}
    // D17AR3: with every face drawn here the original gets a null mesh
    // (below) and never reads the copy, so it is written only when faces
    // are left to it.
    if(!groups.empty()) {
        for(uint32_t i=0;i<head_size;i+=4) psx_mod_write_word(copy+i,psx_mod_read_word(mesh+i));
        for(unsigned k=0;k<joins;++k) psx_mod_write_word(copy+0x1c+8*join_idx[k],join_word[k]);   // D17BV
        psx_mod_write_word(copy+0x18,list_offset);
        write_list(copy+list_offset,groups);
    }
    // The original clears the color-index nibble of every vertex it reads
    // (0x80011170); it now reads the copy, so apply that to the real mesh.
    if(!(flags&2)) clear_color_index(mesh,count);
    // D17AQ: with every face drawn here the copy has no polygons left, but
    // the original would still transform all its vertices (RTPT) for nothing.
    // A null mesh returns at once (0x80011020); the nibble clear above is the
    // only effect the vertex pass would have had.
    cpu->gpr[4]=groups.empty()?0:copy;
    world_stats.skipped+=groups.empty();
    ++world_stats.taken;
    const uint32_t textures=psx_mod_read_word(context+0x58);
    // D17CE2: a roof cap (D17BP caps, D17BQ rebuilt roofs, D18E ceilings) is
    // a world piece with no baked surface; it must not take the floor bake
    // under it (D41P, for models): a ceiling showed the floor's lamp pool and
    // the shadows across it (E2C2's portal room). It keeps its painted colors.
    if(roof_cap_owns(mesh)) f.hanging=true;
    // D17CI: faces of this piece drawn from both sides (stray_faces.h).
    const TwoSidedBox* two_box=nullptr;int32_t two_org[3]={0,0,0};
    if(const TwoSidedBox* lb=two_sided_box(psx_mod_read_word(0x800be570u)); lb && input_modernized() && mesh_room_origin(mesh,lb->room,two_org)) two_box=lb;
    // D17CK: this level's faces with a repaired texture (wall_art.h). D17CN: not
    // in Classic, where only near faces come here and the wall would change with distance.
    const WallArtLevel* art=wall_art_level_count && unified() && input_modernized() ? wall_art_level(psx_mod_read_word(0x800be570u)) : nullptr;
    const uint32_t art_base=art ? psx_mod_read_word(0x800da454u) : 0;
    std::vector<Poly> polys;polys.reserve(taken.size());
    for(uint32_t tagged:taken) {
        const uint32_t record=tagged&~1u;
        Poly p{};p.source=record;p.count=(tagged&1)?4:3;p.textured=true;p.command=0x34000000u;
        p.surface=lamp_bake_surface(record);   // D41M
        const uint32_t word=psx_mod_read_word(record);
        for(unsigned j=0;j<p.count;++j) p.idx[j]=(word>>(8*j))&0xff;
        // D17BS: a stray face of the original level data (stray_faces.h).
        if(stray_world_face(mesh,record,p.count)) {trace_record(f,"stray_face",record);continue;}
        Poly drawn=p;const bool repeated=unified_scene(f) && repeated_corner_triangle(drawn);
        bool two_sided=(psx_mod_read_half(record+6)&0x200)!=0;
        if(two_box && !two_sided) {
            bool in=true;
            for(unsigned j=0;j<p.count && in;++j) {
                const uint32_t w0=psx_mod_read_word(mesh+0x1c+8*p.idx[j]);
                const int x=two_org[0]+(int16_t)(((w0&0xff)<<10)&0xffff),y=two_org[1]+(int16_t)((((w0>>8)&0xff)<<7)&0xffff),z=two_org[2]+(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
                in=x>=two_box->x0 && x<=two_box->x1 && y>=two_box->y0 && y<=two_box->y1 && z>=two_box->z0 && z<=two_box->z1;
            }
            if(in) {two_sided=true;trace_record(f,"two_sided",record);}
        }
        if(!two_sided && !front_facing(f,repeated?drawn:p,flags,!repeated)) {++world_stats.culled;trace_record(f,"backface",record);continue;}
        // D17AM2: the original's own per-polygon rules (0x80011634..0x800116f0,
        // 0x80011894..0x800118a8) for faces it would have drawn itself. With
        // context flag 0x80, a polygon whose corners all lie past one edge of
        // the clip rectangle (ctx+0x18..0x1e) is dropped; one whose corners
        // are all beyond ctx+0x70 is drawn as an untextured black silhouette.
        // Only exactly projected corners are tested, so near-eye faces keep
        // the host clipping that replaces the original's rejection.
        bool silhouette=false;
        if(unified_scene(f)) {
            bool safe=true;unsigned outside=0xf,beyond=1;
            const uint32_t limit=psx_mod_read_word(context+0x70);
            const int x0=(int16_t)psx_mod_read_half(context+0x18),x1=(int16_t)psx_mod_read_half(context+0x1a);
            const int y0=(int16_t)psx_mod_read_half(context+0x1c),y1=(int16_t)psx_mod_read_half(context+0x1e);
            for(unsigned j=0;j<p.count;++j) {
                const auto& v=f.verts[p.idx[j]];const int x=(int16_t)v.sxy,y=(int16_t)(v.sxy>>16);
                safe&=v.safe;beyond&=limit<v.sz;
                outside&=(x<x0)|(x1<x)<<1|(y<y0)<<2|(y1<y)<<3;
            }
            if(safe && (flags&0x80) && outside) {++world_stats.culled;trace_record(f,"rect_cull",record);continue;}
            silhouette=safe && beyond;
        }
        if(unified_scene(f)) {
            p.native_order=true;
            uint32_t zmax=0;for(unsigned j=0;j<p.count;++j) zmax=std::max<uint32_t>(zmax,f.verts[p.idx[j]].sz);
            p.native_slot=(zmax>>2)>=f.far_limit?-1:(int)std::min<uint32_t>(zmax>>5,0x7ff);
        }
        if(silhouette) {
            p.textured=false;p.command=0x30000000u;
            for(unsigned j=0;j<p.count;++j) p.colors[j]=0;
            if(repeated) repeated_corner_triangle(p);
            polys.push_back(p);continue;
        }
        const int16_t tex=(int16_t)psx_mod_read_half(record+4);
        const uint32_t entry=textures+(uint32_t)(tex*12);
        uint32_t t1=psx_mod_read_word(entry),t2=psx_mod_read_word(entry+4),t3=psx_mod_read_word(entry+8);
        if(((t2>>16)&0x200) && !animate(t1,t2,t3,false)) continue;
        p.clut=t1>>16;p.tpage=t2>>16;
        p.uv[0]=t1&0xffff;p.uv[1]=t2&0xffff;p.uv[2]=t3&0xffff;p.uv[3]=t3>>16;
        // D57N: a baked-glow wall laid upside down: its texture flipped vertically.
        if(glow_flip_has(record)) {
            unsigned v0=255,v1=0;for(unsigned j=0;j<p.count;++j) {v0=std::min(v0,p.uv[j]>>8);v1=std::max(v1,p.uv[j]>>8);}
            for(unsigned j=0;j<p.count;++j) p.uv[j]=(p.uv[j]&0xff)|((v0+v1-(p.uv[j]>>8))<<8);
        }
        upright_slanted_triangle(mesh,tex,p);   // D57O
        if(art) if(const WallArtFace* a=wall_art_face(*art,record-art_base,word,psx_mod_read_word(record+4))) {   // D17CK
            p.tpage=a->tpage;p.clut=a->clut;p.foreign=a->bank!=0;
            for(unsigned j=0;j<p.count;++j) p.uv[j]=(uint32_t)a->uv[2*j]|(uint32_t)a->uv[2*j+1]<<8;
        }
        // D17AO1: a painted sky opens onto the borrowed sky drawn behind it.
        if(sky_borrow_skip(p.clut,p.tpage,p.uv,p.count)) {trace_record(f,"sky_borrow",record);continue;}
        // Light table when every corner's color-index byte has bit 4 (0x80011908).
        uint32_t all=~0u;for(unsigned j=0;j<p.count;++j) all&=psx_mod_read_word(mesh+0x1c+8*p.idx[j])>>24;
        for(unsigned j=0;j<p.count;++j) {
            uint32_t c=colors[p.idx[j]];
            if(all&0x10) c=near_dpcs(f.g,c,(int16_t)psx_mod_read_word(psx_mod_read_word(context+0x68)+(c>>24)*4));
            p.colors[j]=c&0xffffff;
        }
        if(repeated) repeated_corner_triangle(p);
        polys.push_back(p);
    }
    // D17AM2: overlapping coplanar faces of one world mesh (a panel defined
    // for both sides, a decal on its wall) keep the original's painter
    // winner under the depth test, as D17W does for props.
    if(unified_scene(f)) rank_coplanar_world(f,polys,mesh,list_sig,taken);
    if(unified_scene(f) && smooth_quads()) join_smooth_pairs(f,polys);
    pit_wall_add(f,mesh,count,flags,textures,colors,polys);   // D22H5
    for(const auto& p:polys) draw(f,p);
}
unsigned object_record_size(uint32_t type) {
    switch(type) {
        case 0x20: case 0x28: return 8;
        case 0x30: case 0x38: return 12;
        case 0x24: case 0x2c: return 16;
        case 0x34: case 0x3c: return 20;
        default: return 0;
    }
}
// D17Y: the retail texture resolver returns this zero descriptor when a
// texture bank is absent (e.g. 0x8003cd6c). Treat animated faces referencing
// that sentinel as absent. Otherwise their zero TPAGE/CLUT samples the live
// framebuffer, producing opaque patches that depend on camera/draw order.
// Filter a private mesh copy before both native and host rendering; never
// alter the level mesh or suppress valid black/transparent texture frames.
PSX_RL uint32_t missing_texture_copy;
PSX_RL_COPY(missing_texture_copy)
PSX_RL uint64_t missing_texture_faces;
PSX_RL_COPY(missing_texture_faces)
void filter_missing_animation(CPUState* cpu) {
    static const bool on=env_int("DNTTK_MISSING_ANIMATION",1,0,1)!=0;
    if(!on || !input_modernized()) return;
    constexpr uint32_t missing=0x800c5784;
    if(psx_mod_read_word(missing) || psx_mod_read_word(missing+4) || psx_mod_read_word(missing+8)) return;
    const uint32_t anim=psx_mod_read_word(context+0x60),mesh=cpu->gpr[4];
    if(anim<0x80010000u || anim>0x801ffff0u || (anim&3)) return;
    uint32_t cursor=psx_mod_read_word(mesh+0x14);
    std::vector<Group> groups;
    unsigned removed=0,bytes=0;
    for(unsigned guard=0;;++guard) {
        if(guard>256 || cursor<0x80010000u || cursor>0x801ffffcu || (cursor&3)) return;
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        const uint32_t type=header&0xffff,n=header>>16;
        if(type==0xff) break;
        const unsigned size=object_record_size(type);
        if(!size || !n || n>4096 || cursor>0x80200000u-n*size) return;
        bytes+=4+n*size;
        if(bytes>copy_size-0x24) return;
        Group group{type,size,{}};
        for(uint32_t k=0;k<n;++k,cursor+=size) {
            bool absent=false;
            if((type&4) && (psx_mod_read_word(cursor+8)&0x40000000u)) {
                const uint32_t index=psx_mod_read_word(cursor+4)>>16;
                const uint32_t entry=anim+index*16;
                absent=entry<=0x801ffff4u && psx_mod_read_word(entry+8)==missing;
            }
            if(absent) ++removed; else group.kept.push_back(cursor);
        }
        if(!group.kept.empty()) groups.push_back(std::move(group));
    }
    if(!removed) return;
    if(!missing_texture_copy) missing_texture_copy=psx_mod_alloc_guest_memory(copy_size,16);
    if(!missing_texture_copy) return;
    for(uint32_t i=0;i<0x18;i+=4) psx_mod_write_word(missing_texture_copy+i,psx_mod_read_word(mesh+i));
    psx_mod_write_word(missing_texture_copy+0x14,missing_texture_copy+0x20);
    write_list(missing_texture_copy+0x20,groups);
    cpu->gpr[4]=missing_texture_copy;
    missing_texture_faces+=removed;
}
// D17W: a model can lay two faces on the same corners (the overturned
// minecart, level 3: a textured panel and a flat F4 on its four corners). The
// original gives them one AVSZ slot and paints the earlier record last, so
// the texture covers the flat face. Host pieces each sort by their own depth,
// and flat and gouraud pieces are never depth-tested (painter order only), so
// flat pieces in nearer slots painted large white triangles over the panel.
// For each pair of coplanar faces that overlap, the one the original paints
// first (farther slot, or the later record in one slot) is ranked behind the
// other. Every face of such a group sorts by the group's average depth and
// object() emits them in rank order, so the OT paints them as the original
// did; draw() also pushes a ranked face back for the depth test.
// DNTTK_NEAR_COPLANAR=0 (developer) turns it off for comparisons.
// A face's plane and corners (quads in outline order 0 1 3 2); planar when
// the plane exists and a quad's fourth corner lies within half a unit of it.
struct CoplanarFace {double n[3],d,c[4][3];unsigned count;};
int coplanar_prune_mode() {static const int v=env_int("DNTTK_COPLANAR_PRUNE",1,0,2);return v;}
bool coplanar_prune() {return coplanar_prune_mode()!=0;}
bool coplanar_prune_check() {return coplanar_prune_mode()==2;}
PSX_RL uint64_t coplanar_prune_checked=0,coplanar_prune_mismatch=0,coplanar_prune_fallbacks=0;
PSX_RL_COPY(coplanar_prune_checked) PSX_RL_COPY(coplanar_prune_mismatch) PSX_RL_COPY(coplanar_prune_fallbacks)
// Object searches: meshes, planar faces, pairs the rule ran on, pairs found, largest mesh.
PSX_RL uint64_t coplanar_obj_meshes=0,coplanar_obj_faces=0,coplanar_obj_tested=0,coplanar_obj_found=0,coplanar_obj_max=0;
PSX_RL_COPY(coplanar_obj_meshes) PSX_RL_COPY(coplanar_obj_faces) PSX_RL_COPY(coplanar_obj_tested)
PSX_RL_COPY(coplanar_obj_found) PSX_RL_COPY(coplanar_obj_max)
bool coplanar_face(CoplanarFace& a,unsigned count) {
    // D17AV: a triangle stored as a quad repeats one corner (indices
    // a,b,c,a: the GPU draws a,b,c twice). In edge order the repeat can land
    // in the first three corners and give no plane, so the face was never
    // ranked against the faces it overlaps. Keep each distinct corner once.
    if(count==4)
        for(unsigned j=1;j<count;++j)
            for(unsigned k=0;k<j;++k)
                if(a.c[j][0]==a.c[k][0] && a.c[j][1]==a.c[k][1] && a.c[j][2]==a.c[k][2]) {
                    for(unsigned m=j;m+1<count;++m) for(int q=0;q<3;++q) a.c[m][q]=a.c[m+1][q];
                    --count;j=count;break;
                }
    a.count=count;
    const NearDepthPlane plane=near_depth_plane(a.c[0],a.c[1],a.c[2]);
    if(!plane.n[0] && !plane.n[1] && !plane.n[2]) return false;
    for(int k=0;k<3;++k) a.n[k]=plane.n[k];a.d=plane.d;
    bool flat=true;
    for(unsigned j=3;j<count;++j) flat&=std::abs(a.n[0]*a.c[j][0]+a.n[1]*a.c[j][1]+a.n[2]*a.c[j][2]-a.d)<0.5;
    return flat;
}
// Pairs of planar faces (i<j) on one plane that overlap by more than half a
// unit. bucketed: compare only faces whose planes fall in the same or a
// neighboring bucket (world meshes have hundreds of faces).
std::vector<std::pair<size_t,size_t>> coplanar_pairs(const std::vector<CoplanarFace>& faces,const std::vector<bool>& planar,bool bucketed) {
    // Separating axes in the plane of a: overlap of more than half a unit.
    auto overlap=[](const CoplanarFace& a,const CoplanarFace& b) {
        double u[3]={a.c[1][0]-a.c[0][0],a.c[1][1]-a.c[0][1],a.c[1][2]-a.c[0][2]};
        const double length=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
        if(length<1e-9) return false;
        for(double& x:u) x/=length;
        const double w[3]={a.n[1]*u[2]-a.n[2]*u[1],a.n[2]*u[0]-a.n[0]*u[2],a.n[0]*u[1]-a.n[1]*u[0]};
        double pa[4][2],pb[4][2];
        auto flatten=[&](const CoplanarFace& s,double out[4][2]) {
            for(unsigned j=0;j<s.count;++j) {
                out[j][0]=u[0]*s.c[j][0]+u[1]*s.c[j][1]+u[2]*s.c[j][2];
                out[j][1]=w[0]*s.c[j][0]+w[1]*s.c[j][1]+w[2]*s.c[j][2];
            }
        };
        flatten(a,pa);flatten(b,pb);
        for(int pass=0;pass<2;++pass) {
            const double (*s)[2]=pass?pb:pa;const unsigned n=pass?b.count:a.count;
            for(unsigned j=0;j<n;++j) {
                const double ax=-(s[(j+1)%n][1]-s[j][1]),ay=s[(j+1)%n][0]-s[j][0];
                const double len=std::sqrt(ax*ax+ay*ay);if(len<1e-9) continue;
                double lo[2]={1e300,1e300},hi[2]={-1e300,-1e300};
                for(int q=0;q<2;++q) {
                    const double (*t)[2]=q?pb:pa;const unsigned m=q?b.count:a.count;
                    for(unsigned k=0;k<m;++k) {
                        const double d=(t[k][0]*ax+t[k][1]*ay)/len;
                        lo[q]=std::min(lo[q],d);hi[q]=std::max(hi[q],d);
                    }
                }
                if(std::min(hi[0],hi[1])-std::max(lo[0],lo[1])<0.5) return false;
            }
        }
        return true;
    };
    // The pair rule itself: near-parallel planes, b's corners on a's plane,
    // overlapping in it.
    auto coplanar=[&](size_t i,size_t j) {
        const CoplanarFace& a=faces[i];const CoplanarFace& b=faces[j];
        const double dot=a.n[0]*b.n[0]+a.n[1]*b.n[1]+a.n[2]*b.n[2];
        if(std::abs(dot)<0.9999) return false;
        bool on=true;
        for(unsigned k=0;k<b.count && on;++k) on=std::abs(a.n[0]*b.c[k][0]+a.n[1]*b.c[k][1]+a.n[2]*b.c[k][2]-a.d)<0.5;
        return on && overlap(a,b);
    };
    std::vector<std::pair<size_t,size_t>> pairs,found;
    // D23Y5: props compare every planar pair (no buckets, which can miss a
    // pair); with hundreds of parallel faces that was 8-9% of the emulation
    // thread in UI slot 9. The same rule now runs only on pairs it could
    // accept, the same pairs in the same order (exact by construction):
    // - normals: unit length, so |dot| >= 0.9999 means |a - s b| <= 0.01415
    //   (s the sign of dot), and each |component| then differs by at most
    //   that: faces are bucketed by |n.x| in steps of 0.015 (a pair lies in
    //   one bucket or two neighbors), then |n.x|, |n.y|, |n.z| are compared
    //   within 0.015.
    // - plane offset: the rule is unchanged by moving the origin, so offsets
    //   are taken from O, the first planar face's first corner:
    //   e = n.(c0 - O). b's first corner within 0.5 of a's plane gives
    //   |e_a - s e_b| < 0.5 + 0.01415 |c0_b - O|; within a bucket faces are
    //   sorted by |e| and only those within 0.5 + 0.015 R + 0.001 (R the
    //   largest |c0 - O|) are visited, each pair then within its own bound.
    // - overlap: the rule's first separating axes are the normals of a's
    //   edges in a's plane, fixed vectors V for a. b's corners lie in their
    //   box, so b's interval on V lies within the box's interval; when even
    //   that overlaps a's interval by less than 0.5 on some axis, so does b.
    // The 0.001 covers rounding (coordinates are GTE integers, far below
    // 1e6). A face whose plane or first corner is not finite sends the mesh
    // to the full search. Developer DNTTK_COPLANAR_PRUNE=0 compares every
    // pair as before; =2 runs both and counts differing meshes
    // (near_clip_debug_json).
    if(!bucketed && coplanar_prune()) {
        struct Key {int64_t bx;double ax,ay,az,ae,reach;size_t i;};
        thread_local std::vector<Key> keys;keys.clear();
        bool finite=true;double origin[3]={0,0,0},far=0;bool have=false;
        for(size_t i=0;i<faces.size() && finite;++i) {
            if(!planar[i]) continue;
            const CoplanarFace& a=faces[i];
            if(!have) {for(int k=0;k<3;++k) origin[k]=a.c[0][k];have=true;}
            const double v[3]={a.c[0][0]-origin[0],a.c[0][1]-origin[1],a.c[0][2]-origin[2]};
            const double r=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
            const double e=a.n[0]*v[0]+a.n[1]*v[1]+a.n[2]*v[2];
            finite=std::isfinite(a.n[0]) && std::isfinite(a.n[1]) && std::isfinite(a.n[2]) && std::isfinite(e) && std::isfinite(r) && r<1e6;
            if(!finite) break;
            far=std::max(far,r);
            const double ax=std::abs(a.n[0]);
            keys.push_back({(int64_t)std::floor(ax/0.015),ax,std::abs(a.n[1]),std::abs(a.n[2]),std::abs(e),0.5+0.015*r+0.001,i});
        }
        if(finite) {
            const double window=0.5+0.015*far+0.001;
            std::sort(keys.begin(),keys.end(),[](const Key& x,const Key& y){return x.bx!=y.bx?x.bx<y.bx:x.ae!=y.ae?x.ae<y.ae:x.i<y.i;});
            // Each planar face as the rule's a: its edge axes (as overlap()
            // builds them) as 3D vectors, with its own interval on each; and
            // its corner box.
            struct Axes {unsigned n=0;double v[4][3],lo[4],hi[4];double box[2][3];};
            thread_local std::vector<Axes> axes;axes.resize(faces.size());
            for(const Key& k:keys) {
                const CoplanarFace& a=faces[k.i];Axes& x=axes[k.i];x.n=0;
                for(int q=0;q<3;++q) {x.box[0][q]=1e300;x.box[1][q]=-1e300;}
                for(unsigned j=0;j<a.count;++j) for(int q=0;q<3;++q) {x.box[0][q]=std::min(x.box[0][q],a.c[j][q]);x.box[1][q]=std::max(x.box[1][q],a.c[j][q]);}
                double u[3]={a.c[1][0]-a.c[0][0],a.c[1][1]-a.c[0][1],a.c[1][2]-a.c[0][2]};
                const double length=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
                if(length<1e-9) continue;   // overlap() rejects every pair; the rule decides
                for(double& t:u) t/=length;
                const double w[3]={a.n[1]*u[2]-a.n[2]*u[1],a.n[2]*u[0]-a.n[0]*u[2],a.n[0]*u[1]-a.n[1]*u[0]};
                double pa[4][2];
                for(unsigned j=0;j<a.count;++j) {
                    pa[j][0]=u[0]*a.c[j][0]+u[1]*a.c[j][1]+u[2]*a.c[j][2];
                    pa[j][1]=w[0]*a.c[j][0]+w[1]*a.c[j][1]+w[2]*a.c[j][2];
                }
                for(unsigned j=0;j<a.count;++j) {
                    const double ax=-(pa[(j+1)%a.count][1]-pa[j][1]),ay=pa[(j+1)%a.count][0]-pa[j][0];
                    const double len=std::sqrt(ax*ax+ay*ay);if(len<1e-9) continue;
                    double* v=x.v[x.n];for(int q=0;q<3;++q) v[q]=(ax*u[q]+ay*w[q])/len;
                    x.lo[x.n]=1e300;x.hi[x.n]=-1e300;
                    for(unsigned m=0;m<a.count;++m) {const double d=(pa[m][0]*ax+pa[m][1]*ay)/len;x.lo[x.n]=std::min(x.lo[x.n],d);x.hi[x.n]=std::max(x.hi[x.n],d);}
                    ++x.n;
                }
            }
            auto separated=[&](size_t i,size_t j) {
                const Axes& a=axes[i];const Axes& b=axes[j];
                for(unsigned k=0;k<a.n;++k) {
                    double lo=0,hi=0;
                    for(int q=0;q<3;++q) {
                        const double e0=a.v[k][q]*b.box[0][q],e1=a.v[k][q]*b.box[1][q];
                        lo+=std::min(e0,e1);hi+=std::max(e0,e1);
                    }
                    if(std::min(a.hi[k],hi)-std::max(a.lo[k],lo)<0.5-0.001) return true;
                }
                return false;
            };
            auto visit=[&](const Key& p,const Key& q) {
                if(std::abs(p.ax-q.ax)>0.015 || std::abs(p.ay-q.ay)>0.015 || std::abs(p.az-q.az)>0.015) return;
                // reach: of the later record's face (b in the rule).
                if(std::abs(p.ae-q.ae)>(p.i>q.i?p.reach:q.reach)) return;
                const size_t i=std::min(p.i,q.i),j=std::max(p.i,q.i);
                if(separated(i,j)) return;
                ++coplanar_obj_tested;
                if(coplanar(i,j)) found.push_back({i,j});
            };
            for(size_t x=0,next=0;x<keys.size();++x) {
                const Key& p=keys[x];
                // Later faces of the same bucket, within the window.
                for(size_t y=x+1;y<keys.size() && keys[y].bx==p.bx && keys[y].ae-p.ae<=window;++y) visit(p,keys[y]);
                // The next bucket's faces within the window (either side).
                if(next<=x) next=x+1;
                while(next<keys.size() && keys[next].bx==p.bx) ++next;
                if(next<keys.size() && keys[next].bx==p.bx+1) {
                    size_t y=next;
                    while(y<keys.size() && keys[y].bx==p.bx+1 && keys[y].ae<p.ae-window) ++y;
                    for(;y<keys.size() && keys[y].bx==p.bx+1 && keys[y].ae<=p.ae+window;++y) visit(p,keys[y]);
                }
            }
            std::sort(found.begin(),found.end());
            ++coplanar_obj_meshes;coplanar_obj_faces+=keys.size();coplanar_obj_found+=found.size();
            coplanar_obj_max=std::max<uint64_t>(coplanar_obj_max,keys.size());
            if(coplanar_prune_check()) {
                std::vector<std::pair<size_t,size_t>> every;
                for(size_t i=0;i<faces.size();++i) if(planar[i])
                    for(size_t j=i+1;j<faces.size();++j) if(planar[j] && coplanar(i,j)) every.push_back({i,j});
                ++coplanar_prune_checked;coplanar_prune_mismatch+=every!=found;
            }
            return found;
        }
        ++coplanar_prune_fallbacks;
    }
    // D17AM2: world meshes have hundreds of faces; compare only faces whose
    // planes fall in the same or a neighboring bucket (normal to 1/64,
    // distance to 4 units, sign-canonical). Props keep the full comparison.
    if(bucketed) {
        std::vector<std::pair<std::array<int64_t,4>,size_t>> keys;
        for(size_t i=0;i<faces.size();++i) {
            if(!planar[i]) continue;
            const CoplanarFace& a=faces[i];int big=0;
            for(int k=1;k<3;++k) if(std::abs(a.n[k])>std::abs(a.n[big])) big=k;
            const double s=a.n[big]<0?-1:1;
            keys.push_back({{std::llround(s*a.n[0]*64),std::llround(s*a.n[1]*64),std::llround(s*a.n[2]*64),(int64_t)std::floor(s*a.d/4)},i});
        }
        std::sort(keys.begin(),keys.end());
        for(size_t x=0;x<keys.size();++x)
            for(size_t y=x+1;y<keys.size();++y) {
                const auto& ka=keys[x].first;const auto& kb=keys[y].first;
                if(ka[0]!=kb[0] || ka[1]!=kb[1] || ka[2]!=kb[2] || kb[3]>ka[3]+1) break;
                pairs.push_back(std::minmax(keys[x].second,keys[y].second));
            }
        std::sort(pairs.begin(),pairs.end());
    } else {
        for(size_t i=0;i<faces.size();++i) if(planar[i])
            for(size_t j=i+1;j<faces.size();++j) if(planar[j]) pairs.push_back({i,j});
    }
    for(const auto& [i,j]:pairs) if(coplanar(i,j)) found.push_back({i,j});
    return found;
}
// Ranks the faces of each coplanar pair (i the earlier record: it is painted
// last unless j sorts nearer), gives each overlapping group one shared sort
// depth, and orders the faces by rank.
void apply_coplanar(const Frame& f,std::vector<Poly>& polys,const std::vector<std::pair<size_t,size_t>>& pairs) {
    if(pairs.empty()) return;
    std::vector<size_t> group(polys.size());
    for(size_t i=0;i<group.size();++i) group[i]=i;
    auto root=[&](size_t i) {while(group[i]!=i) i=group[i]=group[group[i]];return i;};
    auto slot=[&](const Poly& p) {
        if(unified_scene(f) && p.native_order) return p.native_slot;
        uint32_t sum=0;for(unsigned j=0;j<p.count;++j) sum+=f.verts[p.idx[j]].sz;
        const int64_t zsf=(int32_t)(p.count==4?f.zsf4:f.zsf3);
        return (int)(((zsf*sum)>>12)>>3)+p.bias;
    };
    // D17AV: a face ranks behind every face painted over it (one more than
    // the highest of them), not by how many there are: with A over B and B
    // over C, counting gave B and C the same rank and they fought.
    // A face made of some of another's corners (a triangle over half of a
    // quad) can never sort farther than it, so the original paints it on top
    // except when both share the farthest corner and tie, where record order
    // decides: turning the view swapped them back and forth (slot 8's wall).
    // On a tie the subset face wins, so it stays on top in every view.
    auto subset=[](const Poly& a,const Poly& b) {
        unsigned distinct=0,shared=0;
        for(unsigned x=0;x<a.count;++x) {
            bool repeat=false,found=false;
            for(unsigned y=0;y<x;++y) repeat|=a.idx[y]==a.idx[x];
            if(repeat) continue;
            ++distinct;
            for(unsigned y=0;y<b.count;++y) found|=b.idx[y]==a.idx[x];
            shared+=found;
        }
        unsigned other=0;
        for(unsigned x=0;x<b.count;++x) {bool repeat=false;for(unsigned y=0;y<x;++y) repeat|=b.idx[y]==b.idx[x];other+=!repeat;}
        return shared==distinct && distinct<other;
    };
    auto duplicate=[&](const Poly& a,const Poly& b) {
        if(!subset(a,b) || a.textured!=b.textured || (a.textured && (a.clut!=b.clut || a.tpage!=b.tpage))) return false;
        for(unsigned x=0;x<a.count;++x)
            for(unsigned y=0;y<b.count;++y)
                if(a.idx[x]==b.idx[y] && (a.colors[x]!=b.colors[y] || (a.textured && a.uv[x]!=b.uv[y]))) return false;
        return true;
    };
    std::vector<std::pair<size_t,size_t>> order; // {winner, loser}
    for(const auto& [i,j]:pairs) {
        const int si=slot(polys[i]),sj=slot(polys[j]);
        bool j_wins=sj<si || (sj==si && subset(polys[j],polys[i]) && !subset(polys[i],polys[j]));
        // A face that only repeats part of a bigger one (same texture,
        // palette and texture coordinates at every shared corner: slot 8's
        // wall panels) adds nothing but its own shading break, so the bigger
        // face stays on top and is shaded as a whole (smooth_quad_shading).
        if(duplicate(polys[j],polys[i])) j_wins=false;
        else if(duplicate(polys[i],polys[j])) j_wins=true;
        order.push_back(j_wins?std::make_pair(j,i):std::make_pair(i,j));
        group[root(i)]=root(j);
    }
    // Ties broken by the subset rule could in principle close a cycle;
    // a longest path is at most one step per pair, so stop there.
    for(size_t pass=0,changed=1;changed && pass<=order.size();++pass) {
        changed=0;
        for(const auto& [w,l]:order)
            if(polys[l].coplanar_rank<polys[w].coplanar_rank+1) {polys[l].coplanar_rank=polys[w].coplanar_rank+1;changed=1;}
    }
    std::vector<double> sum(polys.size(),0);std::vector<unsigned> corners(polys.size(),0);
    for(size_t i=0;i<polys.size();++i) {
        for(unsigned j=0;j<polys[i].count;++j) sum[root(i)]+=f.verts[polys[i].idx[j]].sz;
        corners[root(i)]+=polys[i].count;
    }
    for(size_t i=0;i<polys.size();++i) {
        const size_t r=root(i);
        if(corners[r]>polys[i].count && polys[i].key_z<=0) polys[i].key_z=sum[r]/corners[r];
    }
    std::stable_sort(polys.begin(),polys.end(),[](const Poly& a,const Poly& b) {return a.coplanar_rank<b.coplanar_rank;});
}
bool coplanar_on() {static const bool on=env_int("DNTTK_NEAR_COPLANAR",1,0,1)==1;return on;}
void rank_coplanar(const Frame& f,std::vector<Poly>& polys) {
    if(!coplanar_on()) return;
    static const int order4[4]={0,1,3,2};
    std::vector<CoplanarFace> faces(polys.size());std::vector<bool> planar(polys.size(),false);
    for(size_t i=0;i<polys.size();++i) {
        const Poly& p=polys[i];
        for(unsigned j=0;j<p.count;++j) {
            const auto& v=f.verts[p.idx[p.count==4?order4[j]:j]];
            for(int k=0;k<3;++k) faces[i].c[j][k]=v.view[k];
        }
        planar[i]=coplanar_face(faces[i],p.count);
    }
    apply_coplanar(f,polys,coplanar_pairs(faces,planar,!f.object));
}
// D17AR3: world pieces do not move (D17AR2 proof 2), so which of a mesh's
// faces are coplanar and overlap does not depend on the view. The pairs are
// found once per mesh in its own (exact integer) coordinates and kept, keyed
// by the mesh address and checked against a hash of its vertex positions and
// polygon list that world() folds in as it reads them. Only the ranking,
// which depends on the view, runs every frame. Before, every host piece
// repeated the search in view space: about 13 us of its 48. The search
// itself is unchanged; DNTTK_COPLANAR_CACHE=0 (developer) repeats it in view
// space every frame, as before, and DNTTK_COPLANAR_CHECK=1 (developer) runs
// both and counts meshes whose ranks or sort depths differ.
struct CoplanarMesh {uint64_t sig=0;std::vector<std::pair<uint32_t,uint32_t>> pairs;};
PSX_RL_OBJ std::vector<std::pair<uint32_t,CoplanarMesh>> coplanar_meshes; // sorted by mesh address
PSX_RL_COPY(coplanar_meshes)
PSX_RL uint64_t coplanar_hits=0,coplanar_builds=0,coplanar_checked=0,coplanar_mismatch=0;
PSX_RL_COPY(coplanar_hits) PSX_RL_COPY(coplanar_builds) PSX_RL_COPY(coplanar_checked) PSX_RL_COPY(coplanar_mismatch)
bool coplanar_cache() {static const bool on=env_int("DNTTK_COPLANAR_CACHE",1,0,1)==1;return on;}
inline uint64_t coplanar_mix(uint64_t h,uint32_t w) {return (h^w)*0x100000001b3ull;}
// taken: every face of the mesh (unified geometry takes them all), tagged
// records in list order; polys: those drawn this frame, in the same order.
void rank_coplanar_world(const Frame& f,std::vector<Poly>& polys,uint32_t mesh,uint64_t sig,const std::vector<uint32_t>& taken) {
    if(!coplanar_on()) return;
    if(!coplanar_cache()) {rank_coplanar(f,polys);return;}
    auto it=std::lower_bound(coplanar_meshes.begin(),coplanar_meshes.end(),mesh,[](const auto& e,uint32_t m){return e.first<m;});
    if(it==coplanar_meshes.end() || it->first!=mesh) it=coplanar_meshes.insert(it,{mesh,{}});
    CoplanarMesh& c=it->second;
    if(c.sig!=sig || !sig) {
        static const int order4[4]={0,1,3,2};
        std::vector<CoplanarFace> faces(taken.size());std::vector<bool> planar(taken.size(),false);
        for(size_t i=0;i<taken.size();++i) {
            const uint32_t record=taken[i]&~1u,word=psx_mod_read_word(record);
            const unsigned count=(taken[i]&1)?4:3;
            for(unsigned j=0;j<count;++j) {
                const uint32_t w0=psx_mod_read_word(mesh+0x1c+8*((word>>(8*(count==4?order4[j]:j)))&0xff));
                const uint32_t xy=((w0&0xff)<<10)|((w0&0xff00)<<15);
                faces[i].c[j][0]=(int16_t)xy;faces[i].c[j][1]=(int16_t)(xy>>16);faces[i].c[j][2]=(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
            }
            planar[i]=coplanar_face(faces[i],count);
        }
        c.pairs.clear();
        for(const auto& [i,j]:coplanar_pairs(faces,planar,true)) c.pairs.push_back({taken[i]&~1u,taken[j]&~1u});
        c.sig=sig;++coplanar_builds;
    } else ++coplanar_hits;
    static const bool check=env_int("DNTTK_COPLANAR_CHECK",0,0,1)==1;
    std::vector<Poly> reference;
    if(check) {reference=polys;rank_coplanar(f,reference);}
    struct Check {const std::vector<Poly>& got;const std::vector<Poly>& want;bool on;
        ~Check() {
            if(!on) return;
            ++coplanar_checked;bool same=got.size()==want.size();
            for(size_t i=0;same && i<got.size();++i) same=got[i].source==want[i].source && got[i].coplanar_rank==want[i].coplanar_rank && got[i].key_z==want[i].key_z;
            coplanar_mismatch+=!same;
        }} verify{polys,reference,check};
    if(c.pairs.empty()) return;
    // Faces culled this frame drop out of their pairs.
    auto find=[&](uint32_t record) {
        auto p=std::lower_bound(polys.begin(),polys.end(),record,[](const Poly& q,uint32_t r){return q.source<r;});
        return p!=polys.end() && p->source==record ? (size_t)(p-polys.begin()) : polys.size();
    };
    std::vector<std::pair<size_t,size_t>> pairs;
    for(const auto& [a,b]:c.pairs) {
        const size_t i=find(a),j=find(b);
        if(i<polys.size() && j<polys.size()) pairs.push_back({i,j});
    }
    apply_coplanar(f,polys,pairs);
}
// D17BF8A: per-mesh topology, kept between draws. An enemy's joint meshes
// are drawn every frame by every enemy of the type, and two pieces of the
// work below depended only on the mesh, not on the view, yet were rebuilt at
// every draw (about 12% of a crowd's game time, note 588 section 4):
// - the weld (corners at one position share a normal) sorted the corners by
//   view position. View positions are exact (near_project: integer MAC / 4096),
//   so two corners share one exactly when R (p - q) = 0, which for a GTE
//   rotation with a nonzero integer determinant means p = q: the weld is the
//   model-space weld, the smallest index of each set of equal model positions,
//   which is what the sort produced (ties by index).
// - the face lists by welded corner: only which faces are degenerate this
//   draw (the 1e-12 test, on world positions) can change them, so that set is
//   compared at every draw and the lists rebuilt when it differs.
// The per-corner sums run as before, over the same faces in the same order,
// so the normals are bit-identical. Keyed by (list, vertices) and checked
// against a signature of the vertex positions, record headers and corner
// words, folded in as object() reads them. A rotation with a zero
// determinant takes the full path. Developer DNTTK_TOPOLOGY_CACHE=0 turns it
// off; DNTTK_TOPOLOGY_CHECK=1 runs both and counts meshes that differ
// (near_clip_debug_json "topology").
struct TopoFace {int idx[4];unsigned n;uint32_t record;};
struct MeshTopology {
    uint64_t sig=0;unsigned count=0;bool valid=false;
    std::vector<int> rep;std::vector<TopoFace> faces;
    // Adjacency for one degenerate set (dead): faces by welded corner.
    std::vector<uint8_t> dead;std::vector<int> fstart,fend,fadj;bool adj=false;
    // Coplanar candidates (records) and whether they were built.
    bool cop_built=false;std::vector<uint32_t> cop_records;
};
PSX_RL_OBJ std::unordered_map<uint64_t,MeshTopology> mesh_topologies;
PSX_RL_COPY(mesh_topologies)
PSX_RL uint64_t topo_builds=0,topo_hits=0,topo_adj_builds=0,topo_singular=0,topo_checked=0,topo_mismatch=0;
PSX_RL_COPY(topo_builds) PSX_RL_COPY(topo_hits) PSX_RL_COPY(topo_adj_builds) PSX_RL_COPY(topo_singular)
PSX_RL_COPY(topo_checked) PSX_RL_COPY(topo_mismatch)
PSX_RL uint64_t topo_cop_skipped=0,topo_cop_subset=0,topo_cop_full=0,topo_cop_checked=0,topo_cop_mismatch=0,topo_cop_meshes=0,topo_cop_records=0;
PSX_RL_COPY(topo_cop_skipped) PSX_RL_COPY(topo_cop_subset) PSX_RL_COPY(topo_cop_full) PSX_RL_COPY(topo_cop_checked)
PSX_RL_COPY(topo_cop_mismatch) PSX_RL_COPY(topo_cop_meshes) PSX_RL_COPY(topo_cop_records)
bool topology_cache() {static const bool v=env_int("DNTTK_TOPOLOGY_CACHE",1,0,1)!=0;return v;}
bool topology_check() {static const bool v=env_int("DNTTK_TOPOLOGY_CHECK",0,0,1)!=0;return v;}
inline uint64_t topo_mix(uint64_t h,uint32_t w) {return (h^w)*0x100000001b3ull;}
int64_t gte_det(const NearGte& g) {
    const int64_t a=g.r[0][0],b=g.r[0][1],c=g.r[0][2],d=g.r[1][0],e=g.r[1][1],h=g.r[1][2],i=g.r[2][0],j=g.r[2][1],k=g.r[2][2];
    return a*(e*k-h*j)-b*(d*k-h*i)+c*(d*j-e*i);
}
// The mesh's entry, rebuilt when the signature changed. nullptr: no cache.
MeshTopology* mesh_topology(uint32_t list,uint32_t vertices,unsigned count,uint64_t sig) {
    if(!topology_cache() || !count) return nullptr;
    MeshTopology& t=mesh_topologies[(uint64_t)list<<32|vertices];
    if(t.sig==sig && t.count==count && (t.valid || t.sig)) {++topo_hits;return t.valid?&t:nullptr;}
    t=MeshTopology{};t.sig=sig;t.count=count;++topo_builds;
    // The weld: the smallest index of each set of equal model positions.
    std::vector<std::array<int32_t,4>> pos(count);
    for(unsigned i=0;i<count;++i) {
        const uint32_t xy=psx_mod_read_word(vertices+8*i);
        pos[i]={(int16_t)xy,(int16_t)(xy>>16),(int16_t)psx_mod_read_half(vertices+8*i+4),(int32_t)i};
    }
    std::vector<std::array<int32_t,4>> sorted=pos;std::sort(sorted.begin(),sorted.end());
    t.rep.resize(count);
    for(unsigned i=0;i<count;++i) {
        const auto& q=sorted[i];
        t.rep[q[3]]=i && sorted[i-1][0]==q[0] && sorted[i-1][1]==q[1] && sorted[i-1][2]==q[2]?t.rep[sorted[i-1][3]]:q[3];
    }
    // Negative control (developer DNTTK_TOPOLOGY_FAULT=1): no weld, no
    // coplanar candidates; DNTTK_TOPOLOGY_CHECK=1 must count mismatches.
    static const bool fault=env_int("DNTTK_TOPOLOGY_FAULT",0,0,1)!=0;
    if(fault) for(unsigned i=0;i<count;++i) t.rep[i]=(int)i;
    // Every face of the list (smooth_model_normals_full's walk).
    uint32_t cursor=list;bool ok=false;
    for(unsigned guard=0;guard<=256 && !ok;++guard) {
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        const uint32_t type=header&0xffff,n=header>>16;
        if(type==0xff) {ok=true;break;}
        const unsigned size=object_record_size(type);
        if(!size || !n || n>4096) return nullptr;
        const unsigned corners=(type&8)?4:3;
        for(uint32_t k=0;k<n;++k,cursor+=size) {
            const uint32_t word=psx_mod_read_word(cursor);TopoFace face{{0,0,0,0},corners,cursor};
            for(unsigned j=0;j<corners;++j) {face.idx[j]=(int)((word>>(8*j))&0xff);if(face.idx[j]>=(int)count) return nullptr;}
            t.faces.push_back(face);
        }
    }
    // Without a terminator the full walk also stops after 257 groups and uses
    // the faces it read (object() rejects such lists before this).
    (void)ok;t.valid=true;
    return &t;
}
// The face lists by welded corner for the faces not dead (in face order).
void topology_adjacency(MeshTopology& t,const std::vector<uint8_t>& dead) {
    const unsigned count=t.count;
    t.dead=dead;t.adj=true;++topo_adj_builds;
    t.fstart.assign(count+1,0);
    for(size_t f=0;f<t.faces.size();++f) if(!dead[f]) for(unsigned j=0;j<t.faces[f].n;++j) ++t.fstart[t.rep[t.faces[f].idx[j]]+1];
    for(unsigned i=0;i<count;++i) t.fstart[i+1]+=t.fstart[i];
    t.fadj.assign(t.fstart[count],0);t.fend.assign(t.fstart.begin(),t.fstart.end()-1);
    for(size_t f=0;f<t.faces.size();++f) {
        if(dead[f]) continue;
        for(unsigned j=0;j<t.faces[f].n;++j) {
            const int r=t.rep[t.faces[f].idx[j]];
            bool seen=false;for(int a=t.fstart[r];a<t.fend[r];++a) seen|=t.fadj[a]==(int)f;
            if(!seen) t.fadj[t.fend[r]++]=(int)f;
        }
    }
}
// D17BF8A: object meshes (enemies' joints, pickups, props) ran the coplanar
// search over every drawn face at every draw, in view space. Which pairs the
// rule accepts can change with the view, so the pairs are not cached as for
// world pieces; instead each mesh keeps the records that could ever be in a
// pair, and the unchanged rule runs only on those (usually none: nothing to
// rank). Proof that no other pair can pass, for the draw's rotation L = R/4096
// (view = L p + t exactly, near_project):
// - with det R != 0, corners equal in view are equal in model space, so each
//   face keeps the same distinct corners and plane-defining triple, and its
//   view plane is the image of its model plane, normal cof(L) n.
// - angle: for any linear M, sin(Mx, My) >= s2(M) s3(M) / s1(M)^2 sin(x, y)
//   (|Mx x My| = |cof(M)(x x y)|); for M = cof(L) that is s3^2 / (s1 s2) >=
//   lmin / lmax of R^T R. The rule needs |dot| >= 0.9999 (sin <= 0.01415).
//   A model pair with sin > 0.1 has sin >= 0.03 in view when lmin / lmax >=
//   0.3.
// - distance: a corner h model units off a face's plane lies at least
//   h * s3(L) off its view plane (n' . L n = 1 / |L^-T n| >= s3). The rule
//   needs every corner of b within 0.5 of a's plane; a model corner more than
//   8 units off lies at least 0.8 off when s3 >= 0.1.
// - lmin and lmax come from Gershgorin discs of the exact integer R R^T, so
//   both bounds are rigorous; a draw outside them runs the full search.
// - a degenerate face (collinear corners) never passes the overlap test
//   (zero width on its own edge axes), with or without a plane.
// Candidates: pairs of faces (both variants of a quad: whole and folded half)
// whose model normals have sin <= 0.1 and one face's corners all within 8
// units of the other's plane. DNTTK_TOPOLOGY_CHECK=1 also runs the full
// search and compares ranks, order and sort depths.
bool cop_bounds(const NearGte& g) {
    int64_t m[3][3];
    // R R^T has the eigenvalues of R^T R; with the view's aspect on row 0
    // (R = A Q) it is A^2, diagonal, so its discs are tight.
    for(int i=0;i<3;++i) for(int j=0;j<3;++j) {int64_t s=0;for(int k=0;k<3;++k) s+=(int64_t)g.r[i][k]*g.r[j][k];m[i][j]=s;}
    int64_t lo=INT64_MAX,hi=0;
    for(int i=0;i<3;++i) {
        int64_t off=0;for(int j=0;j<3;++j) if(j!=i) off+=std::llabs(m[i][j]);
        lo=std::min(lo,m[i][i]-off);hi=std::max(hi,m[i][i]+off);
    }
    // lmin >= 0.01 * 4096^2 (s3 >= 0.1) and lmin / lmax >= 0.3.
    return lo>0 && lo>=167773 && (double)lo>=0.3*(double)hi;
}
void topology_coplanar_build(MeshTopology& t,uint32_t vertices) {
    t.cop_built=true;++topo_cop_meshes;
    struct Shape {uint32_t record;unsigned n;double c[4][3];double nrm[3];bool plane;};
    std::vector<Shape> shapes;
    auto model=[&](int i,double out[3]) {
        const uint32_t xy=psx_mod_read_word(vertices+8*i);
        out[0]=(int16_t)xy;out[1]=(int16_t)(xy>>16);out[2]=(int16_t)psx_mod_read_half(vertices+8*i+4);
    };
    auto add=[&](uint32_t record,const int* idx,unsigned n) {
        Shape s{record,0,{},{0,0,0},false};
        for(unsigned j=0;j<n;++j) {
            double c[3];model(idx[j],c);bool repeat=false;
            for(unsigned k=0;k<s.n;++k) repeat|=s.c[k][0]==c[0] && s.c[k][1]==c[1] && s.c[k][2]==c[2];
            if(!repeat) {for(int q=0;q<3;++q) s.c[s.n][q]=c[q];++s.n;}
        }
        if(s.n>=3) {
            const double u[3]={s.c[1][0]-s.c[0][0],s.c[1][1]-s.c[0][1],s.c[1][2]-s.c[0][2]};
            const double v[3]={s.c[2][0]-s.c[0][0],s.c[2][1]-s.c[0][1],s.c[2][2]-s.c[0][2]};
            const double x=u[1]*v[2]-u[2]*v[1],y=u[2]*v[0]-u[0]*v[2],z=u[0]*v[1]-u[1]*v[0];
            const double l=std::sqrt(x*x+y*y+z*z);
            if(l>0) {s.nrm[0]=x/l;s.nrm[1]=y/l;s.nrm[2]=z/l;s.plane=true;}
        }
        if(s.plane) shapes.push_back(s);
    };
    static const int order4[4]={0,1,3,2};
    for(const TopoFace& face:t.faces) {
        if(face.n==4) {
            int q[4];for(int j=0;j<4;++j) q[j]=face.idx[order4[j]];
            add(face.record,q,4);
            const int half[3]={face.idx[1],face.idx[3],face.idx[2]};
            add(face.record,half,3);
        } else add(face.record,face.idx,3);
    }
    auto near_plane=[](const Shape& a,const Shape& b) {
        for(unsigned k=0;k<b.n;++k) {
            const double h=a.nrm[0]*(b.c[k][0]-a.c[0][0])+a.nrm[1]*(b.c[k][1]-a.c[0][1])+a.nrm[2]*(b.c[k][2]-a.c[0][2]);
            if(std::abs(h)>8) return false;
        }
        return true;
    };
    std::vector<uint32_t> out;
    for(size_t i=0;i<shapes.size();++i)
        for(size_t j=i+1;j<shapes.size();++j) {
            const Shape& a=shapes[i];const Shape& b=shapes[j];
            if(a.record==b.record) continue;
            const double x=a.nrm[1]*b.nrm[2]-a.nrm[2]*b.nrm[1],y=a.nrm[2]*b.nrm[0]-a.nrm[0]*b.nrm[2],z=a.nrm[0]*b.nrm[1]-a.nrm[1]*b.nrm[0];
            if(x*x+y*y+z*z>0.01) continue;   // sin > 0.1
            if(!near_plane(a,b) && !near_plane(b,a)) continue;
            out.push_back(a.record);out.push_back(b.record);
        }
    std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());
    static const bool fault=env_int("DNTTK_TOPOLOGY_FAULT",0,0,1)!=0;
    if(fault) out.clear();
    t.cop_records=std::move(out);topo_cop_records+=t.cop_records.size();
}
void rank_coplanar_object(const Frame& f,std::vector<Poly>& polys,MeshTopology* t,uint32_t vertices) {
    if(!coplanar_on()) return;
    if(!t || t->faces.empty() || !gte_det(f.g) || !cop_bounds(f.g)) {++topo_cop_full;rank_coplanar(f,polys);return;}
    if(!t->cop_built) topology_coplanar_build(*t,vertices);
    const bool check=topology_check();
    std::vector<Poly> want;
    if(check) {want.assign(polys.begin(),polys.end());rank_coplanar(f,want);}
    struct Check {const std::vector<Poly>& got;const std::vector<Poly>& want;bool on;
        ~Check() {
            if(!on) return;
            ++topo_cop_checked;bool same=got.size()==want.size();
            for(size_t i=0;same && i<got.size();++i)
                same=got[i].source==want[i].source && got[i].coplanar_rank==want[i].coplanar_rank &&
                     !std::memcmp(&got[i].key_z,&want[i].key_z,sizeof(double)) && got[i].idx[0]==want[i].idx[0];
            topo_cop_mismatch+=!same;
        }} verify{polys,want,check};
    if(t->cop_records.empty()) {++topo_cop_skipped;return;}
    std::vector<size_t> sub;
    for(size_t i=0;i<polys.size();++i) if(std::binary_search(t->cop_records.begin(),t->cop_records.end(),polys[i].source)) sub.push_back(i);
    if(sub.size()<2) {++topo_cop_skipped;return;}
    ++topo_cop_subset;
    static const int order4[4]={0,1,3,2};
    std::vector<CoplanarFace> faces(sub.size());std::vector<bool> planar(sub.size(),false);
    for(size_t s=0;s<sub.size();++s) {
        const Poly& p=polys[sub[s]];
        for(unsigned j=0;j<p.count;++j) {
            const auto& v=f.verts[p.idx[p.count==4?order4[j]:j]];
            for(int k=0;k<3;++k) faces[s].c[j][k]=v.view[k];
        }
        planar[s]=coplanar_face(faces[s],p.count);
    }
    std::vector<std::pair<size_t,size_t>> pairs;
    for(const auto& [i,j]:coplanar_pairs(faces,planar,false)) pairs.push_back({sub[i],sub[j]});
    apply_coplanar(f,polys,pairs);
}
// D17AC: authenticate the retail payphone shape, not a scene address, slot,
// texture page or a type-table index that another level can reuse. Modified
// models fail closed. Only its opaque FT4 rear panel gets the allowance.
bool phone_mesh(uint32_t vertices,unsigned count) {
    if(count!=10) return false;
    static constexpr int16_t xyz[10][3]={
        {-105,0,-136},{105,0,-136},{-105,0,136},{105,0,136},
        {-105,-395,-136},{105,-395,-136},{-105,-395,136},{105,-395,136},
        {105,-321,-136},{105,-321,136}};
    for(unsigned i=0;i<10;++i) for(unsigned k=0;k<3;++k)
        if((int16_t)psx_mod_read_half(vertices+8*i+2*k)!=xyz[i][k]) return false;
    return true;
}
// D17BA: open models. A static model whose one-sided faces do not close
// (the slot-12 burning barrel: six outer walls, no lid, no inside) shows the
// background through its opening where the far walls' inner sides should be,
// because the original culls back faces (NCLIP) and its low, distant camera
// rarely looked in. Polymorph draws both sides of such a model's one-sided
// faces that form its inside. A model is open when an edge of a one-sided
// face (by corner position, quads in the GPU's 0-1-3-2 order) has no reversed
// twin in another one-sided face, other than at its base (the model's lowest
// corners, standing on the floor); double-sided faces (flames, cards) do not
// close it. Of an open model, a one-sided face gets its back side when that
// side faces the model's center (an inner wall: a flat panel or sign does
// not), it is opaque, and no opposite-facing face lies within 8 units of its
// plane (a back-to-back panel, which would fight it). The inside shows the
// face's own texture and color. Static scene props only: actors, Duke, the
// first-person layer and the sky keep the original rule.
// DNTTK_OPEN_MODELS=0 (developer) keeps the original cull everywhere.
PSX_RL uint64_t open_model_builds=0,open_model_meshes=0,open_model_faces=0,open_model_drawn=0;
PSX_RL_COPY(open_model_builds) PSX_RL_COPY(open_model_meshes) PSX_RL_COPY(open_model_faces)
PSX_RL_COPY(open_model_drawn)
// D17CH: shipped props with no face on one side, listed by the checksum of
// their corner positions (count, FNV-1a as computed below). Such a model's
// side wall that faces inward also gets its back side, so the model is closed
// from behind with that face's own texture. The listed model is the counter
// desk of rooms 8, 12 and 13 of TIME TO KILL, OBEY OR DIE, PIG FACTORY and
// Modern 4 (type 196; 600 x 600 x 340): its customer side is a top strip, a
// kick strip and a recessed panel on the back plane facing the customer, and
// its clerk side has no face, so from there the desk was an empty frame.
// The same corners in every level; textures and face order differ.
// DNTTK_MODEL_BACKS=0 (developer) keeps the original cull.
PSX_RL uint64_t model_backs_meshes=0,model_backs_faces=0;
PSX_RL_COPY(model_backs_meshes) PSX_RL_COPY(model_backs_faces)
bool model_backs_on() {static const bool v=env_int("DNTTK_MODEL_BACKS",1,0,1)!=0;return v;}
bool backless_model(unsigned count,uint32_t corners) {
    return count==12 && corners==0x631564e5u;
}
// FNV-1a of a mesh's corner positions, as open_model_faces_of computes it.
uint32_t corner_sum(uint32_t vertices,unsigned count) {
    uint32_t sum=2166136261u;
    for(unsigned i=0;i<count;++i) sum=((sum^psx_mod_read_word(vertices+8*i))*16777619u^psx_mod_read_half(vertices+8*i+4))*16777619u;
    return sum;
}
struct OpenModel {uint32_t vertices=0,list=0,count=0,sum=0;std::vector<uint32_t> faces;};
const std::vector<uint32_t>& open_model_faces_of(uint32_t mesh,uint32_t vertices,uint32_t list,unsigned count) {
    static PSX_RL_OBJ std::unordered_map<uint32_t,OpenModel> cache;
    // The model's data may be replaced by a level load: the cache entry holds
    // a checksum of its corner positions and face corner lists.
    uint32_t sum=2166136261u,cursor=list;
    for(unsigned i=0;i<count;++i) sum=((sum^psx_mod_read_word(vertices+8*i))*16777619u^psx_mod_read_half(vertices+8*i+4))*16777619u;
    const bool backed=model_backs_on() && backless_model(count,sum);
    for(unsigned guard=0;guard<=256;++guard) {
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;sum=(sum^header)*16777619u;
        const uint32_t type=header&0xffff,n=header>>16,size=object_record_size(type);
        if(type==0xff || !size || !n || n>4096) break;
        for(uint32_t k=0;k<n;++k) sum=(sum^psx_mod_read_word(cursor+k*size))*16777619u;
        cursor+=n*size;
    }
    if(const auto it=cache.find(mesh);it!=cache.end()) {
        const OpenModel& m=it->second;
        if(m.vertices==vertices && m.list==list && m.count==count && m.sum==sum) return m.faces;
    }
    ++open_model_builds;
    OpenModel m{vertices,list,count,sum,{}};
    struct Face {uint32_t record;int idx[4];unsigned n;double normal[3],d;bool translucent;};
    std::vector<Face> faces;
    auto position=[&](int i,double* out){for(int k=0;k<3;++k) out[k]=(int16_t)psx_mod_read_half(vertices+8*i+2*k);};
    auto key=[&](int i){return (uint64_t)psx_mod_read_word(vertices+8*i)<<16|psx_mod_read_half(vertices+8*i+4);};
    std::vector<std::pair<uint64_t,uint64_t>> edges;
    cursor=list;
    for(unsigned guard=0;guard<=256;++guard) {
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        const uint32_t type=header&0xffff,n=header>>16,size=object_record_size(type);
        if(type==0xff || !size || !n || n>4096) break;
        for(uint32_t k=0;k<n;++k,cursor+=size) {
            const uint32_t bits=psx_mod_read_word(cursor+(type==0x20 || type==0x28 || type==0x30 || type==0x38 ? 4 : 8))>>25;
            if(bits&1) continue;
            Face face{cursor,{},(type&8)?4u:3u,{},0,(bits&0x10)!=0};
            const uint32_t word=psx_mod_read_word(cursor);bool bad=false;
            for(unsigned j=0;j<face.n;++j) {face.idx[j]=(word>>(8*j))&0xff;bad|=face.idx[j]>=(int)count;}
            if(bad) continue;
            double a[3],b[3],c[3];position(face.idx[0],a);position(face.idx[1],b);position(face.idx[2],c);
            const double u[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]},v[3]={c[0]-a[0],c[1]-a[1],c[2]-a[2]};
            double nn[3]={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]};
            const double len=std::sqrt(nn[0]*nn[0]+nn[1]*nn[1]+nn[2]*nn[2]);
            if(len<1e-6) continue;
            for(int i=0;i<3;++i) face.normal[i]=nn[i]/len;
            face.d=face.normal[0]*a[0]+face.normal[1]*a[1]+face.normal[2]*a[2];
            static constexpr int quad[4]={0,1,3,2};
            for(unsigned j=0;j<face.n;++j) {
                const int from=face.idx[face.n==4?quad[j]:j],to=face.idx[face.n==4?quad[(j+1)%4]:(j+1)%3];
                if(key(from)!=key(to)) edges.push_back({key(from),key(to)});
            }
            faces.push_back(face);
        }
    }
    std::vector<std::pair<uint64_t,uint64_t>> sorted=edges;std::sort(sorted.begin(),sorted.end());
    double base=-32768,centre[3]={0,0,0};
    for(unsigned i=0;i<count;++i) {
        double p[3];position(i,p);base=std::max(base,p[1]);
        for(int k=0;k<3;++k) centre[k]+=p[k]/count;
    }
    // Key layout: z in bits 0-15, x in 16-31, y in 32-47.
    auto y_of=[](uint64_t k){return (double)(int16_t)(k>>32);};
    bool open=false;
    for(const auto& [a,b]:edges)
        open|=!std::binary_search(sorted.begin(),sorted.end(),std::make_pair(b,a)) && std::min(y_of(a),y_of(b))<base-4;
    if(open || backed) {
        if(open) ++open_model_meshes;
        if(backed) ++model_backs_meshes;
        double low[3]={32767,32767,32767},high[3]={-32768,-32768,-32768};
        for(unsigned i=0;i<count;++i) {
            double p[3];position(i,p);
            for(int k=0;k<3;++k) {low[k]=std::min(low[k],p[k]);high[k]=std::max(high[k],p[k]);}
        }
        for(const auto& face:faces) {
            // With y down, (v1-v0) x (v2-v0) of a front face points into the
            // model: the center lies on the side its back faces.
            const double inside=face.normal[0]*centre[0]+face.normal[1]*centre[1]+face.normal[2]*centre[2]-face.d;
            bool twin=false;
            for(const auto& other:faces) {
                const double dot=face.normal[0]*other.normal[0]+face.normal[1]*other.normal[1]+face.normal[2]*other.normal[2];
                twin|=&other!=&face && dot<-0.99 && std::abs(face.d+other.d)<8.0;
            }
            if(face.translucent || twin) continue;
            if(open && inside>1.0) {m.faces.push_back(face.record);continue;}
            // D17CH: a listed model's face that lies on the model's outer
            // box, in a side wall (not its top or base), with its front
            // turned inward, is the only face of that side: its back is the
            // model's outside.
            if(!backed || inside>-1.0) continue;
            int axis=-1;
            for(int k=0;k<3;k+=2) if(std::abs(face.normal[k])>0.999) axis=k;
            if(axis<0) continue;
            bool hull=high[axis]>low[axis];
            double first[3];position(face.idx[0],first);
            for(unsigned j=0;j<face.n && hull;++j) {
                double q[3];position(face.idx[j],q);
                hull=q[axis]==first[axis] && (q[axis]==low[axis] || q[axis]==high[axis]);
            }
            if(hull) {m.faces.push_back(face.record);++model_backs_faces;}
        }
        std::sort(m.faces.begin(),m.faces.end());
        open_model_faces+=m.faces.size();
    }
    if(cache.size()>=4096) cache.clear();
    OpenModel& slot=cache[mesh];slot=std::move(m);
    return slot.faces;
}
bool open_models_on() {static const bool v=env_int("DNTTK_OPEN_MODELS",1,0,1)!=0;return v;}
// D17BE: the original culls an object quad by its first half (0 1 2) alone.
// A quad folded along its diagonal (the crushed car on TIME TO KILL's street)
// can face away there while its other half (1 3 2) faces the eye, so that
// half vanished as the view turned (a sliver under the cabin). Unified scene
// meshes draw such a quad as its front half, as the world's repeated-corner
// triangle (D17AV). DNTTK_FOLDED_QUADS=0 (developer) keeps the original cull.
PSX_RL uint64_t folded_quads=0;
PSX_RL_COPY(folded_quads)
// D36O lab: the held weapon's culled faces per draw, printed when they change.
// D36O: the held weapon is culled the same way. Its models were built for the
// original's views; first person turns them further (D36N motion, D53G
// gestures), and the Energy Weapon's housing side, a quad folded along its
// diagonal, lost its front half 2.5 degrees from ready (note 573). Modernized
// only; DNTTK_VIEWMODEL_FOLDED=0 (developer) keeps the original cull.
PSX_RL uint64_t viewmodel_folded=0;
PSX_RL_COPY(viewmodel_folded)
bool viewmodel_folded_live() {static const bool v=env_int("DNTTK_VIEWMODEL_FOLDED",1,0,1)!=0;return v && input_modernized();}
bool vm_cull_log_on() {static const bool v=env_int("DNTTK_VIEWMODEL_CULL_LOG",0,0,1)!=0;return v;}
static PSX_RL_OBJ std::string vm_cull_line; PSX_RL_COPY(vm_cull_line)
static PSX_RL uint32_t vm_cull_mesh;
PSX_RL_COPY(vm_cull_mesh)
void vm_cull_note(uint32_t mesh,uint32_t offset,uint32_t type,bool half_front) {
    if(mesh!=vm_cull_mesh) {vm_cull_mesh=mesh;char m[24];std::snprintf(m,sizeof m," mesh=%08x",mesh);vm_cull_line+=m;}
    char b[40];std::snprintf(b,sizeof b," %x:%02x%s",offset,type,half_front?"F":"");vm_cull_line+=b;
}
void vm_cull_flush() {
    static PSX_RL_OBJ std::string last;
    if(!vm_cull_log_on() || vm_cull_line==last) {vm_cull_line.clear();return;}
    std::fprintf(stderr,"[d36o] cull%s\n",vm_cull_line.c_str());
    last=vm_cull_line;vm_cull_line.clear();vm_cull_mesh=0;
}
bool folded_quads_on() {static const bool v=env_int("DNTTK_FOLDED_QUADS",1,0,1)!=0;return v;}
// 0x80010000 entry, same register contract as the world renderer.
// D41H: smooth light on models. TTK's meshes carry no normals (note 184) and
// D41A shades each face by its own plane, so a body shows its facets under a
// light. Each corner of a drawn face takes the area-weighted mean of the
// mesh's face normals at that corner (every face of the list, drawn or
// culled, with corners at the same position welded), limited to faces within
// the crease angle of its own, so rounded parts shade round and hard edges
// (crates, a gun's slide) stay hard. World space, the space of the lights;
// recomputed per draw so animated meshes keep correct normals. Outward
// normals: front faces face the eye (front_facing's sign), so a light
// behind a closed body leaves its far side unlit. A face seen from both
// sides (double-sided, open-model backs) keeps two-sided light
// (shorter normal, gpu_gl_renderer.c). DNTTK_SMOOTH_CREASE=<degrees>
// (developer, default 65).
double smooth_crease_cos() {
    static const double v=std::cos(env_int("DNTTK_SMOOTH_CREASE",65,0,180)*3.14159265358979323846/180.0);return v;
}
void smooth_model_normals_full(const Frame& f,std::vector<Poly>& polys,uint32_t list,unsigned count,uint32_t flags);
void smooth_model_normals_cached(const Frame& f,std::vector<Poly>& polys,MeshTopology& t,uint32_t flags) {
    const unsigned count=t.count;
    struct V3 {double x,y,z;};
    thread_local std::vector<V3> w,fn;thread_local std::vector<uint8_t> dead;thread_local std::vector<double> flen;
    w.resize(count);
    const double* m=light_inv;
    for(unsigned i=0;i<count;++i) {
        const double* p=f.verts[i].view;
        w[i]={m[0]*p[0]+m[1]*p[1]+m[2]*p[2],m[3]*p[0]+m[4]*p[1]+m[5]*p[2],m[6]*p[0]+m[7]*p[1]+m[8]*p[2]};
    }
    const double a0=light_inv[0],a1=light_inv[1],a2=light_inv[2],a3=light_inv[3],a4=light_inv[4],a5=light_inv[5],a6=light_inv[6],a7=light_inv[7],a8=light_inv[8];
    const double det_m=a0*(a4*a8-a5*a7)-a1*(a3*a8-a5*a6)+a2*(a3*a7-a4*a6);
    const double orient=((flags&0x400)?1.0:-1.0)*(det_m<0?-1.0:1.0);
    auto face_normal=[&](const int* idx,unsigned corners) {
        const V3& p0=w[idx[0]];const V3& p1=w[idx[1]];const V3& p2=w[idx[2]];
        V3 e1,e2;
        if(corners==4) {const V3& p3=w[idx[3]];e1={p3.x-p0.x,p3.y-p0.y,p3.z-p0.z};e2={p2.x-p1.x,p2.y-p1.y,p2.z-p1.z};}
        else {e1={p1.x-p0.x,p1.y-p0.y,p1.z-p0.z};e2={p2.x-p0.x,p2.y-p0.y,p2.z-p0.z};}
        return V3{orient*(e1.y*e2.z-e1.z*e2.y),orient*(e1.z*e2.x-e1.x*e2.z),orient*(e1.x*e2.y-e1.y*e2.x)};
    };
    const size_t nf=t.faces.size();
    fn.resize(nf);dead.resize(nf);
    for(size_t i=0;i<nf;++i) {
        const V3 v=face_normal(t.faces[i].idx,t.faces[i].n);fn[i]=v;
        dead[i]=v.x*v.x+v.y*v.y+v.z*v.z<=1e-12;
    }
    if(!t.adj || t.dead!=dead) topology_adjacency(t,dead);
    const double crease=smooth_crease_cos();
    const bool lean_len=lean_cut(64);
    if(lean_len) {flen.resize(nf);for(size_t i=0;i<nf;++i) {const V3& q=fn[i];flen[i]=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z);}}
    const int* fstart=t.fstart.data();const int* fend=t.fend.data();const int* fadj=t.fadj.data();const int* rep=t.rep.data();
    for(auto& p:polys) {
        const V3 own=face_normal(p.idx,p.count);
        const double ol=std::sqrt(own.x*own.x+own.y*own.y+own.z*own.z);
        if(ol<=1e-6) continue;
        const double scale=p.two_sided?0.4:1.0;
        for(unsigned j=0;j<p.count;++j) {
            const int r=rep[p.idx[j]];V3 sum{0,0,0};
            for(int a=fstart[r];a<fend[r];++a) {
                const V3& q=fn[fadj[a]];
                const double ql=lean_len?flen[fadj[a]]:std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z);
                if((q.x*own.x+q.y*own.y+q.z*own.z)<crease*ql*ol) continue;
                sum.x+=q.x;sum.y+=q.y;sum.z+=q.z;
            }
            double sl=std::sqrt(sum.x*sum.x+sum.y*sum.y+sum.z*sum.z);
            if(sl<=1e-9) {sum=own;sl=ol;}
            p.n[j][0]=(float)(scale*sum.x/sl);p.n[j][1]=(float)(scale*sum.y/sl);p.n[j][2]=(float)(scale*sum.z/sl);
        }
    }
}
void smooth_model_normals(const Frame& f,std::vector<Poly>& polys,uint32_t list,unsigned count,uint32_t flags,MeshTopology* t) {
    if(polys.empty() || !count) return;
    static const bool smooth_trace=std::getenv("DNTTK_SMOOTH_TRACE")!=nullptr;
    if(t && !t->faces.empty() && !smooth_trace) {
        if(!gte_det(f.g)) ++topo_singular;
        else {
            if(topology_check()) {
                std::vector<Poly> want=polys;smooth_model_normals_full(f,want,list,count,flags);
                smooth_model_normals_cached(f,polys,*t,flags);
                bool same=true;for(size_t i=0;i<polys.size() && same;++i) same=!std::memcmp(polys[i].n,want[i].n,sizeof polys[i].n);
                ++topo_checked;topo_mismatch+=!same;
                return;
            }
            smooth_model_normals_cached(f,polys,*t,flags);
            return;
        }
    }
    smooth_model_normals_full(f,polys,list,count,flags);
}
void smooth_model_normals_full(const Frame& f,std::vector<Poly>& polys,uint32_t list,unsigned count,uint32_t flags) {
    if(polys.empty() || !count) return;
    // DNTTK_SMOOTH_TRACE=1 (developer): every 4000 meshes, the mean cost and
    // how many drawn faces' outward normals face the eye (should be all but
    // double-sided faces).
    static const bool smooth_trace=std::getenv("DNTTK_SMOOTH_TRACE")!=nullptr;
    const auto t0=smooth_trace?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    struct V3 {double x,y,z;};
    thread_local std::vector<V3> w;thread_local std::vector<int> rep,order;
    thread_local std::vector<V3> fn;thread_local std::vector<int> fstart,fadj,fill;
    w.resize(count);rep.resize(count);order.resize(count);
    const double* m=light_inv;
    for(unsigned i=0;i<count;++i) {
        const double* p=f.verts[i].view;
        w[i]={m[0]*p[0]+m[1]*p[1]+m[2]*p[2],m[3]*p[0]+m[4]*p[1]+m[5]*p[2],m[6]*p[0]+m[7]*p[1]+m[8]*p[2]};
        order[i]=(int)i;
    }
    // Weld corners at one model position (texture seams): same view position.
    std::sort(order.begin(),order.end(),[&](int a,int b) {
        const double* p=f.verts[a].view;const double* q=f.verts[b].view;
        for(int k=0;k<3;++k) if(p[k]!=q[k]) return p[k]<q[k];
        return a<b;});
    for(unsigned i=0;i<count;++i) {
        const int a=order[i];
        rep[a]=i && !std::memcmp(f.verts[a].view,f.verts[order[i-1]].view,sizeof(double)*3)?rep[order[i-1]]:a;
    }
    const double a0=light_inv[0],a1=light_inv[1],a2=light_inv[2],a3=light_inv[3],a4=light_inv[4],a5=light_inv[5],a6=light_inv[6],a7=light_inv[7],a8=light_inv[8];
    const double det_m=a0*(a4*a8-a5*a7)-a1*(a3*a8-a5*a6)+a2*(a3*a7-a4*a6);
    // det(v0,v1,v2) = n_view . v0 and front faces have sign*det > 0, so the
    // outward view normal is -sign * n_view; in world space det(M) flips it.
    const double orient=((flags&0x400)?1.0:-1.0)*(det_m<0?-1.0:1.0);
    auto face_normal=[&](const int* idx,unsigned corners) {
        const V3& p0=w[idx[0]];const V3& p1=w[idx[1]];const V3& p2=w[idx[2]];
        V3 e1,e2;
        if(corners==4) {const V3& p3=w[idx[3]];e1={p3.x-p0.x,p3.y-p0.y,p3.z-p0.z};e2={p2.x-p1.x,p2.y-p1.y,p2.z-p1.z};}
        else {e1={p1.x-p0.x,p1.y-p0.y,p1.z-p0.z};e2={p2.x-p0.x,p2.y-p0.y,p2.z-p0.z};}
        return V3{orient*(e1.y*e2.z-e1.z*e2.y),orient*(e1.z*e2.x-e1.x*e2.z),orient*(e1.x*e2.y-e1.y*e2.x)};
    };
    // Every face of the list, by welded corner (two passes: count, fill).
    fn.clear();fadj.clear();fstart.assign(count+1,0);
    thread_local std::vector<int> fidx;fidx.clear();
    uint32_t cursor=list;
    for(unsigned guard=0;guard<=256;++guard) {
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        const uint32_t type=header&0xffff,n=header>>16;
        if(type==0xff) break;
        const unsigned size=object_record_size(type);
        if(!size || !n || n>4096) return;
        const unsigned corners=(type&8)?4:3;
        for(uint32_t k=0;k<n;++k,cursor+=size) {
            const uint32_t word=psx_mod_read_word(cursor);int idx[4];
            for(unsigned j=0;j<corners;++j) {idx[j]=(int)((word>>(8*j))&0xff);if(idx[j]>=(int)count) return;}
            const V3 v=face_normal(idx,corners);
            if(v.x*v.x+v.y*v.y+v.z*v.z<=1e-12) continue;
            fn.push_back(v);
            for(unsigned j=0;j<corners;++j) {fidx.push_back(rep[idx[j]]);++fstart[rep[idx[j]]+1];}
            fidx.push_back(-1);
        }
    }
    for(unsigned i=0;i<count;++i) fstart[i+1]+=fstart[i];
    fadj.resize(fstart[count]);fill.assign(fstart.begin(),fstart.end()-1);
    for(size_t i=0,face=0;i<fidx.size();++i) {
        if(fidx[i]<0) {++face;continue;}
        // A degenerate quad may name a corner twice: count the face once.
        bool seen=false;for(int j=fstart[fidx[i]];j<fill[fidx[i]];++j) seen|=fadj[j]==(int)face;
        if(!seen) fadj[fill[fidx[i]]++]=(int)face;
    }
    const double crease=smooth_crease_cos();
    // D23AK (developer PSX_RW_LEAN=1, bit 64): each face's length once, not
    // again for every corner that touches it (the same sqrt of the same sum).
    thread_local std::vector<double> flen;
    const bool lean_len=lean_cut(64);
    if(lean_len) {flen.resize(fn.size());for(size_t i=0;i<fn.size();++i) {const V3& q=fn[i];flen[i]=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z);}}
    for(auto& p:polys) {
        const V3 own=face_normal(p.idx,p.count);
        const double ol=std::sqrt(own.x*own.x+own.y*own.y+own.z*own.z);
        if(ol<=1e-6) continue;
        const double scale=p.two_sided?0.4:1.0;
        for(unsigned j=0;j<p.count;++j) {
            const int r=rep[p.idx[j]];V3 sum{0,0,0};
            for(int a=fstart[r];a<fill[r];++a) {
                const V3& q=fn[fadj[a]];
                const double ql=lean_len?flen[fadj[a]]:std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z);
                if((q.x*own.x+q.y*own.y+q.z*own.z)<crease*ql*ol) continue;
                sum.x+=q.x;sum.y+=q.y;sum.z+=q.z;
            }
            double sl=std::sqrt(sum.x*sum.x+sum.y*sum.y+sum.z*sum.z);
            if(sl<=1e-9) {sum=own;sl=ol;}
            p.n[j][0]=(float)(scale*sum.x/sl);p.n[j][1]=(float)(scale*sum.y/sl);p.n[j][2]=(float)(scale*sum.z/sl);
        }
    }
    if(smooth_trace) {
        thread_local uint64_t calls=0,faces=0,ns=0,eye=0,drawn=0;
        for(const auto& p:polys) if(!p.two_sided) {const V3 n=face_normal(p.idx,p.count);const V3& q=w[p.idx[0]];eye+=(n.x*q.x+n.y*q.y+n.z*q.z)<0;++drawn;}
        ++calls;faces+=fn.size();ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        if(calls%4000==0) std::fprintf(stderr,"[TTK smooth] %llu meshes, %.1f faces and %.2f us each, outward toward eye %llu of %llu drawn\n",
            (unsigned long long)calls,(double)faces/calls,ns/1000.0/calls,(unsigned long long)eye,(unsigned long long)drawn);
    }
}
// D41L: a view-space point projected as near_project projects a model one.
NearProjected project_view(const NearGte& g,const double view[3]) {
    NearProjected out{};
    for(int k=0;k<3;++k) out.view[k]=view[k];
    const int64_t m1=(int64_t)std::floor(view[0]),m2=(int64_t)std::floor(view[1]);
    const int32_t ir1=clamp(m1,-0x8000,0x7fff),ir2=clamp(m2,-0x8000,0x7fff);
    out.sz=(uint16_t)clamp((int64_t)std::floor(view[2]),0,0xffff);
    const int32_t q=gte_divide(g.h,out.sz);
    const int64_t x16=(int64_t)g.ofx+(int64_t)ir1*q,y16=(int64_t)g.ofy+(int64_t)ir2*q;
    const int32_t sx=clamp(x16>>16,-0x400,0x3ff),sy=clamp(y16>>16,-0x400,0x3ff);
    out.x16=(int32_t)x16;out.y16=(int32_t)y16;
    out.sxy=(uint32_t)(uint16_t)sx | (uint32_t)(uint16_t)sy<<16;
    bool safe=(uint32_t)out.sz*2>g.h && ir1==m1 && ir2==m2;
    if(safe) {
        const double tx=g.ofx/65536.0+g.h*view[0]/view[2],ty=g.ofy/65536.0+g.h*view[1]/view[2];
        safe=std::abs(tx)<=1000 && std::abs(ty)<=1000;
    }
    out.safe=safe;
    return out;
}
// D41L: the prop's glowing extras (prop_lights.h): additive quads from the
// second bank, self-lit, painter-ordered like other translucent faces.
// Billboards face the camera: their corners are offset in view space from
// the projected anchor.
PSX_RL uint64_t prop_glow_quads=0;
PSX_RL_COPY(prop_glow_quads)
// D57X, D57Y: the ordering slot of a light painted after the scene, its corners
// f.verts[first..]: just nearer than its own nearest corner (the reasons are
// at its use in prop_glows). -1: the light's own sort depth.
int late_light_slot(const Frame& f,const Poly& p,size_t first) {
    static const int late_slot=env_int("DNTTK_PROP_GLOW_LATE_SLOT",-2,-2,0x7ff);
    if(late_slot==-1 || !unified_scene(f)) return -1;
    if(late_slot!=-2) return late_slot;
    uint16_t zmin=0xffff;
    for(size_t j=first;j<f.verts.size();++j) zmin=std::min(zmin,f.verts[j].sz);
    Poly key=p;key.native_order=false;key.key_z=std::max<int>(zmin,1);key.bias=0;key.actor=true;   // no object bias: the corner's own depth
    Vertex none[3]{};
    const int slot=slot_index(f,key,none);
    return slot<0 ? -1 : std::max(2,slot-1);   // never nearer than D57X's slot 2 (what is within a hand's reach stays in front)
}
// D41AG1: how much of a light shaft's sheet shows, per corner f.verts[first..]
// (a flat quad; the eye is the view's origin). A shaft is a few flat sheets.
// With the lens close to a sheet's plane the near plane cut the sheet along a
// hard line across the picture (level where the sheet leans toward the view),
// and a sheet seen edge-on folded into one bright line; both came and went as
// a third-person camera moved through the light. So a sheet fades out as the
// eye nears its plane: over sheet_fade_range units, or for a far corner a
// sixth of its distance (about 9 degrees off edge-on). The plane is the whole
// sheet's and the rest is the corner's own, so the pieces of one sheet still
// meet without a step. DNTTK_SHAFT_FADE=0 (developer): no fade.
void sheet_fade(const Frame& f,size_t first,double out[4]) {
    static const int range=env_int("DNTTK_SHAFT_FADE",420,0,4000);
    for(int j=0;j<4;++j) out[j]=1;
    if(!range) return;
    const double* a=f.verts[first].view;const double* b=f.verts[first+1].view;const double* c=f.verts[first+2].view;
    const double u[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]},v[3]={c[0]-a[0],c[1]-a[1],c[2]-a[2]};
    const double n[3]={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]},l=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
    if(l<1e-6) return;
    const double off=std::fabs(n[0]*a[0]+n[1]*a[1]+n[2]*a[2])/l;
    for(int j=0;j<4;++j) {
        const double* p=f.verts[first+j].view;
        // From 90 units: past the near plane's reach at the picture's corners.
        const double t=std::clamp((off-90)/std::max<double>(range,0.16*std::sqrt(p[0]*p[0]+p[1]*p[1]+p[2]*p[2])),0.0,1.0);
        out[j]=t*t*(3-2*t);
    }
}
uint32_t scaled_rgb(uint32_t c,double k) {
    uint32_t o=0;for(int s=0;s<24;s+=8) o|=(uint32_t)std::lround(((c>>s)&0xff)*k)<<s;
    return o;
}
// D41AH: a glow is light in the air round its lamp, not a sheet: it is hidden
// by what stands more than its own radius (reach) nearer the eye than its
// middle, so the lamp's own faces and the wall behind it do not cut it. It
// tests the depth without writing it. Developer DNTTK_GLOW_DEPTH=0: painter
// order alone.
bool glow_depth_on() {static const bool on=env_int("DNTTK_GLOW_DEPTH",1,0,1)!=0;return on;}
void glow_reach(Poly& p,const Frame& f,size_t first,double reach) {
    double z=0;for(unsigned j=0;j<4;++j) z+=f.verts[first+j].view[2]/4;
    p.glow_depth=true;
    p.depth_scale=z>1 ? std::max(0.25,1-reach/z) : 0.25;
}
void prop_glows(Frame& f,uint32_t mesh,int kind) {
    // D08A50: a halo is light, not a creature's skin: no night-vision remap.
    struct NvKeep {Frame& f;bool was;~NvKeep(){f.nv_glow=was;}} nv_keep{f,f.nv_glow};f.nv_glow=false;
    PropGlow glows[96];   // D57X: a window ray's shaft, floor and dust take 38; D45 a drill pit's heat about 80
    const unsigned n=prop_light_glows(mesh,kind,glows,96);
    for(unsigned i=0;i<n;++i) {
        const PropGlow& q=glows[i];
        const size_t first=f.verts.size();
        if(q.billboard) {
            const NearProjected a=near_project(f.g,(int16_t)std::lround(q.p[0][0]),(int16_t)std::lround(q.p[0][1]),(int16_t)std::lround(q.p[0][2]));
            if(a.view[2]<64) continue;
            const double hw=q.w/2;
            // Up (view space) and the side direction facing the camera; a
            // plain billboard stands along the screen's up.
            double up[3]={0,-1,0},side[3]={1,0,0},h=q.h;
            if(q.upright) {
                // D41Q: the prop's up axis as transformed (turn and sway
                // included), minus its part along the view ray to the anchor.
                const NearProjected t=near_project(f.g,(int16_t)std::lround(q.p[0][0]),(int16_t)std::lround(q.p[0][1]-256),(int16_t)std::lround(q.p[0][2]));
                double u[3],n[3];
                const double nl=std::sqrt(a.view[0]*a.view[0]+a.view[1]*a.view[1]+a.view[2]*a.view[2]);
                for(int k=0;k<3;++k) {u[k]=t.view[k]-a.view[k];n[k]=a.view[k]/nl;}
                const double ul=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
                if(ul>1e-6) {
                    for(double& c:u) c/=ul;
                    const double along=u[0]*n[0]+u[1]*n[1]+u[2]*n[2];
                    for(int k=0;k<3;++k) u[k]-=along*n[k];
                    const double l=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
                    if(l>0.05) {
                        for(int k=0;k<3;++k) up[k]=u[k]/l;
                        h*=std::max(l,0.4);
                    }
                }
                // side = n x up: across the screen, to the right of the flame.
                side[0]=n[1]*up[2]-n[2]*up[1];side[1]=n[2]*up[0]-n[0]*up[2];side[2]=n[0]*up[1]-n[1]*up[0];
                const double sl=std::sqrt(side[0]*side[0]+side[1]*side[1]+side[2]*side[2]);
                if(sl>1e-6) for(double& c:side) c/=sl; else {side[0]=1;side[1]=side[2]=0;}
            }
            double top[3],bottom[3];
            for(int k=0;k<3;++k) {top[k]=a.view[k]+up[k]*h*q.anchor_y;bottom[k]=top[k]-up[k]*h;}
            double c[4][3];
            for(int k=0;k<3;++k) {
                c[0][k]=top[k]+side[k]*(q.sway-hw);c[1][k]=top[k]+side[k]*(q.sway+hw);
                c[2][k]=bottom[k]-side[k]*hw;c[3][k]=bottom[k]+side[k]*hw;
            }
            for(const auto& v:c) f.verts.push_back(project_view(f.g,v));
        } else {
            for(const auto& v:q.p) f.verts.push_back(near_project(f.g,(int16_t)std::lround(v[0]),(int16_t)std::lround(v[1]),(int16_t)std::lround(v[2])));
        }
        bool visible=false;
        for(size_t j=first;j<f.verts.size();++j) visible|=f.verts[j].view[2]>=64;
        if(!visible) {f.verts.resize(first);continue;}
        Poly p{};p.count=4;p.actor=false;p.textured=true;p.two_sided=true;p.glow=true;p.foreign=true;p.bias=-1;
        p.command=0x36000000u;   // gouraud, textured, semi-transparent
        p.tpage=prop_light_tpage;p.clut=0;
        const uint32_t u0=(uint32_t)q.u,v0=(uint32_t)q.v,u1=u0+q.tw-1,v1=v0+q.th-1;
        p.uv[0]=u0|v0<<8;p.uv[1]=u1|v0<<8;p.uv[2]=u0|v1<<8;p.uv[3]=u1|v1<<8;
        const uint32_t col=(uint32_t)q.rgb[0]|(uint32_t)q.rgb[1]<<8|(uint32_t)q.rgb[2]<<16;
        const uint32_t col_far=q.fade ? (uint32_t)q.rgb_far[0]|(uint32_t)q.rgb_far[1]<<8|(uint32_t)q.rgb_far[2]<<16 : col;   // D57X
        for(unsigned j=0;j<4;++j) {p.idx[j]=(int)(first+j);p.colors[j]=j<2?col:col_far;}
        if(kind==prop_light_window_ray && q.fade) {   // D41AG1: a shaft's sheet
            double k[4];sheet_fade(f,first,k);
            for(int j=0;j<4;++j) p.colors[j]=scaled_rgb(p.colors[j],k[j]);
            if(!(p.colors[0]|p.colors[1]|p.colors[2]|p.colors[3])) {f.verts.resize(first);continue;}
        }
        p.glow_depth=q.depth;
        // D41AH: every other glow tests the scene's depth too, at its own
        // slot. In painter order alone a halo below a large floor face was
        // painted over it (the world sorts a face by its farthest corner).
        if(!q.depth && glow_depth_on()) glow_reach(p,f,first,q.billboard?std::max(q.w,q.h)/2:64);
        // D56B: a power-up coin's glow is painted after every face of its
        // coin (painter order, additive). At its own slot (the coin's center)
        // the faces nearer than the center were painted after it, unglowed,
        // and as Duke stepped they crossed that slot: a dark rim face blinked
        // in the glowing coin, most when the coin turned edge-on.
        if((kind==prop_light_powerup || q.on_prop) && f.glow_slot>=0) {p.native_order=true;p.native_slot=f.glow_slot;}
        // D57X: a light that tests the scene's depth without writing it (a
        // window's shafts, its pane, the glass on the floor) is painted after
        // the scene: at its own sort depth it traded places with the opaque
        // faces round it as the view turned (the window's glass 24 units
        // behind the pane's glow, a wall behind a shaft), and a face painted
        // after it covered it whole for a frame or more. The depth test still
        // hides it behind what stands in front. Slot 2 keeps what is within a
        // hand's reach of the eye after it.
        // D57Y: the slot is the one just nearer than the light's own nearest
        // corner, not a fixed slot by the eye. The game's own effect packets
        // (the shards of a broken window, particles, sprites) carry no depth,
        // only their slot: at slot 2 a shaft was painted over the shards of
        // the stained glass flying toward Duke in front of it. An opaque face
        // behind the light still sorts farther than its nearest corner (the
        // world sorts by a face's farthest corner, the window's glass lies
        // behind its pane glow), so it cannot paint over the light.
        // Developer DNTTK_PROP_GLOW_LATE_SLOT (-2 the nearest corner, the
        // default; 0-2047 a fixed slot, D57X's 2; -1 the light's own sort
        // depth).
        if(q.late && q.depth) {const int slot=late_light_slot(f,p,first);if(slot>=0) {p.native_order=true;p.native_slot=slot;}}
        draw(f,p);++prop_glow_quads;
    }
}
// D41S: Quake-style cheap effects for LIVE SHADOWS OFF (documentation/471).
// Planar model shadows (Quake and Hexen II r_shadows): each mesh of a moving
// object (enemies, Duke in third person; not the static-prop loop, which also
// draws the pickups) is
// flattened along a fixed downward direction onto the plane of the floor
// under its origin (the D41P floor grid) and drawn half dark: a black
// semi-transparent texel in mode 0, depth-tested and written a little above
// the floor. Each corner must stand over that same floor (the ground check,
// QSS-M r_shadows_groundcheck): a face reaching past a ledge, into a pit or
// up a wall is left out. The mesh's shadow faces share one ordering slot,
// bracketed by GP0 E6 (set and check the mask bit, then clear): the PS1's
// own stencil, so where faces of one shadow (or two shadows) overlap the
// floor darkens once, as QuakeSpasm's stencil shadows.
// Glows (Hexen II gl_glows, gl_missile_glows): an additive halo facing the
// camera at each round, bolt and flame in flight, tinted by its light,
// painter-ordered like the D41L prop glows.
// Both need LIVE SHADOWS OFF; developer DNTTK_MODEL_SHADOWS=off and
// DNTTK_GLOWS=off (also the menu rows) turn each off.
PSX_RL_OBJ std::vector<std::array<float,8>> glow_src;
PSX_RL_COPY(glow_src)
PSX_RL uint32_t glow_serial=~0u;
PSX_RL_COPY(glow_serial)
PSX_RL uint64_t shade_seen=0,shade_emitted=0;
PSX_RL_COPY(shade_seen) PSX_RL_COPY(shade_emitted)
PSX_RL uint64_t glow_quads=0,shade_meshes=0,shade_faces=0,shade_dropped=0,shade_skipped=0;
PSX_RL_COPY(glow_quads) PSX_RL_COPY(shade_meshes) PSX_RL_COPY(shade_faces) PSX_RL_COPY(shade_dropped)
PSX_RL_COPY(shade_skipped)
bool d41s_base() {
    const char* t=ttk_live_env("DNTTK_SHADOW_EDGES");
    if(t && !std::strcmp(t,"off")) return true;
    // D41AD: LIGHTING ENHANCED (the budget mode, dynamic_lights.inc
    // light_budget_on) has no live shadows whatever LIVE SHADOWS says, so
    // these take their place there too. RELIT and ORIGINAL as before.
    const char* l=ttk_live_env("DNTTK_LIGHTS");const char* b=ttk_live_env("DNTTK_LIGHT_BUDGET");
    return !(l && (!std::strcmp(l,"relit") || !std::strcmp(l,"off"))) && !(b && !std::strcmp(b,"off"));
}
bool d41s_switch(const char* name) {const char* t=ttk_live_env(name);return !(t && !std::strcmp(t,"off"));}
bool model_shades_on() {return d41s_base() && d41s_switch("DNTTK_MODEL_SHADOWS");}
// D41S2: MODEL SHADOWS ROUND ("round"): one soft round shadow per enemy.
bool model_shades_round() {const char* t=ttk_live_env("DNTTK_MODEL_SHADOWS");return t && !std::strcmp(t,"round");}
bool scene_glows_on() {return d41s_base() && d41s_switch("DNTTK_GLOWS");}
void world_to_view(const double w[3],double v[3]) {
    const double d[3]={w[0]-light_eye[0],w[1]-light_eye[1],w[2]-light_eye[2]};
    for(int k=0;k<3;++k) v[k]=(light_m[3*k]*d[0]+light_m[3*k+1]*d[1]+light_m[3*k+2]*d[2])/4096.0;
}
void view_to_world(const double v[3],double w[3]) {
    for(int k=0;k<3;++k) w[k]=light_inv[3*k]*v[0]+light_inv[3*k+1]*v[1]+light_inv[3*k+2]*v[2]+light_eye[k];
}
// A one-word GP0 packet linked at the head of ordering slot index.
bool gp0_word_packet(const Frame& f,int index,uint32_t word) {
    const uint32_t prim=packet_alloc(f,8);
    if(!prim) return false;
    psx_mod_write_word(prim+4,word);
    const uint32_t slot=ordering+(uint32_t)index*8,head=psx_mod_read_word(slot),tag=1u<<24;
    if(!head) {
        psx_mod_write_word(prim,tag);psx_mod_write_word(slot,prim);psx_mod_write_word(slot+4,prim);
        const uint32_t word2=bitmap+((uint32_t)index>>5)*4;
        psx_mod_write_word(word2,psx_mod_read_word(word2)|(0x80000000u>>(index&31)));
    } else {psx_mod_write_word(slot,prim);psx_mod_write_word(prim,tag|(head&0xffffff));}
    return true;
}
// Shadow direction: down, leaning a quarter toward +x and a fifth toward +z
// (fixed in the world, not turning with the model as Quake's did).
constexpr double shade_dx=0.25,shade_dz=0.2,shade_lift=4.0,shade_ground=24.0,shade_rank=0.1;
void model_shade(Frame& f,const std::vector<Poly>& polys) {
    if(!light_eye_valid || polys.empty()) return;
    // The mesh's corners in the world; its lowest point and footprint center.
    std::vector<std::array<double,3>> w(f.verts.size());std::vector<uint8_t> have(f.verts.size(),0);
    double low=-1e30,cx=0,cz=0;unsigned nc=0;
    for(const Poly& p:polys) for(unsigned j=0;j<p.count;++j) {
        const int k=p.idx[j];if(have[k]) continue;
        have[k]=1;view_to_world(f.verts[k].view,w[k].data());
        low=std::max(low,w[k][1]);cx+=w[k][0];cz+=w[k][2];++nc;
    }
    if(!nc) return;
    cx/=nc;cz/=nc;
    // The floor under it: at or below its lowest point (a little above counts:
    // feet sunk into the floor), on that floor's own plane (slopes included).
    float fy=0,sl[2]={0,0};
    const uint32_t found=lamp_bake_floor_height((float)cx,(float)low-64.0f,(float)cz,&fy,sl,true);
    if(static const bool tr=std::getenv("DNTTK_D41S_TRACE")!=nullptr;tr) {static thread_local unsigned k;if(k++%97==0) std::fprintf(stderr,"[TTK d41s] mesh at %.0f %.0f %.0f (lowest) floor %u at %.0f slope %.2f %.2f\n",cx,low,cz,found,found?fy:0.0f,sl[0],sl[1]);}
    if(!found || fy-low>4096) {++shade_skipped;return;}
    auto plane_at=[&](double x,double z){return fy+sl[0]*(x-cx)+sl[1]*(z-cz);};
    static const int debug=env_int("DNTTK_SHADE_DEBUG",0,0,1);   // developer: opaque red, no ground check
    // D08A50: a shadow is not the creature: never the night-vision remap
    // (it inverts luma, so the black patch would glow pale lime).
    Frame s=f;s.verts.clear();s.floor_surf=-1;s.glow=true;s.nv_glow=false;
    std::vector<Poly> out;out.reserve(polys.size());
    double zsum=0;unsigned zn=0;
    for(const Poly& p:polys) {
        if(p.command&0x02000000u) continue;   // translucent faces cast nothing
        Poly q{};q.count=p.count;q.textured=!debug;q.command=debug?0x30000000u:0x36000000u;q.tpage=prop_shade_tpage;q.clut=0;
        q.foreign=true;q.shade=true;q.glow=true;q.actor=true;q.two_sided=true;
        bool ok=true;const size_t first=s.verts.size();
        for(unsigned j=0;j<p.count && ok;++j) {
            const auto& c=w[p.idx[j]];
            const double h=std::max(0.0,plane_at(c[0],c[2])-c[1]);
            double g[3]={c[0]+shade_dx*h,0,c[2]+shade_dz*h};
            const double expect=plane_at(g[0],g[2]);
            float gy=0;
            // Ground check: the floor under the shadow's corner lies on the plane.
            ok=lamp_bake_floor_height((float)g[0],(float)(expect-shade_ground),(float)g[2],&gy) && std::fabs(gy-expect)<=shade_ground;
            if(!ok && debug) {ok=true;gy=(float)expect;}
            g[1]=gy-shade_lift;
            double v[3];world_to_view(g,v);
            ok&=v[2]>8;
            s.verts.push_back(project_view(f.g,v));zsum+=v[2];++zn;
            q.idx[j]=(int)(first+j);q.colors[j]=debug?0x0000ffu:0x808080u;
            q.uv[j]=(uint32_t)(prop_shade_u+1+(j&1))|(uint32_t)(1+(j>>1))<<8;
        }
        if(!ok) {s.verts.resize(first);++shade_dropped;continue;}
        out.push_back(q);
    }
    if(out.empty() || !zn) return;
    const int slot=std::clamp((int)(zsum/zn)>>5,1,0x7ff);
    if(budget(s)<split_reserve+64*(uint32_t)out.size()) {++shade_skipped;return;}
    // One slot for the mesh's shadow, head insertion: the face emitted last is
    // drawn first. Each face is lifted a further shade_rank units toward the eye
    // than the one emitted before it (a depth scale of its plane, as the D17AT
    // decals), so where faces overlap the first drawn wins the depth test and
    // the floor darkens once; 64 ranks at most (about 6 units).
    // Developer DNTTK_SHADE_MASK=1: the GP0 E6 mask bracket instead (the GL
    // renderer's stencil keeps stale mask bits: nothing is drawn).
    static const bool masked=env_int("DNTTK_SHADE_MASK",0,0,1)!=0;
    if(masked && !gp0_word_packet(s,slot,0xe6000000u)) return;
    const unsigned e0=s.emitted;unsigned rank=0;
    for(Poly& q:out) {
        q.native_order=true;q.native_slot=slot;
        const NearDepthPlane pl=near_depth_plane(s.verts[q.idx[0]].view,s.verts[q.idx[1]].view,s.verts[q.idx[2]].view);
        const double dist=std::abs(pl.d);
        if(!masked && dist>64) q.depth_scale=1-(shade_rank*std::min(rank,63u))/dist;
        ++rank;draw(s,q);
    }
    shade_emitted+=s.emitted-e0;
    if(masked) gp0_word_packet(s,slot,0xe6000003u);
    ++shade_meshes;shade_faces+=out.size();
}
// D41S2: MODEL SHADOWS ROUND, a dark disc on the floor under each enemy, as
// the game's own shadow under Duke (a hard-edged oval halving the floor, the
// PS1's mode 0 over black) and Quake's blob shadows (QSS r_shadows 1). The
// enemy is the object in s3 at the actor draw (callers 0x80033778 and
// 0x80034448; position at +4, the hips). One disc per enemy and image, at its
// first limb; its size follows how far the enemy's limbs reached from its
// center in the image before. A fan of round_sides triangles on the floor's
// plane with the planar shadow's black patch; a triangle is dropped where the
// floor under a rim corner is not on that plane (the ground check). Drawn and
// ordered as the planar shadow's faces.
constexpr int round_sides=12;
constexpr double round_scale=0.6,round_min=80,round_max=300,round_first=150;
PSX_RL uint64_t round_discs=0;
PSX_RL_COPY(round_discs)
struct RoundSeen {uint32_t serial=~0u;double cur=0,last=0;};
// The size comes from the image before, so a worker starts from the live picture's (D24M).
PSX_RL_OBJ std::unordered_map<uint32_t,RoundSeen> round_seen;
PSX_RL_COPY(round_seen)
void model_round(Frame& f,const std::vector<Poly>& polys,uint32_t obj) {
    if(!light_eye_valid || polys.empty() || (obj&3) || ((obj<0x80010000u || obj>0x801fff00u) && !enemy_pool_has(obj,0x100))) return;
    const double ox=(int32_t)psx_mod_read_word(obj+4),oy=(int32_t)psx_mod_read_word(obj+8),oz=(int32_t)psx_mod_read_word(obj+12);
    if(round_seen.size()>512) round_seen.clear();
    RoundSeen& r=round_seen[obj];
    const bool first=r.serial!=image_serial;
    if(first) {r.last=r.cur>0?r.cur:r.last;r.cur=0;r.serial=image_serial;}
    // This limb's reach from the center (a limb far from it: another object).
    double reach=0;
    for(const auto& v:f.verts) {
        double w[3];view_to_world(v.view,w);
        const double d=std::hypot(w[0]-ox,w[2]-oz);
        if(d>2000 || std::fabs(w[1]-oy)>2000) return;
        reach=std::max(reach,d);
    }
    r.cur=std::max(r.cur,reach);
    if(!first) return;
    const double R=std::clamp((r.last>0?r.last:round_first)*round_scale,round_min,round_max);
    float fy=0,sl[2]={0,0};
    if(!lamp_bake_floor_height((float)ox,(float)oy,(float)oz,&fy,sl,true) || fy-oy>4096) {++shade_skipped;return;}
    // D08A50: a shadow is not the creature: never the night-vision remap
    // (it inverts luma, so the black patch would glow pale lime).
    Frame s=f;s.verts.clear();s.floor_surf=-1;s.glow=true;s.nv_glow=false;
    bool ok[round_sides+1];double zsum=0;unsigned zn=0;
    for(int i=0;i<=round_sides;++i) {   // 0: the center, then the rim
        const double a=2*3.14159265358979*(i-1)/round_sides;
        double g[3]={ox+(i?std::cos(a)*R:0),0,oz+(i?std::sin(a)*R:0)};
        const double expect=fy+sl[0]*(g[0]-ox)+sl[1]*(g[2]-oz);
        float gy=0;
        ok[i]=lamp_bake_floor_height((float)g[0],(float)(expect-shade_ground),(float)g[2],&gy) && std::fabs(gy-expect)<=shade_ground;
        g[1]=(ok[i]?gy:expect)-shade_lift;
        double v[3];world_to_view(g,v);
        ok[i]=ok[i] && v[2]>8;
        s.verts.push_back(project_view(f.g,v));
        if(ok[i]) {zsum+=v[2];++zn;}
    }
    if(!zn || !ok[0]) {++shade_dropped;return;}
    std::vector<Poly> out;
    for(int i=1;i<=round_sides;++i) {
        const int j=i%round_sides+1;
        if(!(ok[i] && ok[j])) {++shade_dropped;continue;}
        Poly q{};q.count=3;q.textured=true;q.command=0x36000000u;q.tpage=prop_shade_tpage;q.clut=0;
        q.foreign=true;q.shade=true;q.glow=true;q.actor=true;q.two_sided=true;
        const int c[3]={0,i,j};
        for(int k=0;k<3;++k) {q.idx[k]=c[k];q.colors[k]=0x808080u;q.uv[k]=(uint32_t)(prop_shade_u+1+(k&1))|(uint32_t)(1+(k>>1))<<8;}
        out.push_back(q);
    }
    if(out.empty()) return;
    const int slot=std::clamp((int)(zsum/zn)>>5,1,0x7ff);
    if(budget(s)<split_reserve+64*(uint32_t)out.size()) {++shade_skipped;return;}
    const unsigned e0=s.emitted;
    for(Poly& q:out) {q.native_order=true;q.native_slot=slot;draw(s,q);}
    shade_emitted+=s.emitted-e0;++round_discs;shade_faces+=out.size();
}
void scene_glows(CPUState* cpu) {
    if(glow_serial==image_serial) return;
    // Developer DNTTK_D41S_TRACE=1: the counters every 300 images, per process.
    if(static const bool tr=std::getenv("DNTTK_D41S_TRACE")!=nullptr;tr && image_serial%300==0)
        std::fprintf(stderr,"[TTK d41s] pid %ld images %u: meshes seen %llu shadowed %llu skipped %llu, faces %llu dropped %llu emitted %llu, glow sources %zu quads %llu, base %d light %d eye %d\n",
            (long)trace_pid(),image_serial,(unsigned long long)shade_seen,(unsigned long long)shade_meshes,(unsigned long long)shade_skipped,(unsigned long long)shade_faces,
            (unsigned long long)shade_dropped,(unsigned long long)shade_emitted,glow_src.size(),(unsigned long long)glow_quads,(int)d41s_base(),(int)light_frame,(int)light_eye_valid);
    if(!light_eye_valid || !light_frame) return;
    glow_serial=image_serial;
    if(static const bool tr=std::getenv("DNTTK_D41S_TRACE")!=nullptr;tr && !glow_src.empty()) {static unsigned k;if(k++%30==0) std::fprintf(stderr,"[TTK d41s] glows: %zu sources, on %d, first at %.0f %.0f %.0f reach %.0f\n",glow_src.size(),(int)scene_glows_on(),glow_src[0][0],glow_src[0][1],glow_src[0][2],glow_src[0][3]);}
    if(glow_src.empty() || !scene_glows_on()) return;
    Frame f{};if(!begin(f,cpu,false)) return;
    f.scene=true;
    for(const auto& g:glow_src) {
        const double w[3]={g[0],g[1],g[2]};double c[3];world_to_view(w,c);
        // Size from the light's reach; a flame's halo larger than a round's.
        const double size=std::clamp((double)g[3]*(g[7]>0.5f?0.16:0.10),120.0,900.0);
        if(static const bool tr=std::getenv("DNTTK_D41S_TRACE")!=nullptr;tr) {static unsigned k;if(k++%30==0) std::fprintf(stderr,"[TTK d41s] glow view %.0f %.0f %.0f size %.0f\n",c[0],c[1],c[2],size);}
        if(c[2]<size*0.5+64) continue;   // at or behind the eye: no halo in the face
        // Brighter for a stronger light, faded in over the last two sizes toward the eye.
        const double near_fade=std::clamp((c[2]-size*0.5-64)/(2*size),0.0,1.0);
        const double k=0.55*near_fade;
        const size_t first=f.verts.size();
        // Drawn a half size toward the eye, so a halo by a wall is not cut by it.
        const double z=c[2]-size*0.5,sc=z/c[2];
        const double corners[4][3]={{c[0]*sc-size/2,c[1]*sc-size/2,z},{c[0]*sc+size/2,c[1]*sc-size/2,z},{c[0]*sc-size/2,c[1]*sc+size/2,z},{c[0]*sc+size/2,c[1]*sc+size/2,z}};
        for(const auto& v:corners) f.verts.push_back(project_view(f.g,v));
        Poly p{};p.count=4;p.actor=false;p.textured=true;p.two_sided=true;p.glow=true;p.foreign=true;p.bias=-1;
        p.command=0x36000000u;p.tpage=prop_light_tpage;p.clut=0;
        const uint32_t u0=prop_white_halo_u,u1=u0+prop_white_halo_w-1,v1=prop_white_halo_h-1;
        p.uv[0]=u0;p.uv[1]=u1;p.uv[2]=u0|v1<<8;p.uv[3]=u1|v1<<8;
        const double m=std::max({(double)g[4],(double)g[5],(double)g[6],1e-3});
        uint32_t col=0;
        for(int a=0;a<3;++a) col|=(uint32_t)std::clamp((int)std::lround(255*k*g[4+a]/m),0,255)<<(8*a);
        for(unsigned j=0;j<4;++j) {p.idx[j]=(int)(first+j);p.colors[j]=col;}
        draw(f,p);++glow_quads;
    }
}
// D41AF: a plain ladder's light by height (duke_shade.h; note 687). object:
// a level object the static prop loop draws (its color set at 0x8003207c to
// 0x800321b4). Developer DNTTK_DUKE_SHADE=0.
struct LadderShade {bool on=false;double foot=0,head=0,fog=1;int32_t y=0,top=0;};
LadderShade ladder_shade(CPUState* cpu,uint32_t object,uint32_t vertices,unsigned count) {
    LadderShade l;
    static const bool enabled=env_int("DNTTK_DUKE_SHADE",1,0,1)!=0;
    if(!enabled || !input_modernized() || object<0x80010000u || object>0x801fff00u || (object&3) || !count) return l;
    const uint32_t types=psx_mod_read_word(0x800d2660u);
    if(types<0x80010000u || types>0x801f0000u || (types&3)) return l;
    const uint32_t kind=psx_mod_read_word(types+28u*psx_mod_read_half(object+0x2c));
    if(!(kind&0x200u) || (kind&0x500u)) return l;                 // ladder_top.inc plain_ladder
    if(psx_mod_read_word(0x800c0bb8u)) return l;                  // one color for every object
    const uint32_t table=psx_mod_read_word(0x800da454u),room=psx_mod_read_byte(object+0x2e);
    if(table<0x80010000u || table>0x801f0000u || (table&3) || room>=psx_mod_read_word(0x800da47cu)) return l;
    if(psx_mod_read_word(table+88*room+0x0c)&2) return l;         // the room's own flat color
    const uint32_t at=psx_mod_read_word(0x800da348u);
    if(at<0x80010000u || at>0x801ff000u || (at&3)) return l;
    int16_t high=INT16_MAX;for(unsigned i=0;i<count;++i) high=std::min(high,(int16_t)psx_mod_read_half(vertices+8*i+2));
    l.y=(int32_t)psx_mod_read_word(object+8);l.top=l.y+high;
    GuestCol mem;mem.col=at;const colview::Collision<GuestCol> col(mem,at);
    if(!col.sane() || !duke_shade::ladder_top_light(col,(int32_t)psx_mod_read_word(object+4),(int32_t)psx_mod_read_word(object+12),l.top,l.head)) return l;
    l.foot=psx_mod_read_byte(object+0x1b);
    // The game mixes the light with the fog by the prop's depth (s4).
    if(!(psx_mod_read_word(object)&0x400u))
        l.fog=1-std::clamp((int32_t)cpu->gpr[20]-(int32_t)psx_mod_read_word(context+0x6c),0,4096)/4096.0;
    l.on=l.head!=l.foot;
    return l;
}
#include "skylight_rays.inc"   // D41AG
#include "collision_view.inc"   // D17BT1
// D23T: what the game's object renderer gets for an object whose every face
// is host-drawn (no polygons left to it):
//   1 (default) a mesh copy holding only the last two vertex triples and an
//     empty polygon list: the vertex pass runs one or two loop iterations
//     instead of all of them and leaves exactly what the whole pass leaves
//     (GTE data registers and FLAG from the last two RTPTs, its PGXP state,
//     v0/v1/t0-t7, the register save area, the cursor store), and our
//     host code writes the buffer slots after the first two as the pass
//     would; only buffer slots 0-5 (the last triples' values instead of the
//     first's) differ, which nothing reads (D23T check, note 458);
//   0 the whole pass (developer DNTTK_OBJECT_NULL=0, matched comparisons);
//   2 as 1 (the D23T check's job side);
//   3 a null mesh (returns at once): leaves v0/v1/t0-t7 and the GTE as they
//     were, and a caller stores one of those registers into a matrix pad
//     (0x80010d60 copies it on), so it is not exact; developer only
//     (DNTTK_OBJECT_NULL=3), for the cost bound;
//   4 as 3 with every leftover poisoned (the first D23T check).
PSX_RL_OBJ int object_null_mode=env_int("DNTTK_OBJECT_NULL",1,0,4);
PSX_RL_COPY(object_null_mode)
PSX_RL uint32_t poison_state=0x9e3779b9u;
PSX_RL_COPY(poison_state)
uint32_t poison() {poison_state^=poison_state<<13;poison_state^=poison_state>>17;poison_state^=poison_state<<5;return poison_state;}
void object_null_poison(CPUState* cpu,uint32_t mesh) {
    // The vertex buffer (6 words for each three vertices).
    const unsigned count=psx_mod_read_byte(mesh+6);
    const uint32_t buffer=psx_mod_read_word(context+0x10);
    for(uint32_t i=0;i<(count+2)/3*0x18;i+=4) psx_mod_write_word(buffer+i,poison());
    // GTE data registers the pass writes: VXY/VZ 0-5 (LWC2/MTC2), IR0-3
    // 8-11, SXY0-2 and SXYP 12-15, SZ0-3 16-19, MAC0-3 24-27 (RTPT); FLAG.
    for(int r:{0,1,2,3,4,5,8,9,10,11,12,13,14,15,16,17,18,19,24,25,26,27}) cpu->gte_data[r]=poison();
    cpu->gte_ctrl[31]=poison()&0xfffff000u;
    // Registers it returns changed: v0, v1, t0-t7; its register save area.
    for(int r:{2,3,8,9,10,11,12,13,14,15}) cpu->gpr[r]=poison();
    for(uint32_t i=4;i<=0x38;i+=4) psx_mod_write_word(cpu->gpr[29]-i,poison());
}
PSX_RL uint64_t hidden_objects=0;   // D23AK: objects a hidden live frame did not emit
PSX_RL_COPY(hidden_objects)
// D17BI: every vertex of the mesh (model space, exact integers) within half a
// unit of the plane of its first three non-collinear vertices.
// D17BY: the vertices on a prop's bottom plane, the largest model y (y grows
// down), within half a unit; at least three, or none. A face whose corners
// are all marked lies on whatever the prop stands on.
bool base_vertices(uint32_t vertices,unsigned count,std::vector<uint8_t>& base) {
    base.clear();
    if(count<4 || count>256) return false;
    int bottom=INT32_MIN;
    for(unsigned i=0;i<count;++i) bottom=std::max(bottom,(int)(int16_t)(psx_mod_read_word(vertices+8*i)>>16));
    base.resize(count);unsigned on=0;
    for(unsigned i=0;i<count;++i) on+=base[i]=(int)(int16_t)(psx_mod_read_word(vertices+8*i)>>16)==bottom;
    if(on<3) base.clear();
    return !base.empty();
}
bool flat_mesh(uint32_t vertices,unsigned count,bool* upright=nullptr) {
    if(count<3 || count>256) return false;
    int64_t v[256][3];
    for(unsigned i=0;i<count;++i) {
        const uint32_t xy=psx_mod_read_word(vertices+8*i);
        v[i][0]=(int16_t)xy;v[i][1]=(int16_t)(xy>>16);v[i][2]=(int16_t)psx_mod_read_half(vertices+8*i+4);
    }
    for(unsigned b=1;b<count;++b) for(unsigned c=b+1;c<count;++c) {
        const int64_t e1[3]={v[b][0]-v[0][0],v[b][1]-v[0][1],v[b][2]-v[0][2]},e2[3]={v[c][0]-v[0][0],v[c][1]-v[0][1],v[c][2]-v[0][2]};
        const int64_t n[3]={e1[1]*e2[2]-e1[2]*e2[1],e1[2]*e2[0]-e1[0]*e2[2],e1[0]*e2[1]-e1[1]*e2[0]};
        const double length=std::sqrt((double)n[0]*n[0]+(double)n[1]*n[1]+(double)n[2]*n[2]);
        if(length<1) continue;
        for(unsigned i=0;i<count;++i) {
            const double d=((double)n[0]*(v[i][0]-v[0][0])+(double)n[1]*(v[i][1]-v[0][1])+(double)n[2]*(v[i][2]-v[0][2]))/length;
            if(std::abs(d)>0.5) return false;
        }
        if(upright) *upright=std::abs((double)n[1])<0.1*length;
        return true;
    }
    return false;
}
void object(CPUState* cpu) {
    const uint32_t mesh=cpu->gpr[4];
    const LimbPresentation limb=first_person_limb_presentation();
    const bool viewmodel=limb.viewmodel();
    // D36H9: first-person hang legs share the third-person body's
    // screen-door coverage, every face host-drawn with it.
    const bool fp_legs=!third_person_camera_live() && first_person_duke_drawing() && limb.owner==LimbOwner::Legs;
    const double coverage=fp_legs?first_person_legs_coverage():third_person_duke_drawing()?third_person_body_coverage():1.0;
    const bool lit_body=light_frame && duke_light_on() && unified() && limb.owner==LimbOwner::Native &&
        third_person_body_lightable();
    const bool body=(third_person_duke_drawing() && third_person_camera_live() && coverage<1.0) || (fp_legs && coverage<1.0) || lit_body;
    // D18E: an era costume's copy has its textures only in the second bank:
    // never left to the native routine, which would sample retail VRAM there.
    const bool costume=costume_owns(mesh) && costume_owns(psx_mod_read_word(mesh+0x10)) && costume_owns(psx_mod_read_word(mesh+0x14));
    if(!viewmodel && !limb.world_clip() && (first_person_duke_drawing() || third_person_duke_drawing()) && !body && !costume) {++duke_skips;return;}
    const bool actor=first_person_actor_drawing() || third_person_duke_drawing();
    ++object_stats.seen;
    // D41D1: the object animation table (ctx+0x60 is only set while objects
    // draw), for the sign scan's animated faces (near_clip_object_animation).
    if(const uint32_t a=psx_mod_read_word(context+0x60);a>=0x80010000u && a<=0x801ffff0u && !(a&3)) last_object_animation=a;
    const unsigned count=psx_mod_read_byte(mesh+6);
    const uint32_t vertices=psx_mod_read_word(mesh+0x10),list=psx_mod_read_word(mesh+0x14);
    // D08A35: the hat head copy keeps its vertices and list beside it.
    const bool hat=cowboy_hat_mesh(mesh) && cowboy_hat_mesh(vertices) && cowboy_hat_mesh(list);
    const bool borrowed=sky_borrow_owns(mesh) && sky_borrow_owns(vertices) && sky_borrow_owns(list);
    // D53: the Duke 3D-style TV (security_monitor.cpp) lives in mod memory
    // and its textures only in the second bank, like the borrowed sky.
    const bool tv=security_tv_owns(mesh) && security_tv_owns(vertices) && security_tv_owns(list);
    const bool glow_copy=security_glow_owns(mesh) && security_glow_owns(vertices) && security_glow_owns(list);
    // D57B rev 2: a DeLorean stand's copy: its corners in mod memory, its faces the model's own.
    const bool stand=prop_stand_owns(mesh) && prop_stand_owns(vertices) && list>=0x80010000 && list<=0x801ffff0;
    const bool rpg=rpg_deploy_owns(mesh) && rpg_deploy_owns(vertices) && list>=0x80010000 && list<=0x801ffff0;   // D63A
    if(!count || ((vertices<0x80010000 || vertices>0x801ffff0 || list<0x80010000 || (list>0x801ffff0 && list!=missing_texture_copy+0x20 && !wheel_list_owns(list) && !street_lamp_list_owns(list))) && !hat && !borrowed && !tv && !costume && !glow_copy && !stand && !rpg)) return;   // D66A: the wheel's capped list; D17CG the street lamp's
    Frame f{};if(!begin(f,cpu,true)) return;
    f.nv_glow=night_vision_glow_object();
    // D08A46: a red or yellow key card (in the world or in Duke's hand).
    KeycardRecolour keycard;
    const bool keycard_on=keycard_frame(viewmodel || first_person_duke_drawing() || third_person_duke_drawing(),keycard);
    // D08A45: a Family Jewel model (any object showing one) in blue, green or
    // red, and placed jewels in their holder (the wheel) by socket.
    JewelRecolour jewel;
    const bool jewel_on=jewel_frame(mesh,viewmodel || first_person_duke_drawing() || third_person_duke_drawing(),jewel);
    const bool game_view=game_camera_view();   // D52
    light_probe_cur=mesh;
    // D57F: a prop whose game light is too bright (the time machine's top).
    const int prop_kind=prop_light_kind && !viewmodel ? prop_light_kind(mesh) : 0;
    const float prop_tone=prop_kind && prop_light_tone ? prop_light_tone(prop_kind) : 1.0f;
    // D36P: a teleporter pad (the drawn object, found in the draw's
    // registers by its model +0x44): its disc reads one of our palettes,
    // Duke 3D's shimmer while usable, smoked glass while not, and may spin.
    int pad_palette=-1;double pad_turn=0;
    float pad_frame=1.0f;uint16_t pad_clut_a=0;bool frame_style=false,leak_style=false;float pad_vs[64]={};float pad_beat=0;
    if(prop_kind==prop_light_teleporter && prop_light_visuals && prop_light_visuals() && teleport_pad_ours.load(std::memory_order_relaxed) && disc_palettes_ready()) {
        uint32_t pad=0;
        for(int r:{18,16,17,19,20,21,22,23,4,5,6,7}) {
            const uint32_t o=cpu->gpr[r];
            if(o>=0x80010000u && o<=0x801fff00u && !(o&3) && psx_mod_read_word(o+0x44)==mesh && psx_mod_read_half(o+0x2c)==teleport_pad_type) {pad=o;break;}
        }
        if(pad) {
            const uint32_t ms=ttk_draw_clock_ms();
            const bool usable=teleport_pad_usable(pad),flare=usable && teleport_pad_flare(pad,ms)>0.0f;
            pad_palette=!usable ? teleport_pad_off : flare ? 2 : teleport_pad_frame(ms);
            teleport_pad_draws.fetch_add(1,std::memory_order_relaxed);teleport_pad_drawn_palette.store(pad_palette,std::memory_order_relaxed);
            // The metal frame pulses with the disc (same clock, same draw).
            frame_style=teleport_pad_style.load(std::memory_order_relaxed)==teleport_pad_style_frame;
            leak_style=usable && teleport_pad_style.load(std::memory_order_relaxed)==teleport_pad_style_leak;
            pad_beat=flare ? 1.0f : teleport_pad_beat(ms);
            if(leak_style) {
                // Each vertex's nearness to the disc's edge (1 at the edge's
                // radius and height, 0 at the outer rim or the frame's foot).
                const uint32_t vp=psx_mod_read_word(mesh+0x10);const unsigned nv=std::min(64u,(unsigned)psx_mod_read_byte(mesh+6));
                float rin=1e9f,rout=0,ytop=1e9f,ybot=-1e9f,r[64],y[64];
                for(unsigned j=0;j<nv;++j) {
                    const float x=(float)(int16_t)psx_mod_read_half(vp+8*j),yy=(float)(int16_t)psx_mod_read_half(vp+8*j+2),z=(float)(int16_t)psx_mod_read_half(vp+8*j+4);
                    r[j]=std::sqrt(x*x+z*z);y[j]=yy;
                    if(r[j]>1) rin=std::min(rin,r[j]);
                    rout=std::max(rout,r[j]);ytop=std::min(ytop,yy);ybot=std::max(ybot,yy);
                }
                for(unsigned j=0;j<nv;++j) {
                    const float tr=rout>rin ? std::clamp((rout-r[j])/(rout-rin),0.0f,1.0f) : 0.0f;
                    const float ty=ybot>ytop ? std::clamp((ybot-y[j])/(ybot-ytop),0.0f,1.0f) : 0.0f;
                    pad_vs[j]=tr*ty;
                }
            }
            if(usable && frame_style) pad_frame=1.0f+teleport_pad_frame_gain*(flare ? 1.0f : teleport_pad_beat(ms));
            pad_turn=teleport_pad_spin.load(std::memory_order_relaxed)*(ms%3600000u)/1000.0*3.14159265358979/180.0;
        }
    }
    f.hanging=prop_kind==prop_light_portal_top && prop_tone!=1.0f;   // the extras on
    // D41AC: only a light fixture's model (a prop-light kind, or a glowing
    // sign or panel found by the neon scan) keeps the shader's emitter rule
    // (its neon, shade or lens glows in a dim room); Duke, his weapons,
    // pickups, enemies, doors and furniture dim with the room.
    f.no_emitter=prop_kind==prop_light_none && model_emitters_fixtures_only.load(std::memory_order_relaxed) &&
        !std::binary_search(glow_meshes.begin(),glow_meshes.end(),mesh);   // a glowing sign or panel (the neon scan)
    // D17BO: the static prop loop (0x80032288) draws each prop with its object
    // record in s2 (position at +4, mesh at +0x44): the floor lookup below
    // uses that exact position (checked against the view's origin there).
    f.static_prop=cpu->gpr[31]==0x80032288u && !viewmodel;   // D17BX
    if(cpu->gpr[31]==0x80032288u && !viewmodel && exact_origin_on()) {
        const uint32_t o=cpu->gpr[18];
        if(o>=0x80010000u && o<0x801fff00u && psx_mod_read_word(o+0x44)==mesh) {
            f.exact_origin=true;f.mesh=mesh;
            for(int k=0;k<3;++k) f.origin[k]=(int32_t)psx_mod_read_word(o+4+4*k);
        }
    }
    f.glow=tv || glow_copy;   // D53: the TV screen and the self-lit keypad give light; they take none
    // D17AH: native sky layers are composed in painter order, not world depth.
    // Retain perspective texture coordinates and all clipping/ordering rules.
    static PSX_RL_OBJ SkyRenderIdentity sky_identity;
    const uint32_t sky_ra=cpu->gpr[31];
    static const bool sky_painter=env_int("DNTTK_SKY_PAINTER",1,0,1)!=0;
    f.sky=sky_painter &&
        (sky_ra==0x80038c94u || sky_ra==0x80038cf0u ||
         sky_ra==0x80038da8u || sky_ra==0x80038e44u) &&
        sky_identity.valid(input_host_frame(),g_dirty_ram_code_gen,g_psx_ram);
    // D17CF: the fixed horizon ring (the mountains, y -83..0 at radius
    // 474-480). The routine draws the slow cloud band squashed to 0.625 of
    // its height, so the band's lowest row (y -52..-104, radius 451-474) lies
    // over the ring's top and a little nearer: by the faces' own sort depth
    // (the game gives the ring only one slot of lead) the band's additive
    // clouds were painted over the peaks, cloud squares on black rock. The
    // ring is the nearest sky layer: it takes sky_ring_lead more slots, so it
    // is painted after every cloud face and the bands show only between the
    // peaks. Still painter order behind the world, as every sky face.
    // Developer DNTTK_SKY_RING_LEAD=0 keeps the game's one slot.
    f.sky_ring=f.sky && sky_ra==0x80038cf0u;
    // Keep the accepted display geometry, pose, UVs and depth. Changing only
    // this mesh's projection restores its original apparent size and position
    // at every world FOV. The shared GTE and gameplay matrices are untouched;
    // attached weapons/items/flashes inherit the verified hand owner, while
    // native contact arms and body keep the projection read above. Each replay
    // draw reconstructs ownership, so no additional snapshot state is needed.
    if(limb.fixed_projection()) f.g.h=256;
    trace_begin(f,cpu);
    f.viewmodel=viewmodel;f.coverage=coverage;
    static const int kick_behind=ttk_env_switch("DNTTK_FP_KICK_BEHIND");   // A/B: 0 = the old depth order
    f.kick_leg=kick_behind && viewmodel && limb.owner==LimbOwner::Kick;
    f.duke_model=first_person_duke_drawing() || third_person_duke_drawing();
    f.duke_lit=duke_light_on() && (first_person_duke_drawing() || third_person_duke_drawing()) &&
        (viewmodel || limb.owner!=LimbOwner::Native);
    f.scene=!viewmodel && !f.sky && !limb.fixed_projection();
    // D56B: the power-up coins' own halo ring is left undrawn where their
    // glow is drawn (prop_light_skip_face; a Polymorph scene, extras on).
    const bool skip_faces=(prop_kind==prop_light_powerup || prop_kind==prop_light_window_ray) && unified_scene(f) && !actor && !body && prop_light_visuals && prop_light_visuals();
    // D57X: a window ray's whole wedge is left undrawn: its fitted shaft
    // (prop glows) is all that is drawn of it, so an empty list goes on.
    const bool skip_all=skip_faces && prop_kind==prop_light_window_ray && prop_light_skip_face(prop_kind,nullptr,0);
    // D17AO1: the borrowed sky's textures exist only in the second bank, so
    // every one of its polygons is host-drawn with the bank mark.
    f.borrowed=(f.sky && borrowed) || tv || costume;
    if(viewmodel && held_frame!=frame_first_cursor) {held_packets.clear();held_frame=frame_first_cursor;}
    f.verts.resize(count);
    // D17AC: the payphone shape at the verified static-prop loop.
    const bool phone=!actor && !viewmodel && cpu->gpr[31]==0x80032288 && phone_mesh(vertices,count);
    const bool desk=!actor && !viewmodel && !body && count==12 && model_backs_on() && backless_model(count,corner_sum(vertices,count));
    bool any=viewmodel || body;
    // D17BF8A: the mesh topology's signature (vertex positions here, the
    // list's headers and corner words below).
    uint64_t topo_vsig=topo_mix(0xcbf29ce484222325ull,count),topo_lsig=0;
    for(unsigned i=0;i<count;++i) {
        const uint32_t xy=psx_mod_read_word(vertices+8*i);
        const uint16_t vz=psx_mod_read_half(vertices+8*i+4);
        topo_vsig=topo_mix(topo_mix(topo_vsig,xy),vz);
        f.verts[i]=near_project(f.g,(int16_t)xy,(int16_t)(xy>>16),(int16_t)vz);
        any|=!f.verts[i].safe || f.verts[i].sz<std::max<uint32_t>(object_perspective_z,2048);
    }
    // D17BI: flat props take the decal allowance (prop_contact_shift).
    f.sheet_prop=false;
    f.flat_prop=f.scene && !actor && !body && flat_mesh(vertices,count,&f.sheet_prop);
    // D17BY: a prop's base faces (the bird cage's floor on its crate in
    // MINER 69ER) are decals on what it stands on, like a flat prop: both
    // props took the same allowance, the floor tied with the crate top and
    // the depth test picked by rounding as the view moved. The original
    // paints the cage after the crate. Developer DNTTK_PROP_BASE_CONTACT=0.
    static const bool base_contact=env_int("DNTTK_PROP_BASE_CONTACT",1,0,1)!=0;
    if(!(base_contact && f.scene && !actor && !body && !f.flat_prop && base_vertices(vertices,count,f.base))) f.base.clear();
    bool forced=(unified() && f.scene) || f.borrowed;
    // D23AR: a model only a few pixels across on screen (a far enemy, a
    // sleeping stand-in at the end of a tunnel, whose limbs are 1-2 pixels)
    // skips the coplanar ranking and the smoothed normals below: nothing of
    // either shows at that size (the GOLD AND GUNS top-level pictures are
    // identical to the color step) and they were 11% of a stand-in's cost.
    // Developer DNTTK_SMALL_MODEL_PX=<native pixels> (default 6, 0 off).
    bool small=false;
    {
        static const int small_px=env_int("DNTTK_SMALL_MODEL_PX",6,0,256);
        if(small_px && unified() && f.scene && !body && !viewmodel && !f.borrowed && !f.glow && !hat && !stand) {
            int x0=INT32_MAX,x1=INT32_MIN,y0=INT32_MAX,y1=INT32_MIN;bool ok=true;
            for(const auto& v:f.verts) {
                if(!v.safe) {ok=false;break;}
                const int x=(int16_t)v.sxy,y=(int16_t)(v.sxy>>16);
                x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
            }
            small=ok && std::max(x1-x0,y1-y0)<small_px;
            if(small) ++small_models;
        }
    }
    f.far=f.scene;for(const auto& v:f.verts) f.far&=v.sz>=far_z;
    trace_vertices(f);
    // As in world(): only a downgraded scene mesh leaves native packets.
    if(f.scene && !body && !forced) scene_depth_begin(f,!actor,phone,desk); else scene_depth_flush();
    if(!any && !forced) {trace_record(f,"native_mesh",0);if(!f.trace) return;}
    struct Taken {uint32_t record,type;};
    std::vector<Group> groups;std::vector<Taken> taken;
    // D17AM2: see world(); an unaffordable mesh keeps the earlier rules.
    for(;;) {
    groups.clear();taken.clear();
    uint32_t cursor=list;topo_lsig=topo_vsig;
    for(unsigned guard=0;;++guard) {
        if(guard>256) return;
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        topo_lsig=topo_mix(topo_lsig,header);
        const uint32_t type=header&0xffff,n=header>>16;
        if(type==0xff) break;
        const unsigned size=object_record_size(type);
        if(!size || !n || n>4096) return;
        Group group{type,size,{}};
        const unsigned corners=(type&8)?4:3;
        for(uint32_t k=0;k<n;++k,cursor+=size) {
            const uint32_t word=psx_mod_read_word(cursor);
            topo_lsig=topo_mix(topo_lsig,word);
            bool unsafe=false,all_near=true;int idx[4];
            for(unsigned j=0;j<corners;++j) {
                const unsigned i=(word>>(8*j))&0xff;if(i>=count) return;idx[j]=(int)i;
                unsafe|=!f.verts[i].safe || f.verts[i].sz<object_perspective_z;all_near&=f.verts[i].sz<f.g.h;
            }
            if(skip_faces && prop_light_skip_face(prop_kind,idx,corners)) continue;   // D56B
            // The original drops a polygon whose corners are all nearer than
            // H; in the eye view that made props see-through up close, so such
            // polygons are drawn here too. D52: not in a game-owned view
            // (security monitors, scripted cameras): their camera sits inside
            // its own housing model, whose faces the original drops; drawn
            // here they lay a dark slab across the picture. They stay with the
            // original routine, which drops them.
            if(all_near && game_view) {
                ++game_view_drops;
                if(tv || costume) continue;   // D53: the TV's textures are not in VRAM; dropped, as the original drops these
                trace_face(f,cursor,corners,"native_kept");group.kept.push_back(cursor);continue;
            }
            unsafe|=all_near || oversize(f,idx,corners) || viewmodel || body || forced;
            trace_face(f,cursor,corners,(any || forced) && unsafe?"host_candidate":"native_kept");
            if(unsafe) taken.push_back({cursor,type}); else group.kept.push_back(cursor);
        }
        if(!group.kept.empty()) groups.push_back(std::move(group));
    }
    if(forced && budget(f)<mesh_need(f,taken.size())) {
        if(!f.sky && !viewmodel) frame_after_missed+=(uint32_t)taken.size()*0x34;
        if(tv || costume) return;   // D53: never leave TV faces to the original routine (D18E: nor the costume's)
        forced=false;f.scene=false;++unified_downgrades;trace_record(f,"unified_downgrade",0);
        if(!body) scene_depth_begin(f,!actor,phone,desk);
        if(!any) return;
        continue;
    }
    break;
    }
    if(taken.empty() && !skip_all) return;
    if(budget(f)<mesh_need(f,taken.size())) {
        if(!f.sky && !viewmodel) frame_after_missed+=(uint32_t)taken.size()*0x34;
        ++mesh_fallbacks;++fallback_kind[f.sky?2:1];near_fallbacks+=!f.far;trace_record(f,"mesh_budget_fallback",0);return;}
    const uint32_t copy=guest_copy();
    if(!copy || 0x20+list_bytes(groups)>copy_size) {++copy_overflows;return;}
    // D23T: with every face drawn here the copy would have no polygons, but
    // the original would still project all its vertices (RTPT, 0x80010070-
    // 0x800101f4) for nothing. It gets only the last two triples (see
    // object_null_mode above): exact, proven by the D23T check
    // (redraw_t_check.inc, note 458), which runs both on one job.
    if(groups.empty() && object_null_mode>=3) {
        if(object_null_mode==4) object_null_poison(cpu,mesh);
        cpu->gpr[4]=0;++object_stats.skipped;
    } else if(groups.empty() && object_null_mode) {
        // The pass loads three vertices an iteration while its count stays
        // positive; the last two iterations start at triple first.
        const unsigned iterations=(count+2)/3,first=iterations>2?iterations-2:0;
        // The two iterations write the buffer's first two slots; the slots
        // after them get what the whole pass would write there (0x800100a8-
        // 0x800101ec): SXY, then SZ with bit 20 when SZ < H and, under
        // context flag 0x80, bits 16-19 for x < left, x > right, y < top,
        // y > bottom. The game reads stale slots: 0x80097b78 builds a
        // matrix at scratch 0x1f800040 without its pad half, which lands in
        // slot 3 and is copied on by 0x80010d60 (note 458).
        if(first) {
            const NearGte g=read_gte(cpu);
            const int32_t h=(int32_t)cpu->gte_ctrl[26];
            const uint32_t buffer=psx_mod_read_word(context+0x10),rect=psx_mod_read_word(context+0x50)&0x80;
            const uint32_t r0=psx_mod_read_word(context+0x18),r1=psx_mod_read_word(context+0x1c);
            const int32_t x0=(int16_t)r0,x1=(int32_t)r0>>16,y0=(int16_t)r1,y1=(int32_t)r1>>16;
            const bool same=g.h==f.g.h;
            for(unsigned i=6;i<3*iterations;++i) {
                NearProjected v;
                if(i<count && same) v=f.verts[i];
                else {const uint32_t xy=psx_mod_read_word(vertices+8*i);v=near_project(g,(int16_t)xy,(int16_t)(xy>>16),(int16_t)psx_mod_read_half(vertices+8*i+4));}
                uint32_t word=v.sz|((int32_t)v.sz<h ? 1u<<20 : 0u);
                if(rect) {
                    const int32_t x=(int16_t)v.sxy,y=(int32_t)v.sxy>>16;
                    word|=(x<x0?1u<<16:0u)|(x1<x?1u<<17:0u)|(y<y0?1u<<18:0u)|(y1<y?1u<<19:0u);
                }
                psx_mod_write_word(buffer+8*i,v.sxy);psx_mod_write_word(buffer+8*i+4,word);
            }
        }
        for(uint32_t i=0;i<0x18;i+=4) psx_mod_write_word(copy+i,psx_mod_read_word(mesh+i));
        psx_mod_write_byte(copy+6,(uint8_t)(count-3*first));
        psx_mod_write_word(copy+0x10,vertices+0x18*first);
        psx_mod_write_word(copy+0x14,copy+0x20);
        psx_mod_write_word(copy+0x20,0xff);
        cpu->gpr[4]=copy;++object_stats.skipped;
    } else {
        for(uint32_t i=0;i<0x18;i+=4) psx_mod_write_word(copy+i,psx_mod_read_word(mesh+i));
        psx_mod_write_word(copy+0x14,copy+0x20);
        write_list(copy+0x20,groups);
        cpu->gpr[4]=copy;
    }
    ++object_stats.taken;viewmodel_meshes+=viewmodel;
    // D23AK (developer DNTTK_REDRAW_ONLY_OBJECTS=1): a redraw-only live frame
    // is never shown (frame_replay.cpp; the redraw workers draw from the image
    // published before it). A world object keeps every decision above (the
    // faces left to the original, the copy or null mesh it is given) and emits
    // nothing: no packets, coplanar ranks, smooth normals, model shades or
    // glows, as host_visibility.inc does for the world's pieces. Duke's own
    // layers draw as before: the first-person draw records the barrel shots
    // aim from (weapon_aim.cpp), and their native draws advance pose counters.
    static const bool hidden_skip=[]{const char* e=std::getenv("DNTTK_REDRAW_ONLY_OBJECTS");return e && e[0]=='1';}();
    if(hidden_skip && !viewmodel && !body && limb.owner==LimbOwner::Native && !first_person_duke_drawing() && !third_person_duke_drawing() &&
       live_frame_redraw_only()) {++hidden_objects;return;}
    const uint32_t flags=psx_mod_read_word(context+0x50),palette=vertices+count*8;
    const uint32_t command_bits=psx_mod_read_word(context+0x48),tpage_bits=psx_mod_read_word(context+0x4c);
    std::vector<Poly> polys;polys.reserve(taken.size());
    // D17BA: both sides of an open static model's one-sided faces.
    const std::vector<uint32_t>* open_faces=open_models_on() && unified_scene(f) && !actor && !body && !viewmodel && !f.sky ?
        &open_model_faces_of(mesh,vertices,list,count) : nullptr;
    const LadderShade ladder=f.static_prop && !actor && !body ? ladder_shade(cpu,cpu->gpr[18],vertices,count) : LadderShade{};   // D41AF
    for(const auto& [record,type]:taken) {
        Poly p{};p.source=record;p.count=(type&8)?4:3;p.actor=actor;
        // D41K: a neon sign face takes no light; the rest of its prop does.
        p.glow=!glow_faces.empty() && std::binary_search(glow_faces.begin(),glow_faces.end(),record);
        const uint32_t word=psx_mod_read_word(record);
        for(unsigned j=0;j<p.count;++j) p.idx[j]=(word>>(8*j))&0xff;
        const bool textured=type==0x24 || type==0x2c || type==0x34 || type==0x3c;
        const bool gouraud=type==0x30 || type==0x38 || type==0x34 || type==0x3c;
        const uint32_t bits=psx_mod_read_word(record+(type==0x20 || type==0x28 || type==0x30 || type==0x38 ? 4 : 8))>>25;
        bool folded=false;
        // D36O: the held weapon's folded quads too (Modernized). Lab only:
        // DNTTK_VIEWMODEL_CULL=both draws its faces two-sided, =mark paints
        // the faces it still culls magenta (a hole where the color shows);
        // DNTTK_VIEWMODEL_CULL_LOG=1 prints the culled faces on change.
        static const int vm_cull=[]{const char* e=std::getenv("DNTTK_VIEWMODEL_CULL");return !e?0:!std::strcmp(e,"both")?2:!std::strcmp(e,"mark")?3:0;}();
        bool mark=false;
        if(viewmodel && !(bits&1) && !front_facing(f,p,flags,false)) {
            Poly half=p;half.idx[0]=p.idx[1];half.idx[1]=p.idx[3];half.idx[2]=p.idx[2];
            const bool half_front=p.count==4 && front_facing(f,half,flags,false);
            if(vm_cull_log_on()) vm_cull_note(mesh,record-list,type,half_front);
            if(half_front && viewmodel_folded_live()) {folded=true;++viewmodel_folded;trace_record(f,"folded_half",record);}
            else if(vm_cull==2) p.two_sided=true;
            else if(vm_cull==3) {p.two_sided=true;mark=true;}
        }
        if(!(bits&1) && !p.two_sided && !folded && !front_facing(f,p,flags,false)) {
            Poly half=p;half.idx[0]=p.idx[1];half.idx[1]=p.idx[3];half.idx[2]=p.idx[2];
            if(p.count==4 && folded_quads_on() && unified_scene(f) && !actor && !body && !viewmodel && !f.sky &&
               front_facing(f,half,flags,false)) {folded=true;++folded_quads;trace_record(f,"folded_half",record);}
            else if(!open_faces || !std::binary_search(open_faces->begin(),open_faces->end(),record)) {++object_stats.culled;trace_record(f,"backface",record);continue;}
            else {++open_model_drawn;trace_record(f,"open_back",record);p.two_sided=true;}
        }
        p.two_sided|=(bits&1)!=0;
        p.textured=textured;p.bias=((bits&8)?1:0)-((bits&4)?1:0);
        if(f.sky_ring) {
            static const int sky_ring_lead=env_int("DNTTK_SKY_RING_LEAD",4,0,16);
            p.bias-=sky_ring_lead;
        }
        p.command=(textured?0x34000000u:0x30000000u)|((bits&0x10)<<21)|command_bits;
        if(!f.base.empty()) {p.base=true;for(unsigned j=0;j<p.count;++j) p.base=p.base && f.base[p.idx[j]];}
        if(desk && desk_contact_on()) {p.desk_contact=true;p.bias-=desk_slot_lead;}
        p.phone_back=phone && type==0x2c && word==0x06020400u &&
            !(p.command&0x02000000u);
        // D17AH diagnostic: keep each sky face's native AVSZ ordering key.
        static const bool sky_source_order=env_int("DNTTK_SKY_SOURCE_ORDER",0,0,1)!=0;
        if(f.sky && sky_source_order) p.native_order=true;
        if(unified_scene(f)) p.native_order=true;
        if(p.native_order) {
            uint32_t sum=0;for(unsigned j=0;j<p.count;++j) sum+=f.verts[p.idx[j]].sz;
            const int32_t zsf=(int32_t)(p.count==4?f.zsf4:f.zsf3);
            const int32_t otz=clamp(((int64_t)zsf*sum)>>12,0,0xffff);
            p.native_slot=otz>=(int32_t)f.far_limit?-1:clamp((otz>>3)+p.bias,0,0x7ff);
        }
        if(textured) {
            uint32_t t1=psx_mod_read_word(record+4),t2=psx_mod_read_word(record+8),t3=psx_mod_read_word(record+12);
            if((bits&0x20) && !animate(t1,t2,t3,true)) continue;
            t2|=tpage_bits;
            p.clut=t1>>16;p.tpage=t2>>16;
            p.uv[0]=t1&0xffff;p.uv[1]=t2&0xffff;p.uv[2]=t3&0xffff;p.uv[3]=t3>>16;
            // D17CF: FAMILY JEWELS' ridge, its edge ramp in the sky's hue.
            if(f.sky_ring) if(const uint16_t c=sky_ridge_bank_clut(p.clut,p.tpage)) {p.clut=c;p.clut_bank=true;}
            // Page position and color depth only: the context adds its
            // blend bits (0x60) to the model's page.
            if(keycard_on && p.clut==keycard.clut && (p.tpage&0x19f)==(keycard.page&0x19f)) {
                bool inside=true;
                for(unsigned j=0;j<p.count;++j) {
                    const unsigned u=p.uv[j]&0xff,v=(p.uv[j]>>8)&0xff;
                    inside&=u>=keycard.rect[0] && u<=keycard.rect[2] && v>=keycard.rect[1] && v<=keycard.rect[3];
                }
                if(inside) {p.clut=keycard.bank_clut;p.clut_bank=true;}
            }
            // D36P: the pad's disc (flat textured triangles, face flag 2, 4-bit).
            if(pad_palette>=0 && type==0x24 && (bits&2) && !((p.tpage>>7)&3)) {
                p.clut=teleport_pad_bank_clut(pad_palette);p.clut_bank=true;
                if(pad_turn!=0) {
                    // Turn the corners' texels about the fan's center (the
                    // corner every disc face shares: its first-listed vertex
                    // is the center, index 40 in the retail model).
                    const double cu=p.uv[0]&0xff,cv=p.uv[0]>>8,cs=std::cos(pad_turn),sn=std::sin(pad_turn);
                    for(unsigned j=1;j<3;++j) {
                        const double du=(p.uv[j]&0xff)-cu,dv=(p.uv[j]>>8)-cv;
                        const int nu=(int)std::lround(cu+du*cs-dv*sn),nv=(int)std::lround(cv+du*sn+dv*cs);
                        p.uv[j]=(uint32_t)(std::clamp(nu,0,255)|std::clamp(nv,0,255)<<8);
                    }
                }
            }
            // D36P: the pad's metal frame (textured quads, not flag 2, 4-bit):
            // our frame palettes, the first-listed palette A, the other B.
            else if(frame_style && pad_palette>=0 && pad_palette<teleport_pad_frames && type==0x2c && !(bits&2) && !((p.tpage>>7)&3)) {
                if(!pad_clut_a) pad_clut_a=p.clut;
                p.clut=teleport_pad_frame_bank_clut(pad_palette,p.clut==pad_clut_a?0:1);p.clut_bank=true;
            }
            if(jewel_on && !p.clut_bank && !((p.tpage>>7)&3)) {
                const int c=jewel.holder?jewel.vertex_colour[p.idx[0]&255]:jewel.colour;
                if(c>=0 && c<3)
                    for(unsigned k=0;k<4;++k) if(p.clut==jewel.clut[k]) {p.clut=jewel.bank_clut[c][k];p.clut_bank=true;break;}
            }
        }
        const uint32_t color_bytes=type==0x34 || type==0x3c ? 16 : 8;
        for(unsigned j=0;j<p.count;++j) {
            uint32_t c;
            if(gouraud) c=psx_mod_read_word(palette+4*psx_mod_read_byte(record+color_bytes+j));
            else if(textured) c=psx_mod_read_word(context+((bits&2)?0x5c:0x54));
            else c=psx_mod_read_word(palette+4*psx_mod_read_byte(record+4));
            if(prop_tone!=1.0f) {
                uint32_t t=0;
                for(int k=0;k<3;++k) t|=(uint32_t)std::lround(((c>>(8*k))&0xff)*prop_tone)<<(8*k);
                c=t;
            }
            if(ladder.on && textured && !gouraud && !(bits&2)) {   // D41AF
                const double below=ladder.y+(int16_t)psx_mod_read_half(vertices+8*p.idx[j]+2)-ladder.top;
                const double more=(duke_shade::ladder_light(ladder.foot,ladder.head,below)-ladder.foot)*ladder.fog;
                uint32_t t=0;
                for(int k=0;k<3;++k) t|=(uint32_t)std::clamp(std::lround(((c>>(8*k))&0xff)+more),0L,255L)<<(8*k);
                c=t;
            }
            // D36P: the pad's metal frame (its faces lit by the object's
            // color, not the disc's flag-2 constant) pulses with the disc.
            float vg=pad_frame;
            if(leak_style && !(bits&2)) vg=1.0f+1.2f*pad_beat*pad_vs[p.idx[j]&63];
            if(vg!=1.0f && !(bits&2)) {
                uint32_t t=0;
                for(int k=0;k<3;++k) t|=(uint32_t)std::min(255L,std::lround(((c>>(8*k))&0xff)*vg))<<(8*k);
                c=t;
            }
            p.colors[j]=c&0xffffff;
        }
        // The color carries q = the record's offset in its face list / 4
        // (lab): red 196+8*(q&7), green 4+8*((q>>3)&7), blue 196+8*(q>>6),
        // each in the middle of a 5-bit step so dithering keeps the level.
        if(mark) {
            const uint32_t q=((record-list)/4)&511,c=((196+8*(q>>6))<<16)|((4+8*((q>>3)&7))<<8)|(196+8*(q&7));
            p.lab_mark=true;p.textured=false;p.command=0x30000000u;for(unsigned j=0;j<p.count;++j) p.colors[j]=c;
        }
        if(folded) {
            static const int half[3]={1,3,2};Poly t=p;t.count=3;
            for(int j=0;j<3;++j) {t.idx[j]=p.idx[half[j]];t.colors[j]=p.colors[half[j]];t.uv[j]=p.uv[half[j]];}
            p=t;
        }
        polys.push_back(p);
    }
    // D53: the TV's glow ring is translucent, drawn by painter order only;
    // one big bezel face would sort over its far strips. The ring takes the
    // slot just nearer than the TV's nearest opaque face.
    if(tv) {
        int nearest=0x7ff+1;
        for(const auto& p:polys) if(!(p.command&0x02000000u) && p.native_order && p.native_slot>=0) nearest=std::min(nearest,p.native_slot);
        if(nearest<=0x7ff) for(auto& p:polys) if(p.command&0x02000000u) {p.native_order=true;p.native_slot=std::max(0,nearest-1);}
    }
    // D56B: a power-up coin's glow, the same way (prop_glows): one slot
    // nearer than the coin's nearest face. D36P: and a teleporter pad's
    // light ring, which lies on the pad.
    f.glow_slot=-1;
    if(skip_faces || prop_kind==prop_light_teleporter) {
        int nearest=0x7ff+1;
        for(const auto& p:polys) if(p.native_order && p.native_slot>=0) nearest=std::min(nearest,p.native_slot);
        if(nearest<=0x7ff) f.glow_slot=std::max(0,nearest-1);
    }
    const bool want_smooth=light_frame && light_smooth && !small && !f.sky && !f.biomask && (unified_scene(f) || f.duke_lit);
    MeshTopology* topo=(!viewmodel && !small) || want_smooth ? mesh_topology(list,vertices,count,topo_lsig) : nullptr;
    if(!viewmodel && !small) rank_coplanar_object(f,polys,topo,vertices);
    if(want_smooth) smooth_model_normals(f,polys,list,count,flags,topo);
    for(const auto& p:polys) draw(f,p);
    // D41S: moving objects only (not the static-prop loop), not the sky, a
    // TV, the first-person layer or Duke's own body in first person.
    if(light_frame && unified_scene(f) && !viewmodel && !tv && !f.sky && cpu->gpr[31]!=0x80032288u &&
       !(body && !third_person_camera_live()) && (++shade_seen,model_shades_on())) {
        if(!model_shades_round()) model_shade(f,polys);
        else if(cpu->gpr[31]==0x80033778u || cpu->gpr[31]==0x80034448u) model_round(f,polys,cpu->gpr[19]);
    }
    // D41L: a woodburner's embers and a chandelier's flames (prop_lights.cpp).
    if(prop_light_kind && prop_light_glows && unified_scene(f) && !actor && !viewmodel && !body)
        if(const int kind=prop_light_kind(mesh)) {
            // D57L: a lamp whose halo follows its own room: the prop record
            // being drawn, found in the draw's registers (its model +0x44).
            prop_glow_object=0;
            if(kind==prop_light_table_lamp || prop_light_hanging(kind) || kind==prop_light_teleporter || kind==prop_light_window_ray || kind==prop_light_drill_anchor) {   // D57X: its own glass; D45: the pit's beams and wall lamps
                // D36P: a teleporter pad is a level object (not a kind 1 prop).
                const bool pad=kind==prop_light_teleporter;
                for(int r:{16,17,18,19,20,21,22,23,4,5,6,7}) {
                    const uint32_t o=cpu->gpr[r];
                    if(o>=0x80010000u && o<=0x801fff00u && !(o&3) && psx_mod_read_word(o+0x44)==mesh && (pad || psx_mod_read_byte(o+0x14)==1)) {prop_glow_object=o;break;}
                }
                if(static const bool tr=std::getenv("DNTTK_PROP_LIGHT_TRACE")!=nullptr;tr) {
                    static unsigned hit,miss;++(prop_glow_object?hit:miss);
                    if((hit+miss)%600==1) std::fprintf(stderr,"[TTK prop light] lamp halo object: %u found, %u not\n",hit,miss);
                }
            }
            prop_glows(f,mesh,kind);
            prop_glow_object=0;
        }
}
#include "water_clip.inc"
#include "model_depth.inc"

// Occluder fade. The prop loop (0x80031fa0..0x80032078) makes a prop
// semi-transparent and dims it by distance when it is nearer than the fade
// distance (camera+0xa0) and its screen rectangle overlaps Duke's
// (camera+0xa8), tested by 0x8002ee50(a0 Duke's rect, a1 prop rect; halves
// x,y,w,h). That keeps Duke visible in third person, but in the eye view
// Duke's rectangle covers most of the screen, so a door walked up to turns
// nearly invisible. In the eye view the test is given an empty rectangle far
// off screen (only this call's argument changes). DNTTK_FP_OCCLUDER_FADE=1
// keeps the original fade (a future menu toggle, D19).
// D10J: in the third-person orbit view the fade stays for a prop that hides
// Duke (prop_box.h: a line from the lens to his body crosses its box) and is
// taken from every other one: a hatch under his feet or a door beside him
// overlaps his rectangle too and showed the rooms behind it. Decided from the
// drawing camera (s6) alone, so redraws decide as the live frame does.
// Developer DNTTK_OCCLUDER_FADE=1 keeps the original test.
bool keep_fade() {static const bool v=env_int("DNTTK_FP_OCCLUDER_FADE",0,0,1)==1;return v;}
bool keep_orbit_fade() {static const bool v=env_int("DNTTK_OCCLUDER_FADE",0,0,1)==1;return v;}
bool occluder_hides_duke(CPUState* cpu) {
    const uint32_t object=cpu->gpr[18],view=cpu->gpr[22];
    if(object<0x80010000u || object>0x801fff00u || (object&3) || view<0x80010000u || view>0x801fff00u || (view&3)) return true;
    const uint32_t duke=psx_mod_read_word(view+0xa4);
    if(duke<0x80010000u || duke>0x801fff00u || (duke&3)) return true;
    PropBox box;
    if(!prop_box(object,box)) return true;
    double lens[3],body[3];
    for(int k=0;k<3;++k) {lens[k]=(int32_t)psx_mod_read_word(view+0x14+4*k);body[k]=(int32_t)psx_mod_read_word(duke+4+4*k);}
    return occluder_hides_body(box,lens,body);
}
void occluder_test(CPUState* cpu,bool eye) {
    ++fade_tests;
    if(cpu->gpr[31]!=0x80032010 || (eye ? keep_fade() : keep_orbit_fade() || occluder_hides_duke(cpu))) return;
    if(!empty_rect) {
        empty_rect=psx_mod_alloc_guest_memory(16,16);
        if(!empty_rect) return;
        psx_mod_write_word(empty_rect,0x8300u<<16|0x8300u); // x=y=-32000
        psx_mod_write_word(empty_rect+4,0);                   // w=h=0
    }
    cpu->gpr[4]=empty_rect;++fades_skipped;
}
// D17N: whole world polygons when textures are perspective-correct.
// The world renderer projects every vertex into the buffer at ctx+0x10 (8-byte
// records: SXY, then SZ | flags) before its polygon loop. Bit 21 marks SZ under
// 0x2000. The per-polygon fetch helpers (0x800114ec triangles, ra 0x80011894;
// 0x8001160c quads, ra 0x80011ab4) AND the corners' flags; when bit 21 stays
// set the polygon goes to the screen-space subdivision (0x80012960 triangles,
// 0x8001205c quads: the whole polygon underneath, then 2x2 or 4x4 pieces).
// Its midpoints are integer averages of the corners' screen positions, with
// UVs averaged after dropping their low bits, and carry no projection data, so
// every piece falls back to affine mapping: border lines bend along the piece
// diagonals and the integer midpoints jitter as the eye moves. With Corrected
// textures the GPU already maps the whole polygon with correct perspective, so
// a polygon whose corners all have exact projections, and which fits the GPU
// primitive limit, is drawn whole: bit 21 is cleared on one corner for that
// polygon only and restored before the next one. DNTTK_WORLD_SUBDIVISION=1
// (developer) keeps the original subdivision for comparisons.
constexpr uint32_t near_flag=1u<<21;
PSX_RL uint32_t subdivision_restore_addr,subdivision_restore_value;
PSX_RL_COPY(subdivision_restore_addr) PSX_RL_COPY(subdivision_restore_value)
PSX_RL uint64_t subdivision_whole,subdivision_kept;
PSX_RL_COPY(subdivision_whole) PSX_RL_COPY(subdivision_kept)
bool subdivision_bypass() {
    static const bool v=env_int("DNTTK_WORLD_SUBDIVISION",0,0,1)==0;
    return v && pgxp_mesh_textures();
}
void subdivision_restore() {
    if(subdivision_restore_addr) psx_mod_write_word(subdivision_restore_addr,subdivision_restore_value);
    subdivision_restore_addr=0;
}
void world_polygon_fetch(CPUState* cpu,uint32_t address) {
    subdivision_restore();
    const bool quad=address==0x8001160c;
    if(cpu->gpr[31]!=(quad?0x80011ab4u:0x80011894u) || cpu->gpr[6]!=context || !identity()) return;
    const uint32_t word=psx_mod_read_word(cpu->gpr[16]),base=cpu->gpr[14];
    const unsigned corners=quad?4:3;
    uint32_t records[4];int32_t lo_x=INT32_MAX,hi_x=INT32_MIN,lo_y=INT32_MAX,hi_y=INT32_MIN;
    for(unsigned i=0;i<corners;++i) {
        records[i]=base+8*((word>>(8*i))&0xff);
        if(!(psx_mod_read_word(records[i]+4)&near_flag)) return;
    }
    for(unsigned i=0;i<corners;++i) {
        const uint32_t sxy=psx_mod_read_word(records[i]);int32_t x,y;uint16_t z;
        if(!pgxp_mesh_vertex(records[i],sxy,&x,&y,&z)) {++subdivision_kept;return;}
        const int32_t sx=(int16_t)sxy,sy=(int16_t)(sxy>>16);
        lo_x=std::min(lo_x,sx);hi_x=std::max(hi_x,sx);lo_y=std::min(lo_y,sy);hi_y=std::max(hi_y,sy);
    }
    if(hi_x-lo_x>1000 || hi_y-lo_y>500) {++subdivision_kept;return;}
    subdivision_restore_addr=records[0]+4;
    subdivision_restore_value=psx_mod_read_word(subdivision_restore_addr);
    psx_mod_write_word(subdivision_restore_addr,subdivision_restore_value&~near_flag);
    ++subdivision_whole;
}
void near_hook_body(CPUState* cpu,uint32_t address) {
    region_after_load();
    // D17AT: a small model's temporary changes to game data (face flags,
    // room bit) end with it. Any other hook ends the model, before anything
    // else runs, so no frame boundary (where redraw workers copy the
    // machine) ever sees them; near_clip_flip() is the backstop.
    if(address!=0x8002d848u && address!=0x8002bd48u && address!=0x800a2690u) model_end();
    // The drawing chain closes after the last mesh: give it its depth.
    if(address==0x8001fba0u) {scene_depth_flush();return;}
    if(address==0x8002bc18u) {water_clip(cpu);return;}
    if(address==0x800b4d2cu) {water_near_flags(cpu);return;}
    if(address==0x8002d848u) {model_begin(cpu);return;}
    if(address==0x800a2690u) {object_room_lift(cpu);return;}
    if(address==0x8002bd48u) {model_link(cpu);return;}
    if(address==0x800114ec || address==0x8001160c) {
        if(subdivision_bypass()) world_polygon_fetch(cpu,address);
        return;
    }
    // D17AR2: while the host world pass owns the frame, the room walk's own
    // calls (ra 0x80062db8) draw only the pieces it left to the game.
    if(address==0x80011020 && host_walk_filter && cpu->gpr[31]==0x80062db8u &&
       !std::binary_search(host_walk_kept.begin(),host_walk_kept.end(),cpu->gpr[4])) {
        cpu->gpr[4]=0;++host_walk_nulled;return;
    }
    // A new mesh rewrites the vertex buffer; a pending restore is stale.
    if(address==0x80011020) subdivision_restore_addr=0;
    if(g_pgxp_mesh_active && (address==0x80010000 || address==0x80011020)) {
        // Packet buffers may still be queued when the next mesh frame starts.
        // Writes invalidate individual shadows; only state loads/new worker RAM
        // images invalidate the whole timeline.
        pgxp_mesh_register_boundary();
    }
    const bool eye=first_person_view_live();
    const bool third=third_person_camera_live();
    const bool orbit=address==0x8002ee50 && third_person_orbit_live();   // D10J
    const bool clip_live=eye || third || orbit || one_player_near_clip_live();
    const bool object_filter=address==0x80010000 && input_modernized();
    if(!clip_live && !object_filter) return;
    if(address==0x80026164) {
        // Start accounting at scene composition, before any world/prop draw.
        // An empty OT at the first mesh is not a frame boundary: earlier
        // non-mesh primitives can already have populated it, indefinitely
        // retaining a stale (or initially zero) budget cursor in some views.
        // Redraw workers enter this same boundary with their restored RAM.
        if(cpu->gpr[31]==0x800268f4 && identity()) {
            host_walk_filter=false;host_frame=false;
            object_room_word=0; // the camera render clears the bitset
            model_flags_restore();
            scene_pending.live=false;
            region_after_load();
            frame_first_cursor=psx_mod_read_word(context);
            host_frame_reset();
            held_packets.clear();
            ++image_serial;   // D41S
        }
        return;
    }
    if(address==0x8002ee50) {if((eye || orbit) && identity()) occluder_test(cpu,eye); return;}
    {
        const uint32_t cursor=psx_mod_read_word(context),start=psx_mod_read_word(context+4),end=psx_mod_read_word(context+8);
        bool empty=true;
        for(uint32_t i=0;i<0x100 && empty;i+=4) empty=!psx_mod_read_word(bitmap+i);
        // An empty guest OT can coexist with queued first-person packets.
        // Rotating here overwrites their arena before the later flush links them.
        if(empty && held_packets.empty()) {region_after_load();frame_first_cursor=cursor;host_frame_reset();++cursor_restarts;}
        if(end>start && cursor>=start && cursor<end && frame_first_cursor>=start && frame_first_cursor<end) {
            arena_size=end-start;
            const uint32_t used=cursor>=frame_first_cursor?cursor-frame_first_cursor:arena_size-(frame_first_cursor-cursor);
            frame_used_peak=std::max(frame_used_peak,used);
        }
    }
    if(!enabled() && !object_filter) return;
    const uint32_t mesh=cpu->gpr[4];
    if(!mesh || cpu->gpr[5]!=ordering || cpu->gpr[6]!=context || cpu->gpr[7]!=bitmap) return;
    if((mesh<0x80010000 || mesh>0x801f0000 || (mesh&3)) && !sky_borrow_owns(mesh) && !security_tv_owns(mesh) && !roof_cap_owns(mesh) && !rpg_deploy_owns(mesh) && !costume_owns(mesh)) return;   // D17AO1, D53 copies, D17BP roof caps, D18E costumes in mod memory
    if(!identity()) {++refused;return;}
    if(object_filter) {third_person_mesh_begin(cpu);first_person_mesh_begin(cpu);filter_missing_animation(cpu);cowboy_hat_mesh_begin(cpu);}
    if(!clip_live || !enabled()) return;
    if(address==0x80011020 && (renderers()&1)) world(cpu);
    else if(address==0x80010000 && (renderers()&2)) {
        // D53: a security monitor is drawn as the Duke 3D-style TV, only
        // through the host path here (unified scene geometry). If the host
        // path leaves the mesh to the original routine (budget, no frame),
        // the TTK monitor is restored for it.
        const uint32_t tv=security_tv_swap && unified() ? security_tv_swap(mesh) : 0;
        if(tv) cpu->gpr[4]=tv;
        // D57B rev 2: a DeLorean stand reaches the floor (prop_lights.cpp), host path only.
        const uint32_t stand=!tv && prop_mesh_swap && unified() ? prop_mesh_swap(mesh) : 0;
        if(stand) cpu->gpr[4]=stand;
        object(cpu);
        if(tv && security_tv_owns(tv) && cpu->gpr[4]==tv) {cpu->gpr[4]=mesh;++security_tv_fallbacks;}
        if(stand && cpu->gpr[4]==stand) cpu->gpr[4]=mesh;   // left to the original: the model as it is
    }
}
void hook(CPUState* cpu,uint32_t address) {
    // DNTTK_NEAR_MEASURE=1 times the current renderer the same way.
    static const bool timed=env_int("DNTTK_NEAR_MEASURE",0,0,1)==1;
    if(timed && !frame_trace_on()) {
        const auto t0=std::chrono::steady_clock::now();near_hook_body(cpu,address);
        frame_hook_us+=(uint64_t)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t0).count();
        return;
    }
    if(!frame_trace_on()) {near_hook_body(cpu,address);return;}
    const auto t0=std::chrono::steady_clock::now();near_hook_body(cpu,address);
    frame_trace_account(address|0x1u,(long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t0).count());
}
}

void near_clip_host_world_unlit(uint32_t mesh) {
    const unsigned count=psx_mod_read_half(mesh+0x14);
    if(count && count<=1024 && mesh>=0x80010000u && mesh+0x1c+8*((count+2)/3*3)<=0x80200000u) clear_color_index(mesh,count);
}
uint32_t near_clip_object_animation() {return last_object_animation;}
uint32_t near_clip_packet_cursor() {return frame_host_bytes;}
void near_clip_set_packet_cursor(uint32_t bytes) {frame_host_bytes=bytes;}
void near_clip_packet_words(uint32_t from,uint32_t to,std::vector<uint32_t>& out) {
    out.clear();
    for(uint32_t o=from&~3u;o<to;o+=4) out.push_back(psx_mod_read_word(region_address(o)));
}
int near_clip_object_null(int mode) {const int old=object_null_mode;if(mode>=0) object_null_mode=mode;return old;}
uint64_t near_clip_object_null_count() {return object_stats.skipped;}
void near_clip_set_vram(std::shared_ptr<const std::vector<uint16_t>> vram,uint32_t level) {
    if(std::getenv("DNTTK_STAIN_TRACE")) std::fprintf(stderr,"[TTK stain] VRAM snapshot for level %u (%zu words)\n",level,vram?vram->size():0);
    model_vram=std::move(vram);model_vram_level=level;
}
bool near_clip_has_vram(uint32_t level) {return model_vram && model_vram_level==level;}
std::shared_ptr<const std::vector<uint16_t>> near_clip_vram(uint32_t level) {return model_vram && model_vram_level==level ? model_vram : nullptr;}
void near_clip_set_glow_faces(std::vector<uint32_t> faces) {
    std::sort(faces.begin(),faces.end());faces.erase(std::unique(faces.begin(),faces.end()),faces.end());glow_faces.swap(faces);
}
void near_clip_set_glow_meshes(std::vector<uint32_t> meshes) {
    std::sort(meshes.begin(),meshes.end());meshes.erase(std::unique(meshes.begin(),meshes.end()),meshes.end());glow_meshes.swap(meshes);
}
bool near_clip_host_world_live() {
    const bool clip_live=first_person_view_live() || third_person_camera_live() || one_player_near_clip_live();
    return clip_live && (renderers()&1) && unified() && identity();
}
bool near_clip_host_world_piece(CPUState* cpu) {
    const uint32_t mesh=cpu->gpr[4];
    host_piece=true;hook(cpu,0x80011020);host_piece=false;
    const bool drawn=mesh && cpu->gpr[4]==0;
    ++(drawn?host_world_pieces:host_world_left);
    return drawn;
}
void near_clip_host_walk(bool filter,const std::vector<uint32_t>& kept) {
    if(filter) host_frame=true;
    host_walk_filter=filter;host_walk_kept=kept;std::sort(host_walk_kept.begin(),host_walk_kept.end());
}
void near_clip_host_counters(uint64_t out[5]) {out[0]=host_world_pieces;out[1]=host_world_left;out[2]=host_walk_nulled;out[3]=host_left_far;out[4]=host_left_near;}
void near_clip_counters(uint64_t out[8]) {
    out[0]=world_stats.taken;out[1]=world_stats.triangles;out[2]=object_stats.taken;out[3]=object_stats.triangles;
    out[4]=mesh_fallbacks;out[5]=world_stats.budget_hits+object_stats.budget_hits;out[6]=copy_overflows;out[7]=refused;
}
void near_clip_water_counters(uint64_t out[4]) {
    out[0]=water_seen;out[1]=water_taken;out[2]=water_guard_reject;out[3]=water_grid_reject;
}
void near_clip_prepare() {
    (void)guest_copy();(void)host_arena();
    if(!mask_arena)mask_arena=psx_mod_alloc_gpu_dma_memory(mask_frame_bytes*mask_blocks,16);
    if(!empty_rect) {
        empty_rect=psx_mod_alloc_guest_memory(16,16);
        if(empty_rect) {
            psx_mod_write_word(empty_rect,0x8300u<<16|0x8300u);
            psx_mod_write_word(empty_rect+4,0);
        }
    }
}
void near_clip_flip() {region_chosen=false;model_end();light_frame=false;if(light_probe_on()) light_probe_frame();}
void near_clip_light_probe_lights(const void* lights,int n,float amb) {
    const PSXModLight* l=(const PSXModLight*)lights;
    if(!light_probe_on()) return;
    std::lock_guard<std::mutex> g(light_probe_lock);
    light_probe_n=std::min(n,(int)PSX_MOD_MAX_LIGHTS);light_probe_amb=amb;
    for(int i=0;i<light_probe_n;++i) light_probe_l[i]=l[i];
}
void near_clip_glow_sources(const float* g,int n) {
    glow_src.clear();
    for(int i=0;g && i<n;++i) {std::array<float,8> a;for(int k=0;k<8;++k) a[k]=g[8*i+k];glow_src.push_back(a);}
}
std::vector<std::array<float,3>> near_clip_shadow_probe_take() {
    std::lock_guard<std::mutex> g(shadow_probe_lock);std::vector<std::array<float,3>> r;r.swap(shadow_probe_samples);return r;
}
void near_clip_light_frame(bool valid,const double m[9],bool smooth,const double* eye) {
    light_frame=false;light_smooth=smooth;
    light_eye_valid=eye!=nullptr;
    if(eye) for(int k=0;k<3;++k) light_eye[k]=eye[k];
    if(!valid) return;
    for(int k=0;k<9;++k) light_m[k]=m[k];   // D41S
    const double a=m[0],b=m[1],c=m[2],d=m[3],e=m[4],f=m[5],g=m[6],h=m[7],i=m[8];
    const double det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    if(std::fabs(det)<1) return;
    const double k=4096.0/det;
    light_inv[0]=(e*i-f*h)*k;light_inv[1]=(c*h-b*i)*k;light_inv[2]=(b*f-c*e)*k;
    light_inv[3]=(f*g-d*i)*k;light_inv[4]=(a*i-c*g)*k;light_inv[5]=(c*d-a*f)*k;
    light_inv[6]=(d*h-e*g)*k;light_inv[7]=(b*g-a*h)*k;light_inv[8]=(a*e-b*d)*k;
    light_frame=true;
}
// D17BT1: the frame's camera for the collision view, whatever the lighting.
void near_clip_view_camera(bool valid,const double m[9],const double eye[3]) {
    cv_cam_valid=valid && m && eye;
    if(!cv_cam_valid) return;
    for(int k=0;k<9;++k) cv_m[k]=m[k];
    for(int k=0;k<3;++k) cv_eye[k]=eye[k];
}
bool near_clip_collision_console(const char* line,void (*say)(const char*)) {
    if(std::strcmp(line,"collision") && std::strncmp(line,"collision ",10)) return false;
    if(!input_modernized()) {say("Collision view: Modernized profile only");return true;}
    const char* a=line[9]?line+10:"";
    const int cur=collision_view_mode();
    int m=cur;
    if(!*a) m=cur?0:3;
    else if(!std::strcmp(a,"on") || !std::strcmp(a,"all")) m=3;
    else if(!std::strcmp(a,"off")) m=0;
    else if(!std::strcmp(a,"walls")) m=1;
    else if(!std::strcmp(a,"floors")) m=2;
    else {say("Usage: collision [on|off|walls|floors|all]");return true;}
    ttk_live_env_set("DNTTK_COLLISION_VIEW",m==0?"off":m==1?"walls":m==2?"floors":"all");
    say(m==0?"Collision view off":m==1?"Collision view: walls (red: Duke is stopped; orange: too low to pass)":
        m==2?"Collision view: floors (outline by height; crosses: trigger magenta, moving cyan, 0x10 orange, 0x20 white)":
             "Collision view on: walls and floors (developer, this session; collision off)");
    if(m && !unified()) say("Collision view draws with the Polymorph renderer only");
    return true;
}
void near_clip_viewmodel_counts(uint64_t out[4]) {out[0]=viewmodel_packets;out[1]=viewmodel_discards;out[2]=cursor_restarts;out[3]=held_packets.size();}
NearClipFrameState near_clip_frame_state() {return {frame_first_cursor,frame_host_bytes,held_frame,host_region,region_chosen};}
void near_clip_load_frame_state(const NearClipFrameState& s) {
    frame_first_cursor=s.first_cursor;frame_host_bytes=s.host_bytes;held_frame=s.held_frame;host_region=s.host_region%host_regions;
    region_chosen=s.region_chosen;held_packets.clear();
}

void near_clip_viewmodel_flush() {
    vm_cull_flush();
    region_after_load();
    if(held_packets.empty()) return;
    // Packets from an earlier frame may already be overwritten in the ring.
    bool empty=true;
    for(uint32_t i=0;i<0x100 && empty;i+=4) empty=!psx_mod_read_word(bitmap+i);
    if(empty || held_frame!=frame_first_cursor) {++viewmodel_discards;held_packets.clear();return;}
    // Farthest first, appended after the slot's current tail: the slot is
    // drawn head to tail, so the weapon follows anything else near the eye
    // (Duke's chest when looking down). The frame's OT link-up still patches
    // the tail's link, now the weapon's last packet.
    // D08A53: the kick leg first (behind), then farthest first.
    std::stable_sort(held_packets.begin(),held_packets.end(),[](const HeldPacket& a,const HeldPacket& b){return a.rank!=b.rank ? a.rank<b.rank : a.z>b.z;});
    for(size_t i=0;i+1<held_packets.size();++i)
        psx_mod_write_word(held_packets[i].prim,held_packets[i].tag|(held_packets[i+1].prim&0xffffff));
    const HeldPacket& last=held_packets.back();
    psx_mod_write_word(last.prim,last.tag);
    const uint32_t slot=ordering+viewmodel_slot*8;
    const uint32_t head=psx_mod_read_word(slot),tail=psx_mod_read_word(slot+4);
    if(!head) {
        psx_mod_write_word(slot,held_packets.front().prim);
        psx_mod_write_word(bitmap,psx_mod_read_word(bitmap)|(0x80000000u>>viewmodel_slot));
    } else {
        psx_mod_write_word(tail,(psx_mod_read_word(tail)&0xff000000u)|(held_packets.front().prim&0xffffff));
    }
    psx_mod_write_word(slot+4,last.prim);
    viewmodel_packets+=held_packets.size();held_packets.clear();
}
// Original Blender geometry, emitted into the same ordered/replayed GPU stream as
// the weapon. Separate arena keeps the mesh out of the world's packet budget.
void near_clip_biomask(double dip,uint32_t light) {
    if(!mask_arena)mask_arena=psx_mod_alloc_gpu_dma_memory(mask_frame_bytes*mask_blocks,16);
    static Stats stats{};
    if(!psx_mod_replay_active() && std::getenv("DNTTK_MASK_TRACE"))std::fprintf(stderr,"mask-arena=%08x region=%u bytes=%u frame=%u\n",mask_arena,host_region,frame_host_bytes,frame_first_cursor);
    if(!mask_arena)return;
    Frame f{};f.biomask=f.object=f.viewmodel=true;f.stats=&stats;f.g.h=256;
    if(held_frame!=frame_first_cursor){held_packets.clear();held_frame=frame_first_cursor;}
    const double scale=std::min(1.0,(512.0+2*psx_mod_widescreen_x_margin())/(512.0*4/3));
    Poly poly{};poly.textured=true;poly.command=0x34000000u;poly.clut=0x7fff;poly.tpage=0x7e00;
    for(const auto& tri:bio_mask_mesh) {
        const auto& a=tri[0];const auto& b=tri[1];const auto& c=tri[2];
        const double ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
        if((uy*vz-uz*vy)*(-a.x)+(uz*vx-ux*vz)*(-8-a.y)+(ux*vy-uy*vx)*(1.59-a.z)<=0)continue;
        Vertex v[3]{};
        for(int i=0;i<3;++i){
            const auto& q=tri[i];const double z=(8+q.y)*100;
            // Preserve the reviewed framing across pixel aspect and 4:3/16:9.
            v[i].p[0]=q.x*333.333333*scale;
            v[i].p[1]=((1.59-q.z)*208.333333*scale+(1-scale)*120*z/256)+dip*.15*z/256;
            v[i].p[2]=z;v[i].uv[0]=q.u;v[i].uv[1]=q.v;
            // PS1 modulation: 128 is neutral, with integer truncation/saturation.
            const unsigned base[3]={q.r,q.g,q.b};
            for(int k=0;k<3;++k)v[i].rgb[k]=std::min(255u,(base[k]*((light>>(8*k))&255u))>>7);
            v[i].original=-1;
        }
        emit(f,poly,v);
    }
    if(!psx_mod_replay_active() && std::getenv("DNTTK_MASK_TRACE"))std::fprintf(stderr,"mask-emitted=%u held=%zu light=%06x\n",f.emitted,held_packets.size(),light);
    ++mask_draws;mask_triangles+=f.emitted;
    near_clip_viewmodel_flush();
}
// Recover the texture-page state immediately before slot 1's new tail.
// Native packets and our clipped packets each carry one GP0 primitive. Search
// nearest slots first, retaining the last page writer in each linked list.
static bool frozen_previous_tpage(uint16_t& page,unsigned first=viewmodel_slot) {
    unsigned budget=16384;
    for(unsigned index=first;index<2048 && budget;++index) {
        uint32_t q=psx_mod_read_word(ordering+index*8);
        const uint32_t tail=psx_mod_read_word(ordering+index*8+4);
        bool found=false;
        while(q && budget) {
            --budget;
            const unsigned words=psx_mod_read_word(q)>>24;
            const unsigned op=psx_mod_read_word(q+4)>>24;
            if(op==0xe1 && words==1) {page=psx_mod_read_word(q+4)&0x1ff;found=true;}
            else if(op>=0x20 && op<0x40 && (op&4)) {
                const unsigned vertices=(op&8)?4:3;
                const unsigned expected=1+2*vertices+((op&16)?vertices-1:0);
                if(words!=expected)return false;
                const auto tpage=psx_mod_read_word(q+((op&16)?24:20))>>16;
                // External Bio Mask atlas deliberately does not latch GPU state.
                if(!(op==0x34 && tpage==0x7e00 && (psx_mod_read_word(q+12)>>16)==0x7fff)) {
                    page=tpage&0x1ff;found=true;
                }
            }
            if(q==tail)break;
            const auto next=psx_mod_read_word(q)&0xffffff;
            if(!next || next==0xffffff)return false;
            q=0x80000000u|next;
        }
        if(!budget)return false;
        if(found)return true;
    }
    return false;
}
// D35J5: half-blend blue after weapons/mask, before HUD. Degenerate textured
// triangles scope only GPUSTAT's page/blend bits; E1 would also overwrite
// dither/texture-disable state. Restore the exact prior page for HUD sprites.
void near_clip_frozen_tint() {
    constexpr unsigned size=100;
    uint16_t page=0;
    Frame tint{};tint.biomask=true;
    if(!mask_arena || !frozen_previous_tpage(page))return;
    const int m=std::clamp(psx_mod_widescreen_x_margin(),0,512);
    const uint32_t p=packet_alloc(tint,size);
    if(!p)return;
    const auto xy=[](int x,int y){return uint32_t(uint16_t(x))|(uint32_t(uint16_t(y))<<16);};
    psx_mod_write_word(p,24u<<24);
    unsigned cursor=4;
    auto page_only=[&](uint16_t tpage) {
        const uint32_t words[]={0x25000000u,xy(-512,-256),0,xy(-512,-256),uint32_t(tpage)<<16,xy(-512,-256),0};
        for(auto word:words){psx_mod_write_word(p+cursor,word);cursor+=4;}
    };
    page_only(page&~0x60u);
    // Two halves remain below the PS1 primitive width limit even at 32:9.
    for(int half=0;half<2;++half) {
        const int left=half?0:-256-m,right=half?256+m:0;
        const uint32_t words[]={0x2a400808u,xy(left,-128),xy(right,-128),xy(left,128),xy(right,128)};
        for(auto word:words){psx_mod_write_word(p+cursor,word);cursor+=4;}
    }
    page_only(page);
    const uint32_t slot=ordering+viewmodel_slot*8;
    const auto head=psx_mod_read_word(slot),tail=psx_mod_read_word(slot+4);
    if(head)psx_mod_write_word(tail,(psx_mod_read_word(tail)&0xff000000u)|(p&0xffffffu));
    else {
        psx_mod_write_word(slot,p);
        psx_mod_write_word(bitmap,psx_mod_read_word(bitmap)|(0x80000000u>>viewmodel_slot));
    }
    psx_mod_write_word(slot+4,p);
}
// D08G7's hit-flash word (mirror + 4) was retired by D39G (Classic quads
// removed; Polymorph draws flashes as its present tint, screen_flash.h); D20I
// keeps its reinforcement count there, under its own tag. The D39B flash
// record follows it.
uint32_t near_clip_enemy_extras_word() {return region_mirror?region_mirror+4:0;}
uint32_t near_clip_flash_record() {return region_mirror?region_mirror+8:0;}
NearDepthPlane near_depth_plane(const double a[3],const double b[3],const double c[3]) {
    NearDepthPlane p{};
    double u[3],v[3];
    for(int i=0;i<3;++i) {u[i]=b[i]-a[i];v[i]=c[i]-a[i];}
    for(int i=0;i<3;++i) p.n[i]=u[(i+1)%3]*v[(i+2)%3]-u[(i+2)%3]*v[(i+1)%3];
    const double length=std::sqrt(p.n[0]*p.n[0]+p.n[1]*p.n[1]+p.n[2]*p.n[2]);
    if(length<1e-9) return {};
    for(int i=0;i<3;++i) {p.n[i]/=length;p.d+=p.n[i]*a[i];}
    return p;
}
double near_raster_depth(const NearDepthPlane& p,const NearGte& g,double x,double y,double fallback) {
    if(!g.h || std::abs(p.d)<1e-9) return fallback;
    const double den=p.n[0]*(x-g.ofx/65536.0)/g.h+p.n[1]*(y-g.ofy/65536.0)/g.h+p.n[2];
    if(std::abs(den)<1e-9) return fallback;
    const double z=p.d/den;
    // A snapped edge can cross the horizon of an almost edge-on plane. Do
    // not turn it into an unbounded occluder or a negative depth.
    return std::isfinite(z) && z>=near_z && z>=fallback*0.5 && z<=fallback*2 ? z : fallback;
}
NearProjected near_project(const NearGte& g,int16_t vx,int16_t vy,int16_t vz) {
    NearProjected out{};
    int64_t mac[3];
    for(int k=0;k<3;++k) {
        mac[k]=(int64_t)g.tr[k]*4096+(int64_t)g.r[k][0]*vx+(int64_t)g.r[k][1]*vy+(int64_t)g.r[k][2]*vz;
        out.view[k]=mac[k]/4096.0;
    }
    const int32_t m1=(int32_t)(mac[0]>>12),m2=(int32_t)(mac[1]>>12);
    const int32_t ir1=clamp(m1,-0x8000,0x7fff),ir2=clamp(m2,-0x8000,0x7fff);
    out.sz=(uint16_t)clamp(mac[2]>>12,0,0xffff);
    const int32_t q=gte_divide(g.h,out.sz);
    const int64_t x16=(int64_t)g.ofx+(int64_t)ir1*q,y16=(int64_t)g.ofy+(int64_t)ir2*q;
    const int32_t sx=clamp(x16>>16,-0x400,0x3ff),sy=clamp(y16>>16,-0x400,0x3ff);
    out.x16=(int32_t)x16;out.y16=(int32_t)y16;
    out.sxy=(uint32_t)(uint16_t)sx | (uint32_t)(uint16_t)sy<<16;
    bool safe=(uint32_t)out.sz*2>g.h && ir1==m1 && ir2==m2;
    if(safe) {
        const double tx=g.ofx/65536.0+g.h*out.view[0]/out.view[2];
        const double ty=g.ofy/65536.0+g.h*out.view[1]/out.view[2];
        safe=std::abs(tx)<=1000 && std::abs(ty)<=1000;
    }
    out.safe=safe;
    return out;
}
uint32_t near_dpcs(const NearGte& g,uint32_t rgbc,int16_t ir0) {
    uint32_t out=rgbc&0xff000000u;
    for(int i=0;i<3;++i) {
        const int64_t base=(int64_t)((rgbc>>(8*i))&0xff)<<16;
        const int32_t step=clamp(((int64_t)g.fc[i]*4096-base)>>12,-0x8000,0x7fff);
        const int32_t mac=(int32_t)((base+(int64_t)ir0*step)>>12);
        out|=(uint32_t)clamp(mac>>4,0,255)<<(8*i);
    }
    return out;
}
// D52 (near_clip.h): the composition's camera, as 0x80026164..0x8002626c
// chooses it (player stride 0x8a4, camera stride 0xb0).
uint32_t composition_camera() {
    if(psx_mod_read_half(0x800c3c4cu)) return 0x800da488u;
    const uint32_t index=psx_mod_read_word(0x800d2654u);
    if(index>1) return 0x800d6eb0u;
    const uint32_t player=0x800d7198u+index*0x8a4u;
    return ((psx_mod_read_word(player+0x224)&0x20000000u) ? 0x800d7010u : 0x800d6eb0u)+index*0xb0u;
}
bool game_camera_view() {
    const uint32_t index=psx_mod_read_word(0x800d2654u);
    return composition_camera()!=0x800d6eb0u+(index>1?0u:index)*0xb0u;
}
const char* near_clip_debug_json() {
    static char buffer[8192];
    auto part=[](const Stats& s,char* out,size_t n){
        std::snprintf(out,n,"{\"seen\":%llu,\"taken\":%llu,\"polys\":%llu,\"culled\":%llu,\"triangles\":%llu,\"budget_hits\":%llu,\"null\":%llu}",
            (unsigned long long)s.seen,(unsigned long long)s.taken,(unsigned long long)s.polys,(unsigned long long)s.culled,
            (unsigned long long)s.triangles,(unsigned long long)s.budget_hits,(unsigned long long)s.skipped);
    };
    char w[256],o[256];part(world_stats,w,sizeof w);part(object_stats,o,sizeof o);
    std::snprintf(buffer,sizeof buffer,"{\"biomask_draws\":%llu,\"biomask_triangles\":%llu,\"enabled\":%s,\"world\":%s,\"object\":%s,\"refused\":%llu,\"copy_overflows\":%llu,\"duke_skips\":%llu,\"fades_skipped\":%llu,\"fade_tests\":%llu,\"zsf3\":%d,\"arena_size\":%u,\"frame_used_peak\":%u,\"host_bytes_peak\":%u,\"packet_skips\":%llu,\"mesh_fallbacks\":%llu,\"whole_polygons\":%llu,\"subdivided_kept\":%llu,\"viewmodel\":{\"meshes\":%llu,\"packets\":%llu,\"discards\":%llu},\"scene_depth\":{\"meshes\":%llu,\"packets\":%llu,\"ambiguous\":%llu,\"wraps\":%llu,\"polygons\":%llu,\"unmatched\":%llu,\"breaks\":%llu},\"measure\":{\"frames\":%llu,\"demand_peak\":%u,\"demand_avg\":%llu,\"frames_over_budget\":%llu,\"emits_peak\":%llu,\"hook_us_peak\":%llu,\"hook_us_avg\":%llu,\"kind_peak\":[%u,%u,%u,%u,%u],\"kind_avg\":[%llu,%llu,%llu,%llu,%llu],\"unified\":%s,\"unified_downgrades\":%llu,\"fallbacks\":[%llu,%llu,%llu],\"near_fallbacks\":%llu},\"water\":{\"seen\":%llu,\"taken\":%llu,\"guard\":%llu,\"grid\":%llu,\"near_cleared\":%llu,\"near_dropped\":%llu,\"budget_native\":%llu},\"coplanar\":{\"hits\":%llu,\"builds\":%llu,\"checked\":%llu,\"mismatch\":%llu,\"prune_checked\":%llu,\"prune_mismatch\":%llu,\"prune_fallbacks\":%llu,\"obj\":[%llu,%llu,%llu,%llu,%llu]},\"models\":{\"seen\":%llu,\"taken\":%llu,\"mismatch\":%llu,\"near_cleared\":%llu,\"faces\":%llu,\"faces_taken\":%llu,\"faces_native\":%llu,\"faces_dropped\":%llu,\"faces_budget\":%llu,\"flat\":%llu,\"faces_decal\":%llu,\"room_lifts\":%llu,\"sides_cleared\":%llu,\"flags_lifted\":%llu,\"backface\":%llu,\"refined\":%llu,\"refine_skipped\":%llu,\"refine_max\":%.3f,\"refine_last\":[%.2f,%.2f,%.2f,%.0f,%.0f,%.0f]},\"open_models\":{\"builds\":%llu,\"open\":%llu,\"faces\":%llu,\"drawn\":%llu,\"backs\":[%llu,%llu]},\"folded_quads\":%llu,\"viewmodel_folded\":%llu,\"game_view_drops\":%llu,\"security_tv_fallbacks\":%llu,\"exact_origin\":[%llu,%llu]}",
        (unsigned long long)mask_draws,(unsigned long long)mask_triangles,enabled()?"true":"false",w,o,(unsigned long long)refused,(unsigned long long)copy_overflows,(unsigned long long)duke_skips,(unsigned long long)fades_skipped,(unsigned long long)fade_tests,(int)last_zsf3,arena_size,frame_used_peak,host_bytes_peak,(unsigned long long)packet_skips,(unsigned long long)mesh_fallbacks,(unsigned long long)subdivision_whole,(unsigned long long)subdivision_kept,(unsigned long long)viewmodel_meshes,(unsigned long long)viewmodel_packets,(unsigned long long)viewmodel_discards,(unsigned long long)scene_depth_meshes,(unsigned long long)scene_depth_packets,(unsigned long long)scene_depth_ambiguous,(unsigned long long)scene_depth_wraps,(unsigned long long)scene_depth_polygons,(unsigned long long)scene_depth_unmatched,(unsigned long long)scene_depth_breaks,
        (unsigned long long)demand_frames,demand_peak,(unsigned long long)(demand_frames?demand_total/demand_frames:0),(unsigned long long)demand_over,(unsigned long long)emits_peak,(unsigned long long)hook_us_peak,(unsigned long long)(hook_frames?hook_us_total/hook_frames:0),
        kind_peak[0],kind_peak[1],kind_peak[2],kind_peak[3],kind_peak[4],
        (unsigned long long)(demand_frames?kind_total[0]/demand_frames:0),(unsigned long long)(demand_frames?kind_total[1]/demand_frames:0),
        (unsigned long long)(demand_frames?kind_total[2]/demand_frames:0),(unsigned long long)(demand_frames?kind_total[3]/demand_frames:0),
        (unsigned long long)(demand_frames?kind_total[4]/demand_frames:0),unified()?"true":"false",(unsigned long long)unified_downgrades,
        (unsigned long long)fallback_kind[0],(unsigned long long)fallback_kind[1],(unsigned long long)fallback_kind[2],(unsigned long long)near_fallbacks,
        (unsigned long long)water_seen,(unsigned long long)water_taken,(unsigned long long)water_guard_reject,(unsigned long long)water_grid_reject,
        (unsigned long long)water_near_cleared,(unsigned long long)water_near_dropped,(unsigned long long)water_budget_native,
        (unsigned long long)coplanar_hits,(unsigned long long)coplanar_builds,(unsigned long long)coplanar_checked,(unsigned long long)coplanar_mismatch,(unsigned long long)coplanar_prune_checked,(unsigned long long)coplanar_prune_mismatch,(unsigned long long)coplanar_prune_fallbacks,(unsigned long long)coplanar_obj_meshes,(unsigned long long)coplanar_obj_faces,(unsigned long long)coplanar_obj_tested,(unsigned long long)coplanar_obj_found,(unsigned long long)coplanar_obj_max,
        (unsigned long long)model_seen,(unsigned long long)model_taken,(unsigned long long)model_mismatch,(unsigned long long)model_near_cleared,(unsigned long long)model_faces,
        (unsigned long long)model_faces_taken,(unsigned long long)model_faces_native,(unsigned long long)model_faces_dropped,(unsigned long long)model_faces_budget,(unsigned long long)model_flat,(unsigned long long)model_faces_decal,(unsigned long long)object_room_lifts,(unsigned long long)model_sides_cleared,(unsigned long long)model_flags_lifted,(unsigned long long)model_backface,(unsigned long long)model_refined,(unsigned long long)model_refine_skipped,model_refine_max,model_refine_last[0],model_refine_last[1],model_refine_last[2],model_refine_last[3],model_refine_last[4],model_refine_last[5],
        (unsigned long long)open_model_builds,(unsigned long long)open_model_meshes,(unsigned long long)open_model_faces,(unsigned long long)open_model_drawn,(unsigned long long)model_backs_meshes,(unsigned long long)model_backs_faces,(unsigned long long)folded_quads,(unsigned long long)viewmodel_folded,(unsigned long long)game_view_drops,(unsigned long long)security_tv_fallbacks,
        (unsigned long long)exact_origin_used,(unsigned long long)exact_origin_far);
    // D17BF8A: the mesh topology cache.
    if(const size_t len=std::strlen(buffer);len>1 && buffer[len-1]=='}')
        std::snprintf(buffer+len-1,sizeof buffer-(len-1),",\"topology\":{\"meshes\":%zu,\"builds\":%llu,\"hits\":%llu,\"adjacency_builds\":%llu,\"singular\":%llu,\"checked\":%llu,\"mismatch\":%llu,"
            "\"coplanar\":{\"meshes\":%llu,\"records\":%llu,\"skipped\":%llu,\"subset\":%llu,\"full\":%llu,\"checked\":%llu,\"mismatch\":%llu}}}",
            mesh_topologies.size(),(unsigned long long)topo_builds,(unsigned long long)topo_hits,(unsigned long long)topo_adj_builds,(unsigned long long)topo_singular,
            (unsigned long long)topo_checked,(unsigned long long)topo_mismatch,(unsigned long long)topo_cop_meshes,(unsigned long long)topo_cop_records,
            (unsigned long long)topo_cop_skipped,(unsigned long long)topo_cop_subset,(unsigned long long)topo_cop_full,(unsigned long long)topo_cop_checked,(unsigned long long)topo_cop_mismatch);
    return buffer;
}
}
TTK_REGISTER(register_ttk_near_clip, TTK_RANK_NEAR_CLIP) {
    (void)ttk::host_arena();
    ttk::mask_arena=psx_mod_alloc_gpu_dma_memory(ttk::mask_frame_bytes*ttk::mask_blocks,16);
    for(uint32_t address:{0x8001fba0u,0x8002bc18u,0x800b4d2cu,0x80010000u,0x80011020u,0x8002ee50u,0x80026164u,0x800114ecu,0x8001160cu,0x8002d848u,0x8002bd48u,0x800a2690u})
        psx_mod_register_function_entry_plugin("ttk.near.clip",address,ttk::hook);
}

extern "C" const uint16_t* ttk_biomask_texture(void) {return bio_mask_atlas;}
namespace ttk {
bool smoothquads_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"smoothquads") && std::strncmp(line,"smoothquads ",12)) return false;
    close=false;
    if(!std::strncmp(line,"smoothquads min ",16)) {
        const char* v=line+16;char msg[96];
        if(!std::strcmp(v,"default")) smooth_min_override=-1;
        else {char* e;const long n=std::strtol(v,&e,10);
            if(e==v || *e || n<0 || n>256) {say("Usage: smoothquads min <0-256>|default (developer, session only)");return true;}
            smooth_min_override=(int)n;}
        std::snprintf(msg,sizeof msg,"Smooth quads from %.0f native pixels (0: every quad).",smooth_quad_min_px());say(msg);
        return true;
    }
    if(line[11]) {
        const char* v=line+12;
        if(!std::strcmp(v,"on")) smooth_quads_override=1;
        else if(!std::strcmp(v,"off")) smooth_quads_override=0;
        else if(!std::strcmp(v,"default")) smooth_quads_override=-1;
        else {say("Usage: smoothquads [on|off|default] (developer, session only)");return true;}
    }
    say(smooth_quads()?"Smooth quad shading on.":"Smooth quad shading off (developer).");
    return true;
}
}
