#!/usr/bin/env python3
"""D45B: HOG HEAVEN's forecourt, laid out from the owned disc (Python standard library only).

HOG HEAVEN ends in a corridor whose last room (43) opens on a stair landing
over nothing. This tool lays out the court that now stands round it, in the
game's world-piece format, by replaying faces of the level's own rooms, each
with its texture entry, flags, corner order and paint (LEVEL10.BIN):

- the far wall: room 39's column wall with the gold doors' doorway (z -14336),
  turned to face the corridor and carried on its column rhythm to 12 cells;
- the side walls: room 39's niche arcade (x -22528);
- the back walls either side of the corridor: the column wall's plain and
  column cells;
- the floor: room 39's cobbles, 1024 below the landing's foot;
- risers from every landing edge down to the court (room 39's plinth and
  block tiles);
- the landing's porch ceiling: its 2 x 2 hole closed by a 384-deep recess,
  cornice tiles round coffers from the baths (room 18).

Every corner is on the room's grid (x and z in 1024 cells, y in 128 steps
from room 43's origin, note 617). The props the court takes are placed by hand
(hog_forecourt.h).

Pack "TTKCORT1" (little endian): u32 version 1, u32 pieces, u32 faces, then per
face u8 piece, u8 corners (3 or 4), 4 x i8 x (1024 cells), 4 x u8 y (128 steps),
4 x i8 z, i16 texture entry, u16 flags, 4 x u32 paint, all from room 43's origin.
Retail-derived: build output only, never committed. Loaded by
src/ttk/hog_forecourt.cpp; without it the level keeps its original end.
"""
import argparse
import struct
import sys
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from disc_lab import Disc  # noqa: E402

ROOT = HERE.parents[1]
LEVEL, SIZE = '/D1/DB10/LEVEL10.BIN;1', 221368
TABLE = 0x11b4          # its room table, 88 bytes a room
# Room -> where its pieces stand in the file, in the game's order.
PIECES = {
    18: (0x17508, 0x179b4, 0x17c60, 0x18074, 0x182d0, 0x186d4, 0x189f0, 0x18d84,
         0x19030, 0x1943c, 0x19698, 0x19b4c, 0x19df8, 0x1a184, 0x1a430, 0x1a854),
    39: (0x28164, 0x284f0, 0x28874, 0x28bc8),
    43: (0x2c368, 0x2c7e0, 0x2cc30, 0x2cfac),
}

ROOM = 43
ORG = (-113664, -3456, -30720)          # room 43's origin (its box as built is checked at run time)
MOUTH_X = -105472                        # the corridor's mouth
FAR_X = -117760                          # the far wall: 12 cells past the mouth, as LET THE GAMES BEGIN's court
Z_LO, Z_HI = -31744, -19456              # the court's sides: 12 cells round the corridor's axis z -25600
EAST_X = MOUTH_X                         # the back walls stand in the corridor's end plane
COURT_Y = 1024                           # the court floor: 1024 below the landing's foot (y 0)
SRC_FLOOR = 0                            # room 39's floor
CELL, STEP = 1024, 128
HOLE = (-110592, -108544, -26624, -24576)   # the porch ceiling's open 2 x 2 cells at y -3072
RING_Y, RECESS_Y = -3072, -3456
CORNER_BUDGET = 250


def faces_of(data, room):
    """A room's faces in level coordinates (the formats: documentation/617)."""
    org, out = struct.unpack_from('<3i', data, TABLE + 88 * room), []
    for at in PIECES[room]:
        count, faces = struct.unpack_from('<H', data, at + 0x14)[0], struct.unpack_from('<I', data, at + 0x18)[0]
        if not 0 < count < 256 or not 0x1c + 8 * count <= faces < 0x1000:
            raise SystemExit(f'{LEVEL}: no piece of room {room} at {at:#x}')
        corners = []
        for k in range(count):
            word, paint = struct.unpack_from('<II', data, at + 0x1c + 8 * k)
            step = [(word & 0xff) << 10, (word >> 8 & 0xff) << 7, (word >> 16 & 0xff) << 10]
            corners.append((tuple(o + (s - 0x10000 if s >= 0x8000 else s) for o, s in zip(org, (s & 0xffff for s in step))), paint & 0xffffff))
        cur = at + faces
        while True:
            head = struct.unpack_from('<I', data, cur)[0]
            cur += 4
            if head & 0xffff not in (0x60, 0x61):
                break
            n = 3 + (head & 1)
            for _ in range(head >> 16):
                word, tex, flags = struct.unpack_from('<IhH', data, cur)
                cur += 8
                cs = [corners[word >> 8 * k & 0xff] for k in range(n)]
                out.append(dict(n=n, tex=tex, flags=flags, pos=[c[0] for c in cs], rgb=[c[1] for c in cs]))
    return out


def kind(f):
    xs, ys, zs = zip(*f['pos'])
    if min(ys) == max(ys):
        return 'flat'
    if min(xs) == max(xs):
        return 'wallx'
    if min(zs) == max(zs):
        return 'wallz'
    return 'slope'


def box(f):
    xs, ys, zs = zip(*f['pos'])
    return min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)


# Proper turns about y (they keep a face's winding): x' = a*x + b*z, z' = c*x + d*z.
TURNS = {0: (1, 0, 0, 1), 90: (0, 1, -1, 0), 180: (-1, 0, 0, -1), 270: (0, -1, 1, 0)}


def turned(f, turn):
    a, b, c, d = TURNS[turn]
    return [(a * x + b * z, y, c * x + d * z) for x, y, z in f['pos']]


def place(f, turn, target, ymap=None):
    """f turned, then moved so its box fills `target` (x0, x1, z0, z1); y by ymap(y) or kept."""
    pts = turned(f, turn)
    xs, _, zs = zip(*pts)
    x0, x1, z0, z1 = target
    sx = (x1 - x0) / (max(xs) - min(xs)) if max(xs) != min(xs) else 0
    sz = (z1 - z0) / (max(zs) - min(zs)) if max(zs) != min(zs) else 0
    out = []
    for x, y, z in pts:
        nx = x0 + (x - min(xs)) * sx if sx else x0
        nz = z0 + (z - min(zs)) * sz if sz else z0
        out.append((round(nx), ymap(y) if ymap else y, round(nz)))
    return out


def turn_for(src_normal, dst_normal):
    for t, (a, b, c, d) in TURNS.items():
        nx, nz = src_normal
        if (a * nx + b * nz, c * nx + d * nz) == dst_normal:
            return t
    raise ValueError


def wall_normal(f, room_inside):
    """The way a wall faces: toward its room (a point inside)."""
    x0, x1, _, _, z0, z1 = box(f)
    if x0 == x1:
        return (1, 0) if room_inside[0] > x0 else (-1, 0)
    return (0, 1) if room_inside[1] > z0 else (0, -1)


class Court:
    def __init__(self):
        self.faces = []      # (group, n, pos[4], tex, flags, rgb[4])

    def add(self, group, f, pos, rgb=None):
        for x, y, z in pos:
            assert (x - ORG[0]) % CELL == 0 and (z - ORG[2]) % CELL == 0 and (y - ORG[1]) % STEP == 0, (pos, f['tex'])
            assert 0 <= (y - ORG[1]) // STEP <= 255 and -32 <= (x - ORG[0]) // CELL < 32 and -32 <= (z - ORG[2]) // CELL < 32
        self.faces.append((group, f['n'], pos, f['tex'], f['flags'], rgb or f['rgb']))


def ymove(dy):
    return lambda y: y + dy


def ystretch(src0, src1, dst0, dst1):
    return lambda y: round(dst0 + (y - src0) * (dst1 - dst0) / (src1 - src0))


def build(data):
    if len(data) != SIZE or struct.unpack_from('<3i', data, TABLE + 88 * ROOM) != ORG:
        raise SystemExit(f'{LEVEL}: not as expected on this disc')
    r39, r43, r18 = faces_of(data, 39), faces_of(data, 43), faces_of(data, 18)
    court = Court()
    inside39 = (-25600, -7000)

    # --- The far wall: room 39's column wall (z -14336, facing +z), turned to face +x. ---
    wall = [f for f in r39 if kind(f) == 'wallz' and f['pos'][0][2] == -14336]
    by_cell = defaultdict(list)
    for f in wall:
        by_cell[(box(f)[0] + 28672) // CELL].append(f)
    t = turn_for((0, 1), (1, 0))
    # Cells -3..8 of the source's column rhythm (columns every 3 cells at 1, 4):
    # the source's own cells 0..5 in the middle, its plain cells 0 and 5 and
    # column cell 1 repeated on either side.
    for i in range(-3, 9):
        src = i if 0 <= i <= 5 else (1 if i % 3 == 1 else 0 if i % 3 == 0 else 5)
        # turned +z -> +x, the source's x runs along -z; cell i's span on the far wall:
        zc1 = -25600 + 3 * CELL - i * CELL      # the door's middle (source x -25600) on the corridor's axis
        for f in by_cell[src]:
            court.add('far', f, place(f, t, (FAR_X, FAR_X, zc1 - CELL, zc1), ymove(COURT_Y - SRC_FLOOR)))
    # The doorway's alcove (1 cell deep behind the wall), its floor and lintel
    # soffit, and a back face where the source opens on its portal.
    for f in r39:
        x0, x1, y0, y1, z0, z1 = box(f)
        if z1 <= -14336 and z0 >= -15360 and x0 >= -26624 and x1 <= -24576 and kind(f) != 'wallz':
            pts = turned(f, t)
            # source x -25600, z -14336 -> FAR_X, -25600
            pts = [(x + FAR_X + 14336, y + COURT_Y - SRC_FLOOR, z - 25600 - 25600) for x, y, z in pts]
            court.add('far', f, pts)
    back = next(f for f in r39 if f['tex'] == 83 and kind(f) == 'wallz')     # a plain block, 1024 x 1024
    for zc in (-26624, -25600):
        for yb in (0, -1024):
            court.add('far', back, place(back, t, (FAR_X - CELL, FAR_X - CELL, zc, zc + CELL),
                                         ystretch(box(back)[3], box(back)[2], COURT_Y + yb, COURT_Y + yb - CELL)))

    # --- The side walls: room 39's niche arcade (x -22528, facing -x), two cells repeating. ---
    arcade = [f for f in r39 if kind(f) == 'wallx' and f['pos'][0][0] == -22528 and -10240 <= box(f)[4] < -8192]
    pair = defaultdict(list)
    for f in arcade:
        pair[(box(f)[4] + 10240) // CELL].append(f)
    for side, normal in ((Z_LO, (0, 1)), (Z_HI, (0, -1))):
        t2 = turn_for((-1, 0), normal)
        for j in range((EAST_X - FAR_X) // CELL):
            for f in pair[j % 2]:
                x0 = FAR_X + j * CELL
                court.add('side', f, place(f, t2, (x0, x0 + CELL, side, side), ymove(COURT_Y - SRC_FLOOR)))

    # --- The back walls (x -105472, facing -x) either side of the corridor: plain and column cells. ---
    t3 = turn_for((0, 1), (-1, 0))
    for z0 in list(range(Z_LO, -26624, CELL)) + list(range(-24576, Z_HI, CELL)):
        k = (z0 - Z_LO) // CELL
        src = 1 if k % 3 == 1 else 0 if k % 3 == 0 else 5
        for f in by_cell[src]:
            court.add('back', f, place(f, t3, (EAST_X, EAST_X, z0, z0 + CELL), ymove(COURT_Y - SRC_FLOOR)))

    # --- The landing's top surfaces, by cell: what the court's floor and risers go round. ---
    top = {}
    for f in r43:
        x0, x1, y0, y1, z0, z1 = box(f)
        if kind(f) != 'flat' or y0 <= RING_Y or x0 < ORG[0] or x1 > MOUTH_X:
            continue
        (ax, ay, az), (bx, by, bz), (cx, cy, cz) = f['pos'][:3]
        up = (bz - az) * (cx - ax) - (bx - ax) * (cz - az)      # y of (b-a) x (c-a): > 0 faces up (note 617 winding)
        if up <= 0:
            continue
        for gx in range(x0, x1, CELL):
            for gz in range(z0, z1, CELL):
                top[(gx, gz)] = min(top.get((gx, gz), y0), y0)

    # --- The floor: room 39's cobbles cell by cell, round the landing. ---
    floor39 = {}
    for f in r39:
        x0, x1, y0, y1, z0, z1 = box(f)
        if kind(f) == 'flat' and y0 == SRC_FLOOR and x1 - x0 == CELL and z1 - z0 == CELL and z0 >= -14336:
            floor39[((x0 + 28672) // CELL, (z0 + 14336) // CELL)] = f
    for gx in range(FAR_X, EAST_X, CELL):
        for gz in range(Z_LO, Z_HI, CELL):
            if (gx, gz) in top:
                continue
            i, k = (gx - FAR_X) // CELL, (gz - Z_LO) // CELL
            f = floor39.get((k % 6, i % 14)) or floor39[(0, 0)]
            court.add('floor', f, place(f, 90, (gx, gx + CELL, gz, gz + CELL), ymove(COURT_Y - SRC_FLOOR)))

    # --- Risers: every landing edge over the court goes down to its floor. ---
    plinth = next(f for f in r39 if f['tex'] == 1155)           # x -28672, facing +x, y 0..-1024
    block = next(f for f in r39 if f['tex'] == 83 and kind(f) == 'wallz')
    for (gx, gz), h in top.items():
        for (dx, dz), normal in (((-1, 0), (-1, 0)), ((1, 0), (1, 0)), ((0, -1), (0, -1)), ((0, 1), (0, 1))):
            n = (gx + dx * CELL, gz + dz * CELL)
            if n in top or not (FAR_X <= n[0] < EAST_X and Z_LO <= n[1] < Z_HI):
                continue
            if dx:
                ex = gx if dx < 0 else gx + CELL
                span = (ex, ex, gz, gz + CELL)
            else:
                ez = gz if dz < 0 else gz + CELL
                span = (gx, gx + CELL, ez, ez)
            # plinth row from the court floor up 1024, then blocks to the landing's top
            y = COURT_Y
            src, src_normal = plinth, (1, 0)
            while y > h:
                rise = min(CELL, y - h)
                court.add('riser', src, place(src, turn_for(src_normal, normal), span,
                                              ystretch(box(src)[3], box(src)[2], y, y - rise)))
                y -= rise
                src, src_normal = block, (0, 1)

    # --- The porch ceiling's recess: cornice round the hole, coffers over it. ---
    cornice = next(f for f in r39 if f['tex'] == 85)            # x -22528, facing -x, y -2048..-2560
    coffer = next(f for f in r18 if f['tex'] == 700 and kind(f) == 'flat')
    hx0, hx1, hz0, hz1 = HOLE
    ys = ystretch(box(cornice)[3], box(cornice)[2], RING_Y, RECESS_Y)
    for gz in range(hz0, hz1, CELL):
        court.add('recess', cornice, place(cornice, turn_for((-1, 0), (1, 0)), (hx0, hx0, gz, gz + CELL), ys))
        court.add('recess', cornice, place(cornice, turn_for((-1, 0), (-1, 0)), (hx1, hx1, gz, gz + CELL), ys))
    for gx in range(hx0, hx1, CELL):
        court.add('recess', cornice, place(cornice, turn_for((-1, 0), (0, 1)), (gx, gx + CELL, hz0, hz0), ys))
        court.add('recess', cornice, place(cornice, turn_for((-1, 0), (0, -1)), (gx, gx + CELL, hz1, hz1), ys))
        for gz in range(hz0, hz1, CELL):
            court.add('recess', coffer, place(coffer, 0, (gx, gx + CELL, gz, gz + CELL), lambda y: RECESS_Y))
    return court


def pack(court):
    groups = defaultdict(list)
    for face in court.faces:
        groups[face[0]].append(face)
    # split into pieces under the corner budget (corner = position + paint)
    pieces = []
    for name in ('far', 'side', 'back', 'floor', 'riser', 'recess'):
        cur, corners = [], set()
        for face in groups[name]:
            new = {(p, c) for p, c in zip(face[2], face[5])}
            if len(corners | new) > CORNER_BUDGET:
                pieces.append((name, cur))
                cur, corners = [], set()
            cur.append(face)
            corners |= new
        if cur:
            pieces.append((name, cur))
    out = [b'TTKCORT1', struct.pack('<III', 1, len(pieces), len(court.faces))]
    for k, (_, faces) in enumerate(pieces):
        for _, n, pos, tex, flags, rgb in faces:
            def four(v):
                return v + [v[-1]] * (4 - len(v))
            out.append(struct.pack('<BB4b4B4bhH4I', k, n, *four([(x - ORG[0]) // CELL for x, _, _ in pos]),
                                   *four([(y - ORG[1]) // STEP for _, y, _ in pos]),
                                   *four([(z - ORG[2]) // CELL for _, _, z in pos]), tex, flags, *four(list(rgb))))
    return b''.join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--image', default=str(ROOT / 'disc/time-to-kill.bin'))
    ap.add_argument('--output', default=str(ROOT / 'build-local/ttk-court.pack'))
    args = ap.parse_args()
    disc = Disc(args.image)
    try:
        found = [f for f in disc.files() if f['path'] == LEVEL]
        if not found:
            raise SystemExit(f'{LEVEL}: not on this disc')
        court = build(bytes(disc.read(found[0]['lba'], found[0]['size'])))
    finally:
        disc.close()
    Path(args.output).write_bytes(pack(court))
    print(f'{args.output}: {len(court.faces)} faces')


if __name__ == '__main__':
    main()
