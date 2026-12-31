#!/usr/bin/env python3
"""D24K: the release's launcher, run by the packed Python (the player only sees
the program). It sets the game up on the first start (setup_engine.py) and then
does what run.py does for a developer: the settings profile, saving what the
session changed, the measured graphics grade and the session log.

Program files are read-only: `app/` beside the start program, laid out like the
source tree's recomp/ folder. Everything written goes to the data folder:

    config/   settings profile, the GPU measurement, the last disc
    saves/    memory cards and saves
    home/     what the runtime keeps "beside the executable" (PSX_HOME_DIR):
              the game itself, disc packs, caches, key and pad files
    logs/     session and setup logs
    config-before/  the settings that SET UP AGAIN put aside
    setup/    an unfinished setup, removed when done
    update/, saves-before-update/  D24V, updater.py
    running   there while the game runs: left behind, the next start checks more
"""
import datetime
import filecmp
import os
from pathlib import Path
import platform
import signal
import subprocess
import sys
import traceback

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import held_files  # noqa: E402
import run  # noqa: E402
import setup_engine  # noqa: E402
import updater  # noqa: E402

NAME = 'duke-ttk-recomp'
APP = HERE.parents[1]
EXE = '.exe' if os.name == 'nt' else ''
PROGRAM = setup_engine.GAME    # as shipped: everything but the game code (the setup's windows)
GAME_CODE_EXIT = 78   # psx_game_code.h: the program wants a new setup
# Our own art and files, copied beside the packs made from the disc.
RESOURCES = ('assets', 'atlas', 'bios', 'lights', 'mods', 'streamer')


def data_folder(environ=os.environ):
    if environ.get('DNTTK_DATA_DIR'):
        return Path(environ['DNTTK_DATA_DIR'])
    if os.name == 'nt':
        return Path(environ.get('LOCALAPPDATA') or Path.home() / 'AppData/Local') / NAME
    if sys.platform == 'darwin':
        return Path.home() / 'Library/Application Support' / NAME
    base = environ.get('XDG_DATA_HOME')
    return (Path(base) if base and os.path.isabs(base) else Path.home() / '.local/share') / NAME


def download_folder(environ=os.environ):
    """The folder the player sees the download in: beside the AppImage file, or
    beside the start program. None inside a Flatpak, which has no such folder."""
    if Path('/.flatpak-info').is_file():
        return None
    image = own_appimage(environ)
    return image.parent if image else APP.parent


def own_appimage(environ=os.environ):
    """The AppImage file we run from, or None."""
    # Another program's AppImage may have started us: ours has us inside $APPDIR.
    if environ.get('APPIMAGE') and environ.get('APPDIR') and APP.is_relative_to(Path(environ['APPDIR']).resolve()):
        return Path(environ['APPIMAGE']).resolve()
    return None


TOOL_VARIABLES = ('HOME', 'USER', 'LANG', 'PATH', 'SYSTEMROOT', 'SYSTEMDRIVE', 'WINDIR', 'COMSPEC', 'PATHEXT', 'USERPROFILE',
                  'LOCALAPPDATA', 'APPDATA', 'PROGRAMDATA', 'NUMBER_OF_PROCESSORS', 'PROCESSOR_ARCHITECTURE')


def writable_tree(folder):
    """A read-only program folder leaves its modes on copies; ours must be removable."""
    for path in [folder, *(p for p in folder.rglob('*') if p.is_dir() and not p.is_symlink())]:
        os.chmod(path, 0o755)


def remove_tree(folder):
    if folder.is_dir():
        writable_tree(folder)
        held_files.remove_tree(folder)


class Release(run.Place):
    missing = 'The program is incomplete; please download it again.'

    update = None      # updater.Update

    def __init__(self):
        self.app, self.data = APP, data_folder()
        self.home = self.data / 'home'
        self.marker = self.home / 'setup.json'
        self.settings_file = self.data / 'config/player-profiles.json'
        self.gpu_cache = self.data / 'config/gpu-probe.json'
        self.disc_file = self.data / 'config/disc.json'
        self.memcards = self.data / 'saves'
        self.logs = self.cwd = self.data / 'logs'
        self.log_file = self.logs / 'setup.log'
        folder = download_folder()
        self.game_folder = folder / 'game' if folder else None
        # A new version on trial has another name for now (updater.py).
        self.appimage = own_appimage()
        if self.appimage and os.environ.get(updater.OFFICIAL):
            self.appimage = Path(os.environ[updater.OFFICIAL])
        self.program = APP / PROGRAM
        self.recompiler = APP / ('psxrecomp-game' + EXE)
        # Linux: GCC. Windows: clang from llvm-mingw, whose program carries its version.
        self.gcc = next(iter(sorted((APP / 'toolchain/bin').glob('clang*.exe'))), APP / ('toolchain/bin/gcc' + EXE))
        self.version = (APP / 'VERSION').read_text().strip()
        self.build = (APP / 'BUILD').read_text().strip()
        self.disc_path = None
        self.running = self.data / 'running'
        self.lock = None
        self.update = None
        self.debug = False
        self.window = None      # the setup window, open until the game's is there (Windows)

    def key(self):
        return (APP / 'game-code-key').read_text().strip()

    def part_keys(self):
        return setup_engine.read_json(APP / 'parts.json')

    def clean_environment(self):
        env = os.environ.copy()
        # The package's own variables mean nothing to the programs in it. The
        # runtime would take $APPIMAGE's folder for its home.
        for name in ('APPIMAGE', 'APPDIR', 'ARGV0', 'PYTHONHOME', 'PYTHONPATH'):
            env.pop(name, None)
        return env

    def tool_environment(self):
        # Nothing of an installed compiler: only the variables a program needs to start.
        env = {k: v for k, v in os.environ.items() if k.upper() in TOOL_VARIABLES}
        if os.name != 'nt':      # clang finds its headers beside itself
            env['C_INCLUDE_PATH'] = str(APP / 'toolchain/include')
        env['TMPDIR'] = env['TMP'] = env['TEMP'] = str(self.data / 'setup')
        env['LC_ALL'] = 'C'
        return env

    def window_environment(self):
        env = self.clean_environment()
        env['PSX_HOME_DIR'] = str(APP)   # the icon
        if setup_engine.HANDS_OVER and self.update and self.update.trying():
            env['DNTTK_TAKE_FOCUS'] = '1'     # from the old version's page
        return env

    def refresh_resources(self):
        """Our own read-only files into the runtime's home folder. Each folder is
        made beside the old one and swapped; stopped anywhere, the next call
        finishes it and the player's files in mods/ stay."""
        self.home.mkdir(parents=True, exist_ok=True)
        for name in RESOURCES:
            part, target, old = (self.home / (name + end) for end in ('.new', '', '.old'))
            if old.is_dir() and not target.is_dir():
                replace(old, target)
            remove_tree(part)
            held_files.copy_tree(APP / 'resources' / name, part)
            writable_tree(part)
            if name == 'mods' and target.is_dir():      # the player's switches and packages stay
                for kept in target.iterdir():
                    if not (part / kept.name).exists():
                        if kept.is_dir():
                            held_files.copy_tree(kept, part / kept.name, held_files.copy_kept)
                        else:
                            held_files.copy_kept(kept, part / kept.name)
            remove_tree(old)
            if target.is_dir():
                replace(target, old)
            replace(part, target)
            remove_tree(old)
        for f in (APP / 'resources').iterdir():
            if f.is_file():
                held_files.copy(f, self.home / f.name)
        held_files.copy(APP / setup_engine.CONFIG, self.home / setup_engine.CONFIG)

    def resources_intact(self):
        for f in (APP / 'resources').rglob('*'):
            name = f.relative_to(APP / 'resources')
            if f.is_file() and name.parts[0] != 'mods' and not same_file(f, self.home / name):
                return False
        return same_file(APP / setup_engine.CONFIG, self.home / setup_engine.CONFIG)

    def lock_again(self):
        self.lock = OneAtATime(self.data / 'setup.lock')
        return self.lock.held

    # What run.main asks of a place.
    def begin(self):
        pass

    def exe(self):
        return self.home / setup_engine.GAME

    def about(self):
        return [f'version {self.version}, build {self.build}, {platform.platform()}, {platform.machine()}, {os.cpu_count()} threads']

    def describe(self, exe):
        return f'Duke Nukem: Time to Kill - Recompiled {self.version}'

    def disc(self):
        return self.disc_path

    def game_config(self):
        return self.home / setup_engine.CONFIG

    def prepare(self, p):
        return 0

    def inherited(self):
        """The lock, for the game to hold as well."""
        if not self.lock:
            return {}
        if os.name == 'nt':
            return {'startupinfo': subprocess.STARTUPINFO(lpAttributeList={'handle_list': [self.lock.handle()]})}
        return {'pass_fds': (self.lock.file.fileno(),)}

    def started(self, game):
        if self.window:
            self.window.hand_over(game.pid)
        if self.update:
            self.update.started(game)

    def call(self, command, env):
        if not self.window:
            return super().call(command, env)
        game_code = setup_engine.game_code
        with game_code.start_patiently(lambda: subprocess.Popen(command, cwd=self.cwd, env=env, **self.inherited()),
                                       'the game', game_code.Children.log) as game:
            self.started(game)
            return game.wait()

    def end_window(self):
        if self.window:
            self.window.close()
            self.window = None

    def environment(self, env):
        env.pop('DNTTK_TAKE_FOCUS', None)
        if self.window or setup_engine.HANDS_OVER and self.update and self.update.trying():
            env['DNTTK_TAKE_FOCUS'] = '1'
        for name in ('APPIMAGE', 'APPDIR', 'ARGV0', 'PYTHONHOME', 'PYTHONPATH'):
            env.pop(name, None)
        env['PSX_HOME_DIR'] = str(self.home)
        # D24V: which version this is, and where the update check keeps its notes.
        # Flatpak: the shop updates it; the game never asks.
        for name in ('DNTTK_GAME_VERSION', 'DNTTK_UPDATE_DIR'):
            env.pop(name, None)
        if not Path('/.flatpak-info').is_file():
            env['DNTTK_GAME_VERSION'] = self.version
            env['DNTTK_UPDATE_DIR'] = str(self.data / 'config')
        if getattr(self, 'update', None):
            self.update.environment(env)
        if not self.debug:
            env['PSX_NO_DEBUG_SERVER'] = '1'   # no open port on a player's computer


replace, unlink = held_files.replace, held_files.unlink


def same_file(a, b):
    try:
        return filecmp.cmp(a, b, shallow=False)
    except OSError:
        return False


class Log:
    def __init__(self, path):
        path.parent.mkdir(parents=True, exist_ok=True)
        if path.is_file() and path.stat().st_size > 2_000_000:
            replace(path, path.with_suffix('.old.log'))
        self.file = held_files.patient(lambda: path.open('a', encoding='utf-8', errors='replace'))

    def __call__(self, text):
        try:
            self.file.write(f'{datetime.datetime.now():%Y-%m-%d %H:%M:%S} {text}\n')
            self.file.flush()
        except OSError:
            pass   # a full disk must not hide the real message


class OneAtATime:
    """One setup or one game on a data folder: held from the start of the launcher
    to the end of the game (the game holds it too, should the launcher be killed)."""
    def __init__(self, path):
        path.parent.mkdir(parents=True, exist_ok=True)
        self.file, self.held = None, False
        if os.name == 'nt':
            self.file = open_alone(path)
            self.held = self.file is not None
            return
        self.file = path.open('a+b')
        try:
            import fcntl
            fcntl.flock(self.file, fcntl.LOCK_EX | fcntl.LOCK_NB)
            self.held = True
        except OSError:
            pass

    def handle(self):
        import msvcrt
        return msvcrt.get_osfhandle(self.file.fileno())

    def release(self):
        if self.file:
            self.file.close()


def open_alone(path):
    """Windows: a file nobody else can open while this process or one that inherited
    it has it open. A byte lock would end with this process. None: it is open."""
    import ctypes
    import msvcrt
    import time
    from ctypes import wintypes

    class Security(ctypes.Structure):
        _fields_ = [('length', wintypes.DWORD), ('descriptor', ctypes.c_void_p), ('inherit', wintypes.BOOL)]
    create = ctypes.WinDLL('kernel32', use_last_error=True).CreateFileW
    create.restype = wintypes.HANDLE
    create.argtypes = (wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE)
    security = Security(ctypes.sizeof(Security), None, True)
    for attempt in range(20):      # an antivirus program may look at the file for a moment
        # read and write, shared with nobody, made when it is not there
        handle = create(str(path), 0xC0000000, 0, ctypes.byref(security), 4, 0x80, None)
        if handle != wintypes.HANDLE(-1).value:
            return os.fdopen(msvcrt.open_osfhandle(handle, os.O_RDWR), 'r+b')
        if ctypes.get_last_error() != 32:      # sharing violation
            raise ctypes.WinError(ctypes.get_last_error())
        time.sleep(0.1)
    return None


QUIT = ('quit=QUIT',)
# Without a setting few computers have, a path in Windows has at most 259 characters.
LONGEST, IN_APP, IN_DATA = 259, 100, 125     # and the longest names below app/ and the data folder


def too_long(app, data):
    if os.name != 'nt':
        return None
    return app.parent if len(str(app)) + IN_APP > LONGEST else data if len(str(data)) + IN_DATA > LONGEST else None


AGAIN = '--setup-again'
KEPT_AT_HOME = ('mods', 'media')     # the player's own files there


def set_up_again(place, log):
    """D24AA: everything the program made is made again, and the settings start
    fresh. Saves and logs are not touched. The marker goes first: stopped
    anywhere after that, the next start makes the rest."""
    log('setup: everything again, asked for by the player')
    if getattr(place, 'window', None):     # the page that asked is still up
        place.window.step('Getting ready')
    unlink(place.marker)
    if place.home.is_dir():
        for path in place.home.iterdir():
            if path.name not in KEPT_AT_HOME:
                remove_tree(path) if path.is_dir() and not path.is_symlink() else unlink(path)
    remove_tree(place.data / 'setup')
    old = [p for p in place.disc_file.parent.iterdir() if p != place.disc_file] if place.disc_file.parent.is_dir() else []
    if old:
        aside = place.data / 'config-before'
        remove_tree(aside)
        held_files.make_folder(aside)
        for path in old:
            replace(path, aside / path.name)


def ask_again(place, log):
    """The page before it. True: do it."""
    return show(place, log, 'Set the game up again?', 'Everything is made again from your disc, as at the first start, and all settings go back to the '
                'defaults. Your saves are kept.\n\nThis can help when the game stays black, stops or runs far too slowly after an update.',
                ('again=SET UP AGAIN', 'quit=CANCEL'), keep='again') == 'again'


def show(place, log, title, body, buttons=QUIT, keep=None):
    """Shows a page. After the answer `keep` the window stays for the page or the
    setup that follows: Windows gives a second window of ours no keyboard once
    the first one has closed."""
    if place.update and place.update.fails(title, body):
        return 'quit'
    window, place.window = getattr(place, 'window', None) or setup_engine.Window(place.program, place.window_environment(), log), None
    answer = None
    try:
        answer = window.ask(setup_engine.Problem(title, body, buttons))[1]
        return answer
    finally:
        if keep and answer == keep and window.child:
            place.window = window
        else:
            window.close()


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    place, log = Release(), lambda text: None
    try:
        place.update = updater.Update(place, log)
        if place.update.late():
            return 1
        if os.name != 'nt' and any(c in str(APP) for c in ':%\\'):
            show(place, log, 'Please rename the folder', f'The compiler cannot work in a folder with : % or \\ in its name:\n{APP.parent}')
            return 1
        far = too_long(APP, place.data)
        if far:
            show(place, log, 'Please use a shorter folder', 'Windows cannot open files whose folder names are this long together:\n'
                 f'{far}\n\nPlease move the game to a folder near the top of the drive, such as C:\\Games\\Duke.')
            return 1
        try:
            place.logs.mkdir(parents=True, exist_ok=True)
            log = place.update.log = Log(place.log_file)
            place.lock = OneAtATime(place.data / 'setup.lock')
        except OSError as e:
            if place.update.trying():       # an antivirus program is still testing this version: the old one starts it again
                return updater.HELD if isinstance(e, (FileExistsError, PermissionError)) else 1
            if isinstance(e, FileExistsError):
                problem = setup_engine.not_opened(place.data)
                show(place, lambda text: None, problem.title, problem.body)
                return 1
            show(place, lambda text: None, 'Files cannot be saved here', f'The game needs this folder:\n{place.data}\n\n{e.strerror}.\n\n'
                 'Please make it writable, or make room on its drive.')
            return 1
        if not place.lock.held:
            if place.update.trying():
                return updater.HELD
            show(place, log, 'The game is already running', 'It is open, or being set up, in another window. Close that one first.')
            return 1
        try:
            code = place.update.resume(argv)
            return play(argv, place, log) if code is None else code
        finally:
            place.lock.release()
    except KeyboardInterrupt:
        return 130
    except Exception as e:
        log(traceback.format_exc())
        kind = setup_engine.game_code.refused_by(e)
        if kind:
            page = setup_engine.blocked(kind, place)
            show(place, log, page.title, page.body)
            return 1
        show(place, log, 'Something went wrong', f'{type(e).__name__}: {e}\n\nPlease start the game again. If this page comes back, '
             f'the details are in\n{place.log_file}')
        return 1


def opengl_missing(place):
    """Asked before a setup of minutes. Windows and macOS always have it."""
    if os.name == 'nt' or sys.platform == 'darwin':
        return False
    try:
        return subprocess.run([str(place.program), '--check-opengl'], env=place.window_environment(), stdin=subprocess.DEVNULL,
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60).returncode == 1
    except (OSError, subprocess.TimeoutExpired):
        return False    # another problem, with a message of its own


def play(argv, place, log):
    def stop(number, frame):       # logging out ends a setup and its compilers too
        ended = KeyboardInterrupt()
        ended.end_game = True
        raise ended
    for name in ('SIGTERM', 'SIGHUP'):
        if hasattr(signal, name):
            signal.signal(getattr(signal, name), stop)
    tools = setup_engine.game_code.Children
    left = tools.end_leftovers(place.data / 'tools.list', APP)
    if left:
        log(f'setup: ended {left} compilers of a setup that was killed')
    tools.keep(place.data / 'tools.list')
    if AGAIN in argv:
        argv = [a for a in argv if a != AGAIN]
        if not ask_again(place, log):
            return 0
        set_up_again(place, log)
    place.debug = any(a.split('=')[0] == '--debug-port' for a in argv)
    if opengl_missing(place):
        show(place, log, 'OpenGL is missing', 'The game draws with OpenGL, and this system has no libGL.so.1. Please install it and start again.\n\n'
             'Debian, Ubuntu, Mint: libgl1\nFedora, openSUSE: libglvnd-glx, libglvnd\nArch: libglvnd')
        return 1
    status = 1
    for attempt in range(2):
        try:
            place.disc_path = setup_engine.ensure(place, log, again=attempt > 0, careful=place.running.exists())
        except setup_engine.Stop as stop:
            return stop.code
        held_files.patient(place.running.touch)
        try:
            try:
                if place.update:
                    place.update.be_patient()
                status = run.main(argv, place)
            finally:
                place.end_window()
        except OSError as e:        # allowed at the setup, refused now: Windows changed its mind or a setting was changed
            kind = setup_engine.game_code.refused_by(e)
            if not kind:
                raise
            log(f'Windows refused the game: {e}')
            unlink(place.running)
            page = setup_engine.blocked(kind, place)
            if show(place, log, page.title, page.body, page.buttons) != 'retry':
                return 1
            return play(argv, place, log)
        except SystemExit as e:
            if e.code in (0, None):
                unlink(place.running)
                return 0
            show(place, log, 'The game could not start', f'Its settings may be damaged:\n{place.settings_file}\n\nRename that file to start with new settings.')
            return 1
        if status == 0:
            unlink(place.running)
        if status != GAME_CODE_EXIT:
            break
        log('the program asks for a new setup')
    if place.update and place.update.asked(status):
        code = place.update.install(argv, lambda title, body: show(place, log, title, body, ('ok=PLAY',), keep='ok'))
        return play(argv, place, log) if code is None else code
    if status == GAME_CODE_EXIT:
        show(place, log, 'The game could not start', f'Its code cannot be loaded on this computer. The details are in\n{place.logs}')
    elif status > 0 or (status < 0 and -status in CRASHES):
        log(f'the game ended with {status}')
        page = f'Your saves are kept. Please start it again.\n\nIf this happens every time, SET UP AGAIN may help.\n\nThe details are in\n{place.logs}'
        if show(place, log, 'The game stopped by itself', page, ('quit=CLOSE', 'again=SET UP AGAIN'), keep='again') == 'again' and ask_again(place, log):
            set_up_again(place, log)
            return play(argv, place, log)
    return status


CRASHES = {getattr(signal, n) for n in ('SIGSEGV', 'SIGBUS', 'SIGABRT', 'SIGILL', 'SIGFPE') if hasattr(signal, n)}


if __name__ == '__main__':
    raise SystemExit(main())
