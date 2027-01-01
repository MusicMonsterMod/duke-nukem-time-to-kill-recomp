# 723 - D17CN: the curb missing under one alley wall panel

2026-12-29. Needs playtest. Modernized with the Polymorph renderer; Vanilla and Classic keep the original.

## Cause

An original defect in the level data (read from the owned disc's files; the same in memory). In TIME TO KILL's
first alley (level 0, room 7) the wall at z 15360 stands on a gray curb. The curb is not geometry: it is painted in the
lowest eight texel rows of the wall tile (texture entry 234). One cell, x 12288 to 13312, y -10240 to -9216, takes
entry 265 instead, the plain brick tile. No other face of the level uses that entry. The cell's corners and painted colors
are right; only the texture entry is wrong. There is no doorway, ramp or drain at the cell: the floor and the
curb go on level on both sides, and the wall above it is the same brick.

The alley is built into three more levels, each with the same cell and the same slip:

| Level | Face (offset from the room table) | Entry | Neighbor's face, entry |
| --- | --- | --- | --- |
| 0 TIME TO KILL | 0xa2b8 | 265 | 0xa230, 234 |
| 5 OBEY OR DIE | 0x9e18 | 241 | 0x9e70, 222 |
| 9 PIG FACTORY | 0x9d5c | 244 | 0x9d8c, 209 |
| 13 (hidden) | 0x7888 | 310 | 0x78a0, 239 |

Index 4 (hidden) is not a copy: its room 7 is another place.

One more place had the fault with another cause: the secret pipe tunnel of level 0 (room 78), wall x -3072, z 12288 to
13312. The rail along the tunnel's foot is there (face 0x3b124, entry 92), but two left-over triangles with the pipe's
texture (0x3b168 and 0x3b198, entries 2075 and 2316) lie on it in the same plane. In the original's painter order (seen in
Classic) they show or not with the view; Polymorph keeps such a triangle on top in every view
([note 351](351-d17av-coplanar-wall-flicker.md)), so there the rail was always hidden.

## Change

The faces are listed in `build_ttk_walls.py` and drawn by the D17CK path (`wall_art.h`, [note 688](688-d17ck-wall-art.md)).
Only page, palette and texture corners change. The alley's cell takes the entry of the cell beside it (`take`); the two
triangles take the rail's texture, corner for corner, from the quad they lie on (`cover`). No new tile, vertex or face.
Each face is matched by level, offset and its own eight record bytes. `DNTTK_WALL_ART=0` shows the originals.

Also corrected: with the Classic renderer the D17CK list applied to near faces only (Classic hands just those to the host), so
a repaired wall changed back as Duke walked away. The list is now used by Polymorph only, as note 688 says.

Collision comes from the `.COL` file and is not touched. The lamp bake is keyed on triangles and lamps, not on
textures (`lamp_bake_hash`): no level is baked again.

## The search

A script measured the lowest 1024 units of wall over every floor edge of all 32 level indices (the challenge stages 21 to
26 repeat the arenas), drew them from the disc's textures and compared each panel, and runs of two and
three, with the panels on both sides. About 780 groups of differing panels were looked at as pictures. The known fault was found
in all four levels, which checks the search. Nearly all the rest are designs (columns, doors, windows, pipes, rock), so a general
rule would repaint many right walls: the faces are listed instead.

Left alone, doubtful:

| Place | What | Why left |
| --- | --- | --- |
| FAMILY JEWELS (6) room 40, x -24576 and x -22528, z 44032 to 45056, y 3072 to 3200 | the 128-high plinth is brick in the last cell before the doorway | the same on both sides of the passage: may be meant as the door's jamb |
| TIME TO KILL (0) room 42, x 17408 to 18432, z 128000, y -7168 to -6144 | a plain concrete panel between brick ones | whole panel, not a strip; a different tile would be a guess |
| TIME TO KILL (0) room 68, x -4096 to -3072, z 79872, y 3072 to 4096 | the same plain panel | stands in the middle between two mirrored door frames |
| GOLD AND GUNS (3) rooms 36 and 41, (39936, 1024, -57344) and (21504, 1024, -38912) | one smooth panel in a ledge of rock | rock art; one carries a painted mark |

Not covered: a panel missing its strip at the end of a wall (one neighbor only), and runs longer than three.

## Another oddity in the reported view

On the same wall the torn poster ends in a straight diagonal cut (x 10240 to 11264, y -11264 to -10240; faces 0xa2cc, 0xa2d4 and
0xa2e4). The cell is split into triangles for the walkway's edge, and the lower one has brick where the
poster would go on. It is the original's too, and was not changed.

## Evidence

Offscreen games with private settings, the same build with the switch on and off unless stated:

- The reported spot and two more views, level 0: the curb runs through in first person (ULTRA and SIMPLE; ULTRA is RELIT
  lighting) and in third person (ULTRA). Levels 5, 9 and 13 in first person, ULTRA. The tunnel rail in first person from three views.
- Classic: the brick cell stays, near and far. The tunnel's triangles still come and go with the view.
- Vanilla, from a private savestate in the alley: the brick cell is there, so it is the original's. Nine launches each of the
  old and the new build: eight of the new pictures equal an old one pixel for pixel. The first does not (24,593 pixels, mean
  difference under 0.1 of 255); the old build's first picture has no equal either, and why is not known.
- Curb gap in the reported view, brick-colored pixels in the faulty cell's band of 12,412: 12,277 before, 1,219 after
  (medians of five launches; the curb tile has brown texels itself, the good neighbor cell shows a larger share).
- Level 0 in memory, five launches each: 0 of 6,927 collision words and 0 of 68,304 words of pieces and texture entries
  changed. Duke walked at the wall at three places stops at the same spots.
- Load times in game frames are the same within the spread (levels 0, 5 and 9). The list lookup costs about 21 microseconds
  for all 12,484 faces of level 0, more than a picture visits.
- The lamp bake was loaded from the cache made before the change (same file name, on and off).
- `test_wall_art.py` 9 tests (two new), `test_stray_faces.py`, `ttk-near-test`: pass.

Not tested: a full play-through, other screen modes, and level 1's D17CK walls in Classic after the correction (level 10's now match the
original picture up to its moment: median 2,942 of 167,400 pixels differ, 40,449 before).

## D17CP: the painted Roman statues (2026-12-31)

Two more places of the same two kinds, both in LET THE GAMES BEGIN (level 11), both in the disc's own level data.

- **Room 44**, wall x 25600, z -68608 to -66560. The niche and its statue are whole in the wall's quads, but four left-over triangles
  (0x2f470, 0x2f478, 0x2f480, 0x2f488; a niche laid one cell off) lie on them in the same plane. Classic's painter order hid them in the
  views looked at; Polymorph keeps such triangles on top, so the statue's head stood on the brick. They take the texture of the quads
  under them (`cover`).
- **Room 45**, wall z -65536, x 29696 to 30720, y -1024 to 0 (face 0x2f844, entry 1418): the leaning statue stands on the other statue's
  foot. The cell takes the foot that room 46's copy of the statue has (`take`, face 0x2fd78, entry 1890). Classic keeps the original's.

All niches of the level were drawn from the disc's textures and looked at (rooms 6, 23, 26, 27, 43 to 47, 50, 51, 56); the others are right. The
statue tiles are in no other campaign or boss level. Rooms 43 and 52 also have triangles on quads, but with the same picture. Rooms 2 and 3 have
doubled faces that were not looked at. Compared in game with the old and the new pack from three places in room 44 and two in room 45.
