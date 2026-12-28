// D70: the level map on Tab (documentation/612-d70-automap.md), modeled on
// Duke Nukem 3D's overhead map in EDuke32 (game.cpp, screens.cpp; research in
// the note). Modernized only; Vanilla never reaches it.
//
// Tab cycles off -> lines over the live view -> the full map (the level's
// floors in their own textures, play goes on) -> off. Escape with a map up
// closes it and the next Tab brings that same map back (EDuke32's
// ud.last_overhead). While a map is up the HUD keys (Minus / Equals by
// default) zoom it, smoothly while held, at EDuke32's rate. The map turns
// with the view: the view's forward is up, Duke's own sprite is at the center
// (in place of the crosshair), always facing up (D70D: as in Duke 3D only the
// map turns; his body's lagging heading is not shown).
//
// Map data (automap_build.cpp, built once per level on a worker thread from a
// copy of guest RAM; nothing is stored per level, so any level in the game's
// room format, a custom one included, gets its map):
// every room's world mesh (the layout the host world walk reads: room +0x32
// piece count, +0x40 pieces; piece +0x14 vertex count, +0x18 polygon list,
// +0x1c 8-byte vertices of x/y/z grid bytes (1024 across, 128 up) relative to
// the room's minimum corner, then an RGBC word; groups 0x60 GT3 / 0x61 GT4 of
// 8-byte records: corner indices, +4 texture index into the render context's
// table 0x800d67a8+0x58 (12 bytes: clut, tpage and four uv)). A quad's corners
// are in PS1 2x2 grid order, so its triangles are (0,1,2) and (1,3,2), both
// wound like the quad. Wound that way, a face whose normal has y > 0 (y is
// down) faces up: a floor. Measured on every level's dump: the floor under
// Duke has +1, the ceiling over him -1 (none of the world faces is
// double-sided).
// - Floors: the faces within 63 degrees of facing up, drawn top-down in their
//   own textures and vertex colors. A floor higher than just over Duke's head
//   is clipped (the map shows the story Duke is on; a pit or a lower floor
//   seen through an opening is shown darker by how far down it is). In the
//   air the story is the floor under him (D70C, story_ground).
// - Lines (Duke 3D's): a floor edge no other floor shares is a wall where the
//   face beyond it rises (white-gray) and a ledge where it falls; coincident
//   upper and lower edges are merged into one ledge (or a step, when the drop
//   is under a stair's height). An edge two rooms' floors share is a frontier:
//   drawn only while one side is explored, as Duke 3D draws a two-sided wall
//   only toward an unexplored sector.
// Explored rooms (EDuke32's show2dsector): each frame, Duke's room and every
// room its open portals lead to (room +0x30 portal count, +0x38 36-byte
// portals, +6 flags bit 1 closed, +0xe target). Cleared when a level starts
// (the play phase begins without a savestate load). A save keeps them in its
// slot's sidecar (savestate_panel.cpp), and a load of that slot brings them
// back; a load without them (older saves) starts from Duke's room.
// dnshowmap shows the unexplored rooms too, dimmed (UZDoom's cheat look).
//
// Follow mode (D70A, EDuke32's Map_Follow_Mode): F with a map up (pc_input.cpp)
// lets the map loose at Duke's place and facing; then Duke's movement and
// turning keys, the mouse and the sticks move and turn the map while Duke
// stands still, and Duke's own sprite is not drawn (EDuke32 screens.cpp skips
// the player in scroll mode). F again follows Duke. The map moves at Duke's
// running pace (half that walking: EDuke32's 40 and 80 a frame are Duke's own
// walk and run there) and turns at an eighth of the camera's turn rate
// (EDuke32: fola += folavel >> 3), in real time at any frame rate.
//
// The presenter (gpu_gl_renderer.c gl_draw_automap) draws the map at every
// present (display rate); this file samples Duke and the view once a game
// frame (the view composition 0x80026164) and interpolates between the last
// two samples, as the redraws do; with the modern camera the view's yaw is the
// latest mouse direction (late_view). In the full map the frame keeps only its
// HUD: the status bar's ordering-table link-up (0x8001fc44) keeps bucket 0
// and empties the world's buckets, so the game's status bar stays over the
// map and the world is not drawn underneath it (EDuke32 skips the 3D view
// there).
#include "psx_replay_local.h"
#include "ttk_automap.h"
#include "automap_build.h"
#include "challenge_era.h"   // D18E
#include "ttk_register.h"
#include "ttk_font.h"
#include "mod_plugins.h"
#include "cpu_state.h"
#include "live_env.h"
#include "pc_input.h"
#include "modern_controls.h"
#include "level_select.h"
#include "savestate.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

extern "C" PSX_RL uint8_t *g_psx_ram;

namespace ttk {
const char* level_era(unsigned level);   // savestate_panel.cpp
bool automap_console_command(const char* line,void (*say)(const char*),bool& close);
void automap_render_state_save(int* full);
void automap_render_state_load(int full);
bool automap_full_frame();   // D17CE2 (sky_borrow.cpp)
void automap_sidecar_capture();
void automap_sidecar_write(std::ostream& out);
bool automap_sidecar_loaded(const std::string& path);
std::string sidecar_path(int slot);      // savestate_panel.cpp
namespace {
#include "automap_duke_art.inc"
constexpr uint32_t rooms_ptr=0x800da454u,rooms_count=0x800da47cu,room_size=88;
constexpr uint32_t player=0x800d7198u,camera=0x800d6eb0u,level_index=0x800be570u,context=0x800d67a8u;
constexpr uint32_t game_mode=0x800bcbb0u,play_phase=0x800ce1b0u,two_player=0x800c3c4cu;
constexpr uint32_t paused_a=0x800be568u,paused_b=0x800d2540u;
// The ordering table (near_clip.cpp): 2048 {newest, oldest} buckets and their bitmap.
constexpr uint32_t ot_buckets=0x800d27a0u,ot_bitmap=0x800d26a0u,ot_slots=2048;
constexpr double tau=6.283185307179586;
// Tuning (developer DNTTK_AUTOMAP="cut head step ledge" overrides, world units).
double cut_above=1600;        // floors this far over Duke's floor are the next story
double step_height=300;       // a drop under this is a stair (faint line)
constexpr double zoom_default=7000,zoom_min=1500,zoom_max=160000;   // half the picture's height
// D70A scroll speed, world units a second (DNTTK_AUTOMAP_SCROLL="run walk"):
// Duke's measured run (note 286, about 2930 units/s) and half of it walking.
double scroll_run=2930,scroll_walk=1465;
// The camera's turn keys (modern_controls.cpp key_turn, EDuke32's preamble
// then normal turn), an eighth of it for the map.
constexpr double build_tic_rate=30*tau/2048;

// ---- state ---------------------------------------------------------------
std::mutex geo_lock;
std::shared_ptr<AutomapGeo> geo;              // published geometry (or null)
std::atomic<uint32_t> geo_gen{0};
std::atomic<bool> building{false};
uint32_t building_tag_table=0,building_tag_level=~0u;

double zoom=zoom_default;double zoom_at=-1;
std::atomic<uint32_t> zoom_bits{0};   // float bits of the zoom for other threads
double fade=0,fade_at=-1;int fade_mode=TTK_AUTOMAP_OFF;

std::mutex explored_lock;
uint32_t explored[TTK_AUTOMAP_ROOM_WORDS]{};
uint32_t explored_level=~0u,explored_table=0,explored_count=0;
uint32_t seen_loads=0;bool was_in_play=false;
PSX_RL int render_full=0;   // this frame keeps only its HUD (a redraw: its job's choice, D70J)
PSX_RL_COPY(render_full)
bool redrawing() {return psx_mod_replay_active()!=0;}
std::atomic<uint32_t> full_asked_ms{0};
std::atomic<uint32_t> hud_kept_ms{0};   // the live frame's status-bar link-up ran with the world emptied

struct Sample {bool valid=false;double t=0,x=0,y=0,z=0,ground=0,yaw=0;unsigned room=0;bool crouched=false;double light=1;};
constexpr double feet_below=505;   // Duke's feet under his origin (measured: support - y 505..509 standing)
std::mutex sample_lock;
Sample prev_s,cur_s;
double walk_phase=0;   // Duke's stride, for the sprite's walk frames
double cut_smooth=0;bool cut_valid=false;double cut_at=-1;

uint64_t stat_presents=0,stat_samples=0,stat_resets=0,stat_sidecar_loads=0;
PSX_RL uint64_t stat_full_frames=0,stat_emptied=0,stat_kept=0;
int stat_last_floors=0,stat_last_lines=0,stat_last_mode=0;
int stat_hud_kept=-1;uint64_t stat_moved=0;double last_cx=0,last_cz=0;   // presents whose center moved (display-rate motion)

// D70A: the free map (scroll mode): its center and its up direction.
struct Scroll {bool valid=false;uint32_t serial=0;double x=0,z=0,yaw=0,at=-1;int turn=0;double turn_since=0;};
Scroll scroll;
uint64_t stat_scroll_frames=0;
// D70E: presents of a mouse turn in scroll mode, those that drew the same
// turn as the last one (held: the stutter), and the largest step (degrees).
// D70F: Duke's size by his height over the floor (EDuke32), the crouch eased.
double crouch_smooth=0,crouch_at=-1,stat_size_factor=1;int stat_frame=0;
// D70G: the map Duke's light, eased as EDuke32's logapproach (half a tic).
double light_smooth=1,light_at=-1;
uint64_t stat_mouse_presents=0,stat_mouse_held=0;double stat_mouse_step_max=0,last_mouse_yaw=0;double last_mouse_at=-1;

std::string caption_text;std::vector<uint32_t> caption_px;int caption_w=0,caption_h=0;uint32_t caption_gen=0;unsigned caption_level=~0u;

bool modernized() {return input_modernized();}
bool in_play() {
    return psx_mod_read_half(game_mode)==1 && psx_mod_read_half(play_phase)==2 && !psx_mod_read_half(two_player);
}
bool unpaused() {return !psx_mod_read_half(paused_a) && !psx_mod_read_half(paused_b);}
double now_ms() {return input_clock_ms();}
double wrap(double a) {while(a>tau/2)a-=tau;while(a<-tau/2)a+=tau;return a;}
double cam_yaw() {return std::atan2((int16_t)psx_mod_read_half(camera+12),(int16_t)psx_mod_read_half(camera+16));}

std::atomic<bool> scroll_reseed{false};
void reset_explored(uint32_t level,uint32_t table,uint32_t count) {
    scroll_reseed.store(true);   // D70A: a free map in a new level starts at Duke
    std::lock_guard<std::mutex> l(explored_lock);
    std::memset(explored,0,sizeof explored);
    explored_level=level;explored_table=table;explored_count=count;
    ++stat_resets;
}
void mark(unsigned room) {if(room<256) explored[room>>5]|=1u<<(room&31);}
// EDuke32's show2dsector: the room Duke is in and the rooms its open portals lead to.
void explore(unsigned room) {
    const uint32_t table=psx_mod_read_word(rooms_ptr),count=psx_mod_read_word(rooms_count);
    if(room>=count || count>256) return;
    std::lock_guard<std::mutex> l(explored_lock);
    mark(room);
    const uint32_t a=table+room*room_size;
    const unsigned pc=psx_mod_read_byte(a+0x30);const uint32_t pl=psx_mod_read_word(a+0x38);
    if(!pc || pc>64 || pl<0x80010000u || pl>0x80200000u-pc*36 || (pl&3)) return;
    for(unsigned p=0;p<pc;++p) {
        if(psx_mod_read_half(pl+p*36+6)&2) continue;   // a closed portal (a shut door)
        const int t=(int16_t)psx_mod_read_half(pl+p*36+14);
        if(t>=0 && uint32_t(t)<count) mark(unsigned(t));
    }
}

// D70C: the story in flight. The game caches Duke's support height (+0x1c8)
// when he lands and keeps it through a jump, a fall or a jetpack flight, so
// the cut stayed over the takeoff floor and a raised floor he flew into was
// clipped until he landed on it. Off his floor, the map's own floor straight
// under his feet decides instead: a floor higher than the support by more
// than a stair is his story at once (he is above it: it is the floor he
// would land on), and so is a floor under him once he has dropped a whole
// story below the support (a long jetpack descent or fall). Passing over a
// gap, a grate or an edge keeps the raised story for air_hold; landing (a new
// support) ends it, as the game's own height is right again. On his floor,
// and in an ordinary jump, the support stays the story (no floor under his
// feet is a stair over it), so walking, stairs, lifts and jumps are as before.
// The cut also never sits below Duke's feet (the present's cut target), so in
// a flight higher than a story a floor under his feet shows before he is over
// it (a tunnel mouth he hovers at); a jump never rises that far.
constexpr double feet_slack=128;   // a floor this far over his feet still counts (his feet sink into slopes)
constexpr double air_hold=350;     // ms
struct Air {bool valid=false;double y=0,at=0;int32_t support=0;int room=-1;};
Air air;
uint64_t stat_air_frames=0,stat_air_starts=0;
double stat_air_floor=0;
double story_ground(const AutomapGeo* g,const Sample& s,double support) {
    const double feet=s.y+feet_below;
    const int32_t sup=int32_t(support);
    if(air.valid && (sup!=air.support || !g)) air.valid=false;   // landed (or a new level)
    double fy=0;int froom=-1;
    if(g && (feet<support-feet_slack || feet>support+feet_slack) &&
       automap_floor_under(*g,s.x,s.z,feet-feet_slack,fy,froom) &&
       (fy<support-step_height || feet>support+cut_above)) {
        if(!air.valid) ++stat_air_starts;
        air.valid=true;air.y=fy;air.at=s.t;air.support=sup;air.room=froom;
    } else if(air.valid && s.t-air.at>air_hold) air.valid=false;
    if(!air.valid) return support;
    ++stat_air_frames;stat_air_floor=air.y;
    if(air.room>=0) explore(unsigned(air.room));   // the room of the floor he is over
    return air.y;
}

void start_build(uint32_t level,uint32_t table) {
    bool expected=false;
    if(!building.compare_exchange_strong(expected,true)) return;
    building_tag_level=level;building_tag_table=table;
    auto copy=std::make_shared<std::vector<uint8_t>>(g_psx_ram,g_psx_ram+0x200000);
    std::thread([copy,level]{
        auto g=automap_build(copy->data(),level,step_height);
        if(g) {
            g->gen=geo_gen.load()+1;
            std::fprintf(stderr,"[TTK automap] level %u: %u rooms, %u faces (%u floors, %u walls, %u ceilings), lines %u wall %u ledge %u step %u frontier, %.1f ms\n",
                         level,g->count,g->faces,g->floor_tris,g->walls,g->ceilings,g->wall_lines,g->ledge_lines,g->step_lines,g->frontier_lines,g->build_ms);
            std::lock_guard<std::mutex> l(geo_lock);
            geo=g;geo_gen.store(g->gen);
        }
        building.store(false);
    }).detach();
}

void make_caption(unsigned level) {
    if(level==caption_level) return;
    caption_level=level;
    char name[96]={};
    if(!level_title(level,name,sizeof name)) name[0]=0;
    const char* era=level_era(level);
    caption_text=std::string(era&&*era?era:"")+"|"+name;
    const int lh=std::max(1,ttk_font_line_height(TTK_FONT_STATS_VALUE));
    const int w1=era&&*era?ttk_font_text_width(TTK_FONT_STATS_LABEL,era):0,w2=*name?ttk_font_text_width(TTK_FONT_STATS_VALUE,name):0;
    caption_w=std::max({w1,w2,0})+2;caption_h=2*lh+2;
    if(w1<0 || w2<0 || caption_w<=2) {caption_px.clear();caption_w=caption_h=0;++caption_gen;return;}
    caption_px.assign(size_t(caption_w)*caption_h,0);
    if(w1>0) ttk_font_draw(TTK_FONT_STATS_LABEL,era,caption_px.data(),caption_w,caption_h,0,0);
    if(w2>0) ttk_font_draw(TTK_FONT_STATS_VALUE,name,caption_px.data(),caption_w,caption_h,0,lh+1);
    ++caption_gen;
}

// Once a live game frame, at the view composition.
void composition_hook(CPUState*,uint32_t) {
    if(redrawing() || !modernized()) return;
    if(!in_play()) {was_in_play=false;return;}
    const uint32_t level=psx_mod_read_word(level_index),table=psx_mod_read_word(rooms_ptr),count=psx_mod_read_word(rooms_count);
    if(!count || count>256) return;
    const uint32_t loads=psx_mod_savestate_loads();
    const bool loaded=loads!=seen_loads;
    seen_loads=loads;
    // A level starts: the play phase begins without a savestate load, or the
    // level itself changed (a load of another level, without a sidecar).
    if(loaded) {
        // A load: its slot's explored rooms (D70 sidecar), else Duke's room only.
        const int slot=savestate_last_load_slot();
        if(slot<0 || !automap_sidecar_loaded(sidecar_path(slot))) reset_explored(level,table,count);
    } else if(!was_in_play) reset_explored(level,table,count);
    else if(level!=explored_level || table!=explored_table || count!=explored_count) reset_explored(level,table,count);
    was_in_play=true;
    std::shared_ptr<AutomapGeo> g;{std::lock_guard<std::mutex> l(geo_lock);g=geo;}
    const bool geo_ok=g && g->level==level && g->table==table && g->count==count;
    if(!geo_ok && !building.load()) start_build(level,table);
    const unsigned room=psx_mod_read_byte(player+0x2e);
    explore(room);
    Sample s;s.valid=true;s.t=now_ms();
    s.x=(int32_t)psx_mod_read_word(player+4);s.y=(int32_t)psx_mod_read_word(player+8);s.z=(int32_t)psx_mod_read_word(player+12);
    s.ground=(int32_t)psx_mod_read_word(player+0x1c8);
    if(std::abs(s.ground-s.y)>8000) s.ground=s.y+feet_below;
    s.ground=story_ground(geo_ok?g.get():nullptr,s,s.ground);
    s.yaw=cam_yaw();s.room=room;
    {const unsigned a=psx_mod_read_half(player+0x60);s.crouched=a==176 || (a>=178 && a<=184);}   // crouch.inc's crouch_pose
    // D70G: the game's light on Duke (the brightness byte his model's draw
    // starts from, 128 = his painted colors; notes 247, 413), darkening only.
    s.light=std::min(1.0,psx_mod_read_byte(player+0x1b)/128.0);
    {
        std::lock_guard<std::mutex> l(sample_lock);
        if(cur_s.valid) {
            const double d=std::hypot(s.x-cur_s.x,s.z-cur_s.z);
            if(d<3000) walk_phase+=d; else walk_phase=0;
        }
        prev_s=cur_s;cur_s=s;
        if(prev_s.valid && std::hypot(s.x-prev_s.x,s.z-prev_s.z)>=3000) prev_s=s;   // a teleport: no slide
    }
    ++stat_samples;
    make_caption(level);
}

// The ordering-table link-ups (note 612, redraw_n2.inc n3): the view
// composition draws the status bar first and links it at 0x8001fc44 (return
// 0x800265ac or 0x800265c4), then the world (sky, rooms, objects, Duke, the
// viewmodel), linked at 0x8001fc44 (return 0x8002690c) and at the chain close
// 0x8001fba0. A link-up walks the 64 bitmap words at 0x800d26a0 (top bit
// first, 32 buckets each) and joins each set bucket of 0x800d27a0 {head,
// tail} to the chain. In the full map every link-up but the status bar's
// finds its buckets empty: the picture keeps only the HUD over black, and the
// presenter draws the map where it is black.
struct Linkup {uint32_t ra;unsigned buckets;bool emptied;uint16_t slots[6];};
Linkup linkups[8];unsigned linkup_n=0;
Linkup last_linkups[8];unsigned last_linkup_n=0;
unsigned hud_slots=1;   // buckets 0..hud_slots-1 are the HUD's (DNTTK_AUTOMAP_HUD_SLOTS)
// Bucket 0 holds the HUD and anything nearer than 32 units to the eye (the
// floor under Duke, a wall brushed past, a muzzle flash, smoke or blood at his
// feet). In the full map the world goes, so that bucket keeps only the HUD:
// every status bar piece, pickup message and item box is a textured polygon
// on texture page 15 (tpage 0x0f, the HUD art), and its texture loads are
// kept with it; textured polygons on other pages, flat polygons and lines
// (the world, effects, screen tints) are taken out.
bool hud_packet(uint32_t q) {
    const uint32_t tag=psx_mod_read_word(q);
    if(!(tag>>24)) return true;                       // an empty link node
    const uint32_t cmd=psx_mod_read_word(q+4)>>24;
    if(cmd<0x20 || cmd>=0x80) return true;            // texture loads, fills, draw modes
    if(cmd>=0x40) return false;                       // lines and sprites: never the HUD
    if(!(cmd&0x04)) return false;                     // flat polygons (tints, effects)
    const uint32_t tp=psx_mod_read_word(q+((cmd&0x10)?24:20))>>16;   // gouraud: one more word before it
    return (tp&0x1f)==0x0f;
}
PSX_RL uint64_t stat_near_cut=0;   // world packets taken out of bucket 0
// Keeps the HUD packets of bucket b in their order; false when none are left.
bool keep_hud_only(uint32_t b) {
    const uint32_t head=psx_mod_read_word(b),tail=psx_mod_read_word(b+4);
    if(!head) return true;
    const uint32_t end=psx_mod_read_word(tail)&0xffffffu;   // the bucket's outgoing link
    uint32_t keep_head=0,keep_tail=0,p=head;
    for(int n=0;n<4096 && p;++n) {
        const uint32_t tag=psx_mod_read_word(p),nx=tag&0xffffffu;
        if(hud_packet(p)) {
            if(keep_tail) psx_mod_write_word(keep_tail,(psx_mod_read_word(keep_tail)&0xff000000u)|(p&0xffffffu));
            else keep_head=p;
            keep_tail=p;
        } else ++stat_near_cut;
        if(p==tail || nx==0xffffffu) break;
        p=0x80000000u|nx;
    }
    if(!keep_head) return false;
    psx_mod_write_word(keep_tail,(psx_mod_read_word(keep_tail)&0xff000000u)|end);
    psx_mod_write_word(b,keep_head);psx_mod_write_word(b+4,keep_tail);
    return true;
}
// Consecutive live frames whose status bar link-up kept only the HUD (the
// developer trace and `automap` state).
std::atomic<unsigned> hud_run{0};uint64_t stat_run_breaks=0;
// The full map drops the world while the presenter draws it (its stamp, at
// most 250 ms old) or, D70J, for 250 ms after the mode turned full: the
// display-rate redraw drawn right after the press runs before the presenter
// has stamped, and keeping its world showed the map a present late.
std::atomic<int> full_seen_mode{TTK_AUTOMAP_OFF};std::atomic<uint32_t> full_since_ms{0};
bool full_wanted() {
    const int mode=input_automap_mode();
    const uint32_t clock=ttk_draw_clock_ms();
    if(full_seen_mode.exchange(mode)!=mode && mode==TTK_AUTOMAP_FULL) full_since_ms.store(clock|1u);
    if(mode!=TTK_AUTOMAP_FULL || !modernized() || !in_play() || !unpaused()) return false;
    const uint32_t asked=full_asked_ms.load(),since=full_since_ms.load();
    return (asked && int32_t(clock-asked)<250) || (since && int32_t(clock-since)<250);   // signed: the presenter's stamp can be a millisecond ahead
}
void linkup_hook(CPUState* cpu,uint32_t address) {
    if(!psx_mod_read_word(0x800bdbd4u)) return;   // no current context: nothing to link
    const uint32_t ra=cpu->gpr[31];
    const bool first=address==0x8001fc44u && (ra==0x800265acu || ra==0x800265c4u);
    if(first) {
        if(!redrawing()) {render_full=full_wanted();std::memcpy(last_linkups,linkups,sizeof linkups);last_linkup_n=linkup_n;linkup_n=0;}
        if(render_full) {++stat_full_frames;if(!redrawing()) {hud_kept_ms.store(uint32_t(now_ms())|1u);hud_run.fetch_add(1);}}
        else if(!redrawing() && hud_run.exchange(0) && input_automap_mode()==TTK_AUTOMAP_FULL) ++stat_run_breaks;
    }
    Linkup rec{ra,0,render_full!=0,{}};
    for(unsigned w=0;w<ot_slots/32;++w) {
        uint32_t bits=psx_mod_read_word(ot_bitmap+4*w);
        if(!bits) continue;
        for(unsigned k=0;k<32;++k) if(bits&(0x80000000u>>k)) {
            const unsigned slot=w*32+k;
            if(rec.buckets<6) rec.slots[rec.buckets]=uint16_t(slot);
            ++rec.buckets;
            if(!render_full) continue;
            const uint32_t b=ot_buckets+8*slot;
            if(slot<hud_slots && (!first || keep_hud_only(b))) {++stat_kept;continue;}
            psx_mod_write_word(b,0);psx_mod_write_word(b+4,0);
            bits&=~(0x80000000u>>k);++stat_emptied;
        }
        if(render_full) psx_mod_write_word(ot_bitmap+4*w,bits);
    }
    if(!redrawing() && linkup_n<8) linkups[linkup_n++]=rec;
}

void tuning() {
    if(const char* t=std::getenv("DNTTK_AUTOMAP_HUD_SLOTS")) hud_slots=unsigned(std::clamp(std::atoi(t),0,2048));
    if(const char* t=std::getenv("DNTTK_AUTOMAP_SCROLL")) {
        double r=scroll_run,w=scroll_walk;
        if(std::sscanf(t,"%lf %lf",&r,&w)>=1) {scroll_run=std::clamp(r,100.0,100000.0);scroll_walk=std::clamp(w,100.0,100000.0);}
    }
    if(const char* t=std::getenv("DNTTK_AUTOMAP")) {
        double a=cut_above,b=step_height;
        if(std::sscanf(t,"%lf %lf",&a,&b)>=1) {cut_above=std::clamp(a,200.0,20000.0);step_height=std::clamp(b,0.0,4000.0);}
    }
}
}   // namespace

// ---- redraw workers -------------------------------------------------------
void automap_render_state_save(int* full) {
    *full=full_wanted();
}
// D70J: the redraw jobs of play carry the map as it is when they are submitted
// for their present (render_state_automap_live), not as it was when their
// game frame was published: the full map's world goes on the press.
void automap_render_state_load(int full) {render_full=full;}
// D17CE2: whether this composition draws the full map (sky_borrow.cpp asks at
// the status bar's link-up, before this file's own hook there decides): a
// redraw keeps its frame's choice, a live frame decides now.
bool automap_full_frame() {return redrawing()?render_full!=0:full_wanted();}

// ---- saves (savestate_panel.cpp) ------------------------------------------
namespace {uint32_t cap_explored[TTK_AUTOMAP_ROOM_WORDS];uint32_t cap_level=~0u,cap_count=0;bool cap_valid=false;}
void automap_sidecar_capture() {
    std::lock_guard<std::mutex> l(explored_lock);
    cap_valid=explored_level!=~0u;
    std::memcpy(cap_explored,explored,sizeof cap_explored);cap_level=explored_level;cap_count=explored_count;
}
void automap_sidecar_write(std::ostream& out) {
    if(!cap_valid) return;
    out<<"automap "<<cap_level<<' '<<cap_count;
    char hex[16];
    for(uint32_t w:cap_explored) {std::snprintf(hex,sizeof hex," %08x",w);out<<hex;}
    out<<"\n";
}
bool automap_sidecar_loaded(const std::string& path) {
    std::ifstream file(path);std::string word;
    while(file>>word) {
        if(word!="automap") continue;
        unsigned level=0,count=0;uint32_t bits[TTK_AUTOMAP_ROOM_WORDS]{};
        if(!(file>>level>>count)) return false;
        for(auto& b:bits) if(!(file>>std::hex>>b)) return false;
        file>>std::dec;
        if(level!=psx_mod_read_word(level_index) || count!=psx_mod_read_word(rooms_count)) return false;
        std::lock_guard<std::mutex> l(explored_lock);
        std::memcpy(explored,bits,sizeof explored);
        explored_level=level;explored_table=psx_mod_read_word(rooms_ptr);explored_count=count;
        ++stat_sidecar_loads;
        std::fprintf(stderr,"[TTK automap] explored rooms restored from the save\n");
        return true;
    }
    return false;
}

// ---- console (developer) --------------------------------------------------
bool automap_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strncmp(line,"automap",7) || (line[7] && line[7]!=' ')) return false;
    close=false;
    const char* arg=line[7]?line+8:"";
    char reply[1024];
    if(!modernized()) {say("Automap: Modernized profile only (Vanilla is unchanged)");return true;}
    if(!std::strcmp(arg,"off")) {input_automap_set_mode(TTK_AUTOMAP_OFF);say("Automap off");return true;}
    if(!std::strcmp(arg,"lines")) {input_automap_set_mode(TTK_AUTOMAP_LINES);say("Automap: lines over the view");return true;}
    if(!std::strcmp(arg,"full")) {input_automap_set_mode(TTK_AUTOMAP_FULL);say("Automap: full map");return true;}
    if(!std::strcmp(arg,"tab")) {automap_input_tab();say("Automap: Tab");return true;}
    if(!std::strcmp(arg,"escape")) {say(automap_input_escape()?"Automap: Escape closed it":"Automap: not open");return true;}
    if(!std::strcmp(arg,"follow")) {say(automap_input_follow()?(input_automap_scroll()?"Automap: scroll mode (FOLLOW MODE ON)":"Automap: following Duke (FOLLOW MODE OFF)"):"Automap: not open");return true;}
    if(!std::strcmp(arg,"reveal")) {const bool v=input_automap_toggle_reveal();say(v?"Automap: showing the whole level":"Automap: explored rooms only");return true;}
    if(!std::strcmp(arg,"clear")) {
        std::lock_guard<std::mutex> l(explored_lock);std::memset(explored,0,sizeof explored);
        say("Automap: explored rooms cleared");return true;
    }
    if(!std::strncmp(arg,"zoom ",5)) {
        const double z=std::atof(arg+5);
        if(z>0) {zoom=std::clamp(z,zoom_min,zoom_max);float f=float(zoom);uint32_t b;std::memcpy(&b,&f,4);zoom_bits.store(b);}
        std::snprintf(reply,sizeof reply,"Automap zoom %.0f (half the picture's height in world units)",zoom);say(reply);return true;
    }
    if(!std::strcmp(arg,"") || !std::strcmp(arg,"state")) {
        std::shared_ptr<AutomapGeo> g;{std::lock_guard<std::mutex> l(geo_lock);g=geo;}
        unsigned n=0;{std::lock_guard<std::mutex> l(explored_lock);for(uint32_t w:explored) n+=unsigned(__builtin_popcount(w));}
        std::snprintf(reply,sizeof reply,
            "automap mode %d zoom %.0f reveal %d explored %u level %u | geo %s level %u rooms %u floors %u lines %zu (wall %u ledge %u step %u frontier %u) %.1f ms gen %u | presents %llu moved %llu full frames %llu emptied %llu kept %llu samples %llu resets %llu sidecar %llu last %d/%d/%d hudkept %d breaks %llu world cut %llu | scroll %d at %.0f %.0f yaw %.1f frames %llu mouse %llu held %llu max %.2f size %.3f crouch %.2f frame %d light %.3f | air %d floor %.0f starts %llu frames %llu story %.0f",
            input_automap_mode(),zoom,input_automap_reveal()?1:0,n,explored_level,
            g?"yes":"no",g?g->level:0,g?g->count:0,g?g->floor_tris:0,g?g->lines.size()/TTK_AUTOMAP_LINE_FLOATS:0,
            g?g->wall_lines:0,g?g->ledge_lines:0,g?g->step_lines:0,g?g->frontier_lines:0,g?g->build_ms:0.0,g?g->gen:0,
            (unsigned long long)stat_presents,(unsigned long long)stat_moved,(unsigned long long)stat_full_frames,(unsigned long long)stat_emptied,(unsigned long long)stat_kept,
            (unsigned long long)stat_samples,(unsigned long long)stat_resets,(unsigned long long)stat_sidecar_loads,
            stat_last_mode,stat_last_floors,stat_last_lines,stat_hud_kept,(unsigned long long)stat_run_breaks,(unsigned long long)stat_near_cut,
            input_automap_scroll()?1:0,scroll.x,scroll.z,scroll.yaw*360/tau,(unsigned long long)stat_scroll_frames,
            (unsigned long long)stat_mouse_presents,(unsigned long long)stat_mouse_held,stat_mouse_step_max,stat_size_factor,crouch_smooth,stat_frame,light_smooth,
            air.valid?1:0,air.y,(unsigned long long)stat_air_starts,(unsigned long long)stat_air_frames,cur_s.ground);
        say(reply);return true;
    }
    if(!std::strcmp(arg,"ot")) {
        // The last frame's link-ups: return address, buckets, emptied.
        std::string out="Link-ups:";
        for(unsigned i=0;i<last_linkup_n;++i) {
            char cell[96];int n=std::snprintf(cell,sizeof cell," %08x:%u%s[",last_linkups[i].ra,last_linkups[i].buckets,last_linkups[i].emptied?"(full)":"");
            for(unsigned j=0;j<last_linkups[i].buckets && j<6;++j) n+=std::snprintf(cell+n,sizeof cell-n,j?",%u":"%u",last_linkups[i].slots[j]);
            std::snprintf(cell+n,sizeof cell-n,"]");out+=cell;}
        say(out.c_str());return true;
    }
    say("automap [state|off|lines|full|tab|escape|follow|reveal|clear|zoom N|ot]");
    return true;
}

}   // namespace ttk

// ---- presenter ------------------------------------------------------------
extern "C" int ttk_automap_view(TtkAutomapView* out) {
    using namespace ttk;
    if(!out) return 0;
    std::memset(out,0,sizeof *out);
    const double now=now_ms();
    const int want=input_automap_mode();
    const bool can=modernized() && in_play() && unpaused();
    static int last_want=TTK_AUTOMAP_OFF;static double want_at=0;
    if(want!=last_want) {last_want=want;want_at=now;}
    // The full map asks the game to drop the world. D70J: it is shown on the
    // press. The redraws follow the request at once (automap_render_state_load),
    // and a picture that still shows the world (a present or two after the
    // press, a path that keeps the world) is covered by the composite's grid
    // check rather than keyed; D70 instead held the line map until six
    // world-free game frames had passed (200 ms) and then faded the full map
    // in (50 ms more).
    if(want==TTK_AUTOMAP_FULL && can) full_asked_ms.store(ttk_draw_clock_ms()|1u);
    int m=want;
    const bool show=m!=TTK_AUTOMAP_OFF && can;
    // Fade: 90 ms in from nothing, 70 ms out (the closing map keeps its last
    // mode); D70J: one map turning into the other switches at once, as
    // EDuke32's.
    if(fade_at<0) fade_at=now;
    const double dt=std::clamp((now-fade_at)/1000.0,0.0,0.1);fade_at=now;
    if(show) {if(fade_mode!=m) {fade=fade_mode!=TTK_AUTOMAP_OFF && fade>0?1.0:std::min(fade,0.35);fade_mode=m;} fade=std::min(1.0,fade+dt/0.09);}
    else fade=std::max(0.0,fade-dt/0.07);
    // D70J developer trace (DNTTK_AUTOMAP_TRACE=1): the presents after a
    // mode change: wanted and shown mode, fade, live world-free frames.
    {
        static const bool trace=[]{const char* t=std::getenv("DNTTK_AUTOMAP_TRACE");return t && *t && *t!='0';}();
        static int left=0;static int traced_want=-1;
        if(trace) {
            if(want!=traced_want) {traced_want=want;left=90;}
            if(left>0) {--left;std::fprintf(stderr,"[automap-trace] t %.1f want %d shown %d fade %.2f run %u\n",now-want_at,want,show?fade_mode:0,fade,hud_run.load());}
        }
    }
    if(fade<=0 || fade_mode==TTK_AUTOMAP_OFF || !modernized() || !in_play() || !unpaused()) {if(!show) fade_mode=TTK_AUTOMAP_OFF;return 0;}
    m=fade_mode;
    std::shared_ptr<AutomapGeo> g;{std::lock_guard<std::mutex> l(geo_lock);g=geo;}
    static std::shared_ptr<AutomapGeo> held;held=g;   // alive until the next call
    if(!g || g->level!=psx_mod_read_word(level_index)) return 0;
    // Zoom: EDuke32's (1 + 1/64) per 1/120 s while held, at any frame rate.
    if(zoom_at<0) zoom_at=now;
    const double zdt=std::clamp((now-zoom_at)/1000.0,0.0,0.1);zoom_at=now;
    if(const int d=input_automap_zoom()) zoom=std::clamp(zoom*std::pow(1.0+1.0/64,-d*120*zdt),zoom_min,zoom_max);
    Sample a,b;double walk;
    {std::lock_guard<std::mutex> l(sample_lock);a=prev_s;b=cur_s;walk=walk_phase;}
    if(!b.valid) return 0;
    if(!a.valid) a=b;
    const double span=std::max(1.0,b.t-a.t);
    const double alpha=std::clamp((now-b.t)/span,0.0,1.0);
    const double x=a.x+(b.x-a.x)*alpha,z=a.z+(b.z-a.z)*alpha;
    const double ground=a.ground+(b.ground-a.ground)*alpha;
    const double feet=a.y+(b.y-a.y)*alpha+feet_below;
    double yaw=a.yaw+wrap(b.yaw-a.yaw)*alpha,pitch=0;
    double late=0;
    if(late_view(late,pitch)) yaw=late;
    // The cut follows Duke's floor smoothly (stairs, lifts), a story above it.
    const double target=std::min(ground-cut_above,feet);   // D70C: never under his feet
    if(!cut_valid || std::abs(target-cut_smooth)>6000) {cut_smooth=target;cut_valid=true;}
    else {const double cdt=cut_at<0?0:std::clamp((now-cut_at)/1000.0,0.0,0.1);cut_smooth+=(target-cut_smooth)*(1-std::exp(-cdt/0.12));}
    cut_at=now;
    // D70A: the free map (scroll mode) moves and turns from Duke's input.
    double sx=x,sz=z,syaw=yaw;
    const bool scrolling=input_automap_scroll();
    if(scrolling) {
        const uint32_t serial=input_automap_scroll_serial();
        if(!scroll.valid || serial!=scroll.serial || scroll_reseed.exchange(false)) {
            scroll.valid=true;scroll.serial=serial;scroll.x=x;scroll.z=z;scroll.yaw=yaw;scroll.at=now;scroll.turn=0;
        }
        const double sdt=std::clamp((now-scroll.at)/1000.0,0.0,0.1);scroll.at=now;
        const double taken=input_automap_take_turn_counts(),pending=input_automap_pending_turn_counts();
        const AutomapScrollInput in=input_automap_scroll_input();
        if(in.turn!=scroll.turn) {scroll.turn=in.turn;scroll.turn_since=now;}
        const double held=(now-scroll.turn_since)/1000.0;
        const double key_rate=held<0.125?5*build_tic_rate:15*build_tic_rate*(in.running?2:1);
        scroll.yaw=wrap(scroll.yaw+(in.turn*key_rate*sdt+taken*input_look_radians_per_count())/8);
        const double speed=(in.running?scroll_run:scroll_walk)*sdt;
        const double fx=std::sin(scroll.yaw),fz=std::cos(scroll.yaw);   // up; right is (fz, -fx)
        scroll.x+=(fx*in.forward+fz*in.right)*speed;
        scroll.z+=(fz*in.forward-fx*in.right)*speed;
        // D70E: drawn with the mouse motion delivered since the last pump
        // (not yet taken), so a mouse turn is smooth at the display rate.
        sx=scroll.x;sz=scroll.z;syaw=wrap(scroll.yaw+pending*input_look_radians_per_count()/8);
        if(taken || pending) last_mouse_at=now;
        if(last_mouse_at>=0 && now-last_mouse_at<50 && !in.turn) {
            const double step=std::abs(wrap(syaw-last_mouse_yaw))*360/tau;
            ++stat_mouse_presents;if(step==0) ++stat_mouse_held;
            stat_mouse_step_max=std::max(stat_mouse_step_max,step);
        }
        last_mouse_yaw=syaw;
        ++stat_scroll_frames;
    } else {
        scroll.at=now;
        if(scroll_reseed.exchange(false)) scroll.valid=false;
    }
    out->mode=m;out->fade=float(fade);
    if(x!=last_cx || z!=last_cz) ++stat_moved;
    last_cx=x;last_cz=z;
    out->cx=float(sx);out->cz=float(sz);
    out->fwd_x=float(std::sin(syaw));out->fwd_z=float(std::cos(syaw));
    out->half_h=float(zoom);
    out->cut_y=float(cut_smooth);out->ground_y=float(ground);
    // Duke's sprite: its walk cycle by distance (a stride of 1400 units over
    // the four frames), still: frame 0. D70D: always facing screen up, as
    // Duke 3D's player on its map: the map turns with the view and Duke never
    // does (with the modern camera his body follows the view late, and the
    // turned sprite showed that lag and stair-stepped edges).
    // D70F: only on the ground, as EDuke32 (screens.cpp: xvel > 16 &&
    // on_ground, else APLAYERTOP): in a jump or on the jetpack the legs hold
    // the first frame. Off the ground is the feet more than 128 over the
    // floor under him (D70C's flight test; crouched the feet sit lower).
    const bool moving=std::hypot(b.x-a.x,b.z-a.z)>8;
    const bool on_ground=ground-feet<128;
    out->duke_frame=moving && on_ground?int(std::fmod(walk,1400.0)/350.0)%k_duke_frames:0;stat_frame=out->duke_frame;
    out->duke_angle=0.f;
    // Duke's size: the sprite's square at this zoom, kept between 0.084 and
    // 0.27 of the picture's height so he always reads. D70B: the pre-rendered
    // figure spans 64 of the canvas's 80 texels and is drawn 1.35 times the
    // D70 stand-in's scale (900 units for 64 texels): 900 * 1.35 * 80 / 64.
    // D70F: EDuke32 (screens.cpp G_DrawOverheadMap) sizes the player by his
    // eye over the floor under him: scale = zoom * (yrepeat 36 + (truefz -
    // z) >> 8), clamped to 22000..131072. Standing (eye 40 << 8) that is 76;
    // crouched the eye settles 18 up (player.cpp: +2816 a tic against the
    // floor's halving), 0.71 of standing; a jump peaks near 1.76; on the
    // jetpack he grows to the clamp, 2.25 of standing at the default zoom 768.
    // Here Duke's standing eye is 797 units (earthquake.inc), so a height e
    // over the floor counts 40 * e / 797; TIME TO KILL's highest jump (1068
    // over his eye) gives 1.70.
    {
        const double cdt=crouch_at<0?0:std::clamp((now-crouch_at)/1000.0,0.0,0.1);crouch_at=now;
        const double want=b.crouched?1.0:0.0;
        crouch_smooth=cdt==0?want:crouch_smooth+(want-crouch_smooth)*(1-std::exp(-cdt/0.048));   // Duke 3D halves the gap a tic
        // D70H: height counts past a 64-unit band: the idle breathing moves
        // Duke's origin about 18 (his feet up to about 10 over the floor) and
        // swelled the sprite by a pixel; Duke 3D's standing eye never moves.
        const double eye=797*(1-crouch_smooth*(1-4608.0/10240))+std::max(0.0,ground-feet-64);
        stat_size_factor=(36+40*eye/797)/76;
    }
    // D70G: EDuke32 shades the player's map sprite by his sector (actors.cpp:
    // shade = logapproach(shade, floor or sky ceiling shade); screens.cpp
    // draws it with that shade). Here: the game's own light on Duke, eased.
    {
        const double ldt=light_at<0?0:std::clamp((now-light_at)/1000.0,0.0,0.1);light_at=now;
        light_smooth=ldt==0?b.light:light_smooth+(b.light-light_smooth)*(1-std::exp(-ldt/0.048));
        out->duke_light=float(light_smooth);
    }
    {
        const double base=std::clamp(1519.0/(2*zoom),0.084,0.27);   // standing (D70B)
        const double at_default=1519.0/(2*zoom_default);              // EDuke32's 58368 at zoom 768
        const double lo=at_default*22000/58368,hi=at_default*131072/58368;
        out->duke_size=float(std::clamp(base*stat_size_factor,std::min(base,lo),std::max(base,hi)));
    }
    {std::lock_guard<std::mutex> l(explored_lock);std::memcpy(out->explored,explored,sizeof explored);}
    out->reveal_all=input_automap_reveal()?1:0;
    out->geo_gen=g->gen;
    out->floors=g->floors.data();out->floor_verts=int(g->floors.size()/TTK_AUTOMAP_FLOOR_FLOATS);
    out->lines=g->lines.data();out->line_count=int(g->lines.size()/TTK_AUTOMAP_LINE_FLOATS);
    // D70B: the sheet of the costume this level dresses Duke in (from the
    // disc, render_automap_duke.py); a new generation per costume re-uploads it.
    {
        const uint32_t lv=psx_mod_read_word(level_index);
        unsigned c=lv<sizeof k_duke_costume_of_level ? k_duke_costume_of_level[lv] : 0u;
        // D18E: a challenge stage's era costume, while Duke wears it (cowboy 1, medieval 2, Roman 3).
        if(const uint32_t g=ttk::costume_worn()) c=g==1?1u:g==6?2u:g==10?3u:c;
        out->sprite_gen=1+c;out->sprite=k_duke_sheet+size_t(c)*k_duke_w*k_duke_h*k_duke_frames;
    }
    out->sprite_w=k_duke_w*k_duke_frames;out->sprite_h=k_duke_h;
    out->sprite_frames=scrolling?0:k_duke_frames;   // D70A: no Duke in scroll mode (EDuke32)
    if(m==TTK_AUTOMAP_FULL) {
        const uint32_t kept=hud_kept_ms.load();
        // Closing (Tab, Escape): the game draws its world again at once, so the
        // fading map is laid over the whole picture instead of keyed into it.
        // D70J: keyed from the press (the grid check covers a picture that
        // still shows the world); after 150 ms only while live frames drop
        // the world, else a path that keeps it is covered as before.
        out->hud_kept=want==TTK_AUTOMAP_FULL && ((kept && int32_t(uint32_t(now_ms())-kept)<150) || now-want_at<150);
        stat_hud_kept=out->hud_kept;
        out->caption_gen=caption_gen;
        out->caption=caption_px.empty()?nullptr:caption_px.data();out->caption_w=caption_w;out->caption_h=caption_h;
    }
    ++stat_presents;
    return 1;
}
extern "C" void ttk_automap_presented(int m,int floors,int lines) {
    ttk::stat_last_mode=m;ttk::stat_last_floors=floors;ttk::stat_last_lines=lines;
}

namespace ttk {extern void (*automap_state_save)(int*);extern void (*automap_state_load)(int);}
TTK_REGISTER(register_ttk_automap, TTK_RANK_AUTOMAP) {
    ttk::tuning();
    ttk::automap_state_save=ttk::automap_render_state_save;
    ttk::automap_state_load=ttk::automap_render_state_load;
    psx_mod_register_function_entry_plugin("ttk.automap.sample",0x80026164u,ttk::composition_hook);
    psx_mod_register_function_entry_plugin("ttk.automap.full",0x8001fc44u,ttk::linkup_hook);
    psx_mod_register_function_entry_plugin("ttk.automap.full",0x8001fba0u,ttk::linkup_hook);
}
