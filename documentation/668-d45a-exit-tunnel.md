# D45A - MINER 69ER's exit tunnel leads down into the dark

2026-12-21. **Done, user-accepted.** Job:
[D45A](../jobs/campaign-performance.md#d45a---miner-69er-exit-tunnel-that-leads-somewhere).
Follows the level geometry guide ([note 617](617-d17br-level-geometry-guide.md))
and the level-end standard ([note 622](622-d36q-level-end-kinds.md)).

MINER 69ER ends as Duke steps through the boarded door into room 50, and that
room read as a closet: a short lit corridor with a rock wall at the end of
the plank path, frozen by the time slip. After an options artifact (in-engine
prototypes of a fade, a dip, a dip with lanterns, and a bend), the user chose
option C: the planks ramp down into the dark, with two lanterns at the mouth,
as FAMILY JEWELS' exit does it.

Private runs only: offscreen lab with a private settings copy and blank
cards, the developer `goto` and the vista camera; the door objects moved
aside in RAM for the shots only. The player's saves, cards and settings were
hash-checked before and after every run (unchanged). Before and after shots:
`research/before-after/D45A/` (local).

## What is there (MEASURED)

- Room 50: x 84992..92160, z -12288..-10240, y 11392..13312 (7 x 2 cells,
  1920 high), one piece (62 GT4, the level's plank floor and mine rock), one
  portal to room 22 at x 84992 behind the boarded door (object types 358, the
  door, and 583, the grille over it). Every vertex is painted `0x414141`: no
  falloff, so the back wall at x 92160 was as bright as the doorway.
- The exit is call 3 on entering the room (note 620): an area exit, the time
  slip at once, holding the first frame. Duke never walks the tunnel, so its
  collision does not matter; the change is what is drawn.
- The reference, FAMILY JEWELS room 27: 2 x 6 cells under a timber gable,
  the floor ramping down 256 a cell over 5 cells, paint from blue-gray at the
  mouth to `000000` at the far end, no back wall, a torch at the mouth.

## The build (Modernized, Polymorph)

`exit_tunnel.h` holds the tunnel's identity (level 2, room 50, its box as
built, checked before anything is done) and the switch.

- **The rebuilt room** (`sky_borrow.cpp` `build_exit_tunnel`, in
  `find_shafts` after the other cap builders): one world piece in the roof
  caps' block, drawn with room 50 by host visibility. Every face of the room
  is copied with its texture entry, flags and corner order (so its winding).
  Corners past cell 3 step down two 128 steps a cell (256, FAMILY JEWELS'
  pitch): x and z do not move, floor and ceiling fall together, every corner
  stays on the room's grid. The back wall's 4 faces are moved 4 cells on; the
  last cell's 8 faces repeat for those 4 cells down the ramp. 92 faces, 97
  corners; the far end is 11 cells from the door and 2048 down, below the
  doorway's sightline.
- **The paint**: the room's 0x41 at the door, 0.8 of it in cell 1, 0.45,
  0.16, 0.04, black from cell 5, painted on the vertices as FAMILY JEWELS'
  tunnel. The lanterns' light is not painted: the tunnel piece joins the
  room mesh the shadows and the lamp bake use (`light_shadows.inc` takes
  `exit_tunnel_pieces` in place of the hidden piece), so the two candle lamps
  bake onto its rock and planks as every lantern of the level does on its
  walls, with the same flicker, reach and wall shadows (bake 12027 faces ->
  12059: 92 tunnel faces in, the original 62 out).
- **The original piece** is left out of the host's draw (host visibility's
  piece pick) and of the shadow and bake mesh, where the tunnel takes its place (`exit_tunnel_hides`: the rebuilt
  piece carries a 16-byte marker before it in the caps block naming the piece
  it stands for). The level's data in guest RAM is unchanged.
- **The lanterns** (`exit_tunnel.inc`, game thread, after the console
  spawns): two of the level's own wall lanterns (type 371, the model room 22
  hangs) made by the game's CreateObject `0x80095A74` (as `spawn`, note 111),
  at (86528, 12534, z -12225 and -10303): 63 off the side walls of cell 1,
  at room 22's lantern height and yaws (1496, 3545). Made once per level start
  or savestate load, only where no lantern already hangs (a savestate made
  later holds them). Their candle lamps are two lines of
  `recomp/assets/lights/level02.lights`, bound to the props.
- Developer: `DNTTK_EXIT_TUNNEL=0` leaves the room as built and makes no
  lanterns; `DNTTK_SKY_SHAFT_TRACE=1` prints
  `D45A level 2 room 50: exit tunnel rebuilt: 92 faces (4 back wall moved 4 cells on, 32 repeated), 97 corners, down from cell 3`
  and `2 wall lanterns hung`.

## Evidence (offscreen lab, 2026-12-21)

| Check | Result |
| --- | --- |
| Build trace | the rebuild line above at the level's load; `2 wall lanterns hung` |
| Shots (room 22 with the door moved aside, the doorway, inside) | warm lanterns on both walls, the planks running on and dropping into black; no back wall in view |
| Savestate save and two loads (private slot in the lab's own directory) | two lanterns in room 50 after each load, none doubled |
| The exit (`goto 2 room 50`) | the level ends as before (`level end over the vista`) |
| `DNTTK_EXIT_TUNNEL=0` | no build line, no lanterns |
| Lantern light (after the first playtest: the lanterns looked dimmer than the level's others) | the tunnel baked with the level's lamps; shots beside room 22's lantern show the same warm pool on the rock and planks |
| Vanilla | see the work log |

## Limits

- Verified offscreen at the lab's frame rate; the look on the real display
  at 180 Hz is the playtest's.
- Drawn by the Polymorph host path: the Classic renderer keeps the original
  room (as every cap). Vanilla keeps the original room and makes no lanterns.
- The lanterns are real objects of the level in Modernized (they are in a
  savestate made after the level starts). A savestate from Modernized loaded
  in Vanilla would show them.
- The rebuilt tunnel is not in the live-shadow mesh; the original piece is
  left out of it only when the caps table exists when the mesh is built.
- Collision is the original's: Duke is not meant to walk past the doorway.
  While DUKE TALK holds the exit for a line (note 622) his feet are planted
  at the doorway.
