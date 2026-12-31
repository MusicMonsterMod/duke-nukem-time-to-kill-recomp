#pragma once
// D19AI1: SOUND TEST's host voice for what the game's sound call cannot play
// from a menu: the music tracks, Duke's lines and the movies' sound (XA from
// the owned disc through the runtime's own XA decoder), the sounds of the
// other levels' banks (their SPU ADPCM decoded on the host with the framework
// SPU's math) and the recomp's own cues. One sound at a time, on its own SDL
// audio stream (SDL mixes it with the game's in real time), decoded up to 8 s
// ahead, so nothing the paused or title game does (a load, a turbo, an audio
// resync) reaches it. Emulation thread only (the menu tick decodes). Contract: documentation/658-d19ai1-sound-test-sources.md.
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ttk::sound_test {
// The level each XA source plays at, as the game sets it: the MUSIC and
// SPEECH sliders (0x800c39e4, 0x800c39e8) or the movie player's fixed CD
// input volume (0x2ccc, 0x8006ade8), times MASTER VOLUME; read live.
enum class Bus {Music, Speech, Movie};
// Sectors [first, end) of XA file / channel; loop: back to first at end.
bool play_xa(int first, int end, int file, int channel, bool loop, Bus bus);
// A mono 44.1 kHz cue at the SOUND EFFECTS slider (as the cue plays in game).
bool play_pcm(const int16_t* mono, unsigned frames);
// Streamer mode's song (D76), at the movies' level, as the INTRO plays it.
bool play_song();
// An SPU ADPCM sample (whole 16-byte blocks) at an SPU pitch (0x1000 plays
// 44100 Hz; D19AI2: the game's pitch is linear, test_spu_pitch) and its entry's
// volume (of 16383), with the game's flat envelope, at SOUND EFFECTS
// (sound_volume's formula: entry volume times the slider).
bool play_adpcm(std::vector<uint8_t> blocks, int pitch, int volume);
void stop();
// Each menu tick: decode ahead and follow the sliders.
void pump();
// Leaving the page: stop and close the stream.
void close();
// The disc's sound banks (each level folder's SND.DAT: the sound table, then
// a VAB), read once: for every level 0-31 each enabled entry whose sample and
// note are the first of their kind on the disc (levels in order), so a sound
// shared by several levels or ids is listed once (D19AI2: by sample and note,
// as a sample played at another note sounds different; levels: every level
// whose bank has it, bit n level n).
struct BankSound {
    int level=0;uint32_t id=0;int note=64,volume=0,range=0;bool positional=false,loop=false;
    uint32_t levels=0;
    std::vector<uint8_t> blocks;uint64_t hash=0;
};
const std::vector<BankSound>& disc_bank_sounds();
// FNV-1a over a sample's bytes (the loaded bank's, read from SPU RAM, compare).
uint64_t sample_hash(const uint8_t* data, size_t size);
bool active();
// D19AI2 diagnostics: the SPU pitch of the last sample started, while the
// voice is still heard (0: none).
int voice_pitch();
// Diagnostics: frames decoded, sounds started, XA sectors decoded, frames
// queued on the stream.
void stats(uint64_t out[4]);
}  // namespace ttk::sound_test
