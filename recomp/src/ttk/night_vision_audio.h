#pragma once
#include <cstdint>
namespace ttk {
// Emulation-thread only. Called after a successful Modern on/off transition.
void night_vision_sound();
void bio_mask_sound();
}
// Host-only PCM, mixed before runtime fade/master volume, never into SPU state.
extern "C" void ttk_audio_mix(int16_t* stereo, int frames);
extern "C" void ttk_audio_reset();
// D19AJ: one more host mixer (the menu move sound, menu_click.cpp), mixed and
// reset with these. Registered once at startup.
void ttk_audio_set_extra_mix(void (*mix)(int16_t* stereo, int frames), void (*reset)());
namespace ttk {
// D19AI1: the recomp's own cues, for SOUND TEST (mono 44.1 kHz).
enum class OwnCue {NightVision, BioMask, Piano, Bell};
const int16_t* own_cue(OwnCue cue, unsigned& frames);
}
