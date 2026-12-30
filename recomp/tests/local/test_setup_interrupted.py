#!/usr/bin/env python3
"""D24J: a setup stopped at any moment recovers at the next start.

The real engine runs with stand-ins for the compiler, the recompiler, the pack
builders and the disc, so a whole setup takes a fraction of a second. Then:
- it is killed before and after every file it finishes, one point after another;
- every file it left behind at such a point is cut, emptied and filled with zeros;
- every file of the finished setup is damaged in the same ways.
Each time the next start has to reach the same result without asking anything."""
import hashlib
import itertools
import os
from pathlib import Path
import shutil
import sys
import tempfile
import types
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import game_code  # noqa: E402
import setup_engine as se  # noqa: E402

WINDOW = se.Window      # the real one; the tests have a stand-in
EXE, MOVIE = b'boot executable ' * 200, b'movie' * 20
PACKS = (('build_a.py', ('--image', '--exe'), ('a.pack', 'a.json')), ('build_b.py', ('--image', '--exe', '--host-pack'), ('b.pack',)))


# The stand-ins: called in place of a process, with its command line and folder.

def build_pack(args, cwd):
    out, exe = Path(args[-1]), Path(args[args.index('--exe') + 1]).read_bytes()
    for name in next(files for script, _, files in PACKS if script == Path(args[0]).name):
        (out.parent / name).write_bytes(name.encode() + exe)


def compiler(args, cwd):
    if '-r' in args:                 # game_code.combine
        listed = next(a[1:] for a in args if a.startswith('@'))
        files = [Path(line.strip('"')) for line in Path(listed).read_text().splitlines()]
        if not all(f.read_bytes().startswith(b'object ') for f in files):
            return 'bad object'
        data = b''.join(f.read_bytes() for f in files)
    elif '-c' not in args:           # game_code.link_program
        ours, game = (Path(a).read_bytes() for a in args if a.endswith('.o'))
        if ours != b'ours' or not game.startswith(b'object '):
            return 'bad object'
        data = b'program ' + game
    else:
        data = b'object ' + (cwd / args[args.index('-c') + 1]).read_bytes()
    Path(args[args.index('-o') + 1]).write_bytes(data)


def recompiler(args, cwd):
    (cwd / 'generated').mkdir()
    for i in range(3):
        (cwd / f'generated/SLUS_005.83_full_0{i}.c').write_bytes(b'%d ' % i + (cwd / 'disc/SLUS_005.83').read_bytes())


def overlays(args, cwd):
    out, capture = Path(args[args.index('--out-dir') + 1]) / 'v1', Path(args[args.index('--captures') + 1])
    out.mkdir(exist_ok=True)
    (out / f'{capture.stem}.so').write_bytes(capture.read_bytes())
    (out / f'{capture.stem}.c').write_text('code')
    return 'PSX_SHARD_RESULT ok=1 failed=0', 0


TOOLS = {'cc': compiler, 'recompiler': recompiler, 'compile_overlays.py': overlays, **{name: build_pack for name, *_ in PACKS}}


class Child:
    numbers = itertools.count(1 << 30)      # no real process

    def __init__(self, command, cwd=None, stdout=None, **options):
        self.pid, self.args = next(self.numbers), list(map(str, command))
        while Path(self.args[0]).name not in TOOLS:      # the interpreter and its options
            self.args.pop(0)
        answer = TOOLS[Path(self.args[0]).name](self.args, Path(cwd or '.'))
        text, self.code = answer if isinstance(answer, tuple) else (answer or '', 1 if answer else 0)
        stdout.write(text.encode())

    def poll(self): return self.code
    def wait(self, timeout=None): return self.code


class Killed(BaseException):
    pass


class NoWindow:
    canceled, child = False, None

    def __init__(self, *a): pass
    def step(self, text): pass
    def progress(self, value): pass
    def send(self, *fields): pass
    def close(self): pass

    def ask(self, problem):
        raise AssertionError(f'a page: {problem.title}: {problem.body}')


class Interrupted(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.top = top = Path(tmp.name)
        self.app, self.disc = top / 'app', top / 'game/disc.bin'
        for name in (game_code.TIMING, game_code.ENTRY, game_code.SEEDS, game_code.PROFILE, se.CONFIG,
                     *(f'{game_code.INCLUDE}/{h}' for h in game_code.HEADERS)):
            self.write(self.app / name, '\n')
        for name in ('tools/local/build_a.py', 'tools/local/build_b.py', 'psxrecomp/tools/compile_overlays.py'):
            self.write(self.app / name, '\n')
        self.write(self.app / se.PROGRAM / 'link.json', '["program.o", "GAME"]')
        self.write(self.app / se.PROGRAM / 'program.o', 'ours')
        self.write(self.disc, 'disc')
        exe = hashlib.sha256(EXE).hexdigest()
        for target, name, value in (
                (se, 'PACKS', PACKS), (se, 'Window', NoWindow), (se, 'classify', lambda p: ('valid', str(p))),
                (se.disc_lab, 'EXE_SHA256', exe), (se.Setup, 'extract_exe', lambda *a: (EXE, MOVIE)),
                (se.Setup, 'check_game', lambda *a: None),
                (se.build_movie_overlay, 'recipe', lambda data: {'m': data.decode()}),
                (se.build_math_overlay, 'recipe', lambda data: {'n': len(data)}),
                (game_code.Children, 'start', Child), (game_code.time, 'sleep', lambda t: None),
                (se.os, 'fsync', lambda f: None)):
            patch = mock.patch.object(target, name, value)
            patch.start()
            self.addCleanup(patch.stop)
        self.keys = se.part_keys(self.app)
        self.place = self.at(top / 'data')
        self.start(self.place)
        self.whole = self.result(self.place)
        self.assertEqual(len(self.whole), 8)      # game code, game, executable, 3 pack files, 2 shards

    @staticmethod
    def write(path, text):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def at(self, data):
        def refresh():
            self.write(data / 'home/own', 'ours')
        return types.SimpleNamespace(
            app=self.app, data=data, home=data / 'home', game_folder=self.disc.parent, marker=data / 'home/setup.json',
            disc_file=data / 'config/disc.json', log_file=data / 'log', program='program', build='b1', key=lambda: 'k1',
            part_keys=lambda: self.keys, gcc='cc', recompiler='recompiler',
            refresh_resources=refresh, resources_intact=lambda: (data / 'home/own').is_file(),
            tool_environment=os.environ.copy, window_environment=dict)

    def start(self, place, **kw):
        self.log = []
        self.assertEqual(se.ensure(place, self.log.append, **kw), self.disc)

    def result(self, place):
        parts = se.read_json(place.marker)['parts']
        files = {name for part in parts.values() for name in part['files']}
        self.assertTrue((place.home / 'own').is_file())
        self.assertFalse((place.data / 'setup').exists())
        self.assertEqual(files | {'own', 'setup.json'}, {f.relative_to(place.home).as_posix() for f in place.home.rglob('*') if f.is_file()})
        return {name: (place.home / name).read_bytes() for name in files}

    def killed_at(self, place, point):
        """A setup that dies before (odd) or after (even) one of the renames, which
        finish every file of it. False when it got through."""
        last, before = (point + 1) // 2, point % 2
        count = [0]

        def dying(real):
            def call(*a, **kw):
                count[0] += 1
                if count[0] == last and before:
                    raise Killed
                real(*a, **kw)
                if count[0] == last:
                    raise Killed
            return call
        with mock.patch.object(os, 'replace', dying(os.replace)):
            try:
                self.start(place)
            except Killed:
                return True
        return False

    # -- A build step whose own program could not start another one (Setup.built).

    def failing(self, step, times, text='ld.lld did not start', then=None):
        """The stand-ins, with one step failing the first `times` times. Returns the starts of it."""
        starts, seen = [], []

        def is_step(args):
            name = Path(args[0]).name
            return {'join': name == 'cc' and '-r' in args, 'link': name == 'cc' and '-r' not in args and '-c' not in args,
                    'compile': name == 'cc' and '-c' in args, 'shards': name == 'compile_overlays.py', 'packs': name == 'build_a.py',
                    'generate': name == 'recompiler'}[step]

        def wrap(real):
            def call(args, cwd):
                if not is_step(args):
                    return real(args, cwd)
                folder = Path(args[args.index('--out-dir' if step == 'shards' else '-o') + 1]) if step in ('shards', 'link', 'join') else None
                if folder:
                    folder = folder if step == 'shards' else folder.parent
                    seen.append(sorted(f.name for f in folder.rglob('*') if f.suffix not in ('.log', '.files')))
                starts.append(1)
                if len(starts) <= times:
                    if folder:
                        (folder / 'left behind').write_text('half')
                    if then:
                        then()
                    return f'{text} {len(starts)}', 1
                return real(args, cwd)
            return call
        patch = mock.patch.dict(TOOLS, {name: wrap(tool) for name, tool in TOOLS.items()})
        patch.start()
        self.addCleanup(patch.stop)
        return starts, seen

    def page_of(self, place):
        """The page the player gets (and leaves with QUIT)."""
        pages = []
        with mock.patch.object(NoWindow, 'ask', lambda window, problem: pages.append(problem) or ('button', 'quit')):
            self.log = []
            try:
                se.ensure(place, self.log.append)
            except se.Stop as stop:
                return pages, stop.code
        return pages, None

    def test_failed_once_works_without_a_page(self):
        for step in ('join', 'link', 'shards'):
            with self.subTest(step):
                place = self.at(self.top / f'once-{step}')
                starts, seen = self.failing(step, 1)
                self.start(place)
                self.assertEqual(self.result(place), self.whole)
                self.assertEqual(len(starts), 3 if step == 'shards' else 2)
                self.assertEqual(seen[1], [], 'the repeat found something of the first attempt')
                self.assertEqual(sum('once more' in t and '(exit 1)' in t and 'ld.lld did not start 1' in t for t in self.log), 1)
                mock.patch.stopall()
                self.setUp()

    def test_failed_twice_shows_the_first_error(self):
        for step in ('join', 'link', 'shards'):
            with self.subTest(step):
                place = self.at(self.top / f'twice-{step}')
                starts, _ = self.failing(step, 2)
                pages, code = self.page_of(place)
                self.assertEqual(([p.title for p in pages], code, len(starts)), (['The setup did not work'], 1, 2))
                text = '\n'.join(self.log)
                self.assertIn('ld.lld did not start 2', text)
                about = next(t for t in self.log if t.startswith('setup: CompileFailed'))
                self.assertIn('ld.lld did not start 1', about)
                self.assertNotIn('ld.lld did not start 2', about)
                self.start(place)       # TRY AGAIN, or the next start
                self.assertEqual(self.result(place), self.whole)
                mock.patch.stopall()
                self.setUp()

    def test_no_repeat_after_cancel_or_on_a_full_disk(self):
        place = self.at(self.top / 'cancel')
        starts, _ = self.failing('link', 9, then=lambda: setattr(NoWindow, 'canceled', True))
        self.addCleanup(setattr, NoWindow, 'canceled', False)
        self.assertEqual((self.page_of(place), len(starts)), (([], 0), 1))
        NoWindow.canceled = False
        mock.patch.stopall()
        self.setUp()
        place = self.at(self.top / 'full')
        starts, _ = self.failing('link', 9, 'ld.lld: error: No space left on device')
        pages, _ = self.page_of(place)
        self.assertEqual((len(pages), len(starts)), (1, 1))
        self.assertNotEqual(pages[0].title, 'The setup did not work')

    def test_other_steps_are_not_repeated(self):
        """They start no program that starts another one: what Windows refuses there, Children.start sees."""
        for step in ('packs', 'generate', 'compile'):
            with self.subTest(step):
                starts, _ = self.failing(step, 9)
                pages, _ = self.page_of(self.at(self.top / f'other-{step}'))
                self.assertEqual(len(pages), 1)
                self.assertEqual(sum('once more' in t for t in self.log), 0)
                self.assertLessEqual(len(starts), 3)     # the files of a compile run side by side
                mock.patch.stopall()
                self.setUp()

    def test_killed_at_every_file(self):
        point, resumed = 1, 0
        while True:
            place = self.at(self.top / f'kill{point}')
            if not self.killed_at(place, point):
                break
            self.start(place)
            self.assertEqual(self.result(place), self.whole, point)
            resumed += 'setup: continuing' in self.log or 'setup: in place' in self.log
            shutil.rmtree(place.data)
            point += 1
        self.assertGreater(point, 20)
        self.assertGreater(resumed, 15)

    def test_left_files_damaged(self):
        """What a power cut leaves: the names are there, the contents are not."""
        damages = {'cut': lambda b: b[:len(b) // 2], 'empty': lambda b: b'', 'zeros': lambda b: b'\0' * len(b)}
        # Late enough that every kind of piece exists: before and after the switch.
        points, point = [], 1
        while True:
            place = self.at(self.top / 'probe')
            dead = self.killed_at(place, point)
            if dead and any((place.data / 'setup' / n).exists() for n in ('stage/code.json', 'ready.json')):
                points.append(point)
            shutil.rmtree(place.data)
            if not dead:
                break
            point += 1
        self.assertGreater(len(points), 5)
        tried = 0
        for point in (points[0], points[len(points) // 2], points[-1]):
            source = self.at(self.top / 'left')
            self.assertTrue(self.killed_at(source, point))
            for f in sorted(p.relative_to(source.data) for p in source.data.rglob('*') if p.is_file()):
                for name, damage in damages.items():
                    place = self.at(self.top / 'again')
                    shutil.copytree(source.data, place.data)
                    (place.data / f).write_bytes(damage((place.data / f).read_bytes()))
                    self.start(place)
                    self.assertEqual(self.result(place), self.whole, (point, f, name))
                    shutil.rmtree(place.data)
                    tried += 1
            shutil.rmtree(source.data)
        self.assertGreater(tried, 60)

    def test_finished_files_damaged(self):
        for name in [*self.whole, 'setup.json', '../config/disc.json']:
            for damage in (lambda b: b[:len(b) // 2], lambda b: b'', lambda b: b'\0' * len(b), None):
                path = self.place.home / name
                if damage:
                    path.write_bytes(damage(path.read_bytes()))
                else:
                    path.unlink()
                self.start(self.place)
                self.assertEqual(self.result(self.place), self.whole, name)

    def test_lost_program_files_are_named(self):
        """D24W9: an incomplete unpacking, or an antivirus program, takes the compiler's libraries."""
        names = [f'toolchain/bin/lib{i}.dll' for i in range(4)]
        for name in names:
            self.write(self.app / name, 'library')
        se.write_json(self.app / se.FILES, se.file_sizes(self.app))
        self.keys = se.part_keys(self.app)
        self.assertEqual(se.lost_files(self.app), [])

        def lose():
            for name in names[1:]:
                (self.app / name).unlink(missing_ok=True)
            self.write(self.app / names[0], 'lib')      # cut off
        lose()
        starts, _ = self.failing('compile', 0)
        place = self.at(self.top / 'lost')
        pages, code = self.page_of(place)
        self.assertEqual(([p.title for p in pages], code, starts), (['Files of this program are missing'], 1, []))
        self.assertIn('lib0.dll, lib1.dll, lib2.dll, and 1 more', pages[0].body)
        self.assertTrue(any(all(n in line for n in names) for line in self.log))
        for name in names:
            self.write(self.app / name, 'library')
        self.start(place)
        self.assertEqual(self.result(place), self.whole)
        mock.patch.stopall()

    def test_program_files_lost_during_the_setup(self):
        name = 'toolchain/bin/lib.dll'
        self.write(self.app / name, 'library')
        se.write_json(self.app / se.FILES, se.file_sizes(self.app))
        self.failing('compile', 9, then=lambda: (self.app / name).unlink(missing_ok=True))
        pages, _ = self.page_of(self.at(self.top / 'lost-later'))
        self.assertEqual([p.title for p in pages], ['Files of this program are missing'])

    HELD = "clang: error: cannot not open file 'mingw32-common.cfg': Permission denied"

    def test_held_files_are_waited_for(self):
        """D24W9: the tool ran, and an antivirus program had a file of ours open, for longer than a moment."""
        for step in ('packs', 'generate', 'compile', 'join', 'link', 'shards'):
            with self.subTest(step):
                notes = []
                with mock.patch.object(NoWindow, 'send', lambda window, *fields: notes.append(fields)):
                    starts, _ = self.failing(step, 20, self.HELD)
                    place = self.at(self.top / f'held-{step}')
                    self.start(place)
                self.assertEqual(self.result(place), self.whole)
                self.assertGreater(len(starts), 20)
                self.assertEqual(sum('Waiting for another program' in str(n) for n in notes), 1)
                self.assertEqual(self.log.count('setup: goes on'), 1)
                self.assertIsNone(game_code.Holds.told)
                mock.patch.stopall()
                self.setUp()

    def test_held_for_good_gets_a_page_and_goes_on_later(self):
        for step in ('compile', 'link'):
            with self.subTest(step):
                starts, _ = self.failing(step, 400, self.HELD)
                place = self.at(self.top / f'refused-{step}')
                pages, _ = self.page_of(place)
                self.assertEqual([p.title for p in pages], ['Another program blocks the setup'])
                self.assertLess(len(starts), 130)
                starts.extend([1] * 400)            # it lets go
                self.start(place)
                self.assertIn('setup: continuing', self.log)
                self.assertEqual(self.result(place), self.whole)
                mock.patch.stopall()
                self.setUp()

    def test_a_wait_ends_with_cancel(self):
        self.failing('compile', 400, self.HELD, then=lambda: setattr(NoWindow, 'canceled', True))
        self.addCleanup(setattr, NoWindow, 'canceled', False)
        self.assertEqual(self.page_of(self.at(self.top / 'cancel-held')), ([], 0))

    def test_a_program_file_that_cannot_be_read(self):
        """Read once before the setup needs it, and waited for."""
        self.write(self.app / 'toolchain/bin/lib.dll', 'library')
        self.keys = se.part_keys(self.app)
        real, left = open, [9]

        def opened(name, *more, **options):
            if str(name).endswith('lib.dll') and left[0]:
                left[0] -= 1
                raise PermissionError(13, 'Permission denied')
            return real(name, *more, **options)
        with mock.patch.object(se, 'open', opened, create=True), mock.patch.object(game_code, 'in_use', lambda e: isinstance(e, PermissionError)):
            self.start(self.at(self.top / 'unreadable'))
        self.assertEqual(left, [0])
        self.assertIn('setup: goes on', self.log)

    def test_library_errors_of_windows_count_as_held(self):
        self.assertTrue(game_code.was_held('', 3221225781))
        self.assertTrue(game_code.was_held('', -1073741515))
        self.assertFalse(game_code.was_held('error: expected expression', 1))

    # -- Windows refuses to run a program (D24Y5).

    def refusing(self, is_step, code):
        """The start of one step's program is refused with this Windows error."""
        def start(args, *more, **options):
            if is_step(Path(args[0]).name, args):
                error = OSError(22, 'refused')
                error.winerror = code
                raise error
            return Child(args, *more, **options)
        return mock.patch.object(game_code.Children, 'start', start)

    STEPS = {'pictures': lambda name, a: any('build_a.py' in str(x) for x in a), 'recompiler': lambda name, a: name == 'recompiler',
             'compiler': lambda name, a: name == 'cc' and '-c' in a, 'linker': lambda name, a: name == 'cc' and '-c' not in a}

    def test_each_refused_step_has_the_page_of_its_cause(self):
        for step, is_step in self.STEPS.items():
            for code, state, title in ((4551, 1, 'Smart App Control stopped the game'), (4581, 1, 'Smart App Control stopped the game'),
                                       (4551, 0, 'A rule of this computer stopped the game'), (4551, None, 'A rule of this computer stopped the game'),
                                       (1260, 1, 'A rule of this computer stopped the game'), (225, 1, 'An antivirus program stopped the game')):
                with self.subTest(step=step, code=code, state=state), mock.patch.object(game_code, 'smart_app_control', lambda: state):
                    place = self.at(self.top / f'{step}-{code}-{state}')
                    with self.refusing(is_step, code):
                        pages, stop = self.page_of(place)
                    self.assertEqual(([p.title for p in pages], stop), ([title], 1))
                    self.start(place)       # allowed now: it goes on from there
                    self.assertIn('setup: continuing', self.log)
                    self.assertEqual(self.result(place), self.whole)

    def test_a_refused_library_is_a_refusal_too(self):
        failed = game_code.CompileFailed
        self.assertEqual(game_code.refused_by(failed('x', '', 0xC0E90002)), 'policy')
        self.assertEqual(game_code.refused_by(failed('x', '', 0xC0E90002 - 2**32)), 'policy')
        said = "clang-23: error: unable to execute command: Couldn't execute program 'C:/a (b)/ld.lld.exe': refused.  (0x%X)"
        for number, kind in ((4551, 'policy'), (4581, 'policy'), (225, 'virus'), (1260, 'group'), (5, None), (2, None)):
            self.assertEqual(game_code.refused_by(failed('x', said % number, 1)), kind)
        for other in (failed('x', 'error: expected expression', 1), failed('x', 'unable to execute command: (0x11C7', 1), failed('x', '', 0xC0000135),
                      OSError(28, 'full'), ValueError()):
            self.assertIsNone(game_code.refused_by(other))

    def test_a_refusal_inside_a_python_step(self):
        """The packs and the movie and geometry routines run in a Python of their own: only its text comes back."""
        failed = game_code.CompileFailed
        with mock.patch.object(game_code, 'smart_app_control', lambda: 1):
            for text, kind in (('ImportError: DLL load failed while importing _imaging: refused', 'policy'), ('OSError: [WinError 4551] refused', 'policy'),
                               ('OSError: [WinError 225] refused', 'virus'), ('compile failed (exit 3236495362)', 'policy'),
                               ('compile failed (exit -1058471934)', 'policy'), ('OSError: [WinError 5] refused', None), ('compile failed (exit 1)', None)):
                self.assertEqual(game_code.refused_by(failed('x', text, 1)), kind, text)

    def test_a_refused_compiler_leaves_no_file_open(self):
        """On Windows the open log could not be deleted, and the setup stood still for two minutes (D24Y2)."""
        opened, real = [], game_code.patient

        def patient(call, *args, **options):
            made = real(call, *args, **options)
            if call is open and str(args[0]).endswith('.log'):
                opened.append(made)
            return made
        with self.refusing(self.STEPS['compiler'], 4551), mock.patch.object(game_code, 'patient', patient), \
                mock.patch.object(game_code, 'smart_app_control', lambda: 1):
            pages, _ = self.page_of(self.at(self.top / 'open-log'))
        self.assertEqual([p.title for p in pages], ['Smart App Control stopped the game'])
        self.assertTrue(opened)
        self.assertTrue(all(f.closed for f in opened))

    def test_a_refused_python_module(self):
        lost = ImportError('DLL load failed while importing _ctypes: refused')
        for state, kind in ((1, 'policy'), (0, None), (None, None)):
            with mock.patch.object(game_code, 'smart_app_control', lambda: state):
                self.assertEqual(game_code.refused_by(lost), kind)
                self.assertIsNone(game_code.refused_by(ImportError('No module named x')))
                self.assertEqual(game_code.refused_by(ImportError('DLL load failed while importing _ctypes: An Application Control policy has blocked this file.')), 'policy')

    def test_a_refused_window_stops_the_setup_with_a_message(self):
        """Without it the setup worked on unseen (D24Y2)."""
        refused = OSError(22, 'refused')
        refused.winerror = 4551
        boxes, answers = [], [4, 2]        # RETRY, then CANCEL

        def box(owner, text, title, flags):
            boxes.append((text.split('\n')[0], flags & 0xF))
            return answers.pop(0)
        windll = types.SimpleNamespace(user32=types.SimpleNamespace(MessageBoxW=box))
        place = self.at(self.top / 'unseen')
        place.program = 'program'
        import ctypes
        with mock.patch.object(se, 'Window', WINDOW), mock.patch.object(game_code, 'start_patiently', side_effect=refused) as starts, \
                mock.patch.object(game_code, 'smart_app_control', lambda: 1), mock.patch.object(ctypes, 'windll', windll, create=True), \
                mock.patch.object(se, 'no_error_dialogs', lambda *a: None), mock.patch.object(se, 'HANDS_OVER', False), \
                mock.patch.object(WINDOW, 'message_box', lambda window, problem: self.as_windows(window, problem)):
            with self.assertRaises(se.Stop):
                se.ensure(place, self.log.append)
        self.assertEqual(boxes, [('Smart App Control stopped the game', 5)] * 2)
        self.assertEqual(starts.call_count, 2)          # RETRY tried the window again
        self.assertFalse((place.data / 'setup/objects').exists())

    @staticmethod
    def as_windows(window, problem, real=se.Window.message_box):
        with mock.patch.object(se, 'os', types.SimpleNamespace(name='nt')):
            return real(window, problem)

    def test_finished_game_starts_without_the_compiler(self):
        self.write(self.app / 'toolchain/bin/lib.dll', 'library')
        se.write_json(self.app / se.FILES, se.file_sizes(self.app))
        (self.app / 'toolchain/bin/lib.dll').unlink()
        self.start(self.place)

    def test_a_tool_that_always_fails_gets_a_page(self):
        place = self.at(self.top / 'bad')
        with mock.patch.dict(TOOLS, cc=lambda args, cwd: 'no'):
            for _ in range(2):
                with self.assertRaisesRegex(AssertionError, 'a page: The setup did not work'):
                    self.start(place)
        self.start(place)
        self.assertEqual(self.result(place), self.whole)


if __name__ == '__main__':
    unittest.main()
