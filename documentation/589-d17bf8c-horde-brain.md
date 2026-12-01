# 589 - D17BF8C: the horde brain, step 1 (Doom sight)

Job [D17BF8C](../jobs/graphics.md#d17bf8c---native-horde-brain). Developer
horde mode only (`DNTTK_HORDE=1`, console `horde on`; note 588 section 8).
Outside horde mode, Vanilla and the `original` draw distance are unchanged.

Status: step 1 implemented 2026-12-01, in progress.

## 1. Why fighting enemies were expensive in a crowd

Note 588 section 7: with 60 spawned in level 9, each enemy fighting near Duke
cost about 7-8 ms an update, against about 3.5 in a sparse fight (note 580).

**How the game decides an enemy sees Duke [V].**
- `0x800a5958(a0 the looker, a1 a 32-byte segment, start +0 and end +0x10)`
  runs the round segment query `0x8006d980(a0, a1, the looker's room +0x2e,
  ...)`.
- The query tests the world and every actor along the line (actor tests,
  model boxes, skeleton poses).
- The routine returns Duke only when the first thing hit is Duke (type 32),
  otherwise 0.
- Its callers are the brain's sight routine `0x800a5aa8` (return
  `0x800a5c98`, the result stored in `+0x2b0`) and `0x800a59cc` (a node's
  view).
- Near enemies look almost every update. In a crowd the line runs through
  other enemies, so each look poses several of them, and the crowd blocks
  most enemies' view of Duke.

## 2. Step 1: Doom sight

As in Doom (`P_CheckSight` tests only the level's geometry), other monsters do
not block an enemy's sight.

**A native body on the D17BF10 table at `0x800a5958`** (`far_hits.inc`
`doom_sight`):
1. The segment is copied out of the caller's frame.
2. The world line test `0x80060980(start, end, four outputs)` runs as a nested
   guest call (`far_guest_call`, stack and scratchpad restored).
3. If no wall blocks the line, the result is Duke when his body column lies
   on the segment (within 1.5 of his radius, the far-hit column test);
   otherwise 0.

The result goes in v0 and a0, as the routine leaves them.

**When it declines** (and the game's own routine runs):
- outside horde mode or Modernized extended;
- on a wrapped CPU (the redraw check modes);
- when the routine's or the line test's bytes differ from the owned EXE
  (guards).

`DNTTK_DOOM_SIGHT=0` turns it off. It is registered at startup with two
buffers allocated then, so the bump layout does not depend on play.

## 3. Results

Level 9 room 25, horde mode, 60 spawned, first person, firing for 10 s.
Real-time updates a second:

| Fighters | Before (original sight) | Doom sight |
| --- | --- | --- |
| 12 (default) | 8.5 / 8.3 / 7.9 | **19.5 / 18.8 / 17.9** |
| 4 | 29.8 / 24.2 / 19.9 | 30.0 / 27.6 / 28.9 |

(settled / firing / after)

**Behaviour** (10 samples of every live enemy's AI mode `+0x2ab` and sight
`+0x2b0`, 60 spawned):

| Sight | Attacking (mode 2) | Searching (mode 3) | Idle | Seeing Duke |
| --- | --- | --- | --- | --- |
| Doom | 129 | 0 | 119 | 129 |
| original | 50 | 76 | 120 | 50 |

Without god mode Duke died within 6 seconds in both. Behind the front rank the
enemies now see Duke through the crowd and attack, as Doom's do.

**Tests:**
- `ttk-controls-test` 176 groups (stubs for the store callbacks);
- the console syntax test;
- `ttk-aim-test`;
- Python 294;
- Vanilla: 0 native calls.

## 4. Next steps of D17BF8C

- **Waking by sound.** A gunshot flood over the room portals (Doom's
  `P_NoiseAlert`): enemies in the reached rooms wake, so a horde comes at Duke
  instead of standing until shot.
- **A cheaper brain for the middle ring,** if the fighting AI still limits
  larger fights: chase, turn and fire on the game's clips, at a Doom cadence.
- **The real-display check** of each step before it is handed over (note 588
  section 8).
