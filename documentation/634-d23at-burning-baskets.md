# D23AT - Burning baskets slow the game

2026-12-11. Status: Done, user-accepted 2026-12-11 (follow-up D23AU). Job:
[D23AT](../jobs/campaign-performance.md#d23at---burning-barrels-slow-the-game).
Follows D23AS (note [633](633-d23as-explosion-frame-drops.md)). Modernized
only (activated with the D23AS entries in `debris_clock_activate`); Vanilla
never runs it.

## The spot

HOG HEAVEN (`level force #10`), `goto -27846 524 -56092`: room 14, next to a
stack of woven wicker baskets (the barrels of the report), with a second group
down the corridor and two pig cops. A blast breaks a basket into burning
pieces that fly, land and burn on the floor for a few seconds.

Lab: `recomp/analysis/d23at/` (local). A new game from the title on a private
offscreen run at 180 Hz with the player's profile copied (no savestate, no card
of the player's): `lab.py` boots, travels, turns god mode and `dnstuff` on
and goes to the spot; `blast.sh` draws the pipe bomb, lobs it at the three
near baskets and detonates it. It samples the guest's field delta
(`0x800d21fc`: 10 = 30 updates a second) on every port poll.

## What it cost (MEASURED, before)

- With D23AS in place, detonating one pipe bomb at the near baskets gave one
  update of 6 fields (delta 30, about 100 ms) at the blast, then two of 3
  fields. Reproduced in every run.
- Spike trace with guest cycle marks: the blast update took 3.32-3.36M
  emulated cycles against about 1.13M for an ordinary update.
- The radius damage `0x800a9bf8` took 1.03M of it. Its per-room pass
  `0x800a9534` calls each object's damage handler through the kind table at
  `0x800c5ecc` (by object +0x16). Kind 1, `0x800a2e30`, took 941k for six
  calls: the six baskets.
- The baskets are not D41X fire barrels and never reach the barrel blast
  `0x80097090`. They die through `0x80097418`, which calls the shatter
  `0x800a072c`.

## The shatter and the burning pieces (SLUS-00583, read-only)

The call tree came from the runtime's call ring (`fntrace_arm 0xFFFFFFFF`,
whose returns also pass the dispatcher). Inclusive cycles came from a
temporary local edit, reverted, that stored the guest cycle count in a spare
field.

- `0x80097418` (object death) -> `0x800a072c` (shatter, once per object) ->
  `0x800a0614` (per group, twice per basket) -> `0x800a0204` per piece ->
  `0x8009efa8` -> `0x8009e5c0`, and `0x800a043c` -> `0x8009fa3c` ->
  `0x8009eab4`.
- `0x8009e5c0` and `0x8009eab4` each allocate one entry of the burning-piece
  table at `0x800df0f0` (128 entries of 0x5c bytes; allocator `0x8009daec`,
  clear `0x8009dabc`). They also make one particle through the creator
  `0x8008f150` at the D23AS cosmetic sites `0x8009e880` and `0x8009ed74`
  (these were already free).
- Six baskets made 168 pieces (144 + 24). Each piece's setup took about 3k
  billed cycles (random values, the room lookup `0x8005b85c`, matrices),
  and the shatter took back about 190k cycles per basket.
- Every update, the world update calls the table's tick `0x8009db98` (call at
  `0x80025c94`). It moves each piece's flame, picks its frame (`0x8009ad60`),
  queues the fire sprite (`0x8009b7fc`) and starts the crackle (`0x8006b270`).
  With the pieces burning this took 100-150k cycles an update, which gave the
  3-field updates after the blast.
- Readers of the table: only its allocator, clear, the two piece routines,
  the tick and the effect list draw `0x800390b0` (which D23AS already runs
  off the clock). Scanned over all game code for the table's address.
- Writes: the shatter chain stores nothing outside its stack except through
  its callees. These write the table entry, the new particle's descriptor and
  record, the random seed `0x800bb64c` (the same values in the same order:
  the code is unchanged) and GTE registers that it saves and restores. The
  tick writes only its table entries. Neither deals damage or changes an
  object.

## The fix

`recomp/src/ttk/debris_clock.inc` (`shatter_work`, `shatter_call`)
registers native entries for `0x800a072c` and `0x8009db98`, the same way as
the D23AS effect draws. Each runs the original through its entry inside a
`psx_cycles_free` span: the same instructions and writes, without charging
the emulated CPU. Neither runs while a redraw worker replays or captures,
and neither runs when a free span is already open (spans never nest). Then
the original runs as before. The native entry table (16 slots) now holds 13
TTK entries, leaving 3 for the developer `DNTTK_CYCLE_FUNCS` meter.

Gibbed enemies use the same shatter (the D23AS body parts came from the
same sites), so kills that break a body apart are also cheaper. The kill
itself and the radius damage stay billed (gameplay).

## Results (lab, desktop, 180 Hz)

| Run | Updates over 2 fields after the blast |
|---|---|
| Near baskets, shatter billed (`DNTTK_SHATTER_CLOCK=0`) | 6 fields once, 3 fields twice (every run) |
| Near baskets, fix | none: 823 samples, all at 30 updates a second |
| Corridor group with pig cops, shatter billed | six 3-field updates |
| Corridor group with pig cops, fix | one 3-field update (one run) or three (another), seconds after the blast, in the enemy AI code (pig cop combat, outside this job) |

- Presents stayed at 180 a second.
- 180 Hz: the flying pieces are particle records from the cosmetic creator
  sites, which the D23AS redraws already blend (record and generation keys).
  INFERRED from the code path; not checked frame by frame. The playtest
  confirms it.

## Developer switches

- `DNTTK_SHATTER_CLOCK=0`: the shatter and the piece tick billed as before
  (A/B). `DNTTK_DEBRIS_CLOCK=0` turns off all of D23AS and D23AT.
- `DNTTK_DEBRIS_CENSUS=1` also logs each shatter or tick that took back more
  than 100k cycles; the exit report gives the totals.

## Playtest

HOG HEAVEN, `goto -27846 524 -56092`, at 180 Hz on the real display: a pipe
bomb at the baskets (near group, then the corridor group). The game should
keep its pace when the baskets burst and while the pieces burn, and the
pieces should fly smoothly.
