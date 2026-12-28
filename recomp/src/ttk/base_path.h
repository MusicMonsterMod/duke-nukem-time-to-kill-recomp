// D24K: where the title's packs, light files and caches live: the player's own
// folder when the launcher names one (psx_home.h), otherwise beside the
// executable. A stand-in for SDL_GetBasePath() with its ownership rules.
#pragma once
#include <string>
#include "psx_home.h"
#include "psx_sdl.h"   // the old SDL names the title code uses
#if defined(PSX_SDL3)
inline const char* ttk_base_path() {
    static const std::string home=[]{const char* h=psx_home_dir();return h ? std::string(h)+"/" : std::string();}();
    return home.empty() ? SDL_GetBasePath() : home.c_str();
}
#else
inline char* ttk_base_path() {
    const char* h=psx_home_dir();
    return h ? SDL_strdup((std::string(h)+"/").c_str()) : SDL_GetBasePath();
}
#endif
