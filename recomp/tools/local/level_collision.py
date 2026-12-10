#!/usr/bin/env python3
"""D17BT level collision reader: decode `LEVELxx.COL` and answer the game's
floor and ceiling query from it.

The format, as the game's loader 0x8005bc48 and its queries read it
(documentation/617-d17br-level-geometry-guide.md, section 1.9):

    0x00  i32 min x, y, z, pad      the level's collision box (y grows down)
    0x10  i32 max x, y, z, pad
    0x20  i32 floor slope count     (a)
    0x24  i32 ceiling slope count   (b)
    0x28  i32 offset of the slope tables (from the file start)
    0x2c  160 columns x 8 bytes     one per 1024-unit X column from min x:
                                    u32 0 (the loader stores the column's
                                    data address), i16 cells, i16 entries
    0x52c column data, in column order: cells x u16 (low byte the Z cell
          from min z, high byte the first entry of its stack; sorted by Z,
          binary-searched by 0x8005bfe0), then entries x 7 bytes:
            0 floor, 2 ceiling: heights in 128-unit steps up from max y
            1 floor slope, 3 ceiling slope: 0 flat, else an index into
              that slope table
            4 floor flags: 0x08 a moving floor (an idle Duke rides its
              height change), 0x01 lets a floor grab use play, 0x02 a
              trigger floor (the level's overlay fires a one-shot event
              when Duke stands on it in a given room); 0x10, 0x20 UNKNOWN
            5 light: copied into an equal RGB triple to light what stands
              there (0x80 where there is no entry)
            6 flags: bit 7 the cell is split on a diagonal; bits 5-6 the
              triangle (0 / 2: on the x = z diagonal, 1 / 3: on x + z =
              1024); bit 0 the last entry of the cell's stack
    slope tables at the offset: a x 3 i16 (floors), b x 3 i16 (ceilings):
          a plane through the cell corner (the far corner for triangle 3)
          at the entry's height, with that normal (4096 = 1), met by a
          vertical line (0x8005cd4c, 0x800741c0).
    A stack lists its layers from the lowest up. The query 0x8005d358 takes,
    among the layers of the point's triangle, the first whose ceiling is not
    below the point (it skips a layer while the point is above its ceiling).
    Walls are not stored: level_trace.py decodes the segment trace
    0x80060980 that finds them (a cell edge the line cannot enter).

Pure reading: no game, no saves, no cards. Retail data: anything it writes
goes to research/level-collision/ (local).

    python3 recomp/tools/local/level_collision.py                 # every level, summary
    python3 recomp/tools/local/level_collision.py --at 7 26265 10809 [y]
    python3 recomp/tools/local/level_collision.py --dir research/d61a/disc
"""
import argparse
import json
import struct
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
COLUMNS = 160
CELL = 1024
STEP = 128


class Collision:
    def __init__(self, data):
        self.data = data
        h = struct.unpack_from('<12i', data, 0)
        self.min = h[0:3]
        self.max = h[4:7]
        self.n_floor, self.n_ceil, self.slope_offset = h[8], h[9], h[10]
        self.columns = []
        at = 0x2c + 8 * COLUMNS
        for k in range(COLUMNS):
            ptr, ncells, nent = struct.unpack_from('<Ihh', data, 0x2c + 8 * k)
            cells = [struct.unpack_from('<BB', data, at + 2 * i) for i in range(ncells)]
            base = at + 2 * ncells
            entries = [data[base + 7 * i: base + 7 * i + 7] for i in range(nent)]
            self.columns.append(dict(file_ptr=ptr, cells=cells, entries=entries, at=at))
            at = base + 7 * nent
        self.data_end = at
        s = self.slope_offset
        self.floor_slopes = [struct.unpack_from('<3h', data, s + 6 * i) for i in range(self.n_floor)]
        self.ceil_slopes = [struct.unpack_from('<3h', data, s + 6 * (self.n_floor + i)) for i in range(self.n_ceil)]

    # --- the game's query 0x8005d358 -------------------------------------
    def stack(self, x, z):
        """The entries of the cell under (x, z), or None outside."""
        if not (self.min[0] <= x <= self.max[0] and self.min[2] <= z <= self.max[2]):
            return None
        cx, cz = (x - self.min[0]) >> 10, (z - self.min[2]) >> 10
        if cx >= COLUMNS:
            return None
        col = self.columns[cx]
        for zc, first in col['cells']:
            if zc == cz:
                out = []
                for e in col['entries'][first:]:
                    out.append(e)
                    if e[6] & 1:
                        break
                return out
        return None

    @staticmethod
    def triangle(x, z, flags):
        fx, fz = x & 0x3ff, z & 0x3ff
        if (flags >> 5) & 1:
            return 1 if fx + fz < 0x400 else 3
        return 2 if fz >= fx else 0

    def height(self, x, z, e, floor):
        """0x8005cd4c: the floor (byte 0, slope byte 1) or ceiling (byte 2,
        slope byte 3) height at (x, z), in the game's integer arithmetic."""
        base = self.max[1] - (e[0] if floor else e[2]) * STEP
        slope = e[1] if floor else e[3]
        if not slope:
            return base
        table = self.floor_slopes if floor else self.ceil_slopes
        if slope >= len(table):
            return base
        nx, ny, nz = table[slope]
        if (e[6] >> 5) & 3 == 3:
            px, pz = x | 0x3ff, z | 0x3ff
        else:
            px, pz = x & ~0x3ff, z & ~0x3ff
        # 0x800741c0: the line (x, base - 1024, z) to (x, base + 1024, z)
        sy = base - 1024
        denom = (nx * 0 >> 12) + (ny * 2048 >> 12) + (nz * 0 >> 12)
        if not denom:
            return base
        numer = (nx * (px - x) >> 12) + (ny * (base - sy) >> 12) + (nz * (pz - z) >> 12)
        q = 2048 * numer
        return sy + int(q / denom) if (q < 0) != (denom < 0) else sy + q // denom

    def layers(self, x, z):
        """Every (floor, ceiling, entry) layer of the point's triangle, lowest first."""
        st = self.stack(x, z)
        if not st:
            return []
        out = []
        split = st[0][6] & 0x80
        tri = self.triangle(x, z, st[0][6]) if split else None
        for e in st:
            if split and ((e[6] >> 5) & 3) != tri:
                continue
            out.append((self.height(x, z, e, True), self.height(x, z, e, False), e))
        return out

    def floor_at(self, x, z, y):
        """0x8005d358 for a point at height y (y grows down): the first layer
        whose ceiling is not below the point, as (floor, ceiling, entry); None
        where the game finds none."""
        for f, c, e in self.layers(x, z):
            if not (y < c):
                return f, c, e
        return None

    def summary(self):
        ents = [e for c in self.columns for e in c['entries']]
        used = sum(1 for c in self.columns if c['cells'])
        return dict(
            box_min=self.min, box_max=self.max,
            columns_used=used, cells=sum(len(c['cells']) for c in self.columns), entries=len(ents),
            ceil_slopes=self.n_ceil, floor_slopes=self.n_floor,
            layout_ok=(self.data_end + 3) & ~3 == self.slope_offset and self.slope_offset + 6 * (self.n_ceil + self.n_floor) == len(self.data),
            split_cells=sum(1 for e in ents if e[6] & 0x80),
            sloped_floors=sum(1 for e in ents if e[1]), sloped_ceilings=sum(1 for e in ents if e[3]),
            byte4=Counter(e[4] for e in ents).most_common(6), byte5=Counter(e[5] for e in ents).most_common(6),
            flags=Counter(e[6] & 0x1e for e in ents).most_common(6))


def load(args):
    out = {}
    if args.dir:
        for f in sorted(Path(args.dir).rglob('LEVEL*.COL')):
            out[int(f.name[5:7])] = f.read_bytes()
        return out
    import contextlib
    import io
    import disc_lab
    with contextlib.redirect_stdout(io.StringIO()):
        dump = disc_lab.find_valid_dump(create_game_dir=False)
    if not dump:
        sys.exit('no owned disc found (or give --dir with extracted LEVELxx.COL files)')
    image, _kind = disc_lab.resolve_image(dump)
    d = disc_lab.Disc(str(image))
    for f in d.files():
        name = f['path'].rsplit('/', 1)[-1]
        if name.startswith('LEVEL') and name.endswith('.COL;1'):
            out[int(name[5:7])] = d.read(f['lba'], f['size'])
    d.close()
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--dir', help='a folder with extracted LEVELxx.COL files (default: the owned disc)')
    ap.add_argument('--at', nargs='+', type=int, metavar='N', help='LEVEL X Z [Y]: the layers there (and the one a point at Y stands on)')
    ap.add_argument('--json', action='store_true', help='write research/level-collision/summary.json')
    a = ap.parse_args()
    files = load(a)
    if a.at:
        lv, x, z = a.at[:3]
        c = Collision(files[lv])
        for f, ce, e in c.layers(x, z):
            print(f'floor {f:.0f} ceiling {ce:.0f} entry {e.hex()}')
        if len(a.at) > 3:
            print('stands on', c.floor_at(x, z, a.at[3]))
        return
    res = {}
    for lv, data in sorted(files.items()):
        s = Collision(data).summary()
        res[lv] = s
        print(f"LEVEL{lv:02d} cells {s['cells']:5d} entries {s['entries']:5d} split {s['split_cells']:4d} "
              f"sloped f/c {s['sloped_floors']}/{s['sloped_ceilings']} layout {'ok' if s['layout_ok'] else 'BAD'} "
              f"b4 {s['byte4'][:3]} b5 {s['byte5'][:3]}")
    if a.json:
        out = ROOT / 'research' / 'level-collision'
        out.mkdir(parents=True, exist_ok=True)
        (out / 'summary.json').write_text(json.dumps(res, indent=1, default=list))


if __name__ == '__main__':
    main()
