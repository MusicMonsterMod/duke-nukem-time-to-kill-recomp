"""D24J: the palette pack comes from the disc, and the source holds no copy of it."""
import re
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
IMAGE = ROOT / 'disc/time-to-kill.bin'
sys.path.insert(0, str(ROOT / 'tools/local'))
import build_ttk_palettes as bp  # noqa: E402
from disc_lab import Disc  # noqa: E402


class FakeDisc:
    """Raw images whose palettes are all one ramp, except the places in `odd`."""

    def __init__(self, odd=()):
        self.odd = odd

    def files(self):
        return [{'path': f'/D0/DB{n:02d}/DB{n:02d}{h};1', 'lba': (n, h[0]), 'size': w * 512}
                for n in (0, 3, 6) for h, w in (('A.RAW', bp.A_W), ('B.RAW', bp.B_W))]

    def read(self, lba, size):
        data = bytearray(size)
        for _, places in bp.PALETTES:
            for place in places:
                level, x, y = place
                if (level, 'A') == lba:
                    at = (y * bp.A_W + x - 512) * 2
                    data[at:at + 32] = struct.pack('<16H', *(i + 1 + (place in self.odd) for i in range(16)))
        return bytes(data)


class PalettePack(unittest.TestCase):
    def test_format(self):
        data = bp.build(FakeDisc())
        self.assertEqual(data[:16], b'TTKPALS1' + struct.pack('<II', 1, 4))
        self.assertEqual(struct.unpack('<64H', data[16:]), tuple(range(1, 17)) * 4)

    def test_disagreeing_disc_is_refused(self):
        with self.assertRaises(SystemExit):
            bp.build(FakeDisc(odd=[(3, 896, 236)]))

    @unittest.skipUnless(IMAGE.exists(), 'prepared owned disc required')
    def test_disc(self):
        disc = Disc(IMAGE)
        try:
            data = bp.build(disc)
            pads = 0
            for f in disc.files():   # every level with the pad's disc has its two frame ramps too
                if re.search(r'/DB\d\d[AB]\.RAW;1$', f['path']):
                    raw = disc.read(f['lba'], f['size'])
                    found = [raw.find(data[16 + 32 * i:48 + 32 * i]) >= 0 for i in range(3)]
                    self.assertIn(sum(found), (0, 3), f['path'])
                    pads += found[0]
        finally:
            disc.close()
        self.assertGreater(pads, 15)
        self.assertEqual(struct.unpack_from('<H', data, 16)[0] >> 15, 1)
        # No source file names four of its colors in a row.
        words = struct.unpack('<64H', data[16:])
        text = '\n'.join(p.read_text(encoding='utf-8') for p in (ROOT / 'src/ttk').glob('*')
                         if p.name in ('teleport_pads.h', 'sky_borrow.h', 'sky_borrow.cpp', 'disc_palettes.h', 'disc_palettes.cpp'))
        for i in range(0, 48):
            self.assertNotIn(','.join(f'0x{w:04x}' for w in words[i:i + 4]), text)


if __name__ == '__main__':
    unittest.main()
