"""D17CK, D17CN: the repaired wall tiles' pack (build_ttk_walls.py) and its lookup
(wall_art.h). The lookup and the tile helpers need no disc; the pack itself is
checked only where the owned disc is prepared."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import build_ttk_walls as walls  # noqa: E402

DISC = ROOT / 'disc/time-to-kill.bin'


class Lookup(unittest.TestCase):
    def test_a_face_needs_its_offset_and_its_own_record(self):
        source = r'''
#include "wall_art.h"
#include <cassert>
using namespace ttk;
int main() {
    assert(!wall_art_level(1));   // no pack loaded: nothing to draw
    static const WallArtFace f[3]={{8,{1,2}},{16,{3,4}},{40,{5,6}}};
    static const WallArtLevel l[1]={{10,f,3}};
    wall_art_levels=l;wall_art_level_count=1;
    assert(wall_art_level(10)==l && !wall_art_level(1));
    assert(wall_art_face(l[0],8,1,2)==f && wall_art_face(l[0],16,3,4)==f+1 && wall_art_face(l[0],40,5,6)==f+2);
    assert(!wall_art_face(l[0],16,3,5) && !wall_art_face(l[0],16,2,4));   // another record at the same place
    assert(!wall_art_face(l[0],0,1,2) && !wall_art_face(l[0],24,3,4) && !wall_art_face(l[0],48,5,6) && !wall_art_face(l[0],0xfffffff8u,1,2));
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            src, exe = Path(tmp) / 'a.cpp', Path(tmp) / 'a'
            src.write_text(source)
            subprocess.run(['c++', '-std=c++17', '-UNDEBUG', '-I', str(ROOT / 'src/ttk'), str(src), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


class Tiles(unittest.TestCase):
    def test_tidy_fills_holes_and_drops_specks_but_keeps_the_sky(self):
        o, p = None, (9.0, 9.0, 9.0)
        tile = [[o] * 8, [o, o, p, o, o, o, o, o], [o] * 8, [p] * 8, [p, p, p, o, p, p, p, p], [p] * 8]
        out = walls.tidy(tile, rows=3)
        self.assertEqual(out[:3], [[o] * 8] * 3)
        self.assertEqual(out[3:], [[p] * 8] * 3)

    def test_black_goes_only_where_it_reaches_the_top(self):
        k, p = (0.0, 0.0, 0.0), (9.0, 9.0, 9.0)
        out = walls.black_to_clear([[k, k, k], [k, p, p], [p, p, k]])
        self.assertEqual(out, [[None] * 3, [None, p, p], [p, p, k]])

    def test_black_paint_stays_opaque(self):
        self.assertEqual((walls.pack_texel(None), walls.pack_texel((0.0, 0.0, 0.0))), (0, 0x8000))


@unittest.skipUnless(DISC.is_file(), 'needs the owned disc')
class Pack(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.pack = walls.build(DISC)

    def test_tiles_stay_in_the_free_area_and_do_not_overlap(self):
        seen = set()
        for x, y, tile in self.pack.tiles:
            for v in range(len(tile)):
                for u in range(len(tile[0])):
                    at = (x + u, y + v)
                    self.assertTrue(256 <= at[0] < 448 and 256 <= at[1] < 480)
                    self.assertNotIn(at, seen)
                    seen.add(at)

    def test_every_bank_corner_lies_in_a_tile(self):
        boxes = [(x - 256, y - 256, len(t[0]), len(t)) for x, y, t in self.pack.tiles]
        for faces in self.pack.faces.values():
            for offset, (_, page, _, uv, bank) in faces.items():
                self.assertEqual(bank == 1, page == walls.BANK_PAGE)
                if bank:
                    self.assertTrue(any(all(x <= u < x + w and y <= v < y + h for u, v in uv) for x, y, w, h in boxes),
                                    f'{offset:#x}: {uv}')

    def test_the_measured_faces(self):
        self.assertEqual({n: len(f) for n, f in self.pack.faces.items()}, {0: 3, 1: 22, 5: 1, 9: 1, 10: 112, 11: 5, 13: 1})
        data = self.pack.write()
        self.assertEqual(data[:8], b'TTKWALL1')
        self.assertEqual(struct.unpack_from('<I', data, 8)[0], 9)

    def test_the_alley_curb_is_the_neighbor_cells(self):
        """D17CN: only the texture changes, to the one of the cell beside it."""
        disc = walls.Disc(DISC)
        try:
            files = {f['path']: f for f in disc.files()}
            for number, offset, tex, neighbor in walls.CURB:
                level = walls.Level(disc, files, number)
                words, page, clut, uv, bank = self.pack.faces[number][offset]
                self.assertEqual((words[1], bank), (tex, 0))
                self.assertEqual((uv, clut, page), level.entry(level.record(neighbor)[1]))
                # The two cells share an edge: corners 2 and 3 are the next cell's 0 and 1.
                a, b = (struct.pack('<I', level.record(o)[0]) for o in (neighbor, offset))
                self.assertEqual(a[2:], b[:2])
        finally:
            disc.close()

    def test_the_tunnel_rail_runs_on(self):
        """D17CN: the two triangles show what the quad under them shows."""
        disc = walls.Disc(DISC)
        try:
            level = walls.Level(disc, {f['path']: f for f in disc.files()}, 0)
        finally:
            disc.close()
        quad = struct.pack('<I', level.record(0x3b124)[0])
        uv, clut, page = level.entry(level.record(0x3b124)[1])
        for offset in (0x3b168, 0x3b198):
            words, tpage, palette, corners, bank = self.pack.faces[0][offset]
            self.assertEqual((tpage, palette, bank), (page, clut, 0))
            for vertex, corner in zip(struct.pack('<I', words[0])[:3], corners):
                self.assertEqual(corner, uv[quad.index(vertex)])

    def test_the_roman_statues_are_whole(self):
        """D17CP: the left-over triangles show the quads under them; the odd foot is the statue's own."""
        disc = walls.Disc(DISC)
        try:
            level = walls.Level(disc, {f['path']: f for f in disc.files()}, 11)
        finally:
            disc.close()
        faces = self.pack.faces[11]
        for offset, under in ((0x2f470, 0x2f2cc), (0x2f478, 0x2f444), (0x2f480, 0x2f2bc), (0x2f488, 0x2f45c)):
            quad = struct.pack('<I', level.record(under)[0])
            uv, clut, page = level.entry(level.record(under)[1])
            words, tpage, palette, corners, bank = faces[offset]
            self.assertEqual((tpage, palette, bank), (page, clut, 0))
            tri = struct.pack('<I', words[0])[:3]
            self.assertIn({quad.index(v) for v in tri}, ({0, 1, 2}, {1, 2, 3}))   # one of the quad's drawn halves
            for vertex, corner in zip(tri, corners):
                self.assertEqual(corner, uv[quad.index(vertex)])
        # The foot runs on from the cell above it: same columns, the next 32 rows.
        above = level.entry(level.record(0x2f88c)[1])[0]
        self.assertEqual(faces[0x2f844][3], [(u, v + 32) for u, v in above])


if __name__ == '__main__':
    unittest.main()
