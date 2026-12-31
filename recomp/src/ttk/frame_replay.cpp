// D17 high refresh rate (Modernized). TTK simulates at 30 fps (20 when a frame
// overruns; delta 5 per field, flip 0x8001fcbc). Presenting faster must never
// run its logic faster, so in-between images are drawn by replaying the game's
// own view composition on a frozen copy of the machine (render_replay.h), in
// worker processes on other cores (render_worker.c):
//
//   - at the entry of the view composition 0x80026164 (called from the frame
//     function 0x8002666c, return 0x800268f4) the guest memory and CPU state
//     are published to a worker slot;
//   - the previous frame's image is then queued for redraw at a few
//     interpolation fractions between it and this frame;
//   - a worker loads the slot, runs the composition and the frame's drawing
//     tail up to the flip, then the chain close 0x8001fba0 and the buffer swap
//     and submission 0x8001fa78, recording the GP0 stream;
//   - at each display deadline the provider picks the finished redraw that
//     matches the time since the displayed image appeared, and the runtime
//     draws its stream into saved/restored VRAM and presents it.
//
// The live guest never sees a replay. DNTTK_FRAME_RATE selects the present
// rate: auto (every display refresh up to 240, evenly divided above), display (the monitor's refresh), 30, 60 (the original presentation,
// no replays), 120, 144, 165, 180, 240 or unlimited. Vanilla always runs 60.
// DNTTK_FRAME_INTERP=off disables the redraws (developer, documentation/80).
#include "psx_replay_local.h"
#include "due_picture.h"
#include "rumble.h"
#include "movie_player.h"
#include "cpu_state.h"
#include "ttk_register.h"
#include "mod_plugins.h"
#include "game_menu.h"
#include "menu_latency.h"
#include "pc_input.h"
#include "modern_controls.h"
#include "belfry_bells.h"   // D74
#include "weapon_aim.h"
#include "near_clip.h"
#include "security_monitor.h"
#include "vista_camera.h"
#include "screen_flash.h"
#include "loading_logo.h"
#include "enemy_pool.h"
#include "live_env.h"
#include "sky_render.h"
#include "psx_sdl.h"
#include <algorithm>
#include <atomic>
#include <time.h>
#include <chrono>
#include <mutex>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#ifdef __linux__
#include <malloc.h>
#include <x86intrin.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/wait.h>
#endif
#include <vector>
#include <unordered_map>
#include "render_replay.h"
#include "mod_memory.h"
#include "lamp_bake_map.h"
#include <cstring>
#include <string>

extern "C" {
extern PSX_RL int g_psx_call_bail;
int overlay_loader_prepare_address(uint32_t addr);
int dirty_ram_text_register_equivalent(uint32_t phys,uint32_t image_word,uint32_t live_word);
}

extern "C" PSX_RL uint64_t s_frame_count;
extern "C" const char* ttk_frontend_input_json();
extern "C" const char* ttk_game_menu_json();
extern "C" const char* ttk_menu_layer_json();   // D19Z8
extern "C" double ttk_frontend_press_ms();
extern "C" uint64_t ttk_frontend_press_field();
extern "C" PSX_RL uint8_t *g_psx_ram;
extern "C" PSX_RL uint32_t g_dirty_ram_code_gen;
namespace ttk {
void native_pose_activate();   // D17BF10 (native_pose.cpp)
void native_hit_activate();    // D17BF12 (native_hit.inc, in native_pose.cpp)
void native_draw_activate();   // D17BF8A (native_draw.inc, in native_pose.cpp)
void debris_clock_activate();   // D23AS (debris_clock.inc, in native_pose.cpp)
void view_clock_activate();   // D23AW (view_clock.inc, in native_pose.cpp)
bool debris_blend_on();   // D23AS: particle in-betweens (native_pose.cpp)
uint32_t debris_particle_generation(uint32_t rec);
uint32_t round_generation(uint32_t rec);   // D23AX (native_pose.cpp)
bool round_blend_activate();
void native_ctl_activate();    // D17BF8C (native_ctl.inc, in native_pose.cpp)
const char* frame_replay_debug_json();
namespace {
const char* status_json() {return frame_replay_debug_json();}
bool bolt_barrel_enabled();   // D49E (bolt_barrel.inc)
constexpr uint32_t composition=0x80026164, composition_ret=0x800268f4;
constexpr uint32_t flip=0x8001fcbc, chain_close=0x8001fba0, submit=0x8001fa78;
constexpr uint32_t sentinel=0x800000fc;
// D17T: the frontend (game mode 0x800bcbb0 == 0: title, attract demo, main
// menu) draws the same view composition from its own tick 0x80022324 (return
// 0x800234d4), and its flip waits at least 6 fields (10 images a second;
// gameplay waits 2). Its in-betweens come from the same replay. The guest's
// pace is never changed: the attract demo is recorded per-frame input and
// desyncs at 30 Hz (Duke stuck on a wall, scene cut early). The frontend's
// flip closes the drawing chain itself (return 0x8001fce0).
// DNTTK_FRONTEND_INTERP=off (developer) keeps the original 10 Hz images.
constexpr uint32_t frontend_ret=0x800234d4, frontend_close_ret=0x8001fce0, game_mode=0x800bcbb0;
uint64_t frontend_field=0, frontend_captures=0, frontend_resets=0;
double frontend_interval_ms=6000.0/59.94;
bool frontend_enabled() {static const bool v=[]{const char* t=std::getenv("DNTTK_FRONTEND_INTERP");return !(t && !std::strcmp(t,"off"));}();return v;}
bool frontend_composition(const CPUState* cpu) {
    return frontend_enabled() && cpu->gpr[31]==frontend_ret && psx_mod_read_half(game_mode)==0;
}
// A frontend image within the last 15 fields (the flip waits 6).
bool frontend_live() {
    return frontend_field && psx_mod_read_half(game_mode)==0 && s_frame_count-frontend_field<=15;
}
// D17U: loading screens. While the CD loads, the blocking load loop 0x8001c440
// (return 0x8001c49c), the frontend tick's load branch (0x8002343c) and the
// level start 0x800257c8 (0x80025818) draw the backdrop 0x800220f4, then the
// spinning logo 0x80025554, then flip: 10 images a second in mode 0, 30 in
// gameplay loads. The logo is a GTE model turned about Y by the angle
// 0x800beaf8 (12 bits), which the draw advances by the frame's field delta
// 0x800d21fc (5 per field) before drawing. These images are captured at the
// logo's entry and redrawn by the workers like frontend images, with the angle
// interpolated; the guest, its CD reads and its pace are untouched.
// DNTTK_LOADING_INTERP=off (developer) keeps the original images.
constexpr uint32_t logo_draw=0x80025554, logo_angle=0x800beaf8, field_delta=0x800d21fc;
uint64_t loading_field=0, loading_captures=0, loading_resets=0;
double loading_interval_ms=6000.0/59.94;
bool loading_enabled() {static const bool v=[]{const char* t=std::getenv("DNTTK_LOADING_INTERP");return !(t && !std::strcmp(t,"off"));}();return v;}
bool loading_image(const CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    return loading_enabled() && (ra==0x8001c49cu || ra==0x8002343cu || ra==0x80025818u);
}
// The angle the logo draw will show (it adds the delta first).
uint16_t drawn_logo_angle() {return (uint16_t)((psx_mod_read_half(logo_angle)+psx_mod_read_half(field_delta))&0xfff);}
// A loading image within the last 15 fields, in any game mode.
bool loading_live() {return loading_field && s_frame_count-loading_field<=15;}
bool replay_context() {return replay_gameplay_context() || frontend_live() || loading_live();}
// D19C: the frontend tick (one per 6 fields; the attract demo runs behind the
// title menu, so its pace stays) handles menu input in its state handler
// (state 0x800d24e4, 7 = main menu; cursor 0x800d24e6) before the composition.
// Each in-between is therefore drawn from the newest image of its pair, its
// world blended back toward the older image's poses: menu text, highlight and
// screen changes reach the screen one image interval (about 100 ms) sooner,
// while the world keeps the same interpolated motion.
// DNTTK_FRONTEND_NEWEST=off (developer) draws from the older image (D17T).
// D19E: the same for loading images in the frontend (the main menu over the
// spinning logo while a demo scene loads): drawn from the newer image with
// the logo angle interpolated, so the menu reaches the screen one image
// sooner there too. DNTTK_LOADING_NEWEST=off (developer) keeps D17U's base.
constexpr uint32_t frontend_state=0x800d24e4, menu_cursor=0x800d24e6;
// D19O: the frontend's demo sub-state (2 = the demo scene runs, 0/1 = it
// loads) and the field of the last menu image captured.
constexpr uint32_t demo_load=0x800d24e2;
bool title_loading_live();   // D19AM (below)
uint64_t menu_field=0;
bool frontend_newest() {static const bool v=[]{const char* t=std::getenv("DNTTK_FRONTEND_NEWEST");return !(t && !std::strcmp(t,"off"));}();return v;}
bool loading_newest() {static const bool v=[]{const char* t=std::getenv("DNTTK_LOADING_NEWEST");return !(t && !std::strcmp(t,"off"));}();return v;}
// Diagnostics: the frontend state and cursor an image shows, and per menu
// change the time from the press to the guest image and to the screen.
// D19E: also the options sub-screen 0x800d24d2 and, for sub-menus with their
// own cursor, a halfword named by DNTTK_MENU_WATCH (developer, hex address).
uint32_t menu_signature() {
    static const uint32_t watch=[]{const char* e=std::getenv("DNTTK_MENU_WATCH");return e?(uint32_t)std::strtoul(e,nullptr,16):0u;}();
    const uint32_t extra=(uint32_t)psx_mod_read_half(0x800d24d2)<<8 ^ (watch ? (uint32_t)psx_mod_read_half(watch)<<10 : 0u);
    return ((uint32_t)psx_mod_read_half(frontend_state)<<16|psx_mod_read_half(menu_cursor))^extra;
}
struct MenuLatency {double press_ms=0, guest_ms=-1, screen_ms=-1; uint32_t from=0, to=0, fields=0; bool loading=false;};
MenuLatency menu_latency[32]; unsigned menu_latency_n=0;
uint32_t captured_menu=0, shown_menu=0;
const char* menu_latency_json() {
    static char buf[3600];
    int n=std::snprintf(buf,sizeof buf,"[");
    const unsigned first=menu_latency_n>32?menu_latency_n-32:0;
    for(unsigned i=first;i<menu_latency_n && n<(int)sizeof buf-100;++i) {
        const MenuLatency& l=menu_latency[i%32];
        n+=std::snprintf(buf+n,sizeof buf-n,"%s{\"from\":\"%x\",\"to\":\"%x\",\"fields\":%u,\"guest_ms\":%.1f,\"screen_ms\":%.1f,\"loading\":%d}",i>first?",":"",l.from,l.to,l.fields,l.guest_ms,l.screen_ms,(int)l.loading);
    }
    std::snprintf(buf+n,sizeof buf-n,"]");
    return buf;
}
constexpr uint32_t room_walk=0x80039dd0;   // eye room: (target pos, eye, target room, previous room)
PSX_RL uint64_t room_walks=0;                     // worker-side count (diagnostic)
PSX_RL_COPY(room_walks)
// Optional worker timing, separate from the emulation-thread sample profile.
bool quality_profile() {static const bool on=std::getenv("DNTTK_REPLAY_PROFILE")!=nullptr;return on;}
PSX_RL uint64_t quality_actor_start=0,quality_actor_ticks=0;
PSX_RL_COPY(quality_actor_start) PSX_RL_COPY(quality_actor_ticks)
PSX_RL unsigned quality_actor_count=0;
PSX_RL_COPY(quality_actor_count)
void quality_actor_end(CPUState*,uint32_t) {
    if(quality_actor_start) {quality_actor_ticks+=SDL_GetPerformanceCounter()-quality_actor_start;quality_actor_start=0;}
}
// max_jobs: per game frame, the planned in-betweens, or with the late camera
// one redraw per present. Unlimited initially schedules at 1000 Hz: a
// 4-field frame plus the lead horizon can exceed the old 15-entry limit.
// 96 entries cover that window while pacing settles; worker jobs remain 16.
extern "C" void render_worker_stats(char* out,size_t cap);
constexpr int slots=8, max_steps=8, max_jobs=96;   // slots <= RW_SLOTS (render_worker.c)

int32_t target_hz=60;   // with replay_on false: the original presentation (D23AG: 60 with replay_on is redraws at 60)
bool replay_on=false;
bool interp_replay=false;
int steps=1;            // redraws per game frame (follows the rate; DNTTK_INTERP_STEPS)
bool steps_fixed=false; // DNTTK_INTERP_STEPS given
bool budget_fixed=false;
double budget_ms=1.8;   // main-thread redraw budget per guest field (ms)
double seen_hz=0.0;     // presentation rate reported by the runtime
double seen_interval=2.0/59.94;   // game frame interval (EMA of the flip interval)

// ---- Interpolation state ---------------------------------------------------
// Camera 0x800d6eb0 (stride 0xb0): the render derives the eye from the Q12
// rotation +0 (nine halfwords), the anchor +0x64..+0x6c and the distance +0x42
// (0x80039c7c), and walks portals from room +0x90. Actors (Duke 0x800d7198 and
// every actor the live frame draws through 0x800348d8): +0x3c points at the
// world joint matrices (PsyQ MATRIX, 0x20 bytes: Q12 3x3 + translation), +0x40
// at the model whose byte 0 is the joint count. Blending those matrices moves
// and animates actors between game frames; the camera fields move the eye.
constexpr uint32_t camera_base=0x800d6eb0, duke=0x800d7198;
constexpr int max_actors=64, max_joints=48;
struct Mat {int16_t m[9]; int16_t pad; int32_t t[3];};
static_assert(sizeof(Mat)==0x20,"PsyQ MATRIX");
// D17BF11: each matrix's blend decomposition, filled at its first blend.
struct Quat {double w,x,y,z;};
struct RotDec {
    Quat q; double s[3]; double res[9];
    uint8_t state=0;   // 0 not computed, 1 ok, 2 degenerate (a column under 256)
};
struct ActorState {uint32_t actor=0, mats=0, model=0; int joints=0; Mat mat[max_joints]; mutable RotDec dec[max_joints];};
// D52: base is the camera's address (camera_base, or the game-owned camera
// the composition draws from: security monitors, scripted views).
struct CameraState {int16_t rot[9]; int16_t distance; int32_t anchor[3]; uint32_t room;
                   int16_t view[9]; int32_t view_t[3]; int32_t pos[3]; uint32_t base;};
// D17AY: object positions (+4..+12) and headings (+0x1c, 4096 a turn) of Duke,
// the objects he holds or climbs (+0x290, +0x17c) and the drawn actors. Game
// ticks update them; host draw hooks read them through draw_object_pose, which
// in a redraw returns the in-between value instead of the last tick.
constexpr int max_poses=24;
struct ObjectPose {uint32_t obj; int32_t pos[3]; uint16_t yaw, pad;};
// D23AS: the game's particles (gibs, debris, sparks, thrown explosives; live
// list 0x800dd7f0): position +0x10..+0x18 and the three spin angles
// +0x24..+0x28 (4096 a turn), with the record's creation generation
// (debris_clock.inc) so that a reused record is never blended from the
// particle it held before. The particle draw reads them from the record; a
// redraw writes the in-between values into its image's records.
constexpr int max_parts=480;   // 384 particles and the 96 pool records (D23AX)
// D23AX: sprite rounds in the projectile pool (0x800da978, 96 x 0x60; kind
// +0x30, type flags 0x800c4bc0 + 64 x kind): camera-facing sprites (0x200),
// stretched streaks (0x1000) and flames (kinds 14 and 26, queued as fire
// sprites by 0x8006cfd8). Their draws build the quad from the record's
// position +4..+0xc in each redraw, so a redraw writes the in-between position
// there, as for particles. They ride in the particle list with the top bit of
// the generation set (the pool allocator's stamp, native_pose.cpp). Beams
// (kind 15) have their own redraw animation (D49C) and model rounds their
// transforms (D08A58).
constexpr uint32_t pool_lo=0x800da978u, round_mark=0x80000000u;
// D23BA: the step gate. A pose, joint or particle that moves more than 1536
// units in one update is taken for a teleport, a respawn or a reused record
// and keeps its update position. A projectile pool round is known by its
// record and allocator generation in both updates, so reuse cannot pass for
// motion: rounds blend up to round_gate. Shot and bullet rounds fly about
// 3000 units an update, streaks 2000 (measured, note 641); below the gate
// they stepped at the game rate in every redraw.
constexpr long step_gate=1536, round_gate=8192;
bool round_blend=false;
// D23BA (developer, DNTTK_ROUND_COUNT=1): redraws that placed a sprite or
// streak round, by kind: at an in-between position (moved) or at the
// update's own (held). The redraw workers are forked processes: each prints
// its running counts every 16 placements of a kind.
uint64_t round_moved[64],round_held[64];
void round_blend_count(unsigned kind,bool moved) {
    static const bool on=std::getenv("DNTTK_ROUND_COUNT")!=nullptr;
    if(!on || kind>=64) return;
    ++(moved?round_moved:round_held)[kind];
    if((round_moved[kind]+round_held[kind])%16==0)
        std::fprintf(stderr,"[round blend] worker %d kind %u: %llu redraws in between, %llu at the update's position\n",(int)getpid(),kind,
            (unsigned long long)round_moved[kind],(unsigned long long)round_held[kind]);
}
// D23BA (developer, DNTTK_ROUND_COUNT=1): model-round transforms blended by
// generation, and how many of them the 1536 step gate alone would have kept
// at the update's position (main process; printed every 256).
void round_xf_count(bool past_step_gate) {
    static const bool on=std::getenv("DNTTK_ROUND_COUNT")!=nullptr;
    static uint64_t n=0,past=0;
    if(!on) return;
    ++n; past+=past_step_gate;
    if(n%256==0) std::fprintf(stderr,"[round blend] model round transforms blended %llu, %llu of them past the 1536 step gate\n",
        (unsigned long long)n,(unsigned long long)past);
}
bool sprite_round(uint32_t rec) {
    const uint32_t kind=psx_mod_read_byte(rec+0x30);
    if(kind==15 || kind>=0x25) return false;
    return kind==14 || kind==26 || (psx_mod_read_word(0x800c4bc0u+64u*kind)&0x1200u);
}
struct PartPose {uint32_t rec, gen; int32_t pos[3]; uint16_t ang[3], pad;};
struct InterpState {
    CameraState camera{};
    bool has_pivot=false; double pivot[3]{};   // orbit pivot (late camera, third person)
    bool faces=false; double heading=0;        // D10I: Duke's heading, when the view turns him
    double carried=0;                          // D08AJ6: view_carried_yaw at this update
    int nactors=0;
    ActorState actor[max_actors];
    int nposes=0;
    ObjectPose pose[max_poses];
    int nparts=0;
    PartPose part[max_parts];
};
uint32_t drawn[max_actors]; int ndrawn=0;      // actors drawn by the last live frame
uint32_t drawn_kind[max_actors];
extern uint32_t drawing_kind[max_actors];
uint32_t drawing[max_actors]; int ndrawing=0;  // the live frame in progress

// D17BF6: enemy actors, skeletons and their matrices may be in the pool (enemy_pool.h).
bool ram_ok(uint32_t a,uint32_t n) {return !(a&3) && guest_data_ok(a,n);}
Mat read_mat(uint32_t a) {
    Mat m{};
    for(int i=0;i<9;++i) m.m[i]=(int16_t)psx_mod_read_half(a+2*i);
    for(int i=0;i<3;++i) m.t[i]=(int32_t)psx_mod_read_word(a+0x14+4*i);
    return m;
}
void read_camera(CameraState& c,uint32_t base=camera_base) {
    c.base=base;
    for(int i=0;i<9;++i) c.rot[i]=(int16_t)psx_mod_read_half(base+2*i);
    c.distance=(int16_t)psx_mod_read_half(base+0x42);
    for(int i=0;i<3;++i) c.anchor[i]=(int32_t)psx_mod_read_word(base+0x64+4*i);
    c.room=psx_mod_read_word(base+0x90);
    for(int i=0;i<9;++i) c.view[i]=(int16_t)psx_mod_read_half(base+0x20+2*i);
    for(int i=0;i<3;++i) c.view_t[i]=(int32_t)psx_mod_read_word(base+0x34+4*i);
    for(int i=0;i<3;++i) c.pos[i]=(int32_t)psx_mod_read_word(base+0x14+4*i);
}
// D52: the camera a redraw may write (the player's or a game-owned one).
bool known_camera(uint32_t base) {
    return base==camera_base || base==camera_base+0xb0u || base==0x800d7010u || base==0x800d7010u+0xb0u || base==0x800da488u;
}
bool read_actor(uint32_t actor,ActorState& a) {
    if(!ram_ok(actor,0x44)) return false;
    a.actor=actor;
    a.mats=psx_mod_read_word(actor+0x3c);
    a.model=psx_mod_read_word(actor+0x40);
    if(!ram_ok(a.model,4) || !ram_ok(a.mats,0x20)) return false;
    a.joints=psx_mod_read_byte(a.model);
    if(a.joints<=0 || a.joints>max_joints || !ram_ok(a.mats,0x20u*a.joints)) return false;
    for(int j=0;j<a.joints;++j) {a.mat[j]=read_mat(a.mats+0x20u*j);a.dec[j].state=0;}
    return true;
}
void capture_state(InterpState& st) {
    // D52: the camera this frame is drawn from. Before, only the player's
    // camera was captured, so a game-owned view (security monitors) kept its
    // 30 fps steps in every redraw, and redraws of the newer and older frame
    // lists (D10H8) alternated between its two positions.
    read_camera(st.camera,composition_camera());
    st.has_pivot=late_pivot(st.pivot);
    st.faces=late_heading(st.heading);
    st.carried=view_carried_yaw();
    st.nactors=0;
    auto add=[&](uint32_t actor){
        for(int i=0;i<st.nactors;++i) if(st.actor[i].actor==actor) return;
        if(st.nactors<max_actors && read_actor(actor,st.actor[st.nactors])) ++st.nactors;
    };
    add(duke);
    for(int i=0;i<ndrawn;++i) add(drawn[i]);
    st.nposes=0;
    auto pose=[&](uint32_t obj){
        if(!ram_ok(obj,0x20) || st.nposes>=max_poses) return;
        for(int i=0;i<st.nposes;++i) if(st.pose[i].obj==obj) return;
        ObjectPose& o=st.pose[st.nposes++];
        o.obj=obj; o.yaw=psx_mod_read_half(obj+0x1c); o.pad=0;
        for(int i=0;i<3;++i) o.pos[i]=(int32_t)psx_mod_read_word(obj+4+4*i);
    };
    pose(duke); pose(psx_mod_read_word(duke+0x290)); pose(psx_mod_read_word(duke+0x17c));
    for(int i=0;i<ndrawn;++i) pose(drawn[i]);
    st.nparts=0;
    if(debris_blend_on())
        for(uint32_t r=psx_mod_read_word(0x800dd7f0u),k=0;r && k<1024 && st.nparts<max_parts-96;r=psx_mod_read_word(r),++k) {
            if(!ram_ok(r,0x50)) break;
            PartPose& o=st.part[st.nparts++];
            o.rec=r; o.gen=debris_particle_generation(r); o.pad=0;
            for(int i=0;i<3;++i) o.pos[i]=(int32_t)psx_mod_read_word(r+0x10+4*i);
            for(int i=0;i<3;++i) o.ang[i]=psx_mod_read_half(r+0x24+2*i);
        }
    if(round_blend)
        for(uint32_t i=0;i<96 && st.nparts<max_parts;++i) {
            const uint32_t r=pool_lo+0x60u*i;
            if(!(psx_mod_read_half(r)&1u) || !sprite_round(r)) continue;
            PartPose& o=st.part[st.nparts++];
            o.rec=r; o.gen=round_generation(r)|round_mark; o.pad=0;
            for(int k=0;k<3;++k) {o.pos[k]=(int32_t)psx_mod_read_word(r+4+4*k);o.ang[k]=0;}
        }
}

// Rotation part of a Q12 matrix to a unit quaternion and back (row major).
Quat to_quat(const double r[9]) {
    Quat q;
    const double tr=r[0]+r[4]+r[8];
    if(tr>0) {double s=std::sqrt(tr+1.0)*2; q={0.25*s,(r[7]-r[5])/s,(r[2]-r[6])/s,(r[3]-r[1])/s};}
    else if(r[0]>r[4] && r[0]>r[8]) {double s=std::sqrt(1.0+r[0]-r[4]-r[8])*2; q={(r[7]-r[5])/s,0.25*s,(r[1]+r[3])/s,(r[2]+r[6])/s};}
    else if(r[4]>r[8]) {double s=std::sqrt(1.0+r[4]-r[0]-r[8])*2; q={(r[2]-r[6])/s,(r[1]+r[3])/s,0.25*s,(r[5]+r[7])/s};}
    else {double s=std::sqrt(1.0+r[8]-r[0]-r[4])*2; q={(r[3]-r[1])/s,(r[2]+r[6])/s,(r[5]+r[7])/s,0.25*s};}
    const double n=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
    return {q.w/n,q.x/n,q.y/n,q.z/n};
}
void from_quat(const Quat& q,double r[9]) {
    const double w=q.w,x=q.x,y=q.y,z=q.z;
    r[0]=1-2*(y*y+z*z); r[1]=2*(x*y-z*w);   r[2]=2*(x*z+y*w);
    r[3]=2*(x*y+z*w);   r[4]=1-2*(x*x+z*z); r[5]=2*(y*z-x*w);
    r[6]=2*(x*z-y*w);   r[7]=2*(y*z+x*w);   r[8]=1-2*(x*x+y*y);
}
// Blend rotation (with per-column scale) and translation; false = discontinuity.
bool blend_rot(const int16_t a[9],const int16_t b[9],double alpha,int16_t out[9]) {
    double ra[9],rb[9],sa[3],sb[3];
    for(int c=0;c<3;++c) {
        sa[c]=std::sqrt((double)a[c]*a[c]+(double)a[3+c]*a[3+c]+(double)a[6+c]*a[6+c]);
        sb[c]=std::sqrt((double)b[c]*b[c]+(double)b[3+c]*b[3+c]+(double)b[6+c]*b[6+c]);
        if(sa[c]<256 || sb[c]<256) return false;
        for(int r=0;r<3;++r) {ra[3*r+c]=a[3*r+c]/sa[c];rb[3*r+c]=b[3*r+c]/sb[c];}
    }
    Quat qa=to_quat(ra),qb=to_quat(rb);
    double dot=qa.w*qb.w+qa.x*qb.x+qa.y*qb.y+qa.z*qb.z;
    if(dot<0) {qb={-qb.w,-qb.x,-qb.y,-qb.z};dot=-dot;}
    if(dot<0.5) return false;                    // over 120 degrees: a cut, not motion
    double wa=1-alpha,wb=alpha;
    if(dot<0.9995) {
        const double th=std::acos(std::min(dot,1.0)),st=std::sin(th);
        wa=std::sin((1-alpha)*th)/st; wb=std::sin(alpha*th)/st;
    }
    Quat q{wa*qa.w+wb*qb.w,wa*qa.x+wb*qb.x,wa*qa.y+wb*qb.y,wa*qa.z+wb*qb.z};
    const double n=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
    q={q.w/n,q.x/n,q.y/n,q.z/n};
    double r[9];from_quat(q,r);
    // Endpoint residuals (what the quaternion round trip loses of each Q12
    // matrix), added back by weight: the blend is then exact at alpha 0 and 1
    // and continuous with the real images on either side.
    double fa[9],fb[9];from_quat(qa,fa);from_quat(qb,fb);
    for(int c=0;c<3;++c) {
        const double sc=sa[c]+(sb[c]-sa[c])*alpha;
        for(int row=0;row<3;++row) {
            const int i=3*row+c;
            const double res=(1-alpha)*(a[i]-fa[i]*sa[c])+alpha*(b[i]-fb[i]*sb[c]);
            out[i]=(int16_t)std::lround(std::clamp(r[i]*sc+res,-32768.0,32767.0));
        }
    }
    return true;
}
// D17BF11: blend_rot split in two. The half that depends on one matrix only
// (column scales, unit quaternion, what the quaternion round trip loses) is
// computed once per captured matrix and kept with its frame; each present
// then pays only the slerp. The arithmetic is blend_rot's, operation for
// operation (no -march, no fast-math: the doubles are the same), so the
// output is the same halfwords; DNTTK_BLEND_CHECK runs both and compares.
// A negated quaternion gives the same from_quat matrix exactly (every term is
// a product of two components), so the residual of b does not depend on the
// sign blend_rot picks for it.
static_assert(sizeof(RotDec)<=136,"RotDec size");
bool decompose(const int16_t a[9],RotDec& d) {
    double ra[9];
    for(int c=0;c<3;++c) {
        d.s[c]=std::sqrt((double)a[c]*a[c]+(double)a[3+c]*a[3+c]+(double)a[6+c]*a[6+c]);
        if(d.s[c]<256) {d.state=2;return false;}
        for(int r=0;r<3;++r) ra[3*r+c]=a[3*r+c]/d.s[c];
    }
    d.q=to_quat(ra);
    double fa[9];from_quat(d.q,fa);
    for(int c=0;c<3;++c) for(int r=0;r<3;++r) {const int i=3*r+c;d.res[i]=a[i]-fa[i]*d.s[c];}
    d.state=1;
    return true;
}
uint64_t blend_decs=0,blend_dec_reuse=0,blend_checks=0,blend_diffs=0;
const RotDec* dec_of(const int16_t m[9],RotDec& d) {
    if(d.state==0) {decompose(m,d);++blend_decs;}
    else ++blend_dec_reuse;
    return d.state==1 ? &d : nullptr;
}
bool blend_dec(const RotDec& da,const RotDec& db,double alpha,int16_t out[9]) {
    const Quat qa=da.q; Quat qb=db.q;
    double dot=qa.w*qb.w+qa.x*qb.x+qa.y*qb.y+qa.z*qb.z;
    if(dot<0) {qb={-qb.w,-qb.x,-qb.y,-qb.z};dot=-dot;}
    if(dot<0.5) return false;
    double wa=1-alpha,wb=alpha;
    if(dot<0.9995) {
        const double th=std::acos(std::min(dot,1.0)),st=std::sin(th);
        wa=std::sin((1-alpha)*th)/st; wb=std::sin(alpha*th)/st;
    }
    Quat q{wa*qa.w+wb*qb.w,wa*qa.x+wb*qb.x,wa*qa.y+wb*qb.y,wa*qa.z+wb*qb.z};
    const double n=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
    q={q.w/n,q.x/n,q.y/n,q.z/n};
    double r[9];from_quat(q,r);
    for(int c=0;c<3;++c) {
        const double sc=da.s[c]+(db.s[c]-da.s[c])*alpha;
        for(int row=0;row<3;++row) {
            const int i=3*row+c;
            const double res=(1-alpha)*da.res[i]+alpha*db.res[i];
            out[i]=(int16_t)std::lround(std::clamp(r[i]*sc+res,-32768.0,32767.0));
        }
    }
    return true;
}
// DNTTK_BLEND_CACHE=0: blend_rot at every present (the path before D17BF11).
// DNTTK_BLEND_CHECK=1: both, every output compared; a summary every 200,000
// blends and at exit. DNTTK_BLEND_FAULT=1 (negative control) flips the
// cached result's low bit on every 997th blend so the check must report it.
const bool blend_cache_on=[]{const char* e=std::getenv("DNTTK_BLEND_CACHE");return !(e && e[0]=='0' && !e[1]);}();
const bool blend_check=[]{const char* e=std::getenv("DNTTK_BLEND_CHECK");return e && e[0]=='1';}();
const bool blend_fault=[]{const char* e=std::getenv("DNTTK_BLEND_FAULT");return e && e[0]=='1';}();
void blend_check_report(const char* when) {
    std::fprintf(stderr,"[TTK blend check] %s: %llu compared, %llu differing; decompositions %llu made, %llu reused\n",when,
        (unsigned long long)blend_checks,(unsigned long long)blend_diffs,(unsigned long long)blend_decs,(unsigned long long)blend_dec_reuse);
}
// One joint: m0 (cache d0) toward m1 (cache d1). Same result as blend_rot.
bool blend_joint(const int16_t m0[9],RotDec& d0,const int16_t m1[9],RotDec& d1,double alpha,int16_t out[9]) {
    if(!blend_cache_on) return blend_rot(m0,m1,alpha,out);
    const RotDec* a=dec_of(m0,d0); const RotDec* b=a ? dec_of(m1,d1) : nullptr;
    bool ok=a && b && blend_dec(*a,*b,alpha,out);
    if(blend_check) {
        static bool hooked=[]{std::atexit([]{blend_check_report("exit");});return true;}();(void)hooked;
        int16_t ref[9]; std::memcpy(ref,out,sizeof ref);
        const bool rok=blend_rot(m0,m1,alpha,ref);
        if(blend_fault && ok && blend_checks%997==0) out[0]^=1;
        bool same=rok==ok && (!ok || std::memcmp(ref,out,sizeof ref)==0);
        if(!same && blend_diffs<20) std::fprintf(stderr,"[TTK blend check] differ: alpha=%.9f ok %d/%d out0 %d ref0 %d\n",alpha,(int)ok,(int)rok,out[0],ref[0]);
        blend_diffs+=!same;
        if(++blend_checks%200000==0) blend_check_report("progress");
        if(blend_fault) {std::memcpy(out,ref,sizeof ref);ok=rok;}
    }
    return ok;
}
int32_t lerp_i(int32_t a,int32_t b,double alpha) {return (int32_t)std::lround(a+(double)(b-a)*alpha);}
// D10H8: past the newest pose (alpha > 1) a position runs on at the speed
// both of the last two game steps agree on (minmod, per axis): steady motion
// continues, while a stop, a reversal or a one-step jump (a stair step, a
// collision push-out) holds at the newest pose instead of overshooting.
// Rotations hold at the newest pose. ext_ms is the time past it.
struct Extrap {bool on=false; double ext_ms=0, sab=1, sza=1;} extrap;
int32_t lerp_x(int32_t a,int32_t b,double alpha,const int32_t* z) {
    if(alpha<=1.0) return lerp_i(a,b,alpha);
    if(!extrap.on || !z) return b;
    const double v1=(double)(b-a)/extrap.sab, v0=(double)(a-*z)/extrap.sza;
    const double v=v1*v0<=0 ? 0.0 : std::fabs(v1)<std::fabs(v0) ? v1 : v0;
    return (int32_t)std::lround(b+v*extrap.ext_ms);
}
// The view matrix (camera +0x20) is the camera rotation with its rows scaled
// (row 0 by the horizontal aspect, 1.6). Blend it as a rotation with row
// scales: lerping its elements made in-between views skew and shrink, and the
// first-person weapon (placed from the slerped rotation +0) drifted against it.
bool blend_view(const int16_t a[9],const int16_t b[9],double alpha,int16_t out[9]) {
    double ra[9],rb[9],sa[3],sb[3];
    for(int r=0;r<3;++r) {
        sa[r]=std::sqrt((double)a[3*r]*a[3*r]+(double)a[3*r+1]*a[3*r+1]+(double)a[3*r+2]*a[3*r+2]);
        sb[r]=std::sqrt((double)b[3*r]*b[3*r]+(double)b[3*r+1]*b[3*r+1]+(double)b[3*r+2]*b[3*r+2]);
        if(sa[r]<256 || sb[r]<256) return false;
        for(int c=0;c<3;++c) {ra[3*r+c]=a[3*r+c]/sa[r];rb[3*r+c]=b[3*r+c]/sb[r];}
    }
    Quat qa=to_quat(ra),qb=to_quat(rb);
    double dot=qa.w*qb.w+qa.x*qb.x+qa.y*qb.y+qa.z*qb.z;
    if(dot<0) {qb={-qb.w,-qb.x,-qb.y,-qb.z};dot=-dot;}
    if(dot<0.5) return false;
    double wa=1-alpha,wb=alpha;
    if(dot<0.9995) {
        const double th=std::acos(std::min(dot,1.0)),st=std::sin(th);
        wa=std::sin((1-alpha)*th)/st; wb=std::sin(alpha*th)/st;
    }
    Quat q{wa*qa.w+wb*qb.w,wa*qa.x+wb*qb.x,wa*qa.y+wb*qb.y,wa*qa.z+wb*qb.z};
    const double n=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
    q={q.w/n,q.x/n,q.y/n,q.z/n};
    double m[9];from_quat(q,m);
    double fa[9],fb[9];from_quat(qa,fa);from_quat(qb,fb);   // endpoint residuals, as blend_rot
    for(int r=0;r<3;++r) {
        const double sc=sa[r]+(sb[r]-sa[r])*alpha;
        for(int c=0;c<3;++c) {
            const int i=3*r+c;
            const double res=(1-alpha)*(a[i]-fa[i]*sa[r])+alpha*(b[i]-fb[i]*sb[r]);
            out[i]=(int16_t)std::lround(std::clamp(m[i]*sc+res,-32768.0,32767.0));
        }
    }
    return true;
}

// One published game frame.
struct Frame {
    uint64_t serial=0, flips=0;
    double time_ms=0; // pose time on the host presentation clock
    int slot=-1;
    bool valid=false;
    int jobs[max_jobs];      // worker job, -1 when not submitted yet or released
    float alpha[max_jobs];
    bool failed[max_jobs];
    bool submitted[max_jobs];
    double look_time[max_jobs]; // host clock ms used for this camera sample
    float late_yaw[max_jobs];   // diagnostic: late view yaw used (degrees), 999 none
    int16_t logo_shown[max_jobs]; // D17U2 diagnostic: the loading logo angle a redraw shows
    double target[max_jobs];    // late camera: the present (ms) this redraw is for
    double submit_ms[max_jobs]; // late camera: when it was submitted (ms), 0 once seen ready
    // D10G3: the camera this redraw shows (eye, forward x4096) when the late
    // view owned it; the shot reads it once the redraw is presented.
    bool view_ok[max_jobs];
    double view_eye[max_jobs][3], view_fwd[max_jobs][3];
    int16_t view_rot[max_jobs][9];   // D49F: the whole view rotation (rows)
    int njobs=0;
    InterpState state;
    uint8_t render[16384];  // modern_controls draw-time state (render_state_save; D41M: 16 KB with the lamp levels)
    NearClipFrameState near{};   // near clip frame accounting at composition entry
    // Transforms the live composition loaded through 0x800292a0 (camera,
    // matrix), keyed by drawn object and call index within its draw.
    struct Xf {uint32_t obj; uint16_t seq, pad; Mat m;};
    static constexpr int max_xf=512;
    Xf xf[max_xf];
    mutable RotDec xf_dec[max_xf];   // D17BF11
    int nxf=0;
    bool xf_done=false;
    bool frontend=false;   // D17T: a frontend image (no mouse look, longer interval)
    bool loading=false;    // D17U: a loading screen image (also frontend: game-owned view)
    bool vista=false;      // D19AM: drawn while a title vista scene ran
    uint16_t logo=0;       // D17U: logo angle this image shows
    uint32_t menu=0;       // D19C: frontend state and cursor (diagnostic)
    bool menu_mode=false;  // D19E: captured in game mode 0 (frontend menus can be drawn)
    uint32_t shows[max_jobs]; // D19C: menu signature of the image each redraw is drawn from
    uint32_t menu_rev=0;      // D19B: our menu page revision drawn into this image (diagnostic)
    uint32_t shows_rev[max_jobs]; // D19B: the revision each redraw shows
    FlashState flash;      // D39B: the screen flash at composition
    bool night_vision=false;   // D08A44: the Duke 3D night-vision look at composition
    uint32_t duke_word=0;  // D39E trace: Duke's word 0 at composition (bit 0x20000 frozen)
};
Frame frames[slots];
extern double late_lead_ms;
// D17T: the world delay when the newest image is a frontend one, else 0.
double newest_frontend() {
    const Frame* n=nullptr;
    for(const auto& f:frames) if(f.valid && (!n || f.serial>n->serial)) n=&f;
    if(!n || !n->frontend) return 0.0;
    static const double fixed=[]{const char* e=std::getenv("DNTTK_FRONTEND_DELAY_MS");return e?std::clamp(std::atof(e),60.0,250.0):0.0;}();
    const double interval=n->loading ? loading_interval_ms : frontend_interval_ms;
    return fixed>0.0 ? fixed : std::clamp(interval+late_lead_ms+8.0,90.0,200.0);
}
double response_slack=0,response_pose_lag=0,response_oldest_age=0;
uint64_t response_future_evictions=0;
uint64_t serial=0;
uint64_t captures=0,publishes=0,submits=0,presented=0,reused=0,no_job=0,failures=0;

// Parameters shipped with a job (worker side reads them).
struct Params {
    uint32_t magic;
    float alpha;
    uint32_t flags;          // 1 = camera fields present, 4 = loading image (logo angle), 8 = body camera, 16 = D49 beams follow the view, 32 = D49C beam animation (beam_t), 64 = D49E bolts at the barrel, 256 = D20L vista camera (Duke left out), 512 = D17U2 our loading logo (the game's left out), 1024 = D10I third-person body camera
    uint32_t nmats;          // matrix patches following the header
    CameraState camera;
    uint32_t render_len;     // draw-time host state after the patches
    uint32_t nxf;            // transform substitutions after the render state
    NearClipFrameState near; // D17A: the live frame's near clip accounting
    int32_t logo;            // D17U: logo angle to show (flag 4)
    int16_t body_rot[9],body_view[9]; // D14H: Duke's own draw (flags 8, 1024)
    double body_turn,body_pivot[3];   // D10I: Duke turned by this about the pivot (flag 1024)
    uint64_t serial;         // D17AY: base frame (present trace)
    float beam_t;            // D49C: redraw time in game frames past the drawn frame's list (flag 32)
    uint32_t nposes;         // D17AY: in-between object poses
    ObjectPose pose[max_poses];
    // D53A (flag 128): a security camera feed, drawn through the alternate
    // camera of player feed_player as it was when the player last watched it.
    uint32_t feed_player;
    uint8_t feed_cam[security_feed_camera_bytes];
    uint32_t nparts;         // D23AS: particle in-betweens after the transforms
};
struct MatPatch {uint32_t addr; Mat mat;};
constexpr uint32_t params_max=60000;
uint64_t game_camera_blends=0;   // D52: in-betweens of a game-owned camera
std::atomic<bool> vista_on{false};   // D20L: the vista camera is set (vista_set)
PSX_RL uint64_t blended_poses=0,blended_mats=0,skipped_actors=0,camera_cuts=0,pending_flips=0,blended_xf=0,skipped_objects=0,substituted=0,sub_misses=0;
PSX_RL_COPY(blended_poses) PSX_RL_COPY(blended_mats) PSX_RL_COPY(skipped_actors) PSX_RL_COPY(camera_cuts)
PSX_RL_COPY(pending_flips) PSX_RL_COPY(blended_xf) PSX_RL_COPY(skipped_objects) PSX_RL_COPY(substituted)
PSX_RL_COPY(sub_misses)
Frame* rec_frame=nullptr;      // live frame whose transforms are being recorded
PSX_RL uint32_t xf_obj=0; PSX_RL_COPY(xf_obj)
PSX_RL uint16_t xf_seq=0;
PSX_RL_COPY(xf_seq)
PSX_RL uint32_t scratch=0;            // mod memory ring for substituted matrices
PSX_RL_COPY(scratch)
constexpr int scratch_n=64;

// Build the job parameters for base frame a toward frame b at alpha.
uint32_t build_params(const InterpState& a,const InterpState& b,double alpha,uint8_t* out,const InterpState* z=nullptr) {
    Params p{};
    p.magic=0x54544b32u;
    p.alpha=(float)alpha;
    const double ar=std::min(alpha,1.0);   // D10H8: rotations hold past the newest pose
    // Camera: a jump in the anchor (cut, teleport) keeps the base camera.
    CameraState c=a.camera;
    long dx=(long)b.camera.anchor[0]-a.camera.anchor[0],dy=(long)b.camera.anchor[1]-a.camera.anchor[1],dz=(long)b.camera.anchor[2]-a.camera.anchor[2];
    // D52: a switch between the player's and a game-owned camera is a cut.
    const bool cut=dx*dx+dy*dy+dz*dz>(long)2048*2048 || a.camera.base!=b.camera.base;
    if(!cut && blend_rot(a.camera.rot,b.camera.rot,ar,c.rot)) {
        for(int i=0;i<3;++i) c.anchor[i]=lerp_x(a.camera.anchor[i],b.camera.anchor[i],alpha,z?&z->camera.anchor[i]:nullptr);
        c.distance=(int16_t)lerp_i(a.camera.distance,b.camera.distance,ar);
        // Through a doorway the in-between eye's room is found in the worker
        // by the game's own portal walk (flag 2); until then keep the base room.
        c.room=a.camera.room;
        // Developer check DNTTK_ROOM_WALK=always|off.
        static const int walk_mode=[]{const char* t=std::getenv("DNTTK_ROOM_WALK");return !t?1:(!std::strcmp(t,"always")||!std::strcmp(t,"probe"))?2:!std::strcmp(t,"off")?0:1;}();
        // D52: the walk starts from Duke, so only for the player's camera.
        if(a.camera.base==camera_base && (walk_mode==2 || (walk_mode==1 && a.camera.room!=b.camera.room))) p.flags|=2;
        if(walk_mode==0) c.room=alpha<0.5 ? a.camera.room : b.camera.room;
        if(!blend_view(a.camera.view,b.camera.view,ar,c.view))
            for(int i=0;i<9;++i) c.view[i]=(int16_t)lerp_i(a.camera.view[i],b.camera.view[i],ar);
        for(int i=0;i<3;++i) c.view_t[i]=lerp_x(a.camera.view_t[i],b.camera.view_t[i],alpha,z?&z->camera.view_t[i]:nullptr);
        for(int i=0;i<3;++i) c.pos[i]=lerp_x(a.camera.pos[i],b.camera.pos[i],alpha,z?&z->camera.pos[i]:nullptr);
        p.camera=c;
        p.flags|=1;
        game_camera_blends+=c.base!=camera_base;
    } else {
        ++camera_cuts;
        // D20L: the vista holds through a cut too (apply_vista sets the rest).
        if(vista_on.load(std::memory_order_relaxed)) p.camera=c;
    }
    // D17AY: objects present in both frames; a jump (teleport, respawn,
    // reused slot) keeps the base pose.
    for(int i=0;i<a.nposes && p.nposes<(uint32_t)max_poses;++i) {
        const ObjectPose& x=a.pose[i];
        const ObjectPose* y=nullptr;
        for(int k=0;k<b.nposes;++k) if(b.pose[k].obj==x.obj) {y=&b.pose[k];break;}
        ObjectPose o=x;
        if(y) {
            long dx=(long)y->pos[0]-x.pos[0],dy=(long)y->pos[1]-x.pos[1],dz=(long)y->pos[2]-x.pos[2];
            if(dx*dx+dy*dy+dz*dz<=(long)1536*1536) {
                const ObjectPose* w=nullptr;
                if(z && alpha>1.0) for(int k=0;k<z->nposes;++k) if(z->pose[k].obj==x.obj) {w=&z->pose[k];break;}
                for(int k=0;k<3;++k) o.pos[k]=lerp_x(x.pos[k],y->pos[k],alpha,w?&w->pos[k]:nullptr);
                const int turn=(((int)(y->yaw&0xfff)-(int)(x.yaw&0xfff)+2048)%4096+4096)%4096-2048;
                o.yaw=(uint16_t)((x.yaw&0xf000)|(((int)(x.yaw&0xfff)+(int)std::lround(turn*ar))&0xfff));
                ++blended_poses;
            }
        }
        p.pose[p.nposes++]=o;
    }
    uint32_t used=sizeof(Params);
    for(int i=0;i<a.nactors;++i) {
        const ActorState& x=a.actor[i];
        const ActorState* y=nullptr;
        for(int k=0;k<b.nactors;++k) if(b.actor[k].actor==x.actor) {y=&b.actor[k];break;}
        if(!y || y->mats!=x.mats || y->model!=x.model || y->joints!=x.joints) {++skipped_actors;continue;}
        MatPatch patch[max_joints];
        bool ok=true;
        const ActorState* w=nullptr;
        if(z && alpha>1.0) for(int k=0;k<z->nactors;++k) if(z->actor[k].actor==x.actor && z->actor[k].mats==x.mats && z->actor[k].joints==x.joints) {w=&z->actor[k];break;}
        for(int j=0;j<x.joints && ok;++j) {
            const Mat& m0=x.mat[j];const Mat& m1=y->mat[j];
            long tx=(long)m1.t[0]-m0.t[0],ty=(long)m1.t[1]-m0.t[1],tz=(long)m1.t[2]-m0.t[2];
            if(tx*tx+ty*ty+tz*tz>(long)1536*1536) {ok=false;break;}
            patch[j].addr=x.mats+0x20u*j;
            patch[j].mat=m0;
            if(!blend_joint(m0.m,x.dec[j],m1.m,y->dec[j],ar,patch[j].mat.m)) {ok=false;break;}
            for(int k=0;k<3;++k) patch[j].mat.t[k]=lerp_x(m0.t[k],m1.t[k],alpha,w?&w->mat[j].t[k]:nullptr);
        }
        if(!ok) {++skipped_actors;continue;}
        const uint32_t bytes=sizeof(MatPatch)*(uint32_t)x.joints;
        if(used+bytes>params_max) break;
        std::memcpy(out+used,patch,bytes);
        used+=bytes;
        p.nmats+=(uint32_t)x.joints;
        blended_mats+=(uint32_t)x.joints;
    }
    std::memcpy(out,&p,sizeof p);
    return used;
}
// Interpolated transforms for every object (except Duke, whose joint
// matrices are patched in RAM) drawn with the same call count in both frames.
uint32_t append_xf(const Frame& a,const Frame& b,double alpha,uint8_t* out,uint32_t used,const Frame* z=nullptr) {
    Params p; std::memcpy(&p,out,sizeof p);
    const double ar=std::min(alpha,1.0);
    int i=0;
    while(i<a.nxf) {
        const uint32_t obj=a.xf[i].obj;
        int n=0; while(i+n<a.nxf && a.xf[i+n].obj==obj) ++n;
        int j=-1;
        for(int k=0;k<b.nxf;++k) if(b.xf[k].obj==obj) {j=k;break;}
        int nb=0; if(j>=0) while(j+nb<b.nxf && b.xf[j+nb].obj==obj) ++nb;
        bool ok=j>=0 && nb==n && obj!=duke;
        int jz=-1;   // D10H8: the same object two frames back (extrapolation)
        if(ok && z && alpha>1.0) {
            for(int k=0;k<z->nxf;++k) if(z->xf[k].obj==obj) {jz=k;break;}
            int nz=0; if(jz>=0) while(jz+nz<z->nxf && z->xf[jz+nz].obj==obj) ++nz;
            if(nz!=n) jz=-1;
        }
        Frame::Xf blend[Frame::max_xf];
        for(int k=0;k<n && ok;++k) {
            const Mat& m0=a.xf[i+k].m; const Mat& m1=b.xf[j+k].m;
            long tx=(long)m1.t[0]-m0.t[0],ty=(long)m1.t[1]-m0.t[1],tz=(long)m1.t[2]-m0.t[2];
            const uint16_t ga=a.xf[i+k].pad,gb=b.xf[j+k].pad;
            if(ga!=gb) {ok=false;break;}   // D23BA: another round in the same record
            const long gate=ga ? round_gate : step_gate;
            if(tx*tx+ty*ty+tz*tz>gate*gate) {ok=false;break;}
            if(ga) round_xf_count(tx*tx+ty*ty+tz*tz>step_gate*step_gate);
            blend[k]=a.xf[i+k];
            if(!blend_joint(m0.m,a.xf_dec[i+k],m1.m,b.xf_dec[j+k],ar,blend[k].m.m)) {ok=false;break;}
            for(int c=0;c<3;++c) blend[k].m.t[c]=lerp_x(m0.t[c],m1.t[c],alpha,jz>=0?&z->xf[jz+k].m.t[c]:nullptr);
        }
        if(ok && used+n*sizeof(Frame::Xf)<=params_max) {
            std::memcpy(out+used,blend,n*sizeof(Frame::Xf));
            used+=n*(uint32_t)sizeof(Frame::Xf); p.nxf+=(uint32_t)n; blended_xf+=(uint64_t)n;
        } else if(obj!=duke) {
            ++skipped_objects;
            static const bool xf_trace=std::getenv("DNTTK_XF_TRACE")!=nullptr;   // developer trace (D08A58)
            if(xf_trace) std::fprintf(stderr,"[xf-skip] obj=%08x n=%d nb=%d j=%d\n",obj,n,nb,j);
        }
        i+=n;
    }
    std::memcpy(out,&p,sizeof p);
    return used;
}
// D23AS: in-between particles for a redraw from base toward next (either
// image may be the drawn one: records are matched by address and generation).
uint64_t blended_parts=0;
uint32_t append_parts(const InterpState& a,const InterpState& b,double alpha,uint8_t* out,uint32_t used,const InterpState* z=nullptr) {
    Params p; std::memcpy(&p,out,sizeof p);
    p.nparts=0;
    if(a.nparts && b.nparts) {
        const double ar=std::min(alpha,1.0);
        std::unordered_map<uint64_t,int> in_b,in_z;
        in_b.reserve(b.nparts*2);
        for(int k=0;k<b.nparts;++k) in_b[(uint64_t)b.part[k].rec<<32|b.part[k].gen]=k;
        if(z && alpha>1.0) for(int k=0;k<z->nparts;++k) in_z[(uint64_t)z->part[k].rec<<32|z->part[k].gen]=k;
        for(int i=0;i<a.nparts && used+sizeof(PartPose)<=params_max;++i) {
            const PartPose& x=a.part[i];
            const uint64_t key=(uint64_t)x.rec<<32|x.gen;
            const auto it=in_b.find(key);
            if(it==in_b.end()) continue;
            const PartPose& y=b.part[it->second];
            const long dx=(long)y.pos[0]-x.pos[0],dy=(long)y.pos[1]-x.pos[1],dz=(long)y.pos[2]-x.pos[2];
            const long gate=(x.gen&round_mark) ? round_gate : step_gate;   // D23BA: rounds by generation
            if(dx*dx+dy*dy+dz*dz>gate*gate) continue;
            const auto iz=in_z.find(key);
            const PartPose* w=iz==in_z.end() ? nullptr : &z->part[iz->second];
            PartPose o=x;
            for(int c=0;c<3;++c) o.pos[c]=lerp_x(x.pos[c],y.pos[c],alpha,w?&w->pos[c]:nullptr);
            for(int c=0;c<3;++c) {
                const int turn=(((int)(y.ang[c]&0xfff)-(int)(x.ang[c]&0xfff)+2048)%4096+4096)%4096-2048;
                o.ang[c]=(uint16_t)(x.ang[c]+(int)std::lround(turn*ar));
            }
            std::memcpy(out+used,&o,sizeof o); used+=(uint32_t)sizeof o; ++p.nparts;
        }
        blended_parts+=p.nparts;
    }
    std::memcpy(out,&p,sizeof p);
    return used;
}
uint32_t append_render(const Frame& base,uint8_t* out,uint32_t used) {
    const uint32_t n=(uint32_t)render_state_size();
    if(n>sizeof base.render || used+n>params_max) return used;
    std::memcpy(out+used,base.render,n);
    Params p; std::memcpy(&p,out,sizeof p); p.render_len=n; std::memcpy(out,&p,sizeof p);
    return used+n;
}

extern "C" double psx_replay_auto_cap(void);   // render_thread.c
extern "C" int psx_placement_active(void);     // render_thread.c (D23Y4/D23Y6)
// D23W: AUTO or DISPLAY capped at 60 by the CPUs (2 or fewer physical cores,
// or fewer than 4 CPUs) is the original presentation, as a 60 launch: no
// replay and no redraw workers. On a 2-core i7-5600U replay at 60 slowed the
// game itself to about 33 frames a second (DISPLAY on its 60 Hz panel: 17-56,
// with underruns); the original path held 60 with the emulation thread at
// about 63%. A fixed number is never changed.
// D23AG: every FRAME RATE number counts new pictures a second. The original
// presentation (no redraws: the game's own images, about 30 a second, each
// shown twice at 60 Hz) is its own value, "original" (before D23AG it was
// "60"); 60 is now redraws at 60 new pictures a second. original_rate is
// only this file's sentinel and never reaches the framework.
constexpr int32_t original_rate=-3;
int32_t launch_rate(int32_t hz) {return (hz==-2 || hz==0) && psx_replay_auto_cap()<=60.0 ? original_rate : hz;}
int32_t parse_rate(const char* text) {
    if(!text || !*text || !std::strcmp(text,"auto")) return -2;
    if(!std::strcmp(text,"original")) return original_rate;
    if(!std::strcmp(text,"display")) return 0;
    if(!std::strcmp(text,"unlimited")) return -1;
    char* end=nullptr;
    const long v=std::strtol(text,&end,10);
    if(end && !*end && v>=30 && v<=1000) return (int32_t)v;
    return original_rate;
}

Frame* frame_by_serial(uint64_t s) {
    for(auto& f:frames) if(f.valid && f.serial==s) return &f;
    return nullptr;
}

bool late_camera();
// Continuous presentation: interpolate timestamped pose samples,
// never predict which VRAM band the next VBlank will expose.
bool continuous_timeline() {
    static const bool on=[]{const char* e=std::getenv("DNTTK_PRESENT_TIMELINE");return !(e && e[0]=='0');}();
    return on && late_camera();
}
double newest_frontend();
// D10H5: gameplay world delay, adaptive. A present at t shows the world at
// t - delay, interpolated between frames n-1 and n, so the pair must be
// complete (frame n composed) when its redraw is submitted, a lead before t:
// delay >= (n ready - n-1 pose time) + lead. world_delay_ms follows the p99
// of that pair age over the last 128 frames (about 4 s) plus the lead and
// half a present (50..90 ms; 90 was the fixed value), slewed so the world clock
// only runs 10% slower or 3% faster, never jumps. DNTTK_WORLD_DELAY_MS
// fixes it (50..130).
double world_delay_ms=90.0;
bool world_delay_fixed=false;
double pair_age_samples[128]{}; unsigned pair_age_count=0;
double pair_age_p99=0, world_delay_wanted=90.0;
uint64_t timeline_starved=0, timeline_presents=0;
// D10H7 diagnostics, gameplay submits (last 1024): the actual lead
// (target - submit) and the delay the submit needed (target - newest
// complete pose; starved when the world delay is below it).
double submit_ahead_samples[1024]{}, submit_need_samples[1024]{}; unsigned submit_sample_count=0;
// D10H7: submits are never early (target - submit <= lead; the provider
// ticks about once per present), so the present term is tail margin on the
// p99 estimate, not submit granularity. Half a present kept starved presents
// at the D10H5 level (0.03%, none at 0); DNTTK_WORLD_DELAY_MARGIN scales it
// (1 = D10H5, 0 = no margin: 0.12% starved).
double world_delay_margin_scale=0.5;
// D10H8: first-person world draw on the present timeline (gameplay only;
// third person keeps pair). Default newer: the newer frame's display list
// (its new hits, smoke, HUD and weapon frame appear one game frame sooner),
// with the same blended poses as the pair, like EDuke32 drawing its newest
// sprites at interpolated positions. DNTTK_WORLD_DRAW=pair is the D10H5/D10H7
// draw (the older list); step draws the newest complete frame unblended
// (moving things step at the game rate). DNTTK_WORLD_EXTRAP_MS (default 16,
// 0..50) lets the world time run that far past the newest pose (positions
// limited by lerp_x) and lowers the delay target by the same amount.
int world_draw=-1;          // 0 pair, 1 newer, 2 step
double world_extrap_ms=0;
uint64_t timeline_extrapolated=0;
double world_delay_pair=90.0;   // the D10H5 target without extrapolation
void world_draw_init();
// First person only (third person keeps the D10H5 pair blend).
double world_fp_extrap() {world_draw_init(); return world_draw>=1 && late_fp_blend()>=0.999 ? world_extrap_ms : 0.0;}
// The extrapolation a present may use: what the world delay is below the
// pair-only target, at most the setting, so after a switch to third person
// the world does not hold while the delay slews back up.
double world_extrap_allow() {
    world_draw_init();
    if(world_draw<1) return 0.0;
    if(world_delay_fixed) return world_fp_extrap();
    return std::clamp(world_delay_pair-world_delay_ms,0.0,world_extrap_ms);
}
void world_draw_init() {
    if(world_draw>=0) return;
    world_draw=1;
    if(const char* e=std::getenv("DNTTK_WORLD_DRAW")) world_draw=!std::strcmp(e,"pair")?0:!std::strcmp(e,"step")?2:1;
    world_extrap_ms=16.0;
    if(const char* e=std::getenv("DNTTK_WORLD_EXTRAP_MS")) world_extrap_ms=std::clamp(std::atof(e),0.0,50.0);
    if(world_draw==2) world_extrap_ms=0;
}
void note_submit(double ahead,double need) {
    submit_ahead_samples[submit_sample_count%1024]=ahead;
    submit_need_samples[submit_sample_count++%1024]=need;
}
double sample_pct(const double* v,unsigned count,int pct) {
    const unsigned n=std::min(count,1024u);
    if(!n) return 0;
    static double sorted[1024];std::copy(v,v+n,sorted);std::sort(sorted,sorted+n);
    return sorted[(n-1)*pct/1000];
}
void note_pair_age(double ms) {
    pair_age_samples[pair_age_count++%128]=std::clamp(ms,0.0,200.0);
    const unsigned n=std::min(pair_age_count,128u);
    double sorted[128];std::copy(pair_age_samples,pair_age_samples+n,sorted);
    std::sort(sorted,sorted+n);
    pair_age_p99=sorted[(n-1)*99/100];
}
void update_world_delay(double now_ms,double period_ms) {
    static double last=0;
    const double dt=last ? std::clamp(now_ms-last,0.0,50.0) : 0.0;
    last=now_ms;
    if(world_delay_fixed || pair_age_count<8) return;
    world_draw_init();
    world_delay_pair=std::clamp(pair_age_p99+late_lead_ms+period_ms*world_delay_margin_scale,50.0,90.0);
    world_delay_wanted=world_delay_pair-world_fp_extrap();
    world_delay_ms+=std::clamp(world_delay_wanted-world_delay_ms,-dt*0.03,dt*0.10);
}
double timeline_delay() {
    static const bool init=[]{
        if(const char* e=std::getenv("DNTTK_WORLD_DELAY_MS")) {world_delay_ms=std::clamp(std::atof(e),50.0,130.0);world_delay_fixed=true;}
        if(const char* e=std::getenv("DNTTK_WORLD_DELAY_MARGIN")) world_delay_margin_scale=std::clamp(std::atof(e),0.0,2.0);
        return true;}();
    (void)init;
    // D17T: frontend images are 6 fields apart. The pair around a present
    // must be complete (the next image composed and its redraw submitted a
    // lead before the present), so the delay covers one interval plus the
    // lead and a margin: about 130 ms instead of 90.
    const double fe=newest_frontend();
    return fe>0.0 ? fe : world_delay_ms;
}
bool pair_starved=false;   // the last timeline_pair: world time past its pair
double pair_end_ms=0;      // the last timeline_pair: newest complete pose time
Frame* timeline_pair(double present_ms, Frame*& next, double& alpha) {
    const double world_ms=present_ms-timeline_delay();
    Frame* best=nullptr; Frame* oldest=nullptr;
    next=nullptr; pair_end_ms=-1e30;
    for(auto& f:frames) if(f.valid && f.xf_done) {
        Frame* n=frame_by_serial(f.serial+1);
        if(!n || !n->xf_done || n->time_ms<=f.time_ms) continue;
        pair_end_ms=std::max(pair_end_ms,n->time_ms);
        if(!oldest || f.time_ms<oldest->time_ms) oldest=&f;
        if(f.time_ms<=world_ms && (!best || f.time_ms>best->time_ms)) best=&f;
    }
    if(!best) best=oldest;
    if(!best) return nullptr;
    world_draw_init();
    next=frame_by_serial(best->serial+1);
    const bool game=!best->frontend && !next->frontend;
    if(game && world_draw==2) {
        // D10H8 step: the newest complete frame, as it is.
        for(auto& f:frames) if(f.valid && f.xf_done) {
            Frame* n=frame_by_serial(f.serial+1);
            if(n && n->xf_done && n->time_ms>next->time_ms && !n->frontend) {best=&f;next=n;}
        }
        pair_starved=false;alpha=1.0;
        return best;
    }
    const double extrap=game ? world_extrap_allow() : 0.0;
    const double span=next->time_ms-best->time_ms;
    pair_starved=world_ms>next->time_ms+extrap;
    alpha=std::clamp((world_ms-best->time_ms)/span,0.0,1.0+extrap/span);
    return best;
}
bool timeline_clock_reset=true;
void reset_timeline(bool keep_shown=false);
void feed_forget(uint64_t serial);   // D53A
void feed_capture(const Frame& f);
void release_jobs(Frame& f) {
    for(int i=0;i<f.njobs;++i) if(f.jobs[i]>=0) psx_mod_replay_release(f.jobs[i]);
    f.njobs=0;
}
bool late_camera();
extern int pace_div;
int submit_job(Frame& base,const Frame& next,double alpha,bool late,double look_ms=-1);

// Queue redraws of the previous frame (the image the player sees next),
// blended toward the frame just captured.
uint8_t param_buffer[params_max];
bool interp_off=false;   // DNTTK_REPLAY_TEST=alpha0 / interp_off: plain redraws
bool interp_full=false;  // DNTTK_REPLAY_TEST=alpha1: redraw fully at the next frame
// One in-between per display refresh of a 30 fps game frame: 120 Hz -> 3,
// 144/165 -> 4, 180 -> 5, 240 -> 7. The redraw budget grows with it; the
// slack floor still keeps every redraw out of the time the game needs.
void update_steps() {
    if(steps_fixed) return;
    double hz=target_hz>0 ? (double)target_hz : seen_hz;
    if(hz<=0.0) return;
    // Late camera pacing presents every pace_div-th refresh: plan one
    // in-between per present. Planned per refresh, only the first third (or
    // half) of a frame's in-betweens were ever shown, so moving things went
    // 0 to 0.33 of the way and then jumped (2026-10-02 dancer "pop").
    // seen_hz already includes the runtime divisor (display/Unlimited).
    if(late_camera() && target_hz>0) hz/=pace_div;
    // In-betweens per game frame from the measured frame interval: at 20 fps
    // (busy scenes) 180 Hz shows nine images per game frame, not six.
    steps=std::clamp((int)std::lround(hz*seen_interval)-1,1,max_steps);
    // Late camera: one more redraw per game frame (alpha 0) and none of the
    // presents is a free real image, so the cap is higher; the slack floor and
    // the next-present check still keep redraws out of the game's own time.
    const int jobs=steps+(late_camera()?1:0);
    if(!budget_fixed) budget_ms=std::min(1.2+0.6*jobs*(2.0/59.94)/seen_interval,late_camera()?8.0:4.0);
}
struct QueueEntry {uint32_t serial; float ms;};
QueueEntry queue_ring[32]; unsigned queue_n=0;
uint64_t seen_last_flip=0, seen_frequency=0;
// D17B late camera (Modernized, default on; DNTTK_LATE_CAMERA=0 off). Every
// presented image is a redraw made for that present (submit_due) whose view
// rotation is the mouse look a fixed lead before it (late_view);
// the eye, Duke and every object stay interpolated between game frames, and
// gameplay keeps its own 30 Hz aim. A redraw at alpha 0 replaces the real
// image, which would otherwise swing the view back to the older game camera at
// every game frame. Before, the in-betweens blended two game cameras, so
// turning reached the screen a game frame or more late (heavier at 20 fps).
bool late_camera() {
    // Default on, with adaptive pacing (late_pace): where fresh images cannot
    // keep up with every refresh, presents drop to every 2nd or 3rd refresh,
    // evenly, instead of repeating images (the 2026-10-02 playtest judder).
    // DNTTK_LATE_CAMERA=0 restores the blend of two game cameras.
    static const bool v=[]{const char* t=std::getenv("DNTTK_LATE_CAMERA");return !(t && t[0]=='0' && !t[1]);}();
    return v && !interp_off && !interp_full;
}
// Submit a job this long before its present. Adaptive: the measured time from
// submission to a finished worker redraw (smoothed, x1.25 + 2 ms, 10..40 ms),
// so light scenes keep the mouse latency low and heavy ones (the dancers at
// 4x: worker redraws past 16 ms) stop repeating images (2026-10-03).
// DNTTK_LATE_LEAD_MS fixes it.
double late_lead_ms=24.0, late_ready_ms=16.0;
double ready_samples[64]{}; unsigned ready_count=0;
void note_ready(double ms) {
    ready_samples[ready_count++%64]=std::clamp(ms,0.0,60.0);
    const unsigned n=std::min(ready_count,64u);
    double sorted[64];std::copy(ready_samples,ready_samples+n,sorted);
    std::sort(sorted,sorted+n);
    // Deadlines need the tail, not the average: dancer redraws have a
    // 12 ms center but regularly take 20+ ms. Keep a bounded p99 window.
    late_ready_ms=sorted[(n-1)*99/100];
}
bool late_lead_fixed=false;
uint64_t late_applied=0, late_skipped=0, late_jit=0;
// Late camera pacing: per window of 90 presents, the share that had to
// repeat an image or fall back to the real one. Above 10% (visible judder;
// fresh images cannot keep up, for example the opening street at 4x and CPU
// 100%) presents go to every 2nd, then 3rd refresh, evenly. Stepping back up
// needs a long clean run (under 2%): 4 windows, doubled every time the faster
// rate fails again within 3 windows (at most 32), so a scene settles on one
// steady rate instead of switching back and forth, which itself read as
// jerky (2026-10-03).
int pace_div=1, pace_clean=0, pace_backoff=1; uint64_t pace_presents=0, pace_bad=0, pace_changes=0, pace_windows=0, pace_down_window=0; uint64_t emu_sheds=0;
double pace_last_ratio=0; uint64_t pace_mid=0;
// D23H load shedding (replay_load_window): divisor steps it owns, its backoff.
int shed_steps=0, shed_backoff=1, shed_bad=0, shed_clean=0, shed_since_probe=1000, shed_full_clean=0;
double shed_feed_ms=0;  // D17AR3 part 4: redraw feed cost in the second that shed
bool shed_audio=false;  // D50: the last shed was for the audio ring
uint64_t shed_probes=0, shed_failed_probes=0;  // D23H: windows between 2% and 10%
// D23H: every present-rate change goes to the session log with its reason,
// and late_pace prints a summary each minute (presents/s, rate, backoff).
void pace_log(const char* why,double ratio,int backoff) {
    static unsigned n=0; if(++n>200) return;
    std::fprintf(stderr,"[TTK pace] presents every %d refresh%s (%s, repeats %.1f%%, backoff %d)\n",pace_div,pace_div>1?"es":"",why,ratio*100.0,backoff);
}
// D23I: with each minute line, where the resident memory sits, so a long
// session's growth names its owner in the log. Read on a short-lived thread:
// /proc/self/smaps takes a few milliseconds. Static = the executable's tables
// (.data/.bss, e.g. the GPU host-vertex tables, a high-water mark capped at
// 108 MiB); heap = malloc's main arena, with the bytes malloc has handed out (allocated, not all resident);
// shared = GL driver and replay-worker shared mappings; anon = other private
// anonymous memory (malloc's other arenas, large blocks, thread stacks);
// files = mapped libraries and files.
void memory_minute(unsigned minute) {
#ifndef __linux__
    (void)minute;
#else
    std::thread([minute]{
        FILE* f=std::fopen("/proc/self/smaps","r"); if(!f) return;
        char line[512], exe[256]={0};
        { const ssize_t n=readlink("/proc/self/exe",exe,sizeof exe-1); if(n>0) exe[n]=0; }
        unsigned long long kb[6]={0,0,0,0,0,0};   // static heap shared anon files total
        int cls=4; unsigned long long last_end=0, exe_end=0;
        while(std::fgets(line,sizeof line,f)) {
            unsigned long long lo,hi; char perm[8]={0};
            if(std::sscanf(line,"%llx-%llx %7s",&lo,&hi,perm)==3) {
                const char* name=line; for(int i=0;i<5 && name;++i) {name=std::strchr(name,' '); if(name) while(*name==' ') ++name;}
                std::string nm=name?std::string(name):std::string(); while(!nm.empty() && (nm.back()=='\n' || nm.back()==' ')) nm.pop_back();
                if(exe[0] && nm==exe) {cls=perm[1]=='w'?0:4; exe_end=hi;}
                else if(nm.empty()) cls=(lo==exe_end && lo==last_end)?0:perm[3]=='s'?2:3;
                else if(nm=="[heap]") cls=1;
                else if(perm[3]=='s' || nm.rfind("/dev/",0)==0 || nm.rfind("/memfd:",0)==0) cls=2;
                else if(nm[0]=='[') cls=3;
                else cls=4;
                if(cls==0 && nm.empty()) exe_end=hi;
                last_end=hi; continue;
            }
            unsigned long long v;
            if(std::sscanf(line,"Rss: %llu kB",&v)==1) {kb[cls]+=v; kb[5]+=v;}
        }
        std::fclose(f);
        const struct mallinfo2 mi=mallinfo2();
        const size_t allocated=(mi.uordblks+mi.hblkhd)>>20;
        // D23BD: the monotonic second (the clock of starvation_watchdog and
        // of run.py --trace-allocations), and a note when malloc's total
        // rose by over 256 MB in the minute.
        struct timespec ts{}; clock_gettime(CLOCK_MONOTONIC,&ts);
        std::fprintf(stderr,"[TTK memory] minute %u: rss %llu MB = static %llu, heap %llu (malloc allocated %zu), shared %llu, anon %llu, files %llu; at %lld\n",
            minute,kb[5]/1024,kb[0]/1024,kb[1]/1024,allocated,kb[2]/1024,kb[3]/1024,kb[4]/1024,(long long)ts.tv_sec);
        static std::atomic<size_t> last_allocated{0};
        const size_t before=last_allocated.exchange(allocated);
        if(before && allocated>before+256)
            std::fprintf(stderr,"[TTK memory] malloc grew %zu MB in the minute before %lld (D23BD; run.py --trace-allocations names the owner)\n",
                allocated-before,(long long)ts.tv_sec);
    }).detach();
#endif
}
void pace_minute() {
    using clk=std::chrono::steady_clock;
    static clk::time_point t0; static uint64_t n0=0, w0=0, m0=0, c0=0; static uint64_t presents=0;
    ++presents; const auto now=clk::now();
    if(!t0.time_since_epoch().count()) {t0=now;n0=presents;w0=pace_windows;m0=pace_mid;c0=pace_changes;return;}
    const double dt=std::chrono::duration<double>(now-t0).count();
    if(dt<60.0) return;
    long rss_kb=0; if(FILE* f=std::fopen("/proc/self/statm","r")) {long a=0,b=0; if(std::fscanf(f,"%ld %ld",&a,&b)==2) rss_kb=b*4; std::fclose(f);}
    std::fprintf(stderr,"[TTK pace] minute: %.1f presents/s, every %d, backoff %d/%d, %llu windows (%llu mixed), %llu changes, rss %ld MB\n",
        (presents-n0)/dt,pace_div,pace_backoff,shed_backoff,(unsigned long long)(pace_windows-w0),(unsigned long long)(pace_mid-m0),(unsigned long long)(pace_changes-c0),rss_kb/1024);
    static unsigned minutes=0; memory_minute(++minutes);
    t0=now;n0=presents;w0=pace_windows;m0=pace_mid;c0=pace_changes;
}
void late_pace(bool bad) {
    static const bool on=[]{const char* t=std::getenv("DNTTK_LATE_PACING");return !(t && t[0]=='0' && !t[1]);}();
    if(!on) return;
    ++pace_presents; if(bad) ++pace_bad;
    if(pace_presents<90) return;
    const double ratio=(double)pace_bad/(double)pace_presents;
    pace_presents=pace_bad=0; ++pace_windows; pace_last_ratio=ratio;
    if(ratio>0.10 && pace_div<(target_hz==-1 ? 16 : 3)) {
        if(pace_down_window && pace_windows-pace_down_window<=3) pace_backoff=std::min(pace_backoff*2,32);
        ++pace_div;pace_clean=0;psx_mod_set_present_divisor(pace_div);++pace_changes;pace_log("repeats",ratio,pace_backoff);
    } else if(ratio<0.02 && pace_div>1) {
        if(++pace_clean>=4*pace_backoff) {--pace_div;pace_clean=0;pace_down_window=pace_windows;psx_mod_set_present_divisor(pace_div);++pace_changes;pace_log("recovered",ratio,pace_backoff);}
    } else {if(ratio>=0.02) ++pace_mid; pace_clean=0;}
}
float last_late_yaw=999.0f;
// Rotate the interpolated camera to the late view about the eye (first person)
// or the orbit pivot (third person). False keeps the interpolated camera.
bool apply_late(const InterpState& a,const InterpState& b,double alpha,Params& p,double look_ms) {
    double ly=0,lp=0;
    // D52: the mouse never turns a game-owned camera (security monitors).
    if(!(p.flags&1) || p.camera.base!=camera_base || !late_view(ly,lp,look_ms)) return false;
    // D08AJ6: a ledge corner turns the view once a player update, while the eye
    // and the hands are drawn in between. The turn goes with them.
    ly-=view_carried_yaw()-(a.carried+(b.carried-a.carried)*alpha);
    CameraState& c=p.camera;
    double ra[9];
    for(int r=0;r<3;++r) {
        double n=0; for(int k=0;k<3;++k) n+=(double)c.rot[3*r+k]*c.rot[3*r+k];
        n=std::sqrt(n); if(n<1024) return false;
        for(int k=0;k<3;++k) ra[3*r+k]=c.rot[3*r+k]/n;
    }
    static const double test_yaw=[]{const char* t=std::getenv("DNTTK_LATE_TEST_YAW");return t?std::atof(t)*3.14159265358979/180:0.0;}();
    ly+=test_yaw;   // developer check: every redraw turned by this many degrees
    // D17AU (developer): DNTTK_LATE_TEST_YAW_FILE names a file holding degrees
    // added to every redraw from now on, so a still scene can be panned along
    // the same path in every run.
    static const char* yaw_file=std::getenv("DNTTK_LATE_TEST_YAW_FILE");
    if(yaw_file) if(FILE* y=std::fopen(yaw_file,"r")) {double d=0;if(std::fscanf(y,"%lf",&d)==1) ly+=d*3.14159265358979/180;std::fclose(y);}
    last_late_yaw=(float)(ly*180/3.14159265358979);
    const double sy=std::sin(ly),cy=std::cos(ly),sp=std::sin(lp),cp=std::cos(lp);
    const double rl[9]={cy,0,-sy,-sy*sp,cp,-cy*sp,sy*cp,sp,cy*cp};
    // Sanity check against a cut the lease did not report. A fast mouse flick
    // can lead the blended game camera by tens of degrees; it must not fall
    // back to the blend for some in-betweens (the view would snap back).
    if(ra[6]*rl[6]+ra[7]*rl[7]+ra[8]*rl[8]<std::cos(100*3.14159265358979/180)) return false;
    double pv[3];
    const bool eye=late_fp_blend()>=0.999;
    if(eye) for(int i=0;i<3;++i) pv[i]=c.pos[i];
    else if(a.has_pivot && b.has_pivot) for(int i=0;i<3;++i) pv[i]=a.pivot[i]+(b.pivot[i]-a.pivot[i])*alpha;
    else return false;
    // World point q -> pv + Rl^T Ra (q - pv): fixed relative to the view.
    auto move=[&](int32_t q[3]) {
        double d[3],v[3];
        for(int i=0;i<3;++i) d[i]=q[i]-pv[i];
        for(int r=0;r<3;++r) v[r]=ra[3*r]*d[0]+ra[3*r+1]*d[1]+ra[3*r+2]*d[2];
        for(int i=0;i<3;++i) q[i]=(int32_t)std::lround(pv[i]+rl[i]*v[0]+rl[3+i]*v[1]+rl[6+i]*v[2]);
    };
    // D10I: the third-person boom turns rigidly with the view, so its lens is
    // the same view-space offset in both game frames; blend that offset. The
    // blended world positions cut the corner of a fast turn.
    const CameraState &ca=a.camera,&cb=b.camera;
    const bool boom=!eye && late_rigid_boom() && ca.base==c.base && cb.base==c.base;
    auto swing=[&](int32_t q[3],const int32_t qa[3],const int32_t qb[3]) {
        double v[3]={};
        for(int side=0;side<2;++side) {
            const CameraState& s=side?cb:ca;const int32_t* from=side?qb:qa;const double* about=side?b.pivot:a.pivot;
            const double w=side?alpha:1-alpha;
            for(int r=0;r<3;++r) {
                double n=0,d=0;
                for(int k=0;k<3;++k) {n+=(double)s.rot[3*r+k]*s.rot[3*r+k];d+=s.rot[3*r+k]*(from[k]-about[k]);}
                n=std::sqrt(n); if(n<1024) return false;
                v[r]+=w*d/n;
            }
        }
        for(int i=0;i<3;++i) q[i]=(int32_t)std::lround(pv[i]+rl[i]*v[0]+rl[3+i]*v[1]+rl[6+i]*v[2]);
        return true;
    };
    if(!boom || !swing(c.anchor,ca.anchor,cb.anchor)) move(c.anchor);
    if(!eye) {
        if(!boom || !swing(c.pos,ca.pos,cb.pos)) move(c.pos);
        if(!boom || !swing(c.view_t,ca.view_t,cb.view_t)) move(c.view_t);
        p.flags|=2;
    }
    double vs[3];
    for(int r=0;r<3;++r) {double n=0; for(int k=0;k<3;++k) n+=(double)c.view[3*r+k]*c.view[3*r+k]; vs[r]=std::sqrt(n);}
    for(int i=0;i<9;++i) {
        c.rot[i]=(int16_t)std::lround(rl[i]*4096);
        c.view[i]=(int16_t)std::lround(std::clamp(rl[i]*vs[i/3],-32768.0,32767.0));
    }
    // D14H: in first person Duke faces the view yaw at every game frame, but
    // his skeleton is interpolated between game frames while the late view
    // turns at the present rate, so on fast turns his body trailed the view
    // and caught up at the next game frame. Draw Duke alone through the
    // interpolated yaw at the late pitch, about the same eye: identical to
    // turning his whole body to the late yaw. Gameplay heading, aim and the
    // world are untouched. DNTTK_LATE_BODY=0 (developer) keeps the old draw.
    static const bool body=[]{const char* t=std::getenv("DNTTK_LATE_BODY");return !(t && t[0]=='0' && !t[1]);}();
    if(eye && body) {
        const double gy=std::atan2(ra[6],ra[8]),by=std::sin(gy),bx=std::cos(gy);
        const double rb[9]={bx,0,-by,-by*sp,cp,-bx*sp,by*cp,sp,bx*cp};
        for(int i=0;i<9;++i) {
            p.body_rot[i]=(int16_t)std::lround(rb[i]*4096);
            p.body_view[i]=(int16_t)std::lround(std::clamp(rb[i]*vs[i/3],-32768.0,32767.0));
        }
        p.flags|=8;
    }
    // D10I: the same in third person. Duke's skeleton stands at the blended
    // game heading; seen by a camera turned back about his pivot, he is drawn
    // at the late view's. A frame where the view does not own his heading
    // (climbs, scripted moves) blends the turn out.
    if(!eye && body && late_fp_blend()==0 && (a.faces || b.faces)) {
        constexpr double pi=3.14159265358979;
        auto wrap=[](double v) {return std::remainder(v,2*pi);};
        const double heading=a.faces && b.faces ? a.heading+wrap(b.heading-a.heading)*alpha : a.faces ? a.heading : b.heading;
        const double weight=a.faces && b.faces ? 1.0 : std::clamp(a.faces ? 1-alpha : alpha,0.0,1.0);
        const double turn=wrap(ly-heading)*weight;
        if(std::abs(turn)>1e-4 && std::abs(turn)<100*pi/180) {
            const double s=std::sin(turn),k=std::cos(turn);
            for(int r=0;r<3;++r) {
                const double x=rl[3*r],z=rl[3*r+2],rb[3]={x*k-z*s,rl[3*r+1],x*s+z*k};
                for(int i=0;i<3;++i) {
                    p.body_rot[3*r+i]=(int16_t)std::lround(rb[i]*4096);
                    p.body_view[3*r+i]=(int16_t)std::lround(std::clamp(rb[i]*vs[r],-32768.0,32767.0));
                }
            }
            p.body_turn=turn;for(int i=0;i<3;++i) p.body_pivot[i]=pv[i];
            p.flags|=1024;
        }
    }
    return true;
}
// D10J: the third-person lens as this redraw draws it, late or blended, held
// clear of walls at its own angle (clear_lens.inc).
void hold_drawn_lens(const InterpState& a,const InterpState& b,double alpha,Params& p,double at_ms) {
    CameraState& c=p.camera;
    static const char* path=std::getenv("DNTTK_DRAWN_LENS_LOG"); // developer: every drawn lens
    static FILE* log=path?std::fopen(path,"w"):nullptr;
    // D24W3: the eye view's too (last field -1), with Duke's action and animation.
    if(log && (p.flags&1) && c.base==camera_base && late_fp_blend()!=0) {
        constexpr uint32_t duke=0x800d7198;
        std::fprintf(log,"%u %d %d %d %d %d %d %d %d %d %.1f -1 %u %u %.2f\n",psx_mod_read_word(0x800be570),(int32_t)psx_mod_read_word(duke+4),(int32_t)psx_mod_read_word(duke+8),(int32_t)psx_mod_read_word(duke+12),
            c.pos[0],c.pos[1],c.pos[2],c.rot[6],c.rot[7],c.rot[8],at_ms,psx_mod_read_byte(duke+0x22c),psx_mod_read_half(duke+0x60),late_fp_blend());
        std::fflush(log);
    }
    if(!(p.flags&1) || c.base!=camera_base || late_fp_blend()!=0 || !a.has_pivot || !b.has_pivot) return;
    double pv[3],eye[3],right[3],down[3];
    const double w=std::clamp(alpha,0.0,1.0);
    for(int i=0;i<3;++i) {pv[i]=a.pivot[i]+(b.pivot[i]-a.pivot[i])*w;eye[i]=c.pos[i];right[i]=c.rot[i]/4096.0;down[i]=c.rot[3+i]/4096.0;}
    const bool moved=drawn_lens_hold(pv,eye,right,down,at_ms);
    if(moved) {
        for(int i=0;i<3;++i) {
            const int32_t by=(int32_t)std::lround(eye[i])-c.pos[i];
            c.pos[i]+=by;c.view_t[i]+=by;c.anchor[i]+=by;
        }
        p.flags|=2;
    }
    if(log) {std::fprintf(log,"%u %.1f %.1f %.1f %d %d %d %d %d %d %.1f %d\n",psx_mod_read_word(0x800be570),pv[0],pv[1],pv[2],c.pos[0],c.pos[1],c.pos[2],c.rot[6],c.rot[7],c.rot[8],at_ms,moved?1:0);std::fflush(log);}
}
// D24W3: the eye as this redraw draws it, between or past two game frames'
// eyes, held in open space on the way from the older one (eye_clear.h).
void hold_drawn_eye(const InterpState& a,Params& p) {
    CameraState& c=p.camera;
    if(!(p.flags&1) || c.base!=camera_base || a.camera.base!=camera_base || late_fp_blend()<1) return;
    double from[3],eye[3];
    for(int i=0;i<3;++i) {from[i]=a.camera.pos[i];eye[i]=c.pos[i];}
    if(!drawn_eye_hold(from,eye)) return;
    for(int i=0;i<3;++i) {
        const int32_t by=(int32_t)std::lround(eye[i])-c.pos[i];
        c.pos[i]+=by;c.view_t[i]+=by;c.anchor[i]+=by;
    }
    p.flags|=2;
}
// D20L: the vista camera. The redraw is drawn from the vista pose in place of
// the player's camera (as apply_late writes the late view): rotation, view
// matrix (its row scales kept), eye, view translation (the eye), anchor and
// room. No room walk from Duke and no body camera. With sway, Quake's
// V_AddIdle at v_idlescale 1: yaw 0.3 degree at 2 rad/s, pitch 0.3 at 1,
// roll 0.1 at 0.5, on the host clock.
std::mutex vista_lock;
VistaPose vista_pose;
std::atomic<uint64_t> vista_job_count{0};
}  // namespace
void vista_set(const VistaPose& v) {std::lock_guard<std::mutex> g(vista_lock);vista_pose=v;vista_on.store(v.on);}
VistaPose vista_get() {std::lock_guard<std::mutex> g(vista_lock);return vista_pose;}
bool vista_active() {return vista_on.load(std::memory_order_relaxed);}
uint64_t vista_jobs() {return vista_job_count.load(std::memory_order_relaxed);}
namespace {
bool apply_vista(Params& p) {
    // Any camera the frame is drawn through (a portal exit looks through a
    // game-owned one), and on a cut as well as an in-between.
    if(!vista_on.load(std::memory_order_relaxed) || !known_camera(p.camera.base)) return false;
    const VistaPose v=vista_get();
    if(!v.on || v.room<0) return false;
    if(p.camera.distance<=0) p.camera.distance=386;   // the player camera's (measured)
    constexpr double rad=3.14159265358979/180;
    double yaw=v.yaw*rad,pitch=v.pitch*rad,roll=0;
    if(v.sway) {
        static const auto t0=std::chrono::steady_clock::now();
        const double t=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
        yaw+=0.3*rad*std::sin(t*2);pitch+=0.3*rad*std::sin(t);roll=0.1*rad*std::sin(t*0.5);
    }
    const double sy=std::sin(yaw),cy=std::cos(yaw),sp=std::sin(pitch),cp=std::cos(pitch),sr=std::sin(roll),cr=std::cos(roll);
    const double right[3]={cy,0,-sy},up[3]={-sy*sp,cp,-cy*sp},fwd[3]={sy*cp,sp,cy*cp};
    double r[9];
    for(int i=0;i<3;++i) {r[i]=right[i]*cr+up[i]*sr;r[3+i]=up[i]*cr-right[i]*sr;r[6+i]=fwd[i];}
    CameraState& c=p.camera;
    double vs[3];
    for(int k=0;k<3;++k) {double n=0;for(int j=0;j<3;++j) n+=(double)c.view[3*k+j]*c.view[3*k+j];vs[k]=std::sqrt(n);}
    if(vs[0]<1024 || vs[1]<1024 || vs[2]<1024) {vs[0]=4096*1.6;vs[1]=4096;vs[2]=4096;}
    for(int i=0;i<9;++i) {
        c.rot[i]=(int16_t)std::lround(r[i]*4096);
        c.view[i]=(int16_t)std::lround(std::clamp(r[i]*vs[i/3],-32768.0,32767.0));
    }
    for(int i=0;i<3;++i) {
        c.pos[i]=c.view_t[i]=(int32_t)std::lround(v.eye[i]);
        c.anchor[i]=(int32_t)std::lround(v.eye[i]+fwd[i]*c.distance*0.5);   // as the game's own camera
    }
    c.room=(uint32_t)v.room;
    p.flags=(p.flags&~(2u|8u|16u|1024u))|1u|256u;
    vista_job_count.fetch_add(1,std::memory_order_relaxed);
    return true;
}
// D17BF11 DNTTK_BLEND_TIME=1: host time of the gameplay jobs' pose and
// transform blends (build_params + append_xf), reported every 2,000 jobs as
// microseconds a job and a game update (the frames the jobs were drawn from).
const bool blend_time=[]{const char* e=std::getenv("DNTTK_BLEND_TIME");return e && e[0]=='1';}();
uint64_t blend_time_ns=0,blend_time_jobs=0,blend_time_first=0,blend_time_last=0;
uint64_t blend_time_mats0=0,blend_time_xf0=0;
void blend_time_report(uint64_t serial) {
    if(!blend_time_jobs) {blend_time_first=serial;blend_time_mats0=blended_mats;blend_time_xf0=blended_xf;}
    blend_time_last=serial;
    if(++blend_time_jobs<2000) return;
    const double frames=(double)std::max<uint64_t>(1,blend_time_last-blend_time_first);
    std::fprintf(stderr,"[TTK blend time] %.2f us a job, %.1f us a game update; %.0f joint and %.0f transform blends a job (%s)\n",
        blend_time_ns/1e3/blend_time_jobs,blend_time_ns/1e3/frames,
        (double)(blended_mats-blend_time_mats0)/blend_time_jobs,(double)(blended_xf-blend_time_xf0)/blend_time_jobs,
        blend_cache_on ? "cached" : "per present");
    blend_time_ns=0;blend_time_jobs=0;
}
// Build and submit one redraw job of base toward next at alpha.
uint32_t submitted_menu=0;   // D19C: menu signature of the image the last job draws from
uint32_t submitted_rev=0;    // D19B: our menu revision of that image
int submit_job(Frame& base,const Frame& next,double alpha,bool late,double look_ms) {
    submitted_menu=base.menu; submitted_rev=base.menu_rev;
    // Callers store this job at base.njobs.
    const int view_at=base.njobs<max_jobs ? base.njobs : -1;
    if(view_at>=0) base.view_ok[view_at]=false;
    if(base.loading) {
        // D17U: the shortest way round between the two images' angles.
        const double a=interp_off ? 0.0 : interp_full ? 1.0 : alpha;
        const int turn=(((int)next.logo-(int)base.logo+2048)%4096+4096)%4096-2048;
        // D19E: in the frontend, draw from the newer image (menu text and
        // highlight one image sooner); the angle is the same interpolation.
        const Frame& drawn=next.loading && base.menu_mode && next.menu_mode && loading_newest() ? next : base;
        Params p{};
        p.magic=0x54544b32u; p.alpha=(float)a; p.flags=4|(loading_logo_host()?512u:0u); p.near=drawn.near;
        p.logo=((int)base.logo+(int)std::lround(turn*a))&0xfff;
        if(view_at>=0) base.logo_shown[view_at]=(int16_t)p.logo;
        std::memcpy(param_buffer,&p,sizeof p);
        const uint32_t len=append_render(drawn,param_buffer,sizeof p);
        // Tagged with the base serial (released with the base frame).
        const int job=psx_mod_replay_submit(drawn.slot,param_buffer,len,base.serial);
        if(job>=0) ++submits;
        submitted_menu=drawn.menu; submitted_rev=drawn.menu_rev;
        return job;
    }
    if(base.frontend && next.frontend && !next.loading && frontend_newest()) {
        // D19C: draw from the newer image, blended back toward the older one.
        const double a=1.0-(interp_off ? 0.0 : interp_full ? 1.0 : alpha);
        uint32_t len=build_params(next.state,base.state,a,param_buffer);
        {Params p; std::memcpy(&p,param_buffer,sizeof p); p.near=next.near; apply_vista(p); std::memcpy(param_buffer,&p,sizeof p);}
        len=append_render(next,param_buffer,len);
        len=append_xf(next,base,a,param_buffer,len);
        // Tagged with the base serial: the job belongs to the base frame's
        // list (released with it, before the newer frame's slot is reused).
        const int job=psx_mod_replay_submit(next.slot,param_buffer,len,base.serial);
        if(job>=0) ++submits;
        submitted_menu=next.menu; submitted_rev=next.menu_rev;
        return job;
    }
    submitted_menu=base.menu;
    // D10H8: the newer frame's display list (world_draw newer/step), with the
    // same poses, camera and draw-time blends as the base list.
    world_draw_init();
    const bool fp=late_fp_blend()>=0.999;
    const bool newer=late && fp && world_draw>=1 && &next!=&base && !base.frontend && !next.frontend && next.serial==base.serial+1;
    const Frame& drawn=newer ? next : base;
    submitted_rev=drawn.menu_rev;
    const Frame* back=alpha>1.0 ? frame_by_serial(base.serial-1) : nullptr;
    if(back && (back->frontend || !back->xf_done)) back=nullptr;
    extrap.on=back!=nullptr;
    if(back) {extrap.sab=std::max(next.time_ms-base.time_ms,1.0);extrap.sza=std::max(base.time_ms-back->time_ms,1.0);extrap.ext_ms=(alpha-1.0)*extrap.sab;}
    const auto bt0=blend_time ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    uint32_t len=build_params(base.state,next.state,interp_off ? 0.0 : interp_full ? 1.0 : alpha,param_buffer,back?&back->state:nullptr);
    if(blend_time) blend_time_ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-bt0).count();
    {
        Params p; std::memcpy(&p,param_buffer,sizeof p);
        p.near=drawn.near; p.serial=base.serial;
        // D49C: the drawn list's beams were drawn at its own game frame; the
        // redraw shows the world at alpha past base (newer list: alpha - 1).
        if(aim_beam_anim_enabled()) {
            const double ra=interp_off ? 0.0 : interp_full ? 1.0 : alpha;
            p.beam_t=(float)(newer ? ra-1.0 : ra); p.flags|=32;
        }
        // D10H8: an extrapolated eye can leave the base room; walk it.
        if(alpha>1.0) p.flags|=2;
        if(bolt_barrel_enabled()) p.flags|=64;   // D49E
        last_late_yaw=999.0f;
        hold_drawn_eye(base.state,p);
        if(late) {
            const bool turned=apply_late(base.state,next.state,alpha,p,look_ms);
            hold_drawn_lens(base.state,next.state,alpha,p,look_ms>=0?look_ms:input_clock_ms());
            if(turned) {
                ++late_applied;
                if((p.flags&8) && aim_beam_follow_enabled()) p.flags|=16;
                if(view_at>=0) {
                    base.view_ok[view_at]=true;
                    for(int i=0;i<3;++i) {base.view_eye[view_at][i]=p.camera.pos[i];base.view_fwd[view_at][i]=p.camera.rot[6+i];}
                    for(int i=0;i<9;++i) base.view_rot[view_at][i]=p.camera.rot[i];
                }
            } else ++late_skipped;
        }
        apply_vista(p);   // D20L
        std::memcpy(param_buffer,&p,sizeof p);
    }
    {
        const uint32_t at=len;len=append_render(drawn,param_buffer,len);
        const double ra=interp_off ? 0.0 : interp_full ? 1.0 : alpha;
        if(len-at==render_state_size()) {
            if(newer) render_state_blend_newer(param_buffer+at,base.render,ra);
            else render_state_blend_mask(param_buffer+at,next.render,ra);
            render_state_automap_live(param_buffer+at);   // D70J
        }
    }
    const auto bt1=blend_time ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    len=append_xf(base,next,interp_off ? 0.0 : interp_full ? 1.0 : alpha,param_buffer,len,back);
    len=append_parts(base.state,next.state,interp_off ? 0.0 : interp_full ? 1.0 : alpha,param_buffer,len,back?&back->state:nullptr);
    if(blend_time) {
        blend_time_ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-bt1).count();
        blend_time_report(base.serial);
    }
    extrap.on=false;
    // Tagged with the base serial: released with the base frame, which is
    // older, so the newer frame's slot is still held (oldest slot reused first).
    const int job=psx_mod_replay_submit(drawn.slot,param_buffer,len,base.serial);
    if(job>=0) ++submits;
    return job;
}

void queue(Frame& base,const Frame& next) {
    {
        QueueEntry& q=queue_ring[queue_n++%32];
        q.serial=(uint32_t)base.serial;
        q.ms=seen_last_flip && seen_frequency ? (float)((double)(SDL_GetPerformanceCounter()-seen_last_flip)*1000.0/(double)seen_frequency) : -1.0f;
    }
    release_jobs(base);
    update_steps();
    // Late camera: no plan; submit_due makes one redraw per coming present.
    if(late_camera()) return;
    for(int i=1;i<=steps && base.njobs<max_jobs;++i) {
        const double alpha=(double)i/(double)(steps+1);
        const int n=base.njobs;
        base.alpha[n]=(float)alpha; base.failed[n]=false; base.jobs[n]=-1; base.submitted[n]=false;
        ++base.njobs;
        const int job=submit_job(base,next,alpha,false);
        if(job<0) {--base.njobs;break;}
        base.jobs[n]=job; base.submitted[n]=true;
    }
}
// The game has issued its next display flip (0x8001fa78: buffer index
// 0x800bdbd0, DISPENV 0x800d1cfc + index*0x74) that the presenter has not
// shown yet: the image on screen changes at the next VBlank.
bool guest_flip_pending() {
    const uint32_t index=psx_mod_read_word(0x800bdbd0);
    const int guest_y=index<8 ? (int16_t)psx_mod_read_half(0x800d1cfc+index*0x74+2) : -1;
    const int shown_y=psx_mod_present_display_y();
    return guest_y>=0 && shown_y>=0 && guest_y!=shown_y;
}
uint64_t ahead_hist[8];   // diagnostic: per due present, newest serial - shown serial (x2, +1 while composing)
void submit_due(const PSXModPresentInfo* info,Frame* shown) {
    // Late camera, one redraw per present: about late_lead_ms before each
    // coming present, submit a redraw with the newest mouse look and the
    // positions at that present's own time in the game frame on screen
    // (alpha = elapsed / interval, held at 1 while the next image is late).
    // A fixed plan of in-betweens per game frame could not follow frames of
    // 2, 3 or 4 fields: it either ran out (repeats, then a catch-up) or, with
    // extra redraws at the frame's end, held positions and wasted work
    // (2026-10-02/03 playtests).
    if(!late_camera() || !info->frequency || !info->last_flip || !shown || info->present_hz<=0.0) return;
    const double to_ms=1000.0/(double)info->frequency;
    const double now_ms=(double)info->now*to_ms;
    const double flip_ms=(double)info->last_flip*to_ms;
    const double interval_ms=(info->flip_interval>0.02 && info->flip_interval<0.15 ? info->flip_interval : seen_interval)*1000.0;
    const double period_ms=1000.0/info->present_hz;
    // When the image changes: a display change happens only at a VBlank. Once
    // the game has issued its flip it is the next VBlank after now (the flip
    // is issued 15-20 ms before it shows in a 2-field frame); before that it
    // cannot be earlier than that VBlank and is predicted one frame interval
    // after the last change.
    const bool pending=guest_flip_pending();
    const double field_ms=1000.0/59.94;
    double vblank_ms=flip_ms+field_ms*std::ceil((now_ms-flip_ms)/field_ms);
    if(vblank_ms<=now_ms) vblank_ms+=field_ms;
    // A VBlank that passed under 2 ms ago with the flip pending is the change
    // the presenter has not registered yet.
    if(pending && vblank_ms-field_ms>flip_ms+1.0 && now_ms-(vblank_ms-field_ms)<2.0) vblank_ms-=field_ms;
    const double end_ms=pending ? vblank_ms : std::max(flip_ms+interval_ms,vblank_ms);
    Frame* next=frame_by_serial(shown->serial+1);
    // Worker latency: first time a submitted redraw is seen finished.
    for(Frame* f:{shown,next}) {
        if(!f) continue;
        for(int i=0;i<f->njobs;++i) {
            uint64_t tag=0;
            if(f->submit_ms[i]<=0.0 || f->jobs[i]<0 || psx_mod_replay_job_state(f->jobs[i],&tag)!=3 || tag!=f->serial) continue;
            note_ready(now_ms-f->submit_ms[i]);
            f->submit_ms[i]=0.0;
        }
    }
    if(!late_lead_fixed) {
        // D17AW: on the render thread an image is ready its drawing time after
        // the worker finishes; the lead covers both.
        const double wanted=std::clamp(late_ready_ms+psx_mod_replay_render_latency_ms()+3.0,10.0,40.0);
        // Slew with elapsed time so the mouse sampling time cannot jump
        // backwards when a slow job enters the readiness window.
        static double last_adjust=0;
        const double change=last_adjust?std::clamp((now_ms-last_adjust)*0.1,0.0,1.0):0;
        late_lead_ms+=std::clamp(wanted-late_lead_ms,-change,change);
        last_adjust=now_ms;
    }
    // D23AG1: at the presents' own times, which are not 1 / present_hz apart
    // when the rate does not divide the display's refresh.
    uint64_t due=info->next_deadline;
    for(double t=(double)due*to_ms; t-now_ms<=late_lead_ms; due=psx_mod_present_after(due),t=(double)due*to_ms) {
        if(t<now_ms-period_ms*0.5) continue;
        for(int k=0;k<2;++k) {
            Frame* f=k?next:shown;
            if(!f) continue;
            // Shown frame: before the change; past a predicted change only
            // when the present is close (6 ms) and the game still has not
            // flipped, so the image really is late. Next frame: from the
            // change (a quarter present early when only predicted).
            if(k==0 && t>=end_ms && (pending || t-now_ms>6.0)) continue;
            if(k==1 && t<end_ms-(pending?0.0:period_ms*0.25)) continue;
            Frame* to=frame_by_serial(f->serial+1);
            if(!to) continue;
            bool have=false;
            for(int i=0;i<f->njobs;++i) if(std::fabs(f->target[i]-t)<period_ms*0.4) {have=true;break;}   // D23AG1: slots can be just over half a period apart
            if(have || f->njobs>=max_jobs) continue;
            const double base=k?end_ms:flip_ms;
            const double alpha=std::clamp((t-base)/interval_ms,0.0,1.0);
            // The look as it was a fixed lead before this present: every
            // present is then exactly that far behind the mouse, whenever its
            // redraw happens to be submitted (DNTTK_LATE_SAMPLE=0: now).
            static const bool sample=[]{const char* e=std::getenv("DNTTK_LATE_SAMPLE");return !(e && e[0]=='0' && !e[1]);}();
            const double look_ms=sample ? std::min(t-late_lead_ms,now_ms) : now_ms;
            const int job=submit_job(*f,*to,alpha,!f->frontend,look_ms);
            if(job<0) return;   // no free worker job: try again at the next tick
            const int n=f->njobs++;
            f->alpha[n]=(float)alpha; f->failed[n]=false; f->jobs[n]=job; f->submitted[n]=true; f->shows[n]=submitted_menu; f->shows_rev[n]=submitted_rev;
            f->look_time[n]=look_ms; f->late_yaw[n]=last_late_yaw; f->target[n]=t; f->submit_ms[n]=now_ms; ++late_jit;
            static const bool log=std::getenv("DNTTK_LATE_LOG")!=nullptr;
            if(log) std::fprintf(stderr,"[late] serial %llu k %d t %+.1f now %+.1f end %+.1f alpha %.2f pending %d n %d\n",
                (unsigned long long)f->serial,k,t-flip_ms,now_ms-flip_ms,end_ms-flip_ms,alpha,pending?1:0,n);
        }
    }
}

enum Kind {gameplay_image=0, frontend_image=1, loading_image_kind=2};
void capture(CPUState* cpu,int kind);
// D17AR3 part 2: redraw-only live frames. With the late camera every
// gameplay present is a worker redraw (a missing one repeats the last), so
// the live frame's own drawing is never shown, yet it cost the emulation
// thread its host world pass and all of its GPU drawing. While engaged, a
// live gameplay frame selects its host world as before but emits no pieces
// (host_visibility.inc), and the GPU DMA lists it sends after its flip drop
// their drawing primitives (psx_mod_live_draw_skip_arm); state, VRAM
// uploads and copies, the guest's own timing and everything the game reads
// are unchanged. The presenter never shows such an image: it keeps the screen
// as it is, and savestate thumbnails come from the last redraw shown. Engaged
// only in gameplay images with the late camera and live workers, after 8
// presents in a row showed a redraw; 3 presents in a row without one (workers
// stalled or restarting; D50: and at least 250 ms since the last one), a
// failed redraw or a savestate load draw the next live frames again. Frontend,
// loading, menus, pause, split screen, 60 Hz and Vanilla are never engaged.
// DNTTK_REDRAW_ONLY=0 (developer) or console "redrawonly off" disables it;
// D40: without either, the live renderer decides (Classic: off).
std::atomic<int> redraw_only_override{-1};
bool redraw_only_switch() {
    static const int v=ttk_env_switch("DNTTK_REDRAW_ONLY");
    const int o=redraw_only_override.load(std::memory_order_relaxed);
    return o>=0 ? o!=0 : v>=0 ? v!=0 : !ttk_world_classic();
}
PSX_RL bool live_redraw_only=false, redraw_only_engaged=false, redraw_only_submit=false;
PSX_RL_COPY(live_redraw_only) PSX_RL_COPY(redraw_only_engaged) PSX_RL_COPY(redraw_only_submit)
unsigned ro_good=0, ro_miss_run=0;
// D50: when the last fresh redraw was shown (presenter, below). A short gap
// in the workers' redraws (the energy beam's draw code makes every redraw
// about a third dearer) no longer turns live drawing back on at once: the
// emulation thread then drew every list itself and, on the player's machine,
// stalled 60-100 ms (audio underruns, game slowdown). Measured (note 415):
// with the energy beam the render thread's GL work doubles (flat/textured
// batch ping-pong) and redraws arrive 70-130 ms apart now and then, while
// the workers keep running. Only a gap of 3 presents and ro_tolerance_ms
// (250 ms, the workers' own stuck-job deadline RW_JOB_DEADLINE_MS) draws
// live frames again; meanwhile the screen repeats its last image, and the
// pace governor sheds presents if repeats persist.
// DNTTK_REDRAW_ONLY_TOLERANCE_MS (developer, 0 restores the 3-present rule).
std::chrono::steady_clock::time_point ro_last_good;
// D50 diagnostics: why presents had no redraw (reported with each switch-off).
// miss classes: 0 no job aimed at this present, 1 job queued in a worker,
// 2 worker finished (drawing or not picked), 3 job failed; loop counts: no
// timeline pair for a deadline, no free worker job.
uint64_t ro_miss_cls[4], ro_nopair, ro_nojob, ro_miss_queued, ro_miss_running;
double ro_miss_age_max, ro_miss_age_sum; uint64_t ro_miss_age_n;
uint64_t ro_miss_rt_pending, ro_miss_rt_gone, ro_miss_free, ro_miss_wfail;
double ro_tolerance_ms() {
    static const double v=[]{const char* t=std::getenv("DNTTK_REDRAW_ONLY_TOLERANCE_MS");const double n=t?std::atof(t):250.0;return n>=0 && n<=1000 ? n : 250.0;}();
    return v;
}
bool ro_workers_behind() {
    if(ro_miss_run<3) return false;
    const double gap=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-ro_last_good).count();
    return gap>=ro_tolerance_ms();
}
uint64_t ro_failures_seen=0, ro_frames=0, ro_engages=0, ro_drops=0;
void redraw_only_trace(const char* what) {
    static const bool on=std::getenv("DNTTK_REDRAW_ONLY_TRACE")!=nullptr;
    if(!on) return;
    uint64_t st[11];psx_mod_live_draw_skip_stats(st);
    std::fprintf(stderr,"[TTK redraw-only] %s field=%llu lists=%llu/%llu skipped=%llu flips=%llu\n",what,(unsigned long long)s_frame_count,
        (unsigned long long)st[9],(unsigned long long)st[10],(unsigned long long)st[0],(unsigned long long)psx_mod_present_flips());
}
void redraw_only_decide(bool gameplay) {
    const bool want=gameplay && redraw_only_switch() && late_camera() && continuous_timeline() &&
        replay_gameplay_context() && psx_mod_replay_workers_active();
    // A savestate load replaces VRAM under any older redraw: draw the first
    // frames after it again until fresh redraws are shown.
    static uint32_t load_epoch=0;
    const bool fail_redraw=failures!=ro_failures_seen,fail_load=psx_mod_savestate_loads()!=load_epoch;
    const bool failed=fail_redraw || fail_load;
    ro_failures_seen=failures;load_epoch=psx_mod_savestate_loads();
    if(failed) ro_good=0;
    if(!want || failed || ro_workers_behind()) {
        if(redraw_only_engaged) {
            ++ro_drops;
            // D50: why the live frames draw again (the emulation thread then
            // draws every list itself; the player's stalls, note 415).
            static unsigned logged;
            static uint64_t seen_cls[4],seen_np,seen_nj;
            if(logged<60) std::fprintf(stderr,"[TTK redraw-only] misses since last: no job %llu, in worker %llu, worker done %llu, failed %llu; deadlines without a pair %llu, no free job %llu\n",
                (unsigned long long)(ro_miss_cls[0]-seen_cls[0]),(unsigned long long)(ro_miss_cls[1]-seen_cls[1]),(unsigned long long)(ro_miss_cls[2]-seen_cls[2]),(unsigned long long)(ro_miss_cls[3]-seen_cls[3]),
                (unsigned long long)(ro_nopair-seen_np),(unsigned long long)(ro_nojob-seen_nj));
            for(int k=0;k<4;++k) seen_cls[k]=ro_miss_cls[k];seen_np=ro_nopair;seen_nj=ro_nojob;
            if(logged<60) {char w[1024];render_worker_stats(w,sizeof w);   // the whole JSON (words_max is last)
                std::fprintf(stderr,"[TTK redraw-only] in-worker misses: render thread drawing %llu, image gone %llu, job freed %llu, worker failed %llu, queued %llu, running %llu, job age at its present mean %.1f max %.1f ms; lead %.1f, ready p99 %.1f ms; workers %s\n",
                (unsigned long long)ro_miss_rt_pending,(unsigned long long)ro_miss_rt_gone,(unsigned long long)ro_miss_free,(unsigned long long)ro_miss_wfail,
                (unsigned long long)ro_miss_queued,(unsigned long long)ro_miss_running,ro_miss_age_n?ro_miss_age_sum/ro_miss_age_n:0.0,ro_miss_age_max,late_lead_ms,late_ready_ms,w);}
            ro_miss_queued=ro_miss_running=ro_miss_rt_pending=ro_miss_rt_gone=ro_miss_free=ro_miss_wfail=0;ro_miss_age_max=ro_miss_age_sum=0;ro_miss_age_n=0;
            if(++logged<=60) std::fprintf(stderr,"[TTK redraw-only] off: %s (field %llu, %u presents without a redraw)\n",
                !want?(!gameplay?"not a gameplay image":!psx_mod_replay_workers_active()?"workers inactive":"conditions"):
                fail_redraw?"a redraw failed":fail_load?"savestate load":"workers behind",
                (unsigned long long)s_frame_count,ro_miss_run);
        }
        redraw_only_engaged=false;
    } else if(!redraw_only_engaged && ro_good>=8) {
        redraw_only_engaged=true;++ro_engages;
    }
    live_redraw_only=redraw_only_submit=redraw_only_engaged;
    if(live_redraw_only) ++ro_frames;
    redraw_only_trace(live_redraw_only?"compose engaged":"compose");
}
// Every flip (0x8001fcbc, gameplay, frontend and loading alike) is a frame
// boundary: the frame's lists are sent after it, several of them, chained
// from the GPU's completion interrupt until the next frame. They skip only
// when the composition before this flip was engaged, so a frame drawn
// without one (pause, menus, loading) never inherits it.
// D40: a renderer switch (OPTIONS, console) waits for the next flip, so a
// frame is drawn wholly by one renderer: the frame just composed keeps the
// renderer it was built with (its redraws carry it in RenderState), the
// next one is drawn by the new one. Polymorph draws its redraws on the render
// thread (D17AW); Classic keeps the single-thread path.
std::atomic<int> world_request{-1};
bool render_thread_wanted() {
    const char* t=std::getenv("DNTTK_RENDER_THREAD");
    return !ttk_world_classic() && !(t && t[0]=='0' && !t[1]);
}
uint64_t world_switches=0;
void world_renderer_apply() {
    const int q=world_request.exchange(-1);
    if(q<0 || q==ttk_world_classic()) return;
    ttk_world_classic_set(q);
    // Polymorph's present tint stops on Classic (D39G: no flash there), and
    // does not come back with a switch to Polymorph.
    if(q) screen_flash(0);
    psx_mod_set_render_thread(render_thread_wanted());
    ++world_switches;
    std::fprintf(stderr,"[TTK renderer] %s (switch %llu, field %llu)\n",q?"classic":"polymorph",
        (unsigned long long)world_switches,(unsigned long long)s_frame_count);
}
void redraw_only_flip(CPUState*,uint32_t) {
    if(!psx_mod_replay_active()) {
        world_renderer_apply();
        const bool loading=loading_logo_flip();   // D17U2: what the real image shows
        // D19AM: a title load is a scene's blocking load (sub-state 0) and
        // then its spinner (1). The game flips an empty buffer as the spinner
        // starts, and the spinner's first images (one to three) draw the
        // backdrop before its texture is back in VRAM after the level load:
        // 50 to 130 ms of black, the original's own. The backdrop does not
        // move, and the coin (our mesh) and the menu (its layer) are drawn
        // over the picture, so once the blocking load has shown a loading
        // image, that picture is kept through the spinner.
        static bool shown_loading=false,holding=false;
        const uint16_t sub=psx_mod_read_half(demo_load);
        const bool title_load=title_loading_live() && sub<=1;
        if(!title_load) shown_loading=holding=false;
        else if(loading && sub==0) {shown_loading=true;holding=false;}
        else holding=shown_loading;
        screen_fade_title_hold(holding,shown_loading);
    }
    near_clip_flip();
    if(psx_mod_replay_active()) return;
    psx_mod_live_draw_skip_arm(redraw_only_submit);
    if(redraw_only_submit) redraw_only_trace("flip armed");
    redraw_only_submit=false;
}
void composition_hook(CPUState* cpu,uint32_t address) {
    if(address==composition && !psx_mod_replay_active()) {
        live_redraw_only=redraw_only_submit=false;
        psx_mod_live_draw_skip_enable(replay_on && interp_replay && redraw_only_switch());
    }
    if(address!=composition || psx_mod_replay_active() || !replay_on || !interp_replay) return;
    const bool fe=frontend_composition(cpu);
    if(!fe && (cpu->gpr[31]!=composition_ret || psx_mod_read_word(0x800c27bc)!=1)) return;
    if(continuous_timeline() && !fe && !replay_gameplay_context()) return;
    redraw_only_decide(!fe);
    capture(cpu,fe ? frontend_image : gameplay_image);
}
void impact_tags_scan();
void capture(CPUState* cpu,int kind) {
    ++captures;
    static uint64_t load_epoch=~uint64_t(0),field0=0,last_field=0;
    static double host0=0;
    static int last_kind=gameplay_image;
    static bool last_menu=false;
    const uint64_t field=s_frame_count, epoch=psx_mod_savestate_loads();
    const double host_now=1000.0*SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency();
    // D17T/D17U: never blend across a switch between gameplay, frontend and
    // loading images, or across a gap in frontend or loading images (a demo
    // scene loading, a load starting).
    const bool switched=kind!=last_kind || (kind!=gameplay_image && field-last_field>15);
    double& interval_ms=kind==loading_image_kind ? loading_interval_ms : frontend_interval_ms;
    if(kind!=gameplay_image && !switched && field>last_field) interval_ms+=((double)(field-last_field)*(1000.0/59.94)-interval_ms)*0.25;
    // A load starts at the mode's pace: 6 fields in the frontend, 2 in gameplay.
    if(switched && kind==loading_image_kind) loading_interval_ms=(psx_mod_read_half(game_mode)==0 ? 6.0 : 2.0)*1000.0/59.94;
    if(switched && kind==frontend_image) ++frontend_resets;
    if(switched && kind==loading_image_kind) ++loading_resets;
    last_kind=kind; last_field=field;
    if(kind==frontend_image) ++frontend_captures;
    if(kind==loading_image_kind) ++loading_captures;
    // D19O: menu images (game mode 0) keep the last redraw on screen through
    // a reset; see menu_alone.
    const bool menu=kind!=gameplay_image && psx_mod_read_half(game_mode)==0;
    if(epoch!=load_epoch || field<field0 || timeline_clock_reset || switched || std::fabs(host_now-(host0+(double)(field-field0)*(1000.0/59.94)))>100.0) {
        reset_timeline(menu && last_menu && epoch==load_epoch); load_epoch=epoch; field0=field;
        host0=host_now; timeline_clock_reset=false;
    }
    last_menu=menu;
    if(menu) menu_field=field;
    // Follow sustained host/guest clock phase error gradually. Keep pose
    // intervals monotonic and avoid turning a startup stall into a permanent
    // extra delay larger than the retained snapshot history.
    if(continuous_timeline()) {
        const double error=host_now-(host0+(double)(field-field0)*(1000.0/59.94));
        host0+=std::clamp(error*.05,-1.0,1.0);
    }
    const double pose_ms=host0+(double)(field-field0)*(1000.0/59.94);
    // Reuse the oldest slot; its redraws are no longer on screen.
    Frame* f=nullptr;
    for(auto& c:frames) if(!c.valid) {f=&c;break;}
    if(!f) {
        f=&frames[0];
        for(auto& c:frames) if(c.serial<f->serial) f=&c;
    }
    if(f->valid && continuous_timeline()) for(int i=0;i<f->njobs;++i)
        if(f->target[i]>host_now) {++response_future_evictions;break;}
    if(f->valid) feed_forget(f->serial);   // D53A: the slot's image is replaced
    release_jobs(*f);
    f->valid=false;
    const int slot=(int)(f-frames);
    // D49A: tag new beam impact glows and sparks before the workers see them.
    if(kind==gameplay_image) impact_tags_scan();
    if(!psx_mod_replay_publish(slot,cpu)) return;
    ++publishes;
    f->serial=++serial; f->time_ms=pose_ms;
    // The previous frame's flip (0x8001fa78: buffer index 0x800bdbd0, then
    // PutDispEnv of DISPENV 0x800d1cfc + index*0x74) is seen by the presenter
    // only at the next VBlank. If it is still pending, count it now: this
    // frame's image is shown two display changes after that flip.
    {
        const uint32_t index=psx_mod_read_word(0x800bdbd0);
        const int guest_y=index<8 ? (int16_t)psx_mod_read_half(0x800d1cfc+index*0x74+2) : -1;
        const int shown_y=psx_mod_present_display_y();
        f->flips=psx_mod_present_flips()+((guest_y>=0 && shown_y>=0 && guest_y!=shown_y) ? 1u : 0u);
        if(guest_y>=0 && shown_y>=0 && guest_y!=shown_y) ++pending_flips;
    }
    f->slot=slot;
    f->flash=screen_flash_read();
    f->night_vision=night_vision_look_live();
    f->duke_word=psx_mod_read_word(0x800d7198);
    f->valid=true;
    f->frontend=kind!=gameplay_image;
    f->loading=kind==loading_image_kind;
    f->vista=title_vista_live();
    f->logo=f->loading ? drawn_logo_angle() : 0;
    f->menu_mode=psx_mod_read_half(game_mode)==0;
    f->menu=kind==frontend_image || (f->loading && f->menu_mode) ? menu_signature() : 0;
    f->menu_rev=ttk_menu_drawn_rev();
    if(f->menu && f->menu!=captured_menu) {
        // D19C diagnostics: a new menu image. Pair it with a press made since
        // the previous change (within 1 s).
        const double press=ttk_frontend_press_ms();
        MenuLatency& last=menu_latency[(menu_latency_n+31)%32];
        if(captured_menu && press>0 && host_now-press<3000.0 && (!menu_latency_n || press>last.press_ms)) {
            MenuLatency& e=menu_latency[menu_latency_n++%32];
            e=MenuLatency{}; e.press_ms=press; e.guest_ms=host_now-press; e.from=captured_menu; e.to=f->menu; e.fields=(uint32_t)(field-ttk_frontend_press_field()); e.loading=f->loading;
        }
        captured_menu=f->menu;
    }
    if(f->loading) {f->state.nactors=0;f->state.has_pivot=f->state.faces=false;f->state.carried=view_carried_yaw();read_camera(f->state.camera);}
    else capture_state(f->state);
    static const bool pose_trace=std::getenv("DNTTK_POSE_TRACE")!=nullptr;
    if(pose_trace) std::fprintf(stderr,
        "[pose] serial=%llu field=%llu pose_ms=%.3f host_ms=%.3f eye=%d,%d,%d\n",
        (unsigned long long)f->serial,(unsigned long long)field,pose_ms,host_now,
        f->state.camera.pos[0],f->state.camera.pos[1],f->state.camera.pos[2]);
    static const bool nostate=std::getenv("DNTTK_REPLAY_NOSTATE")!=nullptr;
    if(!nostate && render_state_size()<=sizeof f->render) render_state_save(f->render);
    else if(!nostate) {   // D41M: a state that no longer fits loses every redraw's lights, say so
        static bool told;if(!told) {told=true;std::fprintf(stderr,"[TTK redraw] draw-time state %zu bytes does not fit %zu: redraws run without it\n",render_state_size(),sizeof f->render);}
    }
    f->near=near_clip_frame_state();
    // Record this frame's transforms; redraws of the previous frame are queued
    // when this composition ends (composition_end), with both sets complete.
    f->nxf=0; f->xf_done=false;
    rec_frame=f;
    if(kind==gameplay_image) feed_capture(*f);   // D53A
}

// Worker process: draw a published frame (memory and CPU already loaded).
PSX_RL const uint8_t* sub_table=nullptr; PSX_RL_COPY(sub_table)
PSX_RL uint32_t sub_n=0, sub_cursor=0;
PSX_RL_COPY(sub_n) PSX_RL_COPY(sub_cursor)
// D14H: the late and body cameras for this redraw (replay_body_camera).
// third (D10I): his turn about the pivot, and the eye and view translation the
// other draws use, kept while his own are in the camera.
PSX_RL_OBJ struct BodyCamera {bool valid=false,body=false; int16_t rot[2][9],view[2][9];
    bool third=false; double turn=0,pivot[3]{}; int32_t eye[2][3]{};} body_camera;
PSX_RL_COPY(body_camera)
// D17AY: this redraw's in-between object poses and its place in the timeline.
PSX_RL_OBJ struct DrawPoses {bool valid=false,tick=false; uint64_t serial=0; float alpha=0; uint32_t n=0; ObjectPose pose[max_poses];} draw_poses;
PSX_RL_COPY(draw_poses)
// D44A: the earthquake (earthquake.inc) in the camera of the image being
// drawn: the eye moved by dy and the view turned by yaw about the eye. cam[0]
// is what every draw sees; in first person Duke's own draw (arms, weapon,
// legs) keeps cam[1], the steady camera, as Duke 3D draws its weapon over the
// shaking world. A redraw takes its base frame's offset (render state): the
// tic's offset holds between game frames, never blended. Live, the steady
// camera comes back when the composition ends (or at the next camera update),
// in each field nothing else has changed since.
PSX_RL_OBJ struct QuakeCamera {bool valid=false,eye=false,duke=false,live=false; CameraState cam[2];} quake_cam;
PSX_RL_COPY(quake_cam)
PSX_RL uint64_t quake_live=0,quake_redraws=0,quake_restores=0,quake_kept=0;   // statistics; a redraw counts its own
void write_camera(const CameraState& c,bool rotation) {
    if(rotation) for(int i=0;i<9;++i) {
        psx_mod_write_half(camera_base+2*i,(uint16_t)c.rot[i]);
        psx_mod_write_half(camera_base+0x20+2*i,(uint16_t)c.view[i]);
    }
    for(int i=0;i<3;++i) {
        psx_mod_write_word(camera_base+0x14+4*i,(uint32_t)c.pos[i]);
        psx_mod_write_word(camera_base+0x34+4*i,(uint32_t)c.view_t[i]);
        psx_mod_write_word(camera_base+0x64+4*i,(uint32_t)c.anchor[i]);
    }
}
// Yaw about the world's vertical (+Z toward +X is a turn right), then the eye
// (+0x14, the view translation +0x34 and the anchor +0x64 with it) down by dy.
void quake_turn(int16_t row[3],double c,double s) {
    const double x=row[0],z=row[2];
    row[0]=(int16_t)std::lround(std::clamp(x*c+z*s,-32768.0,32767.0));
    row[2]=(int16_t)std::lround(std::clamp(z*c-x*s,-32768.0,32767.0));
}
void quake_shake(CameraState& q,double dy,double yaw) {
    const double c=std::cos(yaw),s=std::sin(yaw);
    if(yaw!=0) {
        for(int r=0;r<3;++r) {quake_turn(q.rot+3*r,c,s);quake_turn(q.view+3*r,c,s);}
        const double ax=q.anchor[0]-q.pos[0],az=q.anchor[2]-q.pos[2];
        q.anchor[0]=q.pos[0]+(int32_t)std::lround(ax*c+az*s);
        q.anchor[2]=q.pos[2]+(int32_t)std::lround(az*c-ax*s);
    }
    const int32_t d=(int32_t)std::lround(dy);
    q.pos[1]+=d; q.view_t[1]+=d; q.anchor[1]+=d;
}
void quake_begin(bool live) {
    quake_cam={};
    double dy=0,yaw=0; bool eye=false;
    if(!earthquake_image(dy,yaw,eye)) return;
    read_camera(quake_cam.cam[1]);
    quake_cam.cam[0]=quake_cam.cam[1];
    quake_shake(quake_cam.cam[0],dy,yaw);
    write_camera(quake_cam.cam[0],true);
    // A late first-person redraw switches the rotation per draw itself
    // (replay_body_camera): its world rotation turns, Duke's stays.
    if(body_camera.valid) {
        std::memcpy(body_camera.rot[0],quake_cam.cam[0].rot,sizeof body_camera.rot[0]);
        std::memcpy(body_camera.view[0],quake_cam.cam[0].view,sizeof body_camera.view[0]);
        if(body_camera.third && yaw!=0) {   // in third person Duke shakes with the world
            const double c=std::cos(yaw),s=std::sin(yaw);
            for(int r=0;r<3;++r) {quake_turn(body_camera.rot[1]+3*r,c,s);quake_turn(body_camera.view[1]+3*r,c,s);}
        }
    }
    quake_cam.valid=true; quake_cam.eye=eye; quake_cam.live=live;
    ++(live ? quake_live : quake_redraws);
}
void quake_end() {
    if(!quake_cam.valid) return;
    if(quake_cam.live) {
        CameraState now; read_camera(now);
        const CameraState& w=quake_cam.cam[quake_cam.duke];
        const CameraState& c=quake_cam.cam[1];
        const bool rot=!std::memcmp(now.rot,w.rot,sizeof now.rot) && !std::memcmp(now.view,w.view,sizeof now.view);
        // The composition derives the eye (+0x14) and the view translation
        // (+0x34) again from the anchor (0x80039c7c, +-1 rounding): within 2
        // units of the shaken eye they are ours, and get the steady eye back.
        auto near=[&](const int32_t v[3]) {for(int i=0;i<3;++i) if(std::abs(v[i]-w.pos[i])>2) return false; return true;};
        const bool pos=!std::memcmp(now.pos,w.pos,sizeof now.pos) || near(now.pos);
        const bool vt=!std::memcmp(now.view_t,w.view_t,sizeof now.view_t) || near(now.view_t);
        const bool an=!std::memcmp(now.anchor,w.anchor,sizeof now.anchor);
        if(rot) for(int i=0;i<9;++i) {psx_mod_write_half(camera_base+2*i,(uint16_t)c.rot[i]);psx_mod_write_half(camera_base+0x20+2*i,(uint16_t)c.view[i]);}
        for(int i=0;i<3;++i) {
            if(pos) psx_mod_write_word(camera_base+0x14+4*i,(uint32_t)c.pos[i]);
            if(vt) psx_mod_write_word(camera_base+0x34+4*i,(uint32_t)c.pos[i]);
            if(an) psx_mod_write_word(camera_base+0x64+4*i,(uint32_t)c.anchor[i]);
        }
        ++((rot && pos && vt && an) ? quake_restores : quake_kept);
        static const bool trace=std::getenv("DNTTK_QUAKE_TRACE")!=nullptr;
        if(trace && !(rot && pos && vt && an)) {
            std::fprintf(stderr,"[TTK quake] end kept rot=%d pos=%d vt=%d an=%d duke=%d now pos %d %d %d vt %d %d %d an %d %d %d rot0 %d %d %d | wrote pos %d %d %d vt %d %d %d an %d %d %d rot0 %d %d %d\n",rot,pos,vt,an,quake_cam.duke,
                now.pos[0],now.pos[1],now.pos[2],now.view_t[0],now.view_t[1],now.view_t[2],now.anchor[0],now.anchor[1],now.anchor[2],now.rot[0],now.rot[1],now.rot[2],
                w.pos[0],w.pos[1],w.pos[2],w.view_t[0],w.view_t[1],w.view_t[2],w.anchor[0],w.anchor[1],w.anchor[2],w.rot[0],w.rot[1],w.rot[2]);
        }
    }
    quake_cam={};
}
// D49: in a late first-person redraw Duke and his gun are drawn as if turned
// to the late view (D14H body camera), but the world, Duke's beams with it,
// is drawn about 90 ms back under that view: a beam fired while turning
// stayed where the crosshair had been. Each of Duke's view-aimed beams
// (weapon_aim.cpp records the view it was aimed from) is moved in this
// worker's copy only, by the change from that view to the one drawn: q ->
// eye + Rl^T Rs (q - shot eye). It then leaves the gun the way it did on
// screen at its shot, with Duke's motion since. Origin and start always; the
// end too unless the beam is locked on an actor (it stays on the actor); its
// angles then point from the moved origin to the end.
// Gameplay, hits and the beam's real line are untouched.
void beam_rows(const double f[3],double r[9]) {
    const double h=std::hypot(f[0],f[2]);
    const double sy=h>1e-9?f[0]/h:0.0,cy=h>1e-9?f[2]/h:1.0,sp=std::clamp(f[1],-1.0,1.0),cp=h;
    const double m[9]={cy,0,-sy,-sy*sp,cp,-cy*sp,sy*cp,sp,cy*cp};
    std::memcpy(r,m,sizeof m);
}
// The beam's angles (+0x24 yaw, +0x26 pitch, 4096 a turn; the updater's
// matrix 0x8002b1b4, direction (sin y cos p, -sin p, cos y cos p)) orient its
// drawn streak: point them from the origin record to the end, as the updater
// built them.
void beam_aim_angles(uint32_t a,uint32_t rec) {
    double w[3],n=0;
    for(int k=0;k<3;++k) {w[k]=(double)(int32_t)psx_mod_read_word(a+0x34+4*k)-(double)(int32_t)psx_mod_read_word(rec+4*k);n+=w[k]*w[k];}
    if(n<=1.0) return;
    n=std::sqrt(n);
    const double k=2048.0/3.14159265358979;
    auto unit=[&](double x){long u=std::lround(x*k)%4096; if(u>=2048) u-=4096; if(u<-2048) u+=4096; return (uint16_t)(int16_t)u;};
    psx_mod_write_half(a+0x24,unit(std::atan2(w[0],w[2])));
    psx_mod_write_half(a+0x26,unit(-std::asin(std::clamp(w[1]/n,-1.0,1.0))));
}
void beams_follow_view(const CameraState& c) {
    double rl[9];
    for(int r=0;r<3;++r) {
        double n=0; for(int k=0;k<3;++k) n+=(double)c.rot[3*r+k]*c.rot[3*r+k];
        n=std::sqrt(n); if(n<1024) return;
        for(int k=0;k<3;++k) rl[3*r+k]=c.rot[3*r+k]/n;
    }
    static const bool trace=std::getenv("DNTTK_BEAM_FOLLOW_TRACE")!=nullptr;
    for(uint32_t i=0;i<100;++i) {
        const uint32_t a=0x800da978u+i*0x60u;
        if(!psx_mod_read_half(a) || psx_mod_read_byte(a+0x30)!=15 || psx_mod_read_word(a+0x10)!=duke) continue;
        uint32_t rec=0; double eye[3],fwd[3];
        if(!aim_beam_view(a,rec,eye,fwd)) continue;
        double rs[9]; beam_rows(fwd,rs);
        auto move=[&](uint32_t at) {
            double d[3],v[3];
            for(int k=0;k<3;++k) d[k]=(double)(int32_t)psx_mod_read_word(at+4*k)-eye[k];
            for(int r=0;r<3;++r) v[r]=rs[3*r]*d[0]+rs[3*r+1]*d[1]+rs[3*r+2]*d[2];
            for(int k=0;k<3;++k) psx_mod_write_word(at+4*k,(uint32_t)(int32_t)std::lround(c.pos[k]+rl[k]*v[0]+rl[3+k]*v[1]+rl[6+k]*v[2]));
        };
        const int16_t yaw0=(int16_t)psx_mod_read_half(a+0x24);
        move(rec); move(a+4);
        const bool locked=psx_mod_read_word(a+0x14)!=0;
        if(!locked) move(a+0x34);
        beam_aim_angles(a,rec);
        if(trace) std::fprintf(stderr,"[TTK beam follow] %08x lock %d eye %.0f,%.0f,%.0f -> %d,%d,%d fwd %.3f,%.3f,%.3f -> %.3f,%.3f,%.3f yaw %d -> %d\n",a,locked?1:0,eye[0],eye[1],eye[2],
            c.pos[0],c.pos[1],c.pos[2],fwd[0],fwd[1],fwd[2],rl[6],rl[7],rl[8],yaw0,(int16_t)psx_mod_read_half(a+0x24));
    }
}
// D49 part 2: the beam's drawn root on the drawn barrel. The first-person gun
// is shown in its own presentation pose (ready pose, kick, per-weapon offsets)
// with the body camera, so a beam moved with the view still started beside
// the barrel. At the list step after Duke's draw (first_person.inc, the world
// camera just restored; projectiles are drawn after the actors), every one of
// Duke's view-aimed beams gets its origin on the barrel tip Duke's draw
// recorded (view frame) under the world camera, and its angles pointed from
// it to the end. Worker copy only.
PSX_RL bool beam_follow_job=false;
PSX_RL_COPY(beam_follow_job)
void beam_roots_at_barrel() {
    if(!psx_mod_replay_active() || !beam_follow_job || !body_camera.valid || body_camera.body) return;
    static const bool trace=std::getenv("DNTTK_BEAM_FOLLOW_TRACE")!=nullptr;
    double vm[3];
    if(!first_person_drawn_muzzle(vm)) {if(trace) std::fprintf(stderr,"[TTK beam root] no barrel\n"); return;}
    double rl[9],e[3];
    for(int r=0;r<3;++r) {
        double n=0; for(int k=0;k<3;++k) {const double x=(int16_t)psx_mod_read_half(camera_base+2*(3*r+k)); n+=x*x;}
        n=std::sqrt(n); if(n<1024) return;
        for(int k=0;k<3;++k) rl[3*r+k]=(int16_t)psx_mod_read_half(camera_base+2*(3*r+k))/n;
    }
    for(int k=0;k<3;++k) e[k]=(int32_t)psx_mod_read_word(camera_base+0x14+4*k);
    double q[3];
    for(int k=0;k<3;++k) q[k]=e[k]+rl[k]*vm[0]+rl[3+k]*vm[1]+rl[6+k]*vm[2];
    for(uint32_t i=0;i<100;++i) {
        const uint32_t a=0x800da978u+i*0x60u;
        if(!psx_mod_read_half(a) || psx_mod_read_byte(a+0x30)!=15 || psx_mod_read_word(a+0x10)!=duke) continue;
        uint32_t rec=0; double eye[3],fwd[3];
        if(!aim_beam_view(a,rec,eye,fwd)) continue;
        if(trace) std::fprintf(stderr,"[TTK beam root] %08x from %d,%d,%d to %.0f,%.0f,%.0f view %.0f,%.0f,%.0f\n",a,(int32_t)psx_mod_read_word(rec),(int32_t)psx_mod_read_word(rec+4),(int32_t)psx_mod_read_word(rec+8),q[0],q[1],q[2],vm[0],vm[1],vm[2]);
        for(int k=0;k<3;++k) {psx_mod_write_word(rec+4*k,(uint32_t)(int32_t)std::lround(q[k]));psx_mod_write_word(a+4+4*k,(uint32_t)(int32_t)std::lround(q[k]));}
        beam_aim_angles(a,rec);
    }
}
// D49C: the energy beam's look moves with the redraw's clock. The beam draw
// 0x80072868 bends each of its +0x1c strands into a wave over N segments
// (short 0x800c3b3c): strand phase from +0x40, advanced 2*(4096/N) per strand
// each draw, and alternates its stripe colors by the draw count +0x58. The
// game draws once per game frame and every redraw reloads that frame's
// memory, so between two game frames the wave and stripes stood still (about
// 30 steps a second under 120/180 Hz redraws). Here, in the worker's copy
// only, each beam's phase is moved by beam_t game frames of its own per-draw
// advance, taken the short way round a 4096 turn (2454 = -1642 at N 10 with
// 3 strands: the wave seen at the game's rate flows from the gun), and the
// draw count by whole frames on the same clock. Every beam, any owner.
PSX_RL uint64_t beam_anims=0;
PSX_RL_COPY(beam_anims)
void beams_animate(double t) {
    const int n=(int16_t)psx_mod_read_half(0x800c3b3cu);
    if(n<=0 || n>256 || !(t>-2.0 && t<2.0)) return;
    const int seg=(int16_t)(4096/n);
    for(uint32_t i=0;i<100;++i) {
        const uint32_t a=0x800da978u+i*0x60u;
        if(!psx_mod_read_half(a) || psx_mod_read_byte(a+0x30)!=15) continue;
        const int32_t strands=(int32_t)psx_mod_read_word(a+0x1c);
        if(strands<=0 || strands>64) continue;
        auto turn=[](long d){d%=4096; if(d>=2048) d-=4096; if(d<-2048) d+=4096; return d;};
        const long d40=turn((long)strands*2*seg), d5a=turn((long)strands*(4096/strands));
        static const bool trace=std::getenv("DNTTK_BEAM_ANIM_TRACE")!=nullptr;
        if(trace) std::fprintf(stderr,"[TTK beam anim] %08x t %.3f phase %u -> %u count %d -> %d\n",a,t,
            psx_mod_read_half(a+0x40),(uint32_t)((psx_mod_read_word(a+0x40)+(uint32_t)(int32_t)std::lround(t*d40))&0xffff),
            (int16_t)psx_mod_read_half(a+0x58),(int16_t)psx_mod_read_half(a+0x58)+(int)std::floor(t));
        psx_mod_write_word(a+0x40,psx_mod_read_word(a+0x40)+(uint32_t)(int32_t)std::lround(t*d40));
        psx_mod_write_half(a+0x5a,(uint16_t)(psx_mod_read_half(a+0x5a)+(int16_t)std::lround(t*d5a)));
        psx_mod_write_half(a+0x58,(uint16_t)(psx_mod_read_half(a+0x58)+(int16_t)std::floor(t)));
        ++beam_anims;
    }
}
#include "impact_follow.inc"
#include "bolt_barrel.inc"
#include "redraw_check.inc"
#include "redraw_t_check.inc"
// D23N4 D3 (developer, note 487): which host state a full job leaves behind
// that the next run of the same job reads. DNTTK_N4_STATEDIFF=file (from
// "nm -S -C --defined-only" of this executable: data and bss objects) with
// DNTTK_N4_SELF=1 and DNTTK_N4_VERIFY_FIRST=N: the process's static objects
// are taken at a job's start and again before its second full run; each
// object that differs is counted against whether the two runs' streams were
// identical. Objects up to 1 MB are compared whole, larger ones by 4 KB page
// hashes, only with DNTTK_N4_STATEDIFF_BIG=1 (trace rings left out).
// "[n4 state]" lines on stderr.
namespace sd {
struct Sym {uintptr_t a;size_t n;std::string name;bool big;};
std::vector<Sym> syms;std::vector<uint8_t> snap;std::vector<uint64_t> hashes;std::vector<uint32_t> changed;
std::vector<uint64_t> in_diff,in_same;uint64_t jobs_diff=0,jobs_same=0;bool loaded=false;
const char* path() {static const char* p=std::getenv("DNTTK_N4_STATEDIFF");return p;}
uint64_t page_hash(const uint8_t* p,size_t n) {uint64_t h=1469598103934665603ull;for(size_t i=0;i+8<=n;i+=8) {uint64_t v;std::memcpy(&v,p+i,8);h=(h^v)*1099511628211ull;h^=h>>29;}return h;}
bool load() {
    if(loaded) return !syms.empty();
    loaded=true;
    FILE* f=std::fopen(path(),"r");if(!f) return false;
    char line[1024];uintptr_t ram_nm=0;std::vector<Sym> all;
    while(std::fgets(line,sizeof line,f)) {
        unsigned long long a=0,n=0;char t=0;char name[900]={};
        if(std::sscanf(line,"%llx %llx %c %899[^\n]",&a,&n,&t,name)!=4) continue;
        if(!std::strcmp(name,"g_psx_ram")) ram_nm=(uintptr_t)a;
        if(!n || !std::strchr("bBdD",t)) continue;
        const std::string s(name);
        if(s.find("trace")!=std::string::npos || s.find("ring")!=std::string::npos || s.find("_log")!=std::string::npos || s.find("taps")!=std::string::npos || s.find("sio_")!=std::string::npos || s.find("n4cost")!=std::string::npos || s.find("sd::")!=std::string::npos) continue;
        static const bool big=[]{const char* t=std::getenv("DNTTK_N4_STATEDIFF_BIG");return t && t[0]=='1';}();
        if(n>(1u<<20) && !big) continue;
        all.push_back({(uintptr_t)a,(size_t)n,s,n>(1u<<20)});
    }
    std::fclose(f);
    if(!ram_nm) return false;
    const uintptr_t base=(uintptr_t)&g_psx_ram-ram_nm;
    size_t small=0,big=0;
    for(auto& s:all) {s.a+=base;(s.big?big:small)+=s.n;syms.push_back(s);}
    std::fprintf(stderr,"[n4 state] %zu objects, %.1f MB compared whole, %.1f MB by page hashes\n",syms.size(),small/1e6,big/1e6);
    in_diff.assign(syms.size(),0);in_same.assign(syms.size(),0);
    return true;
}
// Take every object (A); with `cmp`, list those that differ from A instead.
void take(bool cmp) {
    size_t o=0,h=0;if(!cmp) {snap.clear();hashes.clear();} else changed.clear();
    for(uint32_t i=0;i<syms.size();++i) {
        const Sym& s=syms[i];const uint8_t* p=(const uint8_t*)s.a;
        if(!s.big) {
            if(!cmp) snap.insert(snap.end(),p,p+s.n); else if(std::memcmp(snap.data()+o,p,s.n)) changed.push_back(i);
            o+=s.n;
        } else {
            bool any=false;
            for(size_t q=0;q<s.n;q+=4096,++h) {const uint64_t v=page_hash(p+q,std::min<size_t>(4096,s.n-q));if(!cmp) hashes.push_back(v); else if(hashes[h]!=v) any=true;}
            if(cmp && any) changed.push_back(i);
        }
    }
}
void result(bool same) {
    ++(same?jobs_same:jobs_diff);
    for(uint32_t i:changed) ++(same?in_same:in_diff)[i];
    if((jobs_same+jobs_diff)%16) return;
    std::vector<uint32_t> ord;for(uint32_t i=0;i<syms.size();++i) if(in_diff[i]) ord.push_back(i);
    std::sort(ord.begin(),ord.end(),[](uint32_t a,uint32_t b){const double ra=(in_diff[a]+1.0)/(in_same[a]+1.0),rb=(in_diff[b]+1.0)/(in_same[b]+1.0);return ra!=rb?ra>rb:in_diff[a]>in_diff[b];});
    std::fprintf(stderr,"[n4 state %ld] second runs identical %llu, differing %llu; objects changed by the first run (in differing / in identical jobs):",(long)getpid(),(unsigned long long)jobs_same,(unsigned long long)jobs_diff);
    for(size_t k=0;k<ord.size() && k<40;++k) std::fprintf(stderr," %s %llu/%llu;",syms[ord[k]].name.c_str(),(unsigned long long)in_diff[ord[k]],(unsigned long long)in_same[ord[k]]);
    std::fprintf(stderr,"\n");
}
}  // namespace sd
// D23N5 (render_worker.c): a developer re-run of a job holds the first run's clock.
extern "C" PSX_RL uint32_t g_psx_rw_clock_last,g_psx_rw_clock_repeat;
extern "C" PSX_RL int g_psx_rw_pin_last;
extern "C" void ttk_fast_timing_job(int on);
extern "C" PSX_RL int g_psx_rw_lean_suspend,g_render_replay_record;
int worker_draw(CPUState* source,const void* params,uint32_t len) {
    // D23N1: one clock for everything this job draws from the time (live_env.h).
    // The lamp bake table is held the same way (lamp_bake_map.h).
    // D23N4 (note 487): held at the outermost call only. A job run again
    // inside a job (the developer checks' reference and self runs, N4b's
    // fallback) keeps the outer job's clock and table; before, its own hold
    // took another clock and its release left the rest of the outer job on
    // the live clock (note 483 section 5's non-repeatable jobs).
    static PSX_RL int clock_depth=0;
    // D23AK: a re-run on the first run's clock (g_psx_rw_clock_repeat) also reads
    // the bake half the first run pinned, so a bake published in between does
    // not make the two runs differ.
    struct ClockHold {ClockHold(){if(clock_depth++) return;const uint32_t t=g_psx_rw_clock_repeat?g_psx_rw_clock_repeat:(uint32_t)SDL_GetTicks();g_psx_rw_clock_last=t;ttk_draw_clock_hold(t?t:1u);
        if(g_psx_rw_clock_repeat) lamp_bake_pin_half(g_psx_rw_pin_last); else {lamp_bake_pin(true);g_psx_rw_pin_last=lamp_bake_pinned();}} ~ClockHold(){if(--clock_depth) return;ttk_draw_clock_hold(0);lamp_bake_pin(false);}} clock_hold;
    // D23AK (developer PSX_RW_LEAN=1): the outermost job of a worker runs the
    // fast CPU timing model (fast_timing.c); the lean check's reference run
    // (g_psx_rw_lean_suspend) keeps the accurate one.
    struct FtJob {bool set=false;FtJob(){
        static const bool lean=[]{const char* e=std::getenv("PSX_RW_LEAN");return e && e[0]=='1';}();
        if(lean && clock_depth==1 && g_render_replay_record && !g_psx_rw_lean_suspend) {ttk_fast_timing_job(1);set=true;}}
        ~FtJob(){if(set) ttk_fast_timing_job(0);}} ft_job;
    const uint64_t quality_start=quality_profile()?SDL_GetPerformanceCounter():0;
    quality_actor_start=quality_actor_ticks=quality_actor_count=0;
    const uint64_t hits0=substituted,miss0=sub_misses;
    if(len<sizeof(Params)) return 0;
    Params p;
    std::memcpy(&p,params,sizeof p);
#if defined(__linux__)   // the rebuild checks of redraw_check.inc (forked workers only)
    // D23N4b cost (developer, DNTTK_N4_COST=1, note 487): this job's class
    // and time at the outermost call (redraw_check.inc).
    struct JobT {uint64_t c0;int cls=-1;bool outer;JobT():c0(n1::cnow()),outer(n1::cost.depth++==0){if(outer) n1::cost.recorded=false;}
        ~JobT(){--n1::cost.depth;if(!c0 || !outer) return;const int k=cls>=0?cls:(n1::cost.recorded?0:3);++n1::cost.n[k];n1::cost.t[k]+=__rdtsc()-c0;
            const uint64_t all=n1::cost.n[0]+n1::cost.n[1]+n1::cost.n[2]+n1::cost.n[3];if(all==1 || all%256==0) n1::cost_report();}} job_t;
    // D23N4b (developer, DNTTK_N4_REBUILD=1, off by default): a later job of a
    // frame may rebuild in place (redraw_n2.inc); its image is saved first so
    // a rebuild that is flagged falls back to the full job.
    static PSX_RL_OBJ std::vector<uint8_t> n4b_image;bool n4b_saved=false;
    const uint64_t n4b_t0=SDL_GetPerformanceCounter();
    static bool n4b_self_restore=false;
    auto self_cmp=[]{static const bool v=[]{const char* t=std::getenv("DNTTK_N4_SELF");return t && t[0]=='1';}();return v;};
    if(n4b_self_restore) {n4b_self_restore=false;n1::n4b_allowed=true;}
    if(n1::n4b_on() && n1::n4b_allowed && !(p.flags&4) && n1::prev.serial==p.serial && n1::prev.alpha!=p.alpha) {
        const uint64_t c0=n1::cnow();
        n4b_image.resize(render_replay_image_bytes());render_replay_image_save(n4b_image.data());n4b_saved=true;
        if(c0) {n1::cost.save+=__rdtsc()-c0;++n1::cost.saves;}
    }
    // D23N4b developer comparison, reference first (DNTTK_N4_VERIFY_FIRST=N):
    // every Nth candidate job is first run in full from its image, not
    // recorded, into a scratch stream; then the job runs as N4b runs it
    // (rebuild, or fallback) and its stream is compared with the reference.
    static const int n4b_vfirst=[]{const char* t=std::getenv("DNTTK_N4_VERIFY_FIRST");return t?std::atoi(t):0;}();
    static unsigned n4b_vfc=0;static PSX_RL_OBJ std::vector<uint32_t> n4b_ref;bool n4b_ref_ok=false;
    if(n4b_saved && n4b_vfirst>0 && ++n4b_vfc%(unsigned)n4b_vfirst==0) {
        uint32_t nw0=0;uint32_t* base=const_cast<uint32_t*>(render_replay_record_words(&nw0));
        std::vector<uint32_t> pre(base,base+nw0);
        n4b_ref.assign(1u<<20,0);render_replay_record_begin(n4b_ref.data(),1u<<20);
        n1::n4b_allowed=false;n1::n4b_norecord=true;n1::n4b_ot_take=true;
        if(n1::ct_on()) g_psx_mod_hook_observer=n1::ct_observe;
        const bool sdo=sd::path() && self_cmp() && sd::load();
        if(sdo) sd::take(false);   // D3: the host state at the job's start
        const int r=worker_draw(source,params,len);
        if(n1::ct_on()) {g_psx_mod_hook_observer=nullptr;n1::ct_ref=n1::ct_cur;n1::ct_ram_ref=n1::ct_ram_cur;n1::ct_mod_ref=n1::ct_mod_cur;}
        n1::n4b_allowed=true;n1::n4b_norecord=false;
        // DNTTK_N4_SELF=1 (developer, note 483): the job then runs in full
        // again instead of rebuilding: is a full job repeatable after the
        // reference run?
        static const bool self=[]{const char* t=std::getenv("DNTTK_N4_SELF");return t && t[0]=='1';}();
        if(self) {n1::n4b_allowed=false;n4b_self_restore=true;}
        int of=0;const uint32_t nr=render_replay_record_end(&of);n4b_ref.resize(nr);n4b_ref_ok=r && !of;
        render_replay_image_load(n4b_image.data());render_replay_reset_channel();
        render_replay_record_begin(base,1u<<20);if(nw0) render_replay_record_splice(pre.data(),nw0);
        if(sdo) sd::take(true);    // D3: what the first run left changed
    }
#endif
    bolt_barrel_job=(p.flags&64)!=0;   // D49E
    if(p.magic!=0x54544b32u || sizeof(Params)+(uint64_t)p.nmats*sizeof(MatPatch)>len) return 0;
    // Developer mask DNTTK_INTERP_CAM: 1 rotation, 2 anchor/distance/room,
    // 4 view matrix +0x20/+0x34, 8 eye position +0x14 (default all).
    static const unsigned cam_mask=[]{const char* t=std::getenv("DNTTK_INTERP_CAM");return t?(unsigned)std::strtoul(t,nullptr,0):15u;}();
    // D52: the camera the base frame was drawn from (a game-owned view keeps
    // the player's camera untouched); only the player's gets the body camera
    // and the room walk from Duke.
    // D53A: a security camera feed. The image is the newest live frame; the
    // view composition draws through the alternate camera while Duke's
    // script bit 0x20000000 is set (D52), so the camera as the player last
    // watched it and that bit are put in this worker's copy only.
    if(p.flags&128) {
        if(p.feed_player>1) return 0;
        for(uint32_t i=0;i<security_feed_camera_bytes;i+=4) {
            uint32_t w;std::memcpy(&w,p.feed_cam+i,4);
            psx_mod_write_word(security_feed_camera+security_feed_camera_bytes*p.feed_player+i,w);
        }
        const uint32_t bits=duke+0x8a4u*p.feed_player+0x224;
        psx_mod_write_word(bits,psx_mod_read_word(bits)|0x20000000u);
        p.flags&=128u;
    }
    const uint32_t cb=p.camera.base;
    if((p.flags&1) && !known_camera(cb)) p.flags&=~1u;
    const bool own=cb==camera_base;
    if(!own) p.flags&=~(2u|8u|16u|1024u);
    if(p.flags&1) {
        if(cam_mask&1) for(int i=0;i<9;++i) psx_mod_write_half(cb+2*i,(uint16_t)p.camera.rot[i]);
        if(cam_mask&2) {
            psx_mod_write_half(cb+0x42,(uint16_t)p.camera.distance);
            for(int i=0;i<3;++i) psx_mod_write_word(cb+0x64+4*i,(uint32_t)p.camera.anchor[i]);
            psx_mod_write_word(cb+0x90,p.camera.room);
        }
        if(cam_mask&4) {
            for(int i=0;i<9;++i) psx_mod_write_half(cb+0x20+2*i,(uint16_t)p.camera.view[i]);
            for(int i=0;i<3;++i) psx_mod_write_word(cb+0x34+4*i,(uint32_t)p.camera.view_t[i]);
        }
        if(cam_mask&8) for(int i=0;i<3;++i) psx_mod_write_word(cb+0x14+4*i,(uint32_t)p.camera.pos[i]);
        // D20L: a vista leaves Duke out (Quake hides the player at the
        // intermission): his model reads as no joints in this job's copy, so
        // the draw loop and the first-person arm and weapon hooks skip him.
        if(p.flags&256) {
            const uint32_t desc=psx_mod_read_word(duke+0x40);
            if(desc>=0x80010000u && desc<0x80200000u) psx_mod_write_byte(desc,0);
        }
        body_camera={}; beam_follow_job=false;
        if((p.flags&1024) && (cam_mask&5)==5) {
            body_camera.valid=body_camera.third=true;body_camera.turn=p.body_turn;
            for(int i=0;i<3;++i) body_camera.pivot[i]=p.body_pivot[i];
            std::memcpy(body_camera.rot[0],p.camera.rot,sizeof p.body_rot);std::memcpy(body_camera.view[0],p.camera.view,sizeof p.body_view);
            std::memcpy(body_camera.rot[1],p.body_rot,sizeof p.body_rot);std::memcpy(body_camera.view[1],p.body_view,sizeof p.body_view);
        }
        if((p.flags&8) && (cam_mask&5)==5) {
            body_camera.valid=true;
            std::memcpy(body_camera.rot[0],p.camera.rot,sizeof p.body_rot);std::memcpy(body_camera.view[0],p.camera.view,sizeof p.body_view);
            std::memcpy(body_camera.rot[1],p.body_rot,sizeof p.body_rot);std::memcpy(body_camera.view[1],p.body_view,sizeof p.body_view);
            if(p.flags&16) {beams_follow_view(p.camera);impacts_follow_view(p.camera);}
            beam_follow_job=(p.flags&16)!=0; first_person_muzzle_reset();
        }
        // The camera update (0x8003ade4) stores the eye's room from
        // 0x80039dd0(target position, eye, target room, previous room), which
        // walks portals from Duke to the eye. Between two frames in different
        // rooms, run it for the in-between eye: portal visibility then starts
        // in the room the eye is really in (no views through door frames).
        if((p.flags&2) && (cam_mask&10)==10) {
            CPUState eye=*source;
            eye.pc=0; eye.gpr[31]=sentinel;
            eye.gpr[4]=camera_base; eye.gpr[5]=camera_base+0x14;
            psx_dispatch_call(&eye,0x80039c7c,sentinel);
            if(eye.pc!=0 || g_psx_call_bail) {g_psx_call_bail=0;return 0;}
            CPUState walk=*source;
            walk.pc=0; walk.gpr[31]=sentinel;
            walk.gpr[4]=duke+4;
            walk.gpr[5]=camera_base+0x14;
            walk.gpr[6]=(uint32_t)(int32_t)(int8_t)psx_mod_read_byte(duke+0x2e);
            walk.gpr[7]=p.camera.room;
            psx_dispatch_call(&walk,room_walk,sentinel);
            static const bool probe=[]{const char* t=std::getenv("DNTTK_ROOM_WALK");return t && !std::strcmp(t,"probe");}();
            if(walk.pc==0 && !g_psx_call_bail) {psx_mod_write_word(camera_base+0x90,probe ? walk.gpr[2]+1 : walk.gpr[2]);++room_walks;}
            g_psx_call_bail=0;
        }
    }
    // D17AY developer comparison: DNTTK_DRAW_POSE=tick keeps every draw-time
    // reader on the last game tick (the behavior before D17AY).
    static const bool pose_tick=[]{const char* t=std::getenv("DNTTK_DRAW_POSE");return t && !std::strcmp(t,"tick");}();
    draw_poses={};
    draw_poses.valid=true; draw_poses.tick=pose_tick; draw_poses.serial=p.serial; draw_poses.alpha=p.alpha;
    draw_poses.n=std::min<uint32_t>(p.nposes,max_poses); std::memcpy(draw_poses.pose,p.pose,sizeof p.pose);
    static const bool no_actors=std::getenv("DNTTK_INTERP_NO_ACTORS")!=nullptr;
    if(no_actors) p.nmats=0;
    const uint8_t* patches=(const uint8_t*)params+sizeof(Params);
    const uint32_t render_at=sizeof(Params)+p.nmats*(uint32_t)sizeof(MatPatch);
    if(p.render_len && p.render_len==render_state_size() && render_at+p.render_len<=len)
        render_state_load((const uint8_t*)params+render_at);
    // The near clip's packet budget and held weapon packets are counted from the
    // frame's first renderer call. A worker's own copy is left over from its
    // previous job (another frame or alpha), so in-betweens could run out of
    // budget and drop polygons beside the eye that the live frame clipped: start
    // where the live frame did (D17A). DNTTK_REPLAY_NEAR_STATE=0 (developer)
    // keeps the worker's leftover state for comparison.
    static const bool near_state=[]{const char* t=std::getenv("DNTTK_REPLAY_NEAR_STATE");return !(t && t[0]=='0' && !t[1]);}();
    if(near_state) near_clip_load_frame_state(p.near);
    sub_table=nullptr; sub_n=0; sub_cursor=0;
    // Substituted matrices live in mod memory allocated here, in the worker,
    // after the image load (which resets the allocator to the live process's
    // watermark): backing Expansion 1 in the live process is guest-visible.
    scratch=psx_mod_alloc_job_memory(0x20*scratch_n,16);
    const uint32_t xf_at=render_at+p.render_len;
    if(p.nxf && xf_at+(uint64_t)p.nxf*sizeof(Frame::Xf)<=len) {
        sub_table=(const uint8_t*)params+xf_at; sub_n=p.nxf;
    }
    // D23AS: the in-between particles, written into this image's records.
    const uint64_t parts_at=xf_at+(uint64_t)p.nxf*sizeof(Frame::Xf);
    if(p.nparts && parts_at+(uint64_t)p.nparts*sizeof(PartPose)<=len)
        for(uint32_t i=0;i<p.nparts;++i) {
            PartPose o; std::memcpy(&o,(const uint8_t*)params+parts_at+i*sizeof(PartPose),sizeof o);
            if(!ram_ok(o.rec,0x50)) continue;
            if(o.gen&round_mark) {   // D23AX: a sprite round's position
                bool moved=false;
                for(int k=0;k<3;++k) {moved|=(int32_t)psx_mod_read_word(o.rec+4+4*k)!=o.pos[k];psx_mod_write_word(o.rec+4+4*k,(uint32_t)o.pos[k]);}
                round_blend_count(psx_mod_read_byte(o.rec+0x30),moved);   // D23BA developer count
                continue;
            }
            for(int k=0;k<3;++k) psx_mod_write_word(o.rec+0x10+4*k,(uint32_t)o.pos[k]);
            for(int k=0;k<3;++k) psx_mod_write_half(o.rec+0x24+2*k,o.ang[k]);
        }
    for(uint32_t i=0;i<p.nmats;++i) {
        MatPatch m;
        std::memcpy(&m,patches+i*sizeof(MatPatch),sizeof m);
        for(int k=0;k<9;++k) psx_mod_write_half(m.addr+2*k,(uint16_t)m.mat.m[k]);
        for(int k=0;k<3;++k) psx_mod_write_word(m.addr+0x14+4*k,(uint32_t)m.mat.t[k]);
    }
    uint64_t nc0[8]; near_clip_counters(nc0);
    CPUState cpu=*source;
    cpu.pc=0;
    // The published state is the composition's entry: its return address is
    // the gameplay frame function's (0x800268f4) or the frontend tick's
    // (0x800234d4, D17T). Composition, then that caller's drawing tail, until
    // it calls the flip. D17U: a loading image starts at the logo draw, whose
    // backdrop is already in the drawing chain; the draw adds the field delta.
    if(p.flags&4) psx_mod_write_half(logo_angle,(uint16_t)((p.logo-(int)psx_mod_read_half(field_delta))&0xfff));
    if(!(p.flags&4)) quake_begin(false);
    if((p.flags&32) && !(p.flags&4)) beams_animate(p.beam_t);
    n1::begin(cpu,p);   // D23N1 developer check (DNTTK_N1_CHECK)
    tchk::begin(cpu,p); // D23T developer check (DNTTK_T_CHECK)
#if defined(__linux__)
    bool n4b_rebuilt=false;
    if(n1::n4b_job) {
        n1::n4b_job=false;
        const uint64_t ca=n1::cnow();
        n4b_rebuilt=n1::n4b_run(cpu);
        if(ca) {(n4b_rebuilt?n1::cost.att_ok:n1::cost.att_fail)+=__rdtsc()-ca;job_t.cls=n4b_rebuilt?1:2;}
        if(!n4b_rebuilt) {
            {static unsigned fs=0;const double fms=(double)(SDL_GetPerformanceCounter()-n4b_t0)*1000.0/(double)SDL_GetPerformanceFrequency();if(fms>50.0 && fs++<20) std::fprintf(stderr,"[n4b slow] fallback starts %.1f ms into the job\n",fms);}
            // Fall back: the job's image as it came, the stream from the
            // start, and the full job (no rebuild for this run).
            g_psx_call_bail=0;
            if(!n4b_saved) return 0;
            uint32_t nw=0;uint32_t* base=const_cast<uint32_t*>(render_replay_record_words(&nw));
            sub_table=nullptr; sub_n=0; body_camera={}; draw_poses={}; quake_cam={};
            const uint64_t cl=n1::cnow();
            render_replay_image_load(n4b_image.data());
            render_replay_reset_channel();
            render_replay_record_begin(base,1u<<20);   // render_worker.c RW_OUT_WORDS
            const uint64_t cf=n1::cnow();if(cl) n1::cost.reload+=cf-cl;
            n1::n4b_allowed=false;
            const int r=worker_draw(source,params,len);
            n1::n4b_allowed=true;
            if(cf) {n1::cost.full+=__rdtsc()-cf;++n1::cost.full_n;}
            return r;
        }
    } else
#endif
    {
        // D17U2: while the presenter draws our logo (flag 512, decided when
        // the job is submitted: the workers are other processes), a loading
        // redraw starts at the logo routine's return (its caller's tail): the
        // routine only turns and draws the game's logo.
        const uint32_t start=!(p.flags&4) ? composition : (p.flags&512) ? cpu.gpr[31] : logo_draw;
        psx_dispatch_call(&cpu,start,flip);
    }
    n1::at_flip(cpu);
    tchk::at_flip(cpu);
    bool ok=cpu.pc==0 && !g_psx_call_bail;
    if(ok) {
        CPUState tail=cpu;
        tail.pc=0; tail.gpr[31]=sentinel;
        psx_dispatch_call(&tail,chain_close,sentinel);
        ok=tail.pc==0 && !g_psx_call_bail;
        if(ok) {
            tail.pc=0; tail.gpr[31]=sentinel;
            psx_dispatch_call(&tail,submit,sentinel);
            ok=tail.pc==0 && !g_psx_call_bail;
        }
    }
    n1::finish(ok);
    tchk::finish(ok);
    g_psx_call_bail=0;
    sub_table=nullptr; sub_n=0; body_camera={}; draw_poses={}; quake_cam={};
    static const bool log=std::getenv("DNTTK_REPLAY_LOG")!=nullptr;
    if(log) {
        uint64_t nc1[8]; near_clip_counters(nc1);
        uint64_t wc[4]; near_clip_water_counters(wc);
        std::fprintf(stderr,"[replay near] alpha=%.3f wtaken=%llu wtri=%llu otaken=%llu otri=%llu fallback=%llu budget=%llu overflow=%llu refused=%llu first=%08x\n",
            p.alpha,(unsigned long long)(nc1[0]-nc0[0]),(unsigned long long)(nc1[1]-nc0[1]),(unsigned long long)(nc1[2]-nc0[2]),
            (unsigned long long)(nc1[3]-nc0[3]),(unsigned long long)(nc1[4]-nc0[4]),(unsigned long long)(nc1[5]-nc0[5]),
            (unsigned long long)(nc1[6]-nc0[6]),(unsigned long long)(nc1[7]-nc0[7]),p.near.first_cursor);
        std::fprintf(stderr,"[replay water] wseen=%llu wtaken=%llu wguard=%llu wgrid=%llu\n",
            (unsigned long long)wc[0],(unsigned long long)wc[1],(unsigned long long)wc[2],(unsigned long long)wc[3]);
        std::fprintf(stderr,"[replay job] alpha=%.3f flags=%u req_pos=%d,%d,%d req_vt=%d,%d,%d rot0=%d,%d,%d after_pos=%d,%d,%d after_vt=%d,%d,%d after_rot0=%d,%d,%d mats=%u xf=%u ok=%d\n",
            p.alpha,p.flags,p.camera.pos[0],p.camera.pos[1],p.camera.pos[2],p.camera.view_t[0],p.camera.view_t[1],p.camera.view_t[2],
            p.camera.rot[0],p.camera.rot[1],p.camera.rot[2],
            (int32_t)psx_mod_read_word(camera_base+0x14),(int32_t)psx_mod_read_word(camera_base+0x18),(int32_t)psx_mod_read_word(camera_base+0x1c),
            (int32_t)psx_mod_read_word(camera_base+0x34),(int32_t)psx_mod_read_word(camera_base+0x38),(int32_t)psx_mod_read_word(camera_base+0x3c),
            (int16_t)psx_mod_read_half(camera_base),(int16_t)psx_mod_read_half(camera_base+2),(int16_t)psx_mod_read_half(camera_base+4),
            p.nmats,p.nxf,ok?1:0);
    }
    if(quality_start) {
        quality_actor_end(nullptr,0);
        const double ms=1000.0/SDL_GetPerformanceFrequency();
        std::fprintf(stderr,"[quality worker] total_ms=%.3f actor_ms=%.3f actors=%u rooms=%u xf_hit=%llu xf_miss=%llu\n",
            (SDL_GetPerformanceCounter()-quality_start)*ms,quality_actor_ticks*ms,quality_actor_count,
            psx_mod_read_word(0x800d68a8),(unsigned long long)(substituted-hits0),(unsigned long long)(sub_misses-miss0));
    }
#if defined(__linux__)
    // D23N4b developer comparison (DNTTK_N4_VERIFY=N): every Nth accepted
    // rebuild, the full job is run again from the job's image into a scratch
    // stream and compared word for word; the rebuild's stream is kept.
    if(n4b_ref_ok) {
        static uint64_t vj[2]={},ve[2]={};
        uint32_t nw=0;const uint32_t* w=render_replay_record_words(&nw);
        const int k=n4b_rebuilt?0:1;++vj[k];
        const bool same=ok && nw==n4b_ref.size() && !std::memcmp(w,n4b_ref.data(),4u*nw);ve[k]+=same;
        if(sd::path() && self_cmp() && !sd::syms.empty()) sd::result(same);
        if(!same) {uint32_t q=0;while(q<nw && q<n4b_ref.size() && w[q]==n4b_ref[q]) ++q;
            std::fprintf(stderr,"[n2 check %ld]   D23N4b verify-first: %s job differs from the reference: words %u/%zu first at %u\n",(long)getpid(),k?"fallen-back":"rebuilt",nw,n4b_ref.size(),q);if(!k) n1::n4b_where(q);
            if(n1::ct_on()) {if(!k) n1::ct_report(); else if(self_cmp()) {n1::ct_reb=n1::ct_src;n1::ct_ram_reb=n1::ct_ram_cur;n1::ct_mod_reb=n1::ct_mod_cur;n1::ct_report();}
                static unsigned sw=0;if(sw++<12) {std::fprintf(stderr,"[n2 check %ld]     words rebuilt/reference from %u:",(long)getpid(),q>16?q-16:0);
                    for(uint32_t z=q>16?q-16:0;z<q+12 && z<nw && z<n4b_ref.size();++z) std::fprintf(stderr," %08x/%08x",w[z],n4b_ref[z]);
                    unsigned nd=0;for(uint32_t z=q;z<nw && z<n4b_ref.size();++z) nd+=w[z]!=n4b_ref[z];
                    std::fprintf(stderr," (%u words differ)\n",nd);
                    uint32_t fq=q;while(fq<nw && fq<n4b_ref.size() && w[fq]==n4b_ref[fq]) ++fq;
                    if(fq<nw) {unsigned shown=0;std::fprintf(stderr,"[n2 check %ld]     source stores of %08x:",(long)getpid(),w[fq]);
                        for(const auto& st:n1::prev.stores) if(st.value==w[fq] && shown++<6) std::fprintf(stderr," %08x@%08x pc %08x;",st.value,st.addr,st.pc);
                        std::fprintf(stderr,"\n");
                        if(fq+1<nw) for(uint32_t a=0x80000000u;a<0x80200000u-8;a+=4) if(psx_mod_read_word(a)==w[fq] && psx_mod_read_word(a+4)==w[fq+1]) {
                            unsigned k2=0;std::fprintf(stderr,"[n2 check %ld]       in RAM at %08x; source stores there:",(long)getpid(),a);
                            for(const auto& st:n1::prev.stores) if(((st.addr|0x80000000u)&~3u)==a && k2++<6) std::fprintf(stderr," %08x pc %08x;",st.value,st.pc);
                            std::fprintf(stderr," hooks of the source: %zu\n",n1::prev.hooks.size());break;}
                        if(fq+1<nw) for(uint32_t a=0x80f00000u;a<0x81000000u-8;a+=4) if(psx_mod_read_word(a)==w[fq] && psx_mod_read_word(a+4)==w[fq+1]) {
                            std::fprintf(stderr,"[n2 check %ld]       in mod memory at %08x (word %u of the item)\n",(long)getpid(),a,fq);if(!n1::ct_watch) n1::ct_watch=a;break;}}}}
            if(!k) {unsigned nd=0;std::fprintf(stderr,"[n2 check %ld]     ordering table, rebuilt/reference:",(long)getpid());
                for(uint32_t b=0;b<0x1040;++b) if(n1::n4b_ot[1][b]!=n1::n4b_ot[0][b] && nd++<6) std::fprintf(stderr," %s %u %08x/%08x",b>=0x1000?"bitmap":"bucket word",b>=0x1000?b-0x1000:b,n1::n4b_ot[1][b],n1::n4b_ot[0][b]);
                std::fprintf(stderr," (%u words differ)\n",nd);}}
        if((vj[0]+vj[1])%16==0) std::fprintf(stderr,"[n2 check %ld] D23N4b verify-first: rebuilt jobs %llu exact %llu, fallen-back jobs %llu exact %llu\n",(long)getpid(),(unsigned long long)vj[0],(unsigned long long)ve[0],(unsigned long long)vj[1],(unsigned long long)ve[1]);
    }
    {static unsigned js=0;const double jms=(double)(SDL_GetPerformanceCounter()-n4b_t0)*1000.0/(double)SDL_GetPerformanceFrequency();if(n1::n4b_on() && jms>120.0 && js++<20) std::fprintf(stderr,"[n4b slow] job %.1f ms rebuilt %d ok %d\n",jms,n4b_rebuilt?1:0,ok?1:0);}
    static const int n4b_verify=[]{const char* t=std::getenv("DNTTK_N4_VERIFY");return t?std::atoi(t):0;}();
    static unsigned n4b_vcount=0;static uint64_t n4b_vjobs=0,n4b_vexact=0;
    if(n4b_rebuilt && ok && n4b_verify>0 && n4b_saved && ++n4b_vcount%(unsigned)n4b_verify==0) {
        uint32_t nw=0;uint32_t* base=const_cast<uint32_t*>(render_replay_record_words(&nw));
        std::vector<uint32_t> mine(base,base+nw);
        static std::vector<uint32_t> full;full.assign(1u<<20,0);
        render_replay_image_load(n4b_image.data());render_replay_reset_channel();
        render_replay_record_begin(full.data(),1u<<20);
        const CPUState used=n1::prev_flip_cpu;
        n1::n4b_allowed=false;const int r=worker_draw(source,params,len);n1::n4b_allowed=true;
        int of=0;const uint32_t nf=render_replay_record_end(&of);
        {static unsigned shown=0;const CPUState& real=n1::prev_flip_cpu;   // the full run was recorded: its flip state
         if(shown<12) {bool any=false;for(int q=0;q<32;++q) if(used.gpr[q]!=real.gpr[q]) {if(!any) std::fprintf(stderr,"[n2 check %ld]   D23N4b flip registers, the source's against the full job's:",(long)getpid());any=true;std::fprintf(stderr," r%d %08x/%08x",q,used.gpr[q],real.gpr[q]);}
           if(any) {++shown;std::fprintf(stderr,"\n");}}}
        ++n4b_vjobs;const bool same=r && !of && nf==nw && !std::memcmp(full.data(),mine.data(),4u*nw);
        n4b_vexact+=same;
        if(!same) {uint32_t k=0;while(k<nw && k<nf && full[k]==mine[k]) ++k;std::fprintf(stderr,"[n2 check %ld]   D23N4b verify: rebuilt job differs from the full job: words %u/%u first at %u:",(long)getpid(),nw,nf,k);
            for(uint32_t q=k>3?k-3:0;q<k+8 && q<nw && q<nf;++q) std::fprintf(stderr," %08x/%08x",mine[q],full[q]);std::fprintf(stderr,"\n");n1::n4b_where(k);
            static int dumped=0;if(const char* d=std::getenv("DNTTK_N4_DUMP")) if(dumped++<2) {char path[512];std::snprintf(path,sizeof path,"%s/n4b-%ld-%d.bin",d,(long)getpid(),dumped);
                if(FILE* f=std::fopen(path,"wb")) {const uint32_t h[2]={nw,nf};std::fwrite(h,4,2,f);std::fwrite(mine.data(),4,nw,f);std::fwrite(full.data(),4,nf,f);std::fclose(f);}}}
        if(n4b_vjobs%16==0) std::fprintf(stderr,"[n2 check %ld] D23N4b verify: accepted rebuilds compared with the full job %llu exact %llu\n",(long)getpid(),(unsigned long long)n4b_vjobs,(unsigned long long)n4b_vexact);
        render_replay_record_begin(base,1u<<20);render_replay_record_splice(mine.data(),nw);   // the channel as the full run left it
    }
#endif
    return ok ? 1 : 0;
}

// Image cache (runtime entries 0..5): redraws drawn ahead of their present.
// Runtime image cache entries (RP_CACHE): room for the shown frame's and the
// next frame's in-betweens at 240 Hz (7 each), so preparing the next frame
// never evicts an image still to be shown (that thrash redrew images twice).
// D53A: the last of the renderer's 16 image entries holds the security
// camera feed (feed_cache); presentation uses the others.
constexpr int cache_entries=15;
uint64_t shown_serial=0;    // frame on screen at the last due present
struct Cached {uint64_t serial=0; int index=-1; uint64_t used=0;};
Cached cache[cache_entries];
// D39B: each cached redraw's screen flash, mixed at the redraw's own alpha
// between the two frames it blends, so the fade follows the same clock as
// the motion it is drawn over (and a repeated image keeps its tint).
struct CachedTint {bool on=false; float rgbw[4]{}; uint64_t serial=0; double alpha=0; uint32_t duke_word=0; bool night_vision=false; bool loading=false;};
CachedTint cache_tint[cache_entries];
uint64_t cache_clock=0, prefetched=0, governed=0, deferred=0, late_repeats=0;
int last_shown_cache=-1;   // cache entry of the last present (late camera keeps it)
bool last_shown_vista=false;   // D19AM: that present was a title vista's picture
bool last_shown_loading=false;   // D19AM: that present was a loading image's
// D19AM: with the title vistas, the title's loading screens (a scene's load
// and its spinner) are shown as the game draws them, not redrawn: the coin is
// our own mesh turned by host time (D17U2), the title and PRESS START are the
// menu layer and its overlay, and the backdrop does not move, so a redraw adds
// nothing. Redrawn, the blocking load's images replayed the torn-down scene's
// composition (the last shot frozen, no backdrop) and its gaps fell back to
// holds of whatever was shown last. Needs the presenter's own logo.
bool title_loading_live() {
    return psx_mod_read_half(game_mode)==0 && title_vista_owned() && loading_logo_host();
}
double slack_floor_ms=0.5;

uint64_t menu_kept=0, menu_alone_jobs=0, menu_held=0;   // D19O diagnostics
// D19O (menu_alone below). DNTTK_MENU_ALONE=off (developer) restores the
// real-image fallback after a reset.
bool menu_alone_on() {static const bool v=[]{const char* t=std::getenv("DNTTK_MENU_ALONE");return !(t && !std::strcmp(t,"off"));}();return v;}
void reset_timeline(bool keep_shown) {
    if(!continuous_timeline()) return;
    timeline_clock_reset=true;
    for(auto& f:frames) {if(f.valid) feed_forget(f.serial);release_jobs(f);f.valid=false;}
    for(auto& c:cache) c=Cached{};
    rec_frame=nullptr;
    // The cache entry's image stays valid (cache_victim never reuses it).
    if(keep_shown && last_shown_cache>=0 && menu_alone_on()) ++menu_kept;
    else last_shown_cache=-1;
}
// D19O: D19C/D19E redraws are drawn from the newest captured image; the real
// image shows the same menu change one to two guest images later (measured:
// a cursor move 22 presents later at 120). After a reset (a host stall, a
// switch between the demo and the loading logo) no pair exists until the
// next image, about 100 ms, and falling back to the real image stepped the
// screen back (13 presents of PRESS START after the main menu had appeared).
// Until then the newest menu image is redrawn on its own; before its first
// redraw is ready the last redraw stays (reset_timeline keep_shown).
// D19O: while a demo scene loads behind the title menu, the logo images can
// stop for more than 15 fields (the blocking load handing back to the menu,
// long load ticks). The presenter then left the replay and showed the real
// image for about 15 presents: the logo stepped back and the menu came late.
// Within such a gap (up to 5 s, game mode 0, scene still loading) the last
// redraw is held instead; a movie, a game start or the demo running again
// ends it.
// D19AM: never a title vista's picture: the scene is over (its fade went to
// black), and holding it showed the last shot frozen through the next load.
// With the title vistas only a loading picture is held: the last frames of a
// scene are captured after the scene is torn down (not flagged as vista), and
// held they covered the whole blocking load (about 2 s of black under the
// fade) where the game draws its loading screen. The load's own images then
// show, and the gap before the spinner (20 fields, the guest's display black)
// holds the last of them.
bool menu_hold() {
    return menu_alone_on() && !last_shown_vista && (!title_vista_owned() || last_shown_loading) && last_shown_cache>=0 && psx_mod_replay_cache_valid(last_shown_cache) &&
        psx_mod_read_half(game_mode)==0 && psx_mod_read_half(demo_load)!=2 && menu_field && s_frame_count-menu_field<=300;
}
Frame* menu_alone() {
    if(!menu_alone_on()) return nullptr;
    Frame* n=nullptr;
    for(auto& f:frames) if(f.valid && f.xf_done && (!n || f.serial>n->serial)) n=&f;
    return n && n->frontend && n->menu_mode && (n->loading ? loading_newest() : frontend_newest()) ? n : nullptr;
}
int cache_find(uint64_t frame,int index) {
    for(int c=0;c<cache_entries;++c)
        if(cache[c].serial==frame && cache[c].index==index && psx_mod_replay_cache_valid(c)) return c;
    return -1;
}
// D17AW: the entry whose redraw is queued on the render thread, not drawn yet.
int cache_pending_find(uint64_t frame,int index) {
    for(int c=0;c<cache_entries;++c)
        if(cache[c].serial==frame && cache[c].index==index && psx_mod_replay_cache_pending(c)) return c;
    return -1;
}
int cache_victim() {
    // An empty entry, else an image of a frame already off screen, else the
    // least recently used.
    int best=-1;
    for(int c=0;c<cache_entries;++c) {
        if(c==last_shown_cache) continue;
        if(psx_mod_replay_cache_pending(c)) continue;   // D17AW: being drawn on the render thread
        if(!psx_mod_replay_cache_valid(c) || !frame_by_serial(cache[c].serial)) return c;
        if(cache[c].serial<shown_serial && (best<0 || cache[c].used<cache[best].used)) best=c;
    }
    if(best>=0) return best;
    best=last_shown_cache==0?1:0;
    for(int c=0;c<cache_entries;++c) if(c!=last_shown_cache && !psx_mod_replay_cache_pending(c) && cache[c].used<cache[best].used) best=c;
    return best;
}
// Main-thread budget for drawing redraws: a token bucket refilled at
// budget_ms per guest field (DNTTK_REPLAY_BUDGET_MS), so redraws can never
// take the time the game itself needs, wherever the tick happens.
double tokens_ms=0.0;
double feed_ms=1.5;     // recent main-thread cost of one redraw (EMA)
double window_feed_sum=0; uint64_t window_feed_n=0;  // this second's redraw feeds (replay_load_window)
uint64_t bucket_t=0;
bool budget_ok(const PSXModPresentInfo* info) {
    if(!info->frequency) return false;
    if(bucket_t) {
        const double fields=(double)(info->now-bucket_t)/(double)info->frequency*59.94;
        tokens_ms=std::min(tokens_ms+fields*budget_ms,budget_ms*2.0);
    }
    bucket_t=info->now;
    return tokens_ms>=budget_ms*0.5;
}
double due_wait_ms=4.0;   // D17AW: DNTTK_RT_DUE_WAIT_MS
// D17AW: redraws are drawn on the render thread. Queueing one costs the
// emulation thread almost nothing, so the slack and budget governors (which
// kept feeds out of the game's own time) do not hold them back.
uint64_t rt_busy_skips=0;   // D17BF8B: redraws the busy render thread refused
bool rt_async() {return psx_mod_replay_render_async()!=0;}
bool render(Frame& f,int index,const PSXModPresentInfo* info,bool due=false) {
    uint64_t tag=0;
    if(f.failed[index] || f.jobs[index]<0 || psx_mod_replay_job_state(f.jobs[index],&tag)!=3 || tag!=f.serial) return false;
    // The budget governs preparation ahead of time. A late-camera image that
    // is finished in a worker and wanted by this very present is drawn anyway
    // (one feed, about 1 ms): refusing it froze the view for a present and
    // then caught up, the jerk at the dancers (2026-10-02).
    static const bool due_free=[]{const char* t=std::getenv("DNTTK_LATE_DUE_FREE");return !(t && t[0]=='0' && !t[1]);}();
    if(!(due && due_free && late_camera()) && !rt_async() && !budget_ok(info)) {++governed;return false;}
    if(due) budget_ok(info);   // keep the bucket's clock current
    if(f.submit_ms[index]>0.0) {
        note_ready((double)info->now*1000.0/(double)info->frequency-f.submit_ms[index]);
        f.submit_ms[index]=0.0;
    }
    const int c=cache_victim();
    cache[c]={0,-1,0};
    const uint64_t t0=SDL_GetPerformanceCounter();
    const int queued=psx_mod_replay_render_job(f.jobs[index],c);
    const double ms=(double)(SDL_GetPerformanceCounter()-t0)*1000.0/(double)info->frequency;
    tokens_ms-=ms;
    feed_ms+=(ms-feed_ms)*0.2;
    window_feed_sum+=ms;++window_feed_n;
    // D17BF8B: the render thread busy (a heavy crowd's redraws) is not a
    // failed redraw: counting it as one turned redraw-only off and showed the
    // live frames (4:3, the original aim marker) in the user's horde playtest.
    // This image is simply not drawn now; a later present may draw it.
    if(queued<0) {if(++rt_busy_skips<=8 || rt_busy_skips%256==0) std::fprintf(stderr,"[TTK redraw] %llu redraws skipped: the render thread was busy (not a failure)\n",(unsigned long long)rt_busy_skips);return false;}
    if(!queued) {++failures;f.failed[index]=true;return false;}
    cache[c]={f.serial,index,++cache_clock};
    {
        const Frame* next=frame_by_serial(f.serial+1);
        CachedTint& t=cache_tint[c];
        t.on=flash_mix(f.flash,next?next->flash:f.flash,std::min(f.alpha[index],1.0f),screen_flash_steps(),t.rgbw);
        t.serial=f.serial;t.alpha=f.alpha[index];t.duke_word=f.duke_word;t.night_vision=f.night_vision;t.loading=f.loading;
    }
    // D17AW: on the render thread the image is only queued. A present due now
    // waits for it a little, as the single-thread path drew it right here.
    if(due && psx_mod_replay_cache_pending(c)) psx_mod_replay_wait_cache(c,due_wait_ms);
    // The image is cached: free the worker job for the next submissions.
    psx_mod_replay_release(f.jobs[index]); f.jobs[index]=-1;
    ++presented;
    return true;
}

// D53A: a security camera's live picture on its Duke 3D TV after the player
// stops watching (security_monitor.cpp decides when and where). One redraw
// job through the camera is queued with a live frame at most every few game
// frames, drawn like any redraw into cache entry feed_cache (on the render
// thread when it runs), then shrunk into the second bank, which the TV's
// screen samples. Nothing runs while no feed TV is in view.
constexpr int feed_cache=cache_entries;
int feed_job=-1; uint64_t feed_serial=0; bool feed_drawing=false;
uint64_t feed_submits=0,feed_images=0,feed_lost=0;
void feed_capture(const Frame& f) {
    if(feed_job>=0 || feed_drawing || f.frontend || !security_feed_request) return;
    SecurityFeedRequest want{};
    if(!security_feed_request(want)) return;
    Params p{}; p.magic=0x54544b32u; p.flags=128; p.near=f.near; p.serial=f.serial;
    p.feed_player=want.player; std::memcpy(p.feed_cam,want.camera,sizeof p.feed_cam);
    std::memcpy(param_buffer,&p,sizeof p);
    const uint32_t len=append_render(f,param_buffer,sizeof p);
    const int job=psx_mod_replay_submit(f.slot,param_buffer,len,f.serial);
    if(job<0) return;
    feed_job=job; feed_serial=f.serial; ++feed_submits;
}
void feed_forget(uint64_t serial) {
    if(feed_job>=0 && feed_serial==serial) {psx_mod_replay_release(feed_job);feed_job=-1;++feed_lost;}
}
void feed_poll() {
    if(feed_job>=0) {
        uint64_t tag=0;
        const int st=psx_mod_replay_job_state(feed_job,&tag);
        if(st==3 && tag==feed_serial) {
            if(psx_mod_replay_cache_pending(feed_cache)) return;
            const bool ok=psx_mod_replay_render_job(feed_job,feed_cache)>0;   // D17BF8B: -1 busy
            psx_mod_replay_release(feed_job); feed_job=-1;
            feed_drawing=ok; if(!ok) ++feed_lost;
        } else if(st!=1 && st!=2) {psx_mod_replay_release(feed_job); feed_job=-1; ++feed_lost;}
    }
    if(feed_drawing && !psx_mod_replay_cache_pending(feed_cache)) {
        feed_drawing=false;
        if(psx_mod_replay_cache_valid(feed_cache) && security_feed_store && security_feed_store(feed_cache)) ++feed_images;
        else ++feed_lost;
    }
}

bool late_camera();
Frame* shown_frame(uint64_t flips) {
    // Late camera: the in-betweens shown while game image k is on screen blend
    // k-1 toward k (one game frame later than the blend toward k+1), because
    // frame k+1 is often composed only after image k appears (a fresh game:
    // 5-15 ms after), too late to prepare k's in-betweens. Both frames of the
    // pair are then known a frame ahead; mouse rotation stays immediate.
    static const int lag=[]{const char* t=std::getenv("DNTTK_REPLAY_LAG");return t?std::atoi(t):-1;}();
    const int use=lag>=0 ? lag : late_camera() ? 3 : 2;
    for(auto& f:frames) if(f.valid && f.flips+(uint64_t)use==flips) return &f;
    return nullptr;
}

// Prepare the next redraws while the emulation thread has spare time.
void prefetch(const PSXModPresentInfo* info) {
    if(!rt_async() && info->slack_ms<slack_floor_ms) {++governed;return;}
    // Never start a preparation that would run past the next present.
    if(info->next_deadline && info->frequency) {
        const double to_next=info->next_deadline>info->now ? (double)(info->next_deadline-info->now)*1000.0/(double)info->frequency : 0.0;
        if(to_next<feed_ms*1.2) {++deferred;return;}
    }
    Frame* now=shown_frame(info->flips);
    Frame* next=now ? frame_by_serial(now->serial+1) : nullptr;
    // Late camera: a redraw is for one present. Feed the one for the coming
    // present (or a later one); a redraw whose present has passed will never
    // be shown, so free its worker job instead of spending main-thread time
    // on it (that starved the wanted images at 4x, 2026-10-03).
    const bool late=late_camera() && info->present_hz>0.0 && info->frequency;
    const double next_ms=late ? (double)info->next_deadline*1000.0/(double)info->frequency : 0.0;
    const double half_ms=late ? 500.0/info->present_hz : 0.0;
    for(Frame* f:{now,next}) {
        if(!f) continue;
        for(int i=0;i<f->njobs;++i) {
            if(late && f->target[i]<next_ms-half_ms) {
                if(f->jobs[i]>=0 && cache_find(f->serial,i)<0) {psx_mod_replay_release(f->jobs[i]);f->jobs[i]=-1;}
                continue;
            }
            if(cache_find(f->serial,i)>=0 || f->failed[i] || f->jobs[i]<0) continue;
            uint64_t tag=0;
            if(psx_mod_replay_job_state(f->jobs[i],&tag)!=3 || tag!=f->serial) continue;
            if(render(*f,i,info)) ++prefetched;
            return;   // one per call: keep each preparation short
        }
    }
}

// Present trace (diagnostic, always on, 128 entries): per due present the
// time since the last flip, the wanted alpha, the index shown (-1: the real
// image), how many of the frame's redraws were ready in a worker and how many
// were cached, and whether the shown one was drawn at its present.
struct TraceEntry {float ms,alpha; int8_t shown,njobs,ready,cached,drawn; uint32_t serial; float yaw; double t; float pa; float age; float off;};   // off: D23AG1, shown - planned time (ms)
TraceEntry trace_ring[128]; unsigned trace_n=0;
// D10G3: the late view the last present showed (shot_view, weapon_aim.cpp).
// Presents and the game update run on the emulation thread.
// D10G4: with it, where that image drew each object (build_params' blend of
// the base frame toward the next at the redraw's alpha).
struct ShownView {bool ok=false; double eye[3]{}, fwd[3]{}; int16_t rot[9]{}; std::chrono::steady_clock::time_point at{}; int nposes=0; ObjectPose pose[max_poses];} shown_view_state;
void shown_poses(const Frame& f,int shown) {
    const Frame* n=frame_by_serial(f.serial+1);
    const double alpha=interp_off ? 0.0 : interp_full ? 1.0 : f.alpha[shown];
    shown_view_state.nposes=0;
    // D10H8: past the newest pose, the same limited extrapolation as the draw.
    const Frame* back=alpha>1.0 && n ? frame_by_serial(f.serial-1) : nullptr;
    if(back && (back->frontend || !back->xf_done)) back=nullptr;
    extrap.on=back!=nullptr;
    if(back) {extrap.sab=std::max(n->time_ms-f.time_ms,1.0);extrap.sza=std::max(f.time_ms-back->time_ms,1.0);extrap.ext_ms=(alpha-1.0)*extrap.sab;}
    for(int i=0;i<f.state.nposes;++i) {
        const ObjectPose& x=f.state.pose[i];
        ObjectPose o=x;
        if(n) for(int k=0;k<n->state.nposes;++k) if(n->state.pose[k].obj==x.obj) {
            const ObjectPose& y=n->state.pose[k];
            const ObjectPose* w=nullptr;
            if(back) for(int j=0;j<back->state.nposes;++j) if(back->state.pose[j].obj==x.obj) {w=&back->state.pose[j];break;}
            long dx=(long)y.pos[0]-x.pos[0],dy=(long)y.pos[1]-x.pos[1],dz=(long)y.pos[2]-x.pos[2];
            if(dx*dx+dy*dy+dz*dz<=(long)1536*1536) for(int c=0;c<3;++c) o.pos[c]=lerp_x(x.pos[c],y.pos[c],alpha,w?&w->pos[c]:nullptr);
            break;
        }
        shown_view_state.pose[shown_view_state.nposes++]=o;
    }
    extrap.on=false;
}
void trace(const PSXModPresentInfo* info,double alpha,const Frame* f,int shown,bool drawn) {
    if(f && shown>=0) {
        shown_view_state.ok=f->view_ok[shown];
        if(shown_view_state.ok) {
            for(int i=0;i<3;++i) {shown_view_state.eye[i]=f->view_eye[shown][i];shown_view_state.fwd[i]=f->view_fwd[shown][i];}
            for(int i=0;i<9;++i) shown_view_state.rot[i]=f->view_rot[shown][i];
            shown_poses(*f,shown);
        }
        shown_view_state.at=std::chrono::steady_clock::now();
    } else if(shown==-1) shown_view_state.ok=false;
    else if(shown_view_state.ok) shown_view_state.at=std::chrono::steady_clock::now();   // the same image again
    TraceEntry& e=trace_ring[trace_n++%128];
    e.ms=info->last_flip && info->frequency ? (float)((double)(info->now-info->last_flip)*1000.0/(double)info->frequency) : -1.0f;
    e.t=info->frequency ? (double)info->now/(double)info->frequency : 0.0;
    e.alpha=(float)alpha; e.shown=(int8_t)shown; e.drawn=drawn; e.serial=f?(uint32_t)f->serial:0;
    e.yaw=f && shown>=0 ? (f->loading ? 10000.0f+f->logo_shown[shown] : f->late_yaw[shown]) : 999.0f;   // D17U2: loading images trace 10000 + the logo angle
    e.pa=f && shown>=0 ? f->alpha[shown] : -1.0f;
    e.off=f && shown>=0 ? (float)(e.t*1000.0-f->target[shown]) : 999.0f;
    static double last_look=0;
    if(f && shown>=0) last_look=late_camera() && f->late_yaw[shown]<900 ? f->look_time[shown] : 0;
    else if(shown==-1) last_look=0;
    e.age=last_look>0 ? (float)(e.t*1000-last_look) : -1.0f;
    e.njobs=f?(int8_t)f->njobs:0; e.ready=0; e.cached=0;
    // D19B diagnostics: the first present showing our menu page's revision.
    if(f && shown>=0) ttk_menu_shown(f->shows_rev[shown],e.t*1000.0);
    // D19C diagnostics: the first present showing a new menu image.
    if(f && shown>=0 && f->frontend && f->menu_mode) {
        const uint32_t m=f->shows[shown];
        if(m!=shown_menu && menu_latency_n) {
            MenuLatency& l=menu_latency[(menu_latency_n-1)%32];
            if(l.screen_ms<0 && l.to==m) l.screen_ms=e.t*1000.0-l.press_ms;
        }
        shown_menu=m;
    }
    if(f) for(int i=0;i<f->njobs;++i) {
        uint64_t tag=0;
        if(f->jobs[i]>=0 && psx_mod_replay_job_state(f->jobs[i],&tag)==3 && tag==f->serial) ++e.ready;
        if(cache_find(f->serial,i)>=0) ++e.cached;
    }
}
// A frame published with flip count c is on screen from flip c+lag (its image
// is drawn after its own flip and displayed at the next one).
// The present (ms) the redraw on screen was made for; the game's own picture on
// screen counts as newer than all redraws so far (provider).
double shown_target=-1e30;
// A break since the last due present: no finished redraw from before it is new.
// The frames go at the next capture or rate change (reset_timeline); this holds
// until then, and after a movie, which resets nothing.
void shown_target_break(double now_ms,double period) {
    static double last_ms=0,last_period=0;static uint32_t loads=0;
    const uint32_t n=psx_mod_savestate_loads();
    if(n!=loads || now_ms-last_ms>last_period*8.0 || std::fabs(period-last_period)>period*.01)
        shown_target=due_picture_shown_now(now_ms,period);
    last_ms=now_ms;last_period=period;loads=n;
}
// A finished redraw nobody has seen, for a present before `newest` (due_picture.h).
Frame* unseen_redraw(double newest,double period,int& pick) {
    constexpr int most=int(sizeof frames/sizeof *frames)*max_jobs;
    double target[most];int ready[most],n=0;Frame* of[most];int at[most];
    for(auto& f:frames) if(f.valid) for(int i=0;i<f.njobs;++i) {
        if(f.target[i]<=shown_target || f.target[i]>=newest) continue;
        target[n]=f.target[i];ready[n]=cache_find(f.serial,i)>=0;of[n]=&f;at[n++]=i;
    }
    const int k=due_picture_unseen(target,ready,n,shown_target,newest,period);
    if(k<0) return nullptr;
    pick=at[k];return of[k];
}
int timeline_provider(const PSXModPresentInfo* info) {
    static bool suspended=false;
    if(!replay_context()) {
        // D19B diagnostics: the guest's own image is on screen.
        if(info->due && info->frequency) ttk_menu_present(psx_mod_present_flips(),1000.0*(double)info->now/(double)info->frequency);
        if(info->due && menu_hold()) {++menu_held;trace(info,0,nullptr,-2,false);return last_shown_cache+1;}
        if(!info->due && menu_hold()) return 0;
        suspended=true;return 0;
    }
    if(suspended) {reset_timeline();suspended=false;return 0;}
    if(!info->frequency || info->present_hz<=0) return 0;
    const double now_ms=1000.0*info->now/info->frequency;
    const double period=1000.0/info->present_hz;
    response_slack=info->slack_ms;
    double newest=-1e30,oldest=1e30;
    for(auto& f:frames) if(f.valid) {newest=std::max(newest,f.time_ms);oldest=std::min(oldest,f.time_ms);}
    response_pose_lag=now_ms-newest;response_oldest_age=now_ms-oldest;
    for(auto& f:frames) if(f.valid) for(int i=0;i<f.njobs;++i) {
        uint64_t tag=0;
        if(f.submit_ms[i]>0 && f.jobs[i]>=0 && psx_mod_replay_job_state(f.jobs[i],&tag)==3 && tag==f.serial) {
            note_ready(now_ms-f.submit_ms[i]);f.submit_ms[i]=0;
        }
    }
    static double adjust_ms=0;
    if(!late_lead_fixed) {
        // D17AW: plus the render thread's drawing time (0 without it).
        const double wanted=std::clamp(late_ready_ms+psx_mod_replay_render_latency_ms()+3.0,6.0,40.0);
        const double step=adjust_ms?std::clamp((now_ms-adjust_ms)*.1,0.0,1.0):0;
        late_lead_ms+=std::clamp(wanted-late_lead_ms,-step,step);
    }
    adjust_ms=now_ms;
    update_world_delay(now_ms,period);
    // D23AG1: each picture is planned for the refresh that will show it. The
    // presents are not 1 / present_hz apart when the rate does not divide the
    // display's refresh (120 on 180 Hz: one, then two refreshes).
    uint64_t due=info->next_deadline;
    for(double t=1000.0*due/info->frequency;t-now_ms<=late_lead_ms;due=psx_mod_present_after(due),t=1000.0*due/info->frequency) {
        Frame* next=nullptr;double alpha=0;Frame* f=timeline_pair(t,next,alpha);
        if(!f && (f=menu_alone())) {next=f;alpha=0;}
        if(!f) {++ro_nopair;continue;}
        if(f->njobs>=max_jobs) continue;
        // A new capture can move this deadline into the next snapshot pair.
        // Its already-submitted job still owns the deadline: do not submit and
        // feed the same presentation twice just because the pair changed.
        bool have=false;
        for(const auto& owner:frames) if(owner.valid) {
            for(int i=0;i<owner.njobs;++i)
                if(std::fabs(owner.target[i]-t)<period*.4) {have=true;break;}
            if(have) break;
        }
        if(have) continue;
        if(!f->frontend) {++timeline_presents; if(pair_starved) ++timeline_starved; if(alpha>1.0) ++timeline_extrapolated; if(next!=f) {
            note_submit(t-now_ms,t-pair_end_ms);
            static const bool pose_trace=std::getenv("DNTTK_POSE_TRACE")!=nullptr;
            if(pose_trace) std::fprintf(stderr,"[submit] host_ms=%.3f t=%.3f lead=%.2f delay=%.2f need=%.2f period=%.3f\n",now_ms,t,late_lead_ms,timeline_delay(),t-pair_end_ms,period);
        }}
        const double look_ms=std::min(t-late_lead_ms,now_ms);
        const int job=submit_job(*f,*next,alpha,!f->frontend,look_ms);
        if(job<0) {++ro_nojob;break;}
        if(next==f) ++menu_alone_jobs;
        const int i=f->njobs++;
        f->alpha[i]=(float)alpha;f->jobs[i]=job;f->failed[i]=false;f->submitted[i]=true;
        f->shows[i]=submitted_menu; f->shows_rev[i]=submitted_rev;
        f->target[i]=t;f->look_time[i]=look_ms;f->late_yaw[i]=last_late_yaw;f->submit_ms[i]=now_ms;++late_jit;
    }
    if(!info->due) {
        const double next_ms=1000.0*info->next_deadline/info->frequency;
        Frame* best=nullptr;int pick=-1;double at=1e30;
        for(auto& f:frames) if(f.valid) for(int i=0;i<f.njobs;++i) {
            // Keep a just-late result for the next present. Dropping every
            // unfinished job immediately after its deadline censored the slow
            // samples from the readiness estimate: a newly expensive view
            // could repeat one image for 100+ ms while all its redraws were
            // thrown away. Bound the grace to two presents to avoid backlog.
            if(f.target[i]<now_ms-period*2) {
                if(f.jobs[i]>=0 && cache_find(f.serial,i)<0) {
                    if(f.submit_ms[i]>0) {
                        note_ready(now_ms-f.submit_ms[i]);
                        f.submit_ms[i]=0;
                    }
                    psx_mod_replay_release(f.jobs[i]);f.jobs[i]=-1;
                }
                continue;
            }
            if(f.jobs[i]<0 || cache_find(f.serial,i)>=0 || f.failed[i]) continue;
            uint64_t tag=0;
            if(f.target[i]<at && psx_mod_replay_job_state(f.jobs[i],&tag)==3 && tag==f.serial) {best=&f;pick=i;at=f.target[i];}
        }
        if(best && (rt_async() || info->slack_ms>=slack_floor_ms)) {
            if(at<=next_ms+period*.5 || next_ms-now_ms>=feed_ms*1.2)
                if(render(*best,pick,info)) ++prefetched;
        }
        return 0;
    }
    shown_target_break(now_ms,period);
    Frame* best=nullptr;int pick=-1;double at=-1;
    for(auto& f:frames) if(f.valid) for(int i=0;i<f.njobs;++i) {
        if(f.target[i]>now_ms+period*.25 || f.target[i]<=at) continue;
        uint64_t tag=0;
        if(cache_find(f.serial,i)>=0 || cache_pending_find(f.serial,i)>=0 ||
           (f.jobs[i]>=0 && !f.failed[i] && psx_mod_replay_job_state(f.jobs[i],&tag)==3 && tag==f.serial)) {best=&f;pick=i;at=f.target[i];}
    }
    if(best) {
        int c=cache_find(best->serial,pick);bool drawn=false;
        // D17AW: queued on the render thread and not finished yet. The
        // single-thread path drew it right here; wait for it a little.
        // D24: or an unseen one before it is shown (due_picture.h), and this
        // one is only queued. Not at unlimited, where late pictures lower the
        // rate (late_pace).
        int before=-1;
        Frame* unseen=target_hz==-1 ? nullptr : unseen_redraw(at,period,before);
        const bool behind=due_picture_stays_behind(unseen?1:-1,psx_mod_replay_wait_budget_ms())!=0;
        if(c<0 && !behind) {
            const int p=cache_pending_find(best->serial,pick);
            if(p>=0 && psx_mod_replay_wait_cache(p,due_wait_ms)) {c=cache_find(best->serial,pick);drawn=true;}
        }
        if(c<0 && (rt_async() || info->slack_ms>=slack_floor_ms) && render(*best,pick,info,!behind)) {c=cache_find(best->serial,pick);drawn=true;}
        if(unseen && (behind || c<0)) {
            const int o=cache_find(unseen->serial,before);
            if(o>=0) {best=unseen;pick=before;c=o;drawn=false;}
        }
        if(c>=0) {
            shown_target=std::max(shown_target,best->target[pick]);
            if(target_hz==-1) late_pace(c==last_shown_cache);
            shown_serial=best->serial;cache[c].used=++cache_clock;++reused;
            ++ro_good;ro_miss_run=0;ro_last_good=std::chrono::steady_clock::now();
            trace(info,best->alpha[pick],best,pick,drawn);last_shown_cache=c;last_shown_vista=best->vista;last_shown_loading=best->loading;return c+1;
        }
    }
    {
        int cls=0;
        for(auto& f:frames) if(f.valid) for(int i=0;i<f.njobs;++i) if(std::fabs(f.target[i]-now_ms)<period*.75) {
            uint64_t tag=0;const int st=f.jobs[i]>=0?psx_mod_replay_job_state(f.jobs[i],&tag):-1;
            cls=std::max(cls,f.failed[i]?3:st==3?2:1);
            if(!f.failed[i] && f.jobs[i]<0) {
                const int pc=cache_pending_find(f.serial,i);
                if(pc>=0) ++ro_miss_rt_pending; else if(cache_find(f.serial,i)<0) ++ro_miss_rt_gone;
            } else if(!f.failed[i] && st==0) ++ro_miss_free;
            else if(!f.failed[i] && st==4) ++ro_miss_wfail;
            if(!f.failed[i] && (st==1 || st==2)) {
                if(st==1) ++ro_miss_queued; else ++ro_miss_running;
                const double age=f.submit_ms[i]>0?now_ms-f.submit_ms[i]:-1;
                if(age>=0) {ro_miss_age_max=std::max(ro_miss_age_max,age);ro_miss_age_sum+=age;++ro_miss_age_n;}
            }
        }
        ++ro_miss_cls[cls];
    }
    ro_good=0;++ro_miss_run;
    if(last_shown_cache>=0 && psx_mod_replay_cache_valid(last_shown_cache)) {
        ++late_repeats;if(target_hz==-1) late_pace(true);
        trace(info,0,nullptr,-2,false);return last_shown_cache+1;
    }
    ++no_job;trace(info,0,nullptr,-1,false);return 0;
}
int provider_picture(const PSXModPresentInfo* info) {
    if(!interp_replay || !input_modernized() || !info) return 0;
    // D34B: native split screen retains alternate viewports in live VRAM.
    // Never display a stale single-view/loading replay over the running match.
    static bool split_screen=false;
    const bool split=psx_mod_read_word(0x800c27bc)==2 && psx_mod_read_half(game_mode)!=0;
    if(split!=split_screen) {reset_timeline();frontend_field=loading_field=0;split_screen=split;}
    if(split) return 0;
    if(info->due) pace_minute();
    if(info->present_hz>0.0) seen_hz=info->present_hz;
    seen_last_flip=info->last_flip; seen_frequency=info->frequency;
    if(info->flip_interval>0.02 && info->flip_interval<0.15) seen_interval+=(info->flip_interval-seen_interval)*0.05;
    static const bool nofeed=std::getenv("DNTTK_REPLAY_NOFEED")!=nullptr;
    if(nofeed) return 0;
    feed_poll();   // D53A
    if(continuous_timeline()) return timeline_provider(info);
    submit_due(info,shown_frame(info->flips));
    if(!info->due) {prefetch(info);return 0;}
    Frame* shown=shown_frame(info->flips);
    if(!shown || !info->frequency || !info->last_flip) {++no_job;return 0;}
    shown_serial=shown->serial;
    const double interval=info->flip_interval>0.02 && info->flip_interval<0.15 ? info->flip_interval : 2.0/59.94;
    const double alpha=(double)(info->now-info->last_flip)/(double)info->frequency/interval;
    // Developer check: DNTTK_REPLAY_TEST=alpha0 always shows the first redraw
    // (which, without interpolation patches, must equal the real image).
    static const bool test0=[]{const char* t=std::getenv("DNTTK_REPLAY_TEST");return t && !std::strcmp(t,"alpha0");}();
    const double now_ms=(double)info->now*1000.0/(double)info->frequency;
    const double half_ms=info->present_hz>0.0 ? 500.0/info->present_hz : 2.0;
    {const int a=(int)std::min<uint64_t>(serial-shown->serial,3)*2+(rec_frame?1:0); ++ahead_hist[a];}
    for(int i=shown->njobs-1;i>=0;--i) {
        // Late camera: the redraw made for this present, else the newest
        // earlier one that is ready.
        if(late_camera() && !test0) {if(shown->target[i]>now_ms+half_ms*0.5) continue;}   // D23AG1: not the next slot's
        else if(!test0 && shown->alpha[i]>alpha+1e-6) continue;
        if(test0 && i!=0) continue;
        int c=cache_find(shown->serial,i);
        static const bool nodue=std::getenv("DNTTK_REPLAY_NODUE")!=nullptr;
        bool drawn=false;
        if(c<0 && !nodue) {   // D17AW: queued on the render thread
            const int p=cache_pending_find(shown->serial,i);
            if(p>=0 && psx_mod_replay_wait_cache(p,due_wait_ms)) {c=cache_find(shown->serial,i);drawn=true;}
        }
        if(c<0 && !nodue && (rt_async() || info->slack_ms>=slack_floor_ms) && render(*shown,i,info,true)) {c=cache_find(shown->serial,i);drawn=true;}
        if(c>=0) {
            // The same image twice in a row is a repeat (pacing counts it).
            if(late_camera() && !test0) late_pace(c==last_shown_cache);
            cache[c].used=++cache_clock;++reused;trace(info,alpha,shown,i,drawn);last_shown_cache=c;last_shown_vista=shown->vista;last_shown_loading=shown->loading;
            return c+1;
        }
    }
    // Late camera: the real image carries the older game camera, so showing it
    // would swing the view back; repeat the last presented redraw instead.
    if(late_camera() && last_shown_cache>=0 && psx_mod_replay_cache_valid(last_shown_cache) && cache[last_shown_cache].serial+1>=shown->serial) {
        ++late_repeats;late_pace(true);trace(info,alpha,shown,-2,false);return last_shown_cache+1;
    }
    trace(info,alpha,shown,-1,false);
    if(late_camera()) late_pace(true);
    last_shown_cache=-1;
    ++no_job;
    return 0;
}
int provider(const PSXModPresentInfo* info,void*) {
    const int picture=provider_picture(info);
    if(!picture && info && info->due && info->frequency && info->present_hz>0)   // the game's own picture is shown
        shown_target=due_picture_shown_now(1000.0*info->now/info->frequency,1000.0/info->present_hz);
    return picture;
}

// D36Q: the level-end time slip shears the presented picture (Modernized,
// Polymorph; host time, the same at any display rate), held still from the
// first sheared present as Doom's melt holds its last frame.
int present_shear(int,float off[32],int* hold,void*) {
    if(screen_flash_classic() || !input_modernized()) return 0;
    *hold=1;
    return level_end_shear(off);
}
// D39B: Polymorph's present tint (Modernized; Classic and Vanilla never).
// A replay image carries its own tint; anything else shows the live record.
int present_tint_flashes(int slot,float rgbw[4]);
// D17U1: the loading screens' fade through black covers whatever else shows.
int present_tint(int slot,float rgbw[4],void*) {
    const int on=present_tint_flashes(slot,rgbw);
    float f[4];
    if(screen_fade_live(f) && (!on || f[3]>=rgbw[3])) {std::memcpy(rgbw,f,sizeof f);return 1;}
    return on;
}
int present_hold(int slot,void*) {return screen_fade_hold(slot);}
int present_under(int slot,float rgbw[4],void*) {return screen_fade_under(slot,rgbw);}   // D19AM
int present_tint_flashes(int slot,float rgbw[4]) {
    if(screen_flash_classic() || !input_modernized()) return 0;
    // D36P: a blank present (the game's display off between a level and its
    // statistics) shows only the teleport's white hold, never a palfrom flash.
    if(slot==-3) {
        if(level_end_live(rgbw)) return 1;   // D36Q: the time slip's black
        return teleport_flash_live(rgbw) && flash_option_rgbw(screen_flash_option(),rgbw);
    }
    // D20L: over the level-end vista, only its own fade (no hit flash the
    // frame recorded, no teleport white).
    if(level_end_vista_on() || ttk::vista_mode_quiet()) return level_end_live(rgbw) ? 1 : 0;   // and vista mode: no flash over the picture
    bool on=false;
    if(slot>=1 && slot<=cache_entries) {
        const CachedTint& t=cache_tint[slot-1];
        if((on=t.on)) std::memcpy(rgbw,t.rgbw,sizeof t.rgbw);
    } else on=screen_flash_live(rgbw);
    // D36P: the teleport flash, the stronger of the two wins (host time, so a
    // redraw image and the real one show the same step).
    float tp[4];
    if(teleport_flash_live(tp) && (!on || tp[3]>=rgbw[3])) {std::memcpy(rgbw,tp,sizeof tp);on=true;}
    on=on && flash_option_rgbw(screen_flash_option(),rgbw);   // D39C: SCREEN FLASHES
    // D36Q: the time slip covers whatever flash is showing.
    float slip[4];
    if(level_end_live(slip) && (!on || slip[3]>=rgbw[3])) {std::memcpy(rgbw,slip,sizeof slip);on=true;}
    screen_flash_note(slot,rgbw,on);
    // D39E developer trace: per present, the game frame its picture is
    // composed from, the blend toward the next, Duke frozen in that frame, the tint.
    static const bool trace=[]{const char* t=std::getenv("DNTTK_FLASH_TRACE");return t && t[0]=='1';}();
    if(trace && slot>=1 && slot<=cache_entries) {
        const CachedTint& t=cache_tint[slot-1];
        std::fprintf(stderr,"[TTK tint] frame %llu alpha %.3f frozen %d w %.3f\n",(unsigned long long)t.serial,t.alpha,
            (t.duke_word&0x20000u)?1:0,on?rgbw[3]:0.f);
    }
    return on;
}

// D08A44: the present color lookup of the Duke 3D night-vision look. A
// replay image carries its frame's state; anything else, the live state.
uint64_t nv_lut_presents=0;
int present_lut(int slot,void*) {
    bool on;
    if(level_end_vista_on() || ttk::vista_mode_quiet()) return 0;   // D20L: the vista shows the level as it is
    if(slot>=1 && slot<=cache_entries) on=cache_tint[slot-1].night_vision && night_vision_look_duke3d();
    else on=night_vision_look_live();
    nv_lut_presents+=on;
    // Developer trace (DNTTK_NV_TRACE=1): about every two seconds at 180 Hz.
    static const bool trace=[]{const char* t=std::getenv("DNTTK_NV_TRACE");return t && t[0]=='1';}();
    static uint64_t asked=0;
    if(trace && ++asked%360==0) {
        uint64_t s[2];night_vision_look_stats(s);
        std::fprintf(stderr,"[TTK nv] look %s live %d presents %llu of %llu frames cleared %llu glowing objects %llu\n",
            night_vision_look_duke3d()?"duke3d":"original",night_vision_look_live()?1:0,(unsigned long long)nv_lut_presents,
            (unsigned long long)asked,(unsigned long long)s[0],(unsigned long long)s[1]);
    }
    return on;
}

bool modernized_session=false;   // D19G1: FRAME RATE can start replay later
bool slack_fixed=false;
// The present rate's own settings, at a launch and on a FRAME RATE change.
void apply_rate(int32_t hz) {
    target_hz=hz;
    // In-between images above 60 by default (off: DNTTK_FRAME_INTERP=off);
    // 30 shows each game image once and never redraws.
    const char* interp=std::getenv("DNTTK_FRAME_INTERP");
    // D23AG: 60 (redraws at 60 new pictures a second) has them too.
    interp_replay=!(interp && !std::strcmp(interp,"off")) && (hz<0 || hz==0 || hz>=60);
    // Past idle time is not a present deadline. With the optimized rendering
    // path, fixed-rate camera images must not be withheld by that stale EMA.
    // Unlimited retains the guard so overload feeds its adaptive cadence.
    if(!slack_fixed) slack_floor_ms=continuous_timeline() && hz!=-1 ? 0.0 : 0.5;
    pace_div=1;pace_clean=0;pace_backoff=1;
    psx_mod_set_present_divisor(1);
}

// D17BF9 (Modernized): at start-up the game rewrites ADD to ADDU at these
// two words of its vector normalize core 0x800B3D9C (note 83). The compiled
// EXE body is exact for both: the emitter traps neither (no generated ADD
// checks overflow), its C for the patched bytes differs only in the word
// handed to PGXP_ALU, and the PGXP hook treats ADD and ADDU identically.
// Recording the pairs lets the dispatcher run the EXE body instead of the
// overlay loader's cached variant (5.8% of the emulation thread with no
// enemies, 9-10% in a crowd; note 580). Any other word there still refuses
// it. Vanilla keeps the overlay path: that path skips the dispatch-entry
// interrupt check, and since Vanilla times its updates from the emulated
// clock, the static path's earlier interrupt moves idle animation phases
// (note 581). Developer A/B: DNTTK_NORMALISE_EQUIV=0.
void record_normalise_equivalence() {
    const char* t=std::getenv("DNTTK_NORMALISE_EQUIV");
    if(t && t[0]=='0' && !t[1]) return;
    static constexpr uint32_t pairs[][3]={{0x800B3DBCu,0x016C5820u,0x016C5821u},
                                          {0x800B3DC0u,0x016D1020u,0x016D1021u}};
    for(const auto& p:pairs)
        if(!dirty_ram_text_register_equivalent(p[0],p[1],p[2]))
            std::fprintf(stderr,"ttk: normalize equivalence refused at %08X\n",p[0]);
}

void activate() {
    const char* mode=std::getenv("DNTTK_INPUT_MODE");
    if(!mode || std::strcmp(mode,"modernized")) return;
    modernized_session=true;
    record_normalise_equivalence();
    loading_logo_activate();  // D17U2: the loading logo's native entry
    ttk::media::movie_player_activate();   // D18F: the recomp's own movies and cards
    native_pose_activate();   // D17BF10: after the equivalence its 0x800B3D9C check needs
    native_hit_activate();    // D17BF12: after the pose, which it calls directly
    native_draw_activate();   // D17BF8A: after the hit test, whose leaves it reuses
    native_ctl_activate();    // D17BF8C: the class 6 controller shell
    debris_clock_activate();  // D23AS: cosmetic debris off the emulated clock
    view_clock_activate();    // D23AW: the view composition off the emulated clock
    round_blend=round_blend_activate();   // D23AX: sprite rounds blended in the redraws
    if(const char* t=std::getenv("DNTTK_INTERP_STEPS")) {steps=std::clamp(std::atoi(t),1,max_steps);steps_fixed=true;}
    if(const char* t=std::getenv("DNTTK_REPLAY_TEST")) {
        interp_off=!std::strcmp(t,"alpha0") || !std::strcmp(t,"interp_off");
        interp_full=!std::strcmp(t,"alpha1");
    }
    if(const char* t=std::getenv("DNTTK_REPLAY_SLACK_MS")) {slack_floor_ms=std::clamp(std::atof(t),0.0,16.0);slack_fixed=true;}
    if(const char* t=std::getenv("DNTTK_LATE_LEAD_MS")) {late_lead_ms=std::clamp(std::atof(t),2.0,40.0);late_lead_fixed=true;}
    if(const char* t=std::getenv("DNTTK_REPLAY_BUDGET_MS")) {budget_ms=std::clamp(std::atof(t),0.5,16.0);budget_fixed=true;}
    if(const char* t=std::getenv("DNTTK_RT_DUE_WAIT_MS")) due_wait_ms=std::clamp(std::atof(t),0.0,8.0);
    psx_mod_set_replay_status(status_json);
    psx_mod_set_present_tint(present_tint,nullptr);
    psx_mod_set_present_shear(present_shear,nullptr);   // D36Q time slip
    psx_mod_set_present_hold(present_hold,nullptr);     // D17U1 loading fades
    psx_mod_set_present_under(present_under,nullptr);   // D19AM: the title's fades under its menu
    psx_mod_set_present_lut(night_vision_lut(),32,present_lut,nullptr);   // D08A44
    // D23X: the original presentation shows the buffer the game flips to in
    // this vertical blank (a field sooner, as the console scans it out).
    {const char* t=std::getenv("DNTTK_FLIP_PRESENT");psx_mod_set_flip_present(!(t && t[0]=='0' && !t[1]));}
    // D17AW: Polymorph draws its redraws on the host render thread, so the
    // emulation thread only emulates. Classic keeps the single-thread path;
    // DNTTK_RENDER_THREAD=0 (developer) does too.
    psx_mod_set_render_thread(render_thread_wanted());
    const int32_t hz=launch_rate(parse_rate(std::getenv("DNTTK_FRAME_RATE")));
    if(hz==original_rate) return;
    apply_rate(hz);
    replay_on=psx_mod_set_present_replay(provider,nullptr,target_hz)!=0;
}

// Workers fork from a running game, after the window and renderer exist.
bool workers_started=false;
void start_workers_once() {
    if(workers_started || !replay_on || !interp_replay || !replay_context()) return;
    // The game initializes this math routine before gameplay, but may not call
    // it until the opening has begun. Load its exact cached variant now so a
    // first use does not force all render workers to refork during camera motion.
    (void)overlay_loader_prepare_address(0x800B3D9Cu);
    near_clip_prepare();
    render_state_prepare();
    aim_render_prepare();
    impact_follow_prepare();
    workers_started=true;
    psx_mod_replay_workers_visual_timing(1);
    // D23Y6: with placement (a 2-core CPU with SMT: the workers share one
    // core) one worker. Measured on the field laptop at FRAME RATE 120 (the
    // display's 60): BALANCED UI slot 8 game frames lowest tenth 59.2 and
    // presents 59 with one, 56.7-56.9 and 30-52 with three; SIMPLE equal or
    // better everywhere; D23Y4 at 3x Relit 56.2 against 55.3.
    int workers=psx_placement_active() ? 1 : 3;
    if(const char* t=std::getenv("DNTTK_REPLAY_WORKERS")) workers=std::clamp(std::atoi(t),1,8);
    if(psx_mod_replay_workers_start(workers,worker_draw)<=0) interp_replay=false;
}
// D20L (second playtest): the live frame is drawn from the vista too. With
// only the redraw jobs' camera moved, the game itself still drew from Duke's
// camera, so it posed (0x800348d8: joint matrices) only what Duke saw: in the
// shot enemies slid about with still legs, and the redraws had no pose blends
// for them (a lower, uneven look). Now, for each live composition while the
// vista is on, the camera the composition draws through gets the vista (as a
// redraw job's copy: rotation, distance, anchor, room, view matrix and
// translation, eye) and Duke's model reads no joints; the capture taken at
// this entry carries them to the redraws. The camera's bytes and the joint
// count go back at the chain close (0x8001fba0, return 0x80026904), so the
// game's own camera update and Duke are untouched.
// DNTTK_VISTA_LIVE=0 (developer comparison) leaves the live frame on Duke's camera.
extern "C" void psx_ws_note_gte_project(int nverts);   // gpu.c: the widescreen classifier
struct LiveVista {bool on=false;uint32_t base=0,desc=0;uint8_t cam[0xb0];uint8_t joints=0;};
LiveVista live_vista;
uint64_t live_vista_frames=0;
// D20L clearance (third playtest): a vista eye too near a wall showed the
// wall cut open at a corner of the picture (PIG FACTORY's atrium, bottom left
// and right; MOLOCH's hall, top left), and wider screens show more. Gameplay's
// camera is held off walls (clear_lens.inc); a vista is held the same way.
// Once per pose, rays go from the eye along the edges and corners of the
// widest view the game offers (21:9 at the game's 45 degree 4:3 field, hor+)
// to a depth of vista_clearance (the game's own segment query, seeded with
// the vista's room); while one meets the world, the eye moves
// forward along the view (never through a wall) until all are clear, up to
// vista_clearance_reach. A spot with no clear place keeps its eye.
constexpr double vista_clearance_step=64,vista_clearance_reach=2048;
const double vista_clearance=[]{const char* t=std::getenv("DNTTK_VISTA_CLEARANCE");const double v=t?std::atof(t):0;return v>=32 && v<=4096?v:160.0;}();
struct VistaGuard {bool done=false;double eye[3]{},yaw=0,pitch=0;};
VistaGuard vista_guard;
double vista_ray_clear(CPUState* cpu,const double* eye,int room,const double* fwd,const double* right,const double* up,double depth,bool stop_short=false) {
    // tan of the half field: 21:9 across (0.4145 * 7/4), the 4:3 height (0.311)
    static const double th=0.4145*7.0/4.0,tv=0.311;
    const double dirs[8][2]={{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};
    double nearest=depth;
    for(const auto& d:dirs) {
        double to[3],hit[3];int kind=0;
        for(int i=0;i<3;++i) to[i]=eye[i]+depth*(fwd[i]+d[0]*th*right[i]+d[1]*tv*up[i]);
        if(!vista_segment_query(cpu,eye,to,hit,kind,room)) return -1;
        static const bool verbose=[]{const char* t=std::getenv("DNTTK_VISTA_CLEAR");return t && !std::strcmp(t,"v");}();
        if(verbose) std::fprintf(stderr,"[TTK vista] ray %+.0f %+.0f kind %d hit %.0f %.0f %.0f\n",d[0],d[1],kind,hit[0],hit[1],hit[2]);
        if(kind==1) {
            double t=0,n=0;
            for(int i=0;i<3;++i) {t+=(hit[i]-eye[i])*(to[i]-eye[i]);n+=(to[i]-eye[i])*(to[i]-eye[i]);}
            nearest=std::min(nearest,n>0?depth*t/n:0);
            if(stop_short) return nearest;   // a candidate: one wall is enough
        }
    }
    return nearest;
}
void vista_hold_clear(CPUState* cpu) {
    VistaPose v=vista_get();
    if(!v.on || v.room<0) return;
    if(vista_guard.done && v.yaw==vista_guard.yaw && v.pitch==vista_guard.pitch &&
       v.eye[0]==vista_guard.eye[0] && v.eye[1]==vista_guard.eye[1] && v.eye[2]==vista_guard.eye[2]) return;
    static const bool off=[]{const char* t=std::getenv("DNTTK_VISTA_CLEAR");return t && !std::strcmp(t,"0");}();
    vista_guard.done=true;vista_guard.yaw=v.yaw;vista_guard.pitch=v.pitch;
    for(int i=0;i<3;++i) vista_guard.eye[i]=v.eye[i];
    constexpr double rad=3.14159265358979/180;
    const double sy=std::sin(v.yaw*rad),cy=std::cos(v.yaw*rad),sp=std::sin(v.pitch*rad),cp=std::cos(v.pitch*rad);
    const double right[3]={cy,0,-sy},up[3]={-sy*sp,cp,-cy*sp},fwd[3]={sy*cp,sp,cy*cp};
    const double first=vista_ray_clear(cpu,v.eye,v.room,fwd,right,up,vista_clearance);
    if(first<0 || first>=vista_clearance) {
        if(first<0) std::fprintf(stderr,"[TTK vista] the clearance query failed (room %d)\n",v.room);
        if(first>=0) std::fprintf(stderr,"[TTK vista] the view is clear of walls (%.0f)\n",first);
        return;
    }
    if(off) {std::fprintf(stderr,"[TTK vista] a wall %.0f from the eye (clearance off)\n",first);return;}
    const bool embedded=first<1;
    // Candidates forward along the view and down (y+), nearest first: an
    // eye set in a roof (MOLOCH's hall) comes down into the room, one beside
    // a wall moves out along the view. Each must be inside and clear, and,
    // unless the eye starts in the solid, reachable from it without passing
    // a wall. Once per pose (a few hundred queries at most).
    struct Candidate {double f,h,d;};
    std::vector<Candidate> cands;
    for(double f=0;f<=vista_clearance_reach;f+=vista_clearance_step)
        for(double h=0;h<=vista_clearance_reach/2;h+=vista_clearance_step)
            if(f>0 || h>0) cands.push_back({f,h,f*f+h*h});
    std::sort(cands.begin(),cands.end(),[](const Candidate& a,const Candidate& b){return a.d<b.d;});
    const auto t0=std::chrono::steady_clock::now();
    int tried=0;
    for(const Candidate& k:cands) {
        ++tried;
        double eye[3],hit[3];int kind=0;
        for(int i=0;i<3;++i) eye[i]=v.eye[i]+fwd[i]*k.f;
        eye[1]+=k.h;
        if(!embedded && (!vista_segment_query(cpu,v.eye,eye,hit,kind,v.room) || kind==1)) continue;
        const double c=vista_ray_clear(cpu,eye,v.room,fwd,right,up,vista_clearance,true);
        if(c<vista_clearance) continue;
        for(int i=0;i<3;++i) v.eye[i]=eye[i];
        vista_set(v);
        for(int i=0;i<3;++i) vista_guard.eye[i]=v.eye[i];
        std::fprintf(stderr,"[TTK vista] %s %.0f from the eye: moved %.0f forward, %.0f down, to %.0f %.0f %.0f (%d tried, %.1f ms)\n",
                     embedded?"the eye is in the world's solid; a wall":"a wall",first,k.f,k.h,v.eye[0],v.eye[1],v.eye[2],tried,
                     std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
        return;
    }
    std::fprintf(stderr,"[TTK vista] a wall %.0f from the eye: no clear place near; the spot is kept (%.1f ms)\n",first,
                 std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
}
void live_vista_begin(CPUState* cpu) {
    static const bool off=[]{const char* t=std::getenv("DNTTK_VISTA_LIVE");return t && !std::strcmp(t,"0");}();
    // D19AM: the title's composition too (its vista scenes).
    const bool title=cpu->gpr[31]==frontend_ret && psx_mod_read_half(game_mode)==0 && title_vista_live();
    if(off || live_vista.on || !vista_on.load(std::memory_order_relaxed) || (cpu->gpr[31]!=composition_ret && !title)) return;
    vista_hold_clear(cpu);
    const uint32_t base=composition_camera();
    if(!known_camera(base)) return;
    Params p{};
    read_camera(p.camera,base);
    if(!apply_vista(p)) return;
    live_vista.base=base;
    for(uint32_t i=0;i<0xb0;++i) live_vista.cam[i]=psx_mod_read_byte(base+i);
    const CameraState& c=p.camera;
    for(int i=0;i<9;++i) psx_mod_write_half(base+2*i,(uint16_t)c.rot[i]);
    psx_mod_write_half(base+0x42,(uint16_t)c.distance);
    for(int i=0;i<3;++i) psx_mod_write_word(base+0x64+4*i,(uint32_t)c.anchor[i]);
    psx_mod_write_word(base+0x90,c.room);
    for(int i=0;i<9;++i) psx_mod_write_half(base+0x20+2*i,(uint16_t)c.view[i]);
    for(int i=0;i<3;++i) psx_mod_write_word(base+0x34+4*i,(uint32_t)c.view_t[i]);
    for(int i=0;i<3;++i) psx_mod_write_word(base+0x14+4*i,(uint32_t)c.pos[i]);
    live_vista.desc=0;
    live_vista.on=true;++live_vista_frames;
    if(live_vista_frames==1) std::fprintf(stderr,"[TTK vista] the live frames draw from the vista (camera %08x, room %u)\n",base,p.camera.room);
}
void live_vista_end() {
    if(!live_vista.on) return;
    for(uint32_t i=0;i<0xb0;++i) psx_mod_write_byte(live_vista.base+i,live_vista.cam[i]);
    if(live_vista.desc && psx_mod_read_byte(live_vista.desc)==0) psx_mod_write_byte(live_vista.desc,live_vista.joints);
    live_vista.on=false;
}
void composition_entry(CPUState* cpu,uint32_t address) {
    // D08A44: before this frame is captured for the redraws.
    if(address==composition && !psx_mod_replay_active()) night_vision_look_compose();
    // D19: our OPTIONS screens are drawn first, so this image's capture has them.
    if(!psx_mod_replay_active() && address==composition) game_menu_frame(cpu);
    if(!psx_mod_replay_active() && address==composition) screen_fade_composition(psx_mod_read_half(0x800bcbb0));   // D17U1
    if(!psx_mod_replay_active() && address==composition) media::movie_preview_tick();   // D18F: the console's movie
    if(!psx_mod_replay_active() && address==composition) live_vista_begin(cpu);   // D20L, after vista_draw
    static const bool ws_vouch=[]{const char* t=std::getenv("DNTTK_WS_VOUCH");return !t || std::strcmp(t,"0");}();   // developer A/B
    // D20L (second playtest): one-player gameplay is a 3D world, whatever the
    // view holds. The runtime classifies a frame as 3D by GTE projections
    // ([widescreen] gte_game_mode: 3 vertices within 45 frames); the world is
    // drawn by the host path, so a view with no actor in it (a vista over an
    // empty hall, Duke left out) projected none and was presented 4:3 with
    // pillars. The title vouches for its own gameplay frames.
    if(!psx_mod_replay_active() && address==composition && cpu->gpr[31]==composition_ret && input_modernized() &&
       psx_mod_read_half(0x800bcbb0)==1 && psx_mod_read_word(0x800c27bc)==1 && ws_vouch) psx_ws_note_gte_project(3);
    // D19AM: so does a title vista (an empty hall projects no actor either).
    if(!psx_mod_replay_active() && address==composition && cpu->gpr[31]==frontend_ret && title_vista_live() && ws_vouch) psx_ws_note_gte_project(3);
    if(!psx_mod_replay_active() && address==composition && replay_on && interp_replay && frontend_composition(cpu))
        frontend_field=s_frame_count;
    if(!psx_mod_replay_active()) start_workers_once();
    // The live frame that just ended drew these actors.
    if(!psx_mod_replay_active() && address==composition) {
        std::memcpy(drawn,drawing,sizeof(uint32_t)*(size_t)ndrawing);
        std::memcpy(drawn_kind,drawing_kind,sizeof(uint32_t)*(size_t)ndrawing);
        ndrawn=ndrawing;
        ndrawing=0;
    }
    // D44A: this image's earthquake offset is fixed before the capture (its
    // render state carries it to the redraws) and shown after.
    {
        // D23X developer trace (DNTTK_LAT_TRACE): the camera the composition reads.
        static const bool lat_trace=std::getenv("DNTTK_LAT_TRACE")!=nullptr;
        if(lat_trace && !psx_mod_replay_active() && address==composition) {
            static double traced=1e9;
            const double m0=(int16_t)psx_mod_read_half(0x800d6eb0),m2=(int16_t)psx_mod_read_half(0x800d6eb4);
            const double y=std::atan2(-m2,m0);
            double d=std::fmod(y-traced+9.42477796,6.28318531)-3.14159265;
            if(std::abs(d)>0.2) std::fprintf(stderr,"[lat] compose %.2f\n",input_clock_ms());
            traced=y;
        }
    }
    const bool quake=!psx_mod_replay_active() && address==composition && cpu->gpr[31]==composition_ret;
    if(quake) {quake_end();earthquake_compose();}
    composition_hook(cpu,address);
    if(quake) quake_begin(true);
}
// D17U: a loading screen's logo draw (live frames only).
void logo_entry(CPUState* cpu,uint32_t address) {
    // D19: the menu over the loading logo (once per image; see game_menu.cpp).
    if(!psx_mod_replay_active() && address==logo_draw) game_menu_frame(cpu);
    // D17U1: a loading image (one of the three callers), live frames only.
    if(!psx_mod_replay_active() && address==logo_draw) {
        const uint32_t ra=cpu->gpr[31];
        if(ra==0x8001c49cu || ra==0x8002343cu || ra==0x80025818u) {screen_fade_loading_image();loading_logo_image_drawn();}   // D17U2
    }
    if(address!=logo_draw || psx_mod_replay_active() || !replay_on || !interp_replay || !loading_image(cpu)) return;
    if(title_loading_live()) return;
    // Never a second image in a tick that already captured its composition.
    if(rec_frame && rec_frame->valid && !rec_frame->loading) return;
    loading_field=s_frame_count;
    start_workers_once();
    capture(cpu,loading_image_kind);
}
// The object-list loop draws each object through table 0x800c0bf8 by its kind
// (byte +0x14): 0x800632b0, 0x80031d10, 0x80032e78, 0x800348d8 (Duke and
// matrix actors), 0x80031c14, all called (camera, object, ...).
uint32_t drawing_kind[max_actors];
void actor_draw(CPUState* cpu,uint32_t address) {
    // D52: objects drawn through the composition's camera (a game-owned view
    // too); a mirror's stacked camera stays out.
    if((!psx_mod_replay_active() && !interp_replay) || cpu->gpr[4]!=composition_camera()) return;   // a redraw exists only with it on (D24M)
    xf_obj=cpu->gpr[5]; xf_seq=0;
    if(psx_mod_replay_active()) {
        if(quality_profile()) {quality_actor_end(nullptr,0);quality_actor_start=SDL_GetPerformanceCounter();++quality_actor_count;}
        return;
    }
    const uint32_t actor=cpu->gpr[5];
    for(int i=0;i<ndrawing;++i) if(drawing[i]==actor) return;
    if(ndrawing<max_actors) {drawing_kind[ndrawing]=address;drawing[ndrawing++]=actor;}
}
// 0x800292a0(camera, matrix): one transform load inside an object's draw.
// Live frames record it; a worker's redraw substitutes the interpolated one.
void transform_load(CPUState* cpu,uint32_t) {
    if((!psx_mod_replay_active() && !interp_replay) || cpu->gpr[4]!=composition_camera()) return;   // a redraw exists only with it on (D24M)
    const uint32_t sky_ra=cpu->gpr[31];
    // D52: the sky is built around whichever camera draws it.
    const bool sky=sky_transform_call(camera_base,sky_ra);
    static PSX_RL_OBJ SkyRenderIdentity sky_identity;
    static const bool sky_native=[]{const char* t=std::getenv("DNTTK_SKY_CAMERA");return !(t && !std::strcmp(t,"0"));}();
    static const bool sky_trace=std::getenv("DNTTK_SKY_TRACE")!=nullptr;
    if(sky && sky_native && sky_identity.valid(input_host_frame(),g_dirty_ram_code_gen,g_psx_ram)) {
        // xf_obj still names the last world object after its draw returns.
        // Recording the sky under that key made workers replace its freshly
        // calculated eye with an older world-space translation. With late
        // mouse input that displacement can exceed the cloud band's radius.
        // Let the original routine construct BOTH rotation and translation
        // from this worker's camera and original sky timer. Never interpolate
        // the camera-facing backdrop as an independent world object either.
        static unsigned logs=0;
        if(sky_trace && psx_mod_replay_active() && logs++<120) {
            const Mat m=read_mat(cpu->gpr[5]);
            std::fprintf(stderr,"[sky-native] ra=%08x offset=%d,%d,%d phase=%u\n",sky_ra,
                m.t[0]-(int)psx_mod_read_word(camera_base+0x14),
                m.t[1]-(int)psx_mod_read_word(camera_base+0x18),
                m.t[2]-(int)psx_mod_read_word(camera_base+0x1c),psx_mod_read_word(0x800c0c64));
        }
        return;
    }
    // D08A58: rounds in flight (thrown pipe bombs, Dynamite, the grenade,
    // knives, rockets) are drawn by the projectile loop 0x8006d08c through
    // 0x8003177c, which loads one transform (return 0x80031900, the round in
    // s3; pool 0x800da978, 96 records of 0x60). No object draw names them, so
    // that load fell under whichever object was drawn last, usually Duke
    // (never blended, his joints are patched instead): a thrown bomb stepped
    // at the game's rate, most of all looking down with his legs in view.
    // A model round is keyed by its own record; camera-facing sprites (type
    // flag 0x200, the camera's rotation) and stretched streaks (0x1000) keep
    // the old path. The 1536-unit step gate still drops a reused record or a
    // fast round (bolts fly 2000 units a tick).
    uint32_t key=xf_obj;uint16_t seq;
    const uint32_t round=cpu->gpr[19];
    // D23AX: a sprite or streak round builds its transform from the redraw's
    // own camera and the in-between position written into its record; never
    // recorded or substituted (both sides skip it, so the sequence numbers of
    // the object it follows still match).
    if(round_blend && sky_ra==0x80031900u && round>=pool_lo && round<pool_lo+96u*0x60u && !((round-pool_lo)%0x60u) &&
       (psx_mod_read_word(0x800c4bc0u+64u*psx_mod_read_byte(round+0x30))&0x1200u)) return;
    if(sky_ra==0x80031900u && round>=0x800da978u && round<0x800da978u+96u*0x60u && !((round-0x800da978u)%0x60u) &&
       !(psx_mod_read_word(0x800c4bc0u+64u*psx_mod_read_byte(round+0x30))&0x1200u)) {key=round;seq=0;}
    else {
        if(!xf_obj) return;
        seq=xf_seq++;
    }
    const uint32_t m=cpu->gpr[5];
    if(!psx_mod_replay_active()) {
        if(!rec_frame || rec_frame->xf_done || rec_frame->nxf>=Frame::max_xf) return;
        if(!(m>=0x80010000u && m+0x20u<=0x80200000u) && !((m&0x1fffffffu)>=0x1f000000u)) return;
        rec_frame->xf_dec[rec_frame->nxf].state=0;
        // D23BA: a pool round's transform carries its allocator generation
        // (D23AX), so the blend knows the same round in both updates.
        const uint32_t g=key==round ? round_generation(round) : 0u;
        rec_frame->xf[rec_frame->nxf++]={key,seq,(uint16_t)(g ? (g&0x7fffu)|0x8000u : 0u),read_mat(m)};
        static const bool xf_trace=std::getenv("DNTTK_XF_TRACE")!=nullptr;   // developer trace (D08A58)
        if(xf_trace) {const Mat q=read_mat(m);std::fprintf(stderr,"[xf] s=%llu obj=%08x seq=%u ra=%08x t=%d,%d,%d\n",(unsigned long long)rec_frame->serial,key,seq,sky_ra,q.t[0],q.t[1],q.t[2]);}
        return;
    }
    if(!sub_table || !scratch || key==duke) return;
    for(uint32_t k=0;k<sub_n;++k) {
        const uint32_t i=(sub_cursor+k)%sub_n;
        Frame::Xf x; std::memcpy(&x,sub_table+i*sizeof(Frame::Xf),sizeof x);
        if(x.obj!=key || x.seq!=seq) continue;
        static unsigned sky_logs=0;
        if(sky && sky_trace && sky_logs<120) {
            const Mat now=read_mat(m);
            if(std::abs(now.t[0]-x.m.t[0])+std::abs(now.t[1]-x.m.t[1])+std::abs(now.t[2]-x.m.t[2])>10) {
                ++sky_logs;
                std::fprintf(stderr,"[sky-xf] ra=%08x obj=%08x seq=%u now=%d,%d,%d sub=%d,%d,%d eye=%d,%d,%d\n",sky_ra,xf_obj,seq,now.t[0],now.t[1],now.t[2],x.m.t[0],x.m.t[1],x.m.t[2],(int)psx_mod_read_word(camera_base+0x14),(int)psx_mod_read_word(camera_base+0x18),(int)psx_mod_read_word(camera_base+0x1c));
            }
        }
        const uint32_t dst=scratch+0x20u*(i%scratch_n);
        for(int k=0;k<9;++k) psx_mod_write_half(dst+2*k,(uint16_t)x.m.m[k]);
        psx_mod_write_half(dst+18,0);
        for(int k=0;k<3;++k) psx_mod_write_word(dst+0x14+4*k,(uint32_t)x.m.t[k]);
        cpu->gpr[5]=dst;
        sub_cursor=(i+1)%sub_n;
        ++substituted;
        static const bool xf_trace=std::getenv("DNTTK_XF_TRACE")!=nullptr;   // developer trace (D08A58)
        if(xf_trace && key>=0x800da978u && key<0x800dc978u) std::fprintf(stderr,"[xf-sub] obj=%08x t=%d,%d,%d\n",key,x.m.t[0],x.m.t[1],x.m.t[2]);
        return;
    }
    ++sub_misses;
}
// 0x8001fba0 called right after the live composition (return 0x80026904):
// this frame's transforms are complete; redraw the previous frame toward it.
void composition_end(CPUState* cpu,uint32_t) {
    if(!psx_mod_replay_active() && cpu->gpr[31]==0x80026904u) {quake_end();live_vista_end();}
    if(!psx_mod_replay_active() && cpu->gpr[31]==frontend_close_ret) live_vista_end();   // D19AM: the title's flip closes its chain
    if(psx_mod_replay_active() || !interp_replay || !rec_frame) return;
    if(cpu->gpr[31]!=(rec_frame->frontend ? frontend_close_ret : 0x80026904u)) return;
    rec_frame->xf_done=true;
    static const bool pose_trace=std::getenv("DNTTK_POSE_TRACE")!=nullptr;
    if(pose_trace) std::fprintf(stderr,"[pose-ready] serial=%llu host_ms=%.3f\n",
        (unsigned long long)rec_frame->serial,
        1000.0*SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency());
    xf_obj=0;
    if(Frame* prev=frame_by_serial(rec_frame->serial-1)) {
        if(!rec_frame->frontend && !prev->frontend) note_pair_age(1000.0*SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency()-prev->time_ms);
        if(prev->xf_done) queue(*prev,*rec_frame);
    }
    rec_frame=nullptr;
}
} // namespace
uint64_t replay_blended_parts() {return blended_parts;}   // D23AS (debris report)
// D23BA developer: the view check runs the composition twice from one state;
// its entry hook (composition_entry) steps the earthquake each time. The
// countdown, the image's offset and the live quake camera are saved before
// the first run and put back before the second (slot 0), and the first run's
// result is put back after it (slot 1), so both runs see the same tic.
void view_check_quake_hold(int slot,bool save) {
    static QuakeCamera cam[2];
    if(slot<0 || slot>1) return;
    if(save) cam[slot]=quake_cam; else quake_cam=cam[slot];
    earthquake_hold(slot,save);
}
// D14H: Duke's own actor draw in a late first-person redraw uses the body
// camera; every other draw (world, reflection, other actors) the late one.
void replay_quake_camera(bool duke) {
    if(!quake_cam.valid || !quake_cam.eye || quake_cam.duke==duke) return;
    quake_cam.duke=duke;
    write_camera(quake_cam.cam[duke],!body_camera.valid);
}
void replay_quake_restore() {if(!psx_mod_replay_active()) quake_end();}
void replay_beam_roots() {beam_roots_at_barrel();}
static void body_camera_switch(bool duke) {
    if(!body_camera.valid || body_camera.body==duke) return;
    body_camera.body=duke;
    if(body_camera.third) {
        const double s=std::sin(body_camera.turn),c=std::cos(body_camera.turn);
        for(int n=0;n<2;++n) {
            const uint32_t at=camera_base+(n?0x34u:0x14u);int32_t* kept=body_camera.eye[n];
            if(!duke) {for(int i=0;i<3;++i) psx_mod_write_word(at+4*i,(uint32_t)kept[i]);continue;}
            for(int i=0;i<3;++i) kept[i]=(int32_t)psx_mod_read_word(at+4*i);
            const double x=kept[0]-body_camera.pivot[0],z=kept[2]-body_camera.pivot[2];
            psx_mod_write_word(at,(uint32_t)(int32_t)std::lround(body_camera.pivot[0]+x*c-z*s));
            psx_mod_write_word(at+8,(uint32_t)(int32_t)std::lround(body_camera.pivot[2]+z*c+x*s));
        }
    }
    for(int i=0;i<9;++i) {
        psx_mod_write_half(camera_base+2*i,(uint16_t)body_camera.rot[duke][i]);
        psx_mod_write_half(camera_base+0x20+2*i,(uint16_t)body_camera.view[duke][i]);
    }
}
void replay_body_camera(bool own) {
    body_camera_switch(own);
    // D10I: Duke's place in the picture, and a point ahead of him (his facing).
    if(own && present_trace_enabled() && draw_poses.valid) {
        double pos[3],yaw=0;draw_object_pose(duke,pos,&yaw);
        present_trace("duke_root",pos);
        const double a=yaw*2*3.14159265358979/4096;
        const double ahead[3]={pos[0]+256*std::sin(a),pos[1],pos[2]+256*std::cos(a)};
        present_trace("duke_ahead",ahead);
    }
}

// D17AY: an object's position (+4..+12) and heading (+0x1c, 4096 a turn) as
// this draw shows it. A redraw between two game ticks gets the in-between
// value captured with the frames (true); a live draw, or an object neither
// frame recorded, reads guest memory (false). yaw may be null.
bool replay_redraw_active() {return draw_poses.valid;}
bool shot_view(double eye[3],double forward[3],double& age_ms) {
    if(!shown_view_state.ok) return false;
    age_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-shown_view_state.at).count();
    for(int i=0;i<3;++i) {eye[i]=shown_view_state.eye[i];forward[i]=shown_view_state.fwd[i];}
    return true;
}
// D49F: the rows of the view shot_view returned (right, down, forward), each
// normalized as the D49 beam roots normalize the draw's camera rows.
bool shot_view_rows(double rows[9]) {
    if(!shown_view_state.ok) return false;
    for(int r=0;r<3;++r) {
        double n=0; for(int k=0;k<3;++k) n+=(double)shown_view_state.rot[3*r+k]*shown_view_state.rot[3*r+k];
        n=std::sqrt(n); if(n<1024) return false;
        for(int k=0;k<3;++k) rows[3*r+k]=shown_view_state.rot[3*r+k]/n;
    }
    return true;
}
int shot_view_poses(uint32_t obj[],double pos[][3],int max) {
    if(!shown_view_state.ok) return 0;
    const int n=std::min(max,shown_view_state.nposes);
    for(int i=0;i<n;++i) {obj[i]=shown_view_state.pose[i].obj;for(int k=0;k<3;++k) pos[i][k]=shown_view_state.pose[i].pos[k];}
    return n;
}
// D17AY diagnostic: a trace reference reads the in-between pose even under
// DNTTK_DRAW_POSE=tick, so the old and new readers are measured alike.
bool present_trace_reference=false;
bool draw_object_pose(uint32_t obj,double pos[3],double* yaw) {
    if(!draw_poses.tick || present_trace_reference) for(uint32_t i=0;i<draw_poses.n;++i) if(draw_poses.pose[i].obj==obj) {
        const ObjectPose& o=draw_poses.pose[i];
        for(int k=0;k<3;++k) pos[k]=o.pos[k];
        if(yaw) *yaw=o.yaw&0xfff;
        return true;
    }
    for(int k=0;k<3;++k) pos[k]=(int32_t)psx_mod_read_word(obj+4+4*k);
    if(yaw) *yaw=psx_mod_read_half(obj+0x1c)&0xfff;
    return false;
}
// D17AY developer diagnostic, DNTTK_PRESENT_TRACE=1: a presented world point
// relative to the view of the draw that shows it (camera eye +0x14 and view
// rows +0x20 as loaded for this draw), one stderr line per redraw with its
// base frame and fraction. A point that steps at the game tick against the
// interpolated view jumps at each new base frame while moving evenly within
// one (recomp/tools/local/present_trace.py measures that).
bool present_trace_enabled() {static const bool on=std::getenv("DNTTK_PRESENT_TRACE")!=nullptr;return on;}
void present_trace(const char* name,const double world[3]) {
    if(!present_trace_enabled() || !draw_poses.valid) return;
    double d[3],v[3];
    for(int i=0;i<3;++i) d[i]=world[i]-(int32_t)psx_mod_read_word(camera_base+0x14+4*i);
    for(int r=0;r<3;++r) {
        v[r]=0;
        for(int k=0;k<3;++k) v[r]+=(int16_t)psx_mod_read_half(camera_base+0x20+2*(3*r+k))/4096.0*d[k];
    }
    std::fprintf(stderr,"[present] s=%llu a=%.4f body=%d n=%s v=%.2f,%.2f,%.2f\n",(unsigned long long)draw_poses.serial,
        draw_poses.alpha,body_camera.valid && body_camera.body ? 1 : 0,name,v[0],v[1],v[2]);
}

// A presented scalar (an opacity, a blend), logged as v=value,0,1.
void present_trace_value(const char* name,double value) {
    if(!present_trace_enabled() || !draw_poses.valid) return;
    std::fprintf(stderr,"[present] s=%llu a=%.4f body=%d n=%s v=%.5f,0,1\n",(unsigned long long)draw_poses.serial,
        draw_poses.alpha,body_camera.valid && body_camera.body ? 1 : 0,name,value);
}

// D35D1: while Duke's body camera is current in a late redraw, the late
// camera's rotation, so a contact fixed to the world (the push grip) can be
// placed in the body view where the late camera sees the object.
bool replay_late_rotation(int16_t rot[9]) {
    if(!body_camera.valid || !body_camera.body || body_camera.third) return false;
    std::memcpy(rot,body_camera.rot[0],sizeof body_camera.rot[0]);
    return true;
}

// D19G: FRAME RATE confirmed in the in-game OPTIONS. D19G1: from any launch
// rate. 60 stops replay presentation and returns to the original present path
// (as a 60 launch); another rate starts it, the render workers at the next
// composition. False when it cannot apply now (software renderer).
// D23Y1 governor fallback state (replay_load_window).
int floor_bad=0, floor_good=0, floor_wait=120, floor_elapsed=0, floor_since_retry=1000;
int32_t floor_rate=0;   // the rate the redraws ran at before the fallback (0: display)
int32_t capped_hz=0;     // D23Y6: the chosen rate while the display caps it (0: none)
bool floor_active=false; // D23Y6: a fallback is running (floor_rate 0 is the display's rate)
uint64_t floor_fallbacks=0, floor_retries=0;
bool frame_rate_live() {return modernized_session && (replay_on || psx_mod_present_replay_available());}
bool frame_rate_set(const char* value) {
    if(!modernized_session) return false;
    floor_rate=0;floor_active=false;floor_bad=0;   // D23Y1: the player's choice replaces a fallback
    capped_hz=0;                // D23Y6: and a display cap (checked again within a second)
    const int32_t hz=launch_rate(parse_rate(value));
    if(hz==original_rate) {
        if(replay_on && !psx_mod_request_present_replay(nullptr,nullptr,60)) return false;
        replay_on=interp_replay=false;
        target_hz=60;
        reset_timeline();
    } else if(!replay_on) {
        if(!psx_mod_request_present_replay(provider,nullptr,hz)) return false;
        reset_timeline();
        apply_rate(hz);
        replay_on=true;
    } else {
        if(!psx_mod_request_present_replay_rate(hz)) return false;
        apply_rate(hz);
    }
    std::fprintf(stderr,"[TTK replay] frame rate %s\n",value?value:"original");
    return true;
}

// D23E/D23H: emulation load shedding. Late-camera redraws run on the
// emulation thread at every present (D23E: about 1.4 ms each, 19% of the
// thread at 120 Hz in the busy western town), so when the game falls behind
// real time presents go to every 2nd, then 3rd refresh, evenly, before the
// overclock safety net gives up the CPU speed.
//
// D23H: one controller owns both directions, judged once per second of
// gameplay by overclock_lease (modern_controls.cpp), in every frame-rate mode.
// Before, a shed could only be undone by late_pace, which the default present
// timeline runs at Unlimited only, so at 120 Hz or Match Display one savestate
// save (about 90 ms) or F7 menu visit kept 60 or 40 presents until restart.
// - Shed only when two seconds in a row fall behind: a one-off hitch (save,
//   load, menu, worker start) is a single bad second and sheds nothing.
// - After 5 s x backoff clean seconds, try the next faster rate. If it falls
//   behind again within 10 s the probe failed: back down, backoff doubles (at
//   most 16: one probe every 80 s in a scene that cannot hold it).
// - Backoff halves after each clean minute at the full rate, so a session's
//   history does not keep the game slower than the scene needs.
// DNTTK_REPLAY_SHED=0 (developer) never sheds, to measure a scene at full rate.
static bool shed_enabled() {static const bool v=[]{const char* t=std::getenv("DNTTK_REPLAY_SHED");return !(t && t[0]=='0' && !t[1]);}();return v;}
uint64_t audio_sheds=0;
static void shed_step(double feed,const char* why) {
    const bool failed_probe=shed_since_probe<=10;
    if(failed_probe) {shed_backoff=std::min(shed_backoff*2,16);++shed_failed_probes;}
    ++pace_div;++shed_steps;pace_clean=0;pace_presents=pace_bad=0;psx_mod_set_present_divisor(pace_div);++pace_changes;++emu_sheds;
    shed_feed_ms=feed;shed_audio=false;
    shed_since_probe=1000;
    pace_log(failed_probe?"emulation behind, faster rate failed":why,0,shed_backoff);
}
// D23Y1: the governor's last step. Still behind at every 3rd refresh for
// FLOOR_SECONDS judged seconds, the redraws stop and the original
// presentation runs (the field laptop at 120: 43-51 game frames a second with
// the redraws, 60 without); the FRAME RATE setting is unchanged. After
// floor_wait seconds of gameplay it tries the redraws again; a retry that
// falls back within a minute doubles the wait (2, 4, 8 minutes at most), and
// one that falls behind in its first 20 s returns at its first slow second.
// DNTTK_REPLAY_FLOOR=0 (developer) keeps the redraws at any speed.
static bool floor_enabled() {static const bool v=[]{const char* t=std::getenv("DNTTK_REPLAY_FLOOR");return !(t && t[0]=='0' && !t[1]);}();return v;}
constexpr int floor_seconds=3, floor_clear=10;
// D23AF1: a level's lamp bake is running (replay_load_bake). A fallback
// taken then is the bake's doing, not the scene's: it does not double the
// wait, and the redraws come back as soon as the bake ends. A shed backoff
// raised during the bake returns to its value before the bake.
bool load_baking=false, floor_bake=false;
int bake_shed_backoff=0;
uint64_t floor_bake_retries=0;
static bool floor_fallback() {
    if(!psx_mod_request_present_replay(nullptr,nullptr,60)) return false;
    // DNTTK_REPLAY_FLOOR_WAIT=seconds (developer): the first wait before a retry.
    static const bool wait_set=[]{const char* t=std::getenv("DNTTK_REPLAY_FLOOR_WAIT");
        if(t && std::atoi(t)>0) floor_wait=std::clamp(std::atoi(t),5,480);return true;}();
    (void)wait_set;
    floor_rate=capped_hz ? capped_hz : target_hz;floor_active=true;capped_hz=0;
    if(floor_since_retry<=60 && !load_baking) floor_wait=std::min(floor_wait*2,480);
    floor_bake=load_baking;
    replay_on=interp_replay=false;target_hz=60;reset_timeline();
    floor_bad=floor_good=0;floor_elapsed=0;++floor_fallbacks;
    std::fprintf(stderr,"[TTK pace] the original presentation (emulation behind at every %d%s refresh); redraws again in %d s\n",pace_div,pace_div==1?"st":pace_div==2?"nd":"rd",floor_wait);
    return true;
}
static void floor_retry() {
    const int32_t hz=floor_rate;floor_rate=0;floor_active=false;
    if(!psx_mod_request_present_replay(provider,nullptr,hz)) return;
    reset_timeline();apply_rate(hz);replay_on=true;
    floor_since_retry=0;++floor_retries;
    std::fprintf(stderr,"[TTK pace] redraws again (%d Hz requested)\n",(int)hz);
}
// D23Y6: a fixed FRAME RATE above the display's refresh presents at the
// display's rate. Pictures past the panel's refresh never reach the screen
// (the window is unsynchronized and the compositor shows the newest at each
// refresh), yet each costs a redraw: on the field laptop's 60 Hz panel 120
// redraws a second used the 15 W package's headroom for pictures nobody saw,
// the game fell behind and the governor swung between every 1st, 2nd and 3rd
// refresh (120, 60, 40 a second: 40 is an uneven 17/33 ms on 60 Hz). Timed on
// the display (target 0), the presents keep the panel's own period. The
// setting is unchanged; a faster display gets the chosen rate back.
// DNTTK_DISPLAY_CAP=0 (developer) presents at the chosen rate as before.
static bool display_cap_enabled() {static const bool v=[]{const char* t=std::getenv("DNTTK_DISPLAY_CAP");return !(t && t[0]=='0' && !t[1]);}();return v;}
// D23AG: FRAME RATE 60 on a display within 5% of 60 Hz (59.94, 60) is timed
// on the display as well, so it is exactly what 120 gives on that screen
// (D23Y6) rather than a 60.00 clock beating against the panel's refresh.
// Every other fixed rate keeps its own clock up to 5% above the display.
static bool display_timed(int32_t hz,double host) {
    return hz>host*1.05 || (hz==60 && hz>=host*0.95);
}
static void display_cap_check() {
    if(!replay_on || !display_cap_enabled()) return;
    const double host=psx_mod_display_refresh_hz();
    if(host<30.0) return;
    if(target_hz>0 && display_timed(target_hz,host)) {
        if(!psx_mod_request_present_replay_rate(0)) return;
        capped_hz=target_hz;apply_rate(0);
        std::fprintf(stderr,"[TTK replay] frame rate %d on a %.2f Hz display: presents at the display's rate\n",(int)capped_hz,host);
    } else if(target_hz==0 && capped_hz>0 && !display_timed(capped_hz,host)) {
        if(!psx_mod_request_present_replay_rate(capped_hz)) return;
        const int32_t hz=capped_hz;capped_hz=0;apply_rate(hz);
        std::fprintf(stderr,"[TTK replay] frame rate %d (the %.2f Hz display shows it)\n",(int)hz,host);
    }
}
// The governor's slowest step with redraws: the largest divisor that keeps 30
// presents a second, at most every 3rd period (a 120 or 144 Hz timeline: 40
// or 48, as before; a 60 Hz display: every 2nd, 30, never an uneven 20 or 40).
// D23AD: on a timeline under 75 Hz (a 60 Hz panel or TV) the redraws' only
// slower step was every 2nd refresh, 30 pictures a second: rougher than the
// original presentation's 60, and once there the governor stayed for many
// seconds (backoff). There the redraws' last step is every refresh, so a
// scene that cannot hold it goes to the original presentation
// (floor_fallback) instead. Measured on the real 60 Hz screens of the field
// laptop and the TV PC at 120, 2026-11-16: 58.5-60 pictures a second in every
// scene against 30-59 before, game rate unchanged. Faster displays keep the
// 2nd/3rd-refresh steps. DNTTK_REPLAY_SKIP30=0 (developer) restores the step.
static bool skip30() {static const bool v=[]{const char* t=std::getenv("DNTTK_REPLAY_SKIP30");return !(t && t[0]=='0');}();return v;}
static int last_div() {
    if(target_hz==-1) return 16;
    const double rate=target_hz>0 ? (double)target_hz : psx_mod_display_refresh_hz();
    if(rate<=0.0) return 3;
    if(skip30() && rate<75.0) return 1;
    return std::clamp((int)(rate/30.0+1e-6),1,3);
}
void replay_load_bake(bool baking) {
    if(baking && !load_baking) bake_shed_backoff=shed_backoff;
    if(!baking && load_baking) {
        if(bake_shed_backoff>0 && shed_backoff>bake_shed_backoff) shed_backoff=bake_shed_backoff;
        bake_shed_backoff=0;
    }
    load_baking=baking;
}
int replay_load_window(int window) {
    display_cap_check();
    if(!shed_enabled()) window=window==1 ? 2 : window;
    if(floor_active && !replay_on && floor_bake && !load_baking) {
        // D23AF1: the bake that caused this fallback has ended: retry now.
        // A restoration, not a probe: a scene that still cannot hold the
        // redraws falls back by the first-fallback rule (3 slow seconds at
        // the last step), without doubling the wait.
        floor_bake=false;++floor_bake_retries;
        std::fprintf(stderr,"[TTK pace] the lamp bake ended: redraws again now\n");
        floor_retry();
        floor_since_retry=1000;
        return 0;
    }
    if(floor_active && !replay_on) {
        if(window==0 && ++floor_elapsed>=floor_wait) floor_retry();
        return window==1 ? -1 : 0;
    }
    if(replay_on && floor_since_retry<1000) ++floor_since_retry;
    if(!replay_on || !interp_replay || !late_camera()) {shed_bad=shed_clean=0;return window==1 ? -1 : 0;}
    shed_steps=std::min(shed_steps,pace_div-1);  // Unlimited's late_pace shares the divisor
    ++shed_since_probe;
    const double feed=window_feed_n>=10 ? window_feed_sum/(double)window_feed_n : 0.0;
    window_feed_sum=0;window_feed_n=0;
    // Not a gameplay second (menu, pause, load): not judged. D50: it no
    // longer wipes the clean run either; a pause is no evidence of a slow
    // scene (a pause menu held the 11:26 session at 90 for 2 minutes).
    if(window==2) {shed_bad=0;return 0;}
    if(window==1) {
        shed_clean=0;shed_full_clean=0;
        // D23Y1: a retry of the redraws that falls behind in its first 20 s
        // goes straight back to the original presentation.
        if(floor_enabled() && floor_since_retry<=20 && target_hz!=-1 && floor_fallback()) return 1;
        // D17AR3 part 4: a step up that falls behind in its first seconds goes
        // back after one slow second, so a probe costs the game less speed.
        if(pace_div>=last_div()) {
            shed_bad=0;
            floor_good=0;
            if(floor_enabled() && target_hz!=-1 && ++floor_bad>=floor_seconds && floor_fallback()) return 1;
            return -1;
        }
        if(++shed_bad<(shed_since_probe<=10 ? 1 : 2)) return 0;
        shed_bad=0;
        shed_step(feed,"emulation behind");
        return 1;
    }
    // D23Y6: slow seconds at the last step count until floor_clear clean
    // seconds in a row (before: one clean second cleared them). On the field
    // laptop at 3x Relit and every 2nd refresh the slow seconds came one or
    // two at a time between clean ones (game frames lowest tenth 45-53) and
    // never reached three in a row.
    shed_bad=0;
    if(floor_bad && (pace_div<last_div() || ++floor_good>=floor_clear)) floor_bad=floor_good=0;
    if(shed_steps>0) {
        // D17AR3 part 4: step back up once the view's redraws are clearly
        // cheaper than when it shed (turned away from a heavy vista), or
        // after a long clean run. Probing the same heavy view slowed the game
        // for a second each time (slot 10's jetpack view at 180 Hz).
        const bool lighter=feed>0.0 && shed_feed_ms>0.0 && feed<shed_feed_ms*0.75;
        // D50: a shed for the audio ring steps back up after 5 clean seconds,
        // like a lighter view. The ring refills only slowly (the output's
        // rate correction, at most 0.5%), so its level is no guide; a scene
        // that still cannot keep up drains it again and sheds again (and the
        // failed probe doubles the backoff).
        if(++shed_clean>=(lighter || shed_audio ? 5 : 30)*shed_backoff) {
            --pace_div;--shed_steps;shed_clean=0;shed_since_probe=0;++shed_probes;
            pace_clean=0;pace_presents=pace_bad=0;psx_mod_set_present_divisor(pace_div);++pace_changes;
            pace_log("emulation keeping up, trying faster",0,shed_backoff);
        }
    } else if(pace_div==1 && shed_backoff>1 && ++shed_full_clean>=60) {shed_backoff/=2;shed_full_clean=0;}
    return 0;
}

// D17AQ: the audio ring is draining (overclock_lease saw it under a third
// of its fill target). The emulation has been behind long enough to be heard, so
// shed one step now instead of waiting for two slow seconds; the 3 s after
// a savestate load are not exempt. Slot 10's jetpack vista at 180 Hz ran at
// 44-50 fields/s through that window and the 180 ms ring went dry: crackle.
// The second's feed so far is the shed's reference for stepping back up.
int replay_audio_low() {
    if(!shed_enabled() || !replay_on || !interp_replay || !late_camera()) return 0;
    shed_steps=std::min(shed_steps,pace_div-1);
    if(pace_div>=last_div()) return 0;
    const double feed=window_feed_n ? window_feed_sum/(double)window_feed_n : shed_feed_ms;
    shed_bad=shed_clean=shed_full_clean=0;
    shed_step(feed,"audio running low");shed_audio=true;
    ++audio_sheds;
    return 1;
}

// D24W4: a slow spell while the window is away lowers UNLIMITED's rate, and it
// comes back one step at a time, many seconds. The rate from before is taken
// up again at once; every refresh would first be too much for the game
// (note 711). The world's delay and the lead are kept: starting them again
// made pictures repeat.
void replay_window(bool front) {
    static int div=1,backoff=1,steps=0;
    if(!front) {div=pace_div;backoff=pace_backoff;steps=shed_steps;return;}
    pace_clean=0;pace_presents=pace_bad=0;
    if(pace_div<=div) return;
    pace_div=div;pace_backoff=backoff;shed_steps=std::min(steps,div-1);
    psx_mod_set_present_divisor(pace_div);++pace_changes;pace_log("the window came back",0,pace_backoff);
}

// D17AR3: the live frame in progress skips its drawing (host_visibility.inc).
uint64_t ro_drops_total() {return ro_drops;}  // D50 hitch log
bool live_frame_redraw_only() {return live_redraw_only && !psx_mod_replay_active();}
const char* redraw_only_json() {
    static char buffer[384];uint64_t st[11];psx_mod_live_draw_skip_stats(st);
    std::snprintf(buffer,sizeof buffer,"{\"kept\":[%llu,%llu,%llu,%llu,%llu],\"switch\":%s,\"engaged\":%s,\"frames\":%llu,\"engages\":%llu,\"drops\":%llu,\"lists\":%llu,\"prims\":%llu,\"held\":%llu,\"blind\":%d,\"good\":%u}",
        (unsigned long long)st[4],(unsigned long long)st[5],(unsigned long long)st[6],(unsigned long long)st[7],(unsigned long long)st[8],
        redraw_only_switch()?"true":"false",redraw_only_engaged?"true":"false",(unsigned long long)ro_frames,(unsigned long long)ro_engages,(unsigned long long)ro_drops,
        (unsigned long long)st[0],(unsigned long long)st[1],(unsigned long long)st[2],psx_mod_live_draw_blind(),ro_good);
    return buffer;
}
bool redraw_only_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"redrawonly") && std::strncmp(line,"redrawonly ",11)) return false;
    close=false;
    if(line[10]) {
        const char* v=line+11;
        if(!std::strcmp(v,"on")) redraw_only_override=1;
        else if(!std::strcmp(v,"off")) redraw_only_override=0;
        else if(!std::strcmp(v,"default")) redraw_only_override=-1;
        else {say("Usage: redrawonly [on|off|default] (developer, session only)");return true;}
    }
    say(redraw_only_switch()?"Redraw-only live frames on (developer).":"Redraw-only live frames off.");
    return true;
}
// D23AG1 (developer, this session): "presentgrid [on|off] [RATE]" switches the
// refresh grid of a rate that does not divide the display's and may set any
// rate (30 to 1000), so 160 on 240 Hz measures what 120 gives on 180 Hz.
bool present_grid_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"presentgrid") && std::strncmp(line,"presentgrid ",12)) return false;
    close=false;
    const char* v=line+11; while(*v==' ') ++v;
    int set=-1;
    if(!std::strncmp(v,"on",2) && (!v[2] || v[2]==' ')) {set=1;v+=2;}
    else if(!std::strncmp(v,"off",3) && (!v[3] || v[3]==' ')) {set=0;v+=3;}
    while(*v==' ') ++v;
    if(*v && !frame_rate_set(v)) {say("The rate cannot change here.");return true;}
    double st[3];psx_mod_present_grid(set,st);
    char text[160];std::snprintf(text,sizeof text,"Present grid: share %.4f, blank measured %.0f times, last %.1f s ago.",st[0],st[1],st[2]);
    say(text);return true;
}
// D40: the world renderer in game, as EDuke32's setrendermode. Applies at the
// next flip; the OPTIONS row saves the choice, the console does not.
bool world_renderer_request(bool classic) {
    if(!modernized_session) return false;
    world_request.store(classic?1:0);
    return true;
}
const char* world_renderer_json() {
    static char buffer[192];
    const int q=world_request.load();
    std::snprintf(buffer,sizeof buffer,"{\"renderer\":\"%s\",\"pending\":\"%s\",\"switches\":%llu,\"render_thread\":%s}",
        ttk_world_classic()?"classic":"polymorph",q<0?"":q?"classic":"polymorph",(unsigned long long)world_switches,
        psx_mod_replay_render_async()?"true":"false");
    return buffer;
}
bool renderer_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"renderer") && std::strncmp(line,"renderer ",9)) return false;
    close=false;
    if(line[8]) {
        const char* v=line+9;
        const bool classic=!std::strcmp(v,"classic");
        if(!classic && std::strcmp(v,"polymorph")) {say("Usage: renderer [polymorph|classic] (this session; OPTIONS > DISPLAY saves it)");return true;}
        if(!world_renderer_request(classic)) {say("The renderer switch needs the Modernized profile.");return true;}
        say(classic?"Renderer: Classic.":"Renderer: Polymorph.");
        return true;
    }
    say(ttk_world_classic()?"Renderer: Classic.":"Renderer: Polymorph.");
    return true;
}
extern "C" void gl_renderer_present_tint_diag(uint64_t* asked,uint64_t* drawn,float last[4]);
const char* quake_json() {
    static char b[2048];
    std::snprintf(b,sizeof b,"{\"controls\":%s,\"rumble\":%s,\"live\":%llu,\"redraws\":%llu,\"restores\":%llu,\"kept\":%llu}",earthquake_json(),rumble_json(),
        (unsigned long long)quake_live,(unsigned long long)quake_redraws,(unsigned long long)quake_restores,(unsigned long long)quake_kept);
    return b;
}
const char* impact_json() {
    static char b[256];
    std::snprintf(b,sizeof b,"{\"on\":%s,\"glows\":%llu,\"sparks\":%llu,\"glow_misses\":%llu,\"bolt_barrel\":%s,\"bolts_at_barrel\":%llu}",impact_follow_enabled()?"true":"false",
        (unsigned long long)impact_glows,(unsigned long long)impact_sparks,(unsigned long long)impact_glow_misses,bolt_barrel_enabled()?"true":"false",(unsigned long long)bolt_moves);
    return b;
}
const char* frame_replay_debug_json() {
    static char buffer[98304];
    uint64_t tint_asked=0,tint_drawn=0; float tint_last[4]{};
    gl_renderer_present_tint_diag(&tint_asked,&tint_drawn,tint_last);
    int n=std::snprintf(buffer,sizeof buffer,"{\"renderer\":%s,\"flash\":%s,\"quake\":%s,\"impact\":%s,\"on\":%s,\"interp\":%s,\"target_hz\":%d,\"capped_hz\":%d,\"steps\":%d,\"captures\":%llu,\"publishes\":%llu,"
        "\"submits\":%llu,\"rendered\":%llu,\"shown\":%llu,\"no_job\":%llu,\"failures\":%llu,\"serial\":%llu,\"prefetched\":%llu,\"governed\":%llu,\"deferred\":%llu,\"feed_ms\":%.2f,\"budget_ms\":%.2f,\"blended_mats\":%llu,\"blended_poses\":%llu,\"skipped_actors\":%llu,\"camera_cuts\":%llu,\"game_camera_blends\":%llu,\"drawn\":%d,\"pending_flips\":%llu,\"blended_xf\":%llu,\"skipped_objects\":%llu,\"substituted\":%llu,\"sub_misses\":%llu,\"blended_parts\":%llu,\"late\":%s,\"late_applied\":%llu,\"late_skipped\":%llu,\"late_jit\":%llu,\"late_repeats\":%llu,\"lead_ms\":%.1f,\"ready_ms\":%.1f,\"pace_div\":%d,\"pace_backoff\":%d,\"pace_clean\":%d,\"pace_ratio\":%.3f,\"pace_mid\":%llu,\"shed_steps\":%d,\"shed_backoff\":%d,\"shed_probes\":%llu,\"shed_failed_probes\":%llu,\"pace_changes\":%llu,\"emu_sheds\":%llu,\"audio_sheds\":%llu,\"ahead\":[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu]}",
        world_renderer_json(),screen_flash_json(tint_asked,tint_drawn,tint_last),quake_json(),impact_json(),replay_on?"true":"false",interp_replay?"true":"false",(int)target_hz,(int)capped_hz,steps,(unsigned long long)captures,
        (unsigned long long)publishes,(unsigned long long)submits,(unsigned long long)presented,(unsigned long long)reused,
        (unsigned long long)no_job,(unsigned long long)failures,(unsigned long long)serial,
        (unsigned long long)prefetched,(unsigned long long)governed,(unsigned long long)deferred,feed_ms,budget_ms,(unsigned long long)blended_mats,(unsigned long long)blended_poses,
        (unsigned long long)skipped_actors,(unsigned long long)camera_cuts,(unsigned long long)game_camera_blends,ndrawn,(unsigned long long)pending_flips,(unsigned long long)blended_xf,(unsigned long long)skipped_objects,
        (unsigned long long)substituted,(unsigned long long)sub_misses,(unsigned long long)blended_parts,late_camera()?"true":"false",
        (unsigned long long)late_applied,(unsigned long long)late_skipped,(unsigned long long)late_jit,(unsigned long long)late_repeats,late_lead_ms,late_ready_ms,pace_div,pace_backoff,pace_clean,pace_last_ratio,(unsigned long long)pace_mid,shed_steps,shed_backoff,(unsigned long long)shed_probes,(unsigned long long)shed_failed_probes,(unsigned long long)pace_changes,(unsigned long long)emu_sheds,(unsigned long long)audio_sheds,
        (unsigned long long)ahead_hist[0],(unsigned long long)ahead_hist[1],(unsigned long long)ahead_hist[2],(unsigned long long)ahead_hist[3],
        (unsigned long long)ahead_hist[4],(unsigned long long)ahead_hist[5],(unsigned long long)ahead_hist[6],(unsigned long long)ahead_hist[7]);
    // Append the present trace: "ms/alpha/shown/ready/cached/njobs[d]/serial/yaw/t/planned alpha".
    if(n>1 && n<(int)sizeof buffer-64) {
        n-=1;
        n+=std::snprintf(buffer+n,sizeof buffer-n,",\"redraw_only\":%s",redraw_only_json());
        n+=std::snprintf(buffer+n,sizeof buffer-n,",\"security_feed\":{\"submits\":%llu,\"images\":%llu,\"lost\":%llu,\"job\":%d,\"drawing\":%s,\"monitor\":%s}",
            (unsigned long long)feed_submits,(unsigned long long)feed_images,(unsigned long long)feed_lost,feed_job,feed_drawing?"true":"false",security_monitor_debug_json());   // D53A
        n+=std::snprintf(buffer+n,sizeof buffer-n,",\"timeline\":{\"slack_ms\":%.2f,\"pose_lag_ms\":%.2f,\"oldest_age_ms\":%.2f,\"future_evictions\":%llu,\"world_delay_ms\":%.1f,\"world_delay_wanted_ms\":%.1f,\"world_delay_fixed\":%s,\"pair_age_p99_ms\":%.1f,\"presents\":%llu,\"starved\":%llu,\"margin_scale\":%.2f,\"submit_samples\":%u,\"ahead_ms\":[%.2f,%.2f,%.2f,%.2f],\"need_ms\":[%.2f,%.2f,%.2f,%.2f],\"world_draw\":%d,\"extrap_ms\":%.1f,\"extrapolated\":%llu},\"frontend\":{\"live\":%s,\"captures\":%llu,\"resets\":%llu,\"interval_ms\":%.1f,\"delay_ms\":%.1f,\"input\":%s,\"newest\":%s,\"kept\":%llu,\"alone\":%llu,\"held\":%llu,\"game_menu\":%s,\"menu\":%s,\"latency\":%s,\"menu_layer\":%s},\"loading\":{\"live\":%s,\"captures\":%llu,\"resets\":%llu,\"interval_ms\":%.1f,\"fade\":%s},\"logo\":%s,\"trace\":\"",response_slack,response_pose_lag,response_oldest_age,(unsigned long long)response_future_evictions,world_delay_ms,world_delay_wanted,world_delay_fixed?"true":"false",pair_age_p99,(unsigned long long)timeline_presents,(unsigned long long)timeline_starved,
            world_delay_margin_scale,submit_sample_count,
            sample_pct(submit_ahead_samples,submit_sample_count,0),sample_pct(submit_ahead_samples,submit_sample_count,500),sample_pct(submit_ahead_samples,submit_sample_count,990),sample_pct(submit_ahead_samples,submit_sample_count,1000),
            sample_pct(submit_need_samples,submit_sample_count,500),sample_pct(submit_need_samples,submit_sample_count,990),sample_pct(submit_need_samples,submit_sample_count,999),sample_pct(submit_need_samples,submit_sample_count,1000),world_draw,world_extrap_ms,(unsigned long long)timeline_extrapolated,
            frontend_live()?"true":"false",(unsigned long long)frontend_captures,(unsigned long long)frontend_resets,frontend_interval_ms,newest_frontend(),ttk_frontend_input_json(),frontend_newest()?"true":"false",(unsigned long long)menu_kept,(unsigned long long)menu_alone_jobs,(unsigned long long)menu_held,ttk_game_menu_json(),menu_latency_json(),ttk_menu_latency_json(),ttk_menu_layer_json(),
            loading_live()?"true":"false",(unsigned long long)loading_captures,(unsigned long long)loading_resets,loading_interval_ms,screen_fade_json(),loading_logo_json());   // D17U2: logo
        const unsigned first=trace_n>128?trace_n-128:0;
        for(unsigned i=first;i<trace_n && n<(int)sizeof buffer-200;++i) {
            const TraceEntry& e=trace_ring[i%128];
            n+=std::snprintf(buffer+n,sizeof buffer-n,"%.1f/%.2f/%d/%d/%d/%d%s/%u/%.4f/%.6f/%.2f/%.2f/%.3f ",e.ms,e.alpha,e.shown,e.ready,e.cached,e.njobs,e.drawn?"d":"",e.serial,e.yaw,e.t,e.pa,e.age,e.off);
        }
        n+=std::snprintf(buffer+n,sizeof buffer-n,"\",\"queued\":\"");
        const unsigned qf=queue_n>32?queue_n-32:0;
        for(unsigned i=qf;i<queue_n && n<(int)sizeof buffer-40;++i)
            n+=std::snprintf(buffer+n,sizeof buffer-n,"%u@%.1f ",queue_ring[i%32].serial,queue_ring[i%32].ms);
        std::snprintf(buffer+n,sizeof buffer-n,"\"}");
    }
    return buffer;
}
// D49E: "boltbarrel [on|off|default]", session-only A/B of the Laser
// Gatling's bolts drawn from the drawn barrel versus the original launch point.
bool bolt_barrel_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"boltbarrel") && std::strncmp(line,"boltbarrel ",11)) return false;
    close=false;
    if(line[10]) {
        const char* value=line+11;
        if(!std::strcmp(value,"on")) bolt_barrel_override.store(1,std::memory_order_relaxed);
        else if(!std::strcmp(value,"off")) bolt_barrel_override.store(0,std::memory_order_relaxed);
        else if(!std::strcmp(value,"default")) bolt_barrel_override.store(-1,std::memory_order_relaxed);
        else {say("Usage: boltbarrel [on|off|default] (on: Laser Gatling bolts leave the drawn barrel; session only)");return true;}
        close=true;
    }
    char text[160];std::snprintf(text,sizeof text,"Bolt barrel %s: Laser Gatling bolts are drawn %s (session only). Default on.",
        bolt_barrel_enabled()?"on":"off",bolt_barrel_enabled()?"from the drawn barrel":"from the original launch point");
    say(text);return true;
}
} // namespace ttk

// D17U2: whether a present's replay slot shows a loading image.
bool replay_slot_loading(int slot) {return slot>=1 && slot<=ttk::cache_entries && ttk::cache_tint[slot-1].loading;}

TTK_REGISTER(register_ttk_frame_replay, TTK_RANK_FRAME_REPLAY) {
    psx_mod_register_activation_plugin("ttk.frame_rate",ttk::activate);
    psx_mod_register_function_entry_plugin("ttk.frame.replay",ttk::composition,ttk::composition_entry);
    psx_mod_register_function_entry_plugin("ttk.frame.replay",ttk::logo_draw,ttk::logo_entry);
    for(uint32_t a:{0x800632b0u,0x80031d10u,0x80032e78u,0x800348d8u,0x80031c14u})
        psx_mod_register_function_entry_plugin("ttk.frame.replay",a,ttk::actor_draw);
    // After actor_draw: objects in the room they stand in (object_room.inc).
    for(uint32_t a:{0x80031d10u,0x80032e78u}) psx_mod_register_function_entry_plugin("ttk.object.room",a,ttk::object_room_entry);
    psx_mod_register_function_entry_plugin("ttk.frame.replay.profile",0x8001ca4cu,ttk::quality_actor_end);
    // D49E: after the transform's record/substitute step, so the bolt's drawn
    // streak is changed in this draw's own copy only.
    psx_mod_register_function_entry_plugin("ttk.frame.replay.xf",0x800292a0u,[](CPUState* cpu,uint32_t fn){ttk::thrown_pose(cpu);ttk::bell_pose(cpu);ttk::transform_load(cpu,fn);ttk::bolt_at_barrel(cpu);});
    psx_mod_register_function_entry_plugin("ttk.frame.replay",0x8001fba0u,ttk::composition_end);
    psx_mod_register_function_entry_plugin("ttk.frame.replay",ttk::flip,ttk::redraw_only_flip);
}
