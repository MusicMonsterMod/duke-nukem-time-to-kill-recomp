# D17BS - LEVEL 6 channel: the stray fin left out

2026-12-05. **Done, user-accepted**. Job:
[D17BS](../jobs/graphics.md#d17bs---level-6-channel-stray-fin-removed).

The user reported, from their UI slot 9 save (runtime slot 8, LEVEL 6, saved
2026-12-05 14:07; private copy in `recomp/analysis/d17bs/cards/`), a small
dark fin poking out of the channel wall, and asked for it to be fixed. It is
the face D17AS ([note 347](347-d17as-moat-stray-triangle.md)) identified on
2026-11-01 and left as authored at the time; the user has now chosen to
correct it.

Private runs only: lab `recomp/analysis/d17bs/` (local; its own card copy,
offscreen on the real GPU, debug port). The player's saves and settings were
hashed before and after every run: unchanged.

## Identification (MEASURED)

- The save: Duke underwater in the channel past the start, LEVEL 6 room 3
  (origin -28672, -2048, 3072), at (-21493, 8469, 6982).
- The camera's own matrix and eye (camera object 0x800d6eb0: eye +0x14,
  rotation +0x20) were read at the capture, the room meshes dumped, and every
  face projected and depth-tested over the shot (`proj`/`fit` scripts in the
  lab). With the focal lengths fitted to the shot's edges, the projected
  outlines lie on the picture's edges, and every pixel of the dark wedge
  belongs to one face.
- That face: record `0x8018dd5c`, a GT3 (corners 47, 34, 32) of mesh piece
  `0x8018dad0`, texture entry 415. The same record, mesh and corners as
  D17AS.

World corners (height down positive, 128-unit steps; x and z 1024):

| Corner | Position | Meaning |
| --- | --- | --- |
| 32 | (-22528, 8192, 9216) | on the channel's west wall, at the water surface |
| 34 | (-22528, 10240, 9216) | the same wall, 2048 lower |
| 47 | (-21504, 10240, 9216) | one cell across the channel, at that lower height |

- A right triangle standing in the plane z = 9216, where room 3 meets the
  next room, one cell wide and 2048 tall, hanging from the wall. Its lower
  edge floats 1024 above the channel floor (height 11264).
- Corner 47 is used by no other face of the level (checked against all 58
  rooms); texture entry 415 is used by no other face on LEVEL 6.
- The game's collision has nothing there: swimming from (-22200, 9800, 8600)
  facing +z, Duke passes z 9216 at height about 9340, inside the triangle,
  without a stop (lab case `swim`). Collision comes from the level's own
  collision file (`LEVELxx.COL`), not the drawn mesh.
- Single-sided (flags 0); drawn by the game's room walk in every renderer
  path (D17AS showed it identical with the game's own GPU packets).

Conclusion: a stray face of the original level data, half of a partition
that is not there, closing nothing. The original camera never frames it;
the independent first-person camera wades and dives right up to it.

## Options weighed

1. Leave as authored (D17AS's choice in 2026-11).
2. Leave the face out where the host draws the world, identified by level,
   texture entry and shape; the level's data untouched. Chosen.
3. Edit the face in guest RAM at level load (degenerate corners). Rejected:
   a Modernized savestate would carry the edit into Vanilla, and every other
   reader of the mesh (shadow mesh, automap, roof scans) would see a broken
   face.
4. A generic stray-face rule for all levels. Not taken: corners used by one
   face only are common at piece boundaries (1281 such faces on LEVEL 6
   alone), so a rule would need far more evidence than this one face gives.

## Change

`src/ttk/stray_faces.h` (new): `stray_fin_shape` (the grid rule) and
`stray_world_face(mesh, record, corners)`: true for a GT3 with texture entry
415 on LEVEL 6, Modernized, whose corners are all in one z plane, two on one
x line 16 height steps (2048) apart, the third one cell off that line at the
lower corner's height.

- `near_clip.cpp`, the Polymorph world face loop: such a face is skipped
  before the backface test (trace reason `stray_face`), as D57O handles one
  authored face in the same loop.
- `light_shadows.inc`: the live-shadow mesh leaves it out, so it casts no
  shadow either (LEVEL 6: 24407 -> 24406 triangles).
- Developer: `DNTTK_STRAY_FIN=0` keeps the fin.
- The level geometry is not changed or added to, so the D17BQ grid rule is
  met trivially: what remains is the original wall and channel.

## Evidence

Offscreen, the user's slot copy (pairs in `research/before-after/D17BS/`,
local):

| View | Before (`DNTTK_STRAY_FIN=0`) | After |
| --- | --- | --- |
| The user's slot view, underwater | dark wedge left of the crosshair | wall continues, wedge gone |
| Above the water, `warp -21900 9000 7600 0` | large dark triangle out of the left wall | wall and channel floor unbroken |
| 180 Hz, 40 consecutive presents | - | no wedge in any |
| Shadow mesh | 24407 triangles | 24406 |

- Vanilla: the check returns before the shape test (`input_modernized()`
  false); a Vanilla run of the same warp loads and draws the channel.
- `recomp/tests/local/test_stray_faces.py`: the shape rule matches the fin's
  corner bytes in every corner order and rejects near misses (two z planes,
  two cells out, a shorter wall, the off corner at the upper height, a floor
  triangle).

## Limits

- Drawn by the Polymorph host path: the Classic renderer and Vanilla keep the
  fin (as D17BQ's roof and D57O's corner).
- A piece the host path cannot afford goes back to the game's own walk, which
  would draw the fin (normally none).
- Verified offscreen; the user's look on the real display decides.
