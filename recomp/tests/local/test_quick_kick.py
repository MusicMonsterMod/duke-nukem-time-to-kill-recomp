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

    def test_the_crouched_clip_matches_the_runtime(self):
        self.assertIn(f'tp_kick_kneel={qk.LOW_CLIP},', (ROOT / 'src/ttk/tp_kick.inc').read_text())
        self.assertEqual((qk.LOW[0][0], qk.LOW[-1][0]), (qk.KEY_MS[0], qk.KEY_MS[-1]))

    def test_a_jump_kick_leaves_only_the_support_leg_on_the_jump(self):
        # Joints 1-3 are the kicking left leg, 5-7 the right. Until D12E3 the rule
        # was still the right-leg kick's and hid the kick in a jump.
        text = (ROOT / 'src/ttk/tp_kick.inc').read_text()
        self.assertEqual((qk.KICKING[0], qk.WRITTEN), (HIP, (0, 1, 2, 3, 5, 6, 7)))
        self.assertIn('j<5 || !tp_active ? w : tp_air ? 0 : w*(1-hop.run)', text)

    def test_a_kick_never_caps_the_run(self):
        # D12F: first-person speed. D12H: and no kick moves Duke forward by itself.
        controls = (ROOT / 'src/ttk/modern_controls.cpp').read_text()
        self.assertNotIn('tp_kick_pace', controls)
        self.assertIn('ttk::hop_root(cpu);', controls)
        kick = (ROOT / 'src/ttk/tp_kick.inc').read_text()
        self.assertNotIn('tp_kick_step', kick)
        self.assertNotIn('psx_mod_write_word(player+4,', kick)

    def test_a_view_change_never_leaves_a_kick_to_the_original(self):
        # D12H: the eye view takes requests from half the blend, third person at
        # its end; kick_view_changing covers what lies between.
        kick = (ROOT / 'src/ttk/kick.inc').read_text()
        self.assertIn('return fp_blend>=0.5 &&', kick)
        self.assertIn('fp_blend>0 && fp_blend<0.5', kick)
        convert = kick[kick.index('static void kick_convert'):]
        self.assertLess(convert.index('kick_view_changing()'), convert.index('kick_eye_ready()'))
        self.assertIn('kick_wait()', (ROOT / 'src/ttk/shortcuts.inc').read_text())

    @unittest.skipUnless(shutil.which('g++'), 'g++ required')
    def test_the_planted_boot_does_not_slide(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'hop'
            subprocess.run(['g++', '-std=c++17', '-O1', '-Wall', '-I', str(ROOT / 'src/ttk'),
                            '-I', str(ROOT / 'psxrecomp/runtime/include'),   # psx_replay_local.h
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

    def test_the_crouched_kick_stays_low_and_off_the_chest(self):
        # D12G, clip 53: the right leg is the kneel's own, its hip joint held in place.
        quats, kneel = qk.kneel_pose(self.group)
        joints = self.hierarchy['joints']
        verts = lambda j, m: np.array(self.group.model(joints[j]['model'])['vertices'], float) @ m[j][0].T + m[j][1]
        for ms, q in zip(qk.KEY_MS, qk.low_poses(self.group)):
            pelvis = t.quat_matrix(q[0])
            q = {**quats, **q, 5: cw.game_q(pelvis.T @ kneel[0][0] @ t.quat_matrix(quats[5]))}
            mats = t.pose(self.hierarchy, q, root_position=tuple(qk.low_pelvis(self.group, pelvis, kneel)))
            for j in (14, 15, 16, 17):
                self.assertLess(np.linalg.norm(mats[j][1] - kneel[j][1]), 2, (ms, j))
            self.assertLess(-min(verts(j, mats)[:, 1].min() for j in range(len(joints))), 0x2c0, ms)
            self.assertLess(max(verts(j, mats)[:, 1].max() for j in (12, 13)), 4, ms)
            shin = np.linspace(mats[KNEE][1], mats[ANKLE][1], 9)
            gap = np.linalg.norm(verts(1, mats)[:, None] - shin[None], axis=2).min()
            self.assertGreater(gap, 40, ms)
            if ms == 150:
                self.assertLess((mats[ANKLE][0] @ self.idle[ANKLE][0].T @ np.array([0, 0, 1.0]))[1], -0.85)
                self.assertGreater(mats[ANKLE][1][2], 450)

    def test_pack_entries(self):
        entries = qk.pack_entries(self.group) + qk.low_entries(self.group)
        self.assertEqual([e['clip'] for e in entries], [51, 52, 53])
        for e in entries:
            self.assertEqual(len(e['frames']), len(qk.KEY_MS) + 1)


if __name__ == '__main__':
    unittest.main()
