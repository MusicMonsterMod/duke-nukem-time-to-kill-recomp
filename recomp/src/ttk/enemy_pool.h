#pragma once
// D17BF6 enemy pool in mod memory. In Modernized extended the level load's
// enemy pool (actors, their pointer table and skeletons) lives in a block
// pinned at the top of Expansion 1 (0x9F000000 + offset) instead of the game
// heap, so enemy actors and their skeletons may be outside main RAM. Host code
// that range-checks a pointer which can be an enemy actor, its skeleton (+0x40)
// or anything inside them uses these helpers instead of < 0x80200000 alone.
// The bounds are set once at startup (enemy_reach.inc) and never change.
#include <cstdint>

namespace ttk {
inline uint32_t enemy_pool_lo=0,enemy_pool_hi=0;   // [lo, hi) guest addresses, 0 when none
// n bytes from a lie inside the pool block.
inline bool enemy_pool_has(uint32_t a,uint32_t n=4) {
    return enemy_pool_lo && a>=enemy_pool_lo && a<enemy_pool_hi && n<=enemy_pool_hi-a;
}
// Main RAM above the kernel area (0x80010000, n bytes) or the pool.
inline bool guest_data_ok(uint32_t a,uint32_t n=4) {
    return (a>=0x80010000u && a<=0x80200000u-n) || enemy_pool_has(a,n);
}
// An actor pointer: word aligned, its first 0x400 bytes readable in main RAM
// (the title's usual a<=0x801ffc00 test) or inside the pool.
inline bool guest_actor_ok(uint32_t a) {
    return !(a&3) && ((a>=0x80010000u && a<=0x801ffc00u) || enemy_pool_has(a,0x2cc));
}
}
