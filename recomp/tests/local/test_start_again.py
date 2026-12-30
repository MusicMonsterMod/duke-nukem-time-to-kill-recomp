#!/usr/bin/env python3
"""D24N: a tool of the setup whose start Windows refuses is started again, a few times;
one that ran and failed is not."""
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import game_code  # noqa: E402


def refused(code):
    error = OSError(22, 'refused')
    error.winerror = code
    return error


class StartAgain(unittest.TestCase):
    def start(self, *results):
        """(what start() gives, starts, log lines, seconds waited)"""
        log, pauses, children = [], [], game_code.Children
        with mock.patch.object(game_code.os, 'name', 'nt'), mock.patch.object(game_code, 'QUIET', {}), mock.patch.object(children, 'log', log.append), \
                mock.patch.object(children, '_into_job'), mock.patch.object(children, 'living', set()), \
                mock.patch('time.sleep', pauses.append), mock.patch('subprocess.Popen', side_effect=results) as popen:
            try:
                value = children.start(['a/tool.exe', '--to', 'x'])
            except OSError as e:
                value = e
        return value, popen.call_count, log, pauses

    def test_refused_starts_are_repeated_and_logged(self):
        for code in (5, 32, 33, 731):
            child = mock.Mock(pid=7)
            value, starts, log, _ = self.start(refused(code), refused(code), child)
            self.assertIs(value, child)
            self.assertEqual((starts, len(log)), (3, 2))
            self.assertIn(f'tool.exe --to x (Windows error {code})', log[0])

    def test_it_ends(self):
        value, starts, log, pauses = self.start(*[refused(731)] * 9)
        self.assertEqual((value.winerror, starts, len(log)), (731, 5, 4))
        self.assertLess(sum(pauses), 5)

    def test_a_setup_waits_longer_for_a_scanner(self):
        child = mock.Mock(pid=7)
        with mock.patch.object(game_code.Holds, 'told', lambda what: None), mock.patch.object(game_code.Holds, 'check', lambda: None):
            value, starts, _, pauses = self.start(*[refused(32)] * 20, child)
            self.assertIs(value, child)
            self.assertGreater(sum(pauses), 60)
            value, _, _, pauses = self.start(*[refused(5)] * 99)
            self.assertEqual(value.winerror, 5)
            self.assertLess(sum(pauses), 200)
            self.assertEqual(self.start(*[refused(731)] * 9)[1], 5)

    def test_other_errors_are_not_repeated(self):
        for error in (refused(2), refused(193), OSError(28, 'full')):
            value, starts, log, _ = self.start(error)
            self.assertIs(value, error)
            self.assertEqual((starts, log), (1, []))

    def test_a_tool_that_failed_is_not_started_again(self):
        child = mock.Mock(pid=7, returncode=731)
        child.wait.return_value = 731
        value, starts, _, _ = self.start(child, child)
        self.assertIs(value, child)
        self.assertEqual(starts, 1)

    def test_the_game_too(self):
        """Refused twice: started once in the end. One that ran and ended badly: never again."""
        import run
        for refusals, code in ((2, 0), (0, 5), (0, 731)):
            game = mock.MagicMock(stderr=[], pid=7)
            game.wait.return_value = code
            game.__enter__.return_value = game
            with self.subTest(code), tempfile.TemporaryDirectory() as logs, mock.patch('time.sleep'), \
                    mock.patch('subprocess.Popen', side_effect=[refused(731)] * refusals + [game]) as popen, \
                    mock.patch('subprocess.call', side_effect=[refused(731)] * refusals + [code]) as call, mock.patch('builtins.print'):
                place = run.Place()
                place.logs = Path(logs)
                started = mock.patch.object(place, 'started', create=True)
                with started as told:
                    self.assertEqual(run.run_with_session_log(['game'], {}, place), code)
                    self.assertEqual((popen.call_count, told.call_count), (refusals + 1, 1))
                self.assertEqual(place.call(['game'], {}), code)
                self.assertEqual(call.call_count, refusals + 1)

    def test_every_start_of_the_release_waits(self):
        """The game, its window for the setup and its measurement go through start_patiently."""
        for name, text in (('run.py', 'subprocess.Popen(command, cwd=place.cwd'), ('run.py', 'subprocess.call(command'), ('player.py', 'subprocess.Popen(command'),
                           ('gpu_auto.py', "'--gpu-probe']"), ('setup_engine.py', "'--setup-ui']")):
            source = (ROOT / 'tools/local' / name).read_text(encoding='utf-8')
            self.assertEqual(source.count(text), 1, (name, text))
            self.assertIn('start_patiently(', source[:source.index(text)][-140:], (name, text))

    def test_the_launcher_waits_the_same_way(self):
        """duke-ttk.exe starts pythonw.exe itself. A refused start never sends a player to download again."""
        source = (ROOT / 'tools/release/launcher.c').read_text(encoding='utf-8')
        again, refused = source.index('Sleep(pauses'), source.index('ERROR_FILE_NOT_FOUND')
        self.assertEqual(tuple(map(int, re.findall(r'error == (\d+)', source[:again]))), game_code.START_AGAIN)
        # The refusals (game_code.refused_by): single codes, and first and last of the two ranges.
        single = set(map(int, re.findall(r'error == (\d+)', source[refused:])))
        for first, last in re.findall(r'error >= (\d+) && error <= (\d+)', source[refused:]):
            single |= set(range(int(first), int(last) + 1))
        self.assertEqual(single, {*game_code.VIRUS, *game_code.GROUP_POLICY, *game_code.CODE_POLICY})
        pauses = re.search(r'pauses\[(\d)\] = \{([\d, ]+)\}', source)
        self.assertEqual([int(n) for n in pauses[2].split(',')], [round(1000 * p) for p in game_code.START_PAUSES])
        self.assertIn(f'i < {len(game_code.START_PAUSES)} &&', source)
        self.assertRegex(source, r'if \(error == ERROR_FILE_NOT_FOUND \|\| error == ERROR_PATH_NOT_FOUND\)\s+wcscpy\(text, L"The game\'s folder is incomplete')


if __name__ == '__main__':
    unittest.main()
