# D17BF6 - enemy pool in mod memory

Status: Done (user-accepted and closed out 2026-11-29). Builds on [note 578](578-d17bf5-enemy-pool-report.md)
option A. Lab scripts: `recomp/analysis/d17bf6/` (local): `pool.py`,
`states.py`, `perf.py`, `crowd.py`, `farwake.py`, `kicktest.py`, `drift.py`,
`death.py`, `vanilla.py`.

## 1. Summary

In Modernized extended the level load's enemy pool (actors, their pointer
table and one skeleton per slot) now lives in a block pinned at the top of
Expansion 1 instead of the game heap. Each level gets room for every
spawner row it places plus its 6 spare rows (at least its own count + 8, at
most 64): level 9 has 45 slots (was 20), level 6 57, level 3 58, level 1 64
(70 rows). The heap keeps `count * 2068` bytes (level 9: 21,356 free after
the load before, 62,716 now). At most the level's own count of unhurt enemies
are active near Duke, as before (D17BF3); the rest stand dormant. Vanilla and
`original` always load the original pool in the heap.

## 2. Level load (title hooks)

Two new entry hooks, `0x8002B8BC` (the bump allocator) and `0x8002B834`
(called right after the skeleton loop), one generated line each, codegen hash
`0xebce51ea` unchanged. Code identity guards: `0x800246c4` +0x14c (the
load's pool sequence) and `0x8002b834` +0xc8 (both functions).

- Spawner setup `0x8009934C` (D17BF3 hook, `reach_slots_setup`): its `a0` is
  the new level's row count (it stores it to `0x800c56a0` itself; reading
  `0x800c56a0` at entry gave the previous level's). Writes the slot count to
  `0x800c56b4[level]` and arms the sequence when the pool is usable and the
  clear below fits the free heap.
- `0x8002b8bc` ra `0x80024708` (pool, `count * 0x2cc`), ra `0x80024774`
  (table, `count * 4`) and ra `0x800247c0` (each skeleton, `0x544`): `a0`
  becomes 0; a zero-byte request returns the current pointer without bumping
  it. The clear `0x800bb61c` (ra `0x80024758`, not hooked: a byte memset)
  zeroes `count * 0x2cc` bytes of free heap. At the table request the pool
  pointer `0x800ddb04` is pointed at the block (cleared); at the first
  skeleton request the table pointer `0x800ddb08`; at each next request the
  previous entry the game stored becomes the block's skeleton.
- `0x8002b834` ra `0x8002480c`: the last entry, skeletons cleared.
- Requests from other callers pass unchanged. Leaving the sequence early
  (an unexpected size) still moves what was already made zero-byte.
- Log: `[TTK enemy slots] level L: N enemy slots (own O, rows R) in mod
  memory|the heap` and `[TTK enemy pool] level L: N enemy slots in Expansion 1,
  heap kept B bytes`. Debug JSON: `enemy_reach.pool` (`ttk_input`).
- Developer: `DNTTK_ENEMY_POOL=0` (the D17BF3 heap rule: own + 8 when 100 KB
  stay spare), `DNTTK_ENEMY_SLOTS=N` (own + N, at most 64).

## 3. Pinned Expansion 1 (framework, `memory.c`)

Expansion 1 restores a savestate's allocations only while their records
match this process's order from the start, and the title allocates most mod
memory lazily, so a pool at a bump offset could land elsewhere in the
loading process (enemies then read other data) and a pool allocated first
would have stopped every older state's Expansion 1 from restoring. New:

- `psx_mod_alloc_guest_memory_pinned(size, align)`: a block from the top of
  Expansion 1, downwards; the bump allocator stops below it; guest accesses
  reach both. `psx_mod_guest_memory_pinned_bytes()`,
  `psx_mod_guest_memory_bump_bytes()` report use (level 1 lab: bump 241-354 KB,
  pinned 132 KB of 1 MiB).
- Savestates: tail `PIN1` (u32 bytes, the bytes) after the optional `XTR2`
  tail, restored into a process that pinned the same amount; a save without
  it leaves the block alone; a saved bump area reaching into the pinned top is
  not restored.
- Render replay images: header word 3 (was 0) holds the pinned size; whole
  saves and loads, the tracked publish and the tracked load copy the pinned
  pages at their own offsets; a slot whose pinned size changed publishes whole.
- No hashed codegen header changed. Test:
  `runtime/tests/test_mod_memory_pinned.py` (in CI).

The title pins the 64-slot block (132,352 bytes, at `0x9F0DFB00`) at
registration, in every profile; Vanilla never reads it, and the
expansion-ROM header area at `0x1F000000` stays unbacked at boot.

## 4. Host code that met enemies (`enemy_pool.h`)

`guest_actor_ok`, `guest_data_ok` and `enemy_pool_has` admit the pool where a
host check of `< 0x80200000` could see an enemy actor or its skeleton. Two
audits of every title file with such checks: no host list walk stops at a
pool enemy (room and cell list nodes come from the game's 12-byte node pool
in main RAM). Changed: `enemy_reach.inc` (replacement, yielding, the tick),
`far_hits.inc` (a far wake's new actor), `frame_replay.cpp` (180 Hz actor
and pose blending), `weapon_aim.cpp` (the segment query's actor result,
EDUKE32/HITSCAN candidates, beam targets, original lock, the 180 Hz shot
rewind), `cheats.inc` (Monsters Off/On), `damage_flash.inc` (the hit's
source, D42 death view), `dynamic_lights.inc` (burning, blast, muzzle),
`night_vision_look.inc`, `near_clip.cpp` (round shadows), `ladder_top.inc`,
`sleeping_enemies.inc` (rest heights), `push.inc`, `ledge_reach.inc`,
`spawn.inc` (also: repeated `spawn enemy` moves the live row of that type
farthest from Duke, so a crowd gathers when every row is live).

## 5. Tests (private copies, offscreen)

| Check | Result |
| --- | --- |
| Level 9 fresh goto | 45 slots, pool `9f0dfb00`, 20-22 live all in the pool, no aborts |
| Old state (lab fixture, heap pool) | loads and plays, keeps its heap pool; a goto then moves it |
| State saved with the pool, same process | `modmem restored`; 22 of 22 enemies same type, skeleton and health |
| Same state, fresh process after levels 3 and 6 | `modmem partial` (bump layouts differ), pinned pool intact: 22 of 22 |
| Start positions, 180 Hz, CPU SPEED 150% | level 1: 62 live (42 dormant) vs 28: 30.0 updates a second both, emulation thread 0.40/0.27 core both; level 9 30.0/29.8 vs 29.4/29.1 |
| Crowd, 9 near Duke | heap 13.0 updates a second (0.80 core), pool 12.7 (0.84): within run-to-run variation |
| Far wakes (row 18 held asleep) | flame woke it into the pool and burned it (5000 -> 3950); beam woke, locked and killed it |
| Kick, standing enemy 250-370 away | 5000 -> 3500 in both pools |
| Death (level 6) | the game runs on, heap unchanged |
| Vanilla | own count, heap pool (native test; the lab cannot goto in Vanilla) |

Native: `ttk-controls-test` 176 groups (new D17BF6 group: the load sequence,
other callers, Vanilla), `ttk-aim-test` 11, `ttk-near-test`,
`ttk-input-test`; Python 294 OK; runtime `test_mod_memory_pinned.py`.

## 6. Not established

- Continue after death: enemy behavior after a death and continue
  user-confirmed 2026-11-29; the lab cannot drive the death menu. Cutscenes.
- The blast wake in this lab: the fixture's room 25 spot had no clear line to
  the copy (`area_blocked`), in both pools; flame, beam and kick covered the
  far-wake path into the pool.
- Real-display play at the player's settings; the detailed cost of fighting
  pool enemies (D17BF7).

## 7. Playtest findings (2026-11-29)

User: putting the keycard in the slot in TIME TO KILL (level 0 room 77 at
19112 -6642 31467 facing 88) no longer showed the keycard in Duke's hand, and,
in room 25, the enemy carrying the card did not visibly drop it either.
Both were checked against the heap pool (`DNTTK_ENEMY_POOL=0`): neither comes
from the pool.

- **Card in hand: D63, fixed.** Lab at the landmark (Duke placed exactly,
  first person): with WEAPON SWITCH MODERN the hand and card were missing
  during the draw (upper 47) in both pools; CLASSIC showed the card. E stows
  the gun; D63's hidden phase kept the dropped gun's pose, which is added to
  the weapon and both display arms, so the hand drawing the card (equipment
  1) stayed below the view. Now a held item in the hidden phase clears the
  pose; the gun still rises after. Before/after (matched frame, local):
  `research/before-after/D17BF6/keycard-hand-before.png`, `-after.png`.
  Details in the D63 work log; test in the D63 group of `ttk-controls-test`.
  User-confirmed working.
- **The dropped card: not the pool, filed as D64.** Row 50's carrier (type 57,
  item 153 at actor `+0x36`, dropped through `0x80096b98`) drops the card in
  both pools at the same places. Dying in room 17's west end the card bounces
  and rests on the floor (-6460); dying near rooms 17/77's east end it rests at
  -6204, about 260 below the floor Duke and the enemies stand on, out of
  sight and out of reach (`goto` cannot place Duke there), with the heap pool
  too.
  Corrected in D24W2 (note 712): the floor there is at -6144, so the card
  lies 60 above it like every dropped item. `goto` still places Duke 500-770
  away there, but he walks to the card and takes it (6 of 6, measured). Duke's own
  position is about 500 above the floor he stands on.
- Also checked on the way: no Polymorph mesh of a held or carried item has
  pointers in the pool (developer trace at the near-clip mesh entry, removed);
  no title code hard-codes heap addresses that the smaller heap use would move.

## 8. Playtest round 2 (2026-11-29)

The user played the whole game and quickloaded: a success. One remark, that
the controls seemed to drop out for a second, with a
recording: at 10:33.8-10:35.2 Duke stands in a sewer doorway for 1.4 s while
the game runs normally (timer, weapon sway, presents on time, no capture or
focus change). The only frame trouble in the session is two short freezes
(0.30 s and 0.23 s) about 1.5 minutes earlier, in the same minute as a one-off
548 MB growth of the process. Causes not established; host quiet. Details in
the D17BF6 work log.
