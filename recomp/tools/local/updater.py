"""D24V step 2: installs the new version that UPDATE fetched (src/ttk/update_install.cpp),
started by the launcher once the game has closed.

The rule: the name the player starts always leads to a complete version that has
worked. The new version is put beside the old one and started from there. Only
when it has shown its title screen (it writes `proof`) does it take the old
one's place, with one rename. Stopped anywhere, by a power cut or by the player,
the next start finds one of these:

    no state.json              nothing had begun; a finished download is offered again
    state.json                 the new version never got to its title: the old one
                               puts its own files back and goes on
    state.json and proof       it did: the rename is made now

A new version makes some of its own files in the data folder (the game itself, new
settings). What the old one had there is kept in `before`: the made files as hard
links, which cost no room, the settings as copies. Memory cards and saves are only
read: a copy of them stays in `saves-before-update`, because a save of a newer
version may not open in an older one.

In the data folder:

    update/state.json  update/proof  update/before/  saves-before-update/
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import threading
import time
import zipfile
import zlib

import held_files
import setup_engine

HELD = 75            # exit code of a new version that another program did not let begin
WAIT = 900           # seconds for that; none while its process lives
TRIAL, OFFICIAL = 'DNTTK_UPDATE_TRIAL', 'DNTTK_UPDATE_OFFICIAL'     # to the new version's launcher
SPARE = 30_000_000
read_json, write_json = setup_engine.read_json, setup_engine.write_json
flush_file, flush_folder, digest = setup_engine.flush_file, setup_engine.flush_folder, setup_engine.game_code.digest


def step(name):
    """Before every change of a file: the tests stop the program here."""


class Canceled(Exception):
    """CANCEL on the page of the update."""


class NotNow(Exception):
    """It cannot be installed; nothing was changed. The text is for the player."""


def replace(source, target):
    step(f'rename {Path(target).name}')
    held_files.replace(source, target)
    flush_folder(Path(target).parent)


def unlink(path):
    if Path(path).exists():
        step(f'delete {Path(path).name}')
        held_files.unlink(path)


def remove_tree(path):
    if Path(path).is_dir():
        step(f'delete {Path(path).name}/')
        held_files.remove_tree(path, needed=False)


def save(path, data):
    step(f'write {path.name}')
    write_json(path, data)


def same(path, size, sha256):
    try:
        return Path(path).stat().st_size == size and digest(path) == sha256
    except OSError:
        return False


def tree_size(folder):
    return sum(f.stat().st_size for f in folder.rglob('*') if f.is_file()) if folder.is_dir() else 0


def copy_whole(source, target):
    """A copy that is on the disk when its name is there."""
    step(f'copy {source.name}')
    if source.is_dir():
        held_files.copy_tree(source, target, held_files.copy_kept)
        for f in target.rglob('*'):
            if f.is_file():
                flush_file(f)
    else:
        held_files.make_folder(target.parent)
        held_files.copy_kept(source, target)
        flush_file(target)


class AppImage:
    """One file. The new one lies beside it, hidden, under a name of its own."""
    kind = 'appimage'

    def __init__(self, official):
        self.official = official
        self.place = official.parent
        self.file = official.with_name(f'.{official.name}.update')

    def unpack(self, note, told=lambda done: None):
        """Ready to start. The file itself is all there is."""
        step('mark as a program')
        held_files.patient(self.file.chmod, self.official.stat().st_mode | 0o755)
        flush_file(self.file)

    def command(self):
        return [str(self.file)]

    def meant(self, version):
        pass

    def ready(self, state):
        return same(self.file, state.get('size'), state.get('sha256'))

    def accept(self):
        replace(self.file, self.official)

    def new(self):
        """The command after `accept`."""
        return [str(self.official)]

    def drop(self):
        unlink(self.file)

    def tidy(self):
        pass


# In the folder the player unpacked, beside the start file: the name of the program
# folder to start, and the BUILD of the `app` it came after. tools/release/launcher.c.
POINTER = 'app-now.txt'
ROOT_FOLDER = 'duke-ttk-recomp'         # in every archive
OURS = re.compile(r'app(-\d+\.\d+\.\d+(-[a-z]+\.\d+)?)?(\.part)?')
TEXTS = 'beside'                       # in a new program folder: what belongs next to it


def mark_of(path):
    """What Windows wrote beside a file from the internet (the Mark of the Web), or None."""
    if os.name != 'nt':
        return None
    try:
        return Path(f'{path}:Zone.Identifier').read_bytes()
    except FileNotFoundError:
        return None


def mark(path, data):
    held_files.write_bytes(f'{path}:Zone.Identifier', data)


class Folder:
    """The unpacked .zip or .tar.gz. A new version is a program folder of its own,
    app-VERSION; one small file says which one the start file starts. No file that
    is in use is ever moved or replaced, the start file neither."""
    def __init__(self, app, data, kind):
        self.app, self.kind = app, kind
        self.place = app.parent
        self.file = data / 'update' / ('download' + {'windows': '.zip', 'tar': '.tar.gz'}[kind])
        self.pointer = self.place / POINTER
        self.new_app = None

    def meant(self, version):
        self.new_app = self.place / f'app-{version}'

    def entries(self):
        """(name below the root folder, size, mode, how to read it) of every file."""
        if self.kind == 'windows':
            with zipfile.ZipFile(self.file) as z:
                for i in z.infolist():
                    if not i.is_dir():
                        yield i.filename, 0, z.open(i)
        else:
            with tarfile.open(self.file) as t:
                for i in t:
                    if i.isfile():
                        yield i.name, i.mode, t.extractfile(i)
                    elif not i.isdir():
                        raise NotNow(f'The download holds something unknown: {i.name}')

    def unpack(self, state, told=lambda done: None):
        """The program folder, whole and on the disk before it gets its name."""
        part = self.new_app.with_name(self.new_app.name + '.part')
        remove_tree(part)
        remove_tree(self.new_app)
        if shutil.disk_usage(self.place).free < state['unpacked'] + SPARE:
            raise NotNow(f'There is not enough room: {(state["unpacked"] + SPARE) / 1e6:.0f} MB are needed on the drive with\n{self.place}')
        step('unpack')
        done = 0
        came = mark_of(self.file)       # every file from a marked download has the mark too, as when Explorer unpacks it
        try:
            for name, mode, source in self.entries():
                with source:
                    root, _, below = name.partition('/')
                    parts = below.split('/')
                    if root != ROOT_FOLDER or not all(parts) or any(p in ('.', '..') or '\\' in p or ':' in p for p in parts):
                        raise NotNow(f'The download has a wrong name in it: {name}')
                    if parts[0] == 'game' or len(parts) == 1 and parts[0].startswith('duke-ttk'):
                        continue                    # the player's folder, and the start file that is in use
                    target = part.joinpath(*(parts[1:] if parts[0] == 'app' else [TEXTS, *parts]))
                    held_files.make_folder(target.parent)
                    with held_files.patient(open, target, 'wb') as out:
                        shutil.copyfileobj(source, out, 1 << 20)
                        out.flush()
                        os.fsync(out.fileno())
                        done += out.tell()
                    told(done / state['unpacked'])
                    if came is not None:
                        mark(target, came)
                    if mode & 0o100 and os.name != 'nt':
                        held_files.patient(target.chmod, 0o755)
        except (zipfile.BadZipFile, tarfile.TarError, EOFError, zlib.error) as e:
            raise NotNow('The download cannot be unpacked.') from e
        if not (part / setup_engine.FILES).is_file() or setup_engine.lost_files(part) or (part / 'VERSION').read_text().strip() != state['version']:
            raise NotNow('The new version was not complete. If an antivirus program took a file away, its history says why.')
        for folder in {f.parent for f in part.rglob('*')}:
            flush_folder(folder)
        replace(part, self.new_app)

    def start(self, app):
        if self.kind == 'windows':
            return [str(app / 'python/pythonw.exe'), '-X', 'utf8', '-E', '-s', '-B', str(app / 'tools/local/player.py')]
        return [str(app / 'python/bin/python3'), '-E', '-s', '-B', str(app / 'tools/local/player.py')]      # as launcher.c

    def command(self):
        return self.start(self.new_app)

    new = command

    def ready(self, state):
        return self.new_app.is_dir()        # it has this name only when it is whole

    def accept(self):
        old = self.place / 'app/BUILD'
        text = f'{self.new_app.name}\n{old.read_text().strip() if old.is_file() else "-"}\n'
        part = self.pointer.with_name(self.pointer.name + '.part')
        step('write the pointer')
        held_files.write_bytes(part, text.encode())
        flush_file(part)
        replace(part, self.pointer)

    def drop(self):
        unlink(self.file)
        if self.new_app and self.new_app != self.app:
            remove_tree(self.new_app)

    def tidy(self):
        """No update is going on: what another version left, and our own texts to their place."""
        texts = self.app / TEXTS
        if texts.is_dir():
            for f in sorted(f for f in texts.rglob('*') if f.is_file()):
                target = self.place / f.relative_to(texts)
                held_files.make_folder(target.parent)
                part = target.with_name(target.name + '.part')
                held_files.copy(f, part)
                replace(part, target)
            remove_tree(texts)
        for folder in self.place.iterdir():
            if folder != self.app and folder.is_dir() and not folder.is_symlink() and OURS.fullmatch(folder.name) and \
                    (folder.name.endswith('.part') or (folder / 'tools/local/player.py').is_file()):
                gone = folder
                if not folder.name.endswith('.part'):       # half deleted it must not look like a program
                    gone = folder.with_name(folder.name + '.part')
                    remove_tree(gone)
                    replace(folder, gone)
                remove_tree(gone)


def find(place):
    """How this copy is installed, or None: then UPDATE only opens the download page."""
    if Path('/.flatpak-info').is_file():
        return None
    if getattr(place, 'appimage', None):
        return AppImage(place.appimage)
    app, windows = place.app, os.name == 'nt'
    if OURS.fullmatch(app.name) and (app.parent / ('duke-ttk.exe' if windows else 'duke-ttk')).is_file() and (app.parent / 'README.txt').is_file():
        return Folder(app, place.data, 'windows' if windows else 'tar')
    return None


class Update:
    def __init__(self, place, log, ways=None):
        self.place, self.log = place, log
        self.way = ways or find(place)
        self.folder = place.data / 'update'
        self.state, self.proof, self.before, self.problem = (self.folder / n for n in ('state.json', 'proof', 'before', 'problem'))
        self.opened, self.handed = self.folder / 'opened', self.folder / 'page'
        self.page = self.watcher = None
        self.saves = place.data / 'saves-before-update'
        self.trial = bool(os.environ.get(TRIAL)) and self.way is not None
        if self.trying() and os.name == 'nt':
            # A program nobody has seen before: its windows may take minutes to come.
            setup_engine.Window.PATIENCE, setup_engine.Window.told = WAIT, staticmethod(self.tell_window)

    def trying(self):
        """This is a new version that has not shown its title yet."""
        return self.trial and self.state.exists() and not self.proof.exists()

    def late(self):
        """A new version that was held back until nobody waited for it any more: the old
        one has gone back, or is played. It ends without a word and touches nothing."""
        return self.trial and not self.state.exists()

    def tell_window(self, process):
        """For the old version's page: here is my window, give it the keyboard."""
        try:
            part = self.opened.with_suffix('.part')
            held_files.write_bytes(part, str(process).encode())
            held_files.replace(part, self.opened)
        except OSError:
            pass

    def started(self, game):
        """The game runs."""
        if os.name != 'nt':
            return
        if self.trying():
            self.tell_window(game.pid)
        elif self.way and not self.trial:
            self.watcher = threading.Thread(target=self.watch, args=(game,), daemon=True)
            self.watcher.start()

    def watch(self, game):
        """Windows: opens the page of the update while the game that asked for it is still
        in front, so that the game can give it the keyboard (update_install.cpp)."""
        while game.poll() is None:
            if self.note().is_file():
                page = self.make_page()
                try:
                    page.step('Getting the update ready')
                    page.send('head', *self.HEAD)
                    if page.child and game.poll() is None:
                        held_files.write_bytes(self.handed, str(page.child.pid).encode())
                except OSError as e:
                    self.log(f'update: no page: {e!r}')
                return
            time.sleep(0.1)

    def make_page(self):
        if not self.page:
            self.page = setup_engine.Window(self.place.program, {**self.place.window_environment(), 'DNTTK_TAKE_FOCUS': '1'}, self.log)
        return self.page

    def close_page(self):
        page, self.page = self.page, None
        if page:
            page.close()

    def say(self, text, progress, note=''):
        """On the page: the update runs without a window only where nothing takes long (Linux)."""
        if os.name != 'nt':
            return
        page = self.make_page()
        if page.canceled:
            raise Canceled
        page.step(text)
        page.send('head', *self.HEAD)
        page.progress(progress)
        if note:
            page.send('note', note)

    def be_patient(self):
        """On trial Windows may refuse this version's own programs for minutes with a temporary error."""
        if self.trying() and os.name == 'nt':
            holds = setup_engine.game_code.Holds
            holds.PAUSES = (0.2, 0.5, 1, 2, 3) + (5,) * (WAIT // 5)
            said = set()

            def told(what):
                if what and what not in said:
                    said.add(what)
                    self.log(f'update: {what} is held back; waiting')
            holds.told, holds.check = told, lambda: None

    def note(self):
        return self.way.file.with_name(self.way.file.name + '.install')

    def environment(self, env):
        """For the game: what it can fetch and where to."""
        for name in ('KIND', 'FILE', 'PLACE', 'CODE', 'PROOF', 'PAGE'):
            env.pop('DNTTK_UPDATE_' + name, None)
        env.pop(TRIAL, None)
        env.pop(OFFICIAL, None)
        if self.way and not self.trial:
            env.update(DNTTK_UPDATE_KIND=self.way.kind, DNTTK_UPDATE_FILE=str(self.way.file), DNTTK_UPDATE_PLACE=str(self.way.place),
                       DNTTK_UPDATE_CODE=setup_engine.wanted_parts(self.place, self.place.key())['code'])
            if os.name == 'nt':
                env['DNTTK_UPDATE_PAGE'] = str(self.handed)
        if self.trial:
            env['DNTTK_UPDATE_PROOF'] = str(self.proof)

    def fails(self, title, body):
        """A page of a new version that has not shown its title yet: no page, it
        ends, and the old one says why. False: no trial (any more)."""
        if not self.trial or not self.state.exists() or self.proof.exists():
            return False
        self.log(f'update: ends on trial: {title} | {body}'.replace('\n', ' / '))
        try:
            held_files.write_bytes(self.problem, title.encode())
        except OSError:
            pass
        return True

    # ---- at the start of the launcher ----

    def resume(self, argv):
        """What an update left that was stopped. None: go on; else the exit code."""
        if not self.way:
            return None
        self.tidy_downloads()
        state = read_json(self.state)
        if self.trial and state.get('version') != self.place.version:
            self.log('update: this new version was started, but no longer wanted')
            return 1
        if self.trial or not state:
            return None
        self.way.meant(state.get('version'))
        if state.get('version') == self.place.version:      # stopped after the rename
            self.finish()
            return None
        if self.proven(state) and self.way.ready(state):
            self.log(f'update: {state["version"]} had worked; it takes its place now')
            try:
                self.way.accept()
                self.finish()
                return self.run(self.way.new(), argv)
            except OSError as e:        # it was played already: the old one must not get its settings
                self.log(f'update: not in its place yet: {e!r}')
                return self.run(self.way.command(), argv)
        if self.proven(state):      # it has its place already, and another copy was started
            self.finish()
            return None
        self.log(f'update: {state.get("version")} never got to its title; back to {self.place.version}')
        self.go_back()
        return None

    def tidy_downloads(self):
        for f in (self.way.file.with_name(self.way.file.name + '.part'), self.way.file.with_name(self.way.file.name + '.install.part'), self.way.place / '.duke-update-test'):
            try:
                held_files.unlink(f)
            except OSError:
                pass
        if not self.trial and not self.state.exists():
            try:
                self.give_up()      # asked for, not begun: the player is asked again
                self.way.tidy()
            except OSError as e:        # the next start does it
                self.log(f'update: not tidied: {e!r}')

    def proven(self, state):
        try:
            return self.proof.read_text(encoding='utf-8').strip() == state.get('version')
        except OSError:
            return False

    # ---- after the game has closed ----

    def asked(self, status=0):
        if self.watcher:
            self.watcher.join()
        asked = status == 0 and self.way is not None and not self.trial and self.note().is_file()
        if not asked:
            self.close_page()
        return asked

    def install(self, argv, show):
        """Returns the exit code of the new version, or None: the old one plays on."""
        try:
            note = dict(line.split(' ', 1) for line in self.note().read_text(encoding='utf-8').splitlines() if ' ' in line)
            state = {'version': note['version'], 'from': self.place.version, 'size': int(note['size']), 'sha256': note['sha256'], 'unpacked': int(note['unpacked'])}
        except (OSError, KeyError, ValueError) as e:
            self.log(f'update: no use of the note: {e!r}')
            unlink(self.note())
            return None
        self.log(f'update: {self.place.version} -> {state["version"]}')
        self.way.meant(state['version'])
        try:
            self.say('Checking the download', 0.05)
            if not same(self.way.file, state['size'], state['sha256']):
                there = self.way.file.is_file()
                self.way.drop()
                raise NotNow('The downloaded file was damaged. It is deleted.' if there else
                             'The downloaded file is gone. If an antivirus program took it away, its history says why.')
            self.say('Copying your saves', 0.15)
            self.keep_before()
            self.say(f'Unpacking version {state["version"]}', 0.2)
            self.way.unpack(state, self.unpacked)
            unlink(self.proof)
            unlink(self.problem)
            unlink(self.opened)
            save(self.state, state)
            unlink(self.note())
        except Canceled:
            self.log('update: canceled; nothing was changed')
            self.give_up()
            self.close_page()
            return 0
        except (OSError, NotNow) as e:
            text = str(e) if isinstance(e, NotNow) else 'There is not enough room on the drive.' if setup_engine.is_full_error(e) else f'{e.strerror or e}.'
            self.log(f'update: not installed: {text} ({e!r})')
            self.give_up()
            self.lend_page()
            return self.told(show('The game was not updated', f'{text}\n\nNothing was changed. You still have version {self.place.version}.'))
        # The new version needs the data folder for itself.
        self.place.lock.release()
        code, problem = None, ''
        try:
            self.say(f'Starting version {state["version"]}', 0.95)
            code = self.run(self.way.command(), argv, state)
        except Canceled:
            code = 0
        except OSError as e:
            self.log(f'update: the new version cannot be started: {e!r}')
            page = self.refused(e)
            problem = page or f'The system does not start it: {e.strerror or e}.'
        if self.worked:
            self.close_page()
            return code
        if not self.place.lock_again():
            self.close_page()
            self.log('update: another start has the data folder; it puts things right')
            return 1
        try:
            problem = problem or self.problem.read_text(encoding='utf-8')[:200] + '.'
        except OSError:
            pass
        quiet = code in (0, 130)       # closed before the title, nothing wrong with it: it is offered again
        if read_json(self.state).get('version') == state['version']:
            self.go_back(keep=quiet)
        if quiet:
            self.log('update: closed before its title; not installed')
            self.close_page()
            return 0
        self.log(f'update: the new version did not work (exit {code}); version {self.place.version} is back')
        self.lend_page()
        return self.told(show('The new version does not work here', f'{problem or "It stopped before its title screen."}\n\nVersion {self.place.version} is back as it was, with your saves '
             f'and settings. You can fetch the new version by hand from its page.\n\nThe details are in\n{self.place.logs}'))

    def unpacked(self, done):
        if self.page:
            if self.page.canceled:
                raise Canceled
            self.page.progress(0.2 + 0.7 * min(done, 1))

    def lend_page(self):
        """The next page, and the old version's start after it, come in the same window."""
        page, self.page = self.page, None
        if page and page.child and page.child.poll() is None and not page.handed:
            self.place.window = page
        elif page:
            page.close()

    @staticmethod
    def told(answer):
        """The window was closed: the player has had enough for now."""
        return 0 if answer == 'quit' else None

    def refused(self, error):
        kind = setup_engine.game_code.refused_by(error)
        return setup_engine.blocked(kind, self.place).body if kind else ''

    worked = False

    def run(self, command, argv, state=None):
        """The new version, as the player's own start would be. With `state` it is on trial."""
        env = self.place.clean_environment()
        env.pop(TRIAL, None)
        if state:
            env.update({TRIAL: '1', OFFICIAL: str(getattr(self.way, 'official', ''))})
        elif self.place.lock:
            self.place.lock.release()
        step('start the new version')
        until, asked = time.monotonic() + WAIT, time.monotonic()
        child = self.begin([*command, *argv], env, until if state else 0)
        try:
            while True:
                try:
                    code = child.wait(0.25)
                except subprocess.TimeoutExpired:
                    code = None
                if state and code == HELD and time.monotonic() < until:
                    self.wait_a_moment('it could not begin yet')
                    child, code = self.begin([*command, *argv], env, until), None
                self.tend_page(child, state, asked)
                if state and self.proven(state):
                    self.log(f'update: {state["version"]} is at its title; it takes the place of {self.place.version}')
                    self.worked, state = True, None
                    try:
                        self.way.accept()
                        self.finish()
                    except OSError as e:
                        self.log(f'update: the next start does it: {e!r}')
                if code is not None:
                    return code
        except (KeyboardInterrupt, Canceled):
            child.terminate()
            try:
                child.wait(10)
            except subprocess.TimeoutExpired:       # held by another program; should it start after all, it finds out (`late`)
                self.log('update: the new version does not end yet')
            raise

    HEAD = 'Updating the game', 'Your saves and settings stay as they are.'
    TESTED = 'An antivirus program may be testing the new version first. That can take some minutes; it goes on by itself.'

    def begin(self, command, env, until):
        """Starts it; again while Windows says "not now", as it does when an antivirus program holds it."""
        while True:
            try:
                return subprocess.Popen(command, env=env)
            except OSError as e:
                if getattr(e, 'winerror', None) not in setup_engine.game_code.START_AGAIN or time.monotonic() >= until:
                    raise
                self.wait_a_moment(f'Windows error {e.winerror}')

    def wait_a_moment(self, why):
        self.log(f'update: the new version is held back ({why}); again in a moment')
        for _ in range(20):
            if self.page:
                if self.page.canceled:
                    raise Canceled
                self.page.send('note', self.TESTED)
            time.sleep(0.1)

    def tend_page(self, child, state, asked):
        """Until the new version has a window of its own."""
        if not self.page or self.page.handed:
            return
        try:
            process = int(self.opened.read_text())
        except (OSError, ValueError):
            process = 0
        if process:
            self.page.hand_over(process)
            self.page.handed = True
        elif state and self.page.canceled:
            self.log('update: canceled while the new version was starting')
            raise Canceled
        elif time.monotonic() - asked > 10:
            self.page.send('note', self.TESTED)

    # ---- what the new version changes in the data folder ----

    def keep_before(self):
        place, part = self.place, self.before.with_name('before.part')
        remove_tree(part)
        remove_tree(self.before)
        needed = tree_size(place.memcards) + tree_size(place.settings_file.parent) + SPARE
        if shutil.disk_usage(place.data).free < needed:
            raise NotNow(f'There is not enough room: {needed / 1e6:.0f} MB are needed on the drive with\n{place.data}')
        held_files.make_folder(part)
        saves = self.saves.with_name(self.saves.name + '.part')
        remove_tree(saves)
        if place.memcards.is_dir():
            copy_whole(place.memcards, saves)
            remove_tree(self.saves)
            replace(saves, self.saves)
        copy_whole(place.settings_file.parent, part / 'config')
        if place.marker.is_file():
            copy_whole(place.marker, part / 'setup.json')
            made = [n for p in read_json(place.marker).get('parts', {}).values() for n in p.get('files', ())]
            step('keep the made files')
            for name in made:
                target = part / 'home' / name
                held_files.make_folder(target.parent)
                try:
                    held_files.patient(os.link, place.home / name, target)
                except OSError:        # a drive that knows no hard links
                    copy_whole(place.home / name, target)
        replace(part, self.before)

    def go_back(self, keep=False):
        """The old version's files in the data folder as they were. Can be stopped
        anywhere and begun again: state.json goes last."""
        place = self.place
        if self.before.is_dir():
            remove_tree(place.data / 'setup')       # what the new version was making
            marker = read_json(self.before / 'setup.json')
            for part in marker.get('parts', {}).values():
                for name, (size, sha256, *_) in part.get('files', {}).items():
                    kept, target = self.before / 'home' / name, place.home / name
                    if kept.is_file() and not (target.is_file() and (os.path.samefile(kept, target) or same(target, size, sha256))):
                        self.put_back(kept, target)
            # Without the mark of its program the old version also puts its own art and files back.
            if marker:
                save(place.marker, {k: v for k, v in marker.items() if k != 'program'})
            config = place.settings_file.parent
            for kept in sorted((self.before / 'config').rglob('*')):
                target = config / kept.relative_to(self.before / 'config')
                if kept.is_file() and (not target.is_file() or target.read_bytes() != kept.read_bytes()) and target.name != 'updates.txt':
                    self.put_back(kept, target)
        if not keep:
            self.way.drop()
        self.give_up()

    def put_back(self, kept, target):
        part = target.with_name(target.name + '.back')
        copy_whole(kept, part)
        replace(part, target)

    def give_up(self):
        """state.json goes last: stopped before that, this is done again."""
        unlink(self.note())
        for folder in (self.before.with_name('before.part'), self.before, self.saves.with_name(self.saves.name + '.part')):
            remove_tree(folder)
        for f in (self.problem, self.opened, self.opened.with_suffix('.part'), self.handed, self.proof, self.state):
            unlink(f)

    def finish(self):
        """The new version has the old one's place. The copy of the saves stays."""
        self.give_up()
        unlink(self.way.file)
        self.log('update: done')
