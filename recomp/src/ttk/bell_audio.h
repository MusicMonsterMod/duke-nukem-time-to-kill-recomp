#pragma once
#include <cstdint>
// D74: the belfry bells' host voices (emulation thread only). belfry_bells.cpp
// finds the bells and their strikes; this file owns the ring state, the toll
// and ping voices and their mix. Modernized only. Note 667.
namespace ttk {
constexpr int bell_max=8;
enum BellPing {bell_ping_light=0,bell_ping_heavy=1,bell_ping_none=2};
// The listener: Duke's position and the view's right axis (x, z).
void bell_listener(double x,double y,double z,double right_x,double right_z);
// A strike on bell id (0..bell_max-1) at world point p: strength 0..1, the
// ping it makes, and the bell's pitch in semitones from the toll's own F.
void bell_strike(int id,const double p[3],double strength,BellPing ping,double semitones);
// The bell's ring energy now (0 silent), for its swing.
double bell_energy(int id);
// Every voice fades out over 150 ms (a new level, the bells rescanned).
void bell_audio_forget();
void bell_audio_mix(int16_t* stereo,int frames);
void bell_audio_reset();
// Counts for tests and the debug report.
void bell_voices(int& tolls,int& pings);
const char* bell_audio_json();
const int16_t* bell_pcm_data(unsigned& frames);
}
