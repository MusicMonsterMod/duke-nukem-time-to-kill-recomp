#pragma once
#include "psx_sdl.h"
// D24L: the notice that no graphics driver was found (driver_notice.cpp).
namespace ttk {
void driver_notice_frame();
void driver_notice_event(const SDL_Event& e);
}
