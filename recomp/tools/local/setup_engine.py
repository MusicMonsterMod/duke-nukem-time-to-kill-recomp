#!/usr/bin/env python3
"""D24J: the first start. Makes everything the release may not contain from the
player's own disc: the game itself (our program with the game code linked in:
game_code.py), the disc packs and the two native
shards, in the player's data folder.

player.py calls `ensure` before every launch; when the finished marker matches
this program and the disc it returns at once.

What is made is a set of parts: the game code, the game, each disc pack, the shards. Each has
a key (what it is made from: part_keys) and a list of its files with size, hash
and time. A part is only believed when its key and its files agree; everything
else counts as not there and is made again. That holds for the finished parts in
the home folder, checked at every start, and for the pieces of an interrupted
setup, so there is no state in which a player is stuck.

A setup builds in `setup/`, which the game never reads. When all of it is there
and on the disk, `setup/ready.json` is written: that one rename is the switch.
From then on the files only have to be moved home (`switch_over`), and a start
that finds ready.json finishes the move first.

The player's disc file is only read.

The window is the program itself (--setup-ui, src/ttk/setup_ui.cpp); without a
display the same messages go to the terminal.
"""
import errno
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import threading
import time
import traceback

import build_math_overlay
import build_movie_overlay
import disc_lab
import game_code
import held_files

FORMAT = 3
# With the training counts in the program folder the compiler works on the busy
# functions and makes the others small; without them -O1 was the best choice.
OPTIMIZE, OPTIMIZE_PLAIN = '2', '1'
COUNTS = 'counts'
SPACE = 360 * 1000**2    # generated code, objects, the game code and the game side by side (measured peak: PEAK MB)
SPACE_PACKS = 80 * 1000**2
CHD_SPACE = 450 * 1000**2
CODE = 'game-code.o'      # kept: a new version of the program with the same game code only links again
PROGRAM = 'program'       # the folder in app/ with our half of the game
CONFIG = 'game.toml'
EXE = '.exe' if os.name == 'nt' else ''
GAME = 'Duke_Nukem__Time_to_Kill_Recompiled' + EXE
IMAGE_TYPES = ('.cue', '.ccd', '.chd', '.bin', '.img', '.iso')   # in this order of trust
PACKED_TYPES = ('.zip', '.7z', '.rar', '.gz', '.xz', '.tar', '.ecm', '.pbp', '.nrg', '.mdf', '.mds')
# Builder, what it needs besides the output, the files it leaves.
PACKS = (
    ('build_ttk_fonts.py', ('--image', '--exe'), ('ttk-fonts.pack', 'ttk-fonts.json', 'ttk-ui.pack')),
    ('build_ttk_inv_icons.py', ('--image', '--exe', '--png-dir'), ('ttk-inv-icons.pack',)),
    ('build_ttk_sky.py', ('--image',), ('ttk-sky.pack',)),
    ('build_ttk_walls.py', ('--image',), ('ttk-walls.pack',)),
    ('build_ttk_costume.py', ('--image',), ('ttk-costume.pack',)),
    ('build_ttk_sound.py', ('--image',), ('ttk-sound.pack',)),
    ('build_ttk_look.py', ('--image',), ('ttk-look.pack',)),
    ('build_ttk_hhg.py', ('--image',), ('ttk-hhg.pack',)),
    ('build_ttk_palettes.py', ('--image',), ('ttk-palettes.pack',)),
    ('build_ttk_court.py', ('--image',), ('ttk-court.pack',)),
    ('ttk_crouch_walk.py', ('--image', '--exe', '--host-pack'), ('ttk-anim.pack',)),
)
# The share of the whole each part takes (measured, 4 threads).
SHARES = {'disc': 0.01, 'packs': 0.02, 'generate': 0.01, 'compile': 0.92, 'link': 0.01, 'shards': 0.02, 'install': 0.01}


class Stop(Exception):
    """The setup ends without a game; `code` is the launcher's exit code."""
    def __init__(self, code=0):
        super().__init__(code)
        self.code = code


class Problem(Exception):
    """Something the player has to know: a page with buttons."""
    def __init__(self, title, body, buttons=('retry=TRY AGAIN', 'quit=QUIT')):
        super().__init__(title)
        self.title, self.body, self.buttons = title, body, buttons


# A choice with its price, not a step of the setup. Windows asks Microsoft about each file, and the
# answer can change (note 724). The page has room for eight lines; README-windows.txt says more.
SMART_APP_CONTROL = ('Microsoft does not know a part of the game, and Windows has no way to allow a single program. The answer can change: '
                     'try again, or start the game later.\n\n'
                     'If it stays like this, the game runs only while Smart App Control is off. That lowers the protection of the whole computer. '
                     'It is your choice: README.txt has the details.')


def not_opened(folder):
    """Windows says 'already exists' about a folder that it does not open: another program holds it or shows it
    differently, as an antivirus program that tests the game. The page has room for eight lines."""
    return Problem('This folder cannot be opened', f'{folder}\n\nWindows says that it exists, but does not open it. '
                   'Is an antivirus program testing the game? Wait until it is done, then try again.')


def blocked(kind, place):
    """The page for a program that Windows refuses to run. `kind`: game_code.refused_by."""
    if kind == 'virus':
        return Problem('An antivirus program stopped the game',
                       'It is made on your computer, so antivirus programs do not know it. Look in the history of yours for what it found. '
                       f'If you decide to trust the game, allow this folder there and try again:\n{place.data}')
    if kind == 'policy' and game_code.smart_app_control() == 1:
        return Problem('Smart App Control stopped the game', SMART_APP_CONTROL)
    return Problem('A rule of this computer stopped the game',
                   'Windows says that a rule set for this computer does not let the game run. Computers of a company or a school often have such '
                   f'rules: ask the person who looks after it.\n\nThe details are in\n{place.log_file}')


def is_full(error_text):
    return any(t in error_text for t in ('No space left on device', 'Disk quota exceeded', 'not enough space on the disk'))


def is_full_error(e):
    return e.errno in (errno.ENOSPC, getattr(errno, 'EDQUOT', errno.ENOSPC)) or getattr(e, 'winerror', None) in (39, 112)


HANDS_OVER = os.name == 'nt'     # the setup window stays until the game's is there


class Window:
    """The program's setup window, or the terminal when there is no display.
    Opens when there is something to show."""
    def __init__(self, exe, env, log):
        self.exe, self.env, self.log, self.canceled, self.answers = exe, env, log, False, []
        self.news = threading.Condition()
        self.last = self.child = None
        self.opened = self.tried = False
        self.trouble = ''
        self.refused = None
        self.handed = False

    PATIENCE, told = 60, None        # seconds until it has to be there; called with its process

    def open(self):
        if self.tried:
            return
        self.tried = True
        # Again without the graphics card: this window needs none, and a driver
        # that fails here must not hide the setup.
        for extra in ({}, {'SDL_RENDER_DRIVER': 'software'}):
            self.ready, self.opened, self.canceled, self.answers, self.trouble = threading.Event(), False, False, [], ''
            try:
                child = self.child = game_code.start_patiently(
                    lambda: subprocess.Popen([str(self.exe), '--setup-ui'], env={**self.env, **extra}, stdin=subprocess.PIPE,
                                             stdout=subprocess.PIPE, stderr=subprocess.PIPE, **game_code.QUIET), 'the setup window', self.log)
            except OSError as e:
                self.log(f'setup window: {e}')
                self.trouble, self.child = str(e), None
                self.refused = e if game_code.refused_by(e) else None
                break
            errors = threading.Thread(target=self._errors, args=(child.stderr,), daemon=True)
            errors.start()
            threading.Thread(target=self._listen, args=(child.stdout,), daemon=True).start()
            self.ready.wait(self.PATIENCE)
            if self.opened:
                if self.told:
                    self.told(child.pid)
                return
            child.kill()
            self.log(f'setup window: did not open (exit {child.wait()})')
            errors.join(2)
            self.child, self.canceled, self.answers = None, False, []
        self.log('setup window: none; messages go to the terminal')
        if self.trouble:
            print(self.trouble, file=sys.stderr, flush=True)

    def _errors(self, stream):
        for raw in stream:
            text = raw.decode('utf-8', 'replace').rstrip()
            self.log('window: ' + text)
            if 'error while loading shared libraries' in text:
                self.trouble = f'The program cannot start here: {text.split(": ", 2)[-1]}'

    def _listen(self, stream):
        for raw in stream:
            line = raw.decode('utf-8', 'surrogateescape').rstrip('\r\n')
            with self.news:
                if line == 'ready':
                    self.opened = True
                    self.ready.set()
                elif line == 'cancel':
                    self.canceled = True
                else:
                    self.answers.append(line.split('\t', 1))
                self.news.notify_all()
        with self.news:      # the window is gone: as if it had been closed
            if self.opened:
                self.canceled = True
                self.answers.append(['button', 'quit'])
                self.news.notify_all()
        self.ready.set()

    def send(self, *fields):
        line = '\t'.join(str(f).replace('\\', '\\\\').replace('\n', '\\n').replace('\t', ' ') for f in fields)
        if self.child:
            try:
                self.child.stdin.write(line.encode('utf-8', 'surrogateescape') + b'\n')
                self.child.stdin.flush()
            except OSError:
                pass

    def step(self, text):
        self.open()
        if self.refused:        # Windows: nobody would see the setup work, and the game is refused the same way
            raise self.refused
        self.log(text)
        if not self.child:
            print(text, flush=True)
        self.send('step', text)

    def progress(self, value):
        shown = round(value, 3)
        if shown != self.last:
            if not self.child and int(shown * 10) != int((self.last or 0) * 10):
                print(f'{int(shown * 100)}%', flush=True)
            self.last = shown
            self.send('progress', shown)

    def ask(self, problem):
        """Show a page; returns ('button', id) or ('file', path)."""
        self.log(f'page: {problem.title} | {problem.body}'.replace('\n', ' / '))
        self.open()
        if not self.child:
            print(f'{problem.title}\n{problem.body}', file=sys.stderr, flush=True)
            return 'button', self.message_box(problem)
        with self.news:
            self.answers.clear()
        self.send('page', problem.title, problem.body, *problem.buttons)
        with self.news:
            while not self.answers:
                self.news.wait()
            answer = self.answers.pop(0)
        self.log(f'answer: {answer}')
        return answer[0], answer[1] if len(answer) > 1 else ''

    def message_box(self, problem):
        """Windows shows a page of a program without a window or a terminal in a box of its own."""
        if os.name != 'nt':
            return 'quit'
        import ctypes
        again = any(b.startswith('retry=') for b in problem.buttons)
        # MB_ICONWARNING | MB_SETFOREGROUND, with OK or RETRY and CANCEL. IDRETRY: 4.
        answer = ctypes.windll.user32.MessageBoxW(None, f'{problem.title}\n\n{problem.body}', 'Duke Nukem: Time to Kill - Recompiled', 0x10030 | (5 if again else 0))
        self.log(f'answer: {answer}')
        if not (again and answer == 4):
            return 'quit'
        self.tried, self.refused = False, None      # the window may open this time
        return 'retry'

    def hand_over(self, process):
        """The game runs: the window closes itself once the game's is there."""
        self.send('game', process)

    def close(self):
        self.send('quit')
        if self.child:
            try:
                self.child.stdin.close()
                self.child.wait(5)
            except (OSError, subprocess.TimeoutExpired):
                self.child.kill()
                self.child.wait()


# ---- The disc ------------------------------------------------------------------

def read_json(path):
    try:
        data = json.loads(Path(path).read_text())
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}


def write_json(path, data):
    """Whole or not at all, also after a power cut."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_name(path.name + '.part')
    with game_code.patient(part.open, 'w') as f:
        f.write(json.dumps(data, indent=1) + '\n')
        f.flush()
        os.fsync(f.fileno())
    game_code.replace(part, path)
    if os.name == 'nt':
        flush_file(path)     # its new name too
    flush_folder(path.parent)


def flush_file(path):
    with game_code.patient(open, path, 'r+b') as f:
        os.fsync(f.fileno())


def flush_folder(path):
    """The names in a folder; Windows has no such call and writes them itself."""
    if os.name != 'nt':
        folder = os.open(path, os.O_RDONLY)
        try:
            os.fsync(folder)
        finally:
            os.close(folder)


def fresh_folder(path):
    """Empty. Windows removes a folder only when nobody has a file of it open."""
    if path.exists():
        held_files.remove_tree(path)
    held_files.make_folder(path)


def fingerprint(path):
    return [Path(path).stat().st_size, game_code.digest(path)]


def imports(app, name):
    """A script of tools/local with every one it imports."""
    folder, todo, seen = Path(app) / 'tools/local', [name], set()
    while todo:
        path = folder / f'{todo.pop()}.py'
        if path in seen or not path.is_file():
            continue
        seen.add(path)
        todo += re.findall(r'^\s*(?:import|from)\s+(\w+)', path.read_text(encoding='utf-8'), re.M)
    return sorted(seen)


def part_keys(app):
    """What each part is made with, as a hash. The packer writes it to parts.json:
    a new program makes exactly the parts again that would come out different."""
    app = Path(app)
    def of(files, *texts):
        h = hashlib.sha256()
        for t in texts:
            h.update(str(t).encode() + b'\0')
        for f in sorted(files):
            h.update(f.relative_to(app).as_posix().encode() + b'\0' + game_code.digest(f).encode() + b'\0')
        return h.hexdigest()[:32]
    # The license texts in toolchain/ make nothing: a changed one must not cost minutes.
    tree = lambda name: [f for f in (app / name).rglob('*') if f.is_file() and 'licenses' not in f.relative_to(app / name).parts]
    keys = {name: of(imports(app, Path(name).stem) + tree('assets'), needs, files) for name, needs, files in PACKS}
    recipe = (game_code.DEFINES, game_code.FLAGS, game_code.THREAD_FLAGS, game_code.HUGE, game_code.HUGE_FLAGS, game_code.PROFILE_FLAGS, OPTIMIZE, OPTIMIZE_PLAIN)
    keys['code'] = of(tree('toolchain') + tree(COUNTS), *recipe)
    keys['game'] = of(tree('toolchain') + tree(PROGRAM))
    keys['shards'] = of(tree('toolchain') + tree('psxrecomp') + imports(app, 'build_movie_overlay') + imports(app, 'build_math_overlay'),
                        (app / CONFIG).read_text(encoding='utf-8'))
    return keys


FILES = 'files.json'      # the packer's list of app/: a program file that is gone or cut off is named


def file_sizes(app):
    app = Path(app)
    return {f.relative_to(app).as_posix(): f.stat().st_size for f in sorted(app.rglob('*'))
            if f.is_file() and f.relative_to(app).as_posix() not in (FILES, 'BUILD')}


def lost_files(app):
    """Files of the download that are not here, or not whole: it was not unpacked
    completely, or an antivirus program took them away."""
    def whole(name, size):
        try:
            return (Path(app) / name).stat().st_size == size
        except OSError:
            return False
    return [name for name, size in read_json(Path(app) / FILES).items() if not whole(name, size)]


def file_stamp(path):
    st = Path(path).stat()
    return [st.st_size, st.st_mtime_ns]


def raw_image(path):
    """The MODE2/2352 file behind a .cue or .ccd, or the file itself. Which disc it
    is, its hash decides; a small file beside it that is wrong does no harm."""
    path = Path(path)
    kind = path.suffix.lower()
    if kind not in ('.cue', '.ccd'):
        return path
    wanted = ('.img',) if kind == '.ccd' else ('.bin', '.img')
    if kind == '.cue':
        try:
            return disc_lab.parse_cue(path)
        except (OSError, ValueError):
            pass
    beside = [p for p in sorted(path.parent.iterdir()) if p.suffix.lower() in wanted and p.is_file()]
    named = [p for p in beside if p.stem.lower() == path.stem.lower()]
    if named or len(beside) == 1:
        return (named or beside)[0]
    if SANDBOX.is_file():
        raise ValueError(f'The {kind} file only describes a disc image, and the game may not open the image beside it. '
                         f'Choose the {" or ".join(wanted)} file itself, or its folder.')
    raise ValueError(f'The {kind} file only describes a disc image, and that image is not beside it. '
                     f'Put the {" or ".join(wanted)} file in the same folder.')


def candidates(folder):
    """Disc images in a folder and its subfolders, the best kind first; an image
    another file already describes is left out."""
    found = []
    for base, folders, files in os.walk(folder):
        folders[:] = sorted(f for f in folders if f.lower() not in disc_lab.SKIP_DUMP_DIRS and not f.startswith('.'))
        found += [Path(base) / f for f in files if Path(f).suffix.lower() in IMAGE_TYPES + PACKED_TYPES]
        if len(found) > 200:
            break
    order = IMAGE_TYPES + PACKED_TYPES
    found.sort(key=lambda p: (order.index(p.suffix.lower()), str(p)))
    described, out = set(), []
    for path in found:
        if path.suffix.lower() in ('.bin', '.img') and path.resolve() in described:
            continue
        if path.suffix.lower() in ('.cue', '.ccd'):
            try:
                described.add(raw_image(path).resolve())
            except (OSError, ValueError):
                pass
        out.append(path)
    return out


def classify(path):
    """('valid' | 'pal' | 'other' | 'changed' | 'packed' | 'unreadable', detail)."""
    if Path(path).suffix.lower() in PACKED_TYPES:
        return 'packed', Path(path).suffix.lower()
    try:
        image = raw_image(path)
        size = image.stat().st_size
        volume = disc_lab.peek_volume(image)
    except OSError as e:
        return 'unreadable', f'It could not be read ({e.strerror}).'
    except ValueError as e:
        return 'unreadable', str(e)
    if volume is None:
        return 'unreadable', ('An .iso file leaves out the movies and the music. Please make a raw image.' if image.suffix.lower() == '.iso'
                              else 'It is not a raw PlayStation disc image.')
    serial = ''.join(c for c in volume if c.isalnum()).upper()
    if serial.startswith(('SLES', 'SCES')):
        return 'pal', volume
    if 'SLUS00583' not in serial:
        return 'other', volume or 'unnamed'
    if size != disc_lab.KNOWN_IMAGE_BYTES or disc_lab.file_sha256(image) not in disc_lab.DISC_SHA256S:
        return 'changed', image.name
    return 'valid', str(image)


WHERE = 'You need your own USA disc of Duke Nukem: Time to Kill (SLUS-00583) as an image: .cue with .bin, .img with .ccd, .bin or .chd.'
CHOOSE = ('pick=CHOOSE FILE', 'retry=TRY AGAIN', 'quit=QUIT')
# In a Flatpak the program sees the chosen file and nothing beside it, so a .cue
# or .ccd is of no use; a chosen folder comes with all its files.
SANDBOX = Path('/.flatpak-info')
SANDBOX_WHERE = ('You need your own USA disc of Duke Nukem: Time to Kill (SLUS-00583) as an image. Choose the .bin, .img or .chd file, '
                 'or the folder it is in.')
SANDBOX_CHOOSE = ('image=CHOOSE FILE', 'folder=CHOOSE FOLDER', 'retry=TRY AGAIN', 'quit=QUIT')


def for_sandbox(problem):
    """The same page with what can be chosen from inside a Flatpak."""
    if problem.buttons is not CHOOSE:
        return problem
    return Problem(problem.title, problem.body.replace(WHERE, SANDBOX_WHERE), SANDBOX_CHOOSE)


def disc_problem(path, status, detail):
    name = Path(path).name
    if status == 'pal':
        return Problem('This is the European disc', f'{name}\n\nThe game needs the USA version, SLUS-00583. The European one ({detail}) does not work.', CHOOSE)
    if status == 'other':
        return Problem('This is another disc', f'{name}\n\nIt says {detail}. The game needs Duke Nukem: Time to Kill, USA, SLUS-00583.', CHOOSE)
    if status == 'changed':
        return Problem('This is not the original disc', f'{name}\n\nIt is the right game, but the file differs from the original disc: '
                       'it is incomplete, damaged or patched. Please make the image again.', CHOOSE)
    if status == 'packed':
        return Problem('This file has to be unpacked', f'{name}\n\nThe game cannot read {detail} files. Unpack or convert it first.\n\n{WHERE}', CHOOSE)
    return Problem('This file cannot be used', f'{name}\n\n{detail}\n\n{WHERE}', CHOOSE)


class Setup:
    def __init__(self, place, window, log):
        self.place, self.window, self.log = place, window, log
        game_code.Children.log = log
        self.app, self.home, self.work = place.app, place.home, place.data / 'setup'
        self.ready = self.work / 'ready'
        counts = self.app / COUNTS   # made by the compiler that is in the folder
        self.counts = counts if counts.is_dir() else None
        self.optimize = OPTIMIZE if self.counts else OPTIMIZE_PLAIN
        self.base = 0.0
        self.resumed = self.waiting = False
        self.note = ''
        self.attempt = f'.{os.getpid()}-{time.time_ns() // 10**6}'
        # -E -s: nothing of the player's own Python reaches the packed one.
        # Windows: not pythonw.exe, which has no console; each program a tool starts
        # would open a window. python.exe has a hidden one (game_code.QUIET) and shares it.
        python = Path(sys.executable).with_name('python.exe') if os.name == 'nt' else sys.executable
        self.python = [str(python), '-X', 'utf8', '-E', '-s', '-B']
        self.env = place.tool_environment()

    # -- progress and cancel

    def part(self, name):
        names = list(SHARES)
        self.base = sum(SHARES[n] for n in names[:names.index(name)])
        self.share = SHARES[name]
        self.advance(0)

    def advance(self, value):
        self.window.progress(self.base + self.share * value)

    def check(self):
        if self.window.canceled:
            raise game_code.Canceled()

    def told(self, what):
        """Another program has a file (game_code.Holds): said in the window, not again and again."""
        if what is None:
            if self.waiting:
                self.log('setup: goes on')
                self.waiting = False
                self.window.send('note', self.note)
            return
        lost = self.incomplete()        # not held but gone: no use to wait
        if lost:
            raise lost
        if not self.waiting:
            self.waiting = True
            self.log(f'setup: waiting for another program that has a file open or blocked ({what})')
            self.window.send('note', 'Waiting for another program, probably your antivirus, to finish checking the files. The setup goes on by itself.')

    def free_files(self):
        """Each file of the compiler and the program is read once before it is needed:
        a program that checks new files does it now, one file after the other."""
        for f in [self.place.recompiler, *(f for name in ('toolchain', PROGRAM) for f in sorted((self.app / name).rglob('*')))]:
            turn = 0
            while Path(f).is_file():
                try:
                    with open(f, 'rb') as data:
                        while data.read(1 << 22):
                            pass
                    break
                except OSError as e:
                    if not game_code.in_use(e):
                        raise
                    if not game_code.Holds.wait(turn, Path(f).name):
                        raise game_code.CompileFailed(Path(f).name, f'Permission denied: {e}')
                    turn += 1
            if turn:
                game_code.Holds.over()

    def run(self, command, cwd=None, env=None, what='', repeat=True):
        """A tool, and again while another program keeps a file from it. `repeat`:
        not where `built` does that, from an empty folder."""
        turn = 0
        while True:
            try:
                text = self.run_once(command, cwd, env, what)
                if turn:
                    game_code.Holds.over()
                return text
            except game_code.CompileFailed as e:
                if not repeat or not game_code.was_held(e.detail, e.code) or not game_code.Holds.wait(turn, e.name):
                    raise
                turn += 1

    def run_once(self, command, cwd=None, env=None, what=''):
        """Stopped at once when the player cancels."""
        with game_code.patient(open, self.work / 'tool.log', 'w+b') as out:
            child = game_code.Children.start(list(map(str, command)), cwd=cwd, env=env or self.env, stdin=subprocess.DEVNULL,
                                             stdout=out, stderr=out)
            try:
                while True:
                    try:
                        code = child.wait(0.1)
                        game_code.Children.ended(child)
                        break
                    except subprocess.TimeoutExpired:
                        self.check()
            except BaseException:
                game_code.Children.kill(child)
                raise
            out.seek(0)
            text = out.read().decode('utf-8', 'replace')
        if code:
            raise game_code.CompileFailed(what or Path(str(command[0])).name, text, code)
        return text

    def built(self, what, build):
        """A build step; when its programs fail, once more from the beginning. Only for steps
        that work in an empty folder of their own, give the same result again and start
        programs that start others (a compiler its linker): the refused start of such a
        one only shows as a failed step. Not for a full disk; a cancel ends it."""
        folder = self.work / 'building'
        turn = 0
        while True:         # a held file is waited for; it does not count as a failure
            fresh_folder(folder)
            try:
                made = build(folder)
                if turn:
                    game_code.Holds.over()
                return made
            except game_code.CompileFailed as e:
                first = e
            if not game_code.was_held(first.detail, first.code):
                break
            if not game_code.Holds.wait(turn, what):
                raise first
            turn += 1
        if is_full(first.detail) or nearly_full(self.place.data):
            raise first
        self.check()
        self.log(f'setup: {what}: failed (exit {first.code}), once more. Its output:\n{first.detail}')
        self.free_files()       # its message may be in the system's language
        fresh_folder(folder)
        try:
            return build(folder)
        except game_code.CompileFailed as e:
            self.log(f'setup: {what}: failed again (exit {e.code}). Its output:\n{e.detail}')
            raise first

    # -- the steps

    def find_disc(self, only=None):
        """The file to play from and its raw image: the search order of note 704,
        then the player's choice. The game gets the image itself, never a .cue or
        .ccd that might describe it wrongly."""
        seen = None
        self.window.step('Looking for your disc')
        folders = [f for f in (self.place.game_folder, self.place.data / 'game') if f]
        last = read_json(self.place.disc_file).get('path')
        tries = (candidates(only) if only.is_dir() else [only]) if only else [p for f in folders for p in candidates(f)] + ([Path(last)] if last and Path(last).is_file() else [])
        for path in tries:
            self.check()
            self.window.step(f'Checking {path.name}')
            if path.suffix.lower() == '.chd':
                status, detail = self.check_chd(path)
            else:
                status, detail = classify(path)
            self.log(f'disc: {status}: {path} ({detail})')
            if status == 'valid':
                return (path if path.suffix.lower() == '.chd' else Path(detail)), Path(detail)
            if not seen or (seen[1] in ('unreadable', 'packed') and status not in ('unreadable', 'packed')):
                seen = (path, status, detail)
        if seen:
            raise disc_problem(*seen)
        if only:
            raise Problem('No disc image in this folder', f'{only.name}\n\n{WHERE}', CHOOSE)
        folder = self.place.game_folder or self.place.data / 'game'
        try:
            folder.mkdir(parents=True, exist_ok=True)
            hint = f'Put it in this folder:\n{folder}\n\nor choose the file.'
        except OSError:
            hint = 'Choose the file.'
        raise Problem('Where is your disc?', f'{WHERE}\n\n{hint}', CHOOSE)

    def check_chd(self, path):
        """A compressed dump: unpacked for the setup only; the game reads the .chd."""
        image = self.work / 'disc.bin'
        note = self.work / 'disc.json'
        stamp = [str(path), *file_stamp(path)]
        if not (image.is_file() and read_json(note).get('source') == stamp):
            self.need_space(SPACE + CHD_SPACE)
            game_code.unlink(image)
            self.window.step(f'Unpacking {path.name}')
            part = image.with_suffix('.part')
            try:
                self.run([self.place.program, '--disc-to-bin', path, part], what='the disc')
            except game_code.CompileFailed as e:
                game_code.unlink(part)
                if e.code == 3:
                    raise OSError(errno.ENOSPC, 'No space left on device')
                return 'unreadable', f'{path.name} cannot be read'
            game_code.replace(part, image)
            write_json(note, {'source': stamp})
        return classify(image)

    def need_space(self, needed):
        self.place.data.mkdir(parents=True, exist_ok=True)
        have = 0
        for f in self.work.rglob('*'):
            try:
                have += f.stat().st_size if f.is_file() and f.name != 'disc.bin' else 0
            except OSError:
                pass
        if shutil.disk_usage(self.place.data).free + have < needed:
            raise self.no_space(needed - have)

    def no_space(self, needed=SPACE):
        return Problem('There is not enough free space',
                       f'The setup needs about {max(needed, 50e6) / 1e6:.0f} MB free for a moment. Afterwards the game keeps about 200 MB, '
                       f'and more as you play. Please make room on the drive with this folder:\n{self.place.data}')

    def may_run_programs(self):
        """The game runs from the data folder. (Windows has no such mark: check_game.)"""
        if hasattr(os, 'statvfs') and os.statvfs(self.place.data).f_flag & getattr(os, 'ST_NOEXEC', 0):
            raise self.no_programs()

    def no_programs(self):
        return Problem('Programs cannot run from this folder',
                       f'The game is made for your computer in this folder, but the system lets no program run from there:\n{self.place.data}\n\n'
                       'Allow it for that drive, or set DNTTK_DATA_DIR to another folder.')

    def clear(self):
        """Everything of an unfinished setup but the unpacked disc."""
        for item in self.work.iterdir() if self.work.is_dir() else ():
            if item.name in ('disc.bin', 'disc.json'):
                continue
            if item.is_dir():
                held_files.remove_tree(item, needed=False)
            else:
                game_code.unlink(item)

    def begin_work(self, want):
        """Keep the pieces of an interrupted setup of the same program and disc."""
        state = self.work / 'state.json'
        self.resumed = read_json(state) == want
        if self.resumed:
            self.log('setup: continuing')
            # Unfinished files of a run that was killed, and its compilers' own.
            for left in [*self.work.glob('cc*'), *self.work.glob('objects/*.part')]:
                game_code.unlink(left)
        else:
            self.clear()
            write_json(state, want)
            self.log('setup: from the beginning')

    # -- finished pieces: files with a record of size and hash, written after them

    def stage(self, part, files, folder=None):
        """`files`: name in the home folder -> where the file is now."""
        folder, made = folder or self.ready, {}
        for name, source in files.items():
            target = folder / name
            if source != target:
                held_files.make_folder(target.parent)
                game_code.replace(source, target)
            made[name] = fingerprint(target)
        write_json(self.work / 'stage' / f'{part}.json', made)

    def staged(self, part, folder=None):
        made = read_json(self.work / 'stage' / f'{part}.json')
        try:
            return made if made and all(fingerprint((folder or self.ready) / n) == v for n, v in made.items()) else None
        except OSError:
            return None

    def extract_exe(self, image):
        disc = disc_lab.Disc(image)
        try:
            entry = next(f for f in disc.files() if f['path'].startswith('/SLUS_005.83'))
            exe = disc.read(entry['lba'], entry['size'])
            movie = disc.read(23959, 6884)
        finally:
            disc.close()
        if hashlib.sha256(exe).hexdigest() != disc_lab.EXE_SHA256:
            raise Problem('This is not the original disc', 'The game on it differs from the original disc.', CHOOSE)
        return exe, movie

    def generate(self, exe):
        code = self.work / 'code'
        if not self.staged('generated', code):
            fresh_folder(code)
            for name in ('disc', 'seeds', 'bios'):
                held_files.make_folder(code / name)
            held_files.copy(self.app / game_code.SEEDS, code / game_code.SEEDS)
            held_files.copy(self.app / CONFIG, code / CONFIG)
            game_code.write(code / '.gitignore', '*\n')     # the recompiler's mark of a top folder: it must not find the player's own above
            held_files.copy(self.app / game_code.PROFILE, code / 'bios/SCPH1001.toml')
            held_files.write_bytes(code / 'disc/SLUS_005.83', exe)
            # The timing header finds the generated declarations beside itself.
            for name in [game_code.TIMING, game_code.ENTRY, *(f'{game_code.INCLUDE}/{h}' for h in game_code.headers(self.app))]:
                held_files.make_folder((code / name).parent)
                held_files.copy(self.app / name, code / name)
            self.run([self.place.recompiler, '--config', CONFIG], cwd=code, what='reading the game')
            self.stage('generated', {f.relative_to(code).as_posix(): f for f in sorted(code.rglob('*')) if f.is_file()}, code)
        return code

    def compile(self, code, key):
        cc = self.compiler()
        if cc.without:
            self.log(f'setup: damaged training counts left out: {sorted(cc.without)}')
        count = len(list((code / 'generated').glob('*.c')))
        def progress(value):
            self.advance(value * 0.97)
        self.send_note(f'{count} parts, on {game_code.usable_cores()} processor threads')
        objects = game_code.compile_all(cc, code, code / 'generated', self.work / 'objects', self.optimize, attempt=self.attempt,
                                        progress=progress, canceled=lambda: self.window.canceled, log=self.log)
        image = game_code.image_sha256(code / 'disc/SLUS_005.83')
        def join(folder):
            game_code.combine(cc, code, objects, folder / CODE, key, image)
            self.stage('code', {CODE: folder / CODE})
        self.built('joining the game code', join)
        for folder in (self.work / 'objects', code):       # room for the link; no generated code stays behind
            held_files.remove_tree(folder, needed=False)
        self.advance(1)

    def compiler(self):
        return game_code.Compiler(self.place.gcc, self.env, profile=self.counts, sums=read_json(self.app / 'counts.json'))

    def link(self):
        code = self.ready / CODE if self.staged('code') else self.place.home / CODE
        def link(folder):
            game_code.link_program(self.compiler(), self.app / PROGRAM, code, folder / GAME)
            return folder / GAME
        made = self.built('the link', link)
        self.check_game(made)
        self.stage('game', {GAME: made})

    def check_game(self, made):
        """It runs once, before it takes the old one's place."""
        try:
            self.run([made, '--check-game-code'], what='starting the game')
        except OSError as e:
            if game_code.refused_by(e) or not isinstance(e, PermissionError):
                raise               # `ensure` has the page for a refusal by Windows
            self.log(str(e))
            raise self.held() if os.name == 'nt' else self.no_programs()

    def incomplete(self):
        """The page for lost program files, or None when all are here."""
        lost = lost_files(self.app)
        if not lost:
            return None
        self.log(f'setup: {len(lost)} program files are missing or cut off: {", ".join(lost)}')
        names = [Path(n).name for n in lost[:3]] + ([f'and {len(lost) - 3} more'] if len(lost) > 3 else [])
        cause = ('Unpack the whole .zip again into a new folder and wait until it is done. If files go missing again, an antivirus '
                 'program takes them away: look in its history.' if os.name == 'nt' else 'Please unpack or download it again.')
        return Problem('Files of this program are missing', f'{", ".join(names)}\n\n{cause}\n\nThe folder is\n{self.app}')

    def held(self):
        return Problem('Another program blocks the setup',
                       'For three minutes the setup could not open its own files. Most likely an antivirus program is checking or blocking them.\n\n'
                       'TRY AGAIN goes on where it stopped. If it stops here again, allow this folder in your antivirus program:\n'
                       f'{self.app}')

    def send_note(self, text):
        self.note = text
        self.window.send('note', text)

    def packs(self, image, exe, wanted):
        for i, (builder, needs, files) in enumerate(PACKS):
            self.check()
            self.advance(i / len(PACKS))
            if builder not in wanted or self.staged(builder):
                continue
            making = self.work / 'making'
            fresh_folder(making)
            command = [*self.python, self.app / 'tools/local' / builder]
            for option in needs:
                value = {'--image': image, '--exe': exe, '--png-dir': making / 'review'}.get(option)
                command += [option] + ([value] if value else [])
            command += [making / files[0]] if '--host-pack' in needs else ['--output', making / files[0]]
            self.run(command, what=files[0])
            self.stage(builder, {f: making / f for f in files})
            held_files.remove_tree(making, needed=False)

    def shards(self, exe, movie):
        """The original's movie decoder and geometry routine as native code."""
        if not self.staged('shards'):
            self.built('the movie and geometry routines', lambda folder: self.build_shards(exe, movie, folder / 'captures', folder / 'cache'))

    def build_shards(self, exe, movie, captures, cache):
        for folder in (captures, cache):
            held_files.make_folder(folder)
        for i, (name, record) in enumerate((('movie', build_movie_overlay.recipe(movie)), ('math', build_math_overlay.recipe(exe)))):
            self.check()
            self.advance(i / 2)
            capture = captures / f'{name}.json'
            game_code.write(capture, json.dumps([record], indent=2) + '\n')
            text = self.run([*self.python, self.app / 'psxrecomp/tools/compile_overlays.py', '--captures', capture,
                             '--game-toml', self.app / CONFIG, '--recompiler', self.place.recompiler,
                             '--runtime-include', self.app / game_code.INCLUDE, '--out-dir', cache,
                             '--compiler', 'gcc', '--gcc', self.place.gcc, '--flavor', '0', '--cps', '--jobs', '2'],
                            what=f'the {name} routine', repeat=False)
            result = [line for line in text.splitlines() if line.startswith('PSX_SHARD_RESULT')]
            if not result or 'failed=0' not in result[-1]:
                raise game_code.CompileFailed(f'the {name} routine', text)
        # No generated code stays behind.
        self.stage('shards', {f'cache/{f.relative_to(cache).as_posix()}': f for f in sorted(cache.rglob('*'))
                              if f.is_file() and f.suffix not in ('.c', '.pair-lock') and not f.name.startswith('.')})

    def commit(self, want, times):
        """All of it onto the disk, then the one rename that makes it count."""
        parts = {}
        for part, value in want.items():
            made = self.staged(part)
            if made is None:
                raise game_code.CompileFailed(f'checking {part}', 'the finished files do not agree with their record')
            parts[part] = {'key': value, 'files': made}
            for name in made:
                flush_file(self.ready / name)
        for folder in [self.ready, *(f for f in self.ready.rglob('*') if f.is_dir())]:
            flush_folder(folder)
        write_json(self.work / 'ready.json', {'format': FORMAT, 'parts': parts, 'seconds': times})

    def disc_step(self, only=None):
        self.part('disc')
        return self.find_disc(only)

    def everything(self, key, want, only=None):
        """Make the parts in `want` (part -> key) and switch over. Returns the file to play from."""
        held_files.make_folder(self.work)
        self.may_run_programs()
        path, image = self.disc_step(only)
        exe, movie = self.extract_exe(image)
        self.begin_work({'format': FORMAT, 'contract': key, 'parts': want, 'image': hashlib.sha256(exe).hexdigest()})
        self.need_space(SPACE if 'code' in want else SPACE_PACKS)
        remember_disc(self.place, path)
        times = {}
        def timed(name, text, call):
            self.check()
            self.part(name)
            self.window.step(text)
            self.note = ''
            began = time.monotonic()
            value = call()
            times[name] = round(time.monotonic() - began, 1)
            self.log(f'setup: {name} {times[name]} s')
            return value
        if {'code', 'game', 'shards'} & set(want):
            self.free_files()
        boot = self.work / 'SLUS_005.83'
        held_files.write_bytes(boot, exe)
        timed('packs', 'Preparing pictures, sounds and letters', lambda: self.packs(image, boot, want))
        if 'code' in want and not self.staged('code'):
            code = timed('generate', 'Reading the game from your disc', lambda: self.generate(exe))
            timed('compile', 'Building the game for your computer', lambda: self.compile(code, key))
        if 'game' in want and not self.staged('game'):
            timed('link', 'Putting the game together', self.link)
        if 'shards' in want:
            timed('shards', 'Building the movie player', lambda: self.shards(exe, movie))
        if 'exe' in want:
            self.stage('exe', {'disc/SLUS_005.83': boot})
        timed('install', 'Finishing', lambda: self.commit(want, times))
        switch_over(self.place, self.log)
        self.window.progress(1)
        return path


# ---- The finished parts --------------------------------------------------------

def switch_over(place, log):
    """Moves a committed setup home. Can be stopped anywhere and called again:
    each file is either still in setup/ready or already in its place."""
    work = place.data / 'setup'
    ready = read_json(work / 'ready.json')
    if ready.get('format') != FORMAT:
        return False
    marker = read_json(place.marker)
    parts = marker.get('parts', {}) if marker.get('format') == FORMAT else {}
    folders = {place.home}
    for part, new in ready['parts'].items():
        for name in new['files']:
            source, target = work / 'ready' / name, place.home / name
            if source.is_file():
                held_files.make_folder(target.parent)
                game_code.replace(source, target)
                folders.add(target.parent)
        for name in set(parts.get(part, {}).get('files', ())) - set(new['files']):
            game_code.unlink(place.home / name)
        parts[part] = {'key': new['key'], 'files': {n: [*v, 0] for n, v in new['files'].items()}}   # time 0: check the hash once
    for folder in folders:
        flush_folder(folder)
    write_json(place.marker, {'format': FORMAT, 'program': marker.get('program'), 'version': marker.get('version'), 'parts': parts, 'seconds': ready.get('seconds')})
    log('setup: in place')
    held_files.remove_tree(work, needed=False)
    return True


def wanted_parts(place, key):
    keys = {'exe': disc_lab.EXE_SHA256[:32], **place.part_keys()}
    keys['code'] += '-' + key
    keys['game'] += '-' + keys['code']
    return keys


def verify(place, marker, want, careful, log):
    """The parts that have to be made: another key, or files that are not what the
    marker says. Sizes and times always, the contents when a time differs or
    `careful` (the last session did not end normally)."""
    parts = marker.get('parts') if marker.get('format') == FORMAT else None
    missing, changed = {}, False
    for part, value in want.items():
        have = (parts or {}).get(part, {})
        if have.get('key') != value or not have.get('files'):
            missing[part] = value
            continue
        for name, entry in have['files'].items():
            size, value_of, when = entry
            try:
                st = (place.home / name).stat()
                good = st.st_size == size and ((st.st_mtime_ns == when and not careful) or game_code.digest(place.home / name) == value_of)
            except OSError:
                good = False
            if not good:
                log(f'setup: {name} is damaged or missing')
                missing[part] = value
                break
            if st.st_mtime_ns != when:
                entry[2], changed = st.st_mtime_ns, True
    if changed:
        write_json(place.marker, marker)
    return missing


def make_writable(folder, log):
    """Files and folders somebody marked read-only: Windows replaces no such file,
    and the game stops when it cannot write there."""
    changed = 0
    for path in [folder, *folder.rglob('*')] if folder.is_dir() else []:
        try:
            if not path.is_symlink() and not path.stat().st_mode & 0o200:
                held_files.patient(path.chmod, path.stat().st_mode | 0o200)
                changed += 1
        except OSError as e:
            log(f'setup: {path.name} stays read-only: {e.strerror}')
    if changed:
        log(f'setup: {changed} files were read-only')


def remember_disc(place, path):
    write_json(place.disc_file, {'path': str(path), 'stamp': file_stamp(path)})


def disc_ready(place):
    """The disc of the last start, when it is still the same file. Moved discs
    are looked for again; the setup itself is not repeated."""
    saved = read_json(place.disc_file)
    try:
        if saved.get('path') and saved.get('stamp') == file_stamp(saved['path']):
            return Path(saved['path'])
    except OSError:
        pass
    return None


def prepare(setup, again, careful, only):
    """One attempt. Returns the disc to play from."""
    place, log = setup.place, setup.log
    key = place.key()
    want = wanted_parts(place, key)
    if place.data.is_dir():
        setup.may_run_programs()
    careful |= switch_over(place, log)
    marker = read_json(place.marker)
    missing = dict(want) if again else verify(place, marker, want, careful, log)
    if missing:     # what an update keeps goes into the new game: all of it has to be right (D24AA)
        missing.update(verify(place, marker, {k: v for k, v in want.items() if k not in missing}, True, log))
    if missing or careful or marker.get('program') != place.build:
        make_writable(place.home, log)
    version = getattr(place, 'version', None)
    if missing or marker.get('version') != version:
        log(f"setup: {marker.get('version') or 'no or an older version'} -> {version}: kept {', '.join(sorted(set(want) - set(missing))) or 'nothing'}; "
            f"to make {', '.join(sorted(missing)) or 'nothing'}")
    if missing:
        lost = setup.incomplete()       # said now, not by a compiler that cannot start
        if lost:
            raise lost
        path = setup.everything(key, missing, only)
        marker = read_json(place.marker)
        left = verify(place, marker, want, True, log)
        if left:        # the next start must not take them for good
            write_json(place.marker, {**marker, 'parts': {k: v for k, v in marker.get('parts', {}).items() if k not in left}})
        if left and os.name == 'nt' and {'game', 'shards'} & set(left):
            raise blocked('virus', place)       # there a moment ago: taken away
        if left:
            raise game_code.CompileFailed('checking the finished files', ' '.join(left))
    else:
        path = None if only else disc_ready(place)
        if path is None:       # only the disc file moved
            held_files.make_folder(setup.work)
            path, _ = setup.disc_step(only)
            remember_disc(place, path)
    if setup.work.is_dir():    # what a finished or given up setup left
        held_files.remove_tree(setup.work, needed=False)
    # Our own files: new with another program, and whole after a bad end.
    if marker.get('program') != place.build or marker.get('version') != version or (careful and not place.resources_intact()):
        place.refresh_resources()
        write_json(place.marker, {**marker, 'program': place.build, 'version': version})
    game = place.home / GAME
    if game.is_file() and not os.access(game, os.X_OK):    # copied from a drive that knows no such mark
        game.chmod(0o755)
    return path


def ensure(place, log, again=False, careful=False):
    """Returns the disc to play from. Raises Stop when there is nothing to play.
    `again`: make everything new. `careful`: check all contents."""
    # The page that asked for this setup may have left its window (player.show).
    window, place.window = getattr(place, 'window', None) or Window(place.program, place.window_environment(), log), None
    setup = Setup(place, window, log)
    holds = game_code.Holds
    holds.told, holds.check, held_files.LIMIT = setup.told, setup.check, 120
    dialogs = no_error_dialogs()
    only = None
    fresh = False       # already once from the beginning
    keep = False
    try:
        while True:
            try:
                path = prepare(setup, again, careful, only)
                # Windows gives the keyboard to nobody when this window closes
                # before the game's opens: the game's start closes it.
                keep = HANDS_OVER and window.child is not None and window.child.poll() is None
                if keep:
                    place.window = window
                return path
            except game_code.Canceled:
                log('setup: canceled')
                raise Stop(0)
            except Stop:
                raise
            except Problem as e:
                problem = e
            except Exception as e:   # whatever it is, the player reads a page
                detail = e.detail if isinstance(e, game_code.CompileFailed) else ''
                log(f'setup: {type(e).__name__}: {e} {getattr(e, "code", "")}\n{detail}\n{traceback.format_exc()}')
                if (is_full_error(e) if isinstance(e, OSError) else is_full(detail)) or nearly_full(place.data):
                    problem = setup.no_space()
                elif lost := setup.incomplete():        # taken away meanwhile
                    problem = lost
                elif kind := game_code.refused_by(e):
                    problem = blocked(kind, place)      # what is finished stays
                elif isinstance(e, game_code.CompileFailed) and game_code.was_held(e.detail, e.code):
                    problem = setup.held()          # what is finished stays
                elif setup.resumed and not fresh:
                    # A piece of the interrupted setup may be bad: once without them.
                    log('setup: again from the beginning')
                    setup.clear()
                    fresh = True
                    continue
                else:
                    setup.clear()
                    if isinstance(e, FileExistsError):
                        problem = not_opened(e.filename or place.data)
                    elif isinstance(e, OSError):
                        problem = Problem('A file could not be used', f'{e.strerror}: {e.filename or place.data}\n\nThe details are in\n{place.log_file}')
                    else:
                        at = e.name if isinstance(e, game_code.CompileFailed) else type(e).__name__
                        problem = Problem('The setup did not work', f'It stopped at: {at}.\n\nThe details are in\n{place.log_file}\n\n'
                                          'TRY AGAIN starts it from the beginning.')
            only = None
            if getattr(place, 'update', None) and place.update.fails(problem.title, problem.body):
                raise Stop(1)
            kind, answer = window.ask(for_sandbox(problem) if SANDBOX.is_file() else problem)
            if kind == 'file':
                only = Path(answer)
            elif kind == 'nodialog':
                window.ask(Problem('No file dialog here', f'This system shows no file dialog. Put the disc image in\n'
                                   f'{place.game_folder or place.data / "game"}', ('retry=TRY AGAIN', 'quit=QUIT')))
            elif answer != 'retry':
                raise Stop(1)
            window.canceled = False
            if window.child and window.child.poll() is not None:
                raise Stop(1)
    finally:
        holds.told, holds.check, held_files.LIMIT = None, None, 20
        no_error_dialogs(dialogs)
        if not keep:
            window.close()


def no_error_dialogs(mode=None):
    """Windows: a tool that cannot load a library ends with an error for our page, not
    with a dialog of the system that stops the setup until someone answers it. The
    tools inherit this. Returns the mode before; given one, sets that again."""
    if os.name != 'nt':
        return None
    import ctypes
    kernel = ctypes.WinDLL('kernel32')
    old = kernel.GetErrorMode()
    kernel.SetErrorMode(old | 1 if mode is None else mode)       # SEM_FAILCRITICALERRORS
    return old


def nearly_full(folder):
    """So full that a tool could not even say so."""
    try:
        return shutil.disk_usage(folder).free < 20e6
    except OSError:
        return False
