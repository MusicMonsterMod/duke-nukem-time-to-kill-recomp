// D17U2: the loading screen's radiation logo as our own mesh, drawn by the
// OpenGL presenter at every present (see loading_logo.cpp).
#pragma once
namespace ttk {
void loading_logo_activate();     // once at startup (frame_replay's registration)
void loading_logo_image_drawn();  // a live loading image's logo draw (one of its three callers)
void loading_logo_flip();         // a live flip (0x8001fcbc)
bool loading_logo_host();         // the presenter draws the logo now (the game's is left out)
const char* loading_logo_json();  // debug render_replay -> plugin.logo
}
// frame_replay.cpp: whether a present's replay slot (as the present tint's)
// shows a loading image; slot <= 0 answers false.
bool replay_slot_loading(int slot);
