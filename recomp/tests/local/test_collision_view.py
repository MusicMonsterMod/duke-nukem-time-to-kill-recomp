"""D17BT1: the collision view's decode (src/ttk/collision_view.h) against the
D17BT reader (tools/local/level_collision.py): the same layers, floors and
ceilings at the same points, and the walking rule on a synthetic level (a
step of 128, a step of 384, a missing cell, a low ceiling). With the owned
disc's collision files extracted locally (research/d61a/disc), every level
is compared at random points too; CI has no retail data and skips that."""
import argparse
import importlib.util
import random
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
spec = importlib.util.spec_from_file_location('level_collision', ROOT / 'tools/local/level_collision.py')
lc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lc)
spec = importlib.util.spec_from_file_location('test_level_trace', Path(__file__).resolve().parent / 'test_level_trace.py')
tlt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tlt)
DISC = ROOT.parent / 'research/d61a/disc'

SOURCE = r'''
#include "collision_view.h"
#include <cstdio>
#include <cstring>
#include <vector>
// The file in memory; column k's data found by walking the columns before
// it, as level_collision.py does (in game the loader stores the address).
struct FileMem {
    std::vector<uint8_t> d;std::vector<uint32_t> at;
    uint8_t u8(uint32_t a) const {return a<d.size()?d[a]:0;}
    int16_t s16(uint32_t a) const {return int16_t(u8(a)|u8(a+1)<<8);}
    int32_t s32(uint32_t a) const {return int32_t(uint32_t(u8(a))|uint32_t(u8(a+1))<<8|uint32_t(u8(a+2))<<16|uint32_t(u8(a+3))<<24);}
    bool column(int k,uint32_t* cells,int* n,uint32_t* entries) const {
        *n=s16(0x2c+8*k+4);*cells=at[k];*entries=at[k]+2u*uint32_t(*n);return true;
    }
};
int main(int argc,char** argv) {
    FileMem m;
    FILE* f=std::fopen(argv[1],"rb");if(!f) return 2;
    int c;while((c=std::fgetc(f))!=EOF) m.d.push_back(uint8_t(c));std::fclose(f);
    uint32_t at=0x2c+8*160;
    for(int k=0;k<160;++k) {m.at.push_back(at);at+=2*m.s16(0x2c+8*k+4)+7*m.s16(0x2c+8*k+6);}
    ttk::colview::Collision<FileMem> col(m,0);
    if(!col.sane()) return 3;
    if(argc>2) { // D10J: lines "x y z x y z", answered "code t"
        double a[3],b[3],t;
        while(std::scanf("%lf %lf %lf %lf %lf %lf",a,a+1,a+2,b,b+1,b+2)==6) {const int r=col.ray(a,b,t);std::printf("%d %.6f\n",r,t);}
        return 0;
    }
    char op;long x,z,y;
    while(std::scanf(" %c %ld %ld %ld",&op,&x,&z,&y)==4) {
        if(op=='L') {
            ttk::colview::Layer l[16];const int n=col.layers(int32_t(x),int32_t(z),l,16);
            std::printf("%d",n);
            for(int i=0;i<n;++i) std::printf(" %d %d %u",l[i].floor,l[i].ceiling,l[i].entry);
            std::printf("\n");
        } else std::printf("%d\n",int(col.walk(int32_t(x),int32_t(z),int32_t(y))));
    }
    return 0;
}
'''


class CollisionView(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        p = Path(cls.tmp.name)
        (p / 'cv.cpp').write_text(SOURCE)
        cls.exe = p / 'cv'
        subprocess.run(['c++', '-std=c++17', '-O1', '-I', str(ROOT / 'src/ttk'), str(p / 'cv.cpp'), '-o', str(cls.exe)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def run_queries(self, data, lines, *mode):
        f = Path(self.tmp.name) / 'level.col'
        f.write_bytes(data)
        r = subprocess.run([str(self.exe), str(f), *mode], input='\n'.join(lines) + '\n', capture_output=True, text=True, check=True)
        return r.stdout.split('\n')[:len(lines)]

    def compare_layers(self, data, points):
        col = lc.Collision(data)
        base = {}   # entry bytes -> file offset, to compare entries by place
        for c in col.columns:
            start = c['at'] + 2 * len(c['cells'])
            for i in range(len(c['entries'])):
                base[start + 7 * i] = True
        out = self.run_queries(data, [f'L {x} {z} 0' for x, z in points])
        for (x, z), line in zip(points, out):
            want = [(f, ce) for f, ce, _ in col.layers(x, z)]
            v = [int(t) for t in line.split()]
            got = [(v[1 + 3 * i], v[2 + 3 * i]) for i in range(v[0])]
            self.assertEqual(got, want, f'layers at {x} {z}')
            for i in range(v[0]):
                self.assertIn(v[3 + 3 * i], base, 'an entry address inside the entries')

    def test_synthetic_layers_match_the_reader(self):
        data = tlt.build()
        rnd = random.Random(1)
        pts = [(rnd.randrange(-100, 4200), rnd.randrange(-100, 2200)) for _ in range(400)]
        self.compare_layers(data, pts)

    def test_walking_rule_on_a_synthetic_level(self):
        # tlt.build(): column 0 floor y 1792 (Z cell 1: ceiling y 1152), column 1
        # floor 1664 (a step of 128), column 2 floor 1280 (384 over column 1),
        # column 3 no cell. 0 open, 1 missing, 2 step, 3 low.
        q = ['W 1030 500 1792',    # column 0 -> 1: up 128
             'W 2050 500 1664',    # column 1 -> 2: up 384
             'W 3080 500 1280',    # column 2 -> 3: no cell
             'W 500 1030 1792',    # Z cell 0 -> 1: 640 of headroom
             'W 1000 500 1664',    # column 1 -> 0: down 128
             'W 2040 500 1280']    # column 2 -> 1: down 384 (a fall, not a wall)
        self.assertEqual(self.run_queries(tlt.build(), q), ['0', '2', '1', '3', '0', '0'])

    @unittest.skipUnless(DISC.exists(), 'no extracted collision files (owned disc, local only)')
    def test_every_level_matches_the_reader(self):
        files = sorted(DISC.rglob('LEVEL*.COL'))
        self.assertGreater(len(files), 10)
        for path in files:
            data = path.read_bytes()
            col = lc.Collision(data)
            rnd = random.Random(path.name)
            pts = []
            # points over occupied cells: the stacks the levels actually have
            for k, c in enumerate(col.columns):
                for zc, _ in c['cells']:
                    if rnd.random() < 0.15:
                        pts.append((col.min[0] + k * 1024 + rnd.randrange(1024), col.min[2] + zc * 1024 + rnd.randrange(1024)))
            with self.subTest(level=path.name):
                self.compare_layers(data, pts[:3000])

    # D10J: the drawn camera's line test against the decoded game trace.
    def compare_rays(self, data, count, seed, spans):
        tracer = tlt.lt.Tracer(data)
        c, rnd, pairs = tracer.c, random.Random(seed), []
        while len(pairs) < count:
            a = [rnd.randint(c.min[k], c.max[k]) for k in range(3)]
            if tracer.query(a)[0] == 0:
                pairs.append((a, [a[k] + rnd.randint(-spans[k], spans[k]) for k in range(3)]))
        out = self.run_queries(data, [' '.join(map(str, a + b)) for a, b in pairs], 'ray')
        far = 0
        for (a, b), line in zip(pairs, out):
            code, t = line.split()
            length = sum((b[k] - a[k]) ** 2 for k in range(3)) ** 0.5
            want = tracer.trace(a, b)
            met = length if want['code'] == 0 else sum((want['point'][k] - a[k]) ** 2 for k in range(3)) ** 0.5
            far += abs((length if code == '0' else float(t) * length) - met) > 24
        return far

    def test_rays_on_a_synthetic_level(self):
        self.assertEqual(self.compare_rays(tlt.build(), 600, 3, (2500, 1500, 1500)), 0)
        self.assertEqual(self.run_queries(tlt.build(), ['3500 1000 500 100 1000 500'], 'ray')[0].split()[0], '2')

    def test_rays_match_the_game_trace_on_every_level(self):
        try:
            levels = lc.load(argparse.Namespace(dir=None))
        except (Exception, SystemExit):
            self.skipTest('no owned disc (local only)')
        self.assertGreater(len(levels), 10)
        for n, c in sorted(levels.items()):
            with self.subTest(level=n):
                # Whole-unit rounding in the game's planes can turn a grazing line.
                self.assertLessEqual(self.compare_rays(bytes(c.data if hasattr(c, 'data') else c), 400, n, (3500, 2500, 3500)), 4)


if __name__ == '__main__':
    unittest.main()
