"""D24J: HOG HEAVEN's forecourt comes from the disc, and the source holds no copy of its faces."""
import re
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
IMAGE = ROOT / 'disc/time-to-kill.bin'
sys.path.insert(0, str(ROOT / 'tools/local'))
import build_ttk_court as bc  # noqa: E402
from disc_lab import Disc  # noqa: E402


class CourtPack(unittest.TestCase):
    def test_another_level_file_is_refused(self):
        for data in (bytes(100), bytes(bc.SIZE)):
            with self.assertRaises(SystemExit):
                bc.build(data)

    @unittest.skipUnless(IMAGE.exists(), 'prepared owned disc required')
    def test_disc(self):
        disc = Disc(IMAGE)
        try:
            f = next(f for f in disc.files() if f['path'] == bc.LEVEL)
            data = bc.pack(bc.build(bytes(disc.read(f['lba'], f['size']))))
        finally:
            disc.close()
        self.assertEqual(data[:20], b'TTKCORT1' + struct.pack('<III', 1, 6, 329))
        self.assertEqual(len(data), 20 + 34 * 329)
        paints = set()
        for k in range(329):
            piece, n, *_, tex, flags, a, b, c, d = struct.unpack_from('<BB4b4B4bhH4I', data, 20 + 34 * k)
            self.assertLess(piece, 6)
            self.assertIn(n, (3, 4))
            self.assertGreater(tex, 0)
            paints |= {(a, b, c), (b, c, d)}
        # No source file holds three corners' paint in a row.
        for p in (ROOT / 'src/ttk').glob('hog_forecourt*'):
            words = [int(w, 16) for w in re.findall(r'0x[0-9a-f]{8}\b', p.read_text(encoding='utf-8'))]
            self.assertFalse(paints & set(zip(words, words[1:], words[2:])), p.name)


if __name__ == '__main__':
    unittest.main()
