"""D17CQ: no room through the back of a wall (src/ttk/wall_backs.h), on synthetic
rooms: a closed tower beyond a yard's wall, a tower open to the eye, a gable, a
stray outward face, an eye above, malformed records. With the level dumps present
(recomp/analysis/d10j/raw, local) the two reported places are asked too."""
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DUMP = ROOT / 'analysis/d10j/raw/level11.ram'
BASE, SIZE = 0x80000000, 0x200000
RECORD, LIST, PIECE = 0x80100000, 0x80100100, 0x80100200
SOURCE = r'''
#include "wall_backs.h"
#include <cstdio>
#include <cstdlib>
struct Mem {
    std::vector<uint8_t> d;
    uint8_t u8(uint32_t a) const {a-=0x80000000u;if(a>=d.size()) std::exit(9);return d[a];}
    uint16_t u16(uint32_t a) const {return uint16_t(u8(a)|u8(a+1)<<8);}
    uint32_t u32(uint32_t a) const {return u16(a)|uint32_t(u16(a+2))<<16;}
};
// argv: dump, eye x y z, room records; one line a room, one digit a piece (1: hidden), "bad" for a malformed one
int main(int argc,char** argv) {
    Mem m;FILE* f=std::fopen(argv[1],"rb");if(!f) return 2;
    m.d.resize(0x200000);if(std::fread(m.d.data(),1,m.d.size(),f)!=m.d.size()) return 3;
    std::fclose(f);
    const double eye[3]={std::atof(argv[2]),std::atof(argv[3]),std::atof(argv[4])};
    std::vector<ttk::RoomWalls> rooms(argc-5);std::vector<const ttk::RoomWalls*> through;
    std::vector<uint32_t> at;
    for(int i=5;i<argc;++i) {at.push_back(std::strtoul(argv[i],nullptr,16));ttk::read_room_walls(m,at.back(),rooms[i-5]);through.push_back(&rooms[i-5]);}
    for(size_t i=0;i<rooms.size();++i) {
        if(!rooms[i].ok) {std::printf("bad\n");continue;}
        for(unsigned p=0;p<m.u8(at[i]+0x32);++p) std::printf("%d",ttk::piece_behind_walls(rooms[i],p,eye,through)?1:0);
        std::printf("\n");
    }
}
'''


def wall(axis, line, cell, top, bottom, side):
    """One upright cell on x (axis 0) or z (axis 2) = line, showing toward `side`."""
    p = lambda c, y: (line, y, c) if axis == 0 else (c, y, line)
    v = [p(cell, top), p(cell + 1, top), p(cell, bottom), p(cell + 1, bottom)]
    return v if (outward(v)[axis] > 0) == (side > 0) else [v[1], v[0], v[3], v[2]]


def outward(v):
    a, b = ([v[k][i] - v[0][i] for i in range(3)] for k in (1, 2))
    return [-(a[1] * b[2] - a[2] * b[1]), -(a[2] * b[0] - a[0] * b[2]), -(a[0] * b[1] - a[1] * b[0])]


def tower(near=True, top=0, bottom=32):
    """2 x 2 cells, walls turned inward; the near one is on x = 0."""
    f = [wall(0, 2, c, top, bottom, -1) for c in (0, 1)] + [wall(2, 0, c, top, bottom, 1) for c in (0, 1)] + \
        [wall(2, 2, c, top, bottom, -1) for c in (0, 1)]
    return f + ([wall(0, 0, c, top, bottom, 1) for c in (0, 1)] if near else [])


def room(faces):
    ram = bytearray(SIZE)
    at = lambda a: a - BASE
    struct.pack_into('<3i', ram, at(RECORD), 0, 0, 0)
    struct.pack_into('<3i', ram, at(RECORD) + 0x20, 4096, 8192, 4096)
    ram[at(RECORD) + 0x32] = 1
    struct.pack_into('<I', ram, at(RECORD) + 0x40, LIST)
    struct.pack_into('<I', ram, at(LIST), PIECE)
    verts = [v for f in faces for v in f]
    struct.pack_into('<HHI', ram, at(PIECE) + 0x14, len(verts), 0, 0x1c + 8 * len(verts))
    for i, (x, y, z) in enumerate(verts):
        struct.pack_into('<II', ram, at(PIECE) + 0x1c + 8 * i, x | y << 8 | z << 16, 0)
    p, n = at(PIECE) + 0x1c + 8 * len(verts), 0
    for kind, corners in ((0x61, 4), (0x60, 3)):
        some = []
        for f in faces:
            if len(f) == corners:
                some.append(range(n, n + corners))
            n += len(f)
        n = 0
        struct.pack_into('<HH', ram, p, kind, len(some))
        p += 4
        for s in some:
            ram[p:p + corners] = bytes(s)
            p += 8
    struct.pack_into('<I', ram, p, 0xff)
    return ram


class WallBacks(unittest.TestCase):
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

    def ask(self, ram, eye, records=(RECORD,)):
        path = Path(self.tmp.name) / 'ram'
        path.write_bytes(ram)
        r = subprocess.run([str(self.exe), str(path), *map(str, eye), *('%x' % a for a in records)], capture_output=True, text=True, check=True)
        return r.stdout.split()

    EYE = (-5000, 3500, 1000)      # in the yard before the tower, lower than its top

    def test_tower(self):
        self.assertEqual(self.ask(room(tower()), self.EYE), ['1'], 'closed: only its inside, through the near wall')
        self.assertEqual(self.ask(room(tower(near=False)), self.EYE), ['0'], 'open toward the eye')
        self.assertEqual(self.ask(room(tower()), (1000, 3500, 1000)), ['0'], 'from inside')
        self.assertEqual(self.ask(room(tower()), (-5000, -500, 1000)), ['0'], 'an eye above the top')
        half = tower(near=False) + [wall(0, 0, c, 16, 32, 1) for c in (0, 1)]
        self.assertEqual(self.ask(room(half), self.EYE), ['0'], 'seen over a lower near wall')
        front = tower() + [wall(0, 0, c, 0, 32, -1) for c in (0, 1)]
        self.assertEqual(self.ask(room(front), self.EYE), ['0'], 'a tower with an outside')

    def test_gable(self):
        """The near wall ends in a slope: both triangles over it count."""
        gable = [[(0, 0, 1), (0, 16, 0), (0, 16, 1)], [(0, 0, 1), (0, 16, 1), (0, 16, 2)]]
        gable = [f if outward(f)[0] > 0 else [f[0], f[2], f[1]] for f in gable]
        far = [[(2, y, z) for _, y, z in f][::-1] for f in gable]
        body = tower(top=16)
        self.assertEqual(self.ask(room(body + far + gable), self.EYE), ['1'])
        self.assertEqual(self.ask(room(body + far), self.EYE), ['0'], 'without them the far gable shows')

    def test_stray(self):
        """One outward tile on the closed tower does not show it; a wall of them does."""
        stray = [wall(0, 0, 2, 0, 32, -1)]       # goes on beside the near wall, turned the other way
        self.assertEqual(self.ask(room(tower() + stray), self.EYE), ['1'])
        self.assertEqual(self.ask(room(tower() + stray + [wall(0, 0, 3, 0, 32, -1)]), self.EYE), ['0'])

    def test_malformed(self):
        good = room(tower())
        for at, value in ((RECORD + 0x40, 0), (RECORD + 0x40, 0x801ffffe), (LIST, 3), (LIST, 0x801ffffc),
                          (PIECE + 0x18, 0xffffff00), (PIECE + 0x14, 0), (PIECE + 0x14, 1)):
            ram = bytearray(good)
            struct.pack_into('<I', ram, at - BASE, value)
            self.assertEqual(self.ask(ram, self.EYE), ['bad'], hex(at))

    @unittest.skipUnless(DUMP.exists(), 'no level dumps')
    def test_reported_places(self):
        ram = DUMP.read_bytes()
        table = struct.unpack_from('<I', ram, 0x800da454 - BASE)[0]
        ids = [r for r in range(26, 41) if struct.unpack_from('<I', ram, table - BASE + 88 * r + 12)[0] & 8]
        for home, eye, gone in ((35, (79583, -3400, -40211), {34: (0, 2, 4), 30: (0, 4), 31: (0, 1, 2, 3)}),
                                (33, (80764, -3390, -75393), {34: (0, 2, 4), 30: (0, 4), 31: (0, 1, 2, 3)})):
            rooms = [r for r in ids if r != home]
            got = dict(zip(rooms, self.ask(ram, eye, [table + 88 * r for r in rooms])))
            for r, pieces in gone.items():
                self.assertEqual([got[r][p] for p in pieces], ['1'] * len(pieces), f'from room {home}: room {r}, {got[r]}')
            yard = 36 if home == 35 else 34
            self.assertIn('0', got[yard], 'the next yard still shows')


if __name__ == '__main__':
    unittest.main()
