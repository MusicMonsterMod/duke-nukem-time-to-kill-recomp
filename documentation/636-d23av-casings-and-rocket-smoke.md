# D23AV - Spent casings and rocket smoke off the emulated clock

2026-12-11. Status: Done (user-accepted 2026-12-11). Job:
[D23AV](../jobs/campaign-performance.md#d23av---spent-casings-and-rocket-smoke-off-the-emulated-clock).
Follows D23AU (note [635](635-d23au-visual-struggle-points.md)); same mechanism
as D23AS (note [633](633-d23as-explosion-frame-drops.md)).

## What they are (SLUS-00583, read only)

- **Spent casings:** the weapon fire routine `0x800726b8` (weapon table
  `0x800c4590`, entry +0x14 the casing descriptor flag) builds a descriptor
  on its stack and creates the casing particle at `0x800727f8` (particle
  creator `0x8008f150`; flags `0x0501070x`, kind 5: it bounces and collides
  with the level). Then it asks the water query `0x8005b85c` and, under
  water, calls `0x8008d0bc` on the record. It keeps no pointer to it.
- **Enemy rocket smoke:** the rocket mover `0x80070568` calls `0x800704a4`,
  which builds a descriptor (flags `0x0400330c`, kind 12) and creates the puff
  at `0x80070550`. Nothing else.
- **Readers:** a scan of the EXE for every instruction that forms the
  particle list heads (`0x800dd7f0` live, `0x800dd7f8` free, `0x800dd800`
  count) finds only the list manager (`0x8008cc..-0x8008ce..`), the draw
  `0x8008efd0`, the world update's walk `0x8008f040` and the creator. No
  damage, sound trigger or script reads the records.

## Change (Modernized)

`recomp/src/ttk/debris_clock.inc`: the two call sites join the cosmetic
creator sites (`trail_sites`). Their records are made inside a
`psx_cycles_free` span and updated by the D23AS walk inside the same kind of
span; the original routines run unchanged. The water query and `0x8008d0bc`
in the casing routine stay billed (they run in the caller, outside the
creator). `DNTTK_CASING_CLOCK=0` keeps both billed (developer A/B).

## Measurements (desktop, private offscreen runs, 180 Hz)

D23AU fight lab (`fight.py`: idle, three each of two spawned enemy types,
the gatling gun), the same binary with `DNTTK_CASING_CLOCK=0` (before) and
without (after). Billed cycles an update in the particle walk `0x8008ee34`
(guest-cycle call profiler, `PSX_FNTRACE_S3_CYCLE=1`):

| Scene | Before | After |
|---|---|---|
| PIG FACTORY fight (casings, tank rocket smoke) | 17.2k | 0 |
| PIG FACTORY aftermath (smoke trails, falling casings) | 40.8k | 1.5k |
| TIME TO KILL gatling fight | 46.5k | 0 |
| TIME TO KILL aftermath | 39.0k | 0.5k |

The remaining cycles are gameplay particles (thrown explosives). Census in
the runs: 35-190 casings and 176-320 smoke puffs made per run. Whole-update
busy cycles are not comparable between the A and B runs (the spawned fights
play out differently).

**Exactness:** `DNTTK_DEBRIS_CHECK=1` (every walk runs the original, then the
port from the same state, RAM, scratchpad and registers compared): 1059 walks
in both levels, 5 differ, each only in the interrupt-driven words D23AS
recorded (`0x800c78f0`, `0x800c79d8` tick count, `0x800d1610`, `0x800e20b8`,
`0x800e2328`), the word after `0x800c78f0`, and the BIOS kernel frame: the comparison's
second run starts later on the clock. No particle, actor or level word
differed.

**180 Hz:** every live particle is blended by record and creation generation
(D23AS, `frame_replay.cpp`), whatever its creator. A third-person burst of
30 consecutive presents after a gatling burst (camera still) shows the
casings at a new height in every present, not only at update boundaries.

## Limits

Desktop only. The user's playtest at 180 Hz is open.
