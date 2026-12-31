#!/usr/bin/env python3
"""D24V: does a finished download really update itself? No version goes out whose
updater was not tried this way, from the version before.

    update_test.py --old FILE --new FILE --new-release FOLDER --key KEY --disc FOLDER --work FOLDER [CASE...]

FILE is an AppImage or a .tar.gz, both of the same kind. Both are test builds (CMakeLists.txt, TTK_UPDATE_TEST_ADDRESS and _KEY): they ask
http://127.0.0.1:39417, where this tool answers. The old one is set up from the
disc once; every case starts from a copy of that. After each case the cards,
saves and disc folder are compared byte for byte with before. Offscreen, one game
at a time.

    good      UPDATE, the new version is at its title and has the old one's place; it
              starts again without a setup, and the old save loads
    first-line
              nothing is asked in a new player's first start
    cancel lost truncated damaged gone signature readonly
              nothing changes, and the page says why
    crash broken
              the new version does not work: the old one is back
    killed    everything is killed in the download, on trial before the title, and
              just after it; the next start works
    second    started a second time while the new version is on trial
    long      a new version with other game code: stopped in its setup, then to its end
"""
import argparse
import hashlib
import http.server
import os
from pathlib import Path
import re
import shutil
import signal
import socket
import subprocess
import sys
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import first_start  # noqa: E402
import update_file  # noqa: E402

PORT = 39417
URL = f'http://127.0.0.1:{PORT}'
TITLE = (12, 12)
# A pad on the test computer must not press the buttons.
# Nor may the game reach the desktop: with only the variable missing the bus is still
# found in XDG_RUNTIME_DIR, and OPEN DOWNLOAD PAGE then opens the player's own browser.
QUIET = {'DBUS_SESSION_BUS_ADDRESS': 'disabled:', 'SDL_GAMECONTROLLER_IGNORE_DEVICES': '0x054c/0x0268', 'SDL_HIDAPI_IGNORE_DEVICES': '0x054c/0x0268', 'SDL_JOYSTICK_HIDAPI': '0'}


class Failed(Exception):
    pass


def digest(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


# The game's own log of its folders, one more entry with every start.
OWN_LOG = 'writable-state.log'


def table(folder):
    return {f.relative_to(folder).as_posix(): digest(f) for f in sorted(folder.rglob('*')) if f.is_file() and f.name != OWN_LOG} if folder.is_dir() else {}


def fill_card(path, seed):
    """A used card: a save of one block in the first place, with its directory entry."""
    card = bytearray(path.read_bytes())
    if len(card) != 131072 or card[:2] != b'MC':
        raise Failed(f'{path.name} is no card')
    entry = bytearray(128)
    entry[0], entry[4:8], entry[8:10] = 0x51, (8192).to_bytes(4, 'little'), b'\xff\xff'
    name = f'BASLUS-00583TEST{seed}'.encode()
    entry[10:10 + len(name)] = name
    for b in entry[:127]:
        entry[127] ^= b
    card[128:256] = entry
    block = bytearray(hashlib.shake_256(bytes([seed])).digest(8192))
    block[:4] = b'SC\x11\x01'
    card[8192:16384] = block
    path.write_bytes(card)


class Site(http.server.BaseHTTPRequestHandler):
    news, package, mode, asked = b'', None, '', []

    def log_message(self, *_):
        pass

    def do_GET(self):
        cls = type(self)
        cls.asked.append(self.path)
        if self.path == '/update.txt':
            self.send_response(200)
            self.end_headers()
            return self.wfile.write(cls.news)
        if cls.mode == 'gone':
            return self.send_error(404)
        size, sent = cls.package.stat().st_size, 0
        self.send_response(200)
        self.send_header('Content-Length', str(size))
        self.end_headers()
        try:
            with cls.package.open('rb') as f:
                while part := f.read(1 << 18):
                    if cls.mode == 'damaged' and sent == 0:
                        part = part[:5000] + bytes([part[5000] ^ 1]) + part[5001:]
                    if cls.mode in ('lost', 'truncated') and sent > size // 2:
                        self.wfile.flush()
                        return self.connection.shutdown(socket.SHUT_RDWR)
                    self.wfile.write(part)
                    sent += len(part)
                    if cls.mode == 'slow':
                        time.sleep(0.05)
        except OSError:
            pass


def still_apart(g):
    """Before a page is opened: every process of the game has the stand-in browser and no bus."""
    for pid in subprocess.run(['pgrep', '-g', str(g.p.pid)], capture_output=True, text=True).stdout.split():
        try:
            env = Path(f'/proc/{pid}/environ').read_bytes().split(b'\0')
        except OSError:
            continue
        if b'DBUS_SESSION_BUS_ADDRESS=disabled:' not in env or not any(v.startswith(b'PATH=' + bytes(g.input.parent / 'bin')) for v in env):
            raise Failed(f'process {pid} could reach the desktop')


class Game(first_start.Start):
    """The player's own file, with its data folder."""
    def __init__(self, a, folder, start, *more, data=None):
        self.port, self.prefix, self.name = a.port, None, None
        self.data = data or folder / 'data'
        self.input = folder / 'input'
        self.input.write_text('')
        with socket.socket() as s:
            if s.connect_ex(('127.0.0.1', a.port)) == 0:
                raise Failed(f'port {a.port} is in use')
        env = {k: v for k, v in os.environ.items() if not k.startswith(('DNTTK_', 'PSX_')) and k not in ('DISPLAY', 'WAYLAND_DISPLAY')}
        env.update(QUIET, SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy', DNTTK_TEST_UNCAPTURED='1', DNTTK_TEST_EDGES='1',
                   DNTTK_DATA_DIR=str(self.data), DNTTK_TEST_INPUT=str(self.input), PATH=f'{folder}/bin:{env["PATH"]}')
        self.log = folder / 'start.log'
        with self.log.open('a') as out:
            self.p = subprocess.Popen([*start, '--debug-port', str(a.port), *more], env=env, stdin=subprocess.DEVNULL, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)

    def kill_all(self):
        """The launchers of both versions, the game and its tools, all at once, as a power cut does."""
        os.killpg(self.p.pid, signal.SIGKILL)
        self.p.wait()
        time.sleep(2)

    def kill_own(self):
        self.kill()

    def screen(self):
        try:
            return self.u(0x800d24e4, 2), self.u(0x800d24d2, 2)
        except (OSError, RuntimeError, ValueError):
            return None

    def tap(self, key, rest=0.4):
        self.keys(key)
        time.sleep(0.15)
        self.keys('')
        time.sleep(rest)

    def title(self, limit=120):
        """At PRESS START, past the films."""
        end = time.monotonic() + limit
        while time.monotonic() < end:
            if self.p.poll() is not None:
                raise Failed(f'it ended with {self.p.returncode} before the title')
            if self.screen() == TITLE:
                return self
            self.tap('enter')
        self.kill()
        raise Failed('no title')

    def menu(self):
        self.title()
        time.sleep(9)       # the menu takes keys once its view is there
        self.tap('enter', 2)
        return self

    def install(self, t, rest=0.0):
        """UPDATE. The page takes keys once its view is there: later on a slow computer."""
        for _ in range(10):
            self.tap('enter', 0)
            end = time.monotonic() + 3
            while time.monotonic() < end:
                if t.says('[TTK update] installing'):
                    return time.sleep(rest)
                time.sleep(0.05)
        raise Failed('UPDATE does nothing')

    def picture(self, path):
        self.shot(path)

    def ended(self, limit=60):
        try:
            return self.p.wait(limit)
        except subprocess.TimeoutExpired:
            raise Failed('the program did not end') from None


class Trial:
    def __init__(self, a, name, new=None, release=None):
        self.a, self.name = a, name
        self.top = a.work / name
        if self.top.exists():
            subprocess.run(['chmod', '-R', 'u+w', self.top], check=True)
            shutil.rmtree(self.top)
        self.top.mkdir()
        self.place = self.top / 'My Games'
        self.place.mkdir()
        (self.top / 'bin').mkdir()
        browser = self.top / 'bin/xdg-open'        # never the player's browser
        browser.write_text(f'#!/bin/sh\necho "$@" >> "{self.top}/opened"\n')
        browser.chmod(0o755)
        self.tar = a.old.name.endswith('.tar.gz')
        if self.tar:        # the player's folder, with another name than in the archive
            self.home = self.place / 'Duke folder'
            self.home.mkdir()
            subprocess.run(['tar', 'xzf', a.old, '-C', self.home, '--strip-components=1'], check=True)
            self.official = self.home / 'duke-ttk'
            self.place = self.home
            for f in (self.home / 'game').iterdir():
                f.unlink()
            for f in a.disc.iterdir():
                (self.home / 'game' / f.name).symlink_to(f)
        else:
            self.official = self.place / 'Duke Nukem.AppImage'
            shutil.copy2(a.old, self.official)
            (self.place / 'game').symlink_to(a.disc)
        self.new, self.release = new or a.new, release or a.new_release
        if (a.work / 'base').is_dir():
            shutil.copytree(a.work / 'base', self.top / 'data', symlinks=True)
        self.data = self.top / 'data'
        self.saves, self.config = table(self.data / 'saves'), table(self.data / 'config')
        self.old = self.whole() if self.tar else digest(a.old)
        self.disc = sorted(f.name for f in (self.place / 'game').iterdir())

    def lock_place(self):
        self.place.chmod(0o555)

    def unlock_place(self):
        self.place.chmod(0o755)

    def opened(self):
        return (self.top / 'opened').is_file()

    def whole(self):
        """The program folder that starts, as one hash of all its files."""
        pointer = self.home / 'app-now.txt'
        app = self.home / (pointer.read_text().splitlines()[0] if pointer.is_file() else 'app')
        return hashlib.sha256(repr(sorted((k, v) for k, v in table(app).items() if not k.startswith('beside/'))).encode()).hexdigest()

    def version(self):
        return (self.release / 'app/VERSION').read_text().strip()

    def new_version(self):
        return hashlib.sha256(repr(sorted(table(self.release / 'app').items())).encode()).hexdigest() if self.tar else digest(self.new)

    def wrong_key(self):
        other = self.a.work / 'other.pem'
        if not other.exists():
            update_file.new_key(other)
        return other

    def serve(self, mode='', key=None):
        version = (self.release / 'app/VERSION').read_text().strip()
        line = update_file.download('tar' if self.tar else 'appimage', self.new, f'{URL}/new', self.release, test=True)
        Site.news = update_file.sign(update_file.body(version, '2027-01-09', 'https://example.org/duke', ['A TEST'], [line]), [key or self.a.key])
        Site.package, Site.mode, Site.asked = self.new, mode, []

    def start(self, *more):
        return Game(self.a, self.top, [str(self.official)], *more)

    def text(self):
        f = self.data / 'logs/setup.log'
        return f.read_text(errors='replace') if f.is_file() else ''

    def wait_for(self, words, limit=90):
        end = time.monotonic() + limit
        while words not in self.text():
            if time.monotonic() > end:
                raise Failed(f'the log does not say "{words}"')
            time.sleep(0.1)

    def says(self, words):
        logs = sorted((self.data / 'logs').glob('session-*.log'))
        return bool(logs) and words in logs[-1].read_text(errors='replace')

    def wait_session(self, words, limit=90):
        """In the newest session log."""
        end = time.monotonic() + limit
        while time.monotonic() < end:
            if self.says(words):
                return
            time.sleep(0.1)
        raise Failed(f'no session log says "{words}"')

    def same(self, new, settings=True):
        want = self.new_version() if new else self.old
        if (self.whole() if self.tar else digest(self.official)) != want:
            raise Failed(f'the file is not the {"new" if new else "old"} version')
        if not os.access(self.official, os.X_OK):
            raise Failed('the file is no program any more')
        if table(self.data / 'saves') != self.saves:
            raise Failed('saves or cards changed')
        if settings and not new:
            now = {k: v for k, v in table(self.data / 'config').items() if k != 'updates.txt' and k != 'update-news.txt'}
            changed = [k for k, v in self.config.items() if k in now and now[k] != v and k not in ('updates.txt', 'update-news.txt')]
            if changed:
                raise Failed(f'settings changed: {changed}')
        if sorted(f.name for f in (self.place / 'game').iterdir()) != self.disc:
            raise Failed('the disc folder changed')
        if self.tar:
            files = {f.name for f in self.home.iterdir()} - {'app', 'app-now.txt', 'README.txt', 'CREDITS.txt', 'THIRD-PARTY.txt', 'licenses', 'duke-ttk', 'game', f'app-{self.version()}'}
            if files:
                raise Failed(f'left behind: {files}')
            return (self.data / 'update/download.tar.gz').exists()
        left = sorted(f.name for f in self.place.iterdir() if f.name not in ('Duke Nukem.AppImage', 'game'))
        kept = [n for n in left if n != '.Duke Nukem.AppImage.update']
        if kept:
            raise Failed(f'left behind: {kept}')
        return bool(left)


def good(a):
    t = Trial(a, 'good')
    t.serve()
    g = t.start().menu()
    try:
        g.picture(a.work / 'good-1-offer.png')
        g.install(t, 0)
        press_through(g, t)
        t.wait_for('update: done')
        if t.same(True):
            raise Failed('the download is still there')
        if table(t.data / 'saves-before-update') != t.saves:
            raise Failed('the copy of the saves is not one')
        g.menu_again()
        g.picture(a.work / 'good-2-new.png')
        g.leave()
    finally:
        g.kill()
    size = len(t.text())
    g = t.start()
    try:
        g.title()
        if ' setup: ' in t.text()[size:]:
            raise Failed('the next start set something up')
        g.boot(200)
        g.console('quickload')
        end = time.monotonic() + 120
        while not (g.state()['level'] == first_start.LEVEL and g.in_play()):
            if time.monotonic() > end:
                raise Failed('the old save does not load')
            time.sleep(3)
            g.enter()
        g.leave()
    finally:
        g.kill()
    t.same(True)


def press_through(g, t):
    """The new version's films, once its game is there."""
    end = time.monotonic() + 400
    while 'is at its title' not in t.text():
        if time.monotonic() > end or g.p.poll() is not None:
            raise Failed('the new version did not get to its title')
        if g.screen() not in (None, TITLE):
            g.tap('enter')
        time.sleep(0.2)
    return True


Game.menu_again = lambda self: (time.sleep(9), self.tap('enter', 2))


def first_line(a):
    """A new player's first start: the page that asks, and no look for a version yet."""
    t = Trial(a, 'first-line')
    t.serve()
    (t.data / 'config/updates.txt').unlink()
    g = t.start().menu()
    try:
        time.sleep(1)
        g.picture(a.work / 'first-line.png')
        if Site.asked:
            raise Failed('it asked before the player could say no')
        g.tap('enter', 2)       # KEEP IT ON
        if 'answered yes' not in (t.data / 'config/updates.txt').read_text():
            raise Failed('the answer was not kept')
        g.leave()
    finally:
        g.kill()
    t.same(False)


def refused(mode, words):
    """The page says why, the old version goes on."""
    def case(a):
        t = Trial(a, mode)
        t.serve(mode)
        if mode == 'readonly':
            t.lock_place()
        g = t.start().menu()
        try:
            g.install(t, 1)
            t.wait_session(words)
            still_apart(g)
            time.sleep(1)
            g.picture(a.work / f'{mode}.png')
            g.tap('down')
            g.tap('enter', 1)
            if not t.opened():
                raise Failed('OPEN DOWNLOAD PAGE did not')
            if g.screen() != TITLE:
                raise Failed('the game is not at its title')
            g.leave()
        finally:
            t.unlock_place()
            g.kill()
        if t.same(False):
            raise Failed('the bad download was kept')
    return case


def cancel(a):
    t = Trial(a, 'cancel')
    t.serve('slow')
    g = t.start().menu()
    try:
        g.install(t, 2.5)
        g.picture(a.work / 'cancel-1-loading.png')
        g.tap('esc', 1.5)
        g.picture(a.work / 'cancel-2-after.png')
        g.leave()
    finally:
        g.kill()
    if t.same(False):
        raise Failed('the half download was kept')


def signature(a):
    t = Trial(a, 'signature')
    t.serve(key=t.wrong_key())
    g = t.start().menu()
    try:
        t.wait_session('the signature is not ours')
        g.picture(a.work / 'signature.png')
        g.leave()
    finally:
        g.kill()
    t.same(False)
    if '/new' in Site.asked:
        raise Failed('it was downloaded')


def fails(how):
    def case(a):
        version = getattr(a, how)
        if not version:
            print(f'       no --{how} given')
            return
        t = Trial(a, how, Path(version[0]), Path(version[1]))
        t.serve()
        g = t.start().menu()
        try:
            g.install(t, 0)
            t.wait_for(f'update: the new version did not work', 200)
            t.wait_for('page: The new version does not work here')
            if t.same(False, settings=False):
                raise Failed('the bad version was kept')
            time.sleep(2)
        finally:
            g.kill()        # nobody presses PLAY offscreen
        g = t.start().title()
        g.leave()
        t.same(False)
    return case


def killed(a):
    def end(g):
        g.kill_all()

    def next_start(t, new, quiet=True):
        size = len(t.text())
        g = t.start().title()
        time.sleep(2)
        said = t.text()[size:]
        g.leave()
        t.same(new)
        if quiet and re.search(r' setup: (compile|generate)', said):
            raise Failed('the next start built the game again')

    t = Trial(a, 'killed-download')
    t.serve('slow')
    g = t.start().menu()
    g.install(t, 3)
    end(g)
    next_start(t, False)
    print('       in the download: good')

    t = Trial(a, 'killed-trial')
    t.serve()
    g = t.start().menu()
    g.install(t, 0)
    t.wait_for('update: 0', 120)
    limit = time.monotonic() + 120
    while not (t.data / 'update/state.json').is_file() and time.monotonic() < limit:
        time.sleep(0.05)
    for _ in range(300):        # the new version's game is there, in its films
        if g.screen() not in (None, TITLE):
            break
        time.sleep(0.1)
    end(g)
    if (t.whole() if t.tar else digest(t.official)) != t.old:
        raise Failed('it had the place before its title')
    next_start(t, False)
    print('       on trial: good')

    t = Trial(a, 'killed-proof')
    t.serve()
    g = t.start().menu()
    g.install(t, 0)
    while not (t.data / 'update/proof').is_file():
        if g.screen() not in (None, TITLE):
            g.tap('enter', 0.05)
        if g.p.poll() is not None:
            raise Failed('no title')
    end(g)
    next_start(t, True)
    print('       at the title: good')


def second(a):
    """Another start while the new version is on trial: a page, nothing else."""
    t = Trial(a, 'second')
    t.serve()
    g = t.start().menu()
    other = None
    try:
        g.install(t, 0)
        while not (t.data / 'update/state.json').is_file():
            time.sleep(0.05)
        time.sleep(2.5)
        folder = t.top / 'other'
        folder.mkdir()
        port = argparse.Namespace(**{**vars(a), 'port': a.port + 1})
        other = Game(port, folder, [str(t.official)], data=t.data)
        t.wait_for('page: The game is already running', 30)
        other.kill_own()
        press_through(g, t)
        t.wait_for('update: done')
        g.leave()
    finally:
        g.kill()
        if other:
            other.kill()
    t.same(True)


def long(a):
    """The new version builds its game code again: stopped in it, the old one needs no setup; then to its end."""
    if not a.long:
        print('       no --long given')
        return
    t = Trial(a, 'long', Path(a.long[0]), Path(a.long[1]))
    t.serve()
    g = t.start().menu()
    g.picture(a.work / 'long-offer.png')
    g.install(t, 0)
    size = len(t.text())
    end = time.monotonic() + 200
    while not re.search(r'full_\d+\.c: ', t.text()[size:]):
        if time.monotonic() > end:
            raise Failed('the new version does not build its code')
        time.sleep(0.2)
    g.kill_all()
    size = len(t.text())
    g = t.start().menu()
    try:
        if re.search(r'full_\d+\.c: ', t.text()[size:]):
            raise Failed('the old version built its code again')
        t.same(False)
        print('       stopped in the setup: good')
        g.install(t, 0)
        while 'is at its title' not in t.text()[size:]:     # minutes; press_through allows less
            if g.p.poll() is not None:
                raise Failed('the new version ended')
            if g.screen() not in (None, TITLE):
                g.tap('enter')
            time.sleep(0.2)
        t.wait_for('update: done')
        g.leave()
    finally:
        g.kill()
    t.same(True)


CASES = {'good': good, 'first-line': first_line, 'cancel': cancel, 'lost': refused('lost', 'THE CONNECTION WAS LOST'), 'truncated': refused('truncated', 'THE CONNECTION WAS LOST'),
         'damaged': refused('damaged', 'WAS DAMAGED'), 'gone': refused('gone', 'IS NOT THERE'), 'readonly': refused('readonly', 'CANNOT BE CHANGED'),
         'signature': signature, 'crash': fails('crash'), 'broken': fails('broken'), 'killed': killed, 'second': second, 'long': long}


def set_up(a):
    """The old version's first start, a save, quit: the base of every case."""
    t = Trial(a, 'first')
    Site.news = b''
    g = t.start()
    try:
        g.input.parent.mkdir(exist_ok=True)
        end = time.monotonic() + 1200
        while g.screen() is None:
            if g.p.poll() is not None or time.monotonic() > end or 'page: ' in t.text():
                raise Failed('the setup did not work')
            time.sleep(0.5)
        g.boot(300)
        g.go_level(first_start.LEVEL, 200)
        g.settle(60)
        g.console('quicksave')
        for _ in range(8):
            time.sleep(3)
            if list((t.data / 'saves').glob('*/*slot*')):
                break
            g.enter()
        else:
            raise Failed('there is no save file')
        time.sleep(1)
        g.leave()
    finally:
        g.kill()
    (t.data / 'config/updates.txt').write_text('look on\nanswered yes\nlooked 0\nlater 0\n', newline='\n')
    (t.data / 'config/update-news.txt').unlink(missing_ok=True)
    for n in (1, 2):
        fill_card(t.data / f'saves/card{n}.mcd', n)
    shutil.move(t.data, a.work / 'base')


def main(cases=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ('old', 'new', 'new-release', 'key', 'disc', 'work'):
        p.add_argument(f'--{name}', type=Path, required=True)
    for name in ('crash', 'broken', 'long'):
        p.add_argument(f'--{name}', nargs=2, metavar=('FILE', 'RELEASE'), help='a new version that does not work, or that needs a new setup')
    p.add_argument('--port', type=int, default=9977)
    p.add_argument('case', nargs='*')
    a = p.parse_args()
    for name in ('old', 'new', 'new_release', 'key', 'disc', 'work'):
        setattr(a, name, getattr(a, name).resolve())
    a.work.mkdir(parents=True, exist_ok=True)
    server = http.server.ThreadingHTTPServer(('127.0.0.1', PORT), Site)
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    bad = 0
    try:
        if not (a.work / 'base').is_dir():
            print('first  the old version is set up', flush=True)
            set_up(a)
        for name in a.case or cases or CASES:
            began = time.monotonic()
            try:
                CASES[name](a)
                print(f'GOOD   {name} ({time.monotonic() - began:.0f} s)', flush=True)
                shutil.rmtree(a.work / name, ignore_errors=True)
            except (Failed, first_start.Failed, SystemExit, OSError, RuntimeError, ValueError) as e:
                bad += 1
                print(f'FAILED {name}: {e}   (kept: {a.work / name})', flush=True)
    finally:
        server.shutdown()
    print('PASSED' if not bad else f'{bad} FAILED')
    return 1 if bad else 0


if __name__ == '__main__':
    raise SystemExit(main())
