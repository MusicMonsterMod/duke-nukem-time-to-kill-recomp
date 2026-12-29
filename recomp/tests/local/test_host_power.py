"""D23AQ, D24W6: the POWER SAVER choice: off by default, kept per computer, set by the menu and by run.py."""
import json, sys, tempfile, unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[2] / 'tools' / 'local'
sys.path.insert(0, str(TOOLS))
import host_power  # noqa: E402
import player_profiles as profiles  # noqa: E402


class HostPower(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)
        self.settings = self.dir / 'player-profiles.json'

    def test_off_by_default_and_for_damaged_files(self):
        self.assertFalse(host_power.load(self.settings))
        for text in ('', '[]', '{"power_saver": "on"}', '{'):
            host_power.path_for(self.settings).write_text(text)
            self.assertFalse(host_power.load(self.settings), text)

    def test_saved_beside_the_settings(self):
        host_power.save(self.settings, True)
        self.assertTrue(host_power.load(self.settings))
        self.assertFalse(host_power.load(self.dir / 'other' / 'player-profiles.json'))
        host_power.save(self.settings, False)
        self.assertFalse(host_power.load(self.settings))

    def confirm(self, settings, **more):
        """What the menu writes when its settings are confirmed."""
        p = settings['profiles']['modernized']
        profiles.menu_settings_path(self.settings).write_text(json.dumps(
            {'version': 1, 'active': 'modernized', 'controls': p['controls'], 'presentation': {}, **more}))
        return profiles.absorb_menu_settings(self.settings, settings)

    def test_the_menu_sets_the_computer_not_the_profile(self):
        settings = profiles.defaults()
        before = json.dumps(settings)
        for value in ('on', 'on', 'off'):
            self.assertFalse(self.confirm(settings, computer={'power_saver': value}))
            self.assertEqual(host_power.load(self.settings), value == 'on')
        self.assertEqual(json.dumps(settings), before)
        host_power.save(self.settings, True)
        self.confirm(settings)                                   # a file from before the row
        self.assertTrue(host_power.load(self.settings))
        self.confirm(settings, computer={'power_saver': 'most'})  # a damaged one
        self.assertTrue(host_power.load(self.settings))


if __name__ == '__main__':
    unittest.main()
