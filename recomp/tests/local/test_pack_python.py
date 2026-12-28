"""D24: the disc packs build in a plain Python (no numpy, no Pillow), byte for byte."""
import math, random, struct, subprocess, sys, tempfile, unittest, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / 'tools/local'
IMAGE, EXE = ROOT / 'disc/time-to-kill.bin', ROOT / 'disc/SLUS_005.83'
INDEXED = ('assets/sky/la-skyline.png', 'assets/props/cart-skull.png', 'assets/hidden-levels/true-grit-totem-wing.png')
sys.path.insert(0, str(TOOLS))
import np_lite as lite
from build_ttk_inv_icons import read_indexed_png

try:
    import numpy
except ImportError:
    numpy = None
try:
    from PIL import Image
except ImportError:
    Image = None

# Blocks the two packages, whatever is installed, then runs the script given.
PLAIN = '''
import runpy, sys
sys.modules['numpy'] = sys.modules['PIL'] = None
sys.argv = sys.argv[1:]
runpy.run_path(sys.argv[0], run_name='__main__')
'''


def indexed_png(path, w, h, depth, rows, palette, clear=None, text=None):
    """rows: (filter, bytes already filtered) per line."""
    def chunk(tag, body):
        return struct.pack('>I', len(body)) + tag + body + struct.pack('>I', zlib.crc32(tag + body))
    data = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, depth, 3, 0, 0, 0))
    data += chunk(b'PLTE', bytes(palette))
    data += chunk(b'tRNS', clear) if clear is not None else b''
    data += chunk(b'tEXt', text) if text else b''
    packed = zlib.compress(b''.join(bytes([kind]) + line for kind, line in rows))
    path.write_bytes(data + chunk(b'IDAT', packed[:9]) + chunk(b'IDAT', packed[9:]) + chunk(b'IEND', b''))


class IndexedPng(unittest.TestCase):
    def test_depths_text_and_transparency(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'a.png'
            # 5 pixels a line: 4-bit with the last nibble unused; "up" on the second line.
            indexed_png(path, 5, 2, 4, [(0, b'\x01\x23\x40'), (2, b'\x11\x00\x00')], range(48), b'\xff\0\xff', b'faces\x003,1')
            self.assertEqual(read_indexed_png(path), (5, 2, [0, 1, 2, 3, 4, 1, 2, 2, 3, 4], list(range(48)),
                                                      {'faces': '3,1', 'transparency': 1}))
            indexed_png(path, 9, 1, 1, [(0, b'\xa5\x80')], range(6), b'\x80\0')
            _, _, pixels, _, info = read_indexed_png(path)
            self.assertEqual(pixels, [1, 0, 1, 0, 0, 1, 0, 1, 1])
            self.assertEqual(info, {'transparency': b'\x80\0'})
            indexed_png(path, 2, 1, 8, [(5, b'\0\0')], range(6))
            with self.assertRaises(SystemExit):
                read_indexed_png(path)

    @unittest.skipUnless(Image, 'Pillow required')
    def test_same_as_pillow(self):
        rng = random.Random(24)
        with tempfile.TemporaryDirectory() as tmp:
            paths = [ROOT / name for name in INDEXED]
            for depth in (1, 2, 4, 8):
                for clear in (None, b'\0', b'\xff\0\xff', b'\xff\xff', b'\x10\xff'):
                    path = Path(tmp) / f'{len(paths)}.png'
                    stride = (13 * depth + 7) // 8
                    indexed_png(path, 13, 10, depth, [(y % 5, rng.randbytes(stride)) for y in range(10)],
                                rng.randbytes(3 << depth), clear, b'key\0value')
                    paths.append(path)
            for path in paths:
                with self.subTest(path=path.name), Image.open(path) as im:
                    w, h, pixels, palette, info = read_indexed_png(path)
                    self.assertEqual((im.mode, im.size), ('P', (w, h)))
                    self.assertEqual(pixels, list(im.tobytes()))
                    self.assertEqual(palette, im.getpalette()[:len(palette)])
                    self.assertEqual(info.get('transparency'), im.info.get('transparency'))
                    for key in im.text:
                        self.assertEqual(info[key], im.text[key])


class LiteArrays(unittest.TestCase):
    def test_refuses_what_it_does_not_cover(self):
        with self.assertRaises(ValueError):
            lite.zeros(3) + lite.zeros(4)
        with self.assertRaises(ValueError):
            lite.eye(3) @ lite.zeros(4)
        with self.assertRaises(ValueError):
            bool(lite.zeros(3) > 0)
        with self.assertRaises(TypeError):
            lite.array([[[1.0]]])
        with self.assertRaises(TypeError):
            lite.eye(3) == lite.eye(3)
        with self.assertRaises(ValueError):
            lite.linalg.svd(lite.zeros((3, 3)))

    @unittest.skipUnless(numpy, 'numpy required')
    def test_same_as_numpy(self):
        rng = random.Random(24)
        num = lambda: rng.uniform(-5, 5)
        cases = {
            'matrix @ matrix': lambda np, m, n, v, w, p: m @ n, 'transposed @': lambda np, m, n, v, w, p: m.T @ n,
            'matrix @ vector': lambda np, m, n, v, w, p: m @ v, 'vector @ matrix': lambda np, m, n, v, w, p: v @ m,
            'vector @ vector': lambda np, m, n, v, w, p: v @ w, 'points': lambda np, m, n, v, w, p: p @ m.T + v,
            'not 3 wide': lambda np, m, n, v, w, p: p.T @ p, 'numbers': lambda np, m, n, v, w, p: 2 - (3 * v - w / 2) * (1 / v),
            'negative': lambda np, m, n, v, w, p: -m + 1, 'by column': lambda np, m, n, v, w, p: p / p[:, :1],
            'eye': lambda np, m, n, v, w, p: np.eye(3) + m, 'cross': lambda np, m, n, v, w, p: np.cross(v, w),
            'cross, list': lambda np, m, n, v, w, p: np.cross(v, [0, 1, 0]),
            'norm': lambda np, m, n, v, w, p: np.linalg.norm(v), 'trace': lambda np, m, n, v, w, p: np.trace(m),
            'argmax': lambda np, m, n, v, w, p: np.argmax(np.diag(m)), 'column': lambda np, m, n, v, w, p: p[:, 1],
            'element': lambda np, m, n, v, w, p: m[2, 1], 'last row': lambda np, m, n, v, w, p: p[-1],
            'two columns': lambda np, m, n, v, w, p: p[:, [0, 2]], 'extremes': lambda np, m, n, v, w, p: p.max() - p[:, 0].min(),
            'chosen rows': lambda np, m, n, v, w, p: p[p[:, 2] >= p[:, 2].max() - 3],
            'slices': lambda np, m, n, v, w, p: p[1:3] - p[2:4], 'steps': lambda np, m, n, v, w, p: np.diff(p, axis=0),
            'joined': lambda np, m, n, v, w, p: np.concatenate((p, m)), 'columns': lambda np, m, n, v, w, p: np.column_stack([v, w, -v]),
            'found, right': lambda np, m, n, v, w, p: np.searchsorted([0, 2, 2, 5], 2, 'right'),
            'found, left': lambda np, m, n, v, w, p: np.searchsorted([0, 2, 2, 5], 2),
            'clip': lambda np, m, n, v, w, p: np.clip(v[0], -1.0, 1.0),
            'polar factor': lambda np, m, n, v, w, p: (lambda s: s[0] @ s[2])(np.linalg.svd(m)),
            'svd': lambda np, m, n, v, w, p: (lambda s: (s[0] * s[1]) @ s[2])(np.linalg.svd(m)),
            'singular values': lambda np, m, n, v, w, p: np.linalg.svd(m)[1],
        }

        def division(np, *_):
            a, b = np.array([0.0, 2.0, -3.0]), np.array([4.0, 0.0, -6.0])
            with np.errstate(divide='ignore', invalid='ignore'):
                return np.where(a * b > 0, 3 / (1 / a + 2 / b), 0)

        def stores(np, m, *_):
            z = np.zeros_like(m)
            z[1], z[0, 2] = m[2], 7
            q = np.zeros(4)
            q[1 + 2] -= 4
            return np.concatenate((z[0], z[1], z[2], q))
        cases.update(division=division, stores=stores)
        for _ in range(40):
            rows = lambda n: [[num() for _ in range(3)] for _ in range(n)]
            args = rows(3), rows(3), rows(1)[0], rows(1)[0], rows(6)
            for name, run in cases.items():
                with self.subTest(name):
                    want = numpy.asarray(run(numpy, *(numpy.array(a, float) for a in args)))
                    got = run(lite, *(lite.array(a, float) for a in args))
                    self.assertEqual(getattr(got, 'shape', ()), want.shape)
                    got = numpy.array(got.tolist() if isinstance(got, lite.Array) else got)
                    self.assertLess(numpy.abs(got - want).max(), 1e-11)


@unittest.skipUnless(IMAGE.exists() and EXE.exists(), 'prepared owned disc required')
class PlainPython(unittest.TestCase):
    def build(self, tmp, name, *args, plain=True):
        out = Path(tmp) / f'{name}{plain}.pack'
        head = [sys.executable, '-c', PLAIN] if plain else [sys.executable]
        subprocess.run([*head, str(TOOLS / name), *args, str(out)], check=True, capture_output=True, cwd=tmp)
        return out.read_bytes()

    def test_sky_and_look_need_no_pillow(self):
        with tempfile.TemporaryDirectory() as tmp:
            for name, magic in (('build_ttk_sky.py', b'TTKSKY'), ('build_ttk_look.py', b'TTKLOOK2')):
                self.assertTrue(self.build(tmp, name, '--image', str(IMAGE), '--output').startswith(magic), name)

    @unittest.skipUnless(numpy, 'numpy required')
    def test_animation_pack_is_the_same_without_numpy(self):
        args = 'ttk_crouch_walk.py', '--image', str(IMAGE), '--exe', str(EXE), '--host-pack'
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(self.build(tmp, *args), self.build(tmp, *args, plain=False))


class KneeTwist(unittest.TestCase):
    def test_same_pick_as_trying_every_half_degree(self):
        import ttk_crouch_walk as cw
        np, rng = cw.np, random.Random(24)
        leg = cw.Leg.__new__(cw.Leg)
        leg.hip_offset, leg.thigh, leg.shin = (np.array(v, float) for v in ([-60, 30, 0], [-4, 230, 6], [2, 225, -9]))
        spin = lambda: cw.rot_y(rng.uniform(-180, 180)) @ cw.rot_x(rng.uniform(-180, 180))
        for _ in range(25):
            pelvis, at = spin(), np.array([0.0, -500.0, 0.0])
            target = np.array([rng.uniform(-150, 150), rng.uniform(-250, 0), rng.uniform(-150, 150)])
            forward = spin() @ np.array([0.0, 0.0, 1.0])
            hip, knee, _, _ = leg.solve(pelvis, at, target, np.eye(3), forward)
            way = target - (pelvis @ leg.hip_offset + at)
            base = cw.align(leg.thigh + knee @ leg.shin, way)
            every = [cw.axis_angle(way, k * math.pi / 360) @ base for k in range(720)]
            scores = [float((m @ leg.thigh) @ forward) for m in every]
            want, got = pelvis.T @ every[scores.index(max(scores))], hip
            self.assertEqual([list(r) for r in got], [list(r) for r in want])


if __name__ == '__main__':
    unittest.main()
