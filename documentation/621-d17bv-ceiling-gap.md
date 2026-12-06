# D17BV - LEVEL 6: ceiling gap to the sky

2026-12-06. **Done, user-accepted**. Job:
[D17BV](../jobs/graphics.md#d17bv---level-6-ceiling-gap-to-the-sky).

The user reported, from their UI slot 3 save (runtime slot 2, LEVEL 6, saved
2026-12-06 13:29; private copy in `research/savestates/d17bv/`), a gap at the
top of a ceiling through which the sky shows, and asked for the original
level geometry to be fixed there.

Private runs only: lab `recomp/analysis/d17bv/` (local; its own card copy,
offscreen on the real GPU, debug port). The player's saves and settings were
hashed before and after every run: unchanged.

## Identification (MEASURED)

- The save: Duke in LEVEL 6 room 7 (origin -19456, 4096, 45056) at
  (-18508, 7659, 49059), looking north and up at a stone vault. A thin
  dark-blue wedge (median color 16, 16, 23) runs along a seam of the vault.
- The room meshes were dumped from guest RAM and checked for open edges and
  T-junctions. At the line z 47104 two ceiling cells meet at different
  heights: over x -19456..-18432 the northern cell ends at height 5760 and
  the southern one at 5632 (one 128 step higher; heights grow downward), and
  over x -18432..-17408 the southern edge slopes from 5632 back to 5760.
  The step between them is a vertical trapezoid in the plane z 47104.
- Room 7's mesh piece `0x80192f94` has two riser triangles in that plane:
  face 46 (record `0x80193338`, texture entry 869) covers the eastern part,
  west corner and east corner at 5760 with the middle corner at 5632. Face 44
  (record `0x80193328`, texture entry 868, used by no other face of the level)
  should cover the western corner, but it is **collapsed**: its three corners
  (vertices 21, 4, 12: x -17408, -19456, -18432, all at 5760) lie on one
  line, and its texture entry's three UVs lie on one texel row (v 103). The
  triangle west corner at 5760, middle corner at 5632 and west corner at 5632
  stays open.
- The primitive trace (`DNTTK_PRIMITIVE_TRACE`) placed the west wall corners
  at the crosshair of the user's view, with screen-left to the east. After
  face 44 was rebuilt, the eastern half of the wedge was closed but a second
  sliver remained to the west, beyond x -19456, in **room 41** (origin
  -25600, -768, 45056): the same step continues there, mirrored (northern
  edge 5632 to 5760 toward x -19456, southern edge level at 5632), and no
  riser face exists at all in that plane. The two openings together form a V
  notch centered on the wall line x -19456.
- The original third-person camera never looks up into this vault; the
  independent first-person camera does.
- The same scan found two more collapsed triangles on LEVEL 6 (room 38,
  vertical lines at x 5120 and 6144, z 48128; texture entries 2639 and
  2654). Not reported, not examined; left as they are.

## The fix (Modernized, Polymorph): the seam joined

A first patch (2026-12-06) closed the notch with two riser triangles on the
neighboring riser's texture strip. In the game the strip read as stretched
and unlike the brickwork, and the user asked for the two parts of the
ceiling to be joined instead, following the crooked vault. That patch was
replaced.

The three southern corners at height 5632 on the crown line are drawn one
grid step lower, at 5760, where the northern row's corners are:

| Room | Vertex | Corner (x, z 47104) | Faces | Height |
| --- | --- | --- | --- | --- |
| 7 | 3 | -19456 | 45, 47 | 5632 -> 5760 |
| 7 | 11 | -18432 | 46, 47, 50, 51 | 5632 -> 5760 |
| 41 | 64 | -19456 | 140 | 5632 -> 5760 |

The brick faces on both sides now meet along one crown line: 5632 at x
-20480, then 5760 from -19456 east, crooked like the rest of the vault. The
southern cells' brick faces keep their own textures and UVs and tilt by one
128 step over a 1024 cell. The two risers in the seam (faces 44 and 46) now
lie flat on it and draw nothing. Only heights move, by whole grid steps;
x and z stay, so the edit stays on the level's grid (note 617). Lowering the
northern corners instead would touch more faces (vertex 12 is shared with
the next cell) and leave face 46 hanging as a sliver below the crown.

Code: `recomp/src/ttk/stray_faces.h` (`vault_join_moves`, `vault_join_find`:
recognized by level, room and corner position), `near_clip.cpp` (the world
vertex pass, and the guest mesh copy for faces left to the original draw),
`light_shadows.inc` (live-shadow mesh). Guest RAM and the level's data are
untouched, so savestates, the game's logic and collision see the level as
built (the crown is far out of reach). Modernized only; Vanilla and the
Classic renderer keep the notch. Developer: `DNTTK_VAULT_JOIN=0`.

## Evidence

- The user's view, join off and on: the notch (1290 dark-blue pixels in the
  view's upper window) is gone (0); brick meets brick along the crown.
- Four nearby views from the save (turned left, right, up and down): 501,
  777, 195 and 1356 notch pixels with the join off; 0, 0, 0 and 4 with it
  on. The 4 are a faint dotted line of single pixels on a vault edge, the
  kind of edge sparkle that also shows elsewhere on the unchanged vault.
- 40 consecutive presents at 180 Hz from the save: no notch pixel in any.
- Vanilla run from the save: the original third-person camera frames Duke
  against the wall below and never shows the vault.
- Unit test `recomp/tests/local/test_stray_faces.py`: every move is a whole
  grid step on the crown line onto the northern row's height.
- Before/after shots: `research/before-after/D17BV/` (local).

## Limits

- Offscreen runs (real GPU, SDL offscreen); not checked on the real display.
- Classic renderer and Vanilla keep the notch.
- The room 38 collapsed triangles are not examined.
