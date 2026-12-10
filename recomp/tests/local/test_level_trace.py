"""D17BT: the decoded segment trace 0x80060980 on a small synthetic level
(no retail data). Walls are cell edges the segment cannot enter."""
import importlib.util
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
spec = importlib.util.spec_from_file_location('level_trace', ROOT / 'tools/local/level_trace.py')
lt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lt)
COLUMNS = 160


def build():
    """Box (0, 0, 0)-(4096, 2048, 2048), max y 2048 (y grows down). One row
    of cells along X at Z cell 0:
      column 0: floor 2 steps (y 1792), ceiling 14 (y 256)
      column 1: floor 3 steps (y 1664): a step of 128
      column 2: floor 6 steps (y 1280): a step of 384
      column 3: no cell (solid)
    Z cell 1 of column 0: a low ceiling (floor 2, ceiling 7: y 1792 / 1152)."""
    def entry(floor, ceil):
        return bytes([floor, 0, ceil, 0, 0, 0x80, 0x01])
    per_col = {0: ([(0, 0), (1, 1)], [entry(2, 14), entry(2, 7)]),
               1: ([(0, 0)], [entry(3, 14)]),
               2: ([(0, 0)], [entry(6, 14)])}
    head = struct.pack('<12i', 0, 0, 0, 0, 4096, 2048, 2048, 0, 1, 1, 0, 0)
    cols, data = bytearray(), bytearray()
    for k in range(COLUMNS):
        cells, ents = per_col.get(k, ([], []))
        cols += struct.pack('<Ihh', 0, len(cells), len(ents))
        for z, first in cells:
            data += bytes([z, first])
        for e in ents:
            data += e
    body = bytearray(head[:0x2c]) + cols + data
    while len(body) % 4:
        body += b'\0'
    body[0x28:0x2c] = struct.pack('<i', len(body))
    body += struct.pack('<3h', 0, -4096, 0) + struct.pack('<3h', 0, 4096, 0)
    return bytes(body)


class LevelTraceTest(unittest.TestCase):
    def setUp(self):
        self.t = lt.Tracer(build())

    def test_low_step_is_a_wall_for_a_low_segment(self):
        # 100 above column 0's floor: column 1's floor (y 1664) is above it.
        r = self.t.trace([500, 1692, 500], [1500, 1692, 500])
        self.assertEqual(r['code'], lt.HIT)
        self.assertEqual(r['point'], [1024, 1692, 500])      # the first unit across
        self.assertEqual(r['normal'], [-4096, 0, 0])

    def test_higher_segment_passes_the_step_and_meets_the_next(self):
        r = self.t.trace([500, 1492, 500], [2500, 1492, 500])
        self.assertEqual(r['code'], lt.HIT)
        self.assertEqual(r['point'], [2048, 1492, 500])     # the 384 step's face

    def test_missing_cell_is_solid(self):
        r = self.t.trace([500, 1200, 500], [3500, 1200, 500])
        self.assertEqual(r['code'], lt.HIT)
        self.assertEqual(r['point'], [3072, 1200, 500])
        self.assertEqual(r['normal'], [-4096, 0, 0])

    def test_going_down_stops_one_unit_short_of_the_edge(self):
        r = self.t.trace([2500, 1200, 500], [2500, 1200, -500])   # out of the box at z < 0
        self.assertEqual(r['code'], lt.HIT)
        self.assertEqual(r['point'], [2500, 1200, -1])
        self.assertEqual(r['normal'], [0, 0, 4096])

    def test_clear_and_down_the_steps(self):
        self.assertEqual(self.t.trace([2500, 1200, 500], [500, 1200, 500])['code'], lt.CLEAR)

    def test_low_ceiling_is_a_wall(self):
        # Column 0, Z cell 1 has its ceiling at y 1152: a segment at 1000 hits it.
        r = self.t.trace([500, 1000, 500], [500, 1000, 1500])
        self.assertEqual(r['code'], lt.HIT)
        self.assertEqual(r['point'], [500, 1000, 1024])
        self.assertEqual(r['normal'], [0, 0, -4096])

    def test_floor_and_ceiling_hits(self):
        r = self.t.trace([500, 1000, 500], [500, 2000, 500])
        self.assertEqual((r['code'], r['kind'], r['point'][1], r['normal']), (lt.HIT, 'floor', 1792, [0, -4096, 0]))
        r = self.t.trace([500, 1000, 500], [500, 0, 500])
        self.assertEqual((r['code'], r['kind'], r['point'][1], r['normal']), (lt.HIT, 'ceiling', 256, [0, 4096, 0]))

    def test_start_in_solid(self):
        self.assertEqual(self.t.trace([500, 1900, 500], [1500, 1900, 500])['code'], lt.START_SOLID)   # below the floor
        self.assertEqual(self.t.trace([3500, 1000, 500], [500, 1000, 500])['code'], lt.START_SOLID)   # no cell

    def test_query(self):
        code, e, f, c = self.t.query([500, 1000, 500])
        self.assertEqual((code, f, c), (0, 1792, 256))
        self.assertEqual(self.t.query([500, 1000, 1500])[0], 1)    # above the low ceiling


if __name__ == '__main__':
    unittest.main()
