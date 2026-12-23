"""D12E3: the third-person quick kick's two styles (ttk_quick_kick.py, tp_kick.inc)."""
import math, re, shutil, subprocess, sys, tempfile, unittest
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
IMAGE, EXE = ROOT / 'disc/time-to-kill.bin', ROOT / 'disc/SLUS_005.83'
sys.path.insert(0, str(ROOT / 'tools/local'))
import ttk_anim as t
import ttk_crouch_walk as cw
import ttk_quick_kick as qk

HIP, KNEE, ANKLE, SUPPORT = 10, 11, 12, 16
STRIKE = qk.KEY_MS.index(150)


class RuntimeContract(unittest.TestCase):
    def test_key_times_and_clips_match_the_runtime(self):
        text = (ROOT / 'src/ttk/tp_kick.inc').read_text()
        times = re.search(r'tp_kick_key_ms\[tp_kick_keys\]=\{([^}]*)\}', text).group(1)
        self.assertEqual(tuple(int(v) for v in times.split(',')), qk.KEY_MS)
        self.assertIn(f'tp_kick_keys={len(qk.KEY_MS)};', text)
        for style, (clip, table) in qk.STYLES.items():
            self.assertIn(f'tp_kick_{style}={clip},', text)
            self.assertEqual((table[0][0], table[-1][0]), (qk.KEY_MS[0], qk.KEY_MS[-1]))

    def test_a_jump_kick_leaves_only_the_support_leg_on_the_jump(self):
        # Joints 1-3 are the kicking left leg, 5-7 the right. Until D12E3 the rule
        # was still the right-leg kick's and hid the kick in a jump.
        text = (ROOT / 'src/ttk/tp_kick.inc').read_text()
        self.assertEqual((qk.KICKING[0], qk.WRITTEN), (HIP, (0, 1, 2, 3, 5, 6, 7)))
        self.assertIn('j<5 || !tp_active ? w : tp_air ? 0 : w*(1-hop.run)', text)

    def test_a_kick_never_caps_the_run(self):
        # D12F: first-person speed; the 35 unit step is only for a kick not run into.
        controls = (ROOT / 'src/ttk/modern_controls.cpp').read_text()
        self.assertNotIn('tp_kick_pace', controls)
        self.assertIn('ttk::hop_root(cpu);', controls)
        self.assertIn('if(t>=tp_kick_snap && hop.running) tp_stepped=true;', (ROOT / 'src/ttk/tp_kick.inc').read_text())

    @unittest.skipUnless(shutil.which('g++'), 'g++ required')
    def test_the_planted_boot_does_not_slide(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'hop'
            subprocess.run(['g++', '-std=c++17', '-O1', '-Wall', '-I', str(ROOT / 'src/ttk'),
                            str(ROOT / 'tests/local/kick_hop_native.cpp'), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True, timeout=60)


@unittest.skipUnless(IMAGE.exists() and EXE.exists(), 'prepared owned disc required')
class Poses(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.group = t.Group(0)
        cls.hierarchy = cls.group.hierarchies[t.DUKE_HIERARCHY]
        cls.idle_q, cls.idle = qk.idle_pose(cls.group)
        cls.mats = {s: [t.pose(cls.hierarchy, {**cls.idle_q, **q}) for q in qk.key_poses(cls.group, s)] for s in qk.STYLES}

    def ankle_spin(self, mats):
        """Degrees the foot turns about the shin, from the standing pose."""
        d = (mats[KNEE][0].T @ mats[ANKLE][0]) @ (self.idle[KNEE][0].T @ self.idle[ANKLE][0]).T
        shin = np.array(self.hierarchy['joints'][ANKLE]['offset'], float)
        q = cw.quat_of(d)
        return abs((2 * math.degrees(math.atan2(q[1:] @ shin / np.linalg.norm(shin), q[0])) + 180) % 360 - 180)

    def test_the_boot_never_spins_about_the_shin(self):
        for style, poses in self.mats.items():
            for ms, mats in zip(qk.KEY_MS, poses):
                self.assertLess(self.ankle_spin(mats), 10, (style, ms))

    def test_the_toes_point_up_at_the_strike(self):
        ahead = self.idle[ANKLE][0].T @ np.array([0, 0, 1.0])
        toes = {s: p[STRIKE][ANKLE][0] @ ahead for s, p in self.mats.items()}
        self.assertLess(toes['boot'][1], -0.85)                      # y is down
        self.assertLess(toes['angled'][1], -0.6)
        self.assertGreater(toes['angled'][0], 0.5)                   # tilted inward, to Duke's right

    def test_the_support_foot_stays_planted_and_the_ends_are_the_stance(self):
        for style, poses in self.mats.items():
            for ms, mats in zip(qk.KEY_MS, poses):
                self.assertLess(np.linalg.norm(mats[SUPPORT][1] - self.idle[SUPPORT][1]), 6, (style, ms))
            for mats in (poses[0], poses[-1]):
                self.assertLess(np.linalg.norm(mats[ANKLE][1] - self.idle[ANKLE][1]), 6, style)

    def test_the_strike_reaches_where_the_hit_is_tested(self):
        for style, poses in self.mats.items():                       # tp_kick_reach 460, tp_kick_height 60
            ankle = poses[STRIKE][ANKLE][1] - poses[STRIKE][0][1]
            self.assertLess(np.linalg.norm(ankle - np.array([-10, -60, 460.0])), 40, style)

    def test_pack_entries(self):
        entries = qk.pack_entries(self.group)
        self.assertEqual([e['clip'] for e in entries], [51, 52])
        for e in entries:
            self.assertEqual(len(e['frames']), len(qk.KEY_MS) + 1)


if __name__ == '__main__':
    unittest.main()
