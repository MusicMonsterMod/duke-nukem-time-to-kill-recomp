#pragma once
#include "psx_sdl.h"
#include <cstdint>
#include "cheat_codes.h"

namespace ttk {
enum Action {
#define TTK_ACTION(name, token, code, pad) name,
#include "input_bindings.def"
#undef TTK_ACTION
    action_count
};
enum class Context { Menu, Gameplay };
enum class Device { None, Keyboard, Mouse, Controller };
// D19F1: the device the player used last, for the menu prompts: a key, click,
// wheel or a real mouse move is the keyboard; a new pad button or a stick
// past half travel is that pad, by its type.
enum class PromptDevice { Keyboard, PlayStation, Xbox, Switch };
PromptDevice input_prompt_device();
// D19AG: the type of the pad used or connected last (PlayStation, Xbox or
// Switch; Xbox before any pad), for the gamepad's icon and glyphs.
PromptDevice input_pad_type();
// What a pad of that type prints for a pad code (below), e.g. LB, L1 or L.
const char* input_pad_name(int code, PromptDevice type);
// D19AG: the gamepad's bindings. Codes are the DNTTK_PAD_BINDINGS wire codes:
// 0 none, an SDL gamepad button + 1 (by position: 1 South, 2 East, 3 West,
// 4 North, 5 Back, 8 / 9 the stick clicks, 10 / 11 the shoulders, 12-15 the
// D-pad up, down, left, right), 16 / 17 the left / right trigger. Guide (6)
// and Start (7, it pauses) are never bound.
enum { pad_code_start=7, pad_code_lt=16, pad_code_rt=17, pad_code_count=18 };
int input_pad_binding(Action action);
int input_pad_default(Action action);
// The sticks own it (movement, turning and looking): shown, never bound.
bool input_pad_fixed(Action action);
bool input_pad_code_bindable(int code);
void input_set_pad_bindings(const int* codes);
// While on, the next new pad press goes to the menu only (pad_code_start for
// Start); input_no_key() when none.
void input_capture_pad(bool on);
int input_take_captured_pad();
struct InputFrame {
    uint64_t sequence = 0, epoch = 0;
    double total_x = 0, total_y = 0;
    bool active = false;
    uint64_t command_serial = 0;
    int commands[32]{};
    unsigned command_count = 0;
    double distance_total = 0;
    // D10: recenter presses this epoch; third-person view (D10I2):
    // 0 above (centered, crosshair over Duke), 2 classic (centered, original height),
    // -1 left shoulder, 1 right shoulder.
    uint64_t recenter_total = 0;
    // D10C: Look Up / Down presses this epoch, so a tap between camera updates counts.
    uint64_t look_press_total = 0;
    int shoulder = 0;
    // Persistent view intent, including inactive frames. Active gates actions,
    // never this preference (the eye applies only in supported camera states).
    bool first_person = false;
    bool held[action_count]{};
    float move_x = 0, move_y = 0, look_x = 0, look_y = 0;
    float push = 0;   // D08AJ3: how far the left stick is pushed, 0..1, whatever STICK RUN makes of it
    // D08Q6: the fixed Up / Down arrows (up - down); jetpack flight treats
    // them as forward / back like W / S. D10D: Left / Right are turn keys.
    float arrow_y = 0;
    Device device = Device::None;
};
// Ordered, bounded HUD key edges consumed on the game thread.
int input_take_hud_step();
// D36Q: while on, gameplay frames carry no movement, jump, crouch, jetpack,
// grab or use (looking, aiming, firing and weapon changes still act).
void input_plant_feet(bool on);
void input_init(SDL_Window* window);
// Called on the runtime event-pump thread, never from an SDL event watch.
void input_event(const SDL_Event& event);
void input_frame();
// Sample both assigned devices on the runtime input thread. Campaign input
// continues to consume assignment 1; these samples do not change guest routing.
void input_controller_sample(SDL_GameController* pad, SDL_GameController* second=nullptr);
unsigned input_controller_connections();
// D34C foundation: raw assigned devices, never merged with keyboard or the
// campaign action machine. Indices are host assignments, not guest seats.
struct ControllerSample {
    bool connected=false;
    uint32_t buttons=0;
    int16_t axes[6]{};
    uint64_t generation=0; // changes when the assigned physical device changes
};
// Raw observations (including unfocused buttons), not gameplay permission.
// Input-thread only; reference remains valid until the next sampling call.
const ControllerSample& input_controller_sample_at(unsigned host);

bool input_controller_owns_gameplay();
// Host preference, active only in the two-player frontend/match/results.
bool input_split_keyboard();
// Host frame counter advanced by input_frame() (main loop, once per presented
// frame). Identity verdicts are memoised per value of this.
uint64_t input_host_frame();
// D11E1 developer test (DNTTK_TEST_INPUT word nowater): while held, the camera
// update sees no water plane, as after a native per-room water query lapse.
bool input_test_no_water();
Cheat input_take_cheat(bool* from_console=nullptr); // D26N: true for a console cheat
int input_cheat_warp(); // D26D: the dnscotty number (episode * 100 + level) with Cheat::Scotty
void input_notice(const char* message,int ms=3000);
// D08A18: start the normal E interaction (stow, then the original action), as
// if E were pressed; from the emulation thread.
void input_request_interaction();
// D42: Open (USE binding) presses since the last call, from the emulation thread.
int input_take_open_presses();
// A guest update acknowledges accepted or rejected commands; bounded host expiry.
void input_ack_commands(uint64_t serial);
// A verified original normal-gameplay camera callback offers initial capture.
void input_offer_gameplay_capture();
bool input_wants_initial_capture();
// Menu has no gameplay actions. Fixed menu navigation is the pad path below.
const InputFrame& input_snapshot(Context context);
// D17B: look totals as of now for a late camera: the last frame's totals plus
// mouse motion pumped since and motion still queued in SDL (peeked, not
// consumed). False unless Modernized gameplay holds the captured mouse.
// at_ms >= 0: the look as it was at that time (performance clock, ms).
bool input_live_look(uint64_t& epoch, double& x, double& y, double at_ms=-1);
unsigned input_mouse_rate();   // D24W8: the most mouse reports a second so far (over a quarter of a second)
// The presenter clock input_live_look's at_ms uses (performance counter, ms).
double input_clock_ms();
bool input_modernized();
// D70: the level map (pc_input.cpp owns its keys, automap.cpp draws it):
// 0 off, 1 lines over the view, 2 the full map; zoom -1 out, 1 in, 0 none.
int input_automap_mode();
void input_automap_set_mode(int mode);
int input_automap_zoom();
bool automap_visible();
bool automap_input_tab();
bool automap_input_escape();
// D70: dnshowmap, the map shows every room (toggled; returns the new state).
bool input_automap_toggle_reveal();
bool input_automap_reveal();
// D70A: follow mode (EDuke32's Map_Follow_Mode, F while a map is up). The
// scroll mode is on while the map no longer follows Duke: his movement and
// turning input move and turn the map and he stands still. The serial
// changes each time it is turned on (automap.cpp then starts the map where
// Duke is). The scroll input is this frame's movement (-1..1, forward and
// right), the turn keys held (-1 left, 1 right), running, and the look
// motion taken since the last call (mouse and right stick counts).
bool automap_input_follow();
bool input_automap_scroll();
uint32_t input_automap_scroll_serial();
struct AutomapScrollInput {float forward=0,right=0;int turn=0;bool running=false;};
AutomapScrollInput input_automap_scroll_input();
double input_automap_take_turn_counts();
// D70E: mouse counts delivered but not yet taken (the motion the pump has
// not reached, peeked as input_live_look does), for drawing the free map's
// turn at the present; never consumed.
double input_automap_pending_turn_counts();
// The camera's look sensitivity (radians per mouse count; modern_controls.cpp).
double input_look_radians_per_count();
// Host preference; independent of capture, saves and guest control leases.
bool input_modern_controls();
// D19G: the KEY BINDINGS page. Codes are the DNTTK_INPUT_BINDINGS wire codes
// (SDL scancode, mouse button -n, 0 unbound).
int input_binding_code(Action action);
int input_default_code(Action action);
bool input_code_bindable(int code, Action action);
void input_set_binding_codes(const int* codes);
// While on, the next key or mouse button press goes to the menu only.
void input_capture_key(bool on);
int input_take_captured_key();   // input_no_key() when none
// D19Z: where the last captured mouse button was pressed (window fractions); false when unknown.
bool input_captured_key_at(float& x,float& y);
int input_no_key();
bool input_first_person();
int input_shoulder();
void input_set_view(bool first);
void input_set_shoulder(int side);
constexpr int camera_classic=2;
// The saved names: center (above), classic, left, right.
int input_shoulder_value(const char* name);
const char* input_shoulder_name(int side);
const char* input_binding_name(Action action);
// Crouch passes false to follow the speed binding/RUN MODE in Original water too.
bool input_running(bool allow_wade_override=true);
// Consume one bounded jump press after the controls hook verifies grounded ownership.
bool input_take_jump();
/* D08O3: one pending E redraw in water, taken by the weapon request path. */
bool input_take_swim_redraw();
bool input_jump_pending();
bool input_rejump_held();   // D08Z11
void input_keep_jump();     // D08AK3
void input_jump_late();     // D08AK3
double input_sample_age_ms();
// D08Q11: a jetpack start ends the C crouch stance; ground starts also ignore
// a crouch key held from before the start until it is released.
void input_jetpack_started(bool ground);
// Bounded E-owned stow, including its post-holster airborne blend.
bool input_auto_stow_pending();
// D08AK8: the stow under way is the automatic grab's own, not E's.
bool input_grab_stow();
// D66E: an E stow still owns the weapon's return; served hands it to the mantle queue.
bool input_restore_owned();
void input_restore_served();
// D08X: E asks for an airborne reach (held, pending or already reaching).
bool input_airborne_reach_held();
bool input_ledge_dropping();   // letting go of a hang on purpose
// D08T1: Grab / Manipulate is requesting or holding a pushable object, so any
// captured Cross is the grab's own, never E's interaction/mantle.
bool input_push_grab_owns_cross();
// D08Z13: E (held, pending, pulsed or a ladder leap) is asking for Cross, the
// only input that may start a walked mantle in Modernized.
bool input_interact_owns_cross();
uint16_t input_pad();
// D19: the menu screens (game_menu.cpp) register their key handler here.
struct MenuKeys;
void input_set_menu_handler(bool (*handler)(const MenuKeys&));
// D20: EDuke32's quick save / quick load (bindable, F6 / F9; console
// quicksave / quickload) and its save / load menu keys (F2 / F3). game_menu.cpp
// answers what it did: nothing (not in a one-player game), done, the pause to
// open SAVE / LOAD GAME on, or a load under way.
enum class Quick {Save, Load, SaveMenu, LoadMenu};
enum class QuickResult {Ignored, Done, Pause, Load};
void input_set_quick_handler(QuickResult (*handler)(Quick));
// The handler's answer, with the mouse and pause it asks for applied.
QuickResult input_quick(Quick quick);
// Diagnostics: the last value input_pad() returned (no side effects).
uint16_t input_last_pad();
// D19O: our menu's keys while the game reads no pad (a demo scene's blocking
// load behind the title menu).
void input_menu_poll();
// D18F: called for every key, button or click that skips a movie or a card,
// and with whether one is held each input frame (note 657).
void input_set_skip_handlers(void (*press)(),void (*held)(bool));
// D19Z3: the menu cursor's place (window fractions) and left button, when the
// game draws it (a pointer menu is up, uncaptured, the pointer armed); ours:
// one of our pages has the keys (not PRESS START or the intro).
bool input_menu_cursor(float& x,float& y,bool& held,bool& ours);
bool input_menu_pending_pointer(float& x,float& y); // D19Z8: queued motion the menu has not taken
void input_menu_cursor_counts(unsigned long long& live,unsigned long long& event,unsigned long long& moves); // D19Z7: dart draws from the live / event sample, draws at a new position
void input_release();
// D26J: the console opens over gameplay (no new input) or closes (resume).
void input_console(bool open);
// D26K: the console holds gameplay input (opened over captured Modernized play).
bool input_console_holding();
// D53B: the player's activity in captured Modernized play, for the idle owner.
// The serial advances on every input frame with activity (any held action but
// the Walk modifier, movement, arrows, queued commands, mouse or stick look of
// at least a few counts) and when capture resumes; idle_ms is the time since.
uint64_t input_activity_serial();
double input_idle_ms();
// Pause/death lists acknowledge the menu and release capture if held.
void input_release_for_menu();
void input_state_loaded();
void input_allow_capture(bool allow);
void input_pad_context(uint16_t pad);
// D19AO: a controller's left stick as a menu's d-pad (menu_stick.h): 0 none,
// 1 up, 2 down, 3 left, 4 right. Closed: no menu reads it. A reader that opens
// or changes gets nothing from a stick still pushed until it is let go.
enum class MenuStickUse {Closed, Menu, Capture, SavestatePanel};
int input_menu_stick(SDL_GameController* pad, MenuStickUse use);
// D17T (frontend_input.cpp): the player-1 pad word as the frontend should see
// it; a short Modernized press there is held until the 10 Hz tick can read it.
uint16_t frontend_pad_hold(uint16_t pad);
}
extern "C" const char* ttk_input_debug_json();
