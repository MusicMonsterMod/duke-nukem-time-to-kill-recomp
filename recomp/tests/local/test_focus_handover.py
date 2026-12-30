#!/usr/bin/env python3
"""D24N: on Windows the setup window stays until the game's window is there, and
lets the game take the keyboard; elsewhere it closes before the game starts."""
from pathlib import Path
import subprocess
import sys
import types
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import player  # noqa: E402
import setup_engine as se  # noqa: E402


class Handover(unittest.TestCase):
    def setUp(self):
        self.said = said = []

        class Window:
            canceled, child = False, types.SimpleNamespace(poll=lambda: None)

            def __init__(self, *a): pass
            def close(self): said.append('close')
            def hand_over(self, process): said.append(('game', process))
        self.window = Window
        self.place = types.SimpleNamespace(program='', window_environment=dict, window=None, update=None)

    def ensure(self, hands_over, result='disc', child=True):
        def prepare(*a):
            if isinstance(result, BaseException):
                raise result
            return result
        if not child:
            self.window.child = None
        with mock.patch.object(se, 'HANDS_OVER', hands_over), mock.patch.object(se, 'Window', self.window), \
                mock.patch.object(se, 'Setup'), mock.patch.object(se, 'prepare', prepare):
            return se.ensure(self.place, lambda text: None)

    def test_elsewhere_it_closes_first(self):
        self.assertEqual(self.ensure(False), 'disc')
        self.assertEqual((self.said, self.place.window), (['close'], None))

    def test_windows_keeps_it(self):
        self.assertEqual(self.ensure(True), 'disc')
        self.assertEqual(self.said, [])
        self.assertIsNotNone(self.place.window)

    def test_no_window_nothing_kept(self):
        self.ensure(True, child=False)
        self.assertIsNone(self.place.window)

    def test_canceled_setup_closes_it(self):
        with self.assertRaises(se.Stop):
            self.ensure(True, se.game_code.Canceled())
        self.assertEqual((self.said, self.place.window), (['close'], None))

    def test_a_setup_asked_for_keeps_the_windows_place(self):
        """D76: --setup-again: the page's window goes on as the setup's; a second one would open without the keyboard."""
        said, opened, answers = self.said, [], ['again']

        class Window(self.window):
            def __init__(self, *a): opened.append(self)
            def ask(self, problem): return 'button', answers.pop(0)
            def step(self, text): said.append('step')
        self.window = Window
        with mock.patch.object(se, 'Window', Window):
            self.assertTrue(player.ask_again(self.place, print))
            self.assertIs(self.place.window, opened[0])
            self.assertEqual(self.ensure(True), 'disc')
            self.assertIs(self.place.window, opened[0])
            self.assertEqual((len(opened), said), (1, []))
            answers[:] = ['again', 'quit']      # "The game stopped by itself", then CANCEL
            self.assertEqual(player.show(self.place, print, '', '', (), keep='again'), 'again')
            self.assertFalse(player.ask_again(self.place, print))
        self.assertEqual((len(opened), said, self.place.window), (1, ['close'], None))

    def release(self, window):
        place = player.Release.__new__(player.Release)
        place.window, place.home, place.debug = window, Path('home'), False
        place.version, place.data = '0.1.0', Path('data')
        return place

    def test_the_game_is_told_only_then(self):
        with_window, without = {'DNTTK_TAKE_FOCUS': '1'}, {'DNTTK_TAKE_FOCUS': '1'}
        self.release(self.window()).environment(with_window)
        self.release(None).environment(without)
        self.assertEqual(with_window.get('DNTTK_TAKE_FOCUS'), '1')
        self.assertNotIn('DNTTK_TAKE_FOCUS', without)

    def test_started_and_ended(self):
        place = self.release(self.window())
        place.started(types.SimpleNamespace(pid=77))
        place.end_window()
        place.end_window()
        self.assertEqual(self.said, [('game', 77), 'close'])
        self.release(None).started(types.SimpleNamespace(pid=77))

    def test_both_starts_report_the_process(self):
        source = (ROOT / 'tools/local/run.py').read_text(encoding='utf-8')
        self.assertEqual(source.count('Popen(command'), source.count('place.started('))
        for window in (self.window(), None):
            place = self.release(window)
            place.cwd, self.said[:] = None, []
            with mock.patch.object(place, 'inherited', dict):
                self.assertEqual(place.call([sys.executable, '-c', 'raise SystemExit(5)'], None), 5)
            self.assertEqual([name for name, _ in self.said], ['game'] if window else [])


if __name__ == '__main__':
    unittest.main()
