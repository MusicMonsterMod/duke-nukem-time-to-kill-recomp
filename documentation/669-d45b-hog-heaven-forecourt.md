# D45B - HOG HEAVEN ends at a court, and LET THE GAMES BEGIN starts at its doors

2026-12-21. **Done, user-accepted.** Job:
[D45B](../jobs/campaign-performance.md#d45b---hog-heavens-ending-area-remaster-the-bare-corridor).
Follows the level geometry guide ([note 617](617-d17br-level-geometry-guide.md)),
the level-end standard ([note 622](622-d36q-level-end-kinds.md)) and the D45A
exit tunnel's machinery ([note 668](668-d45a-exit-tunnel.md)).

HOG HEAVEN ends as Duke enters room 43, an area exit (call 3), eight cells
before the corridor's mouth. Past the mouth, a stair landing hung in a void:
under the sky's hill band there was only black, and the landing's porch
ceiling was an open ring with sky showing through it. LET THE GAMES BEGIN
starts in a corridor of exactly the same size (2048 wide, 2432 high) that
opens on a sunlit court, and the wall behind Duke there was plain brick.
After an options artifact the user chose option C, the next level's
forecourt, plus a closed porch ceiling and the gold doors behind Duke at
LET THE GAMES BEGIN's start (decoration only).

## What Modernized builds

All of it is made of HOG HEAVEN's own pieces, textures and paint. Nothing
from LET THE GAMES BEGIN's texture set is used: only 4 of its 45 room-0
texture entries and 18 of its 238 room-1 entries match HOG HEAVEN's VRAM,
and the second texture bank is full.

- **The court** (6 world pieces, 329 faces), laid out by
  `recomp/tools/local/build_hog_forecourt.py` from the level's town court,
  room 39, into `recomp/src/ttk/hog_forecourt_faces.inc`:
  - the far wall at x -117760 is room 39's column wall with its gold-door
    doorway, turned to face the corridor and centered on its axis; its
    pilaster rhythm (every three cells) carries on past the source's six
    cells;
  - the side walls (z -31744 and -19456) are room 39's niche arcade, the
    back walls at the corridor's mouth its column wall again;
  - the floor is room 39's cobbles, 1024 below the landing's foot (y 1024:
    room 43's vertex height bytes cannot reach above its origin at -3456, so
    the court sits lower to fit four 1024 rows of wall under it);
  - risers close every landing edge over the court: room 39's plinth tile
    for the first 1024, then its wall block;
  - the porch ceiling's hole (x -110592..-108544, z -26624..-24576) becomes
    a coffered recess: room 39's cornice on its sides, room 18's coffer tile
    on its top at -3456.
  Every corner is on the grid (1024 across, 128 in height), every face one
  tile per cell with the source's painted vertex colors (corners with the
  same position and paint shared, each piece under 255 corners).
- **The corridor's daylight.** Room 43's corridor pieces (2 and 3) are drawn
  as copies whose paint rises toward daylight (`0x868884`, strength 0.85,
  curve 1.6) from the exit's trigger (x -97280) to the mouth (x -105472), as
  LET THE GAMES BEGIN's corridor is painted; the originals are left out.
- **A daylight lamp** over the court (`assets/lights/level10.lights`, as
  room 39's lamp), so the lamp bake lights the new walls as it lights the
  town.
- **Props** made by the game's own CreateObject (`0x80095A74`) on the game
  thread (`recomp/src/ttk/hog_forecourt.inc`), once per level start or
  savestate load and only where none stands:
  - HOG HEAVEN room 43: room 39's gold-door posts (type 492) and lintel
    (493), two closed leaves (491), its emblem (379) above, two of its
    cypresses (951) beside the doorway and one at each side wall;
  - LET THE GAMES BEGIN room 0: the same gold doors, closed, against the
    corridor's end wall behind Duke (posts 153 off the wall, centered on the
    corridor), the doors Duke has just come through.
  Closed leaves are type 491, the static leaf HOG HEAVEN's room 7 hangs; no
  door controller (type 1059) is made, so they never open. Leaves sit as
  room 7's: 134 in from their post, 149 out from the posts' plane toward the
  viewer, 3 lower, turned as their post.

The pieces live in the roof caps' block like D45A's tunnel, each after the
16-byte `D45A` marker (`exit_tunnel_magic`, the room, the piece it stands
for or 0), so host visibility leaves the copied corridor pieces out and the
lamp bake takes the new pieces as room 43's own. The builder checks room
43's box and piece count first and builds nothing on any mismatch. The caps
block holds level 10's gable caps and the forecourt in 13360 of its 16384
bytes.

## Findings

- **Object yaw and pitch.** An object's yaw is the half at +0x1c and its
  pitch at +0x1e, each with a copy at +0x24 and +0x26; the level's own
  objects hold both. The emblem (379) hangs face-on only with pitch 1024, as
  room 39's does.
- **Object light.** The byte at +0x1b is an object's light, set by the game
  from the floor cell where it stands. Off its room's grid (the court lies
  outside room 43's collision cells) it stays 0 and the model draws black;
  the props are given room 39's values (109 doors, 122 emblem, 128
  cypresses) and LET THE GAMES BEGIN's corridor value (35) where the game
  left 0. The lamp bake does not light models.
- **The gold door set.** Type 492 is a door post (model 907), 493 the lintel
  (908), 491 a static closed leaf (906), 1059 the same leaf with the door
  controller (room 42's doors). Room 39's doorway has posts and lintel only,
  open on its alcove.

## Evidence (lab, private offscreen runs; the player's files unchanged)

- Trace: `forecourt built: 6 court pieces, 329 faces, 2 corridor pieces
  painted toward daylight; caps block 13360 of 16384 bytes`; `10 of 10 props
  stand (10 made)` in HOG HEAVEN, `5 of 5 (5 made)` in LET THE GAMES BEGIN.
- Savestate save and load in both levels: `10 of 10 props stand (0 made)`,
  `5 of 5 (0 made)`, the same objects, none doubled.
- `DNTTK_HOG_FORECOURT=0`: no forecourt, no props, one roof gap capped
  (level 10's own gable) instead of nine. Vanilla: no props in either room.
- `goto end` and walking forward: Duke enters room 43 at the same place with
  the forecourt on and off; the exit's room and trigger are not changed
  (collision untouched).
- Matched before/after shots (local, `research/before-after/D45B/`): the
  trigger, mid corridor, near the mouth, the landing and the ceiling recess
  in HOG HEAVEN, and LET THE GAMES BEGIN's start turned round to the doors;
  `court-back.png` and `court-high.png` from inside and above the court.

## Limits

- Lab evidence is offscreen (llvmpipe); acceptance came from play on the desktop.
- The court is seen from the corridor only: the exit fires before Duke
  reaches the mouth. Seen from above, the void still lies outside the court's
  walls (a lab view only).
- The level-end page frames the town courtyard spot and is not affected.
- LET THE GAMES BEGIN's leaves stand in the corridor 302 from its end wall:
  Duke can walk up to them; they do nothing.
