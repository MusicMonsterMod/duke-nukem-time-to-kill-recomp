# D17BQ - LEVEL 10 hall: the off-center roof rebuilt on the grid

2026-12-05. **Done, user-accepted**. Job:
[D17BQ](../jobs/graphics.md#d17bq---slot-12-room-sky-gap-and-lopsided-geometry-study).

The user reported, from their UI slot 12 save (runtime slot 11, LEVEL 10,
saved 2026-12-04 18:11; copy in `research/savestates/d17bq/`), sky showing
through a wall that should be solid, and a lopsided room: five ceiling tiles
on one side of the ridge, four on the other, while the floor is four and
four. The user and a friend suggested that the ridge is off-center. The user
chose the on-grid rebuild below, and set the rule that level geometry work
stays within the game's own grid and conventions (`AGENTS.md`; guide D17BR).

Private runs only: lab `recomp/analysis/d17bq/` (local; its own card copy,
offscreen on the real GPU, debug port). The player's saves and settings were
hashed before and after every run: unchanged.

## The room (MEASURED)

LEVEL 10 room 7, origin (-12288, -7680, -26624). World vertices are stored on
the game's grid: x and z in 1024 steps, height in 128 steps
([note 62](62-d11b-near-clip.md)).

- The hall is 9 cells wide (x -12288..-3072) and 8 cells long under the roof
  (z -25600..-17408). The floor is laid out around its middle cell
  (x -8192..-7168): a raised dais of 5 cells (-10240..-5120) and the center
  strip, so it reads 4 | 1 | 4.
- The roof is a gable of 1024 coffer tiles (texture entry 351 and variants)
  with its ridge on the grid line x -8192 at y -7680, falling 512 per cell to
  both sides: 4 cells to x -12288 (eave -5632) and 5 cells to x -3072 (eave
  -5120). The middle of a 9-cell room is a cell center, which the grid cannot
  hold, so the ridge sits half a cell off the floor's center.
- Both side walls stop at y -5120. The 5-cell side's eave meets its wall; the
  4-cell side's eave is 512 higher, so a strip 512 tall along all 8 cells
  (unshared edges at x -12288, y -5120 and -5632) is open. Behind it is void
  (the user confirmed it from the automap), so the sky showed through.
- The gable end walls (z -25600 and -17408) follow the same off-center roof.
- Room 8 next door carries the same roof over 10 cells (x -13312..-3072): there
  the ridge at -8192 is centered and both eaves are at -5120. Room 7 looks cut
  one cell short on the -x side.

## Options weighed (on the grid)

1. Flat crown: the short side and the ridge come down one pitch (512), giving
   4 | 1 | 4 at the original pitch, both eaves at -5120. Chosen.
2. The same shape at the old ridge height (pitch 640): coffers stretched, end
   walls to rebuild.
3. Wall raised 512 to close the strip only: roof stays lopsided.
4. Room widened one cell as room 8: breaks the floor's 4 | 1 | 4, and the
   game's collision would still stop Duke at the old wall.

A true center ridge (half a cell) is off the grid and was ruled out.

## Change

`sky_borrow.cpp` `find_shafts` (D17BP's roof cap pass), Modernized, levels in
`reshape_levels` (LEVEL 10 only):

- In each room, the 1024 tiles sloped along one axis only in the room's upper
  half are collected per grid line. A room is rebuilt when they form a full
  rectangle of at least two rows with one ridge line at the room's highest
  point, one pitch (a multiple of 128) on both sides, one side a cell shorter
  than the other, and that short side's eave edges all open (shared with no
  other face of the room). LEVEL 10: room 7 only (trace below).
- The new roof keeps every tile on the grid: each tile of the short side and of
  the long side's ridge cell is copied one pitch lower at its ridge-side
  corners (the short side wholly, the ridge cell at the ridge only, so it lies
  flat), with the old face's texture entry, corner order and painted colors.
  The right half is unchanged; 40 tiles in one piece in the roof cap block,
  drawn with room 7 by the host visibility pass, as the D17BP caps.
- The old faces stay where they were. Every one of them now lies above the new
  roof, as do the strip and the top of the end walls, so none is visible from
  inside. The end walls were already at least as high as the new roofline
  everywhere, so no gap opens at the gable ends.
- The tile cap builder now places a piece after the real end of the one before
  (a rebuilt roof is larger than the 0x400 the gap tiles assumed).
- Developer: `DNTTK_ROOF_RESHAPE=0` keeps the roof as built;
  `DNTTK_SKY_SHAFT_TRACE=1` prints
  `level 10 room 7: off-center gable 4|5 (pitch 512, 8 rows) rebuilt as 4|1|4, 40 tiles`.

## Evidence

Offscreen, the user's slot copy, first person (lab cases `view`, `tour`,
`burst`; pairs in `research/before-after/D17BQ/`, local):

| View | Before | After |
| --- | --- | --- |
| The user's slot view | sky strip under the crosshair between roof and frieze | roof meets the frieze; sky pixels in the strip 2930 -> 0 |
| Along the ridge (end wall) | ridge off-center, sky strip down one side | flat crown in the middle, 4 tiles each side, end wall closed |
| Short side, long side, other end | strip / clean / clean | clean / unchanged / clean |
| 180 Hz, 40 consecutive presents | - | 0 sky pixels in every one |

- LEVEL 9 (D66C: rooms 24 and 26 tile gaps; 26 filled) and GOLD AND GUNS
  (D17BP: room 16 capped) unchanged through the cap builder.
- Vanilla: no scan (trace silent).
- Executable `037bb38c...`.

## Limits

- Drawn by the Polymorph host path: the Classic renderer keeps the original
  roof and its strip (as D17BP's caps).
- Render only: the game's collision is unchanged; the new roof is 4096 above
  the floor at its lowest, out of reach on foot. A jetpack could take the eye
  up to 512 above the new roof on the short side (not tested).
- Relit and Enhanced lighting of the new tiles uses the copied painted colors,
  as the caps; not compared mode by mode.
- Verified offscreen; the user's look on the real display decides.
