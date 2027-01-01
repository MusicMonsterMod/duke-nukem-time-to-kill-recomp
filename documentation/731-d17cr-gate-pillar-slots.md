# 731 - D17CR: slots in the gate pillars of level 26

2026-12-31. User accepted 2027-01-01. Modernized with the Polymorph renderer; Vanilla and Classic keep the original.

## Cause

An original defect in the level data. Level 26 has two gates, rooms 3 and 8, each with two half-width pillars in the
wall (x 8192 and 12288). A pillar's upper half is a box from height -5120 down to -4224; the ledge it stands on is at
-4096. The 128 between them has no wall face on the arena side, so the sky and the lit ledge show through a slot in
all four places (`NAME 26 4680 -2546 -29208 90`, `NAME 26 5557 -2559 -1548 90`, `NAME 26 14859 -2553 -1541 270`,
`NAME 26 15119 -2559 -28865 269`).

## Change

`vault_join_moves` in `recomp/src/ttk/stray_faces.h` (D17BV's method, [note 621](621-d17bv-ceiling-gap.md)): the box's lower corners,
eight a gate, are drawn at -4096, on the ledge. One whole grid step; x and z stay. A mesh piece can now have
up to eight moves (three before). The level's data in memory, savestates and collision are unchanged.

## Evidence

- The four places, move off and on: the slots are gone, the pillar and its texture run on without a break.
- All 21 levels with a memory dump scanned for the same fault (an upright face whose open lower edge is 128 to 384 above the next
  one in its plane): only these four.
- `recomp/tests/local/test_stray_faces.py`.
