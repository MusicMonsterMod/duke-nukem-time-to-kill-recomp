#!/usr/bin/env python3
"""D24V: update_test.py for the Windows .zip, run on a Windows computer kept for tests.

On the build computer, once a new version (openssl is only there):
    update_test_windows.py sign --new ZIP --release FOLDER --key KEY --wrong KEY --out FOLDER
On Windows, as a normal user, with the packed or embeddable Python and this tree's recomp/tools:
    python update_test_windows.py --old ZIP --new ZIP --new-release FOLDER --signed FOLDER --disc FOLDER --work C:\\t [CASE...]

The games are real windows, one at a time; the test types into them by file, so nobody
needs to touch the machine. More than update_test.py's cases:

    front       the update page, the new version and its next start each have the keyboard
    full        no room for the download; and a drive that fills before the unpacking
    held        the new version is held back as an antivirus program does it: refused with
                error 5, then frozen, each for over a minute; nothing is given up
    canceled    CANCEL while it is held; it starts late after all and ends without a word
"""
import argparse
import ctypes
from ctypes import wintypes
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import threading
import time
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_test as ut  # noqa: E402
Failed = ut.Failed
QUIET = dict(capture_output=True, stdin=subprocess.DEVNULL, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))     # a console would take the keyboard
PAGE = 'https://127.0.0.1/duke'         # no computer but this one is asked


def windows():
    """(process, program, title, in front) of every window a player can see."""
    user, kernel = ctypes.windll.user32, ctypes.windll.kernel32
    front, out = user.GetForegroundWindow(), []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def look(window, _):
        if user.IsWindowVisible(window):
            pid, text, path, size = wintypes.DWORD(), ctypes.create_unicode_buffer(300), ctypes.create_unicode_buffer(600), wintypes.DWORD(600)
            user.GetWindowThreadProcessId(window, ctypes.byref(pid))
            user.GetWindowTextW(window, text, 300)
            handle = kernel.OpenProcess(0x1000, False, pid.value)       # only its name
            if handle:
                kernel.QueryFullProcessImageNameW(wintypes.HANDLE(handle), 0, path, ctypes.byref(size))
                kernel.CloseHandle(wintypes.HANDLE(handle))
            out.append((pid.value, path.value, text.value, window == front))
        return True
    user.EnumWindows(look, 0)
    return out


def process_of(program):
    """The first process that runs this file, or 0. Quick: a new one is found within milliseconds."""
    kernel, ids, got = ctypes.windll.kernel32, (wintypes.DWORD * 4096)(), wintypes.DWORD()
    kernel.K32EnumProcesses(ids, ctypes.sizeof(ids), ctypes.byref(got))
    for pid in ids[:got.value // 4]:
        handle = kernel.OpenProcess(0x1000, False, pid)
        if handle:
            path, size = ctypes.create_unicode_buffer(600), wintypes.DWORD(600)
            kernel.QueryFullProcessImageNameW(wintypes.HANDLE(handle), 0, path, ctypes.byref(size))
            kernel.CloseHandle(wintypes.HANDLE(handle))
            if path.value.lower() == str(program).lower():
                return pid
    return 0


def powershell(line):
    return subprocess.run(['powershell', '-NoProfile', '-Command', line], text=True, **QUIET).stdout.strip()


class Game(ut.Game):
    def __init__(self, a, folder, start, *more, data=None):
        self.port, self.prefix, self.name, self.folder = a.port, None, None, a.work
        self.data, self.input = data or folder / 'data', folder / 'input'
        self.input.write_text('')
        with socket.socket() as s:
            s.settimeout(1)
            if s.connect_ex(('127.0.0.1', a.port)) == 0:
                raise Failed(f'port {a.port} is in use')
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith(('DNTTK_', 'PSX_'))}
        env.update(SDL_AUDIODRIVER='dummy', DNTTK_TEST_UNCAPTURED='1', DNTTK_TEST_EDGES='1', DNTTK_DATA_DIR=str(self.data), DNTTK_TEST_INPUT=str(self.input))
        self.p = subprocess.Popen([*start, '--debug-port', str(a.port), *more], env=env, stdin=subprocess.DEVNULL)

    def kill_all(self):
        powershell(f"Get-Process | ? {{ $_.Path -like '{self.folder}\\*' }} | Stop-Process -Force; Get-Process msedge -EA SilentlyContinue | Stop-Process -Force")
        try:
            self.p.wait(20)
        except subprocess.TimeoutExpired:
            raise Failed('it cannot be killed') from None
        time.sleep(2)

    def kill(self):
        self.kill_all()

    def kill_own(self):
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(self.p.pid)], **QUIET)

    def front(self, who, limit=30):
        """The window in front is one of WHO: 'page' (the program folder's) or 'game' (the data folder's)."""
        end, last = time.monotonic() + limit, ''
        while time.monotonic() < end:
            for _, path, title, front in windows():
                if front:
                    last = f'{path} "{title}"'
                    if Path(path).name.startswith('Duke') and (self.data in Path(path).parents) == (who == 'game'):
                        return path
            time.sleep(0.1)
        raise Failed(f'no {who} in front, but {last or "nothing"}')


class Trial(ut.Trial):
    archive = 'download.zip'

    def __init__(self, a, name, new=None, release=None):
        self.a, self.name, self.tar = a, name, True
        self.top = a.work / name
        if self.top.exists():
            self.place = self.top / 'My Games'
            self.unlock_place()
            shutil.rmtree(self.top)
        self.place = self.home = self.top / 'My Games'
        self.home.mkdir(parents=True)
        with zipfile.ZipFile(a.old) as z:
            for i in z.infolist():
                i.filename = i.filename.partition('/')[2]
                if i.filename and not i.is_dir():
                    z.extract(i, self.home)
        self.official = self.home / 'duke-ttk.exe'
        for f in (self.home / 'game').iterdir():
            f.unlink()
        for f in a.disc.iterdir():
            os.link(f, self.home / 'game' / f.name)
        self.new, self.release = new or a.new, release or a.new_release
        if (a.work / 'base').is_dir():
            shutil.copytree(a.work / 'base', self.top / 'data')
        self.data = self.top / 'data'
        self.saves, self.config = ut.table(self.data / 'saves'), ut.table(self.data / 'config')
        self.old, self.disc = self.whole(), sorted(f.name for f in (self.place / 'game').iterdir())

    def lock_place(self):
        subprocess.run(['icacls', self.place, '/deny', f'{os.environ["USERNAME"]}:(WD,AD)'], check=True, **QUIET)

    def unlock_place(self):
        subprocess.run(['icacls', self.place, '/remove:d', os.environ['USERNAME']], **QUIET)

    def opened(self):
        return self.says('the download page was opened')

    def wrong_key(self):
        return 'wrong'

    def serve(self, mode='', key=None):
        ut.Site.news = (self.a.signed / f'{key or "good"}-{self.version()}.txt').read_bytes()
        ut.Site.package, ut.Site.mode, ut.Site.asked = self.new, mode, []

    def start(self, *more):
        return Game(self.a, self.top, [str(self.official)], *more)

    def same(self, new, settings=True):
        archive = self.data / 'update/download.zip'
        kept = archive.exists()
        extra = {f.name for f in self.home.iterdir()} - {'app', 'app-now.txt', 'README.txt', 'CREDITS.txt', 'THIRD-PARTY.txt', 'licenses', 'duke-ttk.exe', 'game', f'app-{self.version()}'}
        if extra:
            raise Failed(f'left behind: {extra}')
        if (self.whole() == self.old) == new or new and self.whole() != self.new_version():
            raise Failed(f'the program is not the {"new" if new else "old"} version')
        if ut.table(self.data / 'saves') != self.saves:
            raise Failed('saves or cards changed')
        if sorted(f.name for f in (self.place / 'game').iterdir()) != self.disc:
            raise Failed('the disc folder changed')
        if settings and not new:
            now = ut.table(self.data / 'config')
            changed = [k for k, v in self.config.items() if now.get(k, v) != v and k not in ('updates.txt', 'update-news.txt')]
            if changed:
                raise Failed(f'settings changed: {changed}')
        return kept


def marks(folder):
    """How many files Windows marked as from the internet, of how many."""
    files = [f for f in folder.rglob('*') if f.is_file()]
    n = 0
    for f in files:
        try:
            n += bool(Path(f'{f}:Zone.Identifier').read_bytes())
        except OSError:
            pass
    return n, len(files)


def front(a):
    t = Trial(a, 'front')
    t.serve()
    g = t.start().menu()
    try:
        g.front('game')
        g.install(t)
        print('       page: ', g.front('page', 60))
        ut.press_through(g, t)
        print('       new:  ', g.front('game', 30))
        t.wait_for('update: done')
        if len([w for w in windows() if Path(w[1]).name.startswith('Duke')]) != 1:
            raise Failed('the page is still there')
        print('       marks:', *marks(t.home / f'app-{t.version()}'))
        g.leave()
    finally:
        g.kill()
    g = t.start().title()
    try:
        g.front('game')
        g.leave()
    finally:
        g.kill()
    t.same(True)


def fill(folder, leave):
    """A file that takes the drive's room but LEAVE bytes."""
    import msvcrt
    path = folder / 'filler'
    with path.open('wb') as f:      # reserved, never written: f.truncate would write it all
        handle = wintypes.HANDLE(msvcrt.get_osfhandle(f.fileno()))
        size = ctypes.c_longlong(max(0, shutil.disk_usage(folder).free - leave))
        kernel = ctypes.windll.kernel32
        if not kernel.SetFilePointerEx(handle, size, None, 0) or not kernel.SetEndOfFile(handle):
            raise Failed('the drive cannot be filled')
    return path


def full(a):
    t = Trial(a, 'full')
    t.serve()
    g = t.start().menu()
    filler = None
    try:
        filler = fill(t.top, 90 << 20)
        g.install(t)
        t.wait_session('NOT ENOUGH ROOM')
        g.picture(a.work / 'full-1.png')
        filler.unlink()
        filler = None
        g.tap('enter', 0)        # TRY AGAIN
        end = time.monotonic() + 120
        while not (t.data / 'update/download.zip.install').is_file():
            if time.monotonic() > end:
                raise Failed('no download')
            time.sleep(0.002)
        filler = fill(t.top, 60 << 20)
        t.wait_for('page: The game was not updated', 120)
        if 'room' not in t.text().rpartition('page: The game was not updated')[2]:
            raise Failed('the page does not say why')
        time.sleep(1)
        filler.unlink()
        filler = None
        g.kill()
        t.same(False)
        g = t.start().title()
        g.leave()
    finally:
        if filler:
            filler.unlink()
        g.kill()
    t.same(False)


class Hold(threading.Thread):
    """What an antivirus program does to a new program: the first starts are refused with
    error 5 (here: nobody may run the file), then it starts, but frozen."""
    def __init__(self, program, refuse, freeze, skip=0):
        super().__init__(daemon=True)
        self.skip = skip            # so many processes of this file come first
        self.program, self.refuse, self.freeze, self.stop, self.done = program, refuse, freeze, False, []
        self.start()

    def run(self):
        app = self.program.parents[1]
        early = app.with_name(app.name + '.part') / self.program.relative_to(app)      # while it is unpacked
        while not early.exists() and not self.program.exists():
            if self.stop:
                return
            time.sleep(0.001)
        user = os.environ['USERNAME']
        if self.refuse:
            subprocess.run(['icacls', early if early.exists() else self.program, '/deny', f'{user}:(X)'], **QUIET)
            self.done.append(f'{self.program.name} refused')
            time.sleep(self.refuse)
            subprocess.run(['icacls', self.program, '/remove:d', user], **QUIET)
        if not self.freeze:
            return
        last = 0
        while not self.stop:
            pid = process_of(self.program)
            if pid and self.skip and pid != last:
                self.skip -= 1
                last = pid
            elif pid and pid != last:
                handle = wintypes.HANDLE(ctypes.windll.kernel32.OpenProcess(0x0800, False, pid))
                ctypes.windll.ntdll.NtSuspendProcess(handle)
                self.done.append(f'{self.program.name} frozen')
                end = time.monotonic() + self.freeze
                while time.monotonic() < end and not self.stop:
                    time.sleep(0.2)
                ctypes.windll.ntdll.NtResumeProcess(handle)
                self.done.append(f'{self.program.name} let go')
                return


def held(a, name='held'):
    t = Trial(a, name)
    t.serve()
    g = t.start().menu()
    holds = []
    try:
        if name == 'held':
            program = t.home / f'app-{t.version()}/python/pythonw.exe'
        else:               # the game itself: made on this computer, so no antivirus program knows it
            program = next((t.data / 'home').glob('Duke*.exe'))
        g.install(t)
        holds = [Hold(program, 80, 70, name != 'held')]       # the graphics measurement is the same file
        time.sleep(100)
        g.front('page')
        end = time.monotonic() + 600
        while 'is at its title' not in t.text():
            if time.monotonic() > end or g.p.poll() is not None:
                raise Failed('given up')
            if g.screen() not in (None, ut.TITLE):
                g.tap('enter')
            time.sleep(0.2)
        print('      ', *holds[0].done, sep='\n         ')
        if len(holds[0].done) < 3:
            raise Failed('it was not held')
        g.front('game')
        t.wait_for('update: done')
        g.leave()
    finally:
        for h in holds:
            h.stop = True
        g.kill()
    t.same(True)


def canceled(a):
    t = Trial(a, 'canceled')
    t.serve()
    new = t.home / f'app-{t.version()}'
    g = t.start().menu()
    hold = Hold(new / 'python/pythonw.exe', 0, 60)
    try:
        g.install(t)
        end = time.monotonic() + 120
        while not hold.done:
            if time.monotonic() > end:
                raise Failed('it was not held')
            time.sleep(0.2)
        g.front('page')
        ctypes.windll.user32.keybd_event(0x1B, 0, 0, 0)      # a real Esc, into the page
        ctypes.windll.user32.keybd_event(0x1B, 0, 2, 0)
        if g.ended(60):
            raise Failed('the start file did not end well')
        hold.stop = True
        # One that starts after all, as the held one would: no window, no change, no word.
        env = {k: v for k, v in os.environ.items() if not k.startswith('DNTTK')}
        env.update(DNTTK_UPDATE_TRIAL='1', DNTTK_DATA_DIR=str(t.data))
        late = subprocess.run([a.new_release / 'app/python/python.exe', '-X', 'utf8', '-E', '-s', '-B', a.new_release / 'app/tools/local/player.py'], env=env, timeout=60, **QUIET)
        if late.returncode != 1:
            raise Failed(f'the late one ended with {late.returncode}')
        t.same(False)
        g = t.start().title()
        g.leave()
    finally:
        hold.stop = True
        g.kill()
    t.same(False)


def sign():
    p = argparse.ArgumentParser()
    p.add_argument('step')
    for name in ('new', 'release', 'key', 'wrong', 'out'):
        p.add_argument(f'--{name}', type=Path, required=True)
    a = p.parse_args()
    a.out.mkdir(exist_ok=True)
    version = (a.release / 'app/VERSION').read_text().strip()
    line = ut.update_file.download('windows', a.new, f'{ut.URL}/new', a.release, test=True)
    for name, key in (('good', a.key), ('wrong', a.wrong)):
        (a.out / f'{name}-{version}.txt').write_bytes(ut.update_file.sign(ut.update_file.body(version, '2027-01-09', PAGE, ['A TEST'], [line]), [key]))
    return 0


if __name__ == '__main__':
    if sys.argv[1:2] == ['sign']:
        raise SystemExit(sign())
    ut.Game, ut.Trial, ut.still_apart = Game, Trial, lambda g: None
    # --signed is ours; --key means nothing here.
    at = sys.argv.index('--signed')
    signed = Path(sys.argv[at + 1])
    del sys.argv[at:at + 2]
    sys.argv += ['--key', str(signed)]
    argparse.Namespace.signed = signed
    ut.CASES.update(front=front, full=full, held=held, canceled=canceled, **{'held-game': lambda a: held(a, 'held-game')})
    time.sleep(10)      # this program's own console comes to the front late, over the first game
    raise SystemExit(ut.main())
