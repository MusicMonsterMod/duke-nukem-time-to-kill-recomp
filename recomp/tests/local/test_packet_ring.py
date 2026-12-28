"""D23AW1: in Classic two busy pictures do not fit the game's packet ring; the last one is drawn to its end first."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / 'psxrecomp/runtime'


class PacketRing(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'), 'gcc required')
    def test_a_finished_list_is_not_overwritten(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'ring'
            subprocess.run(['gcc', '-O1', '-Wall', '-I', str(RUNTIME / 'include'), '-I', str(RUNTIME / 'src'), str(ROOT / 'tests/local/packet_ring_native.c'),
                            str(RUNTIME / 'src/dma_gpu_ll.c'), '-o', str(exe)], check=True)
            r = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stdout)

    def test_the_composition_waits_for_the_last_picture(self):
        text = (ROOT / 'src/ttk/view_clock.inc').read_text()
        wait = text[text.index('void finish_lists(CPUState* c,u32 ret) {'):][:700]
        self.assertIn('psx_mod_gpu_list_walking()', wait)      # the list being read
        self.assertIn('0x800c8730u', wait)                     # and those still queued
        self.assertIn('psx_dispatch_call(c,0x800b0c08u,ret)', wait)
        comp = text[text.index('int comp(CPUState* c,u32) {'):]
        comp = comp[:comp.index('return 1;')]
        self.assertLess(comp.index('if(span) finish_lists(c,ret);'), comp.index('run_span(c,ret)'))
        self.assertLess(comp.index('if(span) finish_lists(c,ret);'), comp.index('comp_checked(c,ret)'))


if __name__ == '__main__':
    unittest.main()
