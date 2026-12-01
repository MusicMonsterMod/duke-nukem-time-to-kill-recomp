#pragma once
// D19B: menu input-to-screen timing (diagnostics). See menu_latency.cpp.
#include <cstdint>

enum {menu_change_tap=0, menu_change_repeat=1, menu_change_wheel=2, menu_change_pad=3};

extern "C" {
double ttk_menu_now_ms(void);
// A menu key-down, wheel notch or pad press (ms on ttk_menu_now_ms's clock, 0 = now).
void ttk_menu_press(double ms);
// The menu acted on input: one visible change (scheduled_ms: a repeat step's due time).
void ttk_menu_change(int kind, double scheduled_ms);
// Presses the menu dropped (no page owned them).
void ttk_menu_forget_press(void);
// A page was drawn with the current revision.
void ttk_menu_drawn(void);
uint32_t ttk_menu_drawn_rev(void);
// A present at ms showed an image drawn with shown_rev.
void ttk_menu_shown(uint32_t shown_rev, double ms);
// A present of the guest's own image (no replay redraw) at display flip count flips.
void ttk_menu_present(uint64_t flips, double ms);
const char* ttk_menu_latency_json(void);
}
