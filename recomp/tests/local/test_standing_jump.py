"""D08AH3/4/5/8/10: the quick arc (native), and the hooks that keep the original with the settings off."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TTK = ROOT / 'src' / 'ttk'


class StandingJump(unittest.TestCase):
    def test_arc(self):
        cxx = shutil.which('c++') or shutil.which('g++') or shutil.which('clang++')
        if not cxx:
            self.skipTest('no C++ compiler')
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'arc'
            subprocess.run([cxx, '-std=c++17', '-O1', '-Wall', str(ROOT / 'tests/local/standing_arc_native.cpp'), '-o', str(exe)], check=True)
            self.assertIn('standing arc ok', subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout)

    def test_settings_default_to_the_original(self):
        source = (TTK / 'standing_jump.inc').read_text()
        rule = source[source.index('static bool stand_setting'):]
        rule = rule[:rule.index('}')]
        self.assertIn('return v && !std::strcmp(v,value) && input_modernized() && manual_jump();', rule)
        used = {'DNTTK_AIR_PUSH': 'strong', 'DNTTK_STANDING_JUMP': 'quick', 'DNTTK_HIGH_LEDGES': 'auto',
                'DNTTK_GRAB': 'auto', 'DNTTK_GRAB_REACH': 'long'}
        text = ''.join((TTK / n).read_text() for n in ('standing_jump.inc', 'high_ledge.inc', 'air_grab.inc'))
        for name, value in used.items():
            self.assertIn(f'stand_setting("{name}","{value}")', text)
            self.assertNotIn(f'ttk_live_env("{name}")', text)

    def test_global_gravity_is_only_read(self):
        text = ''.join((TTK / n).read_text() for n in ('standing_jump.inc', 'high_ledge.inc', 'air_grab.inc', 'standing_arc.h'))
        self.assertNotRegex(text, r'psx_mod_write_\w+\(0x800c3d1a')

    def test_grab_is_airborne_only(self):
        text = (TTK / 'air_grab.inc').read_text()
        flying = text[text.index('static bool grab_flying()'):]
        flying = flying[:flying.index('\n}')]
        self.assertIn('psx_mod_read_byte(player+0x22c)==9 && psx_mod_read_byte(player+0x22d)==9', flying)
        self.assertIn('!grab_flying()', text[text.index('static void air_grab_look'):])

    def test_a_savestate_holds_true_speeds(self):
        controls = (TTK / 'modern_controls.cpp').read_text()
        self.assertRegex(controls, r'"ttk\.stand\.reveal",0x80055e80,.*stand_jump_reveal\(\)')
        # Every profile: a quick jump's state loaded in Vanilla gets the original's speeds.
        self.assertRegex(controls, r'"ttk\.motion\.loaded",0x8005a210,.*motion_loaded\(\)')

    def test_catch_offset_travels_with_the_slot(self):
        panel = (TTK / 'savestate_panel.cpp').read_text()
        self.assertIn('ttk::catch_saved=ttk::grab_pull_offset(ttk::catch_offset);', panel)
        self.assertIn('file<<"catch "', panel)
        self.assertIn('savestate_catch_offset(off)', (TTK / 'air_grab.inc').read_text())


if __name__ == '__main__':
    unittest.main()
