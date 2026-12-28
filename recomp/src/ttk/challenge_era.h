#pragma once
// D18E: the challenge stages' era Duke (challenge_era.cpp). The costume's
// meshes are copies in mod memory whose faces sample the second texture bank.
#include <cstdint>
namespace ttk {
extern uint32_t costume_copy,costume_copy_end;
inline bool costume_owns(uint32_t address) {return costume_copy && address>=costume_copy && address<costume_copy_end;}
// Writes the costumes' texels and palettes into the second bank (x 0-191,
// y 256-511 and x 256-447, y 160-255); sky_borrow.cpp's ttk_foreign_vram.
void costume_paint_bank(uint16_t* bank);
// The era group whose costume Duke wears now (1, 6 or 10), or 0.
uint32_t costume_worn();
// D22K1: at a savestate load, before the guest runs on.
void costume_after_load();
}
