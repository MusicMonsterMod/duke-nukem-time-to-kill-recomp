// D41L: props that are light sources (prop_lights.cpp). See
// documentation/436-d41l-saloon-light.md.
//
// Recognized by their models, so every copy in every level takes part: the
// iron woodburner (a fire behind its grate) and the candle chandelier.
// The near-clip object path, the second texture bank and the light list call
// the module through these pointers, set by its constructor, so test
// binaries that link near_clip.cpp or modern_controls.cpp alone need nothing.
#pragma once
#include "psx_replay_local.h"
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "mod_plugins.h"

namespace ttk {
// D57G: prop_light_ring, the five-candle iron-ring chandelier (prop type 372).
// D57F: prop_light_portal_top, the time machine's hanging top (prop type 192,
// levels 0 and 5): no light of its own, darker metal, a glow at its center.
// D41Y: prop_light_barricade, the construction barricade (prop type 128):
// a halo over its warning lamp while the game's own blink shows it lit.
// D41Z: prop_light_cage, the caged wall lamp (prop type 667): a soft halo
// over its bulb.
// D57C: prop_light_globe, the subway entrance globe lamp (prop type 315):
// a soft halo over the globe.
// D41AA: prop_light_train, the subway train (prop type 77): halos over its
// bumper lamps, roof beacon and headlight, and its crash flash and sparks.
// D57I: prop_light_street, the LA street lamp post (prop type 160): a soft
// sodium-orange glow on its lens.
// D57J: the LA strip club's fixtures (levels 0, 5 and 9): prop_light_neon_bar,
// the ceiling bar with its magenta neon tube and four spot cans (prop type
// 193); prop_light_canopy, the red lampshade over a pole stage (prop type
// 117); prop_light_club_bar, the back bar's shelves (prop type 4). Their
// rooms are nightclub rooms (club_lights.inc); the bar and the canopy carry
// haze glows, the back bar only marks its room.
// D57D: prop_light_table_lamp, the shaded table lamp (prop type 228; level
// 0, the strip club's back room and a furnished room off the street): a
// soft warm glow on its shade.
// D57K: prop_light_pendant, the hanging ceiling lamp (prop type 229; level
// 0 room 8, the LA apartment): a soft warm glow round its bulb.
// D57M: prop_light_bulb, the bare bulb dangling on its cord (prop type 929;
// level 5 room 8, the LA apartment again in Obey or Die): a hanging lamp in
// every rule (its room's switch, an apartment room), a warm glow on the bulb.
enum {prop_light_none=0,prop_light_stove=1,prop_light_chandelier=2,prop_light_ring=3,prop_light_portal_top=4,prop_light_barricade=5,
      prop_light_cage=6,prop_light_train=7,prop_light_globe=8,prop_light_street=9,
      prop_light_neon_bar=10,prop_light_canopy=11,prop_light_club_bar=12,prop_light_table_lamp=13,prop_light_pendant=14,prop_light_bulb=15,
      prop_light_candle_stand=16,prop_light_delorean=17,prop_light_atomic=18,prop_light_powerup=19,prop_light_teleporter=20,
      prop_light_window_ray=21,prop_light_stained_window=22,prop_light_drill_anchor=23};   // D45: a drill pit's beam or wall lamp
// D57X: prop_light_window_ray, a stained-glass window's light ray (prop type
// 476, HOLY TERROR's nave): its hand-built wedge is left undrawn and a soft
// shaft fitted to its window's glass is drawn instead (window_rays.h), with
// dust in the light; prop_light_stained_window, the window's glass (prop
// type 363): a soft glow over the pane. A room holding a ray is a nave room
// (club_lights.inc): pools of the glass's light where the rays land.
inline std::atomic<bool> nave_lights_enabled{true};
// D36P: prop_light_teleporter, a teleporter pad (the model of type 179 in the
// level, teleport_pads.h): a blue light and a glow over its disc that shimmer
// in Duke 3D's rhythm while the pad is usable; dark while it is not.
// D57H: prop_light_candle_stand, the red candle on a tall iron stand (prop
// type 361; level 8, 22 copies): a small warm candle light at its flame and
// a soft halo over the flame (its flame is the model's own animated quads).
// D57N: prop_light_atomic, the atomic health pickup (type 581, both of its
// model records): a light fixture for D41AC (its cyan and red keep their
// glow) and a soft cyan halo; its light is D56's.
// D56B: prop_light_powerup, the three power-up coins (invulnerability 1047,
// invisibility 1045, Double Duke 1046): a light fixture for D41AC, a soft
// camera-facing glow in the coin's color, and the model's own halo ring
// (quads on vertices 18-33, in the coin's plane, so it spun with the coin)
// left undrawn (prop_light_skip_face). Their light is D56's.
// D57B: prop_light_delorean, the secret DeLorean (prop type 238; GOLD AND
// GUNS room 37): its headlights left on and its rear vents aglow; halos on
// the headlamps and the vents.
// D45C: the event levels the glows read, set each tick. They travel with each
// image (RenderState): a redraw thread's own copies change only at a refresh,
// so an event in play never showed there, or stayed on for good.
struct EffectLevels {
    float heat,surge,alarm,flash,alarm_phase,grit;   // drill_fx
    float train_side;uint32_t train_mesh,train_state,train_start,train_crash;
    uint32_t duke_tick;
};
EffectLevels effect_levels_live();
void effect_levels_replay(const EffectLevels& e);
// D57M: a hanging lamp (the shaded one or the bare bulb): an apartment room's mark.
inline bool prop_light_hanging(int kind) {return kind==prop_light_pendant || kind==prop_light_bulb;}
inline bool prop_light_club_kind(int kind) {return kind>=prop_light_neon_bar && kind<=prop_light_club_bar;}
// D57J: the club look (club_lights.inc and the haze glows here): console
// "lamp club off|on" (session; off = the lamps and look before D57J).
inline std::atomic<bool> club_lights_enabled{true};
// D57L: the LA apartment's mood lighting and lamps that follow their room's
// switch (prop_lights.cpp, club_lights.inc); "lamp apartment off|on".
inline std::atomic<bool> apartment_lights_enabled{true};
// D41AC: only light fixtures (a model with a prop_light_kind) may be
// emitters in the D41D shader rule (bright, saturated texels keep their
// unlit look); every other model (Duke, pickups, enemies, doors, furniture)
// dims with the room. Console "lamp emitters all" (session) restores the
// old rule, where any model could be one; "lamp emitters fixtures" the new.
// Developer DNTTK_MODEL_EMITTERS=all starts with the old rule.
// (No thread-local variable here may need a start-up routine: lld loses it in
// whole-program optimization for Windows, D24N. So the default is looked up when read.)
struct EmittersFixturesOnly {
    std::atomic<signed char> set{-1};
    static bool start() {static const bool v=[]{const char* e=std::getenv("DNTTK_MODEL_EMITTERS");return !(e && !std::strcmp(e,"all"));}();return v;}
    bool load(std::memory_order o=std::memory_order_seq_cst) const {const signed char v=set.load(o);return v<0 ? start() : v!=0;}
    void store(bool v,std::memory_order o=std::memory_order_seq_cst) {set.store(v,o);}
};
inline PSX_RL_OBJ EmittersFixturesOnly model_emitters_fixtures_only;
PSX_RL_COPY_INLINE(model_emitters_fixtures_only)
// D57L: the prop record being drawn when prop_light_glows runs (0: not known),
// so a lamp's halo can follow its own room (near_clip.cpp sets it).
inline thread_local uint32_t prop_glow_object=0;
// D57J: the neon bar's spot cans, in the bar's model space: the lens
// centers (x of can i, y, z), the aim (down 25 degrees, along model -z) and
// each can's gel (r g b). Shared by the gel lamps (club_lights.inc) and
// the lens halos and beams (prop_lights.cpp).
constexpr float club_can_x[4]={-1600,-550,550,1600},club_can_y=232,club_can_z=-160;
constexpr float club_can_aim[3]={0,0.42f,-0.91f};
inline PSX_RL float club_gel[4][3]={{1.0f,0.10f,0.55f},{0.30f,0.22f,1.0f},{0.30f,0.22f,1.0f},{1.0f,0.10f,0.55f}};
PSX_RL_COPY_INLINE(club_gel)
// The model kind of an object mesh (prop_light_none for every other mesh).
inline int (*prop_light_kind)(uint32_t mesh)=nullptr;
// Whether the drawn extras (flames, the grate's glow) are on: Modernized,
// Polymorph, PROP LIGHTS not off.
inline bool (*prop_light_visuals)()=nullptr;
// The props' lights for this image, nearest first; shown(room) is the room
// gate (a light whose room Polymorph does not show fades out).
inline unsigned (*prop_light_publish)(PSXModLight* out,unsigned room,bool (*shown)(uint32_t room))=nullptr;
// Glowing extras drawn with a prop (flames, halos, the grate's embers), in
// the mesh's model space, animated from the clock (SDL ticks, as the lights): billboard quads face the
// camera (p[0] the anchor; anchor_y 1 = the quad's bottom edge sits on it,
// 0.5 = centered; sway moves the top edge sideways), others are the quad
// p[0..3] (corners in PS1 order 0 1 2 3: top-left, top-right, bottom-left,
// bottom-right). u, v, tw, th: the texture rectangle in the page at
// prop_light_tpage. rgb: vertex color (128 = the texture as painted).
// D41Q: an upright billboard (a flame) stands along the prop's own up axis
// (model -y) as the camera sees it, turned to face the camera about that
// axis, so its foot stays on the candle and its tip above it from any angle;
// h then foreshortens when looked at along the axis (not below 40%).
struct PropGlow {bool billboard;float p[4][3];float w,h,anchor_y,sway;int u,v,tw,th;uint8_t rgb[3];bool upright;bool on_prop;bool fade;uint8_t rgb_far[3];bool depth;bool late;};   // D57X fade: corners 2 and 3 take rgb_far (a shaft fading along its length); depth: tests the scene's depth (a shaft long enough to pass behind pillars), as a static prop's translucent faces do (D17BX)   // late (D57X stability): painted after the scene (near_clip prop_glow_late_slot), depth-tested, so an opaque face sorted after it never paints over it   // on_prop: drawn just after its prop's own faces, one slot nearer than the prop's nearest (D36P: a pool lying on the pad), so what stands in front still hides it
inline unsigned (*prop_light_glows)(uint32_t mesh,int kind,PropGlow* out,unsigned max)=nullptr;
// D57X: the window shafts' light on Duke (prop_lights.cpp shaft_light): at
// most one models-only light for Duke standing at duke (world); 0 when he is
// in no shaft.
inline unsigned (*prop_light_shaft)(const double duke[3],PSXModLight* out,unsigned max)=nullptr;
// D57F: the vertex color scale for a mesh of this kind (1: as the game
// lit it), when the drawn extras are on.
inline float (*prop_light_tone)(int kind)=nullptr;
// Paints the flame, halo and ember textures into the second bank.
inline void (*prop_light_paint_bank)(uint16_t* bank)=nullptr;

// D57F: the level lamp bound to a prop (D41D1 sign lamps: each energy crystal
// has one at the holder it starts in). Returns 2 when a lamp is bound to a
// prop of this type at exactly p (it lights the prop there), 1 when the level
// has a lamp bound to this type elsewhere (*like filled from it: color,
// radius, strength and its offset from its prop), 0 when none, -1 when the
// level's lamps are not loaded. Game thread. Set by modern_controls.cpp.
struct BoundLamp {float rgb[3],radius,k,off[3];};
inline int (*level_lamp_bound)(uint16_t type,const int32_t p[3],BoundLamp* like)=nullptr;
// D57F: console "lamp crystals off|on" (moved crystals' lights, session).
inline std::atomic<bool> prop_crystals_enabled{true};
// D41X: a prop model whose light this file gives (the fire barrel), so the
// D41D1 sign scan ("lamp signs") makes no second lamp for it.
// D41Y: and the construction barricade's warning lamp.
inline bool (*prop_light_lit_mesh)(uint32_t mesh)=nullptr;
// D41Y: the D55 signal reading of a mesh's animated faces (level 0-1 of the
// frame shown against its brightest frame, and the lit color); false when
// the mesh has none. Game thread. Set by modern_controls.cpp.
inline bool (*prop_signal_now)(uint32_t mesh,float& level,float rgb[3])=nullptr;

// Console "lamp props off|on" (session, for comparison).
inline std::atomic<bool> prop_lights_enabled{true};
// D57B rev 2: the props the DeLorean rests on reach the floor. A model copy
// with its bottom corners lowered, in a block of mod memory (allocated on
// the first live frame, before any redraw worker is forked; filled by the
// live prop scan): +0 the level, +4 count, then (model, copy) pairs. The
// near-clip object path draws the copy instead (prop_mesh_swap).
inline PSX_RL uint32_t prop_stand_block=0;
PSX_RL_COPY_INLINE(prop_stand_block)
constexpr uint32_t prop_stand_block_size=0x800;
inline bool prop_stand_owns(uint32_t address) {return prop_stand_block && address>=prop_stand_block && address<prop_stand_block+prop_stand_block_size;}
inline uint32_t (*prop_mesh_swap)(uint32_t mesh)=nullptr;
// D57N: baked-glow wall textures laid upside down. A wall texture whose
// painted light runs strongly from one end to the other (GOLD AND GUNS: the
// lava pit's glow, bright at the lava) is mostly laid one way up; the few
// faces laid the other way draw with their texture flipped vertically. The
// faces (their records, sorted) are in a mod-memory block allocated on the
// first live frame, filled by the live prop scan: +0 the level, +4 count,
// then the records. Developer: DNTTK_GLOW_FLIP=0 leaves them as they are.
inline PSX_RL uint32_t glow_flip_block=0;
PSX_RL_COPY_INLINE(glow_flip_block)
constexpr uint32_t glow_flip_block_size=0x1000,glow_flip_max=(0x1000-8)/4;
inline bool glow_flip_has(uint32_t record) {
    if(!glow_flip_block) return false;
    const uint32_t n=psx_mod_read_word(glow_flip_block+4);
    if(!n || n>glow_flip_max || psx_mod_read_word(glow_flip_block)!=psx_mod_read_word(0x800be570u)) return false;
    uint32_t lo=0,hi=n;
    while(lo<hi) {const uint32_t mid=(lo+hi)/2,v=psx_mod_read_word(glow_flip_block+8+4*mid);if(v==record) return true;if(v<record) lo=mid+1;else hi=mid;}
    return false;
}
// D57A: lava pools give light ("lamp lava off|on", the session).
inline std::atomic<bool> lava_lights_enabled{true};
// D56: console "lamp pickups off|on" (glowing pickups, session).
inline std::atomic<bool> prop_pickups_enabled{true};
// D56B: console "lamp coins off|on": off keeps the power-up coins' own
// spinning halo and draws no glow (their light stays with "lamp pickups").
inline PSX_RL std::atomic<bool> powerup_glow_enabled{true};
PSX_RL_COPY_INLINE(powerup_glow_enabled)
// D56B: whether a face of a mesh of this kind is left undrawn (the power-up
// coins' halo ring: every corner on vertices 18-33), when the drawn extras
// are on. corners: the face's vertex indices.
inline bool prop_light_skip_face(int kind,const int* corners,unsigned n) {
    if(kind==prop_light_window_ray) return nave_lights_enabled.load(std::memory_order_relaxed);   // D57X: the whole wedge
    if(kind!=prop_light_powerup || !powerup_glow_enabled.load(std::memory_order_relaxed)) return false;
    for(unsigned j=0;j<n;++j) if(corners[j]<18 || corners[j]>33) return false;
    return true;
}

// Second-bank textures (15-bit, semi-transparent texels), page base x 256:
// tpage 0x124 = x 256, 15-bit, additive blending.
constexpr uint32_t prop_light_tpage=0x124;
constexpr int prop_flame_u=0,prop_flame_w=16,prop_flame_h=32;     // a candle flame, base at the bottom
constexpr int prop_halo_u=16,prop_halo_w=32,prop_halo_h=32;       // a soft round glow
constexpr int prop_ember_u=48,prop_ember_w=32,prop_ember_h=16;    // embers behind a grate, hottest low
// D41S: a neutral halo (tinted by the vertex color: glows at flames and
// missiles) and a black semi-transparent patch (planar model shadows, drawn
// with prop_shade_tpage: the same page in mode 0, half the background).
constexpr int prop_white_halo_u=80,prop_white_halo_w=32,prop_white_halo_h=32;
constexpr int prop_shade_u=112,prop_shade_w=4,prop_shade_h=4;
// D57J: a soft light shaft for haze (club spot cans): brightest at the top
// edge (the lens), widening and fading downwards, soft at the sides.
constexpr int prop_beam_u=128,prop_beam_w=32,prop_beam_h=32;
// D36P: a teleporter pad's light pool, a ring lying on the pad: faint over
// the disc, brightest at its edge (prop_pad_ring_edge of the half width),
// fading to nothing at the border.
constexpr int prop_pad_ring_u=160,prop_pad_ring_w=32,prop_pad_ring_h=32;
// D57X: a window's light shaft seen through haze: soft at its two sides with
// a faint streak of the glass's leading, a soft start at the glass (top edge)
// and even down its length (the fade is the quads' vertex colors).
constexpr int prop_shaft_u=192,prop_shaft_w=32,prop_shaft_h=32;
// D57X: a soft rectangular glow (a lit pane seen through haze).
constexpr int prop_pane_u=224,prop_pane_w=32,prop_pane_h=32;
// D57X: the stained glass's light on the floor, as the window projects it: soft
// cells of glass color between faint lead lines, fading at its border (the
// page's rows 32-95: x 256-319, y 32-95).
constexpr int prop_glass_floor_u=0,prop_glass_floor_v=32,prop_glass_floor_w=64,prop_glass_floor_h=64;
constexpr float prop_pad_ring_edge=0.61f;
constexpr uint32_t prop_shade_tpage=0x104;

// Smooth value noise, 0..1, from a time in steps and a seed.
inline float prop_light_noise(double t,uint32_t seed) {
    const double fl=std::floor(t);const uint32_t i=(uint32_t)(int64_t)fl;
    auto h=[seed](uint32_t k){uint32_t x=(k+seed*0x9e3779b9u)*2654435761u;x^=x>>15;x*=0x2c1b3c6du;x^=x>>12;return (float)(x&0xffff)/65535.0f;};
    const float f=(float)(t-fl),s=f*f*(3-2*f);
    return h(i)+(h(i+1)-h(i))*s;
}
// A wood fire, about 0.55..1.0: a slow breath, a lively flutter and now and
// then a lick of flame. ms: a clock in milliseconds (the same in redraw
// workers and the light list).
inline float prop_fire_level(uint32_t ms,uint32_t seed) {
    const double t=ms/1000.0;
    float v=0.80f+0.08f*std::sin((float)(t*2*3.14159265*0.55+seed));
    v+=0.16f*(prop_light_noise(t*7.0,seed)-0.5f)+0.10f*(prop_light_noise(t*17.0,seed+7)-0.5f);
    v+=0.10f*std::max(0.0f,prop_light_noise(t*2.3,seed+13)-0.6f)*2.5f;
    return std::fmin(1.0f,std::fmax(0.5f,v));
}
// Candles: nearly steady, a soft shimmer (about 0.9..1.0).
inline float prop_candle_level(uint32_t ms,uint32_t seed) {
    const double t=ms/1000.0;
    return 0.95f+0.035f*(prop_light_noise(t*5.0,seed)-0.5f)*2+0.015f*std::sin((float)(t*2*3.14159265*0.31+seed));
}
}  // namespace ttk
