"""D08AL: WALK's faster walks and the SOURCE jump animation (src/ttk/walks.h,
walk_pace.inc, walk_look.inc, tools/local/ttk_walks.py; note 726)."""
from pathlib import Path
import math
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / 'tools/local'
sys.path.insert(0, str(TOOLS))
import ttk_anim as t
SOURCE = r'''
#include "walks.h"
#undef NDEBUG
#include <cassert>
#include <initializer_list>
using namespace ttk;
static bool near(double a,double b) {return std::abs(a-b)<1e-9;}
int main() {
    // The left boot lands where the first clip's event is, the right one half a cycle on.
    assert(near(walk_phase_of_track(walk_track_land),0) && near(walk_phase_of_track(walk_track_land+walk_track_half),0.5));
    assert(near(walk_phase_of_run(run_track_land),0) && near(walk_phase_of_run(run_track_land+run_track_half),0.5));
    for(int i=0;i<walk_track;++i)assert(std::abs(walk_near(walk_track_of_phase(walk_phase_of_track(i))-i,walk_track))<1e-6);
    // Out of a walk into the run clip whose first frame is nearest, at most a quarter cycle off.
    for(int i=0;i<200;++i) {
        const double p=i/200.0,first=walk_phase_of_run(walk_run_second(p)?run_track_half:0);
        assert(std::abs(walk_near(p-first,1))<=0.25+1e-9);
    }
    // The track follows any walk without a jump, forward only, and passes each landing once a cycle.
    for(double pace:{200.0,1245.0,1868.0,2400.0}) for(double cycle:{856.0,1070.0,1400.0}) {
        double phase=0.6,moved=0;int tick=(int)std::lround(walk_track_of_phase(phase)),lands=0;
        for(int n=0;n<3000;++n) {
            const double d=pace*(n%2?10:11)/300;moved+=d;phase=walk_wrap(phase+d/cycle);
            const int step=walk_track_step(tick,phase);assert(step>=1 && step<=walk_track/4);
            lands+=tick%walk_track<walk_track_land && tick%walk_track+step>=walk_track_land;
            tick=(tick+step)%walk_track;
            assert(std::abs(walk_near(walk_track_of_phase(phase)-tick,walk_track))<=1);
        }
        assert(std::abs(lands-moved/cycle)<=1.01);
    }
    // Four ways; the hips turn at most half a right angle and a little; no flicker at the middle.
    constexpr double pi=3.141592653589793;
    assert(walk_way(0,0)==walk_ahead && walk_way(pi,0)==walk_back && walk_way(pi/2,0)==walk_right && walk_way(-pi/2,0)==walk_left);
    for(int now=0;now<5;++now) for(int i=-180;i<180;++i) {const double a=i*pi/180;assert(std::abs(walk_turn(a,walk_way(a,now)))<0.87);}
    for(double a:{0.77,0.80}) {assert(walk_way(a,walk_ahead)==walk_ahead && walk_way(a,walk_right)==walk_right);}
    // In Source units: 100 and 150.
    assert(near(walk_brisk_speed/12.45,100) && std::abs(walk_source_speed/12.45-150)<0.1);
}
'''


def body(text, head):
    return text.split(head, 1)[1].split('\n}', 1)[0]


class Walks(unittest.TestCase):
    def test_rule(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 't.cpp').write_text(SOURCE)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-I', str(ROOT / 'src/ttk'), str(p / 't.cpp'), '-o', str(p / 't')], check=True)
            subprocess.run([str(p / 't')], check=True)

    def test_gates(self):
        """Unset, any other value, Classic's controls and Vanilla change nothing."""
        pace = (ROOT / 'src/ttk/walk_pace.inc').read_text()
        gait = body(pace, 'static WalkGait walk_gait() {')
        for part in ('ttk_live_env("DNTTK_WALK")', 'input_modernized()', 'independent_camera()', 'WalkGait::original'):
            self.assertIn(part, gait)
        self.assertIn('walk_gait()!=WalkGait::original', body(pace, 'static bool walk_ours() {'))
        self.assertIn('!walk_ours()', body(pace, 'static bool walk_clip_rate('))
        self.assertIn('!walk_ours()', body(pace, 'static double walk_paced_step() {'))
        look = (ROOT / 'src/ttk/walk_look.inc').read_text()
        self.assertIn('stand_setting("DNTTK_JUMP_LOOK","source")', look)
        self.assertIn('(walk_gait()!=WalkGait::original || jump_look_source())', body(look, 'static void walk_look_pose('))
        # A look: it writes joints. The one write to the player puts the original's own value back.
        self.assertEqual(re.findall(r'psx_mod_write_\w+\((player[^,]*),', look), ['player+0x10'])
        begin = (ROOT / 'src/ttk/modern_controls.cpp').read_text()
        self.assertLess(begin.index('walk_look_restore();walk_pace_begin();'), begin.index('steroids_gait_align(); // D08A55'))


@unittest.skipUnless(t.DISC_PATH.is_file() and t.EXE_PATH.is_file(), 'owned disc required')
class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import ttk_walks as w
        cls.w, cls.group = w, t.Group(0)
        cls.body = w.Body(cls.group)

    def soles(self, frame):
        pose = t.pose(self.body.h, frame['q'], root_position=(frame['x'], -frame['H'], 0))
        out = []
        for i, leg in enumerate(self.body.legs):
            m, at = pose[leg.records[2]]
            out.append([m @ v + at for v in self.body.sole[i][0]])
        return out

    def test_planted_boots_stand_still(self):
        for name in self.w.WALKS:
            for way in self.w.WAYS:
                p, frames = self.w.walk_params(name, way), self.w.walk(self.body, name, way)
                self.assertLessEqual(max(f['reach'] for f in frames), self.w.REACH + .5, (name, way))
                soles, step = [self.soles(f) for f in frames], p['cycle'] / len(frames)
                dx, dz = {'ahead': (0, 1), 'back': (0, -1), 'right': (1, 0), 'left': (-1, 0)}[way]
                worst, planted = 0, 0
                for k in range(len(frames)):
                    for i in (0, 1):
                        a, b = soles[k][i], soles[(k + 1) % len(frames)][i]
                        n = max(range(len(a)), key=lambda j: a[j][1])           # his lowest point, still the lowest next time
                        self.assertLess(a[n][1], 3, (name, way, k))             # y is down: never into the floor
                        if a[n][1] > -2 and b[n][1] > -2:
                            planted += 1
                            worst = max(worst, math.hypot(b[n][0] - a[n][0] + dx * step, b[n][2] - a[n][2] + dz * step))
                self.assertGreater(planted, len(frames) * .3, (name, way))
                self.assertLess(worst, 6, (name, way))

    def test_left_boot_lands_where_the_pack_says(self):
        for e in self.w.pack_entries(self.group)[:8]:
            name = 'source' if e['clip'] > 110 else 'brisk'
            way = {v: k for k, v in self.w.WAYS.items()}[e['clip'] % 10]
            cycle, lands, _ = e['frames'][0]['commands'][0]['root']
            self.assertEqual(cycle, round(self.w.walk_params(name, way)['cycle']))
            frames = self.w.walk(self.body, name, way)
            low = [max(v[1] for v in self.soles(f)[0]) for f in frames]
            k = round(lands / 1000 * len(frames))
            self.assertGreater(low[(k + 1) % len(frames)], -3, (name, way))
            self.assertLess(low[(k - 4) % len(frames)], -3, (name, way))

    def test_jump_adds_no_height_and_the_landing_ends_in_the_stance(self):
        w = self.w
        for kind in w.JUMPS:
            for lead in (0, 1):
                self.assertTrue(all(w.jump_pose(self.body, w.jump_row(kind, s), lead)['H'] == w.REST for s in w.FLIGHT))
        for speed in w.LAND_SPEEDS:
            first, last = w.land_pose(self.body, 0, speed, 0), w.land_pose(self.body, .4, speed, 0)
            self.assertAlmostEqual(first['H'], w.REST)
            self.assertAlmostEqual(last['H'], w.REST)
            for j in (9, 10, 11, 13, 14):
                self.assertTrue(all(abs(a - b) <= 2 for a, b in zip(last['q'][j], self.body.stance.get(j, w.IDENTITY))), j)

    def test_host_only_and_last_in_the_pack(self):
        entries = self.w.pack_entries(self.group)
        self.assertEqual({e['group'] for e in entries}, {self.w.HOST_GROUP})
        self.assertEqual(sorted(e['clip'] for e in entries), [101, 102, 103, 104, 111, 112, 113, 114, 120, 121, 122, 123, 126, 127, 128, 129])
        for e in entries:
            for f in e['frames']:
                for c in f['commands']:
                    t.encode_command(c)
        tool = (TOOLS / 'ttk_crouch_walk.py').read_text()
        self.assertLess(tool.index('clip=99,'), tool.index('ttk_walks.pack_entries'))
        self.assertIn('constexpr uint32_t host_group=0xfffe;', (ROOT / 'src/ttk/anim_override.cpp').read_text())


if __name__ == '__main__':
    unittest.main()
