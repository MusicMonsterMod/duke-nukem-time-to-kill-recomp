#!/usr/bin/env python3
"""D24K: a whole first start of a finished release folder, as a player has it.
No release leaves the build computer without it.

    python3 recomp/tools/release/first_start.py RELEASE --disc FOLDER [--container IMAGE]

An empty data folder, the start program, the setup from the disc, a level in
play, a save, quit; then a second start, which must not set anything up again,
the save loaded, quit. Offscreen, with its own port and folders; the disc folder
is only read. With --container the release runs in that podman image, read-only
and in a folder with a space in its name: use a plain system without developer
tools. An AppImage there has the disc in `game` beside it, as a player has it.
With --wine RELEASE is an unpacked Windows download and runs under this computer's
Wine, in a prefix of its own, with a window on the desktop.

--vanilla adds a third, short start in the original's profile: a level, a save loaded,
20 seconds of play, quit. It is all the release checks of Vanilla.

Exit code 0 and `PASSED` at the end, or the step that failed and the last lines
of the logs. The setup takes a few minutes, the rest about two.
"""
import argparse
import os
from pathlib import Path
import shutil
import signal
import socket
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'local'))
import atlas  # noqa: E402
import level_atlas  # noqa: E402

LEVEL = 3
WALK = 900       # units; a room cell is 1024
INSIDE = '/opt/My Games/Duke'     # the release folder in a container
INSIDE_FILE = '/opt/My Games/Duke.AppImage'


class Failed(Exception):
    pass


def setup_failure(log):
    """What the setup's log says when it gave up, or ''. The reason stands above the first traceback."""
    text = log.read_text(errors='replace') if log.is_file() else ''
    for page in ('page: Files of this program are missing', 'page: Another program blocks the setup'):
        if page in text:
            return f'{page[6:]} ({log})'
    if 'page: The setup did not work' not in text:
        return ''
    reason = text.rpartition(' setup: ')[2].partition('Traceback')[0].split('\n')
    return f'the setup did not work: {" ".join(line.strip() for line in reason if line.strip())} ({log})'


class Start(atlas.Game):
    """One start of the release's own start program."""
    def __init__(self, a, data, number, *more):     # not atlas.Game's: that one starts run.py
        self.port, self.input, self.number, self.prefix = a.port, data / 'input', number, data if a.wine else None
        self.input.write_text('')
        self.name = f'ttk-first-start-{os.getpid()}-{number}' if a.container else None
        with socket.socket() as s:
            if s.connect_ex(('127.0.0.1', a.port)) == 0:
                raise Failed(f'port {a.port} is in use')
        limit = ['taskset', '-c', f'0-{a.threads - 1}'] if a.threads else []
        test = dict(SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy', DNTTK_TEST_UNCAPTURED='1', DNTTK_TEST_EDGES='1')     # keys as a keyboard's: one a menu used up stays up
        if a.container:
            user = ['--userns', 'keep-id', '--user', str(os.getuid())]
            command = ['podman', 'run', '--rm', '--name', self.name, *user, '--network', 'host']     # the debug port
            folder = a.release.is_dir()
            place, disc = (INSIDE, f'{INSIDE}/game') if folder else (INSIDE_FILE, str(Path(INSIDE_FILE).parent / 'game'))
            command += ['-v', f'{a.release}:{place}:ro', '-v', f'{a.disc}:{disc}:ro', '-v', f'{data}:/data',
                        '-e', 'HOME=/data', '-e', 'XDG_DATA_HOME=/data', '-e', 'DNTTK_TEST_INPUT=/data/input']
            for k, v in test.items():
                command += ['-e', f'{k}={v}']
            command += [a.container, *limit, f'{INSIDE}/duke-ttk' if folder else INSIDE_FILE]
            env = None
        elif a.wine:       # SDL's offscreen driver needs EGL, which Wine has not: a real window
            env = wine_environment(data)
            env.update(DNTTK_DATA_DIR=f'Z:{data}/duke-ttk-recomp', DNTTK_TEST_INPUT=f'Z:{self.input}', DNTTK_TEST_UNCAPTURED='1', DNTTK_TEST_EDGES='1', SDL_AUDIODRIVER='dummy')
            command = [*limit, 'wine', 'start', '/wait', '/unix', str(a.start)]
        else:
            env = {k: v for k, v in os.environ.items() if not k.startswith(('DNTTK_', 'PSX_')) and k not in ('DISPLAY', 'WAYLAND_DISPLAY')}
            env.update(test, XDG_DATA_HOME=str(data), DNTTK_TEST_INPUT=str(self.input))
            command = [*limit, str(a.start)]
        self.output = data / f'start{number}.log'
        with self.output.open('w') as log:
            self.p = subprocess.Popen([*command, '--debug-port', str(a.port), *more], env=env, stdin=subprocess.DEVNULL, stdout=log,
                                      stderr=subprocess.STDOUT, start_new_session=True)

    def wait_port(self, limit):
        end = time.monotonic() + limit
        while time.monotonic() < end:
            if stopped := setup_failure(self.input.parent / 'duke-ttk-recomp/logs/setup.log'):
                raise Failed(stopped)         # the setup's page waits for a person
            if self.p.poll() is not None:
                raise Failed(f'the program ended with {self.p.returncode} before the game was there')
            try:
                if self.call('frame').get('ok'):
                    return
            except (OSError, RuntimeError, ValueError):
                pass
            time.sleep(0.2)
        raise Failed(f'no game after {limit} s')

    def place(self):
        """Across the floor: the height drifts while Duke stands."""
        return [self.u(level_atlas.PLAYER + o) for o in (4, 12)]

    def away(self, place):
        return max(abs(((x - y + 2**31) % 2**32) - 2**31) for x, y in zip(self.place(), place))

    def enter(self):
        self.keys('enter')
        time.sleep(0.6)
        self.keys('')

    def leave(self):
        """Quit as the menu does; the whole program must end by itself."""
        try:
            self.call('quit')
        except (OSError, ValueError, RuntimeError):
            pass
        try:
            code = self.p.wait(40)
        except subprocess.TimeoutExpired:
            raise Failed('the program did not end after quit') from None
        if code:
            raise Failed(f'the program ended with {code}')

    def kill(self):
        if self.p.poll() is None:
            if self.name:
                subprocess.run(['podman', 'kill', self.name], capture_output=True)
            else:
                os.killpg(self.p.pid, signal.SIGKILL)     # our own session: nothing else is in it
            self.p.wait()
        if self.prefix:        # Wine's own processes of this prefix, and the game with them
            subprocess.run(['wineserver', '-k'], env=wine_environment(self.prefix), capture_output=True)


def wine_environment(data):
    env = {k: v for k, v in os.environ.items() if not k.startswith(('DNTTK_', 'PSX_', 'SDL_', 'WINE', 'LD_')) and k != 'WAYLAND_DISPLAY'}
    return dict(env, WINEPREFIX=str(data / 'prefix'), WINEDEBUG='-all', WINEDLLOVERRIDES='winemenubuilder.exe=d')


def run(a, data):
    home = data / 'duke-ttk-recomp'
    log = home / 'logs/setup.log'
    began = time.monotonic()

    def say(text):
        print(f'{time.monotonic() - began:6.0f} s  {text}', flush=True)

    game = Start(a, data, 1)
    try:
        game.wait_port(a.limit)
        text = log.read_text(errors='replace')
        if 'setup: in place' not in text:
            raise Failed('the setup did not finish')
        say('set up from the disc; the game is open')
        game.boot(a.patience)
        game.go_level(LEVEL, a.patience)
        game.settle(60)
        say(f'level {LEVEL} in play')
        before = game.place()
        game.keys('play w')           # Modernized walks with W
        end = time.monotonic() + a.patience
        while game.away(before) < WALK:
            if time.monotonic() > end:
                raise Failed('the player did not move')
            time.sleep(0.1)
        game.keys('play')
        game.settle(60, a.patience)
        saved = game.place()
        game.console('quicksave')     # the first one opens SAVE GAME
        for _ in range(6):
            time.sleep(3)
            if list((home / 'saves').glob('*/*slot*')):
                break
            game.enter()
        else:
            raise Failed('there is no save file')
        time.sleep(1)
        game.leave()
        say('moved, saved, quit')
    finally:
        game.kill()
    if (home / 'running').exists():
        raise Failed('the start left its crash mark')

    done = log.stat().st_size
    game = Start(a, data, 2)
    try:
        game.wait_port(a.patience)
        with log.open(errors='replace') as f:
            f.seek(done)
            again = [line for line in f if ' setup: ' in line]
        if again:
            raise Failed(f'the second start set something up again: {again[0].strip()}')
        say('second start, no setup')
        game.boot(a.patience)
        game.console('quickload')
        end = time.monotonic() + a.patience
        while time.monotonic() < end:
            time.sleep(3)
            if game.state()['level'] == LEVEL and game.in_play():
                break
            game.enter()              # LOAD GAME, and its question
        else:
            raise Failed('the save did not load')
        found = game.away(saved)
        if found > WALK / 3:          # the start of the level is farther away than that
            raise Failed(f'loaded, but not where it was saved: {found} away')
        game.settle(60, a.patience)
        found = game.place()
        game.keys('play w')
        end = time.monotonic() + a.patience
        while game.away(found) < WALK / 3:
            if time.monotonic() > end:
                raise Failed('the save loaded, but the player did not move')
            time.sleep(0.1)
        game.keys('play')
        say('save loaded, same place, moved')
        game.leave()
        say('quit')
    finally:
        game.kill()
    if getattr(a, 'vanilla', False):        # check_flatpak.py has its own list of options
        vanilla(a, data, say)


def vanilla(a, data, say):
    game = Start(a, data, 3, '--vanilla')
    try:
        game.wait_port(a.patience)
        game.boot(a.patience)
        level = game.state()['level']
        for op in ('save', 'load'):
            before = game.call('savestate_status')['generation']
            game.call('savestate', op=op, slot=11)       # no slot a player sees
            end = time.monotonic() + 60
            while (s := game.call('savestate_status'))['generation'] == before or s['pending']:
                if time.monotonic() > end:
                    raise Failed(f'Vanilla: {op} gave no answer')
                time.sleep(0.1)
            if not s['last_ok']:
                raise Failed(f'Vanilla: {op} failed')
            game.settle(30, a.patience)
        first, began = game.call('frame')['frame'], time.monotonic()
        time.sleep(20)
        rate = (game.call('frame')['frame'] - first) / (time.monotonic() - began)
        if rate < 20 or not game.in_play() or game.state()['level'] != level:
            raise Failed(f'Vanilla did not go on after the load ({rate:.0f} updates a second)')
        game.leave()
        say('Vanilla: a level, a save loaded, 20 seconds, quit')
    finally:
        game.kill()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('release', type=Path, help='the finished release folder, or the start file of a package (AppImage)')
    p.add_argument('--disc', type=Path, required=True, help='a folder with the disc image')
    p.add_argument('--container', help='a podman image to run in')
    p.add_argument('--wine', action='store_true', help='RELEASE is the Windows folder: run it under Wine')
    p.add_argument('--vanilla', action='store_true', help='and a short start in Vanilla')
    p.add_argument('--port', type=int, default=9540)
    p.add_argument('--limit', type=int, default=1500, help='seconds for the setup')
    p.add_argument('--patience', type=int, default=400, help='seconds for each step after it; a container draws without the graphics card')
    p.add_argument('--threads', type=int, default=0, help='use only this many processor threads (Linux)')
    p.add_argument('--data', type=Path, help='keep the data folder here (must not exist)')
    a = p.parse_args()
    a.release, a.disc = a.release.resolve(), a.disc.resolve()
    a.start = a.release / ('duke-ttk.exe' if a.wine else 'duke-ttk') if a.release.is_dir() else a.release
    if not a.start.is_file():
        p.error(f'no start program {a.start}')
    if a.data and a.data.exists():
        p.error(f'{a.data} exists')
    data = a.data.resolve() if a.data else Path(tempfile.mkdtemp(prefix='ttk-first-start-'))
    data.mkdir(parents=True, exist_ok=True)
    if not a.container:       # the disc as the player's own choice: the release folder stays untouched
        (data / 'duke-ttk-recomp').mkdir()
        (data / 'duke-ttk-recomp/game').symlink_to(a.disc)
    try:
        run(a, data)
    except (Failed, SystemExit, RuntimeError, OSError, ValueError) as e:
        print(f'FAILED: {e}')
        for f in [data / 'duke-ttk-recomp/logs/setup.log', *sorted(data.glob('start*.log'))]:
            if f.is_file():
                print(f'--- {f.name}\n' + '\n'.join(f.read_text(errors='replace').splitlines()[-12:]))
        print(f'The data folder is kept: {data}')
        return 1
    if not a.data:
        shutil.rmtree(data)
    print('PASSED')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
