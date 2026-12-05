#pragma once
#include <cstdint>
// D19AJ: the menu move sound (sound 1) as host voices, so every step sounds at
// the moment it is taken and fast steps stack, as EDuke32's KICK_HIT does
// (S_PlaySound: up to 8 instances of one sound, the one furthest along is
// stolen). The guest can only start a sound in its menu tick (10 a second on
// the title), so arrows faster than that were heard in clumps or coalesced.
// The voice is the original's own: its sample is decoded from SPU RAM where
// the game keeps it, with the start address, pitch and envelope the game's
// own call programs (learned once from a silent call, game_menu.cpp), the
// volume by the game's formula from the descriptor and the SOUND effects
// slider, and the framework SPU's ADPCM, Gaussian, ADSR and volume math.
// Emulation thread only (the menu's input read and the SPU render).
namespace ttk {
struct MenuClickVoice {
    uint32_t addr=0;            // sample start, SPU RAM bytes
    uint16_t adsr_lo=0, adsr_hi=0;
    uint16_t pitch_min=0, pitch_max=0; // the game's call jitters the pitch
    uint8_t signature[32]={};   // the sample's first blocks when learned
};
// A voice the game's call programmed (the silent learning calls).
void menu_click_learned(const MenuClickVoice& v);
bool menu_click_known();
void menu_click_forget();
// Starts one voice now at the game's volume for that sound; false when the
// learned sample is gone from SPU RAM (the caller then uses the guest call).
bool menu_click_play(uint16_t volume);
// Diagnostics: voices started, voices stolen, learns, signature misses.
void menu_click_stats(uint64_t out[4]);
}
