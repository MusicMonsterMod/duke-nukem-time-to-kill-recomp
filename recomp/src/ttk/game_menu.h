#pragma once
#include <cstdint>

struct CPUState;

namespace ttk {
// D19: Modernized title OPTIONS, extended with PC CONTROLS, DISPLAY and
// MODERNIZED screens. Contract: documentation/145-d19-game-menu.md.
struct MenuKeys {bool up=false,down=false,left=false,right=false,confirm=false,back=false,square=false;int wheel=0;
    // D19H: key-down events since the last read, so a tap shorter than the
    // gap between two pad reads still counts (the death screen reads seldom).
    int up_taps=0,down_taps=0,left_taps=0,right_taps=0,confirm_taps=0,back_taps=0,square_taps=0;
    int delete_taps=0; // D19S: Delete (LOAD GAME and SAVE GAME delete a save)
    // D19AI: SOUND TEST's keys: Space plays, S (or the pad's Circle) sorts,
    // Page Up / Page Down / Home / End move through the list.
    int space_taps=0,sort_taps=0,page_up_taps=0,page_down_taps=0,home_taps=0,end_taps=0;
    // D19AI1: SOUND TEST's sections: Tab / the pad's R1 the next, Shift+Tab /
    // L1 the one before.
    int section_next_taps=0,section_prev_taps=0;
    // D19AJ: the system's key repeats of a held arrow key since the last
    // read (each one more step, as in EDuke32).
    int up_reps=0,down_reps=0,left_reps=0,right_reps=0;
    // D19Z: the uncaptured mouse pointer, as fractions of the window (0..1).
    // moved: it moved since the last read; presses / releases: left-button
    // edges since then (press_x / press_y: where the first press was).
    struct Pointer {bool valid=false,moved=false,held=false;float x=0,y=0,press_x=0,press_y=0;int presses=0,releases=0;} pointer;};
// From input_pad(): true while one of our screens owns the keys (the pad
// then reads as nothing pressed). wheel: notches (+ up) taken by the menu.
bool game_menu_input(const MenuKeys& keys);
// D34B: independent digital controller menu input, active-low PS1 bits.
// D19AO: game is the word the game itself reads (its stick still raw), plain
// that word without the left stick.
bool game_menu_controller(unsigned seat, uint16_t buttons, uint16_t game, uint16_t plain);
// D19AO: what reads the left stick now (KEY BINDINGS waiting for a button: nothing).
enum class MenuStickUse;
MenuStickUse game_menu_stick();
// D19Z9: a seat's pad word with the buttons still held from our page's
// handback reading released (after game_menu_controller in the same poll).
uint16_t game_menu_pad_handback(unsigned seat, uint16_t pad);
// From the frontend's composition (0x80026164) and logo (0x80025554) entry
// hooks on live frames, before the D17 capture: draw at most once per image.
void game_menu_frame(CPUState* cpu);
// D20: quick save, quick load and the F2 / F3 menus (pc_input.h's Quick).
enum class Quick;
enum class QuickResult;
QuickResult game_menu_quick(Quick q);
// D20L: each game frame of a level exit's countdown (teleport.inc): true while
// it is held for the level end over a vista (left_ms: the countdown's rest).
bool vista_hold(int32_t left_ms);
// D20L4: a stage's REPLAY LEVEL / GIVE UP list is up over the running level
// (no gameplay capture meanwhile).
bool death_list_live();
// D08G10: LEVEL SELECT on the title, pause and death lists. On for this run of
// the program only: host state, in no save, setting or savestate. The toggle
// (dnlevels, the pad code) returns the new state.
bool level_select_toggle();
}
