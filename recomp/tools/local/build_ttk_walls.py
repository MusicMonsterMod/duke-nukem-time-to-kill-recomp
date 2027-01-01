#!/usr/bin/env python3
"""D17CK, D17CN: repaired wall textures, from the owned disc.

The original levels lay some wall textures wrongly (documentation/688):
parapet tiles with stray texels or an opaque black background, a gable built
from the wrong tiles, a lintel with its logs on the slant, a tree with its top
drawn twice, and walls whose brick courses and columns break at a cell edge.
The first alley, built into four levels, has one cell of plain brick where the
gray curb runs along the wall's foot, and a pipe tunnel one cell without its
rail (D17CN, documentation/723). The painted Roman statues have two such places
(D17CP, documentation/723).
This tool reads the levels' own textures (DBnnA.RAW, DBnnB.RAW: 4-bit pages and
their CLUTs) and writes a pack with
  - the repaired tiles, composed from the level's own texels, as 15-bit texels
    for the free area of the second texture bank (x 256-447, y 256-479);
  - the faces that take them, or that take another tile of the level: each by
    the offset of its face record from the level's room table, with the
    record's own eight bytes, so that a face is changed only where the level is
    the one measured.
Loaded by src/ttk/wall_art.cpp and used by the Polymorph world path of
near_clip.cpp (Modernized). Level data, collision and saves are unchanged.

Pack "TTKWALL1" (little endian): u32 tile count, then per tile u16 x, y, w, h
and w * h texels; u32 level count, then per level u32 level, u32 face count and
per face u32 offset, the record's 2 words, u16 page, u16 CLUT, 4 x (u8 u, u8 v),
u32 bank (1: the second bank). Faces are sorted by offset.
Retail-derived: build output only, never committed.
"""
import argparse
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from disc_lab import Disc  # noqa: E402

ROOT = HERE.parents[1]
BANK_X, BANK_Y, BANK_W, BANK_H = 256, 256, 192, 224   # free (sky_borrow.cpp ttk_foreign_vram lists the bank's users)
BANK_PAGE = 0x114        # page x 256, y 256, 15-bit
A_SIZE, B_SIZE = 448 * 256 * 2, 512 * 256 * 2
# Per level: disc directory, the room table and texture entry table in LEVELnn.BIN.
LEVELS = {0: ('/D0/DB00', 0x2174, 0x3fc7c), 1: ('/D0/DB01', 0x1ab4, 0x2afb4), 5: ('/D0/DB05', 0x1d0c, 0x40020),
          9: ('/D0/DB09', 0x1b2c, 0x341f0), 10: ('/D1/DB10', 0x11b4, 0x32080), 11: ('/D1/DB11', 0x167c, 0x33b68),
          13: ('/D1/DB13', 0xf74, 0x344f4)}
CLEAR = None


class Level:
    def __init__(self, disc, files, number):
        folder, self.rooms, self.entries = LEVELS[number]
        self.number = number

        def read(name, size=None):
            f = files.get(f'{folder}/{name};1')
            if not f or (size and f['size'] != size):
                raise SystemExit(f'{folder}/{name}: not as expected on this disc')
            return bytes(disc.read(f['lba'], f['size']))
        self.a = read(f'DB{number:02d}A.RAW', A_SIZE)
        self.b = read(f'DB{number:02d}B.RAW', B_SIZE)
        self.bin = read(f'LEVEL{number:02d}.BIN')

    def word(self, x, y):
        if y < 256:
            return struct.unpack_from('<H', self.a, ((y * 448) + x - 512) * 2)[0]
        return struct.unpack_from('<H', self.b, (((y - 256) * 512) + x - 512) * 2)[0]

    def tile(self, page, clut, u0, v0, w, h):
        """A 4-bit tile as rows of (r, g, b) floats, None where it is clear."""
        px, py = (page & 15) * 64, (page >> 4 & 1) * 256
        cx, cy = (clut & 63) * 16, clut >> 6 & 511
        pal = [self.word(cx + i, cy) for i in range(16)]
        rows = []
        for v in range(v0, v0 + h):
            row = []
            for u in range(u0, u0 + w):
                c = pal[self.word(px + (u >> 2), py + v) >> (4 * (u & 3)) & 15]
                row.append((float(c & 31), float(c >> 5 & 31), float(c >> 10 & 31)) if c else CLEAR)
            rows.append(row)
        return rows

    def record(self, offset):
        return struct.unpack_from('<II', self.bin, self.rooms + offset)

    def entry(self, tex):
        """(uv corners, clut, page) of a texture entry."""
        b = self.bin[self.entries + 12 * tex:][:12]
        return ([(b[0], b[1]), (b[4], b[5]), (b[8], b[9]), (b[10], b[11])], b[2] | b[3] << 8, b[6] | b[7] << 8)


def lum(c):
    return c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11


def scaled(c, k):
    return tuple(min(31.0, max(0.0, v * k)) for v in c)


def pack_texel(c):
    if c is None:
        return 0
    r, g, b = (min(31, max(0, int(v + 0.5))) for v in c)
    return r | g << 5 | b << 10 or 0x8000   # 0 is clear: black keeps its mask bit


# ---- the tiles -------------------------------------------------------------

def components(tile, clear):
    """The 4-connected areas of clear (or painted) texels, each a set of (x, y)."""
    h, w = len(tile), len(tile[0])
    seen, out = set(), []
    for y in range(h):
        for x in range(w):
            if (x, y) in seen or (tile[y][x] is None) != clear:
                continue
            area, todo = set(), [(x, y)]
            seen.add((x, y))
            while todo:
                a, b = todo.pop()
                area.add((a, b))
                for q in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= q[0] < w and 0 <= q[1] < h and q not in seen and (tile[q[1]][q[0]] is None) == clear:
                        seen.add(q)
                        todo.append(q)
            out.append(area)
    return out


def tidy(tile, rows=3):
    """Clear texels only where the sky is, painted ones only on the molding.

    Areas of clear texels that do not reach the tile's top are holes: each takes
    the paint round it. Painted specks not joined to the largest painted area are
    left clear, except a shape running in from the tile's side (a curl's tip).
    """
    h, w = len(tile), len(tile[0])
    tile = [list(r) for r in tile]
    painted = sorted(components(tile, False), key=len)
    for area in painted[:-1]:
        if len(area) >= 16 and sum(x in (0, w - 1) for x, _ in area) >= 8:
            continue
        for x, y in area:
            tile[y][x] = None
    holes = [p for area in components(tile, True) if min(y for _, y in area) >= rows for p in area]
    while holes:
        left, fill = [], []
        for x, y in holes:
            near = [tile[b][a] for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))
                    if 0 <= a < w and 0 <= b < h and tile[b][a] is not None]
            if near:
                fill.append((x, y, min(near, key=lum)))
            else:
                left.append((x, y))
        if not fill:
            break
        for x, y, c in fill:
            tile[y][x] = c
        holes = left
    return tile


BLACK = 1.5   # the palettes' two near-blacks, (1, 1, 0) and (0, 0, 0); the shadows start at (3, 3, 1)


def black_to_clear(tile):
    """The black that reaches the tile's top is background: made clear."""
    h, w = len(tile), len(tile[0])
    todo = [(x, 0) for x in range(w) if tile[0][x] is not None and lum(tile[0][x]) < BLACK]
    tile = [list(r) for r in tile]
    while todo:
        x, y = todo.pop()
        if not (0 <= x < w and 0 <= y < h) or tile[y][x] is None or lum(tile[y][x]) >= BLACK:
            continue
        tile[y][x] = None
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return tile


def wood_cup(level):
    """The timber gable's dip: its molding drawn through, planks under it.

    The original tile (page 0x18, CLUT 0x7b9) has a ragged edge and no molding.
    The beam beside it (CLUT 0x6b9) gives the molding, its shadow line and
    the planks; the dip is the curve between the two ends of the beam.
    """
    beam = level.tile(0x18, 0x6b9, 96, 48, 32, 32)
    planks = level.tile(0x18, 0xb79, 160, 80, 32, 32)
    out = []
    for y in range(32):
        row = []
        for x in range(32):
            dx = abs(x - 15.5)
            inner = 13.0 * max(0.0, 1 - (dx / 14.0) ** 2) ** 0.5 if dx < 14 else -1
            outer = 22.0 * max(0.0, 1 - (dx / 17.4) ** 2) ** 0.5
            if y < inner:
                row.append(CLEAR)
            elif y < outer:
                c = beam[1 + int((y - inner) * 7 / max(1.0, outer - inner))][x]
                row.append(scaled(c, 0.55) if y < inner + 1 and inner > 0 else c)
            elif y < outer + 2:
                row.append(scaled(beam[10][x], 1.0))
            else:
                row.append(planks[y][x])
        out.append(row)
    return out


def red_upper(level):
    """HOG HEAVEN's red wall under the niches (cells y -2048..-1024).

    The original lays the pedestal tiles upside down there: their capital
    meets the niche's column, but their shadows and brick joints meet nothing.
    The wall is the tile of the cell below (its courses are 8 texels), run
    upward from that cell's first course, and the shaft is that tile's too; the
    capital stays, from the original tile. 26 rows: 25 show, four courses.
    """
    wall = level.tile(9, 0x9b8, 128, 128, 32, 32)
    capital = level.tile(9, 0xab8, 0, 160, 32, 32)
    out = []
    for r in range(26):
        row = list(wall[(16 + r) % 32])
        shaft = wall[(r - 16) if r >= 16 else (r % 8)]
        for x in range(19, 32):
            row[x] = shaft[x]
        if r < 8:
            old = capital[21 - r]
            for x in range(19, 32):
                c = old[31 - x]
                if lum(c) > 5.5 and c[1] > 0.62 * c[0]:   # stone, not the red wall behind it
                    row[x] = c
        out.append(row)
    return out


def red_column(level):
    """The plain column's cell in the same row, its courses as the wall's.

    The shaft (columns 9 to 22) runs on without the tile's own top and bottom
    edge in it."""
    t = level.tile(9, 0x8b8, 0, 128, 32, 32)
    return [t[(16 + r) % 32][:9] + t[5 + r][9:23] + t[(16 + r) % 32][23:] for r in range(26)]


def stone_lower(level, clut, u0, v0, mirrored):
    """HOG HEAVEN's stone wall foot, joined to the tile above it.

    The two tiles were cut nine rows short, so the course between them, the
    pilaster's shaft and its shadow jump at the cell's edge. The foot starts one
    row earlier, at its course joint; its shaft is the upper tile's down to the
    base; and its stones take the tone of the stones above, easing into the
    foot's own shade over the course. 24 rows: 23 show.
    """
    foot = level.tile(0x19, 0x1bb8, 64, 160, 32, 32)
    up = level.tile(0x19, clut, u0, v0, 32, 32)
    if mirrored:
        up = [list(reversed(r)) for r in up]

    def mean(rows, x):
        cs = [rows_[min(31, max(0, x + d))] for rows_ in rows for d in (-1, 0, 1)]
        return [sum(c[k] for c in cs) / len(cs) for k in range(3)]
    ratio = []
    for x in range(32):
        a, b = mean(up[26:31], x), mean(foot[9:13], x)
        ratio.append([min(2.2, max(0.45, a[k] / max(1.0, b[k]))) for k in range(3)])
    out = []
    for r in range(24):
        y = 8 + r
        t = min(1.0, max(0.0, (y - 9) / 9.0))
        ease = 1 - t * t * (3 - 2 * t)
        row = []
        for x in range(32):
            sx = min(x, 28)   # the last columns hold a pale strip that doubles at the mirrored seam
            c = foot[y][sx]
            if y < 14 and x < 11:      # shaft and its shadow, down to the base
                c = up[25 + (y - 8) % 6][x]
            elif y < 21:
                c = tuple(min(31.0, c[k] * (1 + (ratio[x][k] - 1) * ease)) for k in range(3))
            if y >= 21:
                c = foot[y][x]
            row.append(c)
        out.append(row)
    return out


# ---- the faces -------------------------------------------------------------

STONE_UNDER_A78 = (
    5364, 5372, 6432, 7300, 7364, 7900, 7908, 8568, 8584, 8600, 9640, 10692, 10708, 11616, 11632, 11656, 12576,
    12584, 12632, 12640, 13832, 13840, 14584, 14600, 17796, 17820, 18676, 18796, 41692, 42496, 43240, 43248,
    43264, 161300, 161308, 162176, 162184, 162208, 164284, 165108, 166008, 166016)
STONE_UNDER_B38 = (
    5380, 5388, 5476, 7260, 7268, 7276, 7308, 7892, 7924, 8576, 8592, 9632, 10700, 10876, 11624, 11640, 11648,
    11664, 12568, 12592, 12600, 12616, 13664, 13680, 13728, 17812, 18700, 18788, 41700, 42416, 42504, 43224,
    43272, 161316, 161324, 161332, 162192, 162200, 164372, 164380, 166032, 166040)


def faces_with(level, texs):
    """Every face record of the level's file with one of these texture entries.

    The pieces lie between the room table and the texture entries. A piece is
    known by its header (note 617, 1.5): word 0 zero, a vertex count that is a
    multiple of 3, and its face groups right after its vertices.
    """
    b, out, at = level.bin, [], level.rooms
    while at < level.entries - 0x1c:
        count, zero, groups = struct.unpack_from('<HHI', b, at + 0x14)
        if (struct.unpack_from('<I', b, at)[0] or zero or not 0 < count <= 258 or count % 3 or
                groups != 0x1c + 8 * count):
            at += 4
            continue
        at += groups
        while True:
            head = struct.unpack_from('<I', b, at)[0]
            at += 4
            if head & 0xffff not in (0x60, 0x61):
                break
            for _ in range(head >> 16):
                if struct.unpack_from('<h', b, at + 4)[0] in texs:
                    out.append(at - level.rooms)
                at += 8
    return out


class Pack:
    def __init__(self):
        self.tiles, self.faces = [], {}
        self.x = self.y = self.row = 0

    def add(self, tile):
        w, h = len(tile[0]), len(tile)
        if self.x + w > BANK_W:
            self.x, self.y, self.row = 0, self.y + self.row, 0
        if self.y + h > BANK_H:
            raise SystemExit('the wall tiles do not fit their bank area')
        at = (self.x, self.y)
        self.tiles.append((BANK_X + self.x, BANK_Y + self.y, tile))
        self.x += w
        self.row = max(self.row, h)
        return at

    def face(self, level, offset, texs, uv, page, clut, bank):
        words = level.record(offset)
        tex = struct.unpack('<h', struct.pack('<H', words[1] & 0xffff))[0]
        if tex not in texs or words[1] >> 16:
            raise SystemExit(f'level {level.number}: face {offset:#x} holds texture {tex}, expected {texs}')
        self.faces.setdefault(level.number, {})[offset] = (words, page, clut, uv, bank)

    def retile(self, level, offsets, texs, at, block, rows=None):
        """Faces keep their corners' places in the tile: block (u0, v0) moves to
        `at`; rows (v at the new top, v at the new bottom, new span) remaps v."""
        for o in offsets:
            tex = struct.unpack('<h', struct.pack('<H', level.record(o)[1] & 0xffff))[0]
            uv = []
            for u, v in level.entry(tex)[0]:
                nv = v - block[1] if rows is None else round((v - rows[0]) * rows[2] / (rows[1] - rows[0]))
                uv.append((at[0] + u - block[0], at[1] + nv))
            self.face(level, o, texs, uv, BANK_PAGE, 0, 1)

    def shift(self, level, offset, texs, du, dv, clut):
        """A face takes another tile of its own page."""
        uv, _, page = level.entry(texs[0])
        self.face(level, offset, texs, [(u + du, v + dv) for u, v in uv], page, clut, 0)

    def take(self, level, offset, texs, other):
        """A face takes the texture of the face at `other`, corner for corner."""
        uv, clut, page = level.entry(level.record(other)[1] & 0xffff)
        self.face(level, offset, texs, uv, page, clut, 0)

    def cover(self, level, offset, texs, under):
        """A triangle takes the texture of the quad it lies on (one piece, so
        their corners are the same vertices)."""
        quad, tri = (struct.pack('<I', level.record(o)[0]) for o in (under, offset))
        uv, clut, page = level.entry(level.record(under)[1] & 0xffff)
        if not set(tri[:3]) <= set(quad):
            raise SystemExit(f'level {level.number}: face {offset:#x} does not lie on {under:#x}')
        self.face(level, offset, texs, [uv[quad.index(v)] for v in tri[:3]] + [(0, 0)], page, clut, 0)

    def write(self):
        out = bytearray(b'TTKWALL1' + struct.pack('<I', len(self.tiles)))
        for x, y, tile in self.tiles:
            out += struct.pack('<4H', x, y, len(tile[0]), len(tile))
            for row in tile:
                out += struct.pack(f'<{len(row)}H', *(pack_texel(c) for c in row))
        out += struct.pack('<I', len(self.faces))
        for number, faces in sorted(self.faces.items()):
            out += struct.pack('<II', number, len(faces))
            for offset, (words, page, clut, uv, bank) in sorted(faces.items()):
                flat = [k for c in uv for k in c]
                out += struct.pack('<IIIHH8BI', offset, *words, page, clut, *flat, bank)
        return bytes(out)


def duke_hill(p, lv):
    # Slot 1: the red parapet's curls and dips (48 x 48), stray texels and holes.
    curl = p.add(tidy(lv.tile(0x18, 0x1cf9, 0, 208, 48, 48)))
    p.retile(lv, faces_with(lv, (248, 294)), (248, 294), curl, (0, 208))
    dip = lv.tile(0x18, 0x1d39, 48, 208, 48, 48)
    for y in range(8, 17):      # a scrap of molding hanging in the opening
        for x in range(33, 43):
            dip[y][x] = CLEAR
    dip = p.add(tidy(dip))
    p.retile(lv, faces_with(lv, (281, 292)), (281, 292), dip, (48, 208))
    # Slot 4: the green parapet's black background.
    curl = p.add(black_to_clear(lv.tile(9, 0xe39, 192, 160, 32, 32)))
    p.retile(lv, faces_with(lv, (506, 523)), (506, 523), curl, (192, 160))
    dip = p.add(tidy(black_to_clear(lv.tile(9, 0xe79, 224, 160, 32, 32))))
    p.retile(lv, faces_with(lv, (504, 522)), (504, 522), dip, (224, 160))
    # Slot 3: the timber gable, as room 12's is built: curl, dip, three
    # beams, dip, curl. It had three curls and one beam.
    cup = p.add(wood_cup(lv))
    p.retile(lv, faces_with(lv, (261, 272, 527)), (261, 272, 527), cup, (160, 48))
    p.retile(lv, (0x14340,), (508,), cup, (128, 48))
    p.shift(lv, 0x14350, (508,), -32, 0, 0x6b9)
    p.shift(lv, 0x14bc0, (527,), -64, 0, 0x6b9)
    for o in (0x14330, 0x14338):
        p.shift(lv, o, (507,), 32, 0, 0xb79)
    # Slot 2: the log lintel, 640 high: every face at the logs' own scale
    # (20 of the tile's 32 rows), level, from the row above it.
    page, clut = 0x18, 0x12b9
    top, foot, near, far = 112, 131, 159, 128
    for o, tex, uv in (
            (0x372c, 71, ((near, foot), (near, top), (far, foot), (far, top))),
            (0x37f8, 80, ((near, top), (far, foot), (near, foot), (near, foot))),
            (0x3800, 80, ((near, top), (far, foot), (near, foot), (near, foot))),
            (0x3808, 72, ((far, foot), (near, top), (far, top), (far, top))),
            (0x3810, 74, ((far, foot), (near, top), (far, top), (far, top))),
            (0x895c, 211, ((near, top), (near, foot), (far, top), (far, foot)))):
        p.face(lv, o, (tex,), uv, page, clut, 0)


def hog_heaven(p, lv):
    # Slots 5 and 6: the red wall under the niches.
    at = p.add(red_upper(lv))
    # The niche cells' tile has its column at u 0 (mirrored against the wall's).
    niche, plain = (227, 228, 262, 263), (229, 269, 299)
    for o in faces_with(lv, niche):
        tex = lv.record(o)[1] & 0xffff
        uv = [(at[0] + 31 - u, at[1] + round((181 - v) * 25 / 21)) for u, v in lv.entry(tex)[0]]
        p.face(lv, o, niche, uv, BANK_PAGE, 0, 1)
    p.retile(lv, faces_with(lv, plain), plain, at, (224, 128), rows=(149, 128, 25))
    column = p.add(red_column(lv))
    p.retile(lv, (0x7234, 0x7fe8, 0x89b4), (230, 279), column, (0, 128), rows=(137, 159, 25))
    # Slot 7: the tree's lower half, where its top was drawn twice.
    p.shift(lv, 0x29ae4, (1181,), 32, 0, 0x7b8)
    # Slot 8: the stone wall's foot.
    feet = (18, 19, 52, 53)
    at = p.add(stone_lower(lv, 0x1b38, 0, 160, False))
    p.retile(lv, STONE_UNDER_B38, feet, at, (64, 160), rows=(169, 191, 23))
    at = p.add(stone_lower(lv, 0x1a78, 160, 128, True))
    p.retile(lv, STONE_UNDER_A78, feet, at, (64, 160), rows=(169, 191, 23))


# D17CN: the alley's cell x 12288..13312, y -10240..-9216, z 15360 (room 7), and
# the cell before it, which has the curb: level, face, its texture, neighbor.
CURB = ((0, 0xa2b8, 265, 0xa230), (5, 0x9e18, 241, 0x9e70), (9, 0x9d5c, 244, 0x9d8c), (13, 0x7888, 310, 0x78a0))


def alley_curb(p, level):
    for number, offset, tex, neighbor in CURB:
        if number == level.number:
            p.take(level, offset, (tex,), neighbor)


def tunnel_rail(p, lv):
    # D17CN: TIME TO KILL room 78, x -3072, z 12288..13312: two left-over
    # triangles with the pipe's texture lie on the cell's rail and hide it.
    p.cover(lv, 0x3b168, (2075,), 0x3b124)
    p.cover(lv, 0x3b198, (2316,), 0x3b124)


def roman_statues(p, lv):
    # D17CP: LET THE GAMES BEGIN room 44, x 25600, z -68608..-66560: four
    # left-over triangles, a niche laid one cell off, lie on the brick and the
    # right niche. Room 45, z -65536, x 29696..30720, y -1024..0: the leaning
    # statue stands on the other statue's foot; room 46 has it whole.
    for offset, tex, under in ((0x2f470, 1861, 0x2f2cc), (0x2f478, 1880, 0x2f444), (0x2f480, 1878, 0x2f2bc), (0x2f488, 1882, 0x2f45c)):
        p.cover(lv, offset, (tex,), under)
    p.take(lv, 0x2f844, (1418,), 0x2fd78)


def build(image):
    disc = Disc(Path(image))
    try:
        files = {f['path']: f for f in disc.files()}
        p = Pack()
        duke_hill(p, Level(disc, files, 1))
        hog_heaven(p, Level(disc, files, 10))
        for number in (0, 5, 9, 13):
            level = Level(disc, files, number)
            alley_curb(p, level)
            if number == 0:
                tunnel_rail(p, level)
        roman_statues(p, Level(disc, files, 11))
    finally:
        disc.close()
    return p


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--image', default=str(ROOT / 'disc/time-to-kill.bin'))
    ap.add_argument('--output', default=str(ROOT / 'build-local/ttk-walls.pack'))
    args = ap.parse_args()
    p = build(args.image)
    Path(args.output).write_bytes(p.write())
    print(f'wall art: {len(p.tiles)} tiles, ' + ', '.join(f'level {n}: {len(f)} faces' for n, f in sorted(p.faces.items())))


if __name__ == '__main__':
    main()
