// D24J: the few palettes our own looks are made from, read from the player's
// disc: build_ttk_palettes.py writes them to ttk-palettes.pack and
// disc_palettes.cpp loads that once, before the first composition and the
// first upload of the second texture bank. Without the pack
// disc_palettes_ready() stays false and every user keeps the original look.
// The state lives here because near_clip.cpp is also linked into native tests.
#pragma once
#include <atomic>
#include <cstdint>

namespace ttk {
struct DiscPalettes {
    uint16_t pad_disc[16]={};       // the teleporter pad's glowing disc (type 179)
    uint16_t pad_frame[2][16]={};   // its metal frame: A (20 faces), B (4)
    uint16_t ridge[16]={};          // FAMILY JEWELS' mountain ring
};
// Written once, before disc_palettes_loaded is set; read-only afterward.
inline DiscPalettes disc_palettes;
inline std::atomic<bool> disc_palettes_loaded{false};
inline bool disc_palettes_ready() {return disc_palettes_loaded.load(std::memory_order_acquire);}
bool disc_palettes_load();   // any thread; true when the palettes are there
}
