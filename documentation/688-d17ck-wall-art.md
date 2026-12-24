# 688 - D17CK, D41AG: wall textures put right, and god rays in the bath hall

2026-12-24. Needs playtest. Modernized with the Polymorph renderer; Vanilla and Classic keep the original.

## What was wrong

Every fault is in the original level data (texture entries and texels), not
in the renderer. Offsets are from the level's room table.

| UI slot | Place | Cause | Change |
| --- | --- | --- | --- |
| 1 | DUKE HILL, red parapet, x -9216 plane | curl and dip tiles hold stray opaque texels and transparent pinholes | specks cleared, holes filled from the paint beside them |
| 2 | DUKE HILL, log lintel, x 7168 (and one face at x 6144) | five faces map the logs at another scale or on the slant | the mapping of the row above, 20 of 32 texel rows for 640 units |
| 3 | DUKE HILL, timber gable, z -26624 | three left curls and one beam where a curl, dip, three beams, dip, curl belong (as in room 12) | the right tiles; the ragged dip tile redrawn with the beam's molding |
| 4 | DUKE HILL, green parapet, z -31744 | the background is opaque black | the black that reaches the tile's top is clear |
| 5, 6 | HOG HEAVEN, red wall under the statue niches, x -2048 and -14336 | the row uses the pedestal tile upside down; its courses and column meet nothing | a tile made from the wall below, with the original capital |
| 7 | HOG HEAVEN, wall tree, x -11264 | the lower cell repeats the tree's top | the tree's own lower half (entry 1203) |
| 8 | HOG HEAVEN, stone wall foot, rooms 0, 4, 5, 39, 40 | the foot tile is cut nine rows off its upper tile | starts at its course joint, takes the upper tile's shaft and tone |

## How it works

- `recomp/tools/local/build_ttk_walls.py` (build step, pure Python) reads the level's textures
  from the owned disc, composes the nine tiles and writes `ttk-walls.pack` beside
  the program. It stops if a listed face does not hold the expected texture entry. The pack is
  retail-derived and stays local; the recipe is tracked.
- `wall_art.cpp` paints the tiles as 15-bit texels into the second texture bank
  (x 256-447, y 256-479). It leaves the originals if any texel there is in use.
- `near_clip.cpp` `world()` asks `wall_art.h` for each face: level number, offset and the
  record's own eight bytes must match. Only page, palette and texture corners change.
- `DNTTK_WALL_ART=0` shows the originals; `DNTTK_WALL_PACK` names another pack.

## God rays (D41AG)

`skylight_rays.inc`: two skylights of level 10 room 18, panes at y -4096, well mouths at y -3072.
Eight additive sheets each, slanting with the sun; faint inside the well, fullest under its mouth,
fading to the floor. The landing patch is cut along the 1024 grid so that each piece lies on its own
floor (rim, step, pool); a drain cell counts as the pool floor. Eighteen dust motes each.

- Drawn at the hall's first world piece of an image: the walk's list of shown
  rooms is not complete before the walk ends, so it cannot be asked earlier.
- Every quad tests depth, writes none and takes the D57Y late slot
  (`late_light_slot`, now shared with `prop_glows`).
- Needs LIGHTING ENHANCED or RELIT, and PROP LIGHTS. Developer: `DNTTK_SKY_RAYS="level floor dust"`,
  `DNTTK_SKY_RAYS_SUN="dx dz"`, `DNTTK_SKY_RAYS_RGB="r g b"`.

### Third person: edges that came and went (D41AG1)

A shaft is a few flat sheets. A third-person camera moves through them, and three things showed:

- Near the lens the near plane cut a sheet along a hard line across the picture, level because the
  sheets lean along the view; seen edge-on, a sheet folded into one bright line. `sheet_fade`
  (`near_clip.cpp`) fades a sheet as the eye nears its plane (over 420 units, or about 9 degrees
  off edge-on for a far corner). HOLY TERROR's nave shafts (D57X) take the same fade.
  Developer: `DNTTK_SHAFT_FADE=0`.
- A dark sliver: at a narrow field of view (H 386) the guard band ends at x 1158, but a packet's x
  ends at 1023, so a corner there was pulled in. Light sheets are now clipped inside the limit.
  Level and prop faces keep the old guard band; the same limit applies to them (not seen, not surveyed).
- The bath shafts ended at the floor at a third of their strength, a level edge per sheet. They now
  fade to nothing there.

Measured with a still camera stepped 50 units a shot (rays on minus rays off, UI slot 1): before, a
level step of 9 to 15 slid from row 568 to 485 as the lens moved; after, none does. Mean light within
about 2 levels of 40.

## Evidence

Private copies of the nine saves, offscreen, the same build with the switches on and off. Vanilla: slot
4 pixel-identical; slot 9 differs only by the idle camera's sway. Drawing hook in the bath hall: 130 us
with the rays, 163 us without, within the noise of two runs. `test_wall_art.py`: 7 tests.
Not run: `ttk-controls-test`, whose overlay fixture is not on this disk.

## Remaining

User accepted, 2026-12-24. Other levels that reuse these tiles were not surveyed.
