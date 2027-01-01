# D17BR - Level geometry guide: the grid, the world format and the design conventions

2026-12-05. **Done, user-accepted**. Job:
[D17BR](../jobs/graphics.md#d17br---level-geometry-guide-grid-and-design-conventions).
The reference for every change to level geometry (rule in `AGENTS.md`, set
with D17BQ, [note 615](615-d17bq-hall-roof-on-grid.md)).

Read this before you add, move, hide or rebuild any world face. Part 1 is the
data format. Part 2 is the measured conventions. Part 3 is the checklist for
a fix. Part 4 lists the levels. Part 5 lists what is still unknown.

Evidence labels: **MEASURED** means counted by the survey below over every
room of every level. **CODE** means read from the game's routines or our
runtime readers (file and line given). **NOTE** means taken from an earlier
note. **UNKNOWN** means not established; do not rely on it.

## The survey

`recomp/tools/local/level_geometry_survey.py` (tracked; read-only) reads the
atlas RAM dumps (`research/atlas/raw/levelNN.ram`, made at each level's start
by `atlas.py capture`, [note 559](559-d61-level-atlas.md)). When the owned
disc is present, it also reads each `LEVELxx.BIN` to tell file fields from
fields the game fills in at load. Output goes to `research/level-geometry/`
(local, derived from retail data): `survey.json`, `levelNN.json` (one row per
room) and `summary.md`. It takes about 25 s for all 32 level indices.

```
python3 recomp/tools/local/level_geometry_survey.py          # every dump
python3 recomp/tools/local/level_geometry_survey.py 10 7     # some levels
```

Scope: the 12 campaign levels (indices 0-3 and 5-12; 790 rooms, 2980 pieces,
172809 vertices, 132518 faces), plus the bosses (27-29), the challenge stages
(21-26), the two-player arenas (15-20) and the hidden indices (4, 13, 14, 30,
31). Campaign figures below cover the 12 campaign levels unless a line says
otherwise. No save, card or setting of the player's is read.

---

# Part 1 - The format

## 1.1 Files on the disc

Each level has a directory `/Dn/DBxx/` (MEASURED from the disc's file
table):

| File | Size (LEVEL 10) | Contents |
| --- | --- | --- |
| `LEVELxx.BIN` | 221368 | World: portals, room table, pieces, texture entries (1.2) |
| `LEVELxx.COL` | 25288 | Collision (1.9): the floor and ceiling grid, decoded in D17BT |
| `LEVELxx.OVR` | 8266 | Level code, loaded at `0x800ca968` (NOTE 101) |
| `DBxxA.RAW`, `DBxxB.RAW` | 229376, 262144 | VRAM images: the level's texture pages |
| `DBxxMOD.BIN`, `ROT`, `FRM`, `HIE`, `ANM`, `AI` | | Models and animation, not world geometry |
| `DBxxLP.BIN` | 26040 | UNKNOWN |
| `TEXPOS.DAT` | 3696 | UNKNOWN. It is not the world texture table, which is inside `LEVELxx.BIN` |
| `SND.DAT`, `BASEOVR.OVR` | | Sound; base overlay |

There are 26 `LEVELxx.BIN` and 26 `LEVELxx.COL` files, and 25 `LEVELxx.OVR`.

## 1.2 How `LEVELxx.BIN` becomes memory (MEASURED)

The file is loaded as one block. The survey finds the room table's first 12
bytes in the file and in RAM, and so locates the file in RAM (LEVEL 10:
`0x8019054c`; LEVEL 0: `0x801808fc`; the base differs per level). The rest
of the file then lines up byte for byte, apart from what the game writes:

- **Kept from the file:** room origins, boxes, the portal count, the water box
  count, the ambient zone, the room color, every portal corner, every piece
  header, vertex positions and painted colors, every face record, and the
  whole texture entry table (identical in all 12 levels).
- **Written at load:**
  - room `+0x32` (piece count), and the pointers `+0x38`, `+0x3C`, `+0x40`,
    `+0x44`, `+0x48`, `+0x4C`. In the file these are zero, so the file
    stores no pointers, and the piece list itself lies past the file's end.
  - some room flags (1.3);
  - the vertex `w0` top byte: bit 4 (`0x10`) is set on chosen vertices (LEVEL
    0: 3727), which the file has as 0 on every vertex;
  - the vertex `w1` top byte: masked to its low 5 bits (`file & 0x1F`). The
    file's top 3 bits vary, and do not predict the load-time bit 4 above.
- In LEVEL 0, 5 and 9, a few painted colors (130, 33 and 11 vertices) and,
  in LEVEL 0 and 9, a room's `+0x54` color differ between file and dump. The
  dumps were made with the Modernized build at level start; these are
  probably run-time lighting (the apartment and club lights of D57 write room
  and vertex colors), not file data. Not traced vertex by vertex.

File order (MEASURED, offsets in LEVEL 0 / LEVEL 10 / LEVEL 6):

| Part | LEVEL 0 | LEVEL 10 | LEVEL 6 |
| --- | --- | --- | --- |
| Header words (UNKNOWN) | 0x0 | 0x0 | 0x0 |
| Portal records | 0x24 | 0x24 | 0xA4 |
| Water boxes | 0x1978 | 0xDA8 | 0x1338 |
| Room table | 0x2174 | 0x11B4 | 0x17A4 |
| Pieces (header, vertices, faces) | 0x3FB8 | 0x2348 | 0x2C84 |
| Texture entry table (to the end) | 0x3FC7C | 0x32080 | 0x42150 |
| File size | 0x46AF8 | 0x360B8 | 0x4B564 |

The texture table in RAM equals the file's in all 26 level files.

## 1.3 The room record (88 bytes)

Table `*0x800da454`, count `*0x800da47c`. The game calls a room a "cell"; an
object's `+0x2e` is its room index.

| Offset | Type | Field | Evidence |
| --- | --- | --- | --- |
| +0x00 | s32 x3 | Origin = the box's minimum corner (x, y, z). Vertices, portal corners and piece bounds are relative to it | CODE `sky_borrow.cpp` `find_shafts`; MEASURED |
| +0x0C | u32 | Flags (below) | CODE, NOTE 336, 559 |
| +0x10 | s32 x3 | A copy of the origin: equal to +0x00 in all 790 rooms. `draw_distance.inc` reads +0x14 as the room's top | MEASURED; CODE `draw_distance.inc` |
| +0x1C | u32 | Always 0 | MEASURED |
| +0x20 | s32 x3 | Box maximum corner (x, y, z), world | CODE `host_visibility.inc` |
| +0x2C | u32 | Always 0 | MEASURED |
| +0x30 | u8 | Portal count | CODE |
| +0x31 | u8 | Water box count (0 to 19; 219 campaign rooms have some) | CODE `water_pocket.cpp`; MEASURED |
| +0x32 | u8 | Piece count (written at load) | CODE; MEASURED |
| +0x33 | u8 | UNKNOWN | |
| +0x34 | u32 | Ambient zone, applied by the room-transition handler `0x8006C138` (club rooms `0x9000`) | NOTE 559 |
| +0x38 | ptr | Portal list (36-byte records) | CODE |
| +0x3C | ptr | Water boxes (24 bytes each) | CODE `water_pocket.cpp`, NOTE 401 |
| +0x40 | ptr | Piece pointer list | CODE |
| +0x44 | ptr | UNKNOWN (set at load in a few rooms) | MEASURED |
| +0x48 | ptr | Placed-object list (node +4 next, +8 object) | CODE |
| +0x4C | ptr | Actor list (Duke is drawn by the room whose list holds him) | CODE, NOTE 559 |
| +0x50 | u32 | Always 0 | MEASURED |
| +0x54 | u32 | Room color (`0x808080` in every file record); used when flag 0x2 is set | CODE `host_visibility.inc`, `prop_lights.cpp` |

Room flags (+0x0C), campaign file values then load-time changes:

| Bit | Meaning | Evidence |
| --- | --- | --- |
| 0x1 | Set on 666 of 790 rooms in the file (indoor rooms; water rooms carry it, but so do dry ones). Exact meaning UNKNOWN | MEASURED; NOTE 401, 550 |
| 0x2 | Use the flat room color +0x54 | CODE |
| 0x4 | Secret area. Set **at load** (file 0x1 -> 0x5 in 48 rooms, 0x8 -> 0xC, 0x20 -> 0x24) | MEASURED; NOTE 559 |
| 0x8 | Sky/outdoor room: its box reaches far above its walls. Also set on 19 rooms that are roofed all over (D17CL, note 689) | CODE `draw_distance.inc`; NOTE 550 |
| 0x10, 0x20 | Ambience flags used by `0x8006C138` | NOTE 559 |
| 0x40, 0x2000_0000, 0x4000_0000, 0x8000_0000 | Set at load or by play; meaning UNKNOWN | MEASURED |

Room limits: readers accept up to 256 rooms, but the game's portal-walk
bitset `0x800e1f10` holds 128 and the segment query takes rooms below 128.
The largest campaign level has 84 rooms (LEVEL 0). Keep any new room count
under 128.

## 1.4 The portal record (36 bytes)

| Offset | Field |
| --- | --- |
| +0x00 | Four corners of 8 bytes: s16 x, y, z relative to the room origin, then one halfword |
| +0x06 | Corner 0's halfword: flags. Bit 0x2 marks a closed portal (CODE). Campaign file values: 0 (1656) and 0x1 (44, meaning UNKNOWN) |
| +0x0E | Corner 1's halfword: the target room (s16) |

Corners are in the PlayStation's 2x2 quad order: the outline runs 0, 1, 3, 2.

MEASURED over the 1700 campaign portals:

- Every portal is axis-aligned: 834 in an x plane, 754 in a z plane, 112
  horizontal (floor/ceiling openings).
- Every portal has its partner: the target room has a portal back with the
  **same four corners** (1700 of 1700).
- 1692 of 1700 have every corner on the grid (x/z on 1024, height on 128).
  The 8 exceptions are 4 horizontal pairs, which sit **at the middle of the
  overlap** of two stacked rooms: DUKE HILL rooms 28/72 and 48/63 (the rooms
  overlap 128, from -3072 to -2944; the portal is at -3008), OBEY OR DIE 1/65
  (-9152), HOLY TERROR 38/60 (overlap 896 to 1280; portal at 1088). This is
  the only off-grid value in the campaign data.
- Width: 2 cells in 1188 (70%), 3 in 148, 1 in 128, up to 17. Height: 2048
  in 616 (36%), then 3072, 1536, 2304, 1024 and others, all on 128.

## 1.5 The world piece

A room's geometry is in 1 to 16 pieces (318 rooms have 1, 160 have 2; 2980
pieces in the campaign). A piece is drawn by the world routine `0x80011020`.

Header (0x1C bytes):

| Offset | Field | Evidence |
| --- | --- | --- |
| +0x00 | u32, always 0 | MEASURED |
| +0x04, +0x06, +0x08 | s16 minimum x, y, z, room-relative | MEASURED: equal to the extent of the piece's referenced vertices in 2980 of 2980 pieces |
| +0x0A | s16: 0 (1833), 64 (610), -16393 (534). Meaning UNKNOWN | MEASURED |
| +0x0C, +0x0E, +0x10 | s16 maximum x, y, z | MEASURED (as above) |
| +0x12 | s16: 102 in 1995 pieces, 0 in 618, others near 106. Meaning UNKNOWN | MEASURED |
| +0x14 | u16 vertex count | CODE |
| +0x16 | u16, always 0 | MEASURED |
| +0x18 | u32 offset from the piece to its face groups | CODE |
| +0x1C | the vertex array (8 bytes a vertex) | CODE |

Vertex counts are **always a multiple of 3** (2980 of 2980). The game's
vertex pass transforms three at a time (CODE `near_clip.cpp`), and up to two
padding vertices at the end are never used by a face (2866 such, all in the
last two places). Their bytes are not zero; never read them as geometry.

At most 256 vertices per piece, since faces index them with one byte.

## 1.6 The vertex (8 bytes)

`w0` (position), then `w1` (paint).

| Bits | Field |
| --- | --- |
| `w0` byte 0 | x grid byte: x = origin.x + s16((b << 10) & 0xFFFF) |
| `w0` byte 1 | y grid byte: y = origin.y + s16((b << 7) & 0xFFFF) |
| `w0` byte 2 | z grid byte: z = origin.z + s16((b << 10) & 0xFFFF) |
| `w0` byte 3 | Light byte. Low nibble: a light color index the game sets and clears each frame (0 in the file). Bit 4: the vertex follows the animated light table (set at load, 1.2) |
| `w1` bits 0-23 | Painted color, R G B (0x80 = neutral, unchanged texture) |
| `w1` bits 24-31 | Light-table phase, 0-31 after load |

Ranges used (MEASURED, referenced vertices only):

- x and z grid bytes: 0 to 29 in the campaign, 31 at most anywhere (bosses).
  A byte of 32 or more would wrap to a negative offset (32 << 10 = 0x8000).
  So **a room is at most 31 cells (31744) from its origin in x and z**, and
  every vertex lies at or after the origin: rooms grow from their minimum
  corner.
- y grid byte: 0 to 176 (22528 below the origin) in the campaign. Bytes up to
  255 decode without wrapping, so the format allows up to 32640.
- No referenced vertex lies outside its room's box (0 of 790 rooms).

Painted colors (MEASURED, campaign vertices):

- 57% are tinted (R, G and B differ), 43% gray.
- 89% are at or below 128, so the paint mostly darkens and tints. The most
  common maximum channel is 32-47 (28%), then 64-79 and 48-63. Only 11% go
  above 128 (brightening, used for lamps and glows).
- 74% of faces have different colors at their corners: light is painted as
  gradients across the tiles, not per face.

## 1.7 Face groups and faces

After the vertices, at `piece + [+0x18]`, groups follow:

- A group header word: `type | count << 16`. Type `0x60` is a GT3 (gouraud,
  textured triangle), `0x61` a GT4 (quad), `0xFF` the end.
- Then `count` face records of 8 bytes:

| Offset | Field |
| --- | --- |
| +0 | Corner indices, one byte each (3 for a GT3; 4 for a GT4). A GT3's fourth byte is not a corner: 0 in 54%, `0xA0` in 12%, other values otherwise (UNKNOWN, unused by the draw) |
| +4 | s16 texture entry index |
| +6 | u16 flags. `0x200` = double-sided (CODE `near_clip.cpp`). **All 132518 campaign faces have flags 0**: the game's world is single-sided |

MEASURED: 1678 pieces have one GT4 group, 1301 a GT4 group then a GT3 group,
and 1 a GT3 group alone: at most one group of each type, quads first. 120025 quads (91%) and 12493
triangles (9%). 22 quads are slightly non-planar; 33 faces are degenerate
(repeated corners, drawn as a triangle or nothing).

**GT4 corner order.** The corners are a 2x2 grid: the outline is 0, 1, 3, 2,
and the GPU draws the halves (0, 1, 2) and (1, 2, 3). Every reader must walk
a quad 0, 1, 3, 2 (CODE `sky_borrow.cpp`).

**Facing.** With the automap's winding, a face whose normal has y > 0 faces
up (y grows downward) on every level (NOTE 612). Single-sided faces show
only their front: a new face must keep the winding of its neighbors.

## 1.8 Texture entries (12 bytes)

The table is at `*(0x800d67a8 + 0x58)` (inside `LEVELxx.BIN`, 1.2). An
entry is exactly the GPU's GT4 texture fields:

| Bytes | Field |
| --- | --- |
| 0-1 | u0, v0 (texture corner 0) |
| 2-3 | CLUT: x = (c & 0x3F) x 16, y = (c >> 6) & 0x1FF. For an animated texture, the animation index (tpage bit 0x200) |
| 4-5 | u1, v1 |
| 6-7 | Texture page: x = (p & 0xF) x 64, y = ((p >> 4) & 1) x 256, blend (p >> 5) & 3, depth (p >> 7) & 3. Bit 0x200: animated |
| 8-9 | u2, v2 |
| 10-11 | u3, v3 |

Texture corner k goes to face corner k. The orientation of a tile on a face
(rotation, mirroring) is in the entry's corner order, not in the face: a
level carries a separate entry for each way a tile is laid. That is why a
level uses 1228 to 3159 entries (LEVEL 0: 2357) for 8257 to 13440 faces.
MEASURED: every campaign world texture is **4-bit (16 colors) with blend
mode 0**.

## 1.9 Collision

The game does not collide with the drawn faces. Floors, ceilings and walls
come from `LEVELxx.COL` (NOTE 616: Duke swims through the LEVEL 6 fin; NOTE
615 and 609: added host faces have no collision). Decoded in D17BT
(2026-12-07); reader `recomp/tools/local/level_collision.py`.

**Where it lives (MEASURED).** The file is loaded whole and used in place at
`*0x800da348`; the loader `0x8005bc48` only stores the 160 column addresses
into it. In play the copy matches the file except those addresses and, in
the files whose size is 2 more than a multiple of 4, their last two bytes
(below). The earlier entry here ("not in memory as loaded") was wrong.
Globals: `*0x800da330` the header, `*0x800da470` the column table,
`*0x800da338` the floor slope table, `*0x800da460` the ceiling slope table
(CODE, the loader).

**An original defect: the last slope's Z (MEASURED, D17BT).** The next buffer
of the level load (`*0x800d2544`, read by `0x80023938`) is placed at the
`.COL`'s size rounded down to a word, so its first word overwrites the file's
last two bytes: the Z of the last ceiling slope normal. It happens in the
files whose size is 2 mod 4: LEVEL 0, 7, 8 and 11 of the campaign (and the
hidden 13, 14, 20 and 30). In play that normal's Z reads 0, 51, 346 and 1
instead of -2364, -2367, -3663 and 803, so the 1, 4, 19 and 1 ceilings that
use it are tilted differently in play than in the file. The reader reads the
file as shipped; `recomp/analysis/d17bt/compare.py` takes the two bytes from
the RAM dump when it compares with the game.

**Format (CODE: loader `0x8005bc48`, query `0x8005d358`, cell search
`0x8005bfe0`, slopes `0x8005cd4c` / `0x800741c0`; DISC: all 26 files parse
to their exact size).**

| Offset | Size | Field |
| --- | --- | --- |
| `0x00` | 3 x i32 + pad | min x, y, z of the collision box (y grows down) |
| `0x10` | 3 x i32 + pad | max x, y, z |
| `0x20` | i32 | floor slope count (a) |
| `0x24` | i32 | ceiling slope count (b) |
| `0x28` | i32 | offset of the slope tables |
| `0x2c` | 160 x 8 | one record per 1024-unit X column from min x: u32 0 in the file (the loader writes the column's data address), i16 cell count, i16 entry count |
| `0x52c` | | the columns' data in order: cells x u16, then entries x 7 bytes; 4-byte aligned before the slope tables |
| offset | (a + b) x 6 | slope normals, 3 x i16 each (4096 = 1): floors, then ceilings |

A **cell** (u16) is a 1024 x 1024 square of its column: low byte the Z cell
counted from min z, high byte the first entry of its stack. Cells are sorted
by Z and binary-searched; a square with no cell has no collision space (the
query answers "outside"). An **entry** (7 bytes) is one layer of floor and
ceiling:

| Byte | Meaning | Evidence |
| --- | --- | --- |
| 0 | floor height in 128-unit steps up from max y | CODE, MEASURED |
| 1 | floor slope: 0 flat, else an index into the floor slope table | CODE, MEASURED |
| 2 | ceiling height, as byte 0 | CODE, MEASURED |
| 3 | ceiling slope, into the ceiling slope table | CODE, MEASURED |
| 4 | floor flags: `0x08` a moving floor, a conveyor: Duke's update `0x800412a4` pushes whoever stands on it along the belt (`0x80041ce8`, below) and an idle Duke rides its height change (`0x80041e70`); `0x10` and `0x20` (LEVEL 5 only, always with `0x08`) the belt's direction: with `0x08`, bits `0x30` 0 +z, `0x10` -z, `0x20` +x, `0x30` -x (D17BT1); `0x01` lets a floor-grab use play (`0x80051970`); `0x02` a trigger floor: a level's own overlay fires a one-shot event when Duke stands on it in a given room (LEVEL 0 rooms 44 and 46 at `0x800cbf84`, LEVEL 2 room 60, LEVEL 8 room 38 at `0x800cb0f8`; a bit of the level flag word `0x800dd878` keeps it from firing again) | CODE (every bit); MEASURED (`0x08`, `0x10`, `0x20` on LEVEL 5, D17BT1) |
| 5 | light: copied into an equal RGB triple to light what stands there (`0x8006d90c`, `0x8008e170`; `0x80` where there is no entry) | CODE |
| 6 | flags: `0x80` the cell is split on a diagonal; bits 5-6 the triangle (0 and 2 split on x = z, 1 and 3 on x + z = 1024); `0x01` the last entry of the stack | CODE |

So collision is on the same grid as the world (1.1, 2.1): 1024 across, 128 in
height, every floor and ceiling a whole 128 step at the cell's reference
corner, optionally sloped by a plane through that corner (the far corner for
triangle 3) with a normal from the tables, and optionally halved on a
diagonal. A cell's stack holds several layers (a bridge over a floor, the
floors of a tower); its layers run from the lowest up, and the query takes,
among the layers of the point's triangle, the first whose ceiling is not
below the point (it skips a layer while the point is above its ceiling). The
player stores the result: `+0x48` the entry, `+0x204` the floor, `+0x208`
the ceiling.

**Checked against the game (MEASURED, `recomp/analysis/d17bt/check.py`).**
Duke put in sampled rooms of each level with `goto`; the reader's query at
his position gives the same entry, floor and ceiling as the game stored, to
the unit, slopes included at 147 of 147
sampled points on 13 levels (0-3, 5-12, 27; the challenge stages 21-26 have
no `.COL` of their own).

**The query, exactly (CODE, `0x8005d358`).** `(point, &ceiling, &floor,
&entry)` returns 2 outside the collision box, 1 where there is no layer for
the point (no cell; in a split cell no entry of its triangle; the point
above every ceiling; or the layer found but the point above its ceiling or
below its floor) and 0 inside a layer. With no layer, floor and ceiling are
the point's own height. One quirk: while it walks up a split cell's stack
it stops at an entry of another triangle, except for triangle 0, which it
does not check (a `blez` on the triangle number). The reader's
`level_trace.py` `query()` follows it to the branch.

**Walls: the segment trace (CODE, MEASURED; D17BT 2026-12-10).** There are
no wall records. Every line the game tests against the level goes through
one routine, `0x80060980(start, end, &depth, &point, &normal, &entry)`:
Duke's movement probes (`0x800774cc`, from the walking query `0x8007926c`),
the actor-and-world segment query `0x8006d980`, sight and blasts (note 588).
Decoded in `recomp/tools/local/level_trace.py`, in the game's own integer
arithmetic:

1. The start must be inside a layer (query 0 above); else the answer is 2,
   "starts in solid", with the start as the point.
2. A cell walk along X and Z: each step runs from the current point to where
   the segment leaves the current cell (the first unit of the next cell,
   cell + 1024 going up, cell - 1 going down) or to the end; the direction
   is taken again each step as end minus current point. A step remembers the
   edge it leaves by (0 low Z, 1 high Z, 2 low X, 3 high X).
3. In each cell (`0x80060774`, `0x8005f748`, `0x8006030c`) the point where
   the segment entered is tested. The cell must exist; in a split cell the
   point's triangle is used, and a step that crosses the diagonal is cut
   there (`0x8005f60c`) and its far part tested against the other
   triangle's layers. The layer is the first of the stack whose ceiling is
   not above the point. **No such layer, or the point below that layer's
   floor, is a wall**: the hit is the entry point with the edge's normal
   (`0x800c3818`: +-4096 on X or Z; the diagonal normals at `0x800c3868`,
   +-2896). Otherwise the step is tested against that layer's floor and
   ceiling planes (`0x8005ff7c`, line-plane `0x800741c0`); the nearer
   crossing is a floor or ceiling hit with the slope's normal.
4. The answer: 0 clear, 1 a hit (point, normal, the layer's entry), 2 the
   start in solid.

So **a wall is a cell edge where the segment, at the height it reaches the
edge, is not inside a layer of the next cell**: a floor higher than the
segment (a step), a ceiling lower than it, or no cell at all. A wall is as
tall as the difference between the two cells' layers, in 128 steps, on the
1024 grid; a split cell adds a diagonal wall. Nothing else stops a line:
the drawn faces never do.

**The decode equals the game's code (MEASURED).**
`recomp/analysis/d17bt/mips.py` is a small R3000 interpreter that runs the
game's own `0x80060980` (and every routine it calls) on a RAM dump of each
level (`dump_ram.py`, local); `compare.py` sends the same random segments
(starts inside layers; long and short, flat, steep and axis-aligned) to it
and to the decoder. Point, normal, entry and answer agree on every one:
42,000 of 42,000 segments on 14 levels (0-12, 27; 3,000 each: 10,899 walls,
3,050 floors, 3,375 ceilings, 18,509 clear, 6,167 starting in solid), once
the clobbered slope bytes above are taken from RAM (without them, 3
LEVEL 8 ceiling hits differ). The unit test
`recomp/tests/local/test_level_trace.py` (a synthetic level: steps, a
missing cell, a low ceiling, floor and ceiling hits) gives the same answers
as the game's code run on the same synthetic file.

**How Duke walks into walls (CODE, MEASURED).** The walking query
`0x8007926c` (note 185 has the call contract) probes a point ahead of Duke:
his position plus his heading times `player+0xb0 x 275 / 4096` (`+0xb0` is
his update rate, D08Z12: 275 units at 4096, 308 at the 4600 of the measured
runs). At that point:

- the query `0x8007765c` must leave at least **880** (`0x370`) between floor
  and ceiling, else answer 1 (no room): a ceiling lower than 880 over the
  floor is a wall for a standing Duke;
- a floor more than **256** above his feet (`player+0x1c4 < -0x100`) is
  always refused (answer 3); a ray from Duke 64 under that floor's top
  (clamped to 0..880 above his feet) only gives the wall's normal for the
  slide (`0x8007961c` projects his velocity along it into `+0x1b4`);
- otherwise a head ray 880 above his feet runs to the point: a hit is a wall
  (3, with the slide);
- else a step up of up to 256 passes unless its floor is too steep
  (`0x80077438`, 4), a drop of more than 256 is a fall (6), smaller steps
  pass (2, 5).

So the original's step height is 256 (two height steps), the headroom 880,
and Duke is stopped when a wall is less than a probe's length ahead.

**Measured in game (MEASURED, `recomp/analysis/d17bt/walk.py`, local).**
Offscreen, Modernized, private settings: Duke put with `goto` at the middle
of a flat cell, facing a neighbor the decoder classes (a step up of 128 to
896, a ceiling 1024 over the floor, no cell), and walked for 100 updates,
on LEVEL 0, 2, 3, 7, 9 and 12 (90 cases). Every edge the rule calls a wall
stopped him (56 of 56: missing cells, steps of 384 to 896), 46 of them
288 to 311 units short of the edge (the probe's 308; the others stopped
earlier, at a side wall or an object on the way), and 45 of the 56 last
recorded hits (`player+0x184`, normal `+0x194`) lie on the edge unit the
decoder gives, with its normal; the others are on the same face a few units
off (Modernized's wall press, D71, and push also call `0x800774cc` and
write the same fields). He crossed 23 of the 31 edges called open (steps of
128 and 256, 1024 ceilings). The 11 other cases were not the level: in 7 the
object probe's contact `player+0x174` was set the update he stopped, at a
door or prop on that edge (the decoder's rays there are clear); 3 started
outside the intended cell (`goto` placed Duke elsewhere); 1 did not repeat
(crossed on a rerun). No case contradicts the rule.

**Conveyors: floor bits `0x08`, `0x10`, `0x20` (CODE, MEASURED; D17BT1).**
In Duke's update `0x800412a4`, at `0x80041ce8`, after the per-update checks
(`player+0x22c` zero, the room's flag `0x80` clear, bit 31 of the level flag
word `0x800dd878` clear), the code loads his entry (`+0x48`), and when its
byte 4 has `0x08` moves him by `k = (frame step 0x800d21fc x 13981) >> 12`
(34 units an update at the usual step of 10) along the direction the bits
`0x30` give: 0 +z, `0x10` -z, `0x20` +x, `0x30` -x; then the floor query
runs again at his new position. So `0x08` is a conveyor belt and `0x10` /
`0x20` its direction. Only LEVEL 5 (OBEY OR DIE) has them: three belts of
two cells across, 56 entries `0x08` (+z, x -63488..-61440, z 3072..31744),
31 entries `0x18` (-z, x -52224..-50176, z -22528..-7168), 28 entries `0x38`
(-x, z 0..2048, x -44032..-29696); `0x28` (+x) is never used. LEVEL 5's
overlay drives the belts through bit 31 of `0x800dd878`: one path sets it and
calls `0x9ae10`, another clears it and calls `0x9ae54`, both changing an
object's state byte `+0x35` and playing a sound, a switch (a third path also
clears it). At the level's start the bit is set (`0x80000001` in play): the
belts stand still. That this switch is the conveyor power slot of note 519
(D08A43) is an inference from the level, not traced. Measured offscreen
(`recomp/analysis/d17bt1/gate.py`, local): Duke idle on each belt did not
move with the bit set; with it cleared in a lab run he moved +1088 z, -1122
z and -1156 x in about 65 frames (32 updates of 34), and stood still on a
plain floor. Found by a static search of the main executable and
LEVEL05.OVR for every load of a record's byte 4 followed by a test of
`0x10` or `0x20` (`recomp/analysis/d17bt1/scan.py`, local): two hits, this
one and `0x80068968`, which reads another record (a halfword at `+6`, words
at `+8` and `+0xc`, not a 7-byte entry).

**The collision view (D17BT1).** The developer console command `collision`
(Modernized, Polymorph; `collision on|off|walls|floors`, not saved, no
binding) draws this section in game: a red fence on every cell edge the
walking rule above stops Duke at (orange where only the headroom does),
each floor's outline by height, the floor flags as crosses (trigger
magenta, conveyor cyan, `0x10` orange, `0x20` white) and the probe's last
hit (`player+0x184`, normal `+0x194`) as a yellow cross. Its decode
(`src/ttk/collision_view.h`) equals the reader's at every point sampled on
every level (`tests/local/test_collision_view.py`), and its wall rule gives
D17BT's prediction in 89 of 90 measured walks (the other started outside
its cell); every one of the 50 edges it calls a wall stopped Duke.

- **Object collision is a different thing, and it is known** (D61B, [note
  561](561-d61b-hidden-levels.md), True Grit's totem poles). A placed object
  collides through its model's mesh header, which is at once the drawn mesh
  and a list of collision boxes: object `+0x44` points to the mesh; header
  `+4`'s low byte is the box count; the boxes start at `+8` (min x, y, z, an
  across radius, max x, y, z, a corner radius). Shipped props use up to 3
  boxes. `hidden_level_look.cpp` `totem_collision()` gives each totem pole
  four boxes from its hexagonal geometry. Measured there: Duke stops at the
  nearest face plus his own radius (about 370), and changing the across
  radius had no effect.
- These boxes are for objects (props, crates, totems) only. They tell nothing
  about the rooms' floors and walls, which come from `.COL`.

Consequence: every render fix leaves collision as it was. A face added to
close a hole stops nothing. Removing a face does not open a passage. A
change that moves where a surface **appears** must keep it where Duke
**stands** or is stopped.

## 1.10 Water boxes (24 bytes)

From room `+0x3C`, count `+0x31` (NOTE 401, CODE `water_pocket.cpp`): +0
halfword flags (bit 0: no surface drawn), +4 material, +8 x0, y0, z0, -, x1,
y1, z1 (s16, room-relative). MEASURED: 585 campaign boxes, every one with
both heights on the 128 grid.

---

# Part 2 - The conventions (MEASURED)

## 2.1 The grid

- **Room origins are on the grid.** x and z on 1024, y on 128: 790 of 790
  campaign rooms, and every room of the bosses, challenge stages, arenas and
  indices 4, 14 and 30. The exceptions are in unfinished content only:
  index 13 (Modern 4) has 8 of 48 origins 1 or 2 units off (for example
  room 1 at z 1, room 10 at x 10239), and index 31 (SOUND TEST) 13 of 16,
  1 to 4 units off. The shipped levels never do this. The y origin is on
  1024 in 64% of rooms (504); the rest sit at 128 steps (512 in 79 rooms,
  256 in 46, 768 in 42, ...).
- **Room boxes are whole cells:** every box size is a multiple of 1024 in x
  and z and of 128 in height (790 of 790). In 401 rooms the box equals the
  vertex extent; in the other 389 the box is larger (sky rooms, rooms whose
  box reaches up for a portal).
- **Every vertex is on the grid** by its encoding (1.6). Off-grid geometry
  cannot be written in this format, except by a new origin, and origins are
  on the grid too. The only off-grid numbers in the campaign are four
  horizontal portal pairs (1.4).
- Room sizes: 2 cells is the most common width in both x (20%) and z (19%),
  then 4, 6, 5, 3, 8. Up to 29 cells. Heights: 2048 is the most common box
  height (21%), then 3072, 4096, 6144, 5120, then many 128-step values
  (2176, 2304, 1536, 1920, 2560).

## 2.2 One tile per cell

The level is tiled, not modeled:

- **Floors and ceilings** (flat faces): 43832 of 43833 are exactly one cell,
  1024 x 1024 (one is 1024 x 2048).
- **Slopes**: 17973 of 17977 cover exactly one cell in plan.
- **Walls**: 70638 of 70675 lie within one cell across. 68109 (96%) are 1024
  wide; 2529 (4%) are diagonal and run corner to corner of one cell (1024 by
  1024 in plan, 1448 long); 37 are 2048 wide.
- **Wall heights**: 76% are a full 1024. The rest are 128-step parts: 512
  (5%), 256, 128, 384, 768, 896, 640, and a few taller than a cell (1152 to
  2176, 3% together).

So every face of the world is one grid cell or a part of one, and every
corner lies on the cell grid. A large surface is many tiles.

## 2.3 Texel density

The world textures are 32 or 64 texels per cell:

- Texture rectangles: 31 x 31 (18%), 30 x 31, 31 x 30, 30 x 30 (together 44%)
  for 32-texel tiles; 63 x 63, 62 x 63, 63 x 62, 62 x 62 (19%) for 64-texel
  tiles. The tiles are painted one or two texels in from the 32/64 edge so
  that filtering does not bleed the neighbor.
- Along a face edge: 31 or 30 texels per 1024 in 50% of quads, 63 or 62 in
  21%; the rest are other crops (22, 54, 59, 61, 47, 40 ...).
- A wall shorter than a cell shows a **crop** of its tile at the same
  density, not a squashed tile: a 512 wall shows 15-16 texels of a 32 tile
  (or 31-32 of a 64), a 256 wall 7-8, a 128 wall 3-4. Walls taller than a
  cell stretch a tile (1280 high with 31 texels: 278 faces).

## 2.4 Slopes, ramps and roofs

- Slopes run along one axis: along z in 41%, x in 33%. The rest (26%) fall
  across both axes, which are mostly triangles at hips, corners and rock.
- Rise per cell (height change over 1024 across), all faces: 256 (18%), 128
  (16%), 512 (14%), 1024 (10%, 45 degrees), 384, 640, 768, 896. **74% are a
  multiple of 128.** The others are the steepest-direction values of
  two-axis slopes (181 = 128 x sqrt 2, 362, 286 = 128 x sqrt 5, ...): each
  axis of those still steps by 128 (gradients (128, 128), (128, 256),
  (256, 512)); among quads the only finer one is (64, 64), 11 faces.
- Roofs (upper half of the room) favor 256, 512, 128 and 1024; floors and
  ramps (lower half) favor 128 and 256.

## 2.5 Gables and ridges

The survey walks slope chains: from a ridge line, face by face down each
side, one cell a step, one pitch per chain. In the campaign it finds 496
one-cell ridges (rock, small peaks) and the multi-cell roofs below. Rooms
with roofs, by width parity:

**Even span, sharp ridge on the center line:**

| Level | Room | Span | Sides | Pitch |
| --- | --- | --- | --- | --- |
| RESISTANCE IS FEUDAL | 3 | 6 | 3 / 3 | 512 |
| RESISTANCE IS FEUDAL | 37 | 4 x 4 | 2 / 2 both ways (a pyramid) | 512 |
| HOG HEAVEN | 8 | 10 | 5 / 5 | 512 |
| LET THE GAMES BEGIN | 2 | 6 | 3 / 3 | 768 |
| LET THE GAMES BEGIN | 30 | 4 within 11 | 2 / 2 | 1024 |
| TIME TO KILL | 45 | 4 within 6 | 2 / 2 | 256 |

**Odd span, a flat crown one cell wide on the center cell:**

| Level | Room | Span | Sides | Pitch |
| --- | --- | --- | --- | --- |
| RESISTANCE IS FEUDAL | 11 | 11 | 5 / 1 / 5 | 640 |
| RESISTANCE IS FEUDAL | 30 | 7 | 3 / 1 / 3 | 512 |
| RESISTANCE IS FEUDAL | 31 | 7 | 3 / 1 / 3 | 512 |

Wider flat crowns (2 to 4 cells) appear over sloped hall sides: MINER 69ER
45, 47 and 51 (2 / 4 / 2 at 1024), PIG FACTORY 62 (2 / 2 / 2 at 256).

**The one exception:** HOG HEAVEN room 7, 9 cells, a sharp ridge with 4 / 5
at 512, eaves 512 apart, the short side's eave open to the sky. It is the
D17BQ defect, and it is the only multi-cell gable in the campaign with
unequal sides under one pitch over a room-wide span. Room 8 next door
carries the same roof over 10 cells, correctly centered. D17BQ's rebuild
(4 / 1 / 4, flat crown) is the game's own odd-span answer as used in
RESISTANCE IS FEUDAL.

Asymmetric roofs at pitch 128 (GOLD AND GUNS 4, 31, 55; MINER 69ER 21, 25)
are cave and rock ceilings, built to the terrain, not to a room's center.

Rule: a ridge sits on a grid line. On an even span it is the center line.
On an odd span the center is a cell center, which the grid cannot hold, so
the game uses a flat crown one cell wide (or wider) on the center cell.

## 2.6 Heights and floors

- Flat faces (floors and ceilings) are at a height on 1024 relative to the
  room origin in 52% of cases, on 512 in 12%, and at other 128 steps in the
  rest.
- The spread between a room's highest and lowest flat face is 2048 in 27% of
  rooms (a 2048 room: floor and ceiling), then 3072, 1536, 2176, 4096.
- Duke needs 0x500 (1280) clear above a floor to stand and 0x370 (880)
  crouched (NOTE 185, 559). A floor step under 300 is walked; the steepest
  floor treated as floor is 63 degrees from up (NOTE 612).

## 2.7 How rooms meet

- Rooms are joined only by portals, and a portal is the same rectangle in
  both rooms (1.4).
- The wall faces around an opening belong to each room separately. 8695
  edges in the campaign are shared by faces of two rooms (the seams of
  openings); the rest belong to one room.
- Rooms overlap where one sits on another (a hatch): the upper room's floor
  slab and the lower room's top share the overlap, and the horizontal portal
  sits inside it (1.4).
- Within a room, edges used by one face only (1120 to 2672 a level) are
  openings, portal rims and piece borders. Corners lying on another face's
  edge (T-junctions; 15 to 334 a level, RESISTANCE IS FEUDAL highest) exist
  in the original: do not take one as a defect by itself.

## 2.8 Known original defects (for comparison)

| Case | What | Handled by |
| --- | --- | --- |
| HOG HEAVEN room 7 | Off-center gable, sky strip at the short eave | D17BQ, note 615 (rebuilt 4 / 1 / 4) |
| FAMILY JEWELS room 3 | A stray GT3 fin (record `0x8018dd5c`, entry 415) | D17BS, note 616 (left out) |
| GOLD AND GUNS room 16 | One missing roof cell | D17BP, note 550 (cap) |
| PIG FACTORY room 26 | Two missing roof tiles | D66C (copied tiles) |
| PIG FACTORY room 24 | A gap that is a real passage (grate to room 48) | D22H5: left open |
| FAMILY JEWELS room 22 | Coplanar duplicate panels (144 pairs on 10 levels) | D17AV, note 351 |
| GOLD AND GUNS entry 1782 | A texture laid slanted | D57, note 556 |
| Collision of LEVEL 0, 7, 8, 11 | The last ceiling slope's Z is overwritten in play by the next load buffer (1.9): 1, 4, 19 and 1 ceilings tilt otherwise than in the file | D17BT: documented, left as is |
| Challenge 1 (level 21) room 0 | Two passages (x +-10240) whose sloped ceilings start 256 under the wall's lower edge, with no lintel face between: a black strip over each opening | D17BU (ceiling's front corners drawn two steps up, `stray_faces.h`) |
| Level 26 rooms 3 and 8, gate pillars | The upper boxes end 128 above their ledge: a slot to the sky in four places | D17CR, note 731 (lower corners drawn on the ledge) |
| Grilles meeting walls (levels 2, 7, 21) | No face over the slab's thickness where a see-through grille meets a wall (99 bands) | D17BW, note 625 (closed in the wall's stone at load) |
| MOLOCH THE GATEKEEPER room 6, north rim | Seven ceiling cells at y -3072 missing between the row's two end tiles (open in the collision too) | D17CI, note 671 (filled with the end tile, `ceiling_strips`) |
| MOLOCH THE GATEKEEPER room 6, dais | The tub under the grille dais is single-sided and mostly faces away from a viewer above the grille: its far side culls away | D17CI, note 671 (drawn two-sided) |

---

# Part 3 - Checklist for a geometry fix

Before:

1. **Identify the face.** Do not guess from a screenshot: project the room's
   faces with the camera's matrix over the shot, or read the record from the
   dump (D17BS method, note 616). Record the level, room, piece, face record
   address, corners and texture entry.
2. **Classify it** (memory "Fix the system, not the level"): a system defect
   (renderer, near clip, seams) is fixed game-wide; a defect of the level
   data is fixed in that place only.
3. **Compare with the game's own convention** (Part 2): is the original a
   defect, or a design the camera never showed? Look for the same structure
   elsewhere in the level and in other levels (`levelNN.json`).
4. **Check collision.** Walk, swim and jump through the spot. Render fixes
   do not move collision (1.9). To know beforehand where Duke stands and is
   stopped, ask the collision itself: `level_collision.py --at` for the
   layers, `level_trace.py` for a line (a wall is a cell edge where the next
   cell has no layer at that height; Duke steps up at most 256 and needs 880
   of headroom).

The fix:

5. **Stay on the grid.** Every new corner at origin + whole cells in x/z
   (1024) and whole steps in height (128). No new origin, no fractional
   value, no free-form host geometry.
6. **Use the world format**: GT3/GT4 records, corner order 0 1 3 2, one tile
   per cell (a face within one cell; walls 1024 wide, partial heights in 128
   steps), single-sided with the neighbors' winding, flags 0.
7. **Reuse the level's own textures**: an existing entry of that level with
   the same page and palette, laid like its neighbor (same orientation),
   cropped, not squashed, on a partial wall.
8. **Reuse the painted colors** of the face being replaced or of its
   neighbors at shared corners, so the light gradient continues. Keep the
   light byte and phase (1.6) if the source vertex had them.
9. **Touch one room.** Keep the change in the room it belongs to and drawn
   with that room (host visibility), so it appears and disappears with it.
10. **Follow the shape conventions**: ridges on grid lines; odd spans with a
    flat crown; pitches in 128 steps; portals the same on both sides.

After:

11. **Modernized only.** Vanilla draws the original data unchanged; check the
    trace is silent there.
12. **Classic renderer**: host-side fixes are drawn by the Polymorph path;
    state in the note what Classic shows.
13. **Never edit the level's own memory** in a way a savestate or the game's
    code would see, unless the job decides so (D17BS weighed and rejected
    it).
14. **Before/after shots** from the reporting view and from both sides of the
    change, at 180 Hz, into `research/before-after/<job>/` (local).
15. **Regressions**: rerun the other levels that use the same builder (D17BP
    caps, D66C tiles, D17BQ reshape) and confirm their traces and shots are
    unchanged.
16. **Developer switch** to turn the fix off (`DNTTK_...=0`) and a trace line
    naming the level, room and change.

---

# Part 4 - Every level

Columns: rooms; pieces; faces; GT3 share; walls / flats / slopes as % of
faces; full-height (1024) share of walls; diagonal walls; the three most
common slope rises per cell; texture entries used; widest room in cells;
multi-cell roofs (2.5); edges used by one face; T-junctions.

| Index | Name | Rooms | Pieces | Faces | GT3 | W/F/S % | 1024 walls | Diag. | Rises | Entries | Widest | Roofs | Open edges | T-j. |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | TIME TO KILL | 84 | 283 | 12484 | 4% | 57/36/7 | 62% | 0 | 512, 256, 128 | 2357 | 18 | 39 | 2458 | 127 |
| 1 | DUKE HILL | 78 | 193 | 8257 | 1% | 55/43/2 | 78% | 4 | 512, 256, 384 | 1228 | 15 | 0 | 2417 | 114 |
| 2 | MINER 69ER | 70 | 242 | 12027 | 24% | 49/21/30 | 77% | 229 | 128, 256, 1024 | 1808 | 29 | 44 | 1535 | 46 |
| 3 | GOLD AND GUNS | 72 | 241 | 12457 | 26% | 44/22/34 | 77% | 124 | 128, 256, 181 | 2207 | 21 | 55 | 1630 | 15 |
| 5 | OBEY OR DIE | 77 | 300 | 12326 | 3% | 60/37/4 | 84% | 72 | 256, 128, 1024 | 1529 | 16 | 0 | 2463 | 96 |
| 6 | FAMILY JEWELS | 58 | 301 | 13440 | 18% | 54/22/24 | 72% | 416 | 512, 1024, 256 | 3159 | 29 | 32 | 2672 | 140 |
| 7 | RESISTANCE IS FEUDAL | 40 | 247 | 10700 | 6% | 52/32/16 | 62% | 579 | 512, 640, 256 | 1875 | 26 | 13 | 1728 | 334 |
| 8 | HOLY TERROR | 64 | 245 | 10603 | 3% | 53/39/7 | 81% | 30 | 1024, 768, 128 | 1616 | 14 | 4 | 1756 | 88 |
| 9 | PIG FACTORY | 76 | 240 | 10232 | 8% | 53/36/11 | 74% | 534 | 256, 384, 512 | 2542 | 17 | 13 | 2119 | 50 |
| 10 | HOG HEAVEN | 48 | 233 | 9878 | 3% | 55/39/6 | 90% | 28 | 512, 1024, 768 | 1370 | 21 | 5 | 1695 | 55 |
| 11 | LET THE GAMES BEGIN | 58 | 235 | 10275 | 4% | 55/39/6 | 74% | 84 | 256, 768, 1024 | 1936 | 21 | 15 | 2157 | 121 |
| 12 | BLOOD BATHS | 65 | 220 | 9839 | 6% | 54/38/7 | 87% | 429 | 256, 362, 128 | 1326 | 16 | 6 | 1120 | 25 |
| 27 | THE REAPER | 4 | 62 | 2619 | 9% | 45/54/2 | 93% | 304 | 128, 512, 181 | 383 | 19 | 0 | 423 | 0 |
| 28 | WING'ED DEATH | 3 | 111 | 3847 | 2% | 48/50/2 | 62% | 0 | 1024, 128, 181 | 313 | 30 | 0 | 752 | 30 |
| 29 | MOLOCH THE GATEKEEPER | 7 | 52 | 2313 | 16% | 35/37/28 | 74% | 151 | 1024, 724, 256 | 918 | 31 | 2 | 242 | 8 |
| 4 | XXX (True Grit, hidden) | 49 | 253 | 12237 | 30% | 44/24/32 | 69% | 583 | 128, 181, 256 | 3002 | 27 | 97 | 1515 | 65 |
| 13 | XXX (Modern 4, hidden) | 48 | 250 | 10416 | 5% | 55/35/9 | 91% | 385 | 1024, 128, 724 | 2621 | 29 | 10 | 1400 | 21 |
| 14 | ANIMATION TEST LEVEL | 5 | 89 | 3535 | 4% | 47/49/3 | 67% | 0 | 512, 128, 384 | 181 | 21 | 0 | 700 | 74 |
| 15 | MESA | 16 | 38 | 1900 | 8% | 45/43/12 | 75% | 124 | 1024, 384, 1448 | 386 | 20 | 0 | 440 | 0 |
| 16 | CASTLE | 38 | 82 | 3458 | 6% | 56/36/9 | 73% | 120 | 256, 128, 1024 | 539 | 13 | 0 | 1152 | 8 |
| 17 | DUNGEON | 22 | 58 | 2499 | 16% | 46/54/0 | 92% | 511 | 1024 | 368 | 18 | 0 | 522 | 14 |
| 18 | COLISEUM | 21 | 102 | 4101 | 5% | 56/43/1 | 68% | 172 | 256, 1024, 128 | 732 | 22 | 0 | 1011 | 52 |
| 19 | WAREHOUSE | 10 | 94 | 3868 | 1% | 56/42/2 | 55% | 0 | 256, 512 | 705 | 22 | 0 | 1432 | 200 |
| 20 | FACTORY | 9 | 58 | 2642 | 0% | 52/48/0 | 75% | 0 | 256 | 368 | 11 | 0 | 337 | 64 |
| 30 | (empty) | 1 | 4 | 189 | 0% | 55/23/22 | 96% | 0 | 256, 512 | 145 | 34 | 0 | 116 | 0 |
| 31 | SOUND TEST | 16 | 207 | 7628 | 0% | 50/50/0 | 100% | 0 | - | 24 | 26 | 0 | 556 | 0 |

The challenge stages are the arenas' geometry: 21 = 19 (WAREHOUSE), 22 = 15
(MESA), 23 = 16 (CASTLE), 24 = 17 (DUNGEON), 25 = 20 (FACTORY), 26 = 18
(COLISEUM); every survey figure is identical in each pair.

The "Roofs" column counts every two-sided ridge in the upper half of a room
with a side of 2 cells or more, or a flat crown. Index 4 (97) and 3 (55) are
cave levels, whose rock ceilings form many small ridges. The open-edge and
T-junction counts are of the original data; they are not a list of defects.

Level character, from the table: DUKE HILL, OBEY OR DIE, HOLY TERROR and HOG
HEAVEN are rectilinear (2-7% slopes, few triangles); MINER 69ER, GOLD AND
GUNS and FAMILY JEWELS are terrain levels (24-34% slopes, 18-26% triangles);
RESISTANCE IS FEUDAL and PIG FACTORY have the most 45-degree walls (579, 534).

---

# Part 5 - Unknowns

- `.COL` (1.9): how collision cells relate to rooms (the entries carry no
  room number; byte 5 is light, not a room; the trigger floors' overlays
  test Duke's room separately). Settled in D17BT: the wall rule (1.9, the
  segment trace) and bit `0x02` (trigger floors); in D17BT1: bits `0x10`
  and `0x20`, a conveyor's direction (1.9, Conveyors).
- Room `+0x33`, `+0x44`; room flag 0x1 (and the load-time 0x40 and top bits);
  portal flag 0x1.
- Piece header `+0x0A` and `+0x12`.
- What the load sets the vertex light bit 4 from (not the file's top 3 phase
  bits).
- The GT3 record's fourth byte.
- `TEXPOS.DAT` and `DBxxLP.BIN`.
- Whether a texture's orientation on walls follows a rule: corner 0 is on the
  wall's top in 35% of full wall tiles and at the bottom in 65%, so it varies
  by entry.

When a job settles one of these, add it here with its evidence.
