"""D08G10: the LEVEL SELECT picture tool (its spots, pack and order; no game run)."""
import re, struct, sys, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HEADER = ROOT / 'psxrecomp/runtime/include/savestate.h'
sys.path.insert(0, str(ROOT / 'tools/local'))
import build_level_pictures as pics  # noqa: E402
import level_atlas  # noqa: E402


class LevelPictures(unittest.TestCase):
    def test_every_selectable_level_has_a_spot(self):
        self.assertEqual(sorted(pics.LEVELS), sorted(level_atlas.SELECTABLE))
        for n, spot in pics.chosen(pics.SPOTS.read_text()).items():
            self.assertEqual(len(spot), 6, n)

    def test_pack(self):
        size = pics.W * pics.H * 3
        data = pics.pack({3: b'b' * size, 1: b'a' * size})
        self.assertEqual(data[:8], pics.MAGIC)
        self.assertEqual(struct.unpack_from('<III', data, 8), (2, pics.W, pics.H))
        self.assertEqual(struct.unpack_from('<I', data, 20)[0], 1)
        self.assertEqual(len(data), 20 + 2 * (4 + size))
        with self.assertRaises(ValueError):
            pics.pack({1: b''})

    @unittest.skipUnless(HEADER.exists() and 'SAVESTATE_THUMB_W' in HEADER.read_text(), 'patched framework required')
    def test_size_is_the_thumbnail(self):
        text = HEADER.read_text()
        for name, value in (('W', pics.W), ('H', pics.H)):
            self.assertEqual(int(re.search(r'SAVESTATE_THUMB_%s (\d+)' % name, text).group(1)), value)


if __name__ == '__main__':
    unittest.main()
