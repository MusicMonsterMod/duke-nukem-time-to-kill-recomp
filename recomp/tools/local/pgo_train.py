#!/usr/bin/env python3
"""D23AH: the PGO training route for an instrumented build (optimized_build.py).

Runs the instrumented executable offscreen through run.py (DNTTK_EXE) with a
private settings file and a temporary copy of a card directory; the player's
own settings, saves and cards are only read. From a savestate it enters every
level with the console's `level N` and plays the same route in each (stand, a
turn, a walk with turns, look up and down, a weapon burst), in first and third
person, a stop in a crowd of enemies and in the pause menu at 240 pictures a second
in both views, a pass with the Classic renderer, then a short Vanilla pass. The redraw governor's fallback is off
(DNTTK_REPLAY_FLOOR=0) so the redraw workers run, and are trained, although
the instrumented game is several times slower. Every launch ends with the
debug `quit`, so the game and its retiring redraw workers write their counts.

--release trains a release folder (D24I) in the same way, with a set-up data
folder (--data) that is used as it is, so give it a copy: --exe, the counting
game of build_program.sh, takes the place of the game in it. GCOV_PREFIX says
where the counts go.

--wine does that with a Windows release folder: the start program runs under Wine
in a window on $DISPLAY (Xvfb will do) and LLVM_PROFILE_FILE says where the counts
go, as a Windows path (Z:/...).
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
from debug_client import request  # noqa: E402
import player_profiles as profiles  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
LEVELS = '0 1 2 3 5 6 7 8 9 10 11 12 21 22 23 24 25 26 27 28 29'
PAUSED = 0x800be56a   # the open page of the pause menu, 0 in play
PLAYER = 0x800d7198
ROUTE = [('', 3), ('dx=4', 6), ('w', 3), ('w dx=4', 3), ('w dx=-4', 3), ('w shift', 2),
         ('dy=-4', 1.5), ('dy=4', 2), ('dy=-4', 1), ('mouse1', 3), ('', 1)]

# D24I: a big fight and the pause menu run code the walk hardly touches. Without them it
# was built with counts of a quiet street, and those two scenes were the slow ones.
CROWD = 24
KINDS = (26, 57, 50)          # enemies most levels hold
FIGHT = [('dx=2', 8), ('mouse1 dx=2', 4), ('w dx=-2', 3), ('dx=2', 5)]
PAUSE = 6

# Vanilla reads the pad only (D24N: the keys above left Duke standing there).
PAD = dict(up=0x0010, right=0x0020, down=0x0040, left=0x0080, r1=0x0800, cross=0x4000, square=0x8000)
PAD_ROUTE = [('', 3), ('right', 4), ('up', 3), ('up right', 3), ('up left', 3), ('up cross', 2),
             ('r1', 1.5), ('down', 2), ('square', 3), ('', 1)]


def staged(exe):
    """The runtime takes its overlay shard cache (native overlays, the geometry
    math shard) from the executable's own directory. Another build's executable
    runs from build-local under its own name, so every build shares the player
    build's cache and runs the same native code paths."""
    exe = Path(exe).resolve()
    home = ROOT / 'build-local'
    if exe.parent == home:
        return exe
    dst = home / f'{exe.name}.{exe.parent.name}'
    if not dst.is_file() or dst.stat().st_size != exe.stat().st_size or dst.stat().st_mtime < exe.stat().st_mtime:
        shutil.copy2(exe, dst)
    return dst


def drive(path):
    """A path of this computer as programs in Wine see it."""
    return 'Z:' + str(Path(path).resolve())


def into_release(exe, data):
    """The counting game in place of the one the setup linked, and in its record."""
    marker = data / 'home/setup.json'
    record = json.loads(marker.read_text())
    (name, entry), = record['parts']['game']['files'].items()
    (data / 'home' / name).unlink(missing_ok=True)
    shutil.copy2(exe, data / 'home' / name)
    st = (data / 'home' / name).stat()
    entry[:] = [st.st_size, hashlib.sha256(exe.read_bytes()).hexdigest(), st.st_mtime_ns]
    marker.write_text(json.dumps(record))


class Game:
    def __init__(self, exe, port, settings, cards, vanilla, log, extra_env=None, release=None, wine=False):
        self.port = port
        shown = drive if wine else str
        self.input = Path(settings).with_name('input')
        self.input.write_text('')
        env = {k: v for k, v in os.environ.items() if not k.startswith(('DNTTK_', 'PSX_'))}
        env.update(DNTTK_EXE='' if release else str(staged(exe)), SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy',
                   DNTTK_TEST_INPUT=shown(self.input), DNTTK_TEST_UNCAPTURED='1', **(extra_env or {}))
        if wine:
            del env['SDL_VIDEODRIVER']
        else:
            env.pop('DISPLAY', None)
        env.pop('WAYLAND_DISPLAY', None)
        start = [sys.executable, str(ROOT / 'tools/local/run.py')]
        if release:
            start = ['wine', 'start', '/wait', '/unix', str(release[0] / 'duke-ttk.exe')] if wine else [str(release[0] / 'duke-ttk')]
            env.pop('DNTTK_EXE')
            env['DNTTK_DATA_DIR'] = shown(release[1])
        args = [*start, '--settings-file', shown(settings),
                '--memcard-dir', shown(cards), '--debug-port', str(self.port)]
        if not wine:             # a Windows program has no terminal; its log is in --data
            args.append('--no-session-log')
        if vanilla:
            args.append('--vanilla')
        with socket.socket() as other:       # another game would get our commands
            if other.connect_ex(('127.0.0.1', port)) == 0:
                raise SystemExit(f'port {port} is in use')
        self.p = subprocess.Popen(args, cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT)
        for _ in range(1200):
            try:
                if self.call('frame').get('ok'):
                    return
            except Exception:
                pass
            if self.p.poll() is not None:
                raise SystemExit('the game exited during start-up')
            time.sleep(0.1)
        raise SystemExit('no debug port')

    def call(self, cmd, **kw):
        r = request(dict(cmd=cmd, **kw), self.port)
        if not r.get('ok'):
            raise RuntimeError(str(r)[:300])
        return r

    def u(self, addr, n=4):
        b = bytes.fromhex(self.call('read_ram', addr=hex(addr), len=n)['hex'])
        return int.from_bytes(b, 'little')

    def state(self):
        return dict(mode=self.u(0x800bcbb0, 2), phase=self.u(0x800ce1b0, 2), level=self.u(0x800be570),
                    end=self.u(0x800be55e, 1))

    def keys(self, k):
        self.input.write_text('play cheat=none act=none ' + k)

    def wait_frames(self, n, limit=120):
        t = self.call('frame')['frame'] + n
        end = time.monotonic() + limit
        while self.call('frame')['frame'] < t and time.monotonic() < end:
            time.sleep(0.05)

    def start(self, slots):
        """The first savestate that comes up in play; a game still starting up may
        drop the request. One saved with a page of our pause menu open stays
        paused for good in Vanilla, which has no such page, and travels nowhere."""
        for slot in slots:
            for _ in range(20):
                self.call('savestate', op='load', slot=slot)
                time.sleep(2)
                self.wait_frames(30)
                if self.state()['mode'] == 1:
                    break
            else:
                raise SystemExit('the savestate did not load')
            self.keys('')
            time.sleep(1)
            if not self.u(PAUSED, 2):
                return
            print(f'[train] slot {slot} is paused, trying the next one', flush=True)
        raise SystemExit('every savestate is paused')

    def enter(self, lv, limit=900):
        """`level N`, then wait until that level is in play (slow in this build)."""
        reply = self.call('console', line=f'level force #{lv}').get('reply', '')
        if 'Cannot travel' in reply:
            print('[train]', reply.strip().splitlines()[-1], flush=True)
            return None
        t = time.monotonic()
        left = False
        while time.monotonic() - t < limit:
            time.sleep(0.5)
            try:
                s = self.state()
            except Exception:
                continue
            if s['mode'] != 1 or s['phase'] != 2:
                left = True
            if left and s['mode'] == 1 and s['phase'] == 2 and s['level'] == lv and s['end'] == 1:
                return round(time.monotonic() - t, 1)
        return None

    def place(self):
        return [(self.u(PLAYER + 4 + 4 * i) + 2**31) % 2**32 - 2**31 for i in range(3)]

    def pad_route(self, scale):
        """True when Duke went somewhere."""
        before, far = self.place(), 0
        for names, secs in PAD_ROUTE:
            frames = int(secs * 60)
            self.call('press', buttons=0xFFFF ^ sum(PAD[n] for n in names.split()), frames=frames)
            self.wait_frames(frames, 120 * scale)
            now = self.place()
            far = max(far, abs(now[0] - before[0]), abs(now[2] - before[2]))
        return far > 200

    def route(self, scale):
        for k, secs in ROUTE:
            self.keys(k)
            time.sleep(secs * scale)
        self.keys('')

    def menu(self, wanted):
        """Open or close the pause menu; the counting game may need more than one press."""
        for _ in range(20):
            if bool(self.u(PAUSED, 2)) == wanted:
                return True
            self.input.write_text('esc')      # without 'play', which gives the mouse back to the game
            time.sleep(0.05 if not wanted else 0.3)      # held for longer, it closes the menu and opens it again
            self.input.write_text('')
            time.sleep(0.9)
        return False

    def crowd(self, scale):
        """A fight with many enemies, then the pause menu over it. True when both came about."""
        if 'off' in self.call('console', line='dnkroz').get('reply', '').lower():
            self.call('console', line='dnkroz')      # it was on already
        for i in range(CROWD):
            said = self.call('console', line=f'spawn enemy {KINDS[i % len(KINDS)]}').get('reply', '')
            time.sleep(0.2)
        for k, secs in FIGHT:
            self.keys(k)
            time.sleep(secs * scale)
        self.keys('')
        self.wait_frames(10)
        paused = self.menu(True)
        time.sleep(PAUSE * scale)
        print('[train] the last enemy:', said.strip().splitlines()[-1:], 'paused:', paused, flush=True)
        self.menu(False)
        self.wait_frames(30)
        return paused

    def quit(self):
        self.keys('')
        try:
            self.call('quit')
        except Exception:
            pass
        try:
            self.p.wait(180)  # the instrumented game writes its counts on the way out
        except subprocess.TimeoutExpired:
            print('[train] the game did not quit; its counts are lost', flush=True)
            self.p.terminate()
            self.p.wait(30)


def digest(paths):
    return {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths if p.is_file()}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--exe', type=Path, help='the instrumented executable')
    p.add_argument('--release', type=Path, help='run --exe in this release folder, with --data')
    p.add_argument('--data', type=Path, help='the set-up data folder for --release')
    p.add_argument('--wine', action='store_true', help='--release is one for Windows')
    p.add_argument('--alongside', action='store_true', help='run although another game is open')
    p.add_argument('--memcard-dir', type=Path, default=ROOT / 'saves/local-play',
                   help='cards and savestates to copy (read only); default the local play saves')
    p.add_argument('--start-slot', type=int, default=None, help='savestate slot to start from (default the first)')
    p.add_argument('--levels', default=LEVELS)
    p.add_argument('--views', default='first,third')
    p.add_argument('--crowd-levels', default='2 3', help="a fight and the pause menu at --crowd-rate, in each view; '' for no such pass")
    p.add_argument('--crowd-rate', default='240')
    p.add_argument('--classic-levels', default='0 3 10 22', help="Modernized with the Classic renderer; '' for no such pass")
    p.add_argument('--vanilla-levels', default='0 3 22', help="'' for no Vanilla pass")
    p.add_argument('--frame-rate', default='60')
    p.add_argument('--scale', type=float, default=2.0, help='route seconds multiplier (the build is slow)')
    p.add_argument('--port', type=int, default=9671)
    p.add_argument('--log', type=Path, default=None)
    a = p.parse_args()
    if not a.exe or bool(a.release) != bool(a.data):
        p.error('give --exe, and --release and --data together')
    if a.wine and not a.release:
        p.error('--wine needs --release')
    release = (a.release.resolve(), a.data.resolve()) if a.release else None
    a.exe = a.exe.resolve()
    if not a.exe.is_file():
        p.error(f'no executable {a.exe}')
    if release:
        into_release(a.exe, release[1])
    if not a.alongside and subprocess.run(['pgrep', '-x', 'Duke_Nukem__Tim'], capture_output=True).stdout:
        p.error('a game is running; close it first (debug quit on port 9123)')
    player = [x for x in a.memcard_dir.rglob('*') if x.is_file()] + [ROOT / 'config/player-profiles.json']
    before = digest(player)
    work = Path(tempfile.mkdtemp(prefix='ttk-pgo-'))
    log = (a.log or work / 'train.log').open('a')
    try:
        cards = work / 'cards'
        shutil.copytree(a.memcard_dir, cards)
        slots = sorted(cards.glob('openbios/*_slot[0-9][0-9].pst'))
        if not slots:
            p.error('no savestate in the card directory')
        slots = [a.start_slot] if a.start_slot is not None else [int(f.stem[-2:]) for f in slots]
        missed, empty = [], []
        src = ROOT / 'config/player-profiles.json'
        base = json.loads(src.read_text()) if src.is_file() else profiles.defaults()
        passes = [(False, v, a.levels) for v in a.views.split(',') if v]
        passes += [(False, f'{v} crowd', a.crowd_levels) for v in a.views.split(',') if v and a.crowd_levels.strip()]
        passes += [(False, 'classic', a.classic_levels)] if a.classic_levels.strip() else []
        passes += [(True, 'vanilla', a.vanilla_levels)] if a.vanilla_levels.strip() else []
        for vanilla, view, levels in passes:
            s = json.loads(json.dumps(base))
            crowd = view.endswith(' crowd')
            if not vanilla:
                c = s['profiles']['modernized']['controls']
                c['always_run'] = 'off'   # ROUTE walks on w and runs on w shift
                c['view'] = 'third' if view == 'classic' else view.split()[0]
                if view == 'classic':
                    c['world_renderer'] = 'classic'
                c['frame_rate'] = a.crowd_rate if crowd else a.frame_rate
            settings = work / f"profiles-{view.replace(' ', '-')}.json"
            settings.write_text(json.dumps(s))
            levels = [int(x) for x in levels.split()]
            t0 = time.monotonic()
            g = Game(a.exe, a.port, settings, cards, vanilla, log, dict(DNTTK_REPLAY_FLOOR='0'), release, a.wine)
            try:
                g.start(slots)
                good = 0
                for lv in levels:
                    took = g.enter(lv)
                    print(f'[train] {view} level {lv}:',
                          'arrived in %.0f s' % took if took is not None else 'did not arrive', flush=True)
                    if took is None:
                        missed.append(f'{view} {lv}')
                    elif vanilla and not g.pad_route(a.scale):
                        missed.append(f'{view} {lv} (Duke did not move)')
                    elif crowd and not g.crowd(a.scale):
                        missed.append(f'{view} {lv} (no pause menu)')
                    else:
                        good += 1
                        if not vanilla and not crowd:
                            g.route(a.scale)
                if levels and not good:
                    empty.append(view)
            finally:
                g.quit()
            print(f'[train] pass {view} done in {time.monotonic() - t0:.0f} s', flush=True)
    finally:
        log.close()
        shutil.rmtree(work, ignore_errors=True)
    if digest(player) != before:
        print('[train] PLAYER FILES CHANGED', flush=True)
        return 3
    print('[train] player files unchanged', flush=True)
    if missed:
        print('[train] not reached: ' + ', '.join(missed), flush=True)
    if empty:
        print('[train] NOTHING TRAINED IN: ' + ', '.join(empty), flush=True)
        return 4
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
