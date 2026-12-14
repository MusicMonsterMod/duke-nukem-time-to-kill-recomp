// D36P: teleporter pads that read as live (note 620). Shared by the pad
// lights and glows (prop_lights.cpp, any thread: RAM reads only) and the
// pads' own light byte (teleport.inc, game thread).
//
// A pad is a level object of type 179 (the disc models; PIG FACTORY's
// portal pad is a smaller one). True Grit's prototype triggers (type 719)
// are not pads here: their look comes with that level's work.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include "mod_plugins.h"

namespace ttk {
constexpr uint16_t teleport_pad_type=179;
// Usable now, by the game's own state: the trigger kind decides.
//   portal levels (0, 5, 9): once the portal is open (exit state 1);
//   challenge stages (21-26): once every enemy is dead (enemies left <= 0);
//   in-level pads (class 48): while the pad is idle (+0x35 0: not sending or
//     waiting for Duke to step off);
//   exit pads (the rest): while no level end is under way.
// D20L: behind the level-end vista (the held exit, state 7) the level keeps
// the look it had before the exit: the pads read as before it began.
bool level_end_vista_on();
inline bool teleport_pad_usable(uint32_t o) {
    if(o<0x80010000u || o>0x801fff00u || (o&3)) return false;
    const uint32_t level=psx_mod_read_word(0x800be570u);
    uint8_t exit=psx_mod_read_byte(0x800c5684u);
    // D20L (fifth playtest): once the level ends (exit state 2 on: the
    // countdown, its hold, the page) the pads keep the look they had in play,
    // the one Duke steps into included (it went dark under his feet, and every
    // pad of BLOOD BATHS dark behind the page).
    if(exit>=2) exit=(level==0 || level==5 || level==9) ? 1 : 0;
    if(level==0 || level==5 || level==9) return exit==1;
    if(level>=21 && level<=26) return (int16_t)psx_mod_read_half(0x800d253cu)<=0;   // the game reads it as a half (lh)
    if(psx_mod_read_byte(o+0x15)==0x30) return psx_mod_read_byte(o+0x35)==0;
    return exit==0;
}
// The disc (note 620, "Owning the pad"): every pad model draws its disc as a
// fan of 12 flat textured triangles (record type 0x24, face flag 2: the
// context's constant color, so the object's light never reaches it) on a
// 32x32 4-bit texture whose 16-color palette is the same in every level:
// indices 0-6 and 10 the cyan-white glow, 7-9 and 11-15 the dark rim. The
// palette is the disc's look, as Duke 3D's pad is its tile's frames: the
// disc faces read one of ours from the second texture bank (y 482, x 256
// on, 16 entries each): four shimmer frames and an off one.
constexpr int teleport_pad_clut_x=256,teleport_pad_clut_y=482;
constexpr uint16_t teleport_pad_retail[16]={0xffff,0xfff9,0xfff3,0xff72,0xff2b,0xfed0,0xfe2a,0xc9f0,
                                            0xd5ce,0xc5ad,0xf587,0xb96c,0xc927,0xb107,0xa4e7,0x9484};
enum {teleport_pad_frames=4,teleport_pad_off=4,teleport_pad_palettes=5};
inline bool teleport_pad_glow_index(int i) {return i<=6 || i==10;}
inline float teleport_pad_beat_frame(int f);
// Palette p: shimmer frame 0..3 or the off palette (4).
inline uint16_t teleport_pad_entry(int p,int i) {
    const uint16_t c=teleport_pad_retail[i];
    float r=(float)(c&31),g=(float)((c>>5)&31),b=(float)((c>>10)&31);
    if(p==teleport_pad_off) {
        // Off: dark smoked glass, the pattern kept faintly in a cool gray.
        const float y=0.30f*r+0.59f*g+0.11f*b;
        r=g=b=y*0.12f;b+=y*0.05f;
    } else {
        // Option B's smooth shimmer: the glow rises over frames 0 and 1,
        // flashes toward white on 2 and eases off on 3. The dark rim pulses
        // with the same beat, toward the glow's cyan blue.
        static constexpr float level[teleport_pad_frames]={0.80f,0.92f,1.0f,1.0f};
        static constexpr float white[teleport_pad_frames]={0.0f,0.0f,0.65f,0.15f};
        const float k=level[p],w=white[p];
        if(teleport_pad_glow_index(i)) {r=r*k+(31-r*k)*w;g=g*k+(31-g*k)*w;b=b*k+(31-b*k)*w;}
        else {
            const float e=teleport_pad_beat_frame(p)*0.55f;
            r=r*k*(1-e)+6*e;g=g*k*(1-e)+22*e;b=b*k*(1-e)+31*e;
        }
    }
    auto q=[](float v){return (uint16_t)std::min(31,std::max(0,(int)(v+0.5f)));};
    return (uint16_t)(0x8000|q(r)|q(g)<<5|q(b)<<10);
}
// The metal frame: 24 quads on two gray 4-bit ramps, also the same in every
// level (A, 20 faces, listed first; B, 4 faces). The shader multiplies the
// texel by all the light (baked, lamps, dynamic), so the frame's palettes
// pulse it where its vertex color alone barely does. Ours: one pair per
// shimmer frame, the gray lifted and cooled toward the disc's blue by the
// beat, at x 336 on (A then B for frames 0..3).
constexpr uint16_t teleport_pad_frame_retail[2][16]={
    {0xce31,0xc5ef,0xc1cf,0xc1ce,0xb98d,0xb56b,0xb14a,0xa929,0xa508,0xa0e7,0x9cc6,0x98a6,0x98a5,0x9084,0x8c63,0x8842},
    {0x8821,0x8c42,0x9063,0x9484,0x9485,0x98a5,0x9ca6,0x9cc6,0xa0e7,0xa4e8,0xa508,0xa929,0xb12a,0xb16b,0xbd8d,0xc9ef}};
constexpr int teleport_pad_frame_clut_x=teleport_pad_clut_x+16*teleport_pad_palettes;
inline uint16_t teleport_pad_frame_entry(int f,int which,int i) {
    const uint16_t c=teleport_pad_frame_retail[which][i];
    const float e=teleport_pad_beat_frame(f);
    float r=(float)(c&31),g=(float)((c>>5)&31),b=(float)((c>>10)&31);
    r=r*(1+0.30f*e);g=g*(1+0.65f*e)+2*e;b=b*(1+1.0f*e)+4*e;
    auto q=[](float v){return (uint16_t)std::min(31,std::max(0,(int)(v+0.5f)));};
    return (uint16_t)(0x8000|q(r)|q(g)<<5|q(b)<<10);
}
inline void teleport_pad_paint_bank(uint16_t* bank) {
    for(int p=0;p<teleport_pad_palettes;++p) for(int i=0;i<16;++i)
        bank[(size_t)teleport_pad_clut_y*1024+teleport_pad_clut_x+16*p+i]=teleport_pad_entry(p,i);
    for(int f=0;f<teleport_pad_frames;++f) for(int w=0;w<2;++w) for(int i=0;i<16;++i)
        bank[(size_t)teleport_pad_clut_y*1024+teleport_pad_frame_clut_x+32*f+16*w+i]=teleport_pad_frame_entry(f,w,i);
}
inline uint16_t teleport_pad_bank_clut(int p) {return (uint16_t)((teleport_pad_clut_y<<6)|((teleport_pad_clut_x+16*p)>>4));}
inline uint16_t teleport_pad_frame_bank_clut(int f,int which) {return (uint16_t)((teleport_pad_clut_y<<6)|((teleport_pad_frame_clut_x+32*f+16*which)>>4));}
// Live settings (console "pad ...", session only): our disc palettes or the
// retail one, and a spin of the disc texture in degrees a second (the disc's
// UVs turned about its center each draw; 0 holds it still).
inline std::atomic<bool> teleport_pad_ours{true};
// The unlock flare: when a pad becomes usable (the last enemy, the portal
// opening, an in-level pad free again) it flares for teleport_pad_flare_ms
// before it shimmers. The game thread records the moment per pad (object
// address); the draws and the lights read it (any thread).
constexpr uint32_t teleport_pad_flare_ms=450;
constexpr unsigned teleport_pad_flare_slots=16;
inline std::atomic<uint32_t> teleport_pad_flare_obj[teleport_pad_flare_slots];
inline std::atomic<uint32_t> teleport_pad_flare_at[teleport_pad_flare_slots];
// 0..1: how far into its flare the pad is at ms (0 none, 1 the start).
inline float teleport_pad_flare(uint32_t o,uint32_t ms) {
    for(unsigned i=0;i<teleport_pad_flare_slots;++i) if(teleport_pad_flare_obj[i].load(std::memory_order_relaxed)==o) {
        const uint32_t d=ms-teleport_pad_flare_at[i].load(std::memory_order_relaxed);
        return d<teleport_pad_flare_ms ? 1.0f-(float)d/teleport_pad_flare_ms : 0.0f;
    }
    return 0.0f;
}
inline std::atomic<float> teleport_pad_spin{0.0f};
// The pad's look (chosen 2026-12-06: leak, with the wide halo). Console
// "pad style" (session only) keeps the studies for comparison (developer
// DNTTK_PAD_STYLE):
//   leak:  only the disc pulses; its light spills onto the frame and floor
//          as a ring of light lying on the pad (prop_lights.cpp: brightest
//          at the disc's edge, fading across the bevel; the frame's vertex
//          colors take a little of it, graded by nearness to the edge), with
//          a wide soft halo over the disc;
//   frame: the metal frame pulses through its own palettes;
//   halo:  only the disc pulses, with the wide halo;
//   disc:  only the disc pulses (the frame as the level lights it).
enum {teleport_pad_style_frame,teleport_pad_style_leak,teleport_pad_style_halo,teleport_pad_style_disc,teleport_pad_styles};
inline const char* const teleport_pad_style_name[teleport_pad_styles]={"frame","leak","halo","disc"};
inline std::atomic<int> teleport_pad_style{teleport_pad_style_leak};
// Duke 3D's pad rhythm (tile 626: 4 frames of 67 ms, the third the bright one).
// The beat, 0..1 (option B's curve: a rise, the flash, an ease-off). The disc's
// palette frame, the rim, the metal frame (its color at the draw) and the
// light and glow all follow it on the draw clock, so they move together.
inline float teleport_pad_beat_frame(int f) {
    static constexpr float beat[4]={0.0f,0.26f,1.0f,0.42f};
    return beat[f&3];
}
// Developer: "pad hold 0..3" holds one step for stills ("pad hold off").
inline std::atomic<int> teleport_pad_hold{-1};
// Developer: the draws' last choice (debug JSON).
inline std::atomic<uint32_t> teleport_pad_draws{0};inline std::atomic<int> teleport_pad_drawn_palette{-1};
inline int teleport_pad_frame(uint32_t ms) {
    const int h=teleport_pad_hold.load(std::memory_order_relaxed);
    return h>=0 ? h : (int)((ms/67u)%4u);
}
inline float teleport_pad_beat(uint32_t ms) {return teleport_pad_beat_frame(teleport_pad_frame(ms));}
// The light and glow strength: 0.62 to 1.
inline float teleport_pad_shimmer(uint32_t ms) {return 0.62f+0.38f*teleport_pad_beat(ms);}
// The metal frame's vertex color gain at the draw (with its palettes): 1
// between beats, up to 1 + teleport_pad_frame_gain on the flash and flare.
constexpr float teleport_pad_frame_gain=0.5f;
}
