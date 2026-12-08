"""D17BT: the LEVELxx.COL reader on a small synthetic file (no retail data)."""
import importlib.util
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('level_collision', ROOT / 'tools/local/level_collision.py')
col = importlib.util.module_from_spec(spec)
spec.loader.exec_module(col)


def build():
    """Box (0, 0, 0)-(2048, 1024, 3072). Column 0: Z cell 0 a flat room (floor
    2 steps up, ceiling 6), Z cell 2 two stacked layers. Column 1: Z cell 0 a
    floor sloped by floor slope 1, split on x = z with a second triangle."""
    def entry(floor, fslope, ceil, cslope, flags4, light, flags6):
        return bytes([floor, fslope, ceil, cslope, flags4, light, flags6])
    c0_cells = [(0, 0), (2, 1)]
    c0_entries = [entry(2, 0, 6, 0, 0, 35, 0x01),
                  entry(1, 0, 4, 0, 8, 50, 0x00),     # lower layer first: floor 896, ceiling 512
                  entry(5, 0, 7, 0, 0, 40, 0x01)]     # upper layer: floor 384, ceiling 128
    c1_cells = [(0, 0)]
    c1_entries = [entry(2, 1, 6, 0, 0, 35, 0x80 | (0 << 5)),
                  entry(3, 0, 6, 0, 0, 35, 0x80 | (2 << 5) | 1)]
    head = struct.pack('<12i', 0, 0, 0, 0, 2048, 1024, 3072, 0, 2, 0, 0, 0)
    cols = bytearray()
    data = bytearray()
    for k in range(col.COLUMNS):
        cells, ents = ((c0_cells, c0_entries) if k == 0 else (c1_cells, c1_entries) if k == 1 else ([], []))
        cols += struct.pack('<Ihh', 0, len(cells), len(ents))
        for z, first in cells:
            data += bytes([z, first])
        for e in ents:
            data += e
    body = bytearray(head[:0x2c]) + cols + data
    while len(body) % 4:
        body += b'\0'
    offset = len(body)
    body[0x28:0x2c] = struct.pack('<i', offset)
    body += struct.pack('<3h', 0, 4096, 0) + struct.pack('<3h', -512, 4096, 0)
    return bytes(body)


class LevelCollisionTest(unittest.TestCase):
    def setUp(self):
        self.c = col.Collision(build())

    def test_layout(self):
        s = self.c.summary()
        self.assertTrue(s['layout_ok'])
        self.assertEqual(s['cells'], 3)
        self.assertEqual(s['entries'], 5)

    def test_flat_floor_and_ceiling(self):
        f, c, e = self.c.floor_at(500, 500, 700)
        self.assertEqual((f, c), (1024 - 2 * 128, 1024 - 6 * 128))
        self.assertEqual(e[5], 35)

    def test_outside(self):
        self.assertIsNone(self.c.floor_at(500, 1500, 700))   # Z cell 1 has no cell
        self.assertIsNone(self.c.floor_at(-10, 500, 700))

    def test_stacked_layers(self):
        self.assertEqual(self.c.floor_at(500, 2500, 300)[:2], (384, 128))     # on the upper layer
        self.assertEqual(self.c.floor_at(500, 2500, 800)[:2], (896, 512))     # below it
        self.assertIsNone(self.c.floor_at(500, 2500, 50))                     # above every ceiling

    def test_split_and_slope(self):
        # Triangle 2 (z >= x): flat floor 3 steps up.
        self.assertEqual(self.c.floor_at(1024 + 100, 900, 700)[0], 1024 - 3 * 128)
        # Triangle 0 (z < x): floor slope 1 (-512, 4096, 0) from the cell corner:
        # at 512 across the floor lies 64 lower.
        self.assertEqual(self.c.floor_at(1024 + 512, 100, 700)[0], 1024 - 2 * 128 + 64)


if __name__ == '__main__':
    unittest.main()
