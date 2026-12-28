#pragma once
// D17BF6 enemy pool in mod memory. In Modernized extended the level load's
// enemy pool (actors, their pointer table and skeletons) lives in a block
// pinned at the top of Expansion 1 (0x9F000000 + offset) instead of the game
// heap, so enemy actors and their skeletons may be outside main RAM. Host code
// that range-checks a pointer which can be an enemy actor, its skeleton (+0x40)
// or anything inside them uses these helpers instead of < 0x80200000 alone.
// The bounds are set once at startup (enemy_reach.inc) and never change.
#include <cstdint>
#include <atomic>
#include <cstdlib>
#include "psx_replay_local.h"
#include <cstring>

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
// D17BF8 horde mode (developer, off by default: DNTTK_HORDE=1, or console
// "horde on" for the session). It turns on the far tier (D17BF8B), the
// 1,024-slot pool's growth after a level load and the stand-ins' horde limits
// (1,024 kept, 256 drawn a frame) and the horde wake rule; off, those keep
// their earlier behavior.
inline PSX_RL std::atomic<int> horde_mode_state{-1};   // -1 not read yet, 0 off, 1 on
PSX_RL_COPY_INLINE(horde_mode_state)
inline bool horde_mode() {
    int v=horde_mode_state.load(std::memory_order_relaxed);
    if(v<0) {const char* t=std::getenv("DNTTK_HORDE");v=t && !std::strcmp(t,"1");horde_mode_state.store(v,std::memory_order_relaxed);}
    return v!=0;
}
// D17BF8B: the D17BF stand-ins' block (sleeping_enemies.inc, 0 when none):
// drawn by the actor renderer but in no game list.
inline uint32_t stand_in_lo=0,stand_in_hi=0;
inline bool stand_in_has(uint32_t a) {return stand_in_lo && a>=stand_in_lo && a<stand_in_hi;}
// D17BF8D1: the spawner rows (*0x800de720, 0x30 bytes each) and their count:
// the level's own rows in the heap, or with the second cast list the array in
// the horde block, up to spawner_rows_max rows.
inline constexpr uint32_t spawner_rows_max=4096;
inline bool spawner_rows_ok(uint32_t table,uint32_t count) {
    return count && count<=spawner_rows_max && !(table&3) && guest_data_ok(table,count*0x30u);
}
}
