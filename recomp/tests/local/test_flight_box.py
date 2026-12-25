"""D22I1: where the spawn tool puts flyers and turrets."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TTK = ROOT / 'src' / 'ttk'


class FlightBox(unittest.TestCase):
    def test_boxes(self):
        cxx = shutil.which('c++') or shutil.which('g++') or shutil.which('clang++')
        if not cxx:
            self.skipTest('no C++ compiler')
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'flight'
            subprocess.run([cxx, '-std=c++17', '-O1', '-Wall', '-Werror', '-I', str(TTK),
                            str(ROOT / 'tests/local/flight_box_native.cpp'), '-o', str(exe)], check=True)
            self.assertIn('PASS', subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout)

    def test_the_horde_block_keeps_its_layout(self):
        # Savestates carry the block: the flight zones and the scratch share
        # the node table's size instead of growing it.
        text = (TTK / 'spawn.inc').read_text()
        self.assertIn('cast_nodes_max=cast_nodes_cap-cast_zones_cap-2', text)
        self.assertIn('psx_mod_alloc_guest_memory_high(64+0x30+cast_rows_cap*0x30+cast_nodes_cap*32,16)', text)


if __name__ == '__main__':
    unittest.main()
