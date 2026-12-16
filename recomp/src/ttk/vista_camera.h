// D20L: the vista camera. A fixed view of the level drawn by the redraws
// (frame_replay.cpp) in place of Duke's camera, as Quake's intermission
// cameras: the level keeps running, Duke is left out of the picture and the
// view breathes with Quake's idle sway. Only the redraw jobs' own copies of the
// machine see it; the game's camera, Duke and gameplay are untouched.
// The developer console's `vista` command (goto.inc) frames shots with it; the
// level-end screen (D20L, game_menu.cpp) sets it from the level's spots.
#pragma once
#include <cstdint>
#include <vector>

namespace ttk {

struct VistaPose {
    bool on=false;
    double eye[3]{};          // world position of the eye (y down)
    double yaw=0, pitch=0;    // compass degrees as goto (x = sin, z = cos); pitch > 0 looks down
    int room=-1;              // the room the eye is in (portal visibility starts there)
    bool sway=true;           // Quake's idle sway (V_AddIdle with v_idlescale 1)
};

void vista_set(const VistaPose& v);
VistaPose vista_get();
bool vista_active();
// Redraw jobs that drew through the vista (frame_replay.cpp).
uint64_t vista_jobs();
// D20L: one of a level's level-end spots (assets/atlas/vistas.txt) at random;
// false when the level has none (goto.inc).
bool vista_spot_pick(int level, VistaPose& out);
// D19AM: all of a level's title shots (assets/atlas/title_vistas.txt) in the
// file's order (empty: none).
std::vector<VistaPose> title_spot_list(int level);
// D20L vista mode: the console's vista in play (not the level end): a clean
// picture to watch or record (game_menu.cpp: HUD, overlays, flashes and the
// game's sounds gone, Duke unseen).
bool vista_mode_quiet();
// D20L1: nothing of the game's own drawn over the picture (vista mode or the
// level-end page): the challenge timer and the stage messages. The live
// frame's value travels to the redraw workers in RenderState (a worker's own
// copy of the host state is from its fork).
bool vista_picture_quiet();
// D19AM: a title vista scene is up (game_menu.cpp title_vista.inc): the
// vista camera behind PRESS START and the title menu in place of the demo.
bool title_vista_live();
// D19AM: the title vistas own the title (Modernized, not turned off).
bool title_vista_owned();
void vista_picture_quiet_replay(bool quiet);

}  // namespace ttk
