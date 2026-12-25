"""D23AQ: the launcher's power-saver hold: off by default, kept per computer, ends with the launcher."""
import contextlib, io, os, subprocess, sys, tempfile, time, unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parents[2] / 'tools' / 'local'
sys.path.insert(0, str(TOOLS))
import host_power  # noqa: E402

FAKE = '#!/bin/sh\n# powerprofilesctl launch --profile P --reason R --appid A COMMAND...\necho "$3" > "$HELD"\nshift 7\n"$@"\nrm -f "$HELD"\n'


class HostPower(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)
        self.settings = self.dir / 'player-profiles.json'

    def fake_tool(self):
        tool = self.dir / 'bin' / host_power.TOOL
        tool.parent.mkdir()
        tool.write_text(FAKE)
        tool.chmod(0o755)
        self.held = self.dir / 'held'
        return dict(os.environ, PATH=f'{tool.parent}:{os.environ["PATH"]}', HELD=str(self.held))

    def wait(self, state):
        end = time.monotonic() + 8
        while self.held.exists() != state and time.monotonic() < end:
            time.sleep(0.02)
        return self.held.exists() == state

    def test_off_by_default_and_for_damaged_files(self):
        self.assertFalse(host_power.load(self.settings))
        self.assertIsNone(host_power.hold(self.settings))
        for text in ('', '[]', '{"power_saver": "on"}', '{'):
            host_power.path_for(self.settings).write_text(text)
            self.assertFalse(host_power.load(self.settings), text)

    def test_saved_beside_the_settings(self):
        host_power.save(self.settings, True)
        self.assertTrue(host_power.load(self.settings))
        self.assertFalse(host_power.load(self.dir / 'other' / 'player-profiles.json'))
        host_power.save(self.settings, False)
        self.assertFalse(host_power.load(self.settings))

    def test_missing_tool_plays_on(self):
        host_power.save(self.settings, True)
        with mock.patch.object(host_power.shutil, 'which', return_value=None), contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertIsNone(host_power.hold(self.settings))
        self.assertIn('playing without it', out.getvalue())

    @unittest.skipUnless(sys.platform.startswith('linux'), 'Linux only')
    def test_held_then_released(self):
        host_power.save(self.settings, True)
        with mock.patch.dict(os.environ, self.fake_tool()), contextlib.redirect_stdout(io.StringIO()):
            held = host_power.hold(self.settings)
            self.assertTrue(self.wait(True))
            self.assertEqual(self.held.read_text().strip(), 'power-saver')
            host_power.release(held)
        self.assertIsNotNone(held.poll())

    @unittest.skipUnless(sys.platform.startswith('linux'), 'Linux only')
    def test_ends_with_a_killed_launcher(self):
        host_power.save(self.settings, True)
        code = f'import sys,time;sys.path.insert(0,{str(TOOLS)!r});import host_power;host_power.hold({str(self.settings)!r});time.sleep(60)'
        launcher = subprocess.Popen([sys.executable, '-c', code], env=self.fake_tool(), stdout=subprocess.DEVNULL)
        self.assertTrue(self.wait(True))
        launcher.kill()
        launcher.wait()
        self.assertTrue(self.wait(False), 'the hold outlived the launcher')


if __name__ == '__main__':
    unittest.main()
