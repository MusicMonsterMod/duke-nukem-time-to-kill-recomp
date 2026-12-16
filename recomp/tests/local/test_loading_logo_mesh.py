"""D17U2: the loading logo's mesh is closed, wound outward and samples its
atlas regions only; the header matches its build script and the stored atlas."""
import pathlib
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
HEADER = ROOT / 'src/ttk/loading_logo_mesh.h'
SCRIPT = ROOT / 'assets/models/loading_logo/build_logo.py'


def parse(text):
    w, h = (int(x) for x in re.search(r'loading_logo_atlas_w=(\d+), loading_logo_atlas_h=(\d+)', text).groups())
    regions = [tuple(map(int, m)) for m in re.findall(r'\{(\d+),(\d+),(\d+),(\d+)\}',
                                                       text.split('loading_logo_regions')[1].split(';')[0])]
    tris = []
    for line in text.split('loading_logo_mesh[]={')[1].split('};')[0].strip().splitlines():
        nums = [float(x) for x in re.findall(r'-?\d+\.\d+', line)]
        region = int(re.search(r'\},(\d+)\},$', line).group(1))
        tris.append(([nums[k * 5:k * 5 + 5] for k in range(3)], region))
    atlas = re.findall(r'0x[0-9a-f]{8}', text.split('loading_logo_atlas[]={')[1])
    return w, h, regions, tris, atlas


class LoadingLogoMeshTest(unittest.TestCase):
    def setUp(self):
        self.w, self.h, self.regions, self.tris, self.atlas = parse(HEADER.read_text())

    def test_closed_and_outward(self):
        key = lambda v: tuple(round(c, 2) for c in v[:3])
        edges = {}
        for vs, _ in self.tris:
            for k in range(3):
                e = (key(vs[k]), key(vs[(k + 1) % 3]))
                edges[e] = edges.get(e, 0) + 1
        self.assertEqual([e for e, n in edges.items() if edges.get((e[1], e[0]), 0) != n], [])
        vol = 0.0
        for vs, _ in self.tris:
            a, b, c = (v[:3] for v in vs)
            vol += (a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])) / 6
        self.assertGreater(vol, 0)

    def test_uvs_inside_regions(self):
        self.assertEqual(len(self.atlas), self.w * self.h)
        for vs, r in self.tris:
            x, y, w, h = self.regions[r]
            self.assertLessEqual(x + w, self.w)
            self.assertLessEqual(y + h, self.h)
            for v in vs:
                self.assertTrue(x <= v[3] <= x + w and y <= v[4] <= y + h, (v, self.regions[r]))

    def test_header_matches_script(self):
        # The script writes fixed paths: run it on a copy of the tree's layout.
        with tempfile.TemporaryDirectory() as tmp:
            t = pathlib.Path(tmp)
            (t / 'assets/models/loading_logo').mkdir(parents=True)
            (t / 'src/ttk').mkdir(parents=True)
            script = t / 'assets/models/loading_logo/build_logo.py'
            script.write_text(SCRIPT.read_text())
            (t / 'assets/models/loading_logo/logo-atlas.png').write_bytes((SCRIPT.parent / 'logo-atlas.png').read_bytes())
            subprocess.run([sys.executable, str(script)], check=True, capture_output=True)
            self.assertEqual((t / 'src/ttk/loading_logo_mesh.h').read_text(), HEADER.read_text())


if __name__ == '__main__':
    unittest.main()
