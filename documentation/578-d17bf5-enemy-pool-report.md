# D17BF5 - enemy pool outside the game heap: research report

Status: Done (report accepted and closed out 2026-11-29: "lock it in and close it out"). The options
in section 7 are filed as D17BF6 (A), D17BF7 (B) and D17BF8 (C). No game code, framework or player setting changed. Lab scripts:
`recomp/analysis/d17bf5/` (local): `cost.py`, `heap.py`, `probe.py`.

User, 2026-11-27: "Doom, where these slaughter maps with hundreds if not
thousands of enemies play out so smoothly, and makes our game feel so
restrictive ... it's foundational for the kind of flexibility i want to see".

## 1. Summary

- **Memory is not the limit.** The pool can be served from mod memory with
  entry hooks only. No game code (EXE or any of the 50 overlay files on the disc)
  packs enemy actor pointers into 24 bits or tests them against main RAM.
  The D17BF sleeping copies are already actors in Expansion 1 that the
  game's own renderer draws. Expansion 1 has no emulated wait, so moving the
  pool there costs no emulated CPU.
- **The CPU is the limit.** At the player's settings (CPU SPEED 150%, 180 Hz),
  the game drops from 30 updates a second with no enemies to 19.8 with 4
  fighting near Duke, 13.8 with 9 and 7.5 with 15. By 12-13 fighting enemies
  the emulation thread is at a full core and a faster emulated CPU stops
  helping. About three quarters of the cost is the enemies' AI and combat,
  the rest is drawing them.
- A bigger pool therefore buys large standing or sleeping crowds, not
  hundreds of enemies fighting at once. That needs a cheaper execution path
  for most of a horde (section 7, options B and C).

## 2. The pool and everything sized by it

Level load `0x800242b0`, from its bump heap `0x8002b8bc` (current
`0x800d2698`, end `0x800d269c`; a request rounds up to 4 bytes, returns the
current pointer, 0 when the heap is full, and a zero-byte request returns
the current pointer without bumping it):

| Call (ra) | Size | Stored at |
| --- | --- | --- |
| `0x80024708` | `count * 0x2cc` actors, then cleared by `0x800bb61c` (ra `0x80024758`) | `0x800ddb04` |
| `0x80024774` | `count * 4` skeleton pointer table | `0x800ddb08` |
| `0x800247c0` (loop) | `0x544` per slot, one skeleton each | table entries |

`count` is the halfword `0x800c56b4[level]` (D17BF3 grows it by 8). After
the pool, `0x8002b834` (ra `0x8002480c`) continues the load.

Readers of the pool pointers: only the load and the creation's slot search
`0x80096614` (a linear scan of `count` actors for a clear bit 0 of `+0`, then
the skeleton from the table into actor `+0x40`, or 0 when the type table
`*0x800d2660` flag bit 1 says none). Everything else reaches an enemy through
its actor pointer (spawner row `+4`, room lists, the global actor list), as
full 32-bit words.

Other limits that come with more enemies:

- **Spawner rows.** `*0x800de720`, `(rows + 6) * 0x30` bytes from the same
  heap (`0x80024378`; the level file's rows plus 6 spare), count
  `0x800c56a0`; about 25 code sites read it. A level can never have more
  enemies than rows (level 9: 39 rows, 25 hostile). A slaughter map needs
  more rows, so a new source of placements as well as more slots.
- **Combat count.** D17BF3 keeps at most the level's own count of unhurt
  enemies active inside the original radius (`reach_engaged`). That is a
  deliberate limit and the natural place for a CPU budget.
- **Drawing.** Actor meshes go through the near clip's packet arena (862 KB a
  frame, D17AX). Sleeping copies are capped at 16 drawn a frame.
- **Host checks.** About 280 checks in the title code assume a guest pointer
  is below `0x80200000` (`actor>0x801ffc00u` and similar). The enemy-related
  ones (`enemy_reach.inc`, `far_hits.inc`, `sleeping_enemies.inc`,
  `weapon_aim.cpp`, `kick.inc`, `spawn.inc`, `host_visibility.inc`,
  `near_clip.cpp`, `model_depth.inc`, `security_monitor.cpp`, the lights)
  would move to one helper that also admits the pool.

## 3. Serving the pool from mod memory

**Where.** Expansion 1 (`0x9F000000`, `psx_mod_alloc_guest_memory`):

- Generated loads and stores reach it (the title already passes matrices,
  vectors and whole stand-in actors there).
- Emulated timing: main RAM reads cost 3 wait cycles, Expansion 1 none
  (`psx_mmio_read_wait`), so the guest gets slightly faster, never slower.
  Host cost: those loads leave the inline main-RAM fast path for
  `psx_cyc_load_word_slow`; a framework fast path for the allocated range
  would remove that if it measures.
- Savestates carry it (`BS_SEC_MODMEM`, records restored when this process
  allocated in the same order), so the pool must be allocated once at
  startup at its largest size, not per level (the allocator never frees).
- It is 1 MiB (`MOD_MEMORY_SIZE`); current use is not reported by any debug
  command. 64 slots take 132 KB, 256 take 529 KB. A larger pool means growing
  `MOD_MEMORY_SIZE` (framework; savestates store only used bytes, but each
  render replay image reserves the full size).

**Pointer packing checked.**

- The only 24-bit address handles in the EXE are the sound system's
  (`0x80067e74` packs, `0x80067e14` unpacks `tag << 24 | address`, 18 call
  sites in `0x8006a000`-`0x8006c000`). They hold the voice record (main RAM);
  the followed object position is kept whole (voice `+0x18`).
- `0x80068690` rejects a pointer above `0x801fffff`, but that is the sound
  definition (`+0x74`), not an object.
- The other 24-bit masks are GPU ordering-table code; the `0x200000` tests are
  flag bits; shift pairs by 8 are `x * 255 / 256`. No level overlay has any of
  these idioms (`MOVIE.OVR` has one 24-bit mask, the FMV player).

**How (no generated-code edits).** One new entry hook at `0x8002b8bc`
(one generated line, as D17BF3/D17BF4; check the codegen hash): for ra
`0x80024708`, `0x80024774` and `0x800247c0` the request becomes 0 bytes.
The existing pattern then points the pool at mod memory before first use: at
the clear `0x800bb61c` (ra `0x80024758`) `a0` and `0x800ddb04` become the
mod-memory pool, and at `0x8002b834` (ra `0x8002480c`) the table and its
entries are written. Modernized extended only; Vanilla always loads the
original pool in the heap. The heap gains `count * 2068` bytes back (25 KB
for 12 slots). Old savestates keep their heap pool (absolute pointers);
the slot count must stay with the pool for a loaded state.

## 4. Cost per enemy (measured)

Lab: level 9 fresh, god mode, the debug spawner moving placed rows in front of
Duke (third person, offscreen SDL on the desktop's GPU, 180 Hz, private copies).
Updates a second from the game's own frame step `0x800d21fc` (10 = 30 a
second), emulation thread CPU from `/proc`.

| Enemies near Duke | 100% | 150% (player) | 200% | Emulation thread at 150% |
| --- | --- | --- | --- | --- |
| 0 | 23.3 | 30.0 | 30.0 | 53% |
| 4-5 | 12.8 | 19.8 | 26.9 | 68% |
| 5-6 | 11.7 | 16.7 | 23.8 | 81% |
| 9 | 9.4 | 13.8 | 19.0 | 98% |
| 13 | 7.8 | 12.9 | 18.7 | 100% |
| 15-16 | 7.5 | 7.5 | 9.1 | 100% |

- Up to about 9 enemies the emulated CPU is the limit (a faster CPU helps);
  past 12-13 the host is (all three converge). Each fighting enemy costs
  about 4-5 ms of host time per game update here.
- AI against drawing, same 14 enemies in view: AI on 8.4 updates a second,
  dormant (drawn, no AI; lab radius 1000) 24.2, none 30.
- Where the host time goes with the crowd (`PSX_PROF_STACKS`, whole run):
  game code most of it; the VSync wait `0x800aefe4` 16%; the fast-timing edge
  path (`ttk_ft_edge_slow`) 15%; title hooks 16% (camera clear lens about 2%);
  pacer wait 10%.

## 5. Heap with the grown pool, every level

Fresh `goto` of every selectable level, then 10 s of walking and firing:
nothing allocates during play (free heap after load = lowest seen).

| Level | Slots (own) | Free before pool | Free after load |
| --- | --- | --- | --- |
| 1 | 28 (20) | 166,608 | 23,388 |
| 2 | 18 (10) | 160,352 | 42,148 |
| 3 | 20 (12) | 154,884 | 32,640 |
| 5 | 20 (12) | 155,324 | 30,988 |
| 6 | 20 (12) | 123,756 | 19,656 |
| 7 | 20 (12) | 138,600 | 23,364 |
| 8 | 20 (12) | 149,012 | 27,920 |
| 9 | 20 (12) | 138,572 | 21,356 |
| 10 | 20 (12) | 152,328 | 27,588 |
| 11 | 20 (12) | 175,996 | 54,232 |
| 12 | 20 (12) | 211,140 | 94,576 |
| 21 | 18 (10) | 459,548 | 377,632 |
| 22 | 26 (18) | 514,476 | 415,632 |
| 23 | 24 (16) | 472,156 | 377,736 |
| 24 | 24 (16) | 496,644 | 401,840 |
| 25 | 28 (20) | 523,316 | 415,728 |
| 26 | 18 (10) | 454,424 | 372,508 |
| 27-29 | 1 (arenas, unchanged) | - | 353,560-395,324 |

Level 0 was not reloaded (the lab's start state). Death in level 6 (killed
through Duke's own damage handler) left the heap at 19,656; the continue
itself was not exercised, because the death menu ignores the test input words
(Enter, Space, E, X, Z). Cutscenes were not covered.

## 6. Not established

- Expansion 1's current use; host cost of the slow load path for a pool.
- Which game routines make a fighting enemy expensive (a guest-PC profile with
  a crowd, not a host-stack one).
- Continue after death, cutscenes, savestates across the move.

## 7. Options

- **A. Pool in mod memory (foundation; bounded).** Section 3: hooks, a
  shared actor-pointer helper on the host side, the pool allocated once at
  startup (for example 64 slots), more slots per level, combat count still
  the level's own. Gives larger living crowds that stand, patrol and sleep at
  little cost (dormant enemies cost a fraction of fighting ones) and gives
  the heap back. Does not make many enemies fight at once.
- **B. Cheaper fighting enemies (research, then deep surgery).** A guest-PC
  profile of 15 fighting enemies, then exact-validated native replacements of
  the hottest routines, and cuts in the emulation thread's own overhead. How
  far this gets is unknown; at 4-5 ms an enemy, even a 3x gain means about 3x
  more fighters, not hundreds.
- **C. A horde tier.** The game's own AI for the nearest N enemies (the combat
  count), and a purpose-built, lighter native AI (chase, attack, take
  damage through the game's own damage path) for the rest of a large crowd,
  plus a new source of placements beyond the level's rows. The route to
  slaughter-map numbers; the far enemies behave natively, not exactly as
  TTK's AI.

Recommendation: A now, as the foundation every option needs; B's guest-PC
profile as the next research step; C only if the user wants slaughter-map
scale with native AI.
