#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace ttk {
// D45: MINER 69ER's drill approach ambience (documentation/666-d45-drill-pit.md).
// The user's mix from the D45 mixer page: five scenes along the route (the
// landmark in room 34, the mineshaft corridor, the ledge room, the pit, after
// the chute), each a set of game sounds looped or played now and then with a
// volume, pan, muffle (lowpass) and pitch, mixed on the host as the page's
// Web Audio graph does. The game side (drill_events.inc) decodes the sounds
// from the owned disc's banks once and sets each scene's weight from where
// Duke is; the mixer slews the weights (crossfades) and scales by the effects
// volume. Modernized gameplay only; silent in pause, restarted by a load.
// Emulation thread only.
enum DrillScene {drill_scene_landmark,drill_scene_corridor,drill_scene_ledge,drill_scene_pit,drill_scene_after,drill_scenes};
// The sound ids the mix uses, with the level whose bank holds each (the mixer
// page's clips).
struct DrillAmbienceSource {uint32_t id;int level;};
const std::vector<DrillAmbienceSource>& drill_ambience_sources();
// A sound's samples (mono, -1..1), its loop start (loops: the loop body is
// what a bed loops) and its rate step at 44.1 kHz.
void drill_ambience_sound(uint32_t id,std::vector<float> pcm,size_t loop_start,bool loops,double step);
bool drill_ambience_ready();
// PSX SPU ADPCM to mono samples, up to the end flag; loop_start where the
// loop-start flag is (loops: the end block repeats).
std::vector<float> drill_ambience_decode(const uint8_t* blocks,size_t size,size_t& loop_start,bool& loops);
void drill_ambience_target(const float (&weights)[drill_scenes]);
// The mix's current weight (0..1, the scenes summed): the game's own drill
// hum is ducked by it.
float drill_ambience_level();
void drill_ambience_mix(int16_t* stereo,int frames);
void drill_ambience_reset();
}
