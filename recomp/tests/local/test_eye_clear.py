"""D24W3: the first-person eye stays in open space (src/ttk/eye_clear.h). On a
synthetic level: under a ceiling, beside a lintel, on the way through a
doorway, in a low space, and untouched where it is clear. With the owned disc,
random bodies and eyes in every level: never in the level's solid parts and
never nearer to the ceiling over it than the near plane reaches."""
import argparse
import importlib.util
import math
import random
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('test_collision_view', Path(__file__).resolve().parent / 'test_collision_view.py')
tcv = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tcv)
lc, build = tcv.lc, tcv.tlt.build
CLEAR = 64

# The collision view test's file reader, asked "bx by bz ex ey ez" a line.
SOURCE = tcv.SOURCE[:tcv.SOURCE.index('    if(argc>2)')].replace('"collision_view.h"', '"eye_clear.h"') + r'''
    double b[3],e[3];
    while(std::scanf("%lf %lf %lf %lf %lf %lf",b,b+1,b+2,e,e+1,e+2)==6) {
        const auto s=ttk::eye_clear(col,b,e);
        std::printf("%d %.4f %.4f %.4f\n",s==ttk::EyeSpace::held?1:s==ttk::EyeSpace::clear?0:-1,e[0],e[1],e[2]);
    }
    return 0;
}
'''


class EyeClear(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        p = Path(cls.tmp.name)
        (p / 'eye.cpp').write_text(SOURCE)
        cls.exe = p / 'eye'
        subprocess.run(['c++', '-std=c++17', '-O1', '-I', str(ROOT / 'src/ttk'), str(p / 'eye.cpp'), '-o', str(cls.exe)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def ask(self, data, pairs):
        f = Path(self.tmp.name) / 'level.col'
        f.write_bytes(data)
        text = '\n'.join(' '.join(map(str, [*b, *e])) for b, e in pairs) + '\n'
        out = subprocess.run([str(self.exe), str(f)], input=text, capture_output=True, text=True, check=True).stdout.split('\n')
        return [(int(v[0]), [float(q) for q in v[1:]]) for v in (l.split() for l in out[:len(pairs)])]

    def one(self, body, eye):
        return self.ask(build(), [(body, eye)])[0]

    # build(): X column 0, Z cell 0: floor y 1792, ceiling 256; Z cell 1 beyond
    # z 1024: ceiling 1152 (a lintel); column 1: floor 1664, ceiling 256.
    def test_a_clear_eye_is_not_touched(self):
        eye = [512.25, 1000.5, 500.75]
        self.assertEqual(self.one([500, 1300, 500], eye), (0, eye))

    def test_under_a_ceiling(self):
        for y in (400 - CLEAR - 60, 257, 256, 100, -200):
            moved, eye = self.one([500, 600, 500], [500, y, 500])
            self.assertEqual((moved, eye), (1, [500, 256 + CLEAR, 500]) if y < 256 + CLEAR else (0, [500, y, 500]))

    def test_climbing_out_from_under_a_lintel(self):
        # The body in the high room close to the low one, the eye over it and
        # 53 behind it: inside the wall above the lintel (the reported case).
        moved, eye = self.one([500, 1140, 976], [500, 840, 1029])
        self.assertEqual(moved, 1)
        self.assertAlmostEqual(eye[1], 840)
        self.assertAlmostEqual(eye[2], 1024 - CLEAR, delta=0.5)
        # Still under the lintel: below its edge, not in the wall.
        moved, eye = self.one([500, 1300, 1100], [500, 1010, 1100])
        self.assertEqual((moved, eye), (1, [500, 1152 + CLEAR, 1100]))

    def test_a_lintel_beside_the_eye_bends_it_down_smoothly(self):
        last = None
        for z in range(900, 1200, 4):
            _, eye = self.one([500, 1500, z], [500, 1160, z])
            self.assertLessEqual(eye[1], 1152 + CLEAR + 0.01)
            if last is not None:
                self.assertLess(abs(eye[1] - last), 45)
            last = eye[1]
        self.assertEqual(last, 1152 + CLEAR)

    def test_no_answer_from_inside_the_level(self):
        for body in ([500, 100, 500], [3500, 1000, 500]):
            eye = [500, 90, 500]
            self.assertEqual(self.one(body, eye), (-1, eye))

    def test_every_level(self):
        try:
            levels = lc.load(argparse.Namespace(dir=None))
        except (Exception, SystemExit):
            self.skipTest('no owned disc (local only)')
        self.assertGreater(len(levels), 10)
        held = 0
        for n, data in sorted(levels.items()):
            data = bytes(data)
            col, rnd, pairs = lc.Collision(data), random.Random(n), []
            cells = [(k, zc) for k, c in enumerate(col.columns) for zc, _ in c['cells']]
            while len(pairs) < 3000:
                k, zc = rnd.choice(cells)
                x, z = col.min[0] + k * 1024 + rnd.randrange(1024), col.min[2] + zc * 1024 + rnd.randrange(1024)
                layers = [q for q in col.layers(x, z) if q[0] - max(q[1], col.min[1]) >= 300]
                if not layers:
                    continue
                floor, ceiling, _ = rnd.choice(layers)
                y = rnd.randint(int(max(ceiling, col.min[1])) + 8, int(floor) - 8)
                a, r = rnd.uniform(0, 2 * math.pi), rnd.uniform(0, 200)
                pairs.append(([x, y, z], [round(x + math.cos(a) * r, 2), max(y - rnd.randint(0, 340), col.min[1]), round(z + math.sin(a) * r, 2)]))
            solid = near = 0
            for (body, _), (moved, eye) in zip(pairs, self.ask(data, pairs)):
                held += moved == 1
                at = [math.floor(v) for v in eye]
                open_layer = [q for q in col.layers(at[0], at[2]) if q[1] <= eye[1] <= q[0]]
                solid += not open_layer
                near += bool(open_layer) and eye[1] - open_layer[0][1] < min(CLEAR, (open_layer[0][0] - open_layer[0][1]) / 2) - 2
            with self.subTest(level=n):
                # A random body can start exactly on a solid cell's edge or a plane.
                self.assertLessEqual(solid + near, 1)
        self.assertGreater(held, 1000)


if __name__ == '__main__':
    unittest.main()
