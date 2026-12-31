"""D24V step 2: the installer, stopped at every single change of a file
(tools/local/updater.py). The versions are small scripts; the real ones are
tried by tools/release/update_test.py."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import types
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import setup_engine  # noqa: E402
import updater  # noqa: E402
digest = setup_engine.game_code.digest

# A new version: what a real one does to the data folder, then as MODE says.
NEW = '''#!/bin/sh
# {version}
d="{data}"; h="$d/home"; echo "$DNTTK_UPDATE_TRIAL $@" >> "{top}/starts"
[ -n "$DNTTK_UPDATE_TRIAL" ] || exit 0
printf new > "$h/game.new"; mv "$h/game.new" "$h/game"
rm -f "$h/old.pack"; echo '{{"parts": {{}}, "program": "new"}}' > "$h/setup.json"
echo '{{"version": 999}}' > "$d/config/player-profiles.json"; mkdir -p "$d/setup"; echo x > "$d/setup/ready.json"
case {mode} in
 good) echo {version} > "$d/update/proof"; sleep 0.6; exit 0;;
 crash) exit 3;;
 early) exit 0;;
 held) echo x >> "{top}/held"; [ $(wc -l < "{top}/held") -lt 3 ] && exit 75; echo {version} > "$d/update/proof"; sleep 0.6; exit 0;;
 stays) echo $$ > "{top}/pid"; exec sleep 60;;
 other) echo 9.9.9 > "$d/update/proof"; exit 3;;
esac
'''
RUN = '''import json, os, sys
sys.path[:0] = [{tools!r}, {here!r}]
import test_updater as t, updater
stop, count = int(sys.argv[2]), 0
def step(name):
    global count
    count += 1
    print(count, name, flush=True)
    if count == stop:
        os._exit(77)
    if count == -stop:
        raise OSError(28, 'No space left on device')
updater.step = step
place = t.place(sys.argv[1])
u = updater.Update(place, lambda text: print('log', text, flush=True))
code = None if u.asked() and not u.state.exists() and sys.argv[3] == 'close' else u.resume(['--x'])
if code is None and u.asked():
    code = u.install(['--x'], lambda title, body: print('page', title, flush=True) or 'ok')
print('steps', count, 'code', code, flush=True)
'''


class Lock:
    held = True

    def release(self):
        pass


def place(top):
    top = Path(top)
    data = top / 'data'
    p = types.SimpleNamespace(data=data, home=data / 'home', marker=data / 'home/setup.json', settings_file=data / 'config/player-profiles.json', memcards=data / 'saves',
                              logs=data / 'logs', version='0.1.0-beta.1', appimage=top / 'My Games/Duke.AppImage', lock=Lock(), app=top)
    if p.appimage.is_file() and b'0.1.0-beta.2' in p.appimage.read_bytes():
        p.version = '0.1.0-beta.2'      # the new one is started
    p.clean_environment = lambda: {k: v for k, v in os.environ.items() if not k.startswith('DNTTK')}
    p.lock_again = lambda: True
    p.key = lambda: 'k'
    return p


def snapshot(folder):
    return {str(f.relative_to(folder)): f.read_bytes() for f in sorted(folder.rglob('*')) if f.is_file()}


@unittest.skipUnless(os.name == 'posix', 'scripts stand for the versions')
class Updates(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.top = Path(self.temp.name)
        self.addCleanup(self.temp.cleanup)
        (self.top / 'run.py').write_text(RUN.format(tools=str(ROOT / 'tools/local'), here=str(ROOT / 'tests/local')))

    def make(self, mode='good', version='0.1.0-beta.2'):
        for name in ('data', 'My Games'):
            if (self.top / name).exists():
                subprocess.run(['rm', '-rf', self.top / name], check=True)
        for name in ('starts', 'held', 'pid'):
            (self.top / name).unlink(missing_ok=True)
        p = self.place = place(self.top)
        for folder in (p.home, p.memcards / 'slots', p.settings_file.parent, p.logs, p.appimage.parent / 'game', p.data / 'update'):
            folder.mkdir(parents=True)
        p.appimage.write_text('#!/bin/sh\n# old\nexit 0\n')
        p.appimage.chmod(0o755)
        (p.appimage.parent / 'game/disc.bin').write_bytes(os.urandom(5000))
        (p.home / 'game').write_text('old game')
        (p.home / 'old.pack').write_text('old pack')
        p.marker.write_text(json.dumps({'program': 'old', 'version': p.version, 'parts': {
            'game': {'key': 'a', 'files': {n: [(p.home / n).stat().st_size, digest(p.home / n), 1] for n in ('game', 'old.pack')}}}}))
        p.settings_file.write_text('{"version": 101}')
        for n in ('card1.mcd', 'card2.mcd', 'slots/1.sav'):
            (p.memcards / n).write_bytes(os.urandom(3000))
        self.new = NEW.format(version=version, data=p.data, top=self.top, mode=mode).encode()
        self.old = p.appimage.read_bytes()
        self.way = updater.AppImage(p.appimage)
        self.way.file.write_bytes(self.new)
        self.note = self.way.file.with_name(self.way.file.name + '.install')
        self.note.write_text(f'version {version}\nkind appimage\nsize {len(self.new)}\nunpacked {len(self.new)}\nsha256 {digest(self.way.file)}\n')
        self.saves, self.disc = snapshot(p.memcards), snapshot(p.appimage.parent / 'game')
        self.made, self.config = snapshot(p.home), snapshot(p.settings_file.parent)

    def go(self, stop=0, when='close'):
        """`close`: the game has just closed with the player's yes; `start`: the next start of the old or new file."""
        r = subprocess.run([sys.executable, '-B', self.top / 'run.py', self.top, str(stop), when], capture_output=True, text=True, timeout=60)
        self.assertIn(r.returncode, (0, 77), r.stderr)
        return r.stdout, r.returncode == 77

    def untouched(self):
        self.assertEqual(snapshot(self.place.memcards), self.saves)
        self.assertEqual(snapshot(self.place.appimage.parent / 'game'), self.disc)

    def is_old(self):
        p = self.place
        self.assertEqual(p.appimage.read_bytes(), self.old)
        self.assertEqual((p.home / 'game').read_text(), 'old game')
        self.assertEqual((p.home / 'old.pack').read_text(), 'old pack')
        self.assertEqual(json.loads(p.marker.read_text())['parts'], json.loads(self.made['setup.json'])['parts'])
        self.assertEqual(snapshot(p.settings_file.parent), self.config)
        self.assertFalse((p.data / 'setup').exists())

    def is_new(self):
        self.assertEqual(self.place.appimage.read_bytes(), self.new)
        self.assertTrue(os.access(self.place.appimage, os.X_OK))
        self.assertEqual(json.loads(self.place.settings_file.read_text()), {'version': 999})

    def clean(self):
        left = [f.name for f in self.place.appimage.parent.iterdir()] + [f.name for f in (self.place.data / 'update').iterdir()]
        self.assertEqual(sorted(n for n in left if n != self.way.file.name), ['Duke.AppImage', 'game'])

    def test_it_updates(self):
        self.make()
        out, _ = self.go()
        self.is_new(), self.untouched(), self.clean()
        self.assertFalse(self.way.file.exists())
        self.assertEqual(snapshot(self.place.data / 'saves-before-update'), self.saves)
        self.assertEqual((self.top / 'starts').read_text(), '1 --x\n')
        self.assertIn('code 0', out)

    def test_a_version_that_fails_changes_nothing(self):
        for mode, page in (('crash', True), ('other', True), ('early', False)):
            self.make(mode)
            out, _ = self.go()
            self.is_old(), self.untouched(), self.clean()
            self.assertEqual('page' in out, page)
            self.assertEqual(self.way.file.exists(), mode == 'early', 'only one that was closed early is offered without a new download')

    def test_a_damaged_download(self):
        self.make()
        self.way.file.write_bytes(self.new[:-9])
        out, _ = self.go()
        self.is_old(), self.untouched(), self.clean()
        self.assertIn('page The game was not updated', out)
        self.assertFalse((self.top / 'starts').exists())

    def test_a_new_version_shows_no_page_before_its_title(self):
        """It would wait for the player, and the old one for it."""
        self.make()
        p, log = self.place, []
        with mock.patch.dict(os.environ, {updater.TRIAL: '1'}):
            u = updater.Update(p, log.append)
        self.assertFalse(u.fails('A page', 'of a trial that is over'))
        (p.data / 'update/state.json').write_text('{}')
        self.assertTrue(u.fails('A page', 'text'))
        self.assertEqual((p.data / 'update/problem').read_text(), 'A page')
        (p.data / 'update/proof').write_text('x')
        self.assertFalse(u.fails('A page', 'after the title'))
        self.assertFalse(updater.Update(p, log.append).fails('A page', 'of the old version'))

    def test_one_that_is_held_back_is_no_failure(self):
        """An antivirus program tests it first: it is started again until it may begin."""
        self.make('held')
        out, _ = self.go()
        self.is_new(), self.untouched(), self.clean()
        self.assertEqual((self.top / 'held').read_text().count('x'), 3)
        self.assertNotIn('page', out.replace('/page', ''))

    def test_windows_says_not_now(self):
        self.make()
        u, log = updater.Update(self.place, lambda text: log.append(text)), []

        def refused(code):
            e = OSError(13, 'refused')
            e.winerror = code
            return e
        with mock.patch.object(updater.time, 'sleep'):
            with mock.patch.object(updater.subprocess, 'Popen', side_effect=[refused(5), refused(32), refused(5), 'runs']):
                self.assertEqual(u.begin(['x'], {}, updater.time.monotonic() + 99), 'runs')
            for code, until in ((225, 99), (4551, 99), (5, 0)):        # a verdict is one at once; and not for ever
                with mock.patch.object(updater.subprocess, 'Popen', side_effect=[refused(code)]), self.assertRaises(OSError):
                    u.begin(['x'], {}, updater.time.monotonic() + until)

    def test_one_that_starts_too_late(self):
        """Held for so long that the old version went back, or is played by now."""
        self.make()
        with mock.patch.dict(os.environ, {updater.TRIAL: '1'}):
            u = updater.Update(self.place, lambda text: None)
        self.assertTrue(u.late())
        (self.place.data / 'update/state.json').write_text('{"version": "0.1.0-beta.2"}')
        self.assertFalse(u.late())
        self.assertFalse(updater.Update(self.place, lambda text: None).late())

    def test_cancel_while_the_new_version_starts(self):
        """The page's CANCEL (Windows) ends it, also one that hangs, and goes back."""
        self.make('stays')
        page = types.SimpleNamespace(canceled=False, handed=False, child=None, sent=[], step=lambda text: None, progress=lambda value: None, close=lambda: page.sent.append('closed'))
        page.send = lambda *what: page.sent.append(what)
        u = updater.Update(self.place, lambda text: None)
        u.page = page
        began = updater.time.monotonic()
        threading.Timer(1.5, lambda: setattr(page, 'canceled', True)).start()
        self.assertEqual(u.install([], None), 0)
        self.assertLess(updater.time.monotonic() - began, 10)
        with self.assertRaises(ProcessLookupError):
            os.kill(int((self.top / 'pid').read_text()), 0)
        self.is_old(), self.untouched(), self.clean()
        self.assertTrue(self.way.file.exists(), 'offered again without a new download')
        self.assertIn('closed', page.sent)

    def test_a_full_drive_at_every_step(self):
        """Every change of a file until the new version starts fails once: the old one says so and plays on."""
        self.make()
        out, _ = self.go()
        names = [line.split(' ', 1)[1] for line in out.splitlines() if line[:1].isdigit()]
        for stop in range(1, names.index('start the new version') + 1):
            with self.subTest(step=names[stop - 1]):
                self.make()
                out, _ = self.go(-stop)
                self.is_old(), self.untouched(), self.clean()
                self.assertIn('page The game was not updated', out)
                self.assertFalse((self.top / 'starts').exists())

    def test_a_file_that_is_no_program(self):
        self.make()
        self.new = b'\x7fELF nonsense'
        self.way.file.write_bytes(self.new)
        self.note.write_text(f'version 0.1.0-beta.2\nkind appimage\nsize {len(self.new)}\nunpacked 9\nsha256 {digest(self.way.file)}\n')
        out, _ = self.go()
        self.is_old(), self.untouched(), self.clean()
        self.assertIn('page The new version does not work here', out)

    def test_stopped_at_every_step(self):
        """A power cut before each change of a file, then a second one in the start that puts things right."""
        for mode in ('good', 'crash', 'early'):
            self.make(mode)
            out, _ = self.go()
            steps = int(out.rpartition('steps ')[2].split()[0])
            self.assertGreater(steps, 12)
            for stop in range(1, steps + 1):
                for again in (0, 1, 2, 4, 7, 99):
                    with self.subTest(mode=mode, stop=stop, again=again):
                        self.make(mode)
                        _, stopped = self.go(stop)
                        self.assertTrue(stopped)
                        self.assertIn(self.place.appimage.read_bytes(), (self.old, self.new))
                        self.assertTrue(os.access(self.place.appimage, os.X_OK))
                        if again:
                            self.go(again, 'start')
                        self.go(when='start')
                        if self.place.appimage.read_bytes() == self.old:
                            self.is_old()
                        else:
                            self.assertEqual(mode, 'good')
                            self.is_new()
                        self.untouched()


START = """import os, sys
app = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [{tools!r}, {here!r}]
import test_updater as t
t.program(app, sys.argv[1:])
"""


def program(app, argv):
    """What player.py does with an update, in place of the real one. The game asks for the
    update when `ask` is there; a new version behaves as `mode` says."""
    app = Path(app)
    top = app.parent
    count, stop = 0, int(os.environ.get('STOP', 0))
    trial = bool(os.environ.get(updater.TRIAL))

    def step(name):
        nonlocal count
        count += 1
        if not trial:
            with open(top / 'steps', 'a') as f:
                f.write(name + '\n')
            if count == stop:
                os._exit(77)
    updater.step = step
    p = place(top)
    p.appimage, p.app, p.version = None, app, (app / 'VERSION').read_text().strip()
    p.key = lambda: 'k'
    u = updater.Update(p, lambda text: print(text, flush=True))
    p.update = u
    code = u.resume(argv)
    if code is None:
        with open(top / 'starts', 'a') as f:
            f.write(f'{p.version} {trial}\n')
        if trial:
            mode = (top / 'mode').read_text()
            p.settings_file.write_text('{"version": 999}')
            if mode == 'good':
                u.proof.write_text(p.version)
                time.sleep(0.6)
            sys.exit({'good': 0, 'crash': 3}[mode])
        if (top / 'ask').exists():
            (top / 'ask').unlink()
            size, sha = u.way.file.stat().st_size, digest(u.way.file)
            u.note().write_text(f'version 0.1.0-beta.2\nkind {u.way.kind}\nsize {size}\nunpacked 100000\nsha256 {sha}\n')
            code = u.install(argv, lambda title, body: print('page', title, body, flush=True) or 'ok')
    sys.exit(code or 0)


@unittest.skipUnless(os.name == 'posix' and shutil.which('cc'), 'needs a compiler')
class Folders(unittest.TestCase):
    """The unpacked download: the real start file, a real archive, small program folders."""
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.temp.cleanup)
        cls.base = Path(cls.temp.name)
        subprocess.run(['cc', '-Wall', '-Werror', '-o', cls.base / 'duke-ttk', ROOT / 'tools/release/launcher.c'], check=True)
        for n in (1, 2, 3):
            top = cls.base / str(n) / 'duke-ttk-recomp'
            app = top / 'app'
            for folder in (app / 'python/bin', app / 'tools/local', top / 'licenses', top / 'game'):
                folder.mkdir(parents=True)
            shutil.copy2(cls.base / 'duke-ttk', top / 'duke-ttk')
            (top / 'README.txt').write_text(f'read me {n}')
            (top / 'licenses/a.txt').write_text(f'license {n}')
            (top / 'game/put the disc here.txt').write_text(f'{n}')
            (app / 'python/bin/python3').write_text(f'#!/bin/sh\nexec "{sys.executable}" "$@"\n')
            (app / 'python/bin/python3').chmod(0o755)
            (app / 'tools/local/player.py').write_text(START.format(tools=str(ROOT / 'tools/local'), here=str(ROOT / 'tests/local')))
            (app / 'VERSION').write_text(f'0.1.0-beta.{n}\n')
            (app / 'BUILD').write_text(f'build{n}\n')
            (app / 'parts.json').write_text('{}')
            setup_engine.write_json(app / 'files.json', setup_engine.file_sizes(app))
            with tarfile.open(cls.base / f'{n}.tar.gz', 'w:gz') as t:
                t.add(top, 'duke-ttk-recomp')

    def make(self, mode='good'):
        self.top = self.base / 'player'
        shutil.rmtree(self.top, ignore_errors=True)
        shutil.copytree(self.base / '1/duke-ttk-recomp', self.top)
        (self.top / 'game/disc.bin').write_bytes(os.urandom(5000))
        (self.top / 'mode').write_text(mode)
        (self.top / 'ask').touch()
        data = self.data = self.top / 'data'
        for folder in ('home', 'config', 'saves', 'update', 'logs'):
            (data / folder).mkdir(parents=True)
        (data / 'home/game').write_text('old game')
        (data / 'home/setup.json').write_text(json.dumps({'parts': {'game': {'files': {'game': [8, digest(data / 'home/game'), 1]}}}}))
        (data / 'config/player-profiles.json').write_text('{"version": 101}')
        (data / 'saves/card1.mcd').write_bytes(os.urandom(3000))
        shutil.copy2(self.base / '2.tar.gz', data / 'update/download.tar.gz')
        self.kept = snapshot(self.top / 'game'), snapshot(data / 'saves')

    def start(self, stop=0):
        (self.top / 'steps').unlink(missing_ok=True)
        (self.top / 'starts').unlink(missing_ok=True)
        r = subprocess.run([self.top / 'duke-ttk', '--x'], env=dict(os.environ, STOP=str(stop)), capture_output=True, text=True, timeout=60)
        self.assertIn(r.returncode, (0, 77), r.stdout + r.stderr)
        self.assertEqual((snapshot(self.top / 'game'), snapshot(self.data / 'saves')), self.kept)
        starts = self.top / 'starts'
        return r.stdout + r.stderr, starts.read_text().split('\n')[:-1] if starts.exists() else []

    def apps(self):
        return sorted(f.name for f in self.top.iterdir() if f.name.startswith('app'))

    def test_it_updates_and_tidies(self):
        self.make()
        self.assertEqual(self.start()[1], ['0.1.0-beta.1 False', '0.1.0-beta.2 True'])
        self.assertEqual((self.top / 'app-now.txt').read_text(), 'app-0.1.0-beta.2\nbuild1\n')
        self.assertEqual(self.start()[1], ['0.1.0-beta.2 False'])
        self.assertEqual(self.apps(), ['app-0.1.0-beta.2', 'app-now.txt'])
        self.assertEqual((self.top / 'README.txt').read_text(), 'read me 2')
        self.assertEqual((self.top / 'licenses/a.txt').read_text(), 'license 2')
        self.assertFalse((self.data / 'update/download.tar.gz').exists())
        (self.top / 'app-now.txt').unlink()             # lost: the program is found all the same
        self.assertEqual(self.start()[1], ['0.1.0-beta.2 False'])
        # A newer download, unpacked over it by hand, is what starts.
        self.assertEqual(subprocess.run(['tar', 'xzf', self.base / '3.tar.gz', '-C', self.top, '--strip-components=1'], capture_output=True).returncode, 0)
        self.kept = snapshot(self.top / 'game'), self.kept[1]
        self.assertEqual(self.start()[1], ['0.1.0-beta.3 False'])
        self.assertEqual(self.apps(), ['app'])

    def test_by_hand_over_a_pointer(self):
        self.make()
        self.start()
        subprocess.run(['tar', 'xzf', self.base / '3.tar.gz', '-C', self.top, '--strip-components=1'], check=True)
        self.kept = snapshot(self.top / 'game'), self.kept[1]
        self.assertEqual(self.start()[1], ['0.1.0-beta.3 False'])

    def test_the_mark_of_a_download_stays(self):
        """Windows: what is unpacked from a marked download is marked too."""
        self.make()
        p = place(self.top)
        way = updater.Folder(self.top / 'app', p.data, 'tar')
        for came in (b'[ZoneTransfer]\r\nZoneId=3\r\n', None):
            marked = {}
            way.meant('0.1.0-beta.2')
            with mock.patch.object(updater, 'mark_of', lambda path: came), mock.patch.object(updater, 'mark', lambda path, data: marked.update({path.name: data})):
                way.unpack({'version': '0.1.0-beta.2', 'unpacked': 1000})
            files = {f.name for f in way.new_app.rglob('*') if f.is_file()}
            self.assertEqual(marked, dict.fromkeys(files, came) if came else {})

    def test_bad_archives(self):
        for name in ('duke-ttk-recomp/app/../../../evil', '/etc/evil', 'other/app/x', 'duke-ttk-recomp/app/a\\b'):
            with self.subTest(name=name):
                self.make()
                with tarfile.open(self.data / 'update/download.tar.gz', 'w:gz') as t:
                    t.addfile(tarfile.TarInfo(name))
                self.assertIn('page The game was not updated', self.start()[0])
                self.assertEqual(self.apps(), ['app'])
        self.make()
        (self.data / 'update/download.tar.gz').write_bytes((self.base / '2.tar.gz').read_bytes()[:900])
        self.assertIn('cannot be unpacked', self.start()[0])
        self.assertEqual(self.start()[1], ['0.1.0-beta.1 False'])

    def test_stopped_at_every_step(self):
        for mode in ('good', 'crash'):
            self.make(mode)
            self.start()
            steps = len((self.top / 'steps').read_text().splitlines())
            self.assertGreater(steps, 12)
            for stop in range(1, steps + 1):
                for again in (0, 1, 2, 4, 7):
                    with self.subTest(mode=mode, stop=stop, again=again):
                        self.make(mode)
                        self.start(stop)
                        if again:
                            self.start(again)
                        started = self.start()[1]
                        self.assertTrue(started, 'something started')
                        self.start()
                        new = (self.top / 'app-now.txt').is_file()
                        self.assertEqual(self.apps(), ['app-0.1.0-beta.2', 'app-now.txt'] if new else ['app'])
                        config = json.loads((self.data / 'config/player-profiles.json').read_text())
                        self.assertEqual(config, {'version': 999 if new else 101})
                        self.assertFalse(new and mode == 'crash')
                        self.assertEqual(sorted(p.name for p in (self.data / 'update').iterdir() if p.name != 'download.tar.gz'), [])


if __name__ == '__main__':
    unittest.main()
