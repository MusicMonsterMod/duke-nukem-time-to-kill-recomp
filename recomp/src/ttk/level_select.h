#pragma once

namespace ttk {
// D26A debug level select for the backtick console (runtime event-pump thread,
// between guest frames). Handles "levels" and "level N"; returns false for any
// other line. close is set when the console should close so play resumes.
bool level_console_command(const char* line, void (*say)(const char*), bool& close);
// D26M: true when the console chain may run its next command: in one-player
// play, no level travel or goto placement pending, not paused or ending.
bool console_chain_ready();
// D26E: "items" and "spawn <item>" (modern_controls.cpp, spawn.inc). Queues the
// request; the emulation thread creates the object. Returns false otherwise.
bool spawn_console_command(const char* line, void (*say)(const char*), bool& close);
bool cheat_console_command(const char* line, void (*say)(const char*), bool& close); // D26N, pc_input.cpp
bool earthquake_console_command(const char* line, void (*say)(const char*), bool& close);
bool rumble_console_command(const char* line, void (*say)(const char*), bool& close);   // D09C
bool lights_console_command(const char* line, void (*say)(const char*), bool& close);
// D70 (developer): "automap ..." (automap.cpp), the level map's state and switches.
bool automap_console_command(const char* line, void (*say)(const char*), bool& close);
bool blast_audio_console_command(const char* line, void (*say)(const char*), bool& close); // D41U
bool option_console_command(const char* line, void (*say)(const char*), bool& close); // D53E (developer)
bool lamp_console_command(const char* line, void (*say)(const char*), bool& close); // D41D
// D08A10: "sfx <id>" plays a game sound at Duke (debug audition).
bool beat_console_command(const char* line, void (*say)(const char*), bool& close);
// D08K2 (debug): "crouchwalk <fwd> [side] [hull]", "crouchgo <dx> <dz> [hull]" (world units),
// "crouchwalk off" and "crouchscan [radius] [grid]".
bool crouch_console_command(const char* line, void (*say)(const char*), bool& close);
// D14A: "fov [60..120|default]", session-only first-person projection.
bool fov_console_command(const char* line, void (*say)(const char*), bool& close);
bool pad_console_command(const char* line, void (*say)(const char*), bool& close); // D36P: teleporter pads
// D53G (developer): "fpidle <gesture> [seconds]" holds or plays a first-person idle gesture.
bool fp_idle_console_command(const char* line, void (*say)(const char*), bool& close);
bool fp_grip_console_command(const char* line, void (*say)(const char*), bool& close);
bool armed_hang_console_command(const char* line, void (*say)(const char*), bool& close);
// D17AR2 (developer): "hostvis [on|off|default]" (modern_controls.cpp,
// host_visibility.inc), the host world visibility switch for the session.
bool hostvis_console_command(const char* line, void (*say)(const char*), bool& close);
// D17AV (developer): "smoothquads [on|off|default]" (near_clip.cpp), smooth
// quad shading in live frames for the session.
bool smoothquads_console_command(const char* line, void (*say)(const char*), bool& close);
// D17AR3 (developer): "redrawonly [on|off|default]" (frame_replay.cpp),
// redraw-only live frames for the session.
bool redraw_only_console_command(const char* line, void (*say)(const char*), bool& close);
// D23AG1 (developer): "presentgrid [on|off] [RATE]" (frame_replay.cpp).
bool present_grid_console_command(const char* line, void (*say)(const char*), bool& close);
// D40: "renderer [polymorph|classic]" (frame_replay.cpp), the world renderer
// in game for the session, as EDuke32's setrendermode.
bool renderer_console_command(const char* line, void (*say)(const char*), bool& close);
bool world_renderer_request(bool classic);
// D39C: "palfrom <intensity> [r] [g] [b]" and its alias "flash" (screen_flash.cpp).
bool flash_console_command(const char* line, void (*say)(const char*), bool& close);
// D10G1: "pointblank [lift [max]|default]" (weapon_aim.cpp), session-only lift of
// close third-person rounds toward the crosshair point.
bool point_blank_console_command(const char* line, void (*say)(const char*), bool& close);
// D10G3: "shotview [on|off|default]" (weapon_aim.cpp), session-only A/B of
// aiming shots from the view on screen versus the previous update's camera.
bool shot_view_console_command(const char* line, void (*say)(const char*), bool& close);
bool beam_follow_console_command(const char* line, void (*say)(const char*), bool& close);
// D49F: "boltlaunch [on|off|default]" (weapon_aim.cpp), session-only A/B of the
// first-person Laser Gatling bolts' launch from the drawn barrel.
bool bolt_launch_console_command(const char* line, void (*say)(const char*), bool& close);
// D49E: "boltbarrel [on|off|default]" (frame_replay.cpp), session-only A/B of the
// Laser Gatling's bolts drawn from the drawn barrel.
bool bolt_barrel_console_command(const char* line, void (*say)(const char*), bool& close);
// D49C: "beamanim [on|off|default]" (weapon_aim.cpp), session-only A/B of the
// energy beam's look advanced at the display rate versus once per game frame.
bool beam_anim_console_command(const char* line, void (*say)(const char*), bool& close);
// D10G4: "shootseen [on|off|default]" (weapon_aim.cpp), session-only A/B of
// testing the crosshair against enemies where they are drawn or where they are now.
bool shoot_seen_console_command(const char* line, void (*say)(const char*), bool& close);
// D10H3: "autoaim [cone|default]" (weapon_aim.cpp), the AUTO AIM EDUKE32 cone in
// 2048ths of a turn either side of the view, session only.
bool auto_aim_console_command(const char* line, void (*say)(const char*), bool& close);
// D10H2: "testmove <actor> <u/s> [span]|off" (weapon_aim.cpp), lab fixture that
// slides an actor across the view on the game thread, session only.
bool test_move_console_command(const char* line, void (*say)(const char*), bool& close);
// D10H2: "roundfollow [on|off|default]" (weapon_aim.cpp), session-only A/B of a
// round aimed at an enemy meeting it after the enemy's own update.
bool round_follow_console_command(const char* line, void (*say)(const char*), bool& close);
// D61: start travel to level n as "level N" does (event-pump thread); nullptr
// when started, else the refusal. any_index admits the skipped indices 0-31.
// D26D: dead_ok, dnscotty on the death scene (Duke 3D warps a dead player too).
const char* level_travel(long n, bool any_index, bool dead_ok=false);
// D08G10: the travel from our LEVEL SELECT page as it closes in play (the menu
// is still up, so none of the console's refusals): the caller has checked
// level_select_rows. False when the code or the level is not recognized.
bool level_travel_menu(long n);
// D08G10: LEVEL SELECT's rows: each episode's heading (-1, -2, ...), its levels
// in play order, then its challenge stages. Returns the count, 0 when the
// game's level order was not recognized. The hidden levels are not in it.
int level_select_rows(int* rows,int cap);
// D61: the level index in play, or -1 outside gameplay.
long level_current();
// D24B: the game's own name for level n (from guest RAM, "" when unavailable).
bool level_title(unsigned n, char* out, unsigned cap);
// D26D: level codes from the game's own progression (next-level routine
// 80027FC0, documentation/628-d26d-level-numbering.md). The label players and
// reports use for index n: the episode code in play order ("E1L4" is GOLD AND
// GUNS, index 3), "E1C1".."E3C2" for the challenge stages and "#N" for every
// other index (the hidden maps). Always writes something.
void level_label(unsigned n, char* out, unsigned cap);
// D26D: a typed episode code ("e1l4", "e1c1") as an index 0-31, or -1.
long level_parse(const char* word);
// D26D: "goto list", the levels by internal index in their era rows.
void level_index_list(void (*say)(const char*));
}
