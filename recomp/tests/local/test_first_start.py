#!/usr/bin/env python3
"""D24I-D24K: the game code contract, the first start and the release's places.
No disc, no compiler and no game needed."""
import contextlib
import io
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import types
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import game_code  # noqa: E402
import run  # noqa: E402
import setup_engine as se  # noqa: E402


class GameCode(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)

    def generated(self, sizes):
        folder = self.dir / 'generated'
        folder.mkdir(exist_ok=True)
        for name, size in sizes.items():
            (folder / f'{game_code.STEM}_{name}.c').write_text('x' * size)
        return folder

    def compiler(self, body):
        """A stand-in for gcc: a Python script that gets the command line."""
        script = self.dir / 'cc.py'
        script.write_text('import sys, time\nout = sys.argv[sys.argv.index("-o") + 1]\nsrc = sys.argv[sys.argv.index("-c") + 1]\n' + body)
        cc = game_code.Compiler(sys.executable)
        cc.extra = [str(script)]
        return cc

    def test_key_follows_the_contract_only(self):
        base = game_code.key(ROOT, codegen_hash='1')
        self.assertEqual(len(base), 32)
        self.assertNotEqual(base, game_code.key(ROOT, codegen_hash='2'))
        config = self.dir / 'game.toml'
        text = (ROOT / 'game.local.toml').read_text()
        config.write_text(text.replace('window_title = "', 'window_title = "X'))
        self.assertEqual(base, game_code.key(ROOT, config, '1'))
        config.write_text(text.replace('0x000BB000', '0x000BC000'))
        self.assertNotEqual(base, game_code.key(ROOT, config, '1'))

    def test_flags(self):
        folder = self.generated({'full_00': 10, 'full_01': game_code.HUGE + 1, 'dispatch': 10})
        (folder / f'{game_code.STEM}_full_02.c').write_text('void func_80012960(CPUState* cpu)\n')
        cc = game_code.Compiler()
        def flags(name, optimize='1'):
            return game_code.compile_command(cc, self.dir, folder / f'{game_code.STEM}_{name}.c', 'o', optimize)
        timing = game_code.TIMING
        self.assertIn(timing, flags('full_00'))
        self.assertNotIn(timing, flags('dispatch'))
        self.assertIn('-DPSX_PGXP=1', flags('full_02'))
        self.assertNotIn('-DPSX_PGXP=1', flags('full_00'))
        self.assertIn(game_code.HUGE_FLAGS[0], flags('full_01'))
        self.assertNotIn(game_code.HUGE_FLAGS[0], flags('full_01', '3'))
        cc = game_code.Compiler(windows=True)
        self.assertFalse({'-fPIC', *game_code.HUGE_FLAGS} & set(flags('full_01')))

    def test_thread_flags(self):
        def compiler(machine, code=0):
            path = self.dir / f'{machine}-{code}'
            path.write_text(f'#!/bin/sh\ncase "$*" in *-dumpmachine) echo {machine};; *) exit {code};; esac\n')
            path.chmod(0o755)
            return path
        want = list(game_code.THREAD_FLAGS)
        if os.name != 'nt':
            for machine in ('x86_64-linux-gnu', 'x86_64-redhat-linux'):
                self.assertEqual(game_code.thread_flags(compiler(machine)), want)
            self.assertEqual(game_code.thread_flags(compiler('x86_64-linux-gnu', 1)), [])     # does not take them
            for machine in ('aarch64-linux-gnu', 'x86_64-w64-mingw32', 'x86_64-apple-darwin23', 'x86_64-linux-android', 'i686-linux-gnu'):
                self.assertEqual(game_code.thread_flags(compiler(machine)), [], machine)
            self.assertEqual(game_code.Compiler(compiler('x86_64-linux-gnu'), windows=False).flags, [*game_code.FLAGS, *want])
        self.assertEqual(game_code.thread_flags(self.dir / 'none'), [])
        self.assertFalse(set(want) & set(game_code.Compiler(windows=True).flags))
        with mock.patch.object(game_code, 'THREAD_FLAGS', ()):
            other = game_code.key(ROOT, codegen_hash='1')
        self.assertNotEqual(other, game_code.key(ROOT, codegen_hash='1'))

    def test_training_counts(self):
        folder = self.dir / 'generated'
        folder.mkdir()
        for name, size in (('full_00', 10), ('full_01', 10), ('full_02', game_code.HUGE + 1)):
            (folder / f'{game_code.STEM}_{name}.c').write_bytes(b'\n' * size)
        counts = self.dir / 'counts'
        counts.mkdir()
        for name in ('full_00', 'full_02'):
            (counts / f'{game_code.STEM}_{name}.gcda').write_bytes(b'')

        def flags(cc, name):
            return game_code.compile_command(cc, self.dir, folder / f'{game_code.STEM}_{name}.c', 'o', '2')
        use, train = game_code.Compiler(windows=False, profile=counts), game_code.Compiler(windows=False, train=counts)
        self.assertIn('-fprofile-use', flags(use, 'full_00'))
        self.assertNotIn('-fprofile-use', flags(use, 'full_01'))
        # The level shapes the counts, so both sides must agree; the huge file has none.
        for cc in (use, train):
            self.assertIn('-O2', flags(cc, 'full_00'))
            self.assertIn('-O1', flags(cc, 'full_02'))
            self.assertIn(game_code.HUGE_FLAGS[0], flags(cc, 'full_02'))
            self.assertNotIn(f'{counts}/', flags(cc, 'full_02'))

    def test_finished_objects_are_kept(self):
        folder = self.generated({'full_00': 30, 'full_01': 20, 'full_02': 10})
        objects = self.dir / 'objects'
        cc = self.compiler('open(out, "w").write(src)\n')
        seen = []
        out = game_code.compile_all(cc, self.dir, folder, objects, '1', jobs=2, progress=seen.append)
        self.assertEqual([p.name[-6:] for p in out], ['l_00.o', 'l_01.o', 'l_02.o'])
        self.assertEqual(seen[-1], 1)
        out[1].unlink()
        lines = []
        game_code.compile_all(cc, self.dir, folder, objects, '1', log=lines.append)
        self.assertEqual(len(lines), 1)

    def test_failure_and_cancel(self):
        folder = self.generated({'full_00': 30})
        with self.assertRaises(game_code.CompileFailed) as failed:
            game_code.compile_all(self.compiler('sys.stderr.write("bad thing"); sys.exit(4)\n'), self.dir, folder, self.dir / 'o', '1')
        self.assertIn('bad thing', failed.exception.detail)
        with self.assertRaises(game_code.Canceled):
            game_code.compile_all(self.compiler('time.sleep(60)\n'), self.dir, folder, self.dir / 'o', '1', canceled=lambda: True)
        self.assertFalse(list((self.dir / 'o').glob('*.o')))

    def test_a_bad_object_or_bad_counts(self):
        folder = self.generated({'full_00': 30, 'full_01': 20})
        cc = self.compiler('if "-fprofile-use" in sys.argv: sys.exit(1)\nopen(out, "w").write(src)\n')
        cc.profile = self.dir
        (self.dir / f'{game_code.STEM}_full_00.gcda').write_bytes(b'bad')
        objects, lines = self.dir / 'o', []
        out = game_code.compile_all(cc, self.dir, folder, objects, '2', log=lines.append)
        self.assertEqual(sum('without the training counts' in t for t in lines), 1)
        for damage in (b'', b'\0' * out[0].stat().st_size):
            out[0].write_bytes(damage)
            lines.clear()
            game_code.compile_all(cc, self.dir, folder, objects, '2', log=lines.append)
            self.assertTrue(out[0].read_bytes().strip(b'\0'))
            self.assertEqual(sum(' s' in t[-2:] for t in lines), 1)
        cc = game_code.Compiler(profile=self.dir, sums={f'{game_code.STEM}_full_00.gcda': 'another'})
        self.assertNotIn('-fprofile-use', game_code.compile_command(cc, self.dir, folder / f'{game_code.STEM}_full_00.c', 'o', '2'))

    @unittest.skipIf(os.name == 'nt', 'a job object does this in Windows')
    def test_a_killed_setup_leaves_no_compilers(self):
        """The launcher killed: the next start ends the driver and what it started."""
        (self.dir / 'tool.py').write_text('import subprocess, sys, time\nsubprocess.Popen([sys.executable, __file__, "x"]) if len(sys.argv) < 2 else 0\ntime.sleep(60)\n')
        owner = ('import sys, os, time; sys.path.insert(0, sys.argv[1]); import game_code as g; g.Children.keep(sys.argv[2] + "/tools.list")\n'
                 'g.Children.start([sys.executable, sys.argv[2] + "/tool.py"]); time.sleep(0.7); os._exit(9)')
        subprocess.run([sys.executable, '-c', owner, str(ROOT / 'tools/local'), str(self.dir)])
        group = int((self.dir / 'tools.list').read_text())
        self.assertEqual(game_code.Children.end_leftovers(self.dir / 'tools.list', '/nowhere/of/ours'), 0)
        os.killpg(group, 0)       # still there: not one of ours
        self.assertEqual(game_code.Children.end_leftovers(self.dir / 'tools.list', self.dir), 1)
        self.assertFalse(game_code.belongs(group, self.dir))
        self.assertEqual(game_code.Children.end_leftovers(self.dir / 'tools.list', self.dir), 0)

    def test_little_memory_means_one_job(self):
        folder = self.generated({f'full_0{i}': 100 for i in range(4)})
        cc = self.compiler('import os\np = os.path.join(os.path.dirname(out), "busy")\n'
                           'f = os.open(p, os.O_CREAT | os.O_EXCL); time.sleep(0.1); os.close(f); os.unlink(p)\nopen(out, "w").write("")\n')
        with mock.patch.object(game_code, 'available_memory', return_value=100e6):
            self.assertEqual(len(game_code.compile_all(cc, self.dir, folder, self.dir / 'o', '1', jobs=4)), 4)


class Window:
    def __init__(self, answers):
        self.answers, self.pages, self.canceled, self.child = list(answers), [], False, None

    def ask(self, problem):
        self.pages.append(problem.title)
        return self.answers.pop(0)

    def step(self, text): pass
    def progress(self, value): pass
    def send(self, *fields): pass
    def close(self): pass


class FirstStart(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        top = Path(self.tmp.name)
        self.place = types.SimpleNamespace(
            app=top / 'app', data=top / 'data', home=top / 'data' / 'home', game_folder=top / 'game', marker=top / 'data' / 'home' / 'setup.json',
            disc_file=top / 'data/config/disc.json', log_file=top / 'log', program=top / 'program', build='b1', refreshed=0,
            key=lambda: 'k1', part_keys=lambda: {'code': 'c1', 'game': 'g1', 'shards': 's1', 'a.py': 'p1'}, resources_intact=lambda: True,
            tool_environment=dict, window_environment=dict)
        self.place.refresh_resources = lambda: setattr(self.place, 'refreshed', self.place.refreshed + 1)
        for folder in (self.place.app, self.place.home, self.place.game_folder):
            folder.mkdir(parents=True)
        self.window = Window([])

    def ensure(self, **kw):
        with mock.patch.object(se, 'Window', lambda *a: self.window):
            return se.ensure(self.place, lambda text: None, **kw)

    def image(self, name, volume=b'SLUS00583', size=20):
        data = bytearray(se.disc_lab.SECTOR * size)
        at = 16 * se.disc_lab.SECTOR + 24
        data[at:at + 7] = b'\x01CD001\x01'
        data[at + 40:at + 72] = volume.ljust(32)
        path = self.place.game_folder / name
        path.write_bytes(data)
        return path

    def ready(self, disc):
        """The state after a finished setup."""
        parts = {}
        for part, key in se.wanted_parts(self.place, self.place.key()).items():
            name = {'code': se.CODE, 'game': se.GAME}.get(part, part + '.pack')
            (self.place.home / name).write_bytes(part.encode() * 9)
            parts[part] = {'key': key, 'files': {name: [*se.fingerprint(self.place.home / name), (self.place.home / name).stat().st_mtime_ns]}}
        se.write_json(self.place.marker, {'format': se.FORMAT, 'program': 'b1', 'parts': parts})
        se.remember_disc(self.place, disc)

    def made(self, **kw):
        """Which parts a start makes again."""
        with mock.patch.object(se.Setup, 'everything', side_effect=se.Stop(7)) as everything, contextlib.suppress(se.Stop):
            self.ensure(**kw)
        return sorted(everything.call_args.args[1]) if everything.called else []

    def test_the_log_says_what_an_update_keeps(self):
        self.ready(self.image('a.bin'))
        self.place.version = '2'
        self.place.part_keys = lambda: {'code': 'c1', 'game': 'g2', 'shards': 's1', 'a.py': 'p1'}
        said = []
        with mock.patch.object(se, 'Window', lambda *a: self.window), mock.patch.object(se.Setup, 'everything', side_effect=se.Stop(7)), \
                contextlib.suppress(se.Stop):
            se.ensure(self.place, said.append)
        self.assertTrue(any('-> 2: kept a.py, code, exe, shards; to make game' in line for line in said), said)

    def test_an_update_checks_what_it_keeps(self):
        self.ready(self.image('a.bin'))
        bad = self.place.home / 'shards.pack'
        when = bad.stat()
        bad.write_bytes(b'x' * when.st_size)
        os.utime(bad, ns=(when.st_atime_ns, when.st_mtime_ns))      # the size and time say nothing
        self.place.part_keys = lambda: {'code': 'c1', 'game': 'g2', 'shards': 's1', 'a.py': 'p1'}
        self.assertEqual(self.made(), ['game', 'shards'])

    def test_a_folder_held_by_another_program_has_its_own_page(self):
        """Avast runs an unknown program in a room of its own first; there Windows says 'already exists' for the setup folder."""
        self.ready(self.image('a.bin'))
        self.place.part_keys = lambda: {'code': 'c1', 'game': 'g2', 'shards': 's1', 'a.py': 'p1'}
        for error, title in ((FileExistsError(17, 'Cannot create a file when that file already exists', 'setup'), 'This folder cannot be opened'),
                             (PermissionError(13, 'Access is denied', 'setup'), 'A file could not be used')):
            self.window = Window([('button', 'quit')])
            with mock.patch.object(se.Setup, 'everything', side_effect=error), mock.patch.object(se.Setup, 'clear'), contextlib.suppress(se.Stop):
                self.ensure()
            self.assertEqual(self.window.pages, [title])

    def test_a_part_that_failed_is_not_trusted_later(self):
        disc = self.image('a.bin')
        self.ready(disc)
        self.place.part_keys = lambda: {'code': 'c1', 'game': 'g2', 'shards': 's1', 'a.py': 'p1'}
        self.window.answers = [('button', 'quit')]
        with mock.patch.object(se.Setup, 'everything', return_value=disc), mock.patch.object(se.Setup, 'clear'), contextlib.suppress(se.Stop):
            self.ensure()       # "made", but nothing right is there
        self.assertNotIn('game', se.read_json(self.place.marker)['parts'])
        self.assertIn('code', se.read_json(self.place.marker)['parts'])

    def test_read_only_files_do_not_stop_an_update(self):
        self.ready(self.image('a.bin'))
        kept = self.place.home / 'a.py.pack'
        kept.chmod(0o444)
        self.place.build = 'b2'
        self.ensure()
        self.assertTrue(kept.stat().st_mode & 0o200)

    def test_set_up_again_keeps_the_saves(self):
        import player
        self.ready(self.image('a.bin'))
        p = self.place
        for name in ('saves/card1.mcd', 'saves/openbios/s.pst', 'logs/setup.log', 'config/player-profiles.json', 'home/mods/packages/x', 'home/cache/y'):
            (p.data / name).parent.mkdir(parents=True, exist_ok=True)
            (p.data / name).write_text(name)
        for _ in range(2):      # the second time with nothing left to put aside
            player.set_up_again(p, lambda text: None)
        for name in ('saves/card1.mcd', 'saves/openbios/s.pst', 'logs/setup.log', 'home/mods/packages/x'):
            self.assertEqual((p.data / name).read_text(), name)
        self.assertEqual((p.data / 'config-before/player-profiles.json').read_text(), 'config/player-profiles.json')
        self.assertEqual([f.name for f in p.home.iterdir()], ['mods'])
        self.assertTrue(p.disc_file.is_file())      # the disc need not be chosen again
        self.assertEqual(self.made(), sorted(se.wanted_parts(p, 'k1')))

    def test_later_start_goes_straight_in(self):
        disc = self.image('a.bin')
        self.ready(disc)
        with mock.patch.object(se.Window, 'open', side_effect=AssertionError('no window')):
            self.assertEqual(se.ensure(self.place, lambda text: None), disc)
        self.assertEqual(self.place.refreshed, 0)
        self.place.build = 'b2'      # a new program, the same game code
        self.assertEqual(self.ensure(), disc)
        self.assertEqual(self.place.refreshed, 1)
        self.assertEqual(se.read_json(self.place.marker)['program'], 'b2')

    def test_only_what_changed_is_made_again(self):
        self.ready(self.image('a.bin'))
        everything = ['a.py', 'code', 'exe', 'game', 'shards']
        self.assertEqual(self.made(), [])
        self.assertEqual(self.made(again=True), everything)
        keys = self.place.part_keys()
        self.place.part_keys = lambda: {**keys, 'a.py': 'p2'}       # a new pack builder
        self.assertEqual(self.made(), ['a.py'])
        self.place.part_keys = lambda: {**keys, 'code': 'c2'}    # other flags, counts or compiler
        self.assertEqual(self.made(), ['code', 'game'])
        self.place.part_keys = lambda: {**keys, 'game': 'g2'}       # a new program, the same game code
        self.assertEqual(self.made(), ['game'])
        self.place.part_keys = lambda: keys
        self.place.key = lambda: 'k2'                               # other generated code
        self.assertEqual(self.made(), ['code', 'game'])
        self.place.key = lambda: 'k1'
        self.place.marker.write_text('{"format": 3, "par')
        self.assertEqual(self.made(), everything)

    def test_damage_is_found(self):
        self.ready(self.image('a.bin'))
        game, pack = self.place.home / se.GAME, self.place.home / 'a.py.pack'
        whole, times = game.read_bytes(), game.stat()
        game.write_bytes(whole[:9])
        self.assertEqual(self.made(), ['game'])
        game.write_bytes(b'\0' * len(whole))       # the same size, another time
        self.assertEqual(self.made(), ['game'])
        os.utime(game, ns=(times.st_atime_ns, times.st_mtime_ns))
        self.assertEqual(self.made(), [])             # nothing to see from outside
        self.assertEqual(self.made(careful=True), ['game'])   # after a bad end
        game.write_bytes(whole)                    # whole again, only the time differs
        self.assertEqual(self.made(), [])
        code = self.place.home / se.CODE             # a new game is not made from damaged code
        times = code.stat()
        code.write_bytes(b'\0' * times.st_size)
        os.utime(code, ns=(times.st_atime_ns, times.st_mtime_ns))
        self.assertEqual(self.made(), [])
        game.unlink()
        self.assertEqual(self.made(), ['code', 'game'])
        self.ready(self.image('a.bin'))
        pack.unlink()
        self.assertEqual(self.made(), ['a.py'])

    @unittest.skipUnless(hasattr(os, 'ST_NOEXEC'), 'Linux only')
    def test_game_that_lost_its_mark_or_may_not_run(self):
        disc = self.image('a.bin')
        self.ready(disc)
        game = self.place.home / se.GAME
        game.chmod(0o644)
        self.assertEqual(self.ensure(), disc)
        self.assertTrue(os.access(game, os.X_OK))
        with mock.patch.object(se.os, 'statvfs', return_value=types.SimpleNamespace(f_flag=os.ST_NOEXEC)), contextlib.suppress(se.Stop):
            self.window.answers = [('button', 'quit')]
            self.ensure()
        self.assertEqual(self.window.pages, ['Programs cannot run from this folder'])

    def test_flatpak_offers_what_it_can_open(self):
        folder = Path(self.tmp.name) / 'chosen'
        folder.mkdir()
        (folder / 'a.cue').write_text('FILE "a.bin" BINARY\n')
        info = Path(self.tmp.name) / 'flatpak-info'
        info.touch()
        asked = []
        ask = self.window.ask
        self.window.ask = lambda problem: (asked.append(problem), ask(problem))[1]
        self.window.answers = [('file', str(folder / 'a.cue')), ('file', str(folder)), ('button', 'quit')]
        with mock.patch.object(se, 'SANDBOX', info), self.assertRaises(se.Stop):
            self.ensure()
        self.assertEqual([p.buttons for p in asked], [se.SANDBOX_CHOOSE] * 3)
        self.assertIn('Choose the .bin or .img file itself, or its folder', asked[1].body)
        self.assertNotIn('.cue with', asked[0].body)

    def test_chosen_folder(self):
        disc = self.image('b.bin')
        chosen = Path(self.tmp.name) / 'chosen'
        chosen.mkdir()
        moved = chosen / 'b.bin'
        disc.rename(moved)
        setup = se.Setup(self.place, self.window, lambda text: None)
        with mock.patch.object(se, 'classify', return_value=('valid', str(moved))):
            self.assertEqual(setup.find_disc(chosen), (moved, moved))
            with self.assertRaises(se.Problem) as none:
                setup.find_disc(self.place.game_folder)
        self.assertEqual(none.exception.title, 'No disc image in this folder')

    def test_moved_disc_is_only_looked_for(self):
        disc = self.image('a.bin')
        self.ready(disc)
        moved = disc.rename(disc.with_name('b.bin'))
        with mock.patch.object(se, 'classify', return_value=('valid', str(moved))):
            self.assertEqual(self.ensure(), moved)
        self.assertTrue(self.place.marker.is_file())

    def test_pages(self):
        cases = {'Where is your disc?': lambda: None,
                 'This is the European disc': lambda: self.image('a.bin', b'SLES_01515'),
                 'This is another disc': lambda: self.image('a.bin', b'SLUS_00001'),
                 'This is not the original disc': lambda: self.image('a.bin'),
                 'This file has to be unpacked': lambda: self.image('a.bin').rename(self.place.game_folder / 'a.zip'),
                 'This file cannot be used': lambda: (self.place.game_folder / 'a.zip').replace(self.place.game_folder / 'a.iso').write_bytes(b'x' * 99999)}
        for title, make in cases.items():
            make()
            self.window = Window([('button', 'quit')])
            with self.assertRaises(se.Stop) as stop:
                self.ensure()
            self.assertEqual((self.window.pages, stop.exception.code), ([title], 1))

    def test_full_disk(self):
        disc = self.image('a.bin')
        self.window = Window([('button', 'quit')])
        with mock.patch.object(se, 'classify', return_value=('valid', str(disc))), \
                mock.patch.object(se.shutil, 'disk_usage', return_value=types.SimpleNamespace(free=10**6)), \
                self.assertRaises(se.Stop):
            self.ensure()
        self.assertEqual(self.window.pages, ['There is not enough free space'])

    def test_chosen_file_and_cancel(self):
        disc = self.image('elsewhere.bin')
        self.window = Window([('file', str(disc)), ('button', 'quit')])
        with mock.patch.object(se.Setup, 'everything', side_effect=[se.Problem('x', 'y'), 'made']) as everything, \
                mock.patch.object(se, 'verify', side_effect=[{'x': 1}, {}, {'x': 1}, {}, {}]):
            self.assertEqual(self.ensure(), 'made')
            self.assertEqual(everything.call_args.args[2], disc)
        self.window = Window([])
        with mock.patch.object(se.Setup, 'everything', side_effect=game_code.Canceled), self.assertRaises(se.Stop) as stop:
            self.ensure()
        self.assertEqual(stop.exception.code, 0)

    def test_an_image_behind_a_cue_is_listed_once(self):
        image = self.image('a.bin')
        cue = image.with_suffix('.cue')
        cue.write_text('FILE "a.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
        self.assertEqual(se.candidates(self.place.game_folder), [cue])

    def test_a_bad_cue_does_no_harm(self):
        image = self.image('Duke.bin')
        cue = image.with_suffix('.cue')
        for text in (b'', 'FILE "C:\\x\\Duke.bin" BINARY'.encode('utf-16'), b'FILE "Other.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n', b'\xff\xfe\x00'):
            cue.write_bytes(text)
            self.assertEqual((se.raw_image(cue), se.raw_image(image)), (image, image))
        cue.with_suffix('.ccd').write_bytes(b'\x00 no sections')
        self.assertEqual(se.classify(se.candidates(self.place.game_folder)[0])[0], 'changed')     # its 20 sectors were read
        image.rename(image.with_name('x.txt'))
        self.assertEqual(se.classify(cue)[0], 'unreadable')

    def test_no_failure_without_a_page(self):
        disc = self.image('a.bin')
        for error in (KeyError('x'), OSError(5, 'Input/output error', 'f'), se.game_code.CompileFailed('x', 'y'), ValueError('z')):
            self.window = Window([('button', 'quit')])
            with mock.patch.object(se.Setup, 'everything', side_effect=error), self.assertRaises(se.Stop):
                self.ensure()
            self.assertEqual(len(self.window.pages), 1, error)

    def test_marker_is_whole(self):
        path = self.place.data / 'x/y.json'
        se.write_json(path, {'a': 1})
        self.assertEqual(json.loads(path.read_text()), {'a': 1})
        self.assertEqual([p.name for p in path.parent.iterdir()], ['y.json'])


class RefusedLater(unittest.TestCase):
    def test_a_finished_game_that_windows_refuses_has_a_page(self):
        """Smart App Control turned on, or a rule set, after the setup (D24Y5)."""
        import player
        with tempfile.TemporaryDirectory() as tmp:
            place = types.SimpleNamespace(data=Path(tmp), logs=Path(tmp), log_file=Path(tmp) / 'log', settings_file='s', running=Path(tmp) / 'running',
                                          end_window=lambda: None, update=None)
            refused = OSError(22, 'refused')
            refused.winerror = 4551
            for answers, starts, result in ((['quit'], [refused], 1), (['retry'], [refused, 0], 0)):
                titles, left = [], list(answers)
                with mock.patch.object(se, 'ensure', lambda *a, **k: 'disc'), mock.patch.object(player.run, 'main', side_effect=starts), \
                        mock.patch.object(player, 'opengl_missing', lambda p: False), mock.patch.object(player.signal, 'signal'), \
                        mock.patch.object(se.game_code, 'smart_app_control', lambda: 1), mock.patch.object(se.game_code.Children, 'keep'), \
                        mock.patch.object(player, 'show', lambda p, log, title, *more: titles.append(title) or left.pop(0)):
                    self.assertEqual(player.play([], place, lambda text: None), result)
                self.assertEqual(titles, ['Smart App Control stopped the game'])
                self.assertFalse(place.running.exists())       # not a crash of the game
            with mock.patch.object(se, 'ensure', lambda *a, **k: 'disc'), mock.patch.object(player.run, 'main', side_effect=OSError(5, 'other')), \
                    mock.patch.object(player, 'opengl_missing', lambda p: False), mock.patch.object(player.signal, 'signal'), \
                    mock.patch.object(se.game_code.Children, 'keep'), self.assertRaises(OSError):
                player.play([], place, lambda text: None)


class Places(unittest.TestCase):
    def test_data_folder(self):
        import player
        if os.name != 'nt' and sys.platform != 'darwin':
            self.assertEqual(player.data_folder({'XDG_DATA_HOME': '/x'}), Path('/x/duke-ttk-recomp'))
            self.assertEqual(player.data_folder({'XDG_DATA_HOME': 'x'}), Path.home() / '.local/share/duke-ttk-recomp')
        self.assertEqual(player.data_folder({'DNTTK_DATA_DIR': '/y'}), Path('/y'))

    def test_a_folder_held_by_another_program_is_not_called_full(self):
        """Windows says 'already exists' for a folder that it does not open: an antivirus program tests the game. Other errors keep their page."""
        import player
        for error, title in ((FileExistsError(17, 'Cannot create a file when that file already exists'), 'This folder cannot be opened'),
                             (PermissionError(13, 'Access is denied'), 'Files cannot be saved here')):
            place, shown = mock.MagicMock(), []
            place.logs.mkdir.side_effect = error
            with mock.patch.object(player, 'Release', lambda: place), mock.patch.object(player, 'too_long', lambda *a: None), \
                    mock.patch.object(player, 'show', lambda place, log, *text: shown.append(text)):
                self.assertEqual(player.main([]), 1)
            self.assertEqual([s[0] for s in shown], [title])

    def test_disc_folder_is_beside_the_download(self):
        import player
        inside = {'APPIMAGE': '/dl/Duke.AppImage', 'APPDIR': str(player.APP.parent)}
        self.assertEqual(player.download_folder(inside), Path('/dl').resolve())
        self.assertEqual(player.download_folder({**inside, 'APPDIR': '/tmp/.mount_other'}), player.APP.parent)   # another program's
        self.assertEqual(player.download_folder({}), player.APP.parent)

    def test_our_files_are_swapped_whole(self):
        import player
        with tempfile.TemporaryDirectory() as tmp:
            top = Path(tmp)
            place = types.SimpleNamespace(home=top / 'home')
            for name in player.RESOURCES:
                (top / 'resources' / name / 'sub').mkdir(parents=True)
                (top / 'resources' / name / 'sub/f').write_text(name)
            (top / se.CONFIG).write_text('x')
            for folder in (top / 'resources').rglob('*'):
                if folder.is_dir():
                    folder.chmod(0o555)            # as in a package
            with mock.patch.object(player, 'APP', top):
                player.Release.refresh_resources(place)
                (place.home / 'mods/installed.toml').write_text('mine')     # writable for the runtime
                self.assertTrue(player.Release.resources_intact(place))
                (place.home / 'atlas/sub/f').write_text('cut')
                self.assertFalse(player.Release.resources_intact(place))
                # Stopped inside the swap of mods: the old folder waits beside it.
                (place.home / 'mods').rename(place.home / 'mods.old')
                player.Release.refresh_resources(place)
                self.assertEqual((place.home / 'mods/installed.toml').read_text(), 'mine')
                self.assertTrue(player.Release.resources_intact(place))
                self.assertFalse([p for p in place.home.iterdir() if p.suffix in ('.old', '.new')])
            for folder in (top / 'resources').rglob('*'):
                if folder.is_dir():
                    folder.chmod(0o755)

    def test_the_game_log_never_blocks_the_game(self):
        with tempfile.TemporaryDirectory() as tmp:
            place = run.Place()
            place.logs = place.cwd = Path(tmp)
            code = 'import sys\nfor i in range(4000): sys.stderr.write("x" * 99 + "\\n")\nsys.exit(5)'
            for broken in ('terminal', 'log'):
                with contextlib.redirect_stdout(io.StringIO()), mock.patch.object(run.sys, 'stderr', None), \
                        mock.patch.object(Path, 'open', side_effect=OSError(28, 'full')) if broken == 'log' else contextlib.nullcontext():
                    self.assertEqual(run.run_with_session_log([sys.executable, '-c', code], os.environ.copy(), place), 5)

    def test_the_update_check_knows_the_version(self):
        """D24V: only a download asks, never a Flatpak or a developer's launch."""
        import player
        with tempfile.TemporaryDirectory() as tmp:
            place = types.SimpleNamespace(window=False, home=Path(tmp) / 'home', data=Path(tmp), version='0.1.0-beta.1', debug=False)
            for flatpak in (False, True):
                env = {'DNTTK_GAME_VERSION': 'old', 'DNTTK_UPDATE_DIR': 'old'}
                real = Path.is_file
                with mock.patch.object(Path, 'is_file', lambda self: flatpak if str(self) == '/.flatpak-info' else real(self)):
                    player.Release.environment(place, env)
                self.assertEqual((env.get('DNTTK_GAME_VERSION'), env.get('DNTTK_UPDATE_DIR')), (None, None) if flatpak else ('0.1.0-beta.1', str(Path(tmp) / 'config')))

    def test_the_source_tree_stays_the_default(self):
        place = run.Place()
        self.assertEqual(place.settings_file, ROOT / 'config/player-profiles.json')
        self.assertEqual(place.memcards, ROOT / 'saves/local-play')
        with mock.patch.dict(os.environ, {'DNTTK_EXE': '', 'DNTTK_GAME_CONFIG': ''}), contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(place.exe().parent, ROOT / 'build-local')
            self.assertEqual(place.game_config(), ROOT / 'game.local.toml')
            env = {'A': '1'}
            place.environment(env)
            self.assertEqual(env, {'A': '1'})


if __name__ == '__main__':
    unittest.main()
