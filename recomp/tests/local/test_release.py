#!/usr/bin/env python3
"""D24: the one release command: builds only from the present source, tests by choice.
No disc, no compiler, no container and no game needed."""
import contextlib
import io
import json
import os
from pathlib import Path
import sys
import tempfile
import tomllib
import unittest
from unittest import mock
import xml.etree.ElementTree

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools/release'), str(ROOT / 'tools/local')]
import first_start  # noqa: E402
import level_tour  # noqa: E402
import long_tests  # noqa: E402
import release  # noqa: E402
import release_state as state  # noqa: E402

SOURCE = {'VERSION': '0.4.0\n', 'src/ttk/game_menu.cpp': 'menu', 'psxrecomp/runtime/src/render_worker.c': 'draw', 'psxrecomp/recompiler/src/main.cpp': 'translate',
          'assets/ui/a.png': 'art', 'tools/local/setup_engine.py': 'setup', 'tools/release/build_program.sh': 'build', 'tests/local/test_x.py': 'test',
          'generated/SLUS_full_00.c': 'code', 'tools/release/Containerfile': 'image', 'packaging/linux/AppRun': 'run'}


class Fake(release.Release):
    """The tools and what they leave, without doing it."""
    fail = ''
    started = []

    def missing(self):
        return []

    def compiler(self, system):
        return 'compiler-1'

    def run(self, step, *command, cwd=None, **env):
        self.started.append(step)
        if step == self.fail:
            (self.logs / f'{step}.log').write_text('something\nFAILED: the save did not load\nlast line\n')
            raise release.Failed(release.reason(self.logs / f'{step}.log'))
        if step.startswith('pack-'):
            app = self.folders[step[5:]] / 'app'
            app.mkdir(parents=True, exist_ok=True)
            (app / 'BUILD').write_text('b1\n')
        if step in state.SYSTEMS:
            for k in release.KINDS[:3] if step == 'linux' else release.KINDS[3:]:
                (self.made[step] / k.replace('*', 'Duke-0.4.0')).write_text(k)

    def generate(self, step):
        self.started.append(step)
        release.write_json(self.work / 'generated.json', self.generated())

    def build(self, system):
        def work(step):
            self.started.append(step)
            folder = getattr(self, f'{system}_build')
            for p in state.results(folder, system):
                p.parent.mkdir(parents=True, exist_ok=True)
                p.mkdir(exist_ok=True) if p.name in ('player-link', 'game-code-key', 'bios', 'mods', 'game-counts') else p.write_text('x')
            state.write_stamp(folder, system, self.files, self.compiler(system), {'menu_tick': 'game_menu.cpp'})
        return work

    def start(self, kind, port):
        if kind == 'windows':
            def none(step):
                raise release.NotPossible('no Wine here')
            return none
        return lambda step: self.run(step)

    def tour(self, step):
        self.run(step)


class Pipeline(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)
        self.tree, self.work = self.dir / 'tree/recomp', self.dir / 'work'
        for n, text in SOURCE.items():
            self.write(n, text)
        for n in ('../game/disc.bin', '../game/disc.cue'):
            self.write(n, 'disc')
        for patch in (mock.patch.object(release, 'RECOMP', self.tree), mock.patch.object(release, 'Release', Fake), mock.patch.object(Fake, 'fail', '')):
            patch.start()
            self.addCleanup(patch.stop)

    def write(self, name, text):
        (self.tree / name).parent.mkdir(parents=True, exist_ok=True)
        (self.tree / name).write_text(text)

    def go(self, *words):
        Fake.started = []
        out = io.StringIO()
        with contextlib.redirect_stdout(out), mock.patch('sys.stdin', io.StringIO()):
            code = release.main([*words, '--work', str(self.work)])
        return code, out.getvalue()

    def record(self):
        return json.loads((self.work / 'downloads/release.json').read_text())

    def test_everyday_release(self):
        code, text = self.go()
        self.assertEqual(code, 0, text)
        self.assertIn('Nothing was published', text)
        self.assertEqual({'generate', 'build-linux', 'build-windows'} - set(Fake.started), set())
        r = self.record()
        self.assertEqual(len(r['downloads']), 4)
        self.assertEqual((r['checks']['start-tar'], r['checks']['tour'], r['checks']['long test soak']), ('passed', 'skipped', 'skipped'))
        self.assertEqual(r['checks']['start-windows'], 'not possible: no Wine here')
        self.assertEqual(r['programs']['linux']['lost_counts'], ['menu_tick'])
        self.assertIn('menu_tick', text)
        self.assertTrue(r['programs']['linux']['lost_complete'])
        self.assertNotIn('not fully known', text)
        for name, known in r['downloads'].items():
            self.assertEqual(state.digest(self.work / 'downloads' / name), known)

    def test_only_a_source_change_builds(self):
        self.go()
        self.write('assets/ui/a.png', 'new art')
        self.write('tests/local/test_x.py', 'new test')
        self.go()
        self.assertFalse([s for s in Fake.started if s.startswith(('build', 'generate'))])
        self.assertIn('pack-linux', Fake.started)
        self.write('src/ttk/game_menu.cpp', 'new menu')
        code, text = self.go()
        self.assertIn('build-linux', Fake.started)
        self.assertIn('src/ttk/game_menu.cpp changed', text)
        self.write('VERSION', '0.4.0-1\n')          # it is in the properties of the Windows programs only
        self.go()
        self.assertEqual([s for s in Fake.started if s.startswith('build')], ['build-windows'])
        self.write('psxrecomp/recompiler/src/main.cpp', 'better')
        self.go()
        self.assertEqual(Fake.started[:3], ['generate', 'build-linux', 'build-windows'])

    def test_old_or_foreign_programs_are_never_packed(self):
        self.go()
        (self.work / 'linux/build/duke-ttk').write_text('another')
        self.go()
        self.assertIn('build-linux', Fake.started)
        r = Fake(mock.Mock(work=self.work, disc=None))
        r.look()
        self.write('src/ttk/game_menu.cpp', 'changed after the build')
        r.look()
        with self.assertRaisesRegex(release.Failed, 'not those of this source'):
            r.pack('linux')('pack-linux')

    def test_stops_and_goes_on(self):
        Fake.fail = 'start-tar'
        code, text = self.go()
        self.assertEqual(code, 1)
        self.assertIn('the save did not load', text)
        self.assertFalse((self.work / 'downloads').exists())
        Fake.fail = ''
        code, text = self.go()
        self.assertEqual(code, 0, text)
        self.assertIn('Going on', text)
        self.assertNotIn('linux', Fake.started)
        self.assertNotIn('start-appimage', Fake.started)
        self.assertIn('start-tar', Fake.started)
        self.go('--tour')                       # added to finished downloads
        self.assertEqual(Fake.started, ['tour'])
        self.assertEqual(self.record()['checks']['tour'], 'passed')
        Fake.fail = 'start-tar'
        self.go()
        Fake.fail = ''
        self.write('assets/ui/a.png', 'other')  # another source: nothing of the old run counts
        self.go()
        self.assertIn('linux', Fake.started)

    def test_a_failure_keeps_the_finished_downloads(self):
        self.go()
        before = self.record()
        self.write('assets/ui/a.png', 'other')
        Fake.fail = 'linux'
        self.assertEqual(self.go()[0], 1)
        self.assertEqual(self.record(), before)

    def test_suggests_and_never_refuses(self):
        self.go()
        self.assertEqual(self.go('published')[0], 0)
        self.write('psxrecomp/runtime/src/render_worker.c', 'draw faster')
        code, text = self.go()
        self.assertEqual(code, 0, text)
        self.assertIn('render_worker.c changed', text)
        self.assertIn('long tests suggested', text)
        self.assertEqual(self.record()['suggested'], 'long')
        self.assertEqual(self.go('--skip-long-tests')[0], 0)

    def test_check_changes_nothing(self):
        code, text = self.go('check')
        self.assertEqual((code, Fake.started, (self.work / 'run.json').exists()), (0, [], False))
        self.assertIn('a build is needed', text)

    def test_one_question_only_by_hand(self):
        with mock.patch('builtins.input', return_value='n') as asked, mock.patch('sys.stdin', mock.Mock(isatty=lambda: True)), \
                contextlib.redirect_stdout(io.StringIO()):
            Fake.started = []
            self.assertEqual(release.main(['--work', str(self.work)]), 0)
            self.assertEqual(asked.call_count, 1)
            release.main(['--work', str(self.work), '--skip-long-tests'])
            self.assertEqual(asked.call_count, 1)

    def test_long_tests_go_into_the_record(self):
        self.go()
        rows = [dict(test='freeze-1', result='passed', minutes=1, why=''), dict(test='freeze-2', result='FAILED', minutes=1, why='a freeze'),
                dict(test='soak', result='passed', minutes=1, why='')]
        with mock.patch.object(long_tests, 'run', return_value=(rows, self.dir)):
            self.assertEqual(self.go('test', '--tests', 'freeze,soak')[0], 1)
        checks = self.record()['checks']
        self.assertEqual((checks['long test freeze'], checks['long test soak'], checks['long test speed']), ('FAILED', 'passed', 'skipped'))
        self.assertEqual(self.go('test', '--tests', 'nonsense')[0], 1)


class Kinds(unittest.TestCase):
    def test_unknown_files_belong_to_the_program(self):
        for name in ('src/ttk/new_thing.cpp', 'something/new.xyz', 'psxrecomp/runtime/src/new.c', 'assets/audio/bell.wav', 'tools/local/game_code.py'):
            self.assertEqual(state.kind(name), 'program', name)
        for name in ('assets/ui/x.png', 'packaging/linux/AppRun', 'tools/release/pack_release.py', 'VERSION', '../README.md'):
            self.assertEqual(state.kind(name), 'pack', name)
        for name in ('tests/local/test_x.py', 'README.md', '../AGENTS.md', 'tools/local/atlas.py', 'tools/release/release.py', 'tools/release/first_start.py',
                     'tools/release/gate/gate.py', 'packaging/linux/check_flatpak.py'):
            self.assertEqual(state.kind(name), 'none', name)
        self.assertEqual(state.kind('tools/local/player.py', {'player'}), 'pack')

    def test_every_build_input_of_the_programs_is_known(self):
        text = '  /src/recomp/src/ttk/a.cpp\n/src/recomp/assets/ui/x.png\n/src/recomp/tools/local/build_ttk_inv_digits.py\n/src/recomp/tools/local/atlas.py: x\n/usr/include/stdio.h'
        self.assertEqual(state.check_inputs(text, '/src/recomp'), ['tools/local/atlas.py'])

    def test_own_packs_are_those_of_the_packer(self):
        import pack_release
        self.assertEqual(set(state.OWN_PACKS), set(pack_release.OWN_PACKS))
        for maker in state.OWN_PACKS.values():
            self.assertTrue((ROOT / f'tools/local/{maker}.py').is_file())


class LostCounts(unittest.TestCase):
    def test_both_compilers(self):
        gcc = ("/src/recomp/psxrecomp/runtime/src/render_thread.c:748:5: warning: number of counters in profile data for function 'psx_rt_wait' "
               "does not match its profile data (counter 'arcs', expected 39 and have 40) [-Wcoverage-mismatch]\n"
               "/src/recomp/psxrecomp/runtime/src/render_thread.c:748:5: warning: the control flow of function 'psx_rt_wait' "
               "does not match its profile data (counter 'time_profiler') [-Wcoverage-mismatch]\n"
               "/src/recomp/src/ttk/pc_input.cpp:978:6: warning: the control flow of function 'ttk::input_event(SDL_Event const&)' "
               "does not match its profile data (counter 'arcs') [-Wcoverage-mismatch]\n")
        clang = ('warning: recomp/psxrecomp/runtime/src/render_worker.c: function control flow change detected (hash mismatch) maintain '
                 'Hash = 235860696553176835 up to 8687648 count discarded [-Wbackend-plugin]\n'
                 'warning: recomp/src/ttk/game_menu.cpp: function control flow change detected (hash mismatch) '
                 '_ZN3ttk10title_tickEP8CPUStatePKNS_12_GLOBAL__N_111MenuContextE Hash = 971729838990713299 up to 0 count discarded [-Wbackend-plugin]\n')
        self.assertEqual(state.lost_counts(gcc), {'psx_rt_wait': 'render_thread.c', 'ttk::input_event(SDL_Event const&)': 'pc_input.cpp'})
        self.assertEqual(state.lost_counts(clang), {'_ZN3ttk10title_tickEP8CPUStatePKNS_12_GLOBAL__N_111MenuContextE': 'game_menu.cpp', 'maintain': 'render_worker.c'})
        self.assertEqual(state.lost_counts('warning: x.c: no profile data available for function irq_handler_begin [-Wbackend-plugin]'), {'irq_handler_begin': 'x.c'})
        self.assertEqual(state.lost_counts('12 warnings generated.'), {})
        later = '[3/9] Building C object CMakeFiles/psx-runtime.dir/psxrecomp/runtime/src/render_worker.c.o\n'
        self.assertEqual(state.lost_counts(later, {'maintain': 'render_worker.c', 'psx_rt_wait': 'render_thread.c'}), {'psx_rt_wait': 'render_thread.c'})


class LostBefore(unittest.TestCase):
    """The list of lost counts is called whole only when it is."""
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.build = Path(tmp.name)
        (self.build / 'program-pgo').mkdir()

    def built(self, complete=True):
        for p in state.results(self.build, 'linux'):
            p.parent.mkdir(parents=True, exist_ok=True)
            p.mkdir(exist_ok=True) if p.name in ('player-link', 'game-code-key', 'bios', 'mods', 'game-counts') else p.write_text('x')
        (self.build / 'program-pgo/a.c.o').write_text('code')
        (self.build / 'program-pgo/a.c.gcda').write_text('counts')
        hashed = lambda f: state.folder_hash(f(self.build, 'linux'), self.build)  # noqa: E731
        (self.build / state.LOST_NOTES).write_text(json.dumps(dict(counts=hashed(state.counts), results=hashed(state.results), lost={'f': 'a.c'}, complete=complete)))

    def test_an_empty_folder_is_seen_whole(self):
        self.assertEqual(state.lost_before(self.build, 'linux'), ({}, True))

    def test_objects_without_a_note_are_unknown_not_none(self):
        self.built()
        (self.build / state.LOST_NOTES).unlink()
        self.assertEqual(state.lost_before(self.build, 'linux'), ({}, False))

    def test_our_last_build(self):
        self.built()
        self.assertEqual(state.lost_before(self.build, 'linux'), ({'f': 'a.c'}, True))
        self.built(complete=False)
        self.assertEqual(state.lost_before(self.build, 'linux'), ({'f': 'a.c'}, False))

    def test_a_build_by_hand_in_between(self):
        self.built()
        (self.build / 'duke-ttk').write_text('another')
        self.assertEqual(state.lost_before(self.build, 'linux'), ({'f': 'a.c'}, False))

    def test_an_object_newer_than_the_note(self):
        """A build started by hand and stopped before its link: the same results and counts, other objects."""
        self.built()
        later = (self.build / state.LOST_NOTES).stat().st_mtime + 5
        os.utime(self.build / 'program-pgo/a.c.o', (later, later))
        self.assertEqual(state.lost_before(self.build, 'linux'), ({'f': 'a.c'}, False))

    def test_other_counts(self):
        self.built()
        (self.build / 'program-pgo/a.c.gcda').write_text('new counts')
        self.assertEqual(state.lost_before(self.build, 'linux'), ({}, False))


class WindowsCounts(unittest.TestCase):
    def test_counts_move_with_the_source(self):
        import build_windows
        with tempfile.TemporaryDirectory() as tmp:
            deps = Path(tmp)
            (deps / 'sdl3-src').mkdir()
            text = (':ir\n/old/recomp/src/ttk/game_menu.cpp;draw\n12\n/old/recomp/psxrecomp/runtime/src/render_worker.c;maintain\n/old/deps/sdl3-src/src/SDL.c;x\n'
                    '/old/recomp/src/ttk/game_menu.cpp;draw:7\n/old/build/program-pgo/_deps/psx_zlib-src/crc32.c;y\nplain_name\n')
            new = build_windows.counts_for(text, Path('/new/tree/recomp'), Path('/new/build'), deps)
            self.assertNotIn('/old/', new)
            for line in ('/new/tree/recomp/psxrecomp/runtime/src/render_worker.c;maintain', f'{deps}/sdl3-src/src/SDL.c;x',
                         '/new/tree/recomp/src/ttk/game_menu.cpp;draw:7', '/new/build/program-pgo/_deps/psx_zlib-src/crc32.c;y', 'plain_name'):
                self.assertIn(line, new.splitlines())
            self.assertEqual(build_windows.counts_for(new, Path('/new/tree/recomp'), Path('/new/build'), deps), new)


class Rows(unittest.TestCase):
    def given(self, folder, **more):
        a = dict(work=folder, downloads=folder, packages=folder, release=None, previous=None, disc=folder, cache=folder, date='2026-01-01', jobs=1, port=1, freeze_minutes=1)
        return mock.Mock(spec=list(a), **{**a, **more})

    def test_a_failure_does_not_stop_the_others(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
            def saves(t):
                t.run('saves', [sys.executable, '-c', 'print("ROW FAIL: slot 3"); raise SystemExit(1)'], 1)

            def soak(t):
                t.run('soak', [sys.executable, '-c', 'print("ROW PASS")'], 1)
            with mock.patch.object(long_tests.Tests, 'saves', saves), mock.patch.object(long_tests.Tests, 'soak', soak):
                rows, folder = long_tests.run(self.given(Path(tmp)), ('saves', 'packages', 'soak'))
            self.assertEqual([r['result'] for r in rows], ['FAILED', 'not possible', 'passed'])
            text = (folder / 'SUMMARY.txt').read_text()
            self.assertIn('FAIL: slot 3', text)
            self.assertIn('1 passed, 1 failed, 1 not possible', text)

    def test_no_earlier_release_is_not_a_failure(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(long_tests.Impossible):
                long_tests.Tests(self.given(Path(tmp))).spec('previous')

    def test_the_gate_has_what_the_rows_call(self):
        text = (ROOT / 'tools/release/gate/gate.py').read_text()
        for command in ('setup', 'scenes', 'mkloads', 'mkvan', 'saves', 'loads', 'ring', 'compare', 'redraw', 'picture', 'soak', 'warm', 'speed'):
            self.assertIn(f"add_parser('{command}')", text)


class Tour(unittest.TestCase):
    def test_judge(self):
        self.assertEqual(level_tour.judge(600, 600, 10, 900, 40), [])
        self.assertIn('stood still', level_tour.judge(5, 600, 10, 900, 40)[0])
        self.assertIn('few pictures', level_tour.judge(600, 5, 10, 900, 40)[0])
        self.assertIn('did not walk', level_tour.judge(600, 600, 10, 120, 40)[0])
        self.assertIn('empty', level_tour.judge(600, 600, 10, 900, 1)[0])

    def test_names(self):
        self.assertEqual(level_tour.level_name('Opening #3 TOXIC WASTE...', 3), 'TOXIC WASTE')
        self.assertEqual(level_tour.level_name('?', 3), 'level 3')

    def test_sheet(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            Image.effect_noise((640, 360), 60).convert('RGB').save(tmp / 'level-03.png')
            self.assertGreater(level_tour.spread(tmp / 'level-03.png'), level_tour.EMPTY)
            level_tour.sheet({3: ('TOXIC WASTE', []), 4: ('NOWHERE', ['no picture']), 'end of game 1': ('x', ['y'])}, tmp, tmp / 'sheet.png')
            with Image.open(tmp / 'sheet.png') as im:
                self.assertEqual(im.size, (4 * level_tour.WIDTH, level_tour.WIDTH * 9 // 16 + level_tour.LABEL))


class FirstStart(unittest.TestCase):
    def test_a_setup_that_gave_up_is_not_waited_for(self):
        with tempfile.TemporaryDirectory() as tmp:
            log = Path(tmp) / 'setup.log'
            self.assertEqual(first_start.setup_failure(log), '')
            log.write_text('1 setup: from the beginning\n1 page: Where is your disc? | x\n')
            self.assertEqual(first_start.setup_failure(log), '')
            log.write_text('1 setup: from the beginning\n1 setup: CompileFailed: compiling a.pack failed 1\na.png: expected 16 colors\n\n'
                           'Traceback (most recent call last):\n  File "x"\n\n1 page: The setup did not work | It stopped at: a.pack.\n')
            said = first_start.setup_failure(log)
            self.assertIn('compiling a.pack failed 1 a.png: expected 16 colors', said)
            self.assertNotIn('Traceback', said)


class VersionForms(unittest.TestCase):
    """0.1.0 and a version before it, 0.1.0-alpha.1, wherever a version is taken apart."""
    def test_forms(self):
        sys.path.insert(0, str(ROOT / 'packaging/linux'))
        import build_packages
        import build_windows
        import make_downloads
        text = (ROOT / f'packaging/linux/{build_packages.APP_ID}.metainfo.xml').read_text()
        for version, numbers, kind, later in (('0.1.0-alpha.1', '0,1,0,1', 'development', '0.1.0-alpha.2'), ('0.1.0', '0,1,0,0', 'stable', '0.1.1')):
            self.assertEqual(build_windows.file_version(version), numbers)
            self.assertEqual(make_downloads.later(version), later)
            found = xml.etree.ElementTree.fromstring(build_packages.metainfo(text, version, '2026-12-28')).findall('releases/release')
            self.assertEqual([r.attrib for r in found], [dict(type=kind, version=version, date='2026-12-28')])

    def test_the_manifest_names_the_version(self):
        version = (ROOT / 'VERSION').read_text().strip()
        release = tomllib.loads((ROOT / 'project-manifest.toml').read_text())['release']
        self.assertEqual(release['version'], version)
        self.assertTrue(release['public_package_status'].startswith(f'v{version}_'))


if __name__ == '__main__':
    unittest.main()
