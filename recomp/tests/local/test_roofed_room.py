"""D17CL: the roofed-room test (src/ttk/roofed_room.h) on synthetic rooms (a
roofed hall, a hall with one open cell, a yard, a roof with an outer side, a
room without a floor, malformed records). With level RAM dumps present
(recomp/analysis/d10j/raw, local), every sky-bit room of every level is
compared with a separate Python reading too; CI has none and skips that."""
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DUMPS = ROOT / 'analysis/d10j/raw'
BASE, SIZE = 0x80000000, 0x200000
SOURCE = r'''
#include "roofed_room.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
struct Mem {
    std::vector<uint8_t> d;
    uint8_t u8(uint32_t a) const {a-=0x80000000u;if(a>=d.size()) std::exit(9);return d[a];}
    uint16_t u16(uint32_t a) const {return uint16_t(u8(a)|u8(a+1)<<8);}
    uint32_t u32(uint32_t a) const {return u16(a)|uint32_t(u16(a+2))<<16;}
};
int main(int,char** argv) {
    Mem m;FILE* f=std::fopen(argv[1],"rb");if(!f) return 2;
    m.d.resize(0x200000);if(std::fread(m.d.data(),1,m.d.size(),f)!=m.d.size()) return 3;
    std::fclose(f);
    unsigned a;while(std::scanf("%x",&a)==1) std::printf("%d\n",ttk::room_is_roofed(m,a)?1:0);
}
'''
RECORD, LIST, PIECE = 0x80100000, 0x80100100, 0x80100200


def up_y(v):
    a = [v[1][i] - v[0][i] for i in range(3)]
    b = [v[2][i] - v[0][i] for i in range(3)]
    return a[2] * b[0] - a[0] * b[2]


def flat(x, z, y, up):
    """One cell; the corner order gives the side it shows (note 617, 1.7)."""
    v = [(x, y, z), (x, y, z + 1), (x + 1, y, z), (x + 1, y, z + 1)]
    return v if (up_y(v) > 0) == up else [v[2], v[3], v[0], v[1]]


def room(faces, pieces=1):
    ram = bytearray(SIZE)
    at = lambda a: a - BASE
    ram[at(RECORD) + 0x32] = pieces
    struct.pack_into('<I', ram, at(RECORD) + 0x40, LIST)
    struct.pack_into('<I', ram, at(LIST), PIECE)
    verts = [v for f in faces for v in f]
    struct.pack_into('<HHI', ram, at(PIECE) + 0x14, len(verts), 0, 0x1c + 8 * len(verts))
    for i, (x, y, z) in enumerate(verts):
        struct.pack_into('<II', ram, at(PIECE) + 0x1c + 8 * i, x | y << 8 | z << 16, 0)
    p = at(PIECE) + 0x1c + 8 * len(verts)
    n = 0
    for kind, corners in ((0x61, 4), (0x60, 3)):
        group = [f for f in faces if len(f) == corners]
        struct.pack_into('<I', ram, p, kind | len(group) << 16)
        p += 4
        for f in group:
            first = next(i for i in range(0, len(verts)) if verts[i:i + corners] == f)
            ram[p:p + corners] = bytes(range(first, first + corners))
            p += 8
            n += 1
    struct.pack_into('<I', ram, p, 0xff)
    return ram


def python_reading(ram):
    """{room record: roofed} for the sky-bit rooms of a dump."""
    g = lambda f, a: struct.unpack_from(f, ram, a - BASE)
    table, count = g('<I', 0x800da454)[0], g('<I', 0x800da47c)[0]
    out = {}
    for r in range(count):
        rec = table + 88 * r
        if not g('<I', rec + 12)[0] & 8:
            continue
        floors, ceilings = {}, {}
        for p in g('<%dI' % ram[rec - BASE + 0x32], g('<I', rec + 0x40)[0]):
            q = p + g('<I', p + 0x18)[0]
            while (h := g('<I', q)[0]) & 0xffff != 0xff:
                q += 4
                n = 4 if h & 0xffff == 0x61 else 3
                for _ in range(h >> 16):
                    v = [g('<3B', p + 0x1c + 8 * i) for i in g('<%dB' % n, q)]
                    q += 8
                    s = up_y(v) or (up_y(v[1:]) if n == 4 else 0)
                    if not s:
                        continue
                    y = sum(c[1] for c in v) / n
                    for x in range(min(c[0] for c in v), max(c[0] for c in v)):
                        for z in range(min(c[2] for c in v), max(c[2] for c in v)):
                            (floors if s > 0 else ceilings).setdefault((x, z), []).append(y)
        out[rec] = bool(floors) and all(min(ceilings.get(c, [1e9])) < min(ys) for c, ys in floors.items())
    return out


class RoofedRoom(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        d = Path(cls.tmp.name)
        (d / 't.cpp').write_text(SOURCE)
        cls.exe = d / 't'
        subprocess.run(['c++', '-std=c++20', '-O1', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined', '-I', str(ROOT / 'src/ttk'),
                        str(d / 't.cpp'), '-o', str(cls.exe)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def ask(self, ram, records=(RECORD,)):
        path = Path(self.tmp.name) / 'ram'
        path.write_bytes(ram)
        r = subprocess.run([str(self.exe), str(path)], input='\n'.join('%x' % a for a in records), capture_output=True, text=True, check=True)
        return [w == '1' for w in r.stdout.split()]

    def test_synthetic(self):
        floor = [flat(x, z, 40, True) for x in range(3) for z in range(2)]
        roof = [flat(x, z, 10, False) for x in range(3) for z in range(2)]
        self.assertEqual(self.ask(room(floor + roof)), [True])
        self.assertEqual(self.ask(room(floor + roof[1:])), [False], 'one open cell')
        self.assertEqual(self.ask(room(floor)), [False], 'a yard')
        self.assertEqual(self.ask(room(floor + roof + [flat(1, 1, 8, True)])), [False], 'a roof seen from outside')
        self.assertEqual(self.ask(room(roof)), [False], 'no floor')
        slope = [[(0, 10, 0), (1, 10, 0), (0, 4, 1)], [(1, 10, 0), (1, 4, 1), (0, 4, 1)]]
        slope = [t if up_y(t) < 0 else [t[0], t[2], t[1]] for t in slope]
        self.assertEqual(self.ask(room([flat(0, 0, 40, True)] + slope)), [True], 'a sloped ceiling of triangles')

    def test_malformed(self):
        good = room([flat(0, 0, 40, True), flat(0, 0, 10, False)])
        for at, value in ((RECORD + 0x40, 0), (RECORD + 0x40, 0x801ffffe), (LIST, 3), (LIST, 0x801ffffc),
                          (PIECE + 0x18, 0xffffff00), (PIECE + 0x14, 0), (PIECE + 0x14, 1)):
            ram = bytearray(good)
            struct.pack_into('<I', ram, at - BASE, value)
            self.assertEqual(self.ask(ram), [False], hex(at))

    @unittest.skipUnless(list(DUMPS.glob('level*.ram')), 'no level dumps')
    def test_levels(self):
        roofed = {}
        for path in sorted(DUMPS.glob('level*.ram')):
            ram = path.read_bytes()
            want = python_reading(ram)
            self.assertEqual(dict(zip(want, self.ask(ram, want))), want, path.name)
            table = struct.unpack_from('<I', ram, 0x800da454 - BASE)[0]
            rooms = [(a - table) // 88 for a, yes in want.items() if yes]
            if rooms:
                roofed[int(path.stem[5:])] = rooms
        self.assertEqual(roofed.get(11), [0, 2, 3, 4, 5, 7, 24, 31, 32, 39, 40])
        self.assertEqual({n: len(r) for n, r in roofed.items()}, {1: 1, 6: 1, 8: 1, 11: 11, 21: 5})


if __name__ == '__main__':
    unittest.main()
