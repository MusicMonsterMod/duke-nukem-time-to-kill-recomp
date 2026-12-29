#pragma once
// D24W4: the window goes behind another one, or away, and comes back. What the
// game learned about the display, the system's timer and its own pictures
// before or meanwhile no longer holds; without this some of it took seconds to
// be learned again. Modernized only. All on the thread that pumps events.
#include <cstdint>
namespace ttk {
enum class WindowEvent {None, Front, NotFront, Hidden, Shown};
void window_event(WindowEvent e,double now_s);
void window_update(double now_s);        // each vertical blank
}
