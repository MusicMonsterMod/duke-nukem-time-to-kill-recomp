# D17BW - grille floors meeting walls: the bands closed

Job: [D17BW](../jobs/graphics.md#d17bw---level-7-see-through-gap-in-a-grille-floor-room-7).
Code: `recomp/src/ttk/grille_bands.inc` (included by `sky_borrow.cpp`).
Follows the level geometry guide ([note 617](617-d17br-level-geometry-guide.md)).

## The defect

A grille floor is a thin slab: over one 1024 cell, an up-facing and a
down-facing flat GT4 with the same texture page and palette, 128-512 units
apart, whose texture has see-through texels (palette color 0). Where such a
slab runs into a wall, the level's wall faces stop at the slab's top and
start again at its underside. The band between them, the slab's thickness,
has no face. Through the grille's holes the eye looks past the wall: behind
most walls there is nothing and the band shows the clear color (black, as
the user saw it elsewhere); where another room lies behind, that room shows.
In RESISTANCE IS FEUDAL room 7 the rooms beyond the wall (room 10) show in
lit specks along the grille's edge, best seen hovering with the jetpack just
under the grille, with the eye level with the slab.

Example: room 7, grille top 10240, underside 10496, at the planes z 46080 and
56320 and x -8192 and 8192. The wall above covers 9216-10240; the wall below
covers 10496-12288. The band 10240-10496 is open over every cell edge.

## Survey (every level)

`recomp/analysis/d17bw/bands.py` (local) works on RAM and VRAM dumps of
every level (`dump.py`: levels 0-14 and 21-31, private offscreen lab):

| Level | See-through bands against a wall | Rooms |
| --- | --- | --- |
| 2 | 21 (128 thick) | 29 |
| 7 | 62 (256 and 512 thick) | 4, 7, 17 |
| 21 | 16 | 3 |

99 in all. Every other level has none: its thin slabs are solid (their band
is inside them, never seen) or meet no wall. Bands that a wall already
partly covers are left as built (none on any level). The three reported
spots (room 7, room 4 twice) are all in the LEVEL 7 list.

## The fix

At load the runtime finds the bands from the level's own geometry, the
same test as the survey, and closes each with one GT4 on the game's grid:

- **Detection.** For each see-through slab (share of transparent texels at
  least 5 percent, read from the level's VRAM snapshot), take each cell edge
  not shared with a slab at the same heights. The band is open when no wall
  face in that plane covers any of its sample points. It meets a wall when
  a wall face in the plane lies just above or just below it over at least
  half the edge.
- **Texture.** The wall's own stone: an existing texture entry of the level
  on that wall's page and palette, as wide as the wall's tile (within 3
  texels) and cut to the band's height at the wall's own texel density.
  LEVEL 7 room 7 uses entries 461 and 479 (the bottom rows of the stone
  tile on page 576,256, palettes 0938 and 0978) and 1603 and 1604.
- **Laying.** As the reference wall is laid: its corner order and winding,
  u along the wall and v down it the same way. A mirrored entry is used
  only when no entry winds the same way. The corners' painted colors come
  from the wall's or the slab's own vertices at those places (0 of 248
  corners fell back on LEVEL 7).
- **Pieces.** The tiles of a room form mesh pieces of up to 63 tiles in
  the roof caps' block (`sky_borrow.h`, D17BP), after any caps the level
  has. Host visibility draws them with their room. The block keeps its
  size, so later bump allocations keep their savestate addresses. On a
  level without caps the table starts empty at each load, so a reload never
  stacks a second copy (savestate load, level change: same piece addresses).
- **Guest RAM untouched.** The game's level data is not changed, so logic,
  collision and savestates see the level as built.

Modernized only, on every level, later and custom levels included. It runs
once per level load or savestate load, as soon as the level's VRAM snapshot
is in (a moment after the load). Cost: 3-5 ms once per load on LEVEL 7,
under 3 ms on LEVEL 2 and 21.

Developer: `DNTTK_GRILLE_BANDS=0` leaves the bands open;
`DNTTK_GRILLE_BAND_TRACE=1` prints the counts per level and room;
`DNTTK_GRILLE_BAND_PROBE=<entry>` draws every band in that texture entry,
to find them on screen.

## Evidence

- Trace on LEVEL 7: 92 see-through slab cells, 62 bands closed in 3
  pieces, 0 left open, 0 unpainted corners. LEVEL 2: 21 in 1 piece. LEVEL
  21: 16 in 1 piece. The same counts as the survey.
- Matched before/after shots (local, `research/before-after/D17BW/`):
  LEVEL 7 room 7 hovering under the grille at -441 10912 48542, first
  person. Before: the lit rooms beyond the wall show through the grille's
  edge. After: the band is the wall's dark stone.
- Savestate load twice and a level change and back: the same 3 pieces at
  the same addresses each time.

## Limits

- Bands are closed only where a wall lies above or below them in the same
  plane; a grille edge in open air needs nothing.
- Levels 2 and 21 are closed by the same rule but not yet checked on
  screen.

## Rev 2 - diagonal edges and stone set into a grille (LEVEL 7 room 17)

Two more defects of the same family, reported in room 17 (landmark lines
`NAME 7 139 7679 31317 53` and `NAME 7 -2197 14850 33389 225`):

- **Diagonal bands.** The walkways at 7168-7680 and 15360-15872 end in
  triangle halves of a cell against the room's cut corners. Their diagonal
  edge had the same open band, so dark strips into the void showed behind
  the grille there. Slabs are now found over any footprint (a whole cell or
  a half cell cut on its diagonal), and walls are grouped by their line in
  plan, so a band on a diagonal is closed like one along x or z.
- **Stone set into a grille.** On the lowest walkway the two corner
  triangles (top entry 1027, underside 1004, palette 0978) are solid stone,
  where the walkway above has grille triangles (1028, 1006) in the same
  place. Seen from the room, they read as a thin stone plate with the void
  below it. A thin solid slab at the same heights as a grille slab it shares
  an edge with is now drawn as grille. Its texel corners come from the
  neighbor's grille tile, which repeats per cell, matched within one texel
  to an existing entry of the level in the stone face's winding. The stone
  faces are left out of the host's world draw and the live-shadow mesh
  (`grille_skip_face`, listed at +0xf8/+0xfc of the caps block,
  `sky_borrow.h`). Collision is unchanged: both were walkable.

Evidence:

- **Ray sweep.** `recomp/analysis/d17bw/void.py` (local) casts rays from
  both sides of every see-through face. Opaque faces stop a ray only from
  their front, the side opposite the Newell normal, which the collision file
  confirms on 3425 flat faces. Grilles let rays through.
  - LEVEL 7: 58 faces looked into the void before the fix (56 in room 7, 2
    in room 16), and none with the faces the game built (read from
    `DNTTK_GRILLE_BAND_TRACE=2`).
  - `pano.py`: void maps from both reported spots show no void through a
    grille.
- **Trace, every level loaded once.** LEVEL 7: 104 see-through slabs, 2
  stone slabs drawn as grille, 72 faces built in 4 pieces, 0 left open.
  Levels 2 and 21 are unchanged (21 and 16 faces). No other level has a
  see-through slab.
- **Level 2.** The sweep finds the same 18 see-through faces looking out
  before and after (fences, room 38 and others); none are grille slabs. An
  earlier mismatch was the tool's own fault: it gave the faces read from the
  trace a zero normal. Level 21 is an outdoor stage, where rays meet the sky,
  so the sweep cannot judge it.

## Rev 3 - stretched edge panels redrawn

With the bands closed, the walkways' edge panels in rooms 16 and 17 stood
out against the stone behind them. They are original faces (entries 200,
201 and 1052) that map 5 texel rows of the grille (v 130-135) over their
whole 512 height, so the grille's frame shows as long vertical bars. The
void behind them had hidden the stretch. Reported at
`NAME 7 438 7680 30398 33`, hovering with the jetpack.

- **Rule.** A see-through edge panel of a grille slab (on the slab's edge
  line, from its top to its underside, on the slab's page and palette) is
  stretched when it shows fewer than 0.6 of the grille's own rows for its
  height. The density comes from the slab's top face, 39 rows per 1024.
- **Redraw.** The panel is drawn in stacked tiles of the tallest 128-step
  height that divides it and has an existing entry at the grille's density
  (within 1.5 rows) and the panel's width. On LEVEL 7 that is entry 456, 10
  rows over 256: two tiles per 512 panel, the edge the room 7 grilles
  already use. The tiles are laid as the panel (corner roles and winding),
  with its painted colors interpolated over height. The original panel is
  left out of the host's draw.
- **Results.** LEVEL 7: 50 panels redrawn (rooms 4, 16 and 17), 172 faces
  in all; 0 left. Levels 2 and 21: none stretched. The load cost is 9 ms
  once on LEVEL 7 (the level's texture entries are read once per build) and
  under 5 ms elsewhere. The void sweep of LEVEL 7 is still 0.

## Rev 4 - the sides of half cells and of stone drawn as grille

The two stone triangles drawn as grille in rev 2 kept their stretched side
panel (entry 201 at x=-2048 and x=2048, 15360-15872, facing the ramps).
Reported at `NAME 7 -2467 14854 33036 3`. The panel pass skipped them
twice: it took only whole-cell slabs, and it read the density from the
slab's original stone top. It now reads the grille entry drawn over a
stone top, and a half cell's three texel corners, which span the cell's
rows like a whole cell's. LEVEL 7: 52 panels redrawn (the two triangle
sides added), 176 faces in all, 0 left; other levels unchanged.

