#pragma once
// D18F: the recomp's own movies and cards (note 657). Modernized: the game's
// movie player, its startup card and the game over cards are decoded,
// timed, mixed and drawn by the host (movie_player.cpp); the game only waits
// for the fields to pass. DNTTK_MOVIES=original keeps the game's own player.
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ttk::media {
// Registers the native entries (frame_replay activate(), Modernized only).
void movie_player_activate();
// pc_input: a skip key, button or click went down (any thread).
void movie_skip_press();
// pc_input: whether a skip key, button or click is held (input frame).
void movie_skip_held(bool held);
// The movie or card on screen now (empty: none), for the input layer and
// the lab.
bool movie_active();
// A game over card of ours is up (game_menu draws its prompt on the menu
// layer, over the card).
bool movie_card_up();
// night_vision_audio ttk_audio_mix: the movie's sound over the mix.
void movie_audio_mix(int16_t* stereo,int frames);
void movie_audio_reset();
// D18F: the console's movies / movie NAME [16:9|4:3] (a preview over
// everything at the title or a paused game), its tick (each composition)
// and whether one is up (the menu holds its keys).
bool movie_console_command(const char* line,void (*say)(const char*),bool& close);
void movie_preview_tick();
bool movie_preview_on();
// D76: STREAMER MODE (SOUND, Modernized): INTRO plays our own song in place of
// the licensed one and ends in the black before the song's card, wherever the
// game or the console plays it. The song is one file, streamer/intro-song.mp2,
// with its credit in streamer/intro-song.txt; without it the INTRO is silent.
bool streamer_mode();
constexpr int intro_clip=2;
// The song's credit: up to two lines, empty while there is no song to play.
std::vector<std::string> streamer_credit();
// The song by itself, for SOUND TEST, read from the file as it plays: 44.1 kHz
// stereo. Null while there is none; read gives fewer frames only at its end.
struct SongFile;
std::shared_ptr<SongFile> song_open();
int song_read(SongFile& song,int16_t* stereo,int frames);
double song_seconds();
// The lab's state line (debug command ttk_media).
std::string movie_json();
}  // namespace ttk::media
