# D17CI - MOLOCH: the ceiling strip and the dais structure

2026-12-22. Status: Done, user-accepted 2026-12-22. Polymorph, Modernized. Job:
[D17CI](../jobs/graphics.md#d17ci---moloch-ceiling-strip-open-to-the-sky-and-the-dais-structure-seen-from-one-side).
Follows the level geometry guide ([note 617](617-d17br-level-geometry-guide.md)).

Evidence labels: **R** read from the game's data in the level 29 atlas RAM
dump (`research/atlas/raw/level29.ram`) and the disc's `LEVEL29.COL`;
**M** measured in private offscreen runs (atlas lab, private profile copy,
empty cards).

Room 6 of MOLOCH THE GATEKEEPER is the whole arena: origin (-16384, -8192,
-16384), box to (12288, 3072, 15360), 44 pieces, 1774 faces (R). Its
center has no ceiling by design (an octagonal opening over the arena, open
in the collision too); since D17CE it shows the lent Los Angeles sky.

## 1. The ceiling strip (landmark `NAME 29 -3942 -500 -12766 137`)

**The faces (R).** The north side of the arena is one cell deeper than the
others. The wall at z -15360 runs up to y -3072, the sloped ceiling starts at
z -14336 at y -3072 and rises to -4096 a cell further in. Between them, the
row z -15360..-14336 has a flat ceiling at y -3072 in its two end cells only:
x -5120 (record `0x80181eb8`, entry 278) and x 3072 (`0x80183958`, entry
467). Both entries are the same 40 x 40 tile (page 0x18, palette 0x1bf8). The
seven cells x -4096..3072 have no face. Their 16 edges are used by one face
each: the wall tops along z -15360, the slope's foot along z -14336.

**Classification.** A gap in the level data, not a renderer defect: the
original draws nothing there. With no sky on the boss levels it showed
black; with D17CE's lent sky it shows the sky.

**Collision (R).** `level_collision.py --at 29`: the end cells have a
ceiling at -3072, the seven cells none (the ceiling at the box's top,
-29568). The original's collision has the same opening as its picture.

**Why the D66C filler does not see it.** `find_shafts` counts the wall's top
edges along z -15360 as shaft rims (a wall going down from the edge), so the
loop of open edges never closes, and its roof test only takes gaps in the
top quarter of the room (y -5376 and up here).

**Change.** `recomp/src/ttk/sky_borrow.cpp`, `ceiling_strips`: one checked
entry (level 29, room 6, y -3072, x -4096..3072, z -15360..-14336, source
cell x -5120). In `find_shafts`, each load: the source must be a whole flat
1024 tile at that height facing down (its corners 0, 1, 2 turn positive in
x, z, as the level's ceilings do; its floors turn negative). Every cell of
the strip without a face at that height takes the source's face moved along
the row. The entry, corner order (so winding and tile orientation) and flags
stay the same. Each corner takes the paint of the room's own vertex at that
point (the wall tops `0x232323`, the slope's foot, three of them bluish
`0x233950`). The seven tiles are one world piece in the caps block, written
by the D66C tile writer and drawn with room 6 (host visibility). Trace
(`DNTTK_SKY_SHAFT_TRACE=1`): `D17CI level 29 room 6: ceiling strip at y
-3072, entry 278: 7 tiles filled, 0 already there`. Developer switch
`DNTTK_CEILING_STRIP=0`.

On the grid: every corner is a grid point of the room (x and z on 1024,
height on 128), one tile per cell, the level's own entry, single-sided like
its neighbors.

## 2. The dais structure (landmark `NAME 29 -143 -510 3680 181`)

**The structure (R).** In the middle of the arena a grille dais, x
-4096..4096, z -4096..3072: grille ramps rise from the floor (y 0) to a
platform at y -384. Under it the level builds a tub, a pit down to y 3072
around a hollow core: outer walls and shoulders, inner walls round the core
from 1024 to 3072, and a funnel of slopes from the platform down to the
core. These are 249 faces in pieces 8, 14, 15, 16, 24, 31 and 32. No placed
object lies in the dais's box (the room's object list), so it is level
geometry, not a prop model as in D17CH.

**The defect (R, M).** Every face is single-sided (flags 0, as on every
level, note 617 1.7). Most of the tub's walls and slopes face away from a
viewer above the grille: the outer walls face out of the dais, the core's
walls face into the core, and the funnel slopes face down. Seen through the
grille, the far side of the structure and the funnel are culled, and the
room behind them shows through. As Duke walks round the dais, a different
part drops out. With the face cull off for that box (lab switch below), the
structure is solid from every side. No two faces in the box share a corner
set, so drawing both sides adds no coplanar pair to fight in depth.

**Change.** `recomp/src/ttk/stray_faces.h`, `two_sided_boxes`: level 29,
room 6, box x -4096..4096, y -384..3072, z -4096..3072. In the Polymorph
world path (`near_clip.cpp` `world`), a face of a room 6 piece whose
corners all lie in the box is drawn without the back-face cull. Its back
shows its own texture and paint, mirrored. Trace event `two_sided`
(near-clip trace). Developer switch `DNTTK_TWO_SIDED=0` keeps the original
cull. Lab override `DNTTK_TWO_SIDED_BOX="level room x0 y0 z0 x1 y1 z1"`
replaces the table entry to try a region.

**Round 2: the grille too.** The first version kept the grille one-sided:
the faces laid with the ramps' slab tile (page 0x0a palette 0x5f8, all
eight sides' tops and undersides, 77 faces) and the platform's tile (page
0x18 palette 0x15fb), to avoid the ramps showing their underside's lattice
behind the top's. The user found only about half the dais's sides drawn from
both sides. A near-clip trace at the dais (`DNTTK_PRIMITIVE_TRACE`) showed
every one of the 172 other faces in the box drawn two-sided and never culled,
and the 77 grille faces still culled whenever they faced away. Seen from
outside, the grating on the far sides of the octagon faces away and dropped
out, so the sides showing changed as Duke walked round. The exception is
removed: the whole box is two-sided, and the ramps read as a slab with
grating on both faces (a denser lattice), on every side alike.

The level's data in guest RAM is not changed, so savestates, the game's
logic and collision see the level as built.

## Evidence (M)

Lab scripts `recomp/analysis/d17ci/lab.py` (goto views) and `vista.py`
(goto, then free-camera `vista at` views), local. Before = the switch at 0.
Shots in `research/before-after/D17CI/` (local):

| View | Before | After |
| --- | --- | --- |
| Ceiling, the landmark | sky between the slope and the wall top | closed with the row's tile |
| Ceiling, looking up 35 degrees | a strip of sky the length of the row | closed, the light continuing from the wall tops |
| Dais edge (-3500, -300, -512, facing 90, pitch 20) | the arena's far wall seen through the structure | the structure's surfaces |
| Dais, the landmark (pitch 0 and 30) | parts of the tub missing behind the grille | the tub whole |
| Dais from floor level on four sides (round 2) | the far sides' grating missing, the lattice patchy | every side's grating drawn |
| Inside the pit, toward the core | unchanged (those faces face the pit) | unchanged |

Regressions: level 9's D66C caps still fill room 26's two tiles (trace).
Other levels have no table entry and no strip. Vanilla never reaches either
path (`input_modernized()`), and Classic does not run the host world path.
Unit tests: `python3 -m unittest discover -s recomp/tests/local` passes
(354 tests, 2 skipped), with a new case in `test_stray_faces.py` for the
two-sided box (on the grid).

## Limitations

- The drawn ceiling has no collision (note 617 1.9). In the original the
  seven cells have no ceiling layer, so a jetpack flight straight up along
  that wall passes through the new tiles. The collision is left as built,
  as with every earlier cap (D17BP, D66C).
- The back sides show their texture mirrored, as with D17CH's desk.
- The shots are offscreen (llvmpipe, automatic frame rate). The real
  display at the player's frame rate is the playtest.
- Both fixes are entries for this level. No survey of other levels for
  structures seen through grilles was made: add an entry when one is
  reported.
