#!/usr/bin/env python3
"""Release merge gate (documentation/704, section "Merge gate"): two builds, row by row.

A build is one word:
  mono:EXE[@TREE]        a single program; TREE is the recomp/ folder whose run.py,
                         packs and shard cache it uses (default: this one)
  split:RELEASE:DATA     a release folder and its set-up data folder (copied, never written)
  ...+FAULT              the same build with a known fault (fault.so in the work folder), for the self-test

  setup   RELEASE --name N        first start of a release folder in a private copy; prints its split: word
  try     BUILD --name N          one short run: start, level, saved scene, clean close (no speed)
  scenes  BASE                    make the scene savestates and the memory card save with the baseline (once)
  speed   BASE CAND --name N [--rate 60|240] [--vanilla] [--more]
                                  load, picture rate, late and worst frames: pairs in the same seconds
  picture BASE CAND --name N      Vanilla and Modernized memory, video memory and pictures, frame for frame
  redraw  BASE CAND --name N      the build's own exactness checks at 240 (needs PSX_RW_*_VERIFY in the build)
  saves   BASE CAND --name N      baseline savestates and card in the candidate, and back
  soak    BUILD --name N --base raw/soak-base/soak.json
                                  level changes, loads, saves, spawned enemies, menus, movies, rate changes
  judge   raw/N/speed-240.json | raw/N      the verdict again from kept data (a folder: pictures)

The last line of every command is ROW PASS, ROW NOT SHOWN (more pairs: speed --more) or ROW FAIL and why.

Everything written goes to raw/<name>/ in the work folder. The player's files are only read.
long_tests.py runs these on finished downloads. The work folder and the computer:
  GATE_WORK    settings.json, states/ (made by `scenes`), raw/, tmp/ (default ~/.cache/dnttk-build/tests)
  GATE_DISC    the folder with the disc image       GATE_PORTS   FIRST-LAST, default 9840-9869
  GATE_FAST    the fast processors, as 0-7          GATE_SEATS   games at a time, default 2
Savestates, pictures and memory dumps in the work folder come from the retail game and stay local.
It reads /proc, so it needs Linux; the speed rows want powerprofilesctl and an otherwise idle computer.
"""
import argparse, collections, fcntl, hashlib, json, math, os, random, re, shutil, signal, statistics as st, subprocess, sys, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
G = Path(os.environ.get('GATE_WORK') or Path.home() / '.cache/dnttk-build/tests').resolve()       # everything it writes
BASE_TREE = HERE.parents[2]           # recomp/
sys.path.insert(0, str(BASE_TREE / 'tools/local'))


def request(command, port):
    """As debug_client.request, but patient: a level load on a loaded machine kept the baseline busy for 17 s."""
    import socket
    with socket.create_connection(('127.0.0.1', port), timeout=10) as c:
        c.settimeout(60)
        c.sendall((json.dumps({'id': 1, **command}) + '\n').encode())
        line = c.makefile('r').readline()
        if not line:
            raise RuntimeError('debug server closed without response')
        return json.loads(line)


def listeners(port):
    """Socket inodes that listen on this port (what `ss -ltn` reads)."""
    r = set()
    for f in ('/proc/net/tcp', '/proc/net/tcp6'):
        for l in Path(f).read_text().splitlines()[1:]:
            x = l.split()
            if x[3] == '0A' and int(x[1].rsplit(':', 1)[1], 16) == port:
                r.add(x[9])
    return r


def owned(port, group, known={}):
    """True when the listener on the port belongs to a process of this group: never talk to another agent's game."""
    now = listeners(port)
    if not now:
        return False
    if known.get((port, group)) == now:
        return True
    for d in Path('/proc').iterdir():
        if d.name.isdigit():
            try:
                s = (d / 'stat').read_text()
                if int(s[s.rindex(')') + 2:].split()[2]) != group:
                    continue
                for f in (d / 'fd').iterdir():
                    m = re.match(r'socket:\[(\d+)\]', os.readlink(f))
                    if m and now == {m[1]}:
                        known[port, group] = now
                        return True
            except OSError:
                pass
    raise RuntimeError(f'port {port} belongs to somebody else: no command sent')


import player_profiles  # noqa: E402
PLAYER_TREE = BASE_TREE
LOCK = G / 'cpu.lock'
RAW, STATES = G / 'raw', G / 'states'


def cpus(text):
    """The processors of a list as Linux writes it: 0-7,16"""
    out = set()
    for part in text.strip().split(','):
        a, _, b = part.partition('-')
        out |= set(range(int(a), int(b or a) + 1))
    return out


ALL = set(range(os.cpu_count() or 1))
try:                                  # a processor with two kinds of cores names its fast ones
    PCORES = cpus(os.environ.get('GATE_FAST') or Path('/sys/devices/cpu_core/cpus').read_text())
except OSError:
    PCORES = ALL
ECORES = ALL - PCORES or ALL
PORTS = range(*(int(x) + i for i, x in enumerate(os.environ.get('GATE_PORTS', '9840-9869').split('-'))))
for _f in (RAW, G / 'tmp'):
    _f.mkdir(parents=True, exist_ok=True)
LOCK.touch()
PLAYER = 0x800d7198


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def player_digest():
    f = [p for p in (PLAYER_TREE / 'saves').rglob('*') if p.is_file()] + list((PLAYER_TREE / 'config').glob('*.json'))
    return {str(p): sha(p) for p in f}


def seat():
    """One of the two games the rules allow this agent at a time, over all its processes."""
    while True:
        for i in range(int(os.environ.get('GATE_SEATS', 2))):
            f = open(G / f'tmp/seat-{i}.lock', 'w')
            try:
                fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
                return f
            except OSError:
                f.close()
        time.sleep(1)


def free_port():
    """A gate port nobody uses, reserved for this process (several games start side by side)."""
    import socket, threading
    for p in PORTS:
        f = open(G / f'tmp/port-{p}.lock', 'w')
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            f.close(); continue
        with socket.socket() as s:
            try:
                if listeners(p):
                    raise OSError
                s.bind(('127.0.0.1', p))
            except OSError:
                f.close(); continue
        return p, f
    raise SystemExit('no free gate port')


def settings(rate='60', view='first', **controls):
    """The frozen gate settings: a copy of the player's, taken once (settings.json)."""
    f = G / 'settings.json'
    if not f.is_file():
        s = json.loads((PLAYER_TREE / 'config/player-profiles.json').read_text())
        s['profiles']['modernized']['controls'].update(graphics='custom', fps=False, level_stats=False)
        s['profiles']['modernized']['presentation'].update(internal_scale=4, display='windowed', window_width=1920)
        s['profiles']['vanilla']['presentation'].update(internal_scale=1, display='windowed', window_width=1280)
        f.write_text(json.dumps(s, indent=1))
    s = json.loads(f.read_text())
    s['profiles']['modernized']['controls'].update(frame_rate=rate, view=view, **controls)
    return s


PROGRAM = 'home/Duke_Nukem__Time_to_Kill_Recompiled'       # in a split build's data folder


class Build:
    def __init__(self, spec):
        self.spec = spec
        spec, _, self.fault = spec.partition('+')
        kind, _, rest = spec.partition(':')
        self.kind = kind
        if kind == 'mono':
            exe, _, tree = rest.partition('@')
            self.exe, self.tree = Path(exe).expanduser().resolve(), Path(tree).expanduser().resolve() if tree else BASE_TREE
            if not self.exe.is_file():
                raise SystemExit(f'no program {self.exe}')
            self.files = [self.exe]
        elif kind == 'split':
            rel, _, data = rest.partition(':')
            self.release, self.data = Path(rel).expanduser().resolve(), Path(data).expanduser().resolve()
            # the first start links the whole game here; app/'s program of the same name is only the set-up window
            self.exe = self.data / PROGRAM
            self.files = [self.exe, self.data / 'home/setup.json', self.release / 'app/BUILD', self.release / 'app/game-code-key', self.release / 'duke-ttk']
            for f in self.files:
                if not f.is_file():
                    raise SystemExit(f'missing {f}')
        else:
            raise SystemExit(f'not a build: {spec}')

    def identity(self):
        return dict(spec=self.spec, fault=self.fault, files={str(f): dict(sha256=sha(f), size=f.stat().st_size) for f in self.files})

    def staged(self):
        """The shard cache is taken from the program's folder: run it from its tree's build-local (hard link)."""
        home = self.tree / 'build-local'
        if self.exe.parent == home:
            return self.exe
        dst = home / f'{self.exe.name}.{hashlib.sha1(str(self.exe).encode()).hexdigest()[:8]}'
        if not dst.exists() or not os.path.samefile(dst, self.exe):
            dst.unlink(missing_ok=True)
            os.link(self.exe, dst)
        return dst


def bakes(build):
    d = G / 'bakes' / sha(build.exe)[:12]
    d.mkdir(parents=True, exist_ok=True)
    return d


def room_for_a_game(limit=3600, need=1700):
    """Wait for 1.7 GB of video memory and 8 GB of memory. With other streams' games open the card ran out: the
    kernel killed one game and the driver spun for good in another (raw/hang3). Not a fault of the build."""
    t = time.monotonic()
    while time.monotonic() - t < limit:
        try:
            gpu = int(subprocess.run(['nvidia-smi', '--query-gpu=memory.free', '--format=csv,noheader,nounits'], capture_output=True, text=True).stdout.split()[0])
        except (OSError, IndexError, ValueError):
            gpu = 99999                    # another make of card: not known
        ram = int(re.search(r'MemAvailable:\s+(\d+)', Path('/proc/meminfo').read_text())[1]) / 1024
        if gpu > need and ram > 8000:            # 6 GB stay free beside the game
            return
        time.sleep(5)
    raise RuntimeError('no video memory or memory for another game')


def duke_of(p):
    import struct
    return dict(pos=list(struct.unpack_from('<3i', p, 4)), room=p[0x2e], health=struct.unpack_from('<h', p, 0x32)[0],
                weapon=p[0x3b9], raw=p[0x2c0:0x3b8].hex())


class Game:
    def __init__(self, build, work, conf, cards=None, vanilla=False, env=None, pin=PCORES, roomy=False):
        if roomy:
            room_for_a_game()
        self.b, self.dir = build, Path(work)
        self.seat = seat()
        self.port, self.port_lock = free_port()
        shutil.rmtree(self.dir, ignore_errors=True)
        self.dir.mkdir(parents=True)
        self.cards = self.dir / 'cards'
        if cards:
            shutil.copytree(cards, self.cards)
        self.cards.mkdir(exist_ok=True)
        sf = self.dir / 'profiles.json'
        sf.write_text(json.dumps(conf))
        self.input = self.dir / 'input'
        self.input.write_text('')
        e = {k: v for k, v in os.environ.items() if not k.startswith(('DNTTK_', 'PSX_', 'FAULT')) and k not in ('DISPLAY', 'WAYLAND_DISPLAY')}
        e.update(SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy', DNTTK_TEST_INPUT=str(self.input), DNTTK_TEST_UNCAPTURED='1')
        # Each program's own wall-light bakes, kept between launches (a player's second visit). Without this the
        # baseline read its tree's bakes in 0.1 s and a release copy computed them for 13 s in every launch.
        e['DNTTK_LAMP_BAKE_CACHE'] = str(bakes(build)); e.update(env or {})
        e = {k: v for k, v in e.items() if v != ''}
        if build.fault:
            kind, _, every = build.fault.partition(':')
            if kind in ('word', 'stale'):   # needs wrongredraw/'s program
                e['GATE_' + kind.upper()] = every
            elif build.fault != 'off':
                e.update(FAULT=build.fault, LD_PRELOAD=str(G / 'fault.so'))
        if build.kind == 'mono':
            cmd, cwd = [sys.executable, str(build.tree / 'tools/local/run.py')], build.tree
            e['DNTTK_EXE'] = str(build.staged())
        else:
            data = self.dir / 'data'
            shutil.copytree(build.data, data, ignore=shutil.ignore_patterns('logs', 'saves', 'cards', 'game'), copy_function=copy_or_link)
            e['DNTTK_DATA_DIR'] = str(data)
            cmd, cwd = [str(build.release / 'duke-ttk')], self.dir
        cmd += ['--settings-file', str(sf), '--memcard-dir', str(self.cards), '--debug-port', str(self.port), '--no-session-log']
        if vanilla:
            cmd.append('--vanilla')
        self.log_path = self.dir / 'run.log'
        self.log = self.log_path.open('w')
        t = time.monotonic()
        self.p = subprocess.Popen(cmd, cwd=cwd, env=e, stdout=self.log, stderr=subprocess.STDOUT, start_new_session=True,
                                  preexec_fn=(lambda: os.sched_setaffinity(0, pin)) if pin else None)
        self.pid = None
        while time.monotonic() - t < 120:
            try:
                if self.call('frame').get('ok'):
                    break
            except Exception:
                pass
            if self.p.poll() is not None:
                raise RuntimeError(f'the game exited during start-up ({self.log_path})')
            time.sleep(0.1)
        else:
            self.close()
            raise RuntimeError('no debug port')
        self.start_seconds = time.monotonic() - t
        self.pid = self.find_pid()
        if build.kind == 'split':     # the program named must be the one that runs, not a new one or the set-up window
            mine = self.dir / 'data' / PROGRAM
            runs = {os.readlink(f'/proc/{i}/exe') for i in self.group()}
            if runs != {str(mine)} or sha(mine) != sha(build.exe):
                self.close()
                raise RuntimeError(f'not the program that was named (DATA not set up for this RELEASE?): {sorted(runs)}')

    def find_pid(self):
        out = []
        for d in Path('/proc').iterdir():
            if d.name.isdigit():
                try:
                    s = (d / 'stat').read_text()
                    f = s[s.rindex(')') + 2:].split()
                    if int(f[2]) == self.p.pid and 'Duke_Nukem' in os.readlink(d / 'exe'):
                        out.append(int(d.name))
                except (OSError, ValueError):
                    pass
        return min(out)     # the redraw workers are forked later

    def group(self):
        """Every process of this launch that runs the game program (workers are forked)."""
        r = []
        for d in Path('/proc').iterdir():
            if d.name.isdigit():
                try:
                    s = (d / 'stat').read_text()
                    if int(s[s.rindex(')') + 2:].split()[2]) == self.p.pid and 'Duke_Nukem' in os.readlink(d / 'exe'):
                        r.append(int(d.name))
                except (OSError, ValueError):
                    pass
        return r

    def call(self, cmd, **kw):
        t = time.monotonic()
        while True:
            if not owned(self.port, self.p.pid):
                raise ConnectionError('the game does not listen')
            r = request(dict(cmd=cmd, **kw), self.port)
            if r.get('ok') or 'busy' not in str(r.get('err')) or time.monotonic() - t > 60:      # not taken: ask again
                break
            time.sleep(.2)
        if not r.get('ok'):
            raise RuntimeError(f'{cmd}: {str(r)[:300]}')
        return r

    def ram(self, a, n): return bytes.fromhex(self.call('read_ram', addr=hex(a), len=n)['hex'])
    def u(self, a, n=4): return int.from_bytes(self.ram(a, n), 'little')
    def frame(self): return self.call('frame')['frame']
    def keys(self, w=''): self.input.write_text(w)
    def console(self, line): return self.call('console', line=line).get('reply', '')

    def state(self):
        return dict(mode=self.u(0x800bcbb0, 2), phase=self.u(0x800ce1b0, 2), level=self.u(0x800be570), end=self.u(0x800be55e, 1))

    def in_play(self, s=None):
        s = s or self.state()
        return s['mode'] == 1 and s['phase'] == 2 and s['end'] == 1

    def duke(self):
        return duke_of(self.ram(PLAYER, 0x3c0))

    def wait_frames(self, n, limit=60):
        f, t = self.frame() + n, time.monotonic()
        while self.frame() < f:
            if time.monotonic() - t > limit:
                raise RuntimeError(f'the game did not advance {n} frames in {limit} s')
            time.sleep(0.02)

    def ready(self):
        """Past the console's own start. A load before about picture 200 keeps two words the start leaves in
        memory (0x80000000, 0x80000004), and the game then runs differently (measured on the baseline)."""
        t = time.monotonic()
        while self.frame() < 330:
            if time.monotonic() - t > 60:
                raise RuntimeError('no start')
            time.sleep(.05)

    def boot(self, limit=120):
        t, i = time.monotonic(), 0
        while time.monotonic() - t < limit:
            s = self.state()
            if s['mode'] == 1:
                self.keys('')
                if self.in_play(s):
                    time.sleep(1.5)
                    for _ in range(6):
                        if not self.u(0x800be56a, 2):
                            break
                        self.keys('esc'); time.sleep(.4); self.keys(''); time.sleep(.6)
                    self.keys('play')
                    return
                time.sleep(.3)
                continue
            self.keys(('enter', '', 'x', '')[i % 4])
            if i % 4 == 2:
                self.call('press', buttons=0xFFFF ^ (0x0008, 0x4000)[(i // 4) % 2], frames=6)
            i += 1
            time.sleep(.6)
        raise RuntimeError('could not start a game from the title')

    def resume(self):
        """Escape until no menu is open. The mouse is given back ('play') only once the key is up."""
        for _ in range(20):
            if self.u(0x800be56a, 2) == 0:
                return self.keys('play')
            self.keys('esc'); time.sleep(.05); self.keys(''); time.sleep(.9)     # a scripted press of 0.1 s opens it again
        raise RuntimeError(f'the pause menu does not close: {self.u(0x800be56a, 2)}, {self.state()}')

    def level(self, n, limit=120):
        for _ in range(12):
            r = self.console(f'level force #{n}')
            if 'Cannot travel' not in r:
                break
            self.resume()
        else:
            raise RuntimeError(f'level {n}: {r[-120:]}')
        t, left = time.monotonic(), False
        while time.monotonic() - t < limit:
            time.sleep(.3)
            s = self.state()
            left = left or not self.in_play(s)
            if left and self.in_play(s) and s['level'] == n:
                return time.monotonic() - t
        raise RuntimeError(f'level {n} did not load')

    def goto(self, target, limit=60):
        seen = self.lines('[TTK goto]')
        self.console(f'goto {target}')
        t = time.monotonic()
        while time.monotonic() - t < limit:
            new = [l for l in self.lines('[TTK goto]')[len(seen):] if 'arrived' in l or 'refused' in l]
            if new:
                self.wait_frames(30)
                return new[-1]
            time.sleep(.2)
        raise RuntimeError(f'goto {target} did not arrive')

    def lines(self, tag):
        return [l for l in self.log_path.read_text(errors='replace').splitlines() if tag in l]

    def slot(self, op, n, limit=30):
        g0 = self.call('savestate_status')['generation']
        self.call('savestate', op=op, slot=n)
        t = time.monotonic()
        while time.monotonic() - t < limit:
            s = self.call('savestate_status')
            if s['generation'] != g0 and not s['pending']:
                if not s['last_ok']:
                    raise RuntimeError(f'savestate {op} {n} failed: {s}')
                return s
            time.sleep(.02)
        raise RuntimeError(f'savestate {op} {n}: no answer')

    def god(self):
        if not self.u(0x800c3cc6, 2):
            self.call('write_ram', addr='0x800c3cc6', val='1'); self.call('write_ram', addr='0x800c3cc7', val='0')

    def shot(self, path):
        seq = self.call('present_shot_seq')['seq']
        self.call('present_shot', path=str(path))
        for _ in range(200):
            if self.call('present_shot_seq')['seq'] != seq:
                return True
            time.sleep(.05)
        return False

    def close(self):
        """Returns True when the game ended by itself after `quit`."""
        clean = False
        try:
            self.keys('')
            for _ in range(1):
                try:
                    self.call('quit')
                    break
                except Exception as e:      # 'emu busy' on a loaded machine; else it closed without an answer
                    if 'busy' not in str(e):
                        break
                    time.sleep(.25)
            self.p.wait(40)
            clean = self.p.returncode == 0
            self.exit = f'exit code {self.p.returncode}'
        except Exception as e:
            self.exit = repr(e)
        for sig in (signal.SIGTERM, signal.SIGKILL):
            try:
                os.killpg(self.p.pid, sig)
            except (ProcessLookupError, PermissionError):
                break
            time.sleep(1)
        try:
            self.p.wait(5)
        except subprocess.TimeoutExpired:
            pass
        self.log.close()
        self.port_lock.close(); self.seat.close()
        shutil.rmtree(self.dir / 'data', ignore_errors=True)
        return clean


def copy_or_link(a, b):
    """The disc as a link; the rest, home/ with the linked program first of all, as copies."""
    if os.path.getsize(a) > 20_000_000 and Path(a).parent.name != 'home':
        os.symlink(a, b)
    else:
        shutil.copy2(a, b)


# ---- the machine -----------------------------------------------------------------------------
class Alone:
    """The shared lock alone, and the power-saver profile, for one short measurement (under 90 s)."""
    def __enter__(self):
        self.f = open(LOCK)
        self.t0 = time.monotonic()
        if os.environ.get('GATE_REHEARSE'):        # does the row run at all: beside other work, its numbers mean nothing
            fcntl.flock(self.f, fcntl.LOCK_SH); self.waited, self.t = 0, time.monotonic()
            self.hold = subprocess.Popen(['sleep', '88'], start_new_session=True)
            return self
        fcntl.flock(self.f, fcntl.LOCK_EX)         # asleep in the queue: polling lost every gap to new builders
        # Some of the other streams' games run without the lock: look before taking a window (at most 10 looks,
        # letting builders in between).
        for _ in range(20):
            (a0, i0), t = cpu_stat(), time.monotonic()
            time.sleep(1)
            a1, i1 = cpu_stat()
            if (1 - (i1 - i0) / max(1, a1 - a0)) * os.cpu_count() < QUIET_CORES + .5:
                break
            fcntl.flock(self.f, fcntl.LOCK_UN); time.sleep(6)
            fcntl.flock(self.f, fcntl.LOCK_EX)
        self.waited = time.monotonic() - self.t0
        self.t = time.monotonic()
        self.hold = subprocess.Popen([*(['powerprofilesctl', 'launch', '-p', 'power-saver'] if shutil.which('powerprofilesctl') else []), 'sleep', '88'], start_new_session=True,
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(1)
        return self

    def __exit__(self, *a):
        self.held = time.monotonic() - self.t
        try:
            os.killpg(self.hold.pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
        self.hold.wait()
        fcntl.flock(self.f, fcntl.LOCK_UN)
        self.f.close()


class Turns:
    """The shared lock for a long run. Every 40 s the game is stopped and the lock let go for 3 s, so that a short
    measurement elsewhere gets its turn."""
    def __init__(self, g):
        self.g, self.f, self.t = g, None, 0
        self.take()

    def take(self):
        self.f = open(LOCK)
        ino = f':{os.fstat(self.f.fileno()).st_ino} '
        while any('->' in l and ' WRITE ' in l and ino in l for l in open('/proc/locks')):
            time.sleep(1)
        fcntl.flock(self.f, fcntl.LOCK_SH); self.t = time.monotonic()

    def turn(self):
        if time.monotonic() - self.t > 40:
            os.killpg(self.g.p.pid, signal.SIGSTOP)
            try:
                self.f.close(); time.sleep(3); self.take()
            finally:
                os.killpg(self.g.p.pid, signal.SIGCONT)

    def done(self):
        self.f.close()


class Shared:
    """The shared lock as a builder holds it: long work that loads the machine."""
    def __enter__(self):
        room_for_a_game()                 # never wait for memory with the lock in hand: that stops everybody
        self.f = open(LOCK)
        ino = f':{os.fstat(self.f.fileno()).st_ino} '        # whoever waits for the lock alone goes first
        while any('->' in l and ' WRITE ' in l and ino in l for l in open('/proc/locks')):
            time.sleep(1)
        fcntl.flock(self.f, fcntl.LOCK_SH)

    def __exit__(self, *a):
        self.f.close()


def cpu_stat():
    f = [int(x) for x in Path('/proc/stat').read_text().splitlines()[0].split()[1:]]
    return sum(f[:8]), f[3] + f[4]


def everybody():
    r = {}
    for d in Path('/proc').iterdir():
        if d.name.isdigit():
            try:
                t = (d / 'stat').read_text()
                f = t[t.rindex(')') + 2:].split()
                r[int(d.name)] = (int(f[11]) + int(f[12]), t[t.index('(') + 1:t.rindex(')')], int(f[2]))
            except (OSError, ValueError):
                pass
    return r


def throttles():
    r = 0
    for c in ALL:
        for k in ('core', 'package'):
            try:
                r += int(Path(f'/sys/devices/system/cpu/cpu{c}/thermal_throttle/{k}_throttle_count').read_text())
            except OSError:
                pass
    return r


def cputimes(g):
    """ns of CPU: the emulation thread, the rest of the main process (ended threads included), the redraw workers."""
    main, rest, work, tick = 0, 0, 0, 1e9 / os.sysconf('SC_CLK_TCK')
    for pid in g.group():
        try:
            f = Path(f'/proc/{pid}/stat').read_text()
            f = f[f.rindex(')') + 2:].split()
            whole = (int(f[11]) + int(f[12])) * tick
            if pid == g.pid:
                main = int(Path(f'/proc/{pid}/task/{pid}/schedstat').read_text().split()[0])
                rest = whole - main
            else:
                work += whole
        except (OSError, IndexError):
            continue
    return main, rest, work


def measure(g, seconds, frames=None):
    """One window at the normal pace: the emulation thread's CPU, what the game showed, and the machine."""
    e0 = everybody()
    r0, f0, c0, h0, th0, t0 = g.call('render_replay', n=2), g.frame(), cputimes(g), cpu_stat(), throttles(), time.monotonic()
    mhz, ticks = [], []
    tstat = Path(f'/proc/{g.pid}/task/{g.pid}/stat')
    # frames: the same game steps in both builds, from the same step after the load
    while (g.frame() - f0 < frames and time.monotonic() - t0 < 2 * seconds) if frames else time.monotonic() - t0 < seconds:
        time.sleep(.1)
        s = tstat.read_text()
        cpu = s[s.rindex(')') + 2:].split()[36]
        mhz.append(int(Path(f'/sys/devices/system/cpu/cpu{cpu}/cpufreq/scaling_cur_freq').read_text()) / 1000)
        ticks.append((time.monotonic(), g.frame()))
    f1, c1, t1 = g.frame(), cputimes(g), time.monotonic()
    dt = t1 - t0
    presents = g.call('render_replay', n=2)
    n = presents['presents'] - r0['presents']
    r1 = g.call('render_replay', n=max(2, min(2047, n)))
    h1, e1 = cpu_stat(), everybody()
    others = collections.Counter()
    for pid, (ticks_, comm, grp) in e1.items():
        if grp != g.p.pid and pid != os.getpid():
            others[comm] += ticks_ - e0.get(pid, (0,))[0]
    busy = (h1[0] - h0[0] - (h1[1] - h0[1])) / os.sysconf('SC_CLK_TCK')
    main, rest, work = [(b - a) / 1e9 for a, b in zip(c0, c1)]
    out = dict(seconds=dt, fps=(f1 - f0) / dt, main_pct=100 * main / dt, main_ms_frame=1000 * main / max(1, f1 - f0), rest_pct=100 * rest / dt,
               workers_pct=100 * work / dt, mhz=st.mean(mhz), mhz_min=min(mhz), braked=sum(x < 700 for x in mhz), throttles=throttles() - th0,
               other_cores=busy / dt - (main + rest + work) / dt, load1=os.getloadavg()[0], others=[(c, round(v / os.sysconf('SC_CLK_TCK') / dt, 2)) for c, v in others.most_common(4)], owns=r1.get('owns'),
               presents_s=n / dt, distinct_s=(r1['distinct'] - r0['distinct']) / dt, mcycles_frame=main / max(1, f1 - f0) * st.mean(mhz))
    ring_ev = None
    if r1.get('owns') and n > 10:
        cad = r1.get('cadence') or r1.get('cad')
        out['cadence'] = cad
        out['hist'] = [b - a for a, b in zip(r0['hist_ms'], r1['hist_ms'])]
    ev = g.call('gl_present_ring', n=4096)
    ring_ev = [e[3] for e in ev['events'] if e[3] >= ev['now_ms'] - 1000 * (time.monotonic() - t0)]
    iv = [b - a for a, b in zip(ring_ev, ring_ev[1:])]
    out['intervals_ms'] = iv
    # the game's own speed in steps of about half a second: a stall shows as a slow step
    out['steps'] = [round((b[1] - a[1]) / (b[0] - a[0]), 1) for a, b in zip(ticks[::5], ticks[5::5])]
    return out


# ---- scenes ----------------------------------------------------------------------------------
# name: (what it covers, level, where, extra set-up, words held during the measurement)
SCENES = {
    'street':    ('outdoor, night sky, start level', 0, 'room 2', '', 'play dx=3'),
    'town':      ('outdoor, open day sky', 1, 'at 19844 -1700 -11776', '', 'play dx=3'),
    'library':   ('indoor, lamps', 8, 'at -30208 -2100 1536', '', 'play dx=3'),
    'lava':      ('the lava pit, a known heavy view', 3, 'gag-lava-corner', '', 'play dx=1'),
    'crowd':     ('24 spawned enemies awake', 2, None, 'crowd', 'play dx=2'),
    'blasts':    ('rockets into a crowd: explosions, debris, lights', 3, None, 'crowd rpg', 'play mouse1 dx=2'),
    'water':     ('swimming, underwater', 6, 'room 10', '', 'play dx=3'),
    'arena':     ('challenge stage, the census heaviest', 22, None, '', 'play dx=3'),
    'pause':     ('the pause menu over the game', 0, 'room 2', 'pause', ''),
    'movie':     ('the intro movie', 0, 'room 2', 'movie', ''),
}
NAMES = list(SCENES)
# Order in a launch. The arena comes first: the last commit itself crashes when a CHALLENGE STAGE 2 savestate is
# loaded after another level's (Modernized, both builds; repro.py BASE street,arena).
ORDER = ['arena'] + [n for n in NAMES if n != 'arena']


def make_scenes(b):
    STATES.mkdir(exist_ok=True)
    g = Game(b, G / 'tmp/scenes', settings('60'))
    info = {}
    try:
        g.boot()
        for i, (name, (what, level, where, extra, words)) in enumerate(SCENES.items()):
            g.level(level); g.god(); g.keys('play'); g.wait_frames(60)
            r = g.goto(f'{where} quiet') if where else ''
            if 'rpg' in extra:
                g.wait_frames(120); g.console('dnunlimited')
                for _ in range(6):
                    g.console('dnstuff'); g.wait_frames(60)
                    if g.duke()['weapon'] == 8:
                        break
                    g.keys('play 5'); time.sleep(.1); g.keys('play'); g.wait_frames(150)
                else:
                    raise RuntimeError('no rocket launcher')
            if 'crowd' in extra:
                for k in range(24):
                    g.console(f'spawn enemy {(26, 57, 50)[k % 3]}'); time.sleep(.2)
            g.wait_frames(120)
            for attempt in range(200):      # at the game's own wait for the next picture: a save taken
                g.slot('save', i)           # elsewhere crashed when loaded after another level (see the report)
                pc = g.lines(f'SAVED slot {i} ')[-1].split('pc=')[1].split()[0]
                if pc.startswith('0x800AF0'):
                    break
                g.wait_frames(5)
            time.sleep(1)
            g.shot(STATES / f'{name}.png')
            info[name] = dict(slot=i, pc=pc, tries=attempt + 1, level=level, what=what, arrived=r[-120:], duke=g.duke())
            print(name, info[name], flush=True)
    finally:
        g.close()
    shutil.rmtree(STATES / 'cards', ignore_errors=True)
    shutil.copytree(g.cards, STATES / 'cards')
    (STATES / 'scenes.json').write_text(json.dumps(dict(build=b.identity(), scenes=info), indent=1))


def enter_scene(g, name):
    what, level, where, extra, words = SCENES[name]
    g.keys('')
    g.slot('load', NAMES.index(name))
    time.sleep(.4)
    if extra == 'pause':
        g.keys('esc'); time.sleep(.3)
    if extra == 'movie':
        g.console('movie intro'); time.sleep(1.5)
    g.keys(words)


def leave_scene(g, name):
    if name == 'movie':
        g.keys('esc'); time.sleep(.3); g.keys(''); time.sleep(.8)


def both(a, b):
    """Two windows of one build in one hold as one."""
    r = {}
    for k, x in a.items():
        if k not in b:      # 'state' and 'loud', set after the first window
            continue
        y = b[k]
        if k in ('braked', 'throttles', 'seconds') or k == 'hist': r[k] = [p + q for p, q in zip(x, y)] if isinstance(x, list) else x + y
        elif k in ('intervals_ms', 'steps'): r[k] = x + y
        elif isinstance(x, (int, float)) and not isinstance(x, bool): r[k] = (x + y) / 2
        else: r[k] = y
    r['mhz_min'] = min(a['mhz_min'], b['mhz_min']); r['other_cores'] = max(a['other_cores'], b['other_cores'])
    return r


def run_pair(builds, tag, rate, scenes, seconds, work, vanilla=False, shots=None, every=None, pin=PCORES):
    """One launch of each build side by side, one always stopped. Every scene is measured in both within the same few
    seconds (order swapped every launch and scene), so that heat, clock and load drift hit both alike. The machine is
    held alone in windows under 90 s; a scene measured on a busy or braked machine is measured again, in both."""
    who = list(builds)
    games, out = {}, {w: {} for w in who}

    def go(w, on):
        os.killpg(games[w].p.pid, signal.SIGCONT if on else signal.SIGSTOP)
    rejected, held = [], []
    try:
        for w in who:
            games[w] = Game(builds[w], Path(f'{work}-{w}'), settings(rate), STATES / 'cards', vanilla=vanilla, roomy=True, pin=pin)
            games[w].ready(); go(w, False)
        length = lambda n: seconds * (2 if n == 'blasts' else 1)      # chance plays a part
        per = lambda n: (4 if n == 'crowd' else 2) * (length(n) + 4.2)
        todo, tries = list(scenes), collections.Counter()
        while todo:
            part = []
            while todo and (not part or sum(map(per, part)) + per(todo[0]) < 80):
                part.append(todo.pop(0))
            with Alone() as al:
                for i, name in enumerate(part):
                    for again in range(2 if name == 'arena' else 1):      # the arena can only follow itself (ORDER)
                        tries[name] += 1
                        got = {}
                        first = who if (i + len(held) + int(tag)) % 2 == 0 else who[::-1]
                        for w in (first + first[::-1] if name == 'crowd' else first):      # the crowd: there and back
                            g = games[w]
                            go(w, True)
                            if vanilla:
                                g.call('press', buttons=0xffff ^ 0x20, frames=100000)      # turning
                                g.slot('load', NAMES.index(name))
                            else:
                                enter_scene(g, name)
                            if name in ('movie', 'pause'):
                                time.sleep(1.8)
                            else:
                                g.wait_frames(108 - (0 if vanilla else 24), 20)
                            m = measure(g, length(name), None if name in ('movie', 'pause') else int(60 * length(name)))
                            got[w] = m = both(got[w], m) if w in got else m
                            m['state'] = g.state()
                            m['loud'] = m['other_cores'] > QUIET_CORES or m['braked'] > 2
                            if shots:
                                g.shot(shots / f'{w}{tag}-{name}.png')
                            if not vanilla:
                                leave_scene(g, name)
                            go(w, False)
                        loud = not fair(*got.values())
                        for m in got.values():
                            m['loud'] = loud
                        if every:
                            every(tag, name, got)
                        if name not in out[who[0]] or not loud:
                            for w in who:
                                out[w][name] = got[w]
                        if not loud:
                            break
                        rejected.append((name, [(round(m['other_cores'], 1), m['braked'], m['others'][:2]) for m in got.values()]))
                    if loud and tries[name] < 5 and name != 'arena':
                        todo.append(name)
            held.append((round(al.waited, 1), round(al.held, 1)))
            if al.held > 90:
                print(f'NOTE lock held {al.held:.0f} s', flush=True)
    finally:
        for w, g in games.items():
            try:
                go(w, True)
            except ProcessLookupError:
                pass
            time.sleep(.3)
            out[w]['_clean_exit'] = g.close()
            out[w]['_log'] = [l for l in g.log_path.read_text(errors='replace').splitlines() if re.search(r'error|assert|fatal', l, re.I)][:20]
    for w in who:
        out[w].update(_rejected=rejected, _held=held)
    return out


# ---- Vanilla: the same savestates, opened by the original game (exact and repeatable, measured) -----
VSCENES = ['street', 'town', 'library', 'lava', 'crowd', 'water']


# ---- picture ---------------------------------------------------------------------------------
def dump_run(b, work, conf, slot, frames, vanilla, pads=False, env=None, keep=None, cards='cards'):
    """One launch, one load (a first load is exact, note 554): RAM, video memory and the shown picture."""
    d = Path(work) / 'dump'
    shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    g = Game(b, Path(work) / 'run', conf, STATES / cards, vanilla=vanilla,
             env=dict(PSX_VRAM_DUMP_DIR=str(d), PSX_VRAM_DUMP_FRAMES=','.join(map(str, frames)), **(env or {})))
    clock = lambda: g.call('gl_present_ring', n=1)['now_ms']
    try:
        g.ready()
        if pads and vanilla:       # held from before the load, so that every run gets it on the same picture
            g.call('press', buttons=0xffff ^ (0x10 | 0x20 | 0x8000), frames=100000)
        elif pads:
            g.keys('play w mouse1')        # no mouse: its motion follows the host's clock
        time.sleep(.3)
        # Glows and ripples follow the program's own clock, so every run loads at the same reading of it.
        t = clock()
        while not vanilla and clock() < 14000: time.sleep(.001)
        g.slot('load', slot); at = clock(); wall = time.time()
        g.wait_frames(max(frames) + 40, 90)
        time.sleep(1)
        out = dict(clock=[t, at, clock()], drawn={f: round(((d / f'vram-f{f}.bin').stat().st_mtime - wall) * 1000 - f * 1000 / 60) for f in frames if (d / f'vram-f{f}.bin').is_file()},
                   modmem=[re.search(r'modmem=(\S+)', l)[1] for l in g.lines('modmem=')], level=g.state()['level'], d={})
        for f in frames:
            for kind in ('ram', 'vram', 'shot'):
                p = d / f'{kind}-f{f}.{"png" if kind == "shot" else "bin"}'
                out['d'][f'{kind}{f}'] = sha(p)[:16] if p.is_file() else None
        if keep:
            shutil.rmtree(keep, ignore_errors=True)
            shutil.copytree(d, keep, ignore=None if str(keep)[-2:] in ('A0', 'B0') else shutil.ignore_patterns('*.bin'))
        return out
    finally:
        g.close()


def cmd_picture(a):
    from concurrent.futures import ThreadPoolExecutor
    A, B = Build(a.base), Build(a.cand)
    out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    # Modernized pictures are judged once the notices, the title card and the mood lighting have settled: those run by
    # the clock on the wall, so a loaded machine shows them on another picture (memory is still compared early).
    frames = {'vanilla': [int(x) for x in a.frames.split(',')], 'modernized': [int(x) for x in a.mframes.split(',')]}
    jobs = []
    for mode in a.modes.split(','):
        for name in (a.scenes.split(',') if a.scenes else NAMES[:8] + ([n + '+move' for n in NAMES[:8]] + ['vanarena'] if mode == 'vanilla' else [])):
            for rep in range(max(5, a.reps) if name.startswith('van') else min(a.reps, 2) if mode == 'vanilla' else a.reps):       # Vanilla repeats exactly
                for who in 'AB':
                    jobs.append((mode, name, rep, who))
    # Modernized repeats only at the original picture rate and with the accurate timing model (measured)
    conf = settings(**{'rate': 'original', 'cpu_timing': 'accurate', **json.loads(a.ctrl)})

    def one(j):
        mode, name, rep, who = j
        for attempt in range(2):
            try:
                return j, dump_run(A if who == 'A' else B, G / f'tmp/{a.name}-{mode}-{name}-{rep}{who}', conf,
                                       7 if name == 'vanarena' else POINTER_LEVELS.index(int(name.split('+')[0][4:])) if name.startswith(('load', 'vanl')) else NAMES.index(name.split('+')[0]), frames[mode], mode == 'vanilla', pads='+' in name, cards='vancards' if name == 'vanarena' else 'loads' if name.startswith('load') else 'vanloads' if name.startswith('vanl') else 'cards', keep=out / f'{mode}-{name}-{who}{rep}')
            except Exception as e:
                err = repr(e)
        return j, dict(error=err, d={})
    res = collections.defaultdict(lambda: dict(A=[], B=[]))
    for i in range(0, len(jobs), a.jobs):      # the lock is let go between groups, for the short measurements
        with Shared(), ThreadPoolExecutor(a.jobs) as ex:
            for (mode, name, rep, who), r in ex.map(one, jobs[i:i + a.jobs]):
                res[f'{mode}/{name}'][who].append(r)
        time.sleep(1)
    (out / 'picture.json').write_text(json.dumps(dict(base=A.identity(), cand=B.identity(), frames=frames, scenes=res), indent=1))
    text, ok = judge_picture(out)
    print(text); (out / 'picture.txt').write_text(text + '\n')
    return 0 if ok else 1


SETTLED = 700


# Ruling of 2026-12-26: the baseline's own spread, at most what was measured then, in Modernized and only in these scenes.
SPREAD = {'modernized/lava': 4, 'modernized/water': 1}


def judge_picture(out):
    """Memory and video memory: byte for byte wherever the baseline repeats itself. Pictures: identical, or no
    further from a baseline picture than the baseline's own pictures of that scene are from each other."""
    doc = json.loads((out / 'picture.json').read_text())
    lines, bad, shown, noise, dist = [], [], collections.Counter(), collections.defaultdict(int), {}
    means = collections.defaultdict(float)
    for k, r in doc['scenes'].items():
        errs = [x['error'] for w in 'AB' for x in r[w] if 'error' in x]
        if k.split('/')[1].startswith('van') and not errs:      # chance picks one of a few courses, in the baseline as well (5 runs each)
            seen, n = [x['d'] for x in r['A']], sum(x['d'] in [y['d'] for y in r['A']] for x in r['B'])
            lines.append(f"{k:24s} {n} of {len(r['B'])} runs equal a baseline run in every memory dump and picture ({len({json.dumps(x) for x in seen})} courses in the baseline)")
            if n < len(r['B']):
                bad.append(f'{k}: a run that the baseline did not show')
            continue
        if errs:
            bad.append(f'{k}: {errs[0][:150]}'); continue
        mode = k.split('/')[0]
        for x in [x for x in r['A'][0]['d'] if x.startswith('shot') and (mode == 'vanilla' or int(x[4:]) >= SETTLED)]:
            P = {w: [picture(out / f"{k.replace('/', '-')}-{w}{n}" / f'shot-f{x[4:]}.png') for n in range(len(r[w]))] for w in 'AB'}
            aa = [pdiff(p, q) for i, p in enumerate(P['A']) for q in P['A'][i + 1:]] or [(0, 0)]
            bb = [min(pdiff(p, q) for q in P['A']) for p in P['B']]
            noise[k] = max(noise[k], max(aa)[0]); means[k] = max(means[k], max(q[1] for q in aa))
            dist[k, x] = (max(aa), (max(q[0] for q in bb), max(q[1] for q in bb)))
    inside = []
    for k, r in doc['scenes'].items():
        if any('error' in x for w in 'AB' for x in r[w]) or k.split('/')[1].startswith('van'):
            continue
        mode = k.split('/')[0]
        keys = [x for x in r['A'][0]['d'] if not x.startswith('shot') and (mode == 'vanilla' or x.startswith('ram') or int(x[4:]) >= SETTLED)]
        stable = [x for x in keys if len({q['d'][x] for q in r['A']}) == 1 and r['A'][0]['d'][x]]
        diff = [x for x in stable if any(q['d'][x] != r['A'][0]['d'][x] for q in r['B'])]
        loose = sorted(set(keys) - set(stable))
        own = {x for x in loose if all(q['d'][x] in {y['d'][x] for y in r['A']} for q in r['B'])}
        shots = {x: v for (kk, x), v in dist.items() if kk == k}
        diff += [f'{x} (off by up to {v[1][0]} levels, {v[1][1]:.3f} on average)' for x, v in shots.items() if v[1][0] > min(noise[k], SPREAD.get(k, 0)) or v[1][0] and v[1][1] > means[k]]
        inside += [f'{k} {x} {v[1][0]} levels' for x, v in shots.items() if v[1][0] and not any(d.startswith(x + ' ') for d in diff)]
        shown[f'{mode} memory dumps'] += len(keys); shown[f'{mode} memory dumps repeatable'] += len(stable); shown[f'{mode} pictures'] += len(shots)
        shown[f'{mode} pictures identical'] += sum(v[1][0] == 0 for v in shots.values())
        lines.append(f"{k:24s} {r['A'][0]['modmem'][0]}/{r['B'][0]['modmem'][0]} memory {len(stable)}/{len(keys)} repeatable"
                     f"{' (not ' + ' '.join(x + ('' if x in own else '!') for x in loose) + ')' if loose else ''}; pictures, largest difference in levels "
                     + ' '.join(f'{x[4:]}:{v[1][0]}(own {v[0][0]})' for x, v in shots.items()) + ('  same' if not diff else '  DIFFERS ' + ', '.join(diff)))
        if diff:
            bad.append(f'{k}: {", ".join(diff)}')
        if r['A'][0]['modmem'] != r['B'][0]['modmem'] and mode == 'vanilla':
            bad.append(f'{k}: the save came back {r["B"][0]["modmem"]}')
    lines.append(f"{dict(shown)}; scenes where the baseline's own pictures differ (levels of 255, most and average): {({k: (v, round(means[k], 3)) for k, v in noise.items() if v})}")
    for mode, n in noise.items():
        if n > 16:
            bad.append(f'{mode}: the baseline does not repeat its own pictures (up to {n} levels), so they show nothing')
    lines.append('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad)) + ('; differences inside the spread: ' + ', '.join(inside) if inside else ''))
    return '\n'.join(lines), not bad


def picture(p):
    import numpy as np
    from PIL import Image
    return np.asarray(Image.open(p).convert('RGB')).astype(np.int16) if p.is_file() else None


def pdiff(a, b):
    if a is None or b is None or a.shape != b.shape:
        return (999, 999.0)
    d = abs(a - b)
    return int(d.max()), float(d.mean())


# ---- redraws ---------------------------------------------------------------------------------
CHECKS = dict(PSX_RW_LEAN_VERIFY='4', PSX_RW_RESTORE_VERIFY='4', PSX_PUBLISH_TRACK_VERIFY='4', PSX_REPLAY_COW_CHECK='1')


KEYS = ('compared', 'altered', 'longer', 'images', 'images_differing')


def redraw_run(b, name, scenes, seconds, keep):
    """Per scene, from the log's lines after each load. Two checks draw a job a second time and compare the streams
    word for word: compared; altered = same length, other content; longer = the lengths differ."""
    g = Game(b, G / f'tmp/redraw-{name}', settings('240'), STATES / 'cards', env=CHECKS, roomy=True)
    try:
        g.ready()
        for n in scenes:
            enter_scene(g, n); time.sleep(seconds)
        g.keys('')
        cow = g.call('render_replay', n=2)['cow']
        log = g.log_path.read_text(errors='replace').splitlines()
    finally:
        g.close()
    keep.write_text('\n'.join(l for l in log if re.search(r'LOADED slot|\[rw |\[publish track|\[gate fault', l)) + '\n')
    return dict(scenes=redraw_count(log, scenes), publishes_differing=sum('[publish track] slot' in l for l in log), surfaces_checked=cow['checks'], surfaces_differing=cow['check_bad'])


def compare_run(b, name, scenes, seconds, keep, extra):
    """The build's own comparison: every 4th job of a redraw thread drawn again by a forked process (PSX_RW_COMPARE)."""
    g = Game(b, G / f'tmp/compare-{name}', settings('240'), STATES / 'cards', env=dict(PSX_RW_COMPARE='4', **extra), roomy=True)
    try:
        g.ready()
        for n in scenes:
            enter_scene(g, n); time.sleep(seconds)
        g.keys('')
    finally:
        g.close()
    log = [l for l in g.log_path.read_text(errors='replace').splitlines() if '[rw' in l or 'LOADED slot' in l]
    keep.write_text('\n'.join(log) + '\n')
    tot = [tuple(map(int, m.groups())) for l in log if (m := re.search(r'jobs compared (\d+), differing (\d+), from a wrong processor state (\d+)', l))]
    return dict(totals=tot[-1] if tot else (0, 0, 0), lines=sum('[rw compare] job' in l and 'jobs compared' not in l for l in log), stale=[l for l in log if '[rw stale]' in l][-1:])


def cmd_compare(a):
    """Threads against forked workers, crowd included, and the proof that this sees a stale processor state."""
    b = Build(a.build); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True); bad = []
    scenes = a.scenes.split(',') if a.scenes else ORDER[:8]
    with Shared():
        r = compare_run(b, a.name, scenes, a.seconds, out / 'compare.log', {})
    print('compared, differing, wrong state:', r)
    if r['totals'][0] < 500: bad.append(f"only {r['totals'][0]} jobs compared")
    if any(r['totals'][1:]) or r['lines']: bad.append(f'differences: {r}')
    with Shared():
        p = compare_run(b, a.name, ['street', 'crowd'], a.seconds, out / 'stale.log', dict(PSX_RW_STALE='100'))
    print('with a stale state put in on purpose:', p)
    if not (p['totals'][1] or p['totals'][2] or p['lines']): bad.append('a stale state put in on purpose was not reported')
    print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad)))
    return 0 if not bad else 1


def redraw_count(log, scenes):
    out, scene, seen = {n: dict.fromkeys(KEYS, 0) for n in scenes}, None, {}
    for l in log:
        if m := re.search(r'LOADED slot (\d+)', l):
            scene = NAMES[int(m[1])]
        elif scene not in out:
            continue
        elif m := re.search(r'stream differs: words (\d+)/(\d+)', l):
            out[scene]['altered' if m[1] == m[2] else 'longer'] += 1
        elif m := re.search(r'\[rw restore (\d+)\].*checked (\d+): images differing (\d+), streams compared (\d+)', l):
            now = [int(x) for x in m.groups()[1:]]; was = seen.get(m[1], [0, 0, 0]); seen[m[1]] = now
            for k, x, y in zip(('images', 'images_differing', 'compared'), now, was):
                out[scene][k] += x - y
        elif m := re.search(r'\[rw lean (\d+)\] jobs \d+, checked (\d+)', l):
            out[scene]['compared'] += int(m[2]) - seen.get('lean' + m[1], 0); seen['lean' + m[1]] = int(m[2])
    return out


def cmd_redraw(a):
    """The builds' own exactness checks at 240 pictures a second, in both: restored images, published slots and
    surfaces must be exact; a redraw's stream drawn twice on one clock must repeat as often as the baseline's does."""
    A, B = Build(a.base), Build(a.cand)
    out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    scenes = a.scenes.split(',') if a.scenes else ORDER[:8]
    runs = dict(A=[], B=[])
    for r in range(a.reps):
        for w in 'AB':
            with Shared():
                runs[w].append(redraw_run(A if w == 'A' else B, a.name, scenes, a.seconds, out / f'{w}{r}.log'))
            print(w, r, json.dumps(runs[w][-1]), flush=True)
            (out / 'redraw.json').write_text(json.dumps(dict(base=A.identity(), cand=B.identity(), runs=runs), indent=1))
    return redraw_judge(runs, scenes)


def cmd_recount(a):
    """Judge kept redraw runs again from their logs (several folders are pooled)."""
    runs = dict(A=[], B=[])
    for d in map(Path, a.dirs):
        for w, rs in json.loads((d / 'redraw.json').read_text())['runs'].items():
            for i, r in enumerate(rs):
                runs[w].append(dict(r, scenes=redraw_count((d / f'{w}{i}.log').read_text().splitlines(), list(r['scenes']))))
    if a.aa:
        runs = dict(A=runs['A'][::2], B=runs['A'][1::2])
    return redraw_judge(runs, list(runs['A'][0]['scenes']))


def redraw_judge(runs, scenes):
    bad = []
    for n in scenes:
        t = {w: {k: sum(x['scenes'][n][k] for x in runs[w]) for k in KEYS} for w in 'AB'}
        of = {w: max(1, t[w]['compared']) for w in 'AB'}
        print(f"{n:9s} compared {t['A']['compared']}/{t['B']['compared']}, altered {t['A']['altered']}/{t['B']['altered']}, "
              f"other length {t['A']['longer']}/{t['B']['longer']}, images {t['A']['images']}/{t['B']['images']} differing {t['A']['images_differing']}/{t['B']['images_differing']}")
        if min(t['A']['compared'], t['B']['compared']) < 100 or not t['B']['images']:
            bad.append(f'{n}: too few checks (busy machine: --reps or --seconds)')
        if t['B']['images_differing']:
            bad.append(f'{n}: a restored image differs')
        for k, what in (('altered', 'streams with altered words'), ('longer', 'streams of another length')):
            ra, rb = t['A'][k] / of['A'], t['B'][k] / of['B']
            if rb > min(max(2 * ra, ra + (.003 if (n, k) == ('crowd', 'altered') else LIMIT[k])), ra + .25):
                bad.append(f'{n}: more {what} than the baseline ({100 * ra:.1f} -> {100 * rb:.1f} %)')
    all_ = {w: sum(x['scenes'][n]['altered'] for x in runs[w] for n in scenes) / max(1, sum(x['scenes'][n]['compared'] for x in runs[w] for n in scenes)) for w in 'AB'}
    print(f"all scenes altered {100 * all_['A']:.2f}/{100 * all_['B']:.2f} %")
    if all_['B'] > max(2 * all_['A'], all_['A'] + .003):
        bad.append(f"all scenes together: more streams with altered words than the baseline ({100 * all_['A']:.2f} -> {100 * all_['B']:.2f} %)")
    for x in runs['B']:
        if x['publishes_differing'] or x['surfaces_differing']:
            bad.append('a published slot or a surface differs')
    if not sum(x['surfaces_checked'] for x in runs['B']):
        bad.append('the surface check did not run')
    print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(dict.fromkeys(bad))))
    return 0 if not bad else 1


# Baseline against itself: altered at most 0.2 percent of a scene and none in the crowd (4,900 differing there, all of
# another length: one object of about 2,000 words is in one drawing and not in the other). longer is about half of all
# in the crowd, so that test is weak there; its limit for altered words is sharper (0 in 12,400 comparisons); restored images and altered words are the crowd's sharp ones.
LIMIT = dict(altered=.01, longer=.05)


# ---- saves -----------------------------------------------------------------------------------
PAD = dict(start=8, up=16, right=32, down=64, left=128, tri=4096, x=0x4000, sq=0x8000)


def tap(g, k, w=40):
    g.call('press', buttons=0xffff ^ PAD[k], frames=6); g.wait_frames(w)


def make_card(b):
    """The original game's own memory card save (Vanilla): end a level with every weapon, SAVE, confirm."""
    g = Game(b, G / 'tmp/card', settings('60'), STATES / 'cards', vanilla=True)
    try:
        g.ready(); g.slot('load', NAMES.index('blasts')); g.wait_frames(60); g.console('endlevel')
        time.sleep(6)
        for k in ('sq', 'x', 'x'):
            tap(g, k); time.sleep(4)
        g.shot(STATES / 'card.png')
    finally:
        g.close()
    d = STATES / 'cardsave'
    shutil.rmtree(d, ignore_errors=True); d.mkdir()
    for c in ('card1.mcd', 'card2.mcd'):
        shutil.copy2(g.cards / c, d / c)
    if b'BASLUS-00583' not in (d / 'card1.mcd').read_bytes()[:2048]:
        raise RuntimeError('no save on the card')


def load_card(*a, **k):
    with Shared():
        return _load_card(*a, **k)


def _load_card(b, work, cards, shot=None):
    g = Game(b, work, settings('60'), cards, vanilla=True)
    try:
        g.wait_frames(100)
        t = time.monotonic()
        while time.monotonic() - t < 60:
            s = g.state()
            if s['mode'] == 0 and s['phase'] == 2:
                break
            tap(g, 'start', 30)
        g.wait_frames(420); tap(g, 'start', 80); time.sleep(4)
        for k in ('down', 'down', 'x'):
            tap(g, k)
        time.sleep(3)
        if shot: g.shot(shot)
        tap(g, 'x')
        t = time.monotonic()
        while time.monotonic() - t < 45:
            if g.in_play():
                g.wait_frames(60)
                d = g.duke()
                return dict(level=g.state()['level'], health=d['health'], weapon=d['weapon'], raw=d['raw'],
                            card=sha(g.cards / 'card1.mcd')[:16])
            if g.state()['mode'] == 1 and g.state()['phase'] == 1:
                tap(g, 'x', 20)
            time.sleep(.3)
        return dict(error='the card did not load', state=g.state())
    finally:
        g.close()


def cmd_saves(a):
    A, B = Build(a.base), Build(a.cand)
    out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    res, bad = {}, []
    for who, b in (('A', A), ('B', B)):
        cards, card = STATES / 'cards', STATES / 'cardsave'
        if who == 'B' and a.damage:
            cards, card = G / 'tmp/damaged', G / 'tmp/damagedcard'
            for x, y in ((STATES / 'cards', cards), (STATES / 'cardsave', card)):
                shutil.rmtree(y, ignore_errors=True); shutil.copytree(x, y)
            for f in [*cards.rglob('*.pst'), card / 'card1.mcd']:
                d = bytearray(f.read_bytes()); n = 8192 + 700 if f.suffix == '.mcd' else len(d) // 2
                d[n] ^= 0x55; f.write_bytes(d)
        r = res[who] = dict(states={}, back={})
        for i, name in enumerate(NAMES):       # each into a fresh game, as after a new start
            conf = settings('original', cpu_timing='accurate')
            with Shared():
                dump = G / f'tmp/saves-dump'; shutil.rmtree(dump, ignore_errors=True); dump.mkdir()
                g = Game(b, G / f'tmp/saves-{who}', conf, cards, env=dict(PSX_VRAM_DUMP_DIR=str(dump), PSX_VRAM_DUMP_FRAMES='2'))
                try:
                    g.ready()
                    st0 = g.slot('load', i)
                    g.wait_frames(10); time.sleep(.3)
                    mem = (dump / 'ram-f2.bin').read_bytes()       # the same picture after the load in both builds
                    at = PLAYER & 0x1fffff
                    r['states'][name] = dict(ok=st0['last_ok'], modmem=[re.search(r'modmem=(\S+)', l)[1] for l in g.lines('modmem=')], level=g.state()['level'], **duke_of(mem[at:at + 0x3c0]))
                    if i < 2:                      # and what this build writes, for the other one to read
                        g.wait_frames(60); g.slot('save', 11); time.sleep(1.5)
                        d = out / f'back-{who}-{name}'; shutil.rmtree(d, ignore_errors=True); shutil.copytree(g.cards, d)
                        r['back'][name] = dict(level=g.state()['level'], room=g.duke()['room'], health=g.duke()['health'])
                except Exception as e:
                    r['states'][name] = dict(error=repr(e)[:200])
                finally:
                    g.close()
            r['settings'] = {k: v for k, v in player_profiles_flat(g.dir / 'profiles.json').items()}
        if a.no_card:
            r['card'] = {}
            print(who, json.dumps(r['states'])[:600], flush=True)
            continue
        try:
            r['card'] = load_card(b, G / f'tmp/card-{who}', card, out / f'card-{who}.png')
            if who == 'A':       # the bytes of Duke's record that two loads of the baseline agree on
                again = [load_card(b, G / f'tmp/card-{who}', card)['raw'] for _ in range(2)]
                one = bytes.fromhex(r['card']['raw'])
                same = [i for i in range(len(one)) if all(bytes.fromhex(x)[i] == one[i] for x in again)]
            r['card'] = dict(r['card'], raw=None, inventory=bytes(bytes.fromhex(r['card']['raw'])[i] for i in same).hex() if 'raw' in r['card'] else None,
                             bytes=len(same))
        except Exception as e:
            r['card'] = dict(error=repr(e)[:200])
        print(who, json.dumps(r['states'])[:600], r['card'], flush=True)
    recorded = json.loads((STATES / 'scenes.json').read_text())['scenes']
    for name in NAMES:
        x, y = res['A']['states'][name], res['B']['states'][name]
        if 'error' in y or x != y:
            bad.append(f'{name}: {y if "error" in y else {k: (x.get(k), y[k]) for k in y if x.get(k) != y[k]}}')
        if x.get('level') != recorded[name]['level']:
            bad.append(f'{name}: the baseline itself did not load it')
    if 'error' in res['B']['card'] or res['A']['card'] != res['B']['card']:
        bad.append(f"memory card: {res['A']['card']} against {res['B']['card']}")
    if res['A']['settings'] != res['B']['settings']:
        bad.append('settings came back changed: ' + ', '.join(k for k in set(res['A']['settings']) | set(res['B']['settings'])
                                                               if res['A']['settings'].get(k) != res['B']['settings'].get(k)))
    for name, want in res['B']['back'].items():     # not in the contract: can the player go back?
        g = Game(A, G / 'tmp/saves-back', settings('original', cpu_timing='accurate'), out / f'back-B-{name}')
        try:
            g.ready(); g.slot('load', 11)
            got = dict(level=g.state()['level'], room=g.duke()['room'], health=g.duke()['health'])
        except Exception as e:
            got = repr(e)[:200]
        finally:
            g.close()
        print(f'back: a {name} save of the candidate in the baseline: {"same" if got == want else (want, got)}', flush=True)
    (out / 'saves.json').write_text(json.dumps(res, indent=1))
    print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad)))
    return 0 if not bad else 1


def player_profiles_flat(f):
    out = {}

    def walk(k, v):
        if isinstance(v, dict):
            for a, b in v.items(): walk(f'{k}.{a}', b)
        else:
            out[k] = v
    walk('', json.loads(Path(f).read_text()))
    return out


# ---- soak ------------------------------------------------------------------------------------
LEVELS = [0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 21, 22, 23, 24, 25, 26, 27, 28, 29]
BAD_LOG = re.compile(r'assert|abort|segfault|SIGSEGV|fatal|corrupt|unknown dispatch|list error|desync|deadlock|\bstarv|sanitizer', re.I)


def soak(b, minutes, seed, work, rate='240', levels=LEVELS):
    """A seeded walk through the game: level changes, savestate loads and saves, spawned enemies, fire,
    menus, movies, live rate changes. Every step checks that the game still runs."""
    rnd, rows, fails = random.Random(seed), [], []
    g = Game(b, work, settings(rate), STATES / 'cards', roomy=True)
    turns = Turns(g)
    t0 = time.monotonic()
    done = collections.Counter()

    def rss():
        n = 0
        for p in g.group():
            try:
                n += int(re.search(r'Pss:\s+(\d+)', Path(f'/proc/{p}/smaps_rollup').read_text())[1])
            except (OSError, TypeError):
                pass                      # a redraw worker that just ended
        return n / 1024
    try:
        g.ready(); g.slot('load', 0); g.god()
        lap = 0
        while time.monotonic() - t0 < minutes * 60 and not fails:
            lap += 1
            order = list(levels); rnd.shuffle(order)
            for n in order:
                if time.monotonic() - t0 > minutes * 60:
                    break
                step = f'lap {lap} level {n}'
                try:
                    turns.turn()
                    took = g.level(n); done['levels'] += 1
                    g.god(); g.console('dnstuff')
                    for _ in range(rnd.choice((0, 6, 12))):
                        g.console(f'spawn enemy {rnd.choice((26, 57, 50))}'); done['spawns'] += 1
                    f0, tt = g.frame(), time.monotonic()
                    for words in rnd.sample(['play w dx=3', 'play mouse1 dx=3', 'play w shift', 'play s', 'play space w', 'play 5', 'play mouse1'], 4):
                        g.keys(words); time.sleep(1.5)
                    speed = (g.frame() - f0) / (time.monotonic() - tt)
                    g.keys('play')
                    if rnd.random() < .5:
                        g.slot('load', rnd.randrange(7)); done['loads'] += 1; g.god(); g.wait_frames(30)
                    if rnd.random() < .3:
                        g.slot('save', 11); g.wait_frames(20); g.slot('load', 11); done['saves'] += 1; done['loads'] += 1
                    if rnd.random() < .3:
                        g.keys('play esc'); time.sleep(.1); g.keys(''); time.sleep(1); g.keys('down'); time.sleep(.1); g.keys(''); time.sleep(.3); g.resume(); done['menus'] += 1
                    if rnd.random() < .15:
                        g.console('movie logo'); time.sleep(2); g.keys('esc'); time.sleep(.4); g.keys(''); time.sleep(.8); g.keys('play'); done['movies'] += 1
                    if rnd.random() < .3:
                        g.console(f"option frame_rate {rnd.choice(('60', '120', '240', 'original'))}"); done['rates'] += 1
                    g.wait_frames(20, 20)
                    rows.append(dict(t=round(time.monotonic() - t0), step=step, load_s=round(took, 1), fps=round(speed, 1), pss_mb=round(rss()),
                                     procs=len(g.group()), audio=g.call('audio_stats').get('out', {}).get('underruns')))
                    if speed < 57:
                        done['slow steps'] += 1
                except Exception as e:
                    fails.append(f'{step}: {e!r}; process {"gone" if g.p.poll() is not None else "alive"}')
                    break
        nv = subprocess.run(['journalctl', '-k', '--since', time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(time.time() - (time.monotonic() - t0)))],
                            capture_output=True, text=True).stdout
        if fails and ('NV_ERR_NO_MEMORY' in nv or 'Out of memory' in nv):
            fails.append('NOTE: the machine ran out of memory or video memory during this run; repeat it before judging the build')
        log = g.log_path.read_text(errors='replace').splitlines()
        bad = [l[:200] for l in log if BAD_LOG.search(l)]
    finally:
        turns.done()
        clean = g.close()
        shutil.copy2(g.log_path, (RAW / work.name.removeprefix('soak-')).with_suffix('.game.log'))
    # The same level one lap later, from the second lap on (the first one fills the caches).
    seen, steps = {}, []
    for r in rows:
        lap_, lev = map(int, re.findall(r'\d+', r['step']))
        if lap_ > 1:
            if lev in seen:
                steps.append((r['pss_mb'] - seen[lev]['pss_mb'], (r['t'] - seen[lev]['t']) / 60))
            seen[lev] = r
    growth = st.median(x / y for x, y in steps) if len(steps) >= 10 else None
    return dict(rows=rows, fails=fails, bad_log=collections.Counter(re.sub(r'[0-9a-fx]{4,}|\d+', '#', l) for l in bad).most_common(20),
                counts=dict(done), clean_exit=clean, minutes=(time.monotonic() - t0) / 60, 
                pss_growth_mb_min=growth, growth_pairs=len(steps), pss_mb_max=max([r['pss_mb'] for r in rows] or [0]))


# ---- verdicts --------------------------------------------------------------------------------
ROOT_GAME = Path(os.environ.get('GATE_DISC') or BASE_TREE.parent / 'game')
SPEED_LIMIT = 1.03        # documentation/704: within 3 percent. Never changed here.
QUIET_CORES = 5.0         # a window with more than this many cores busy elsewhere is measured again


T975 = {2: 12.71, 3: 4.30, 4: 3.18, 5: 2.78, 6: 2.57, 7: 2.45, 8: 2.36, 9: 2.31, 10: 2.26, 11: 2.23, 12: 2.2, 13: 2.18, 14: 2.16, 15: 2.14, 16: 2.13}


def fair(x, y):
    """Both halves of a pair ran under the same conditions: little load elsewhere, no brake, clocks within 3 percent.
    Measured, baseline against itself, 67 windows: the ratio spreads 3.6 percent without the clock rule, 2.4 with it."""
    return all(m['other_cores'] <= QUIET_CORES and m['braked'] == 0 for m in (x, y)) and abs(math.log(x['mhz'] / y['mhz'])) < .03


def same_rate(x, y):
    """The contract compares load at the same picture rate. When redraws are missing the emulation thread works more
    (baseline at 240, correlation -0.77), so a pair more than 5 percent apart says nothing about speed."""
    return abs(pics(x) - pics(y)) <= max(.05 * pics(x), .5)


def pair_ci(a, b):
    """Mean ratio b/a over launch pairs and its 95 percent interval (t, on logarithms)."""
    d = [math.log(y / x) for x, y in zip(a, b)]
    h = T975.get(len(d), 2.1) * st.stdev(d) / len(d) ** .5
    return math.exp(st.mean(d)), math.exp(st.mean(d) - h), math.exp(st.mean(d) + h)


def slow(m):
    """Presents later than one and a half intervals, a minute; the worst interval; half seconds under 54 updates a second (three missing)."""
    iv = m['intervals_ms']
    if len(iv) < 20:
        return None
    mid = st.median(iv) or 1
    late = sum(x > max(1.5 * mid, mid + 4) for x in iv)
    return dict(late_min=late * 60 / m['seconds'], worst=max(iv), p99=sorted(iv)[int(.99 * (len(iv) - 1))], low_steps=sum(x < 54 for x in m['steps']) * 60 / m['seconds'],
                missing=max(0.0, 60 - m['fps']))


def pics(m):
    """Pictures a second: distinct redraws, or in Vanilla (no redraws) what was presented."""
    return m['distinct_s'] if m['distinct_s'] > 0 else len(m['intervals_ms']) / m['seconds']


def judge(res, final=False):
    """Pass needs the whole 95 percent interval within the limit. Not shown: more pairs are needed (speed --more)."""
    A, B = res['launches']['A'], res['launches']['B']
    lines, bad = [], []
    lines.append(f"{'scene':10s} {'emulation thread %':>19s} {'ratio (95% interval)':>24s} {'cycles':>7s} {'pictures/s':>13s} "
                 f"{'late/min':>13s} {'worst ms':>13s} {'low steps':>11s} {'99% ms':>11s}  verdict")
    for name in res['scenes']:
        pairs = [(x[name], y[name]) for x, y in zip(A, B) if name in x and name in y and fair(x[name], y[name])]
        a, b = [p[0] for p in pairs], [p[1] for p in pairs]
        if len(a) < 3 or len(b) < 3:
            bad.append(f'{name}: only {len(a)} pairs on a quiet machine'); continue
        key = lambda m: m['main_pct'] * 60 / m['fps']      # per 60 updates: a slow build cannot look light
        same = [p for p in pairs if same_rate(*p)]
        da, db = st.mean(pics(m) for m in a), st.mean(pics(m) for m in b)
        if len(same) < 3:
            bad.append(f'{name}: {"PICTURE RATE, " if db < min(pics(m) for m in a) - .01 * da else ""}only {len(same)} pairs at the same picture rate ({st.mean(pics(m) for m in a):.0f} against {st.mean(pics(m) for m in b):.0f} a second)'); continue
        r, lo, hi = pair_ci([key(p[0]) for p in same], [key(p[1]) for p in same])
        cy = st.mean(m['mcycles_frame'] for m in b) / st.mean(m['mcycles_frame'] for m in a)
        why = []
        if lo > SPEED_LIMIT or r > SPEED_LIMIT and final:
            why.append('SPEED')
        elif hi > SPEED_LIMIT:
            why.append('speed not shown (interval crosses 3%)')
        if da > 5 and db < min(pics(m) for m in a) - .01 * da:
            why.append('PICTURE RATE')
        sa, sb = [slow(m) for m in a], [slow(m) for m in b]
        cells = ['-', '-', '-', '-']
        if all(sa) and all(sb):
            for i, (k, name2, floor) in enumerate((('late_min', 'LATE FRAMES', 6), ('worst', 'WORST FRAME', 2), ('low_steps', 'GAME SPEED', 6), ('p99', 'FRAME TAIL', 1))):
                va, vb = [x[k] for x in sa], [x[k] for x in sb]
                cells[i] = f'{st.mean(va):.1f}/{st.mean(vb):.1f}'
                # worse than the baseline's own launches: the mean beyond their mean plus two standard errors
                # of a mean of this many launches (and beyond the clock's own step), and the middle beyond their worst
                # quarter; one odd launch on either side does not decide.
                se = (st.stdev(va) ** 2 / len(va) + st.stdev(vb) ** 2 / len(vb)) ** .5
                if st.mean(vb) > st.mean(va) + 2 * se + floor / len(vb) and st.median(vb) > sorted(va)[int(.75 * (len(va) - 1))] + (1 if k == 'worst' else 0):
                    why.append(name2)
        lines.append(f"{name:10s} {st.mean(m['main_pct'] for m in a):8.2f} -> {st.mean(m['main_pct'] for m in b):6.2f}  {r:7.3f} ({lo:.3f}-{hi:.3f}) n{len(same):<2d} {cy:7.3f} "
                     f"{da:6.1f}/{db:6.1f} {cells[0]:>13s} {cells[1]:>13s} {cells[2]:>11s} {cells[3]:>11s}  {'pass' if not why else ', '.join(why)}")
        if why:
            bad.append(f"{name}: {', '.join(why)}")
    each = [[math.log(q[n]['main_pct'] / q[n]['fps'] * m[n]['fps'] / m[n]['main_pct']) for m, q in zip(A, B) if n in m and n in q and fair(m[n], q[n]) and same_rate(m[n], q[n])]
            for n in res['scenes']]
    each = [d for d in each if len(d) > 2] or [[0, 0, 0]]
    mid, half = st.mean(st.mean(d) for d in each), 2 * sum(st.variance(d) / len(d) for d in each) ** .5 / len(each)
    lines.append(f"all scenes together: ratio {math.exp(mid):.4f} ({math.exp(mid - half):.4f}-{math.exp(mid + half):.4f}); "
                 f"unclean exits A {sum(not x['_clean_exit'] for x in A)} B {sum(not x['_clean_exit'] for x in B)}")
    if math.exp(mid - half) > SPEED_LIMIT:
        bad.append(f'all scenes together: SPEED ({math.exp(mid):.3f})')
    if any(not x['_clean_exit'] for x in B) and all(x['_clean_exit'] for x in A):
        bad.append('the candidate did not close cleanly')
    res['undecided'] = und = [x.split(':')[0] for x in bad if 'only ' in x or 'not shown' in x]
    hard = [x for x in bad if x.split(':')[0] not in und or any(w in x for w in ('SPEED', 'LATE', 'WORST', 'RATE'))]
    lines.append('ROW ' + ('PASS' if not bad else ('FAIL: ' if hard else 'NOT SHOWN: ') + '; '.join(bad)))
    return '\n'.join(lines), not bad


def cmd_speed(a):
    A, B = Build(a.base), Build(a.cand)
    out = RAW / a.name
    out.mkdir(parents=True, exist_ok=True)
    f = out / f'speed-{"vanilla" if a.vanilla else a.rate}.json'
    scenes = a.scenes.split(',') if a.scenes else (VSCENES if a.vanilla else ORDER)
    res = json.loads(f.read_text()) if f.is_file() and a.more else dict(
        base=A.identity(), cand=B.identity(), rate=a.rate, vanilla=a.vanilla, seconds=a.seconds, scenes=scenes, launches=dict(A=[], B=[]),
        started=time.strftime('%Y-%m-%d %H:%M:%S'), settings_sha=sha(G / 'settings.json'), states_sha=sha(STATES / 'scenes.json'))
    done = len(res['launches']['A'])

    def every(tag, name, got):         # every window, quiet or not, one line each
        keep = ('main_pct', 'fps', 'other_cores', 'braked', 'mhz', 'load1', 'distinct_s', 'loud')
        with open(out / f'windows-{"vanilla" if a.vanilla else a.rate}.jsonl', 'a') as w:
            w.write(json.dumps(dict(pair=tag, scene=name, at=time.strftime('%H:%M:%S'), **{k: {x: m[x] for x in keep} for k, m in got.items()})) + '\n')
    for r in range(done, done + max(a.launches, a.most)):
        todo = scenes
        if r >= done + a.launches:            # one look, then all the further pairs, only where the interval crosses the
            if r == done + a.launches:        # limit (looking after each pair and stopping at a good one would favor a pass)
                judge(res); more = [n for n in scenes if n in res['undecided']]
            todo = more
            if not todo:
                break
        m = run_pair(dict(A=A, B=B), str(r), a.rate, todo, a.seconds, G / f'tmp/{a.name}-{"v" if a.vanilla else a.rate}', a.vanilla, out if r == 0 else None, every, pin=ECORES if a.ecores else PCORES)
        for w in 'AB':
            res['launches'][w].append(m[w])
        f.write_text(json.dumps(res))
        print(f'  pair {r}: ' + ' '.join(f"{n} {m['A'][n]['main_pct']:.1f}/{m['B'][n]['main_pct']:.1f}{'!' if m['A'][n]['loud'] or m['B'][n]['loud'] else ''}" for n in todo)
              + f"; measured again {[x[0] for x in m['A']['_rejected']]}; lock waited/held {m['A']['_held']}", flush=True)
    text, ok = judge(res, final=True)
    if a.ecores:
        text, ok = text.replace('\nROW ', '\nINFORMATION ONLY (efficiency cores): '), True
    print(text)
    (f.with_suffix('.txt')).write_text(text + '\n')
    return 0 if ok else 1


def main():
    signal.signal(signal.SIGTERM, lambda *_: sys.exit('terminated'))      # so that every game is closed
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = p.add_subparsers(dest='cmd', required=True)
    q = s.add_parser('scenes'); q.add_argument('base'); q.add_argument('--no-card', action='store_true', help='without the Vanilla memory card save')
    q = s.add_parser('speed'); q.add_argument('base'); q.add_argument('cand'); q.add_argument('--name', required=True)
    q.add_argument('--rate', default='60'); q.add_argument('--launches', type=int, default=8)
    q.add_argument('--most', type=int, default=20, help='pairs at most, for the scenes that stay undecided'); q.add_argument('--seconds', type=float, default=5)
    q.add_argument('--scenes', default=''); q.add_argument('--vanilla', action='store_true'); q.add_argument('--more', action='store_true'); q.add_argument('--ecores', action='store_true', help='on the efficiency cores: information, no verdict')
    q = s.add_parser('soak'); q.add_argument('build'); q.add_argument('--name', required=True); q.add_argument('--minutes', type=float, default=60)
    q.add_argument('--seed', type=int, default=1); q.add_argument('--levels', default='', help='only these (self-tests)')
    q.add_argument('--base', type=Path, help="the baseline's soak.json: its log lines are known")
    q = s.add_parser('judge'); q.add_argument('file', type=Path)
    extra(s)
    a = p.parse_args()
    signal.signal(signal.SIGTERM, lambda *x: sys.exit('stopped'))     # the finally blocks close the game
    before = player_digest()
    try:
        return HANDLERS[a.cmd](a)
    finally:
        if player_digest() != before:
            print('PLAYER FILES CHANGED (by the player, or by this run: check)', flush=True)


def cmd_soak(a):
    r = soak(Build(a.build), a.minutes, a.seed, G / f'tmp/soak-{a.name}', levels=[int(x) for x in a.levels.split(',')] if a.levels else LEVELS)
    out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    (out / 'soak.json').write_text(json.dumps(r, indent=1))
    bad = list(r['fails'])
    if not r['clean_exit']: bad.append('did not close cleanly')
    if r['pss_growth_mb_min'] is None: bad.append('too short to judge memory (three laps are needed)')
    if r['pss_growth_mb_min'] and r['pss_growth_mb_min'] > 10: bad.append(f"memory grew {r['pss_growth_mb_min']:.1f} MB a minute")
    known = {l for l, _ in json.loads(a.base.read_text())['bad_log']} if a.base else None
    new = [l for l, _ in r['bad_log'] if known is not None and l not in known]
    if new: bad.append('log lines the baseline does not write: ' + ' | '.join(new)[:400])
    print(json.dumps({k: v for k, v in r.items() if k != 'rows'}, indent=1))
    print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad)))
    return 0 if not bad else 1


def cmd_setup(a):
    """A release folder's own first start, once, on 6 processors under the shared lock: a private copy of the release
    with the disc in it, and the data folder with the library it makes. Prints the build spec for the other commands."""
    rel, data = G / 'rel' / a.name, G / 'rel' / f'{a.name}-data'
    if rel.exists() or data.exists():
        raise SystemExit(f'{rel} or its data exists already')
    shutil.copytree(a.release, rel)
    for f in ROOT_GAME.iterdir():
        if f.suffix.lower() in ('.bin', '.cue', '.img', '.ccd', '.chd'):
            shutil.copy2(f, rel / 'game' / f.name)
    port, lk = free_port()
    e = {k: v for k, v in os.environ.items() if not k.startswith(('DNTTK_', 'PSX_')) and k not in ('DISPLAY', 'WAYLAND_DISPLAY')}
    e.update(DNTTK_DATA_DIR=str(data), SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy')
    t = time.monotonic()
    with Shared():
        p = subprocess.Popen(['nice', str(rel / 'duke-ttk'), '--debug-port', str(port)], env=e, stdout=(RAW / f'setup-{a.name}.log').open('w'),
                             stderr=subprocess.STDOUT, start_new_session=True, preexec_fn=lambda: os.sched_setaffinity(0, sorted(ALL)[:6]))
        try:
            while time.monotonic() - t < 3000:
                if p.poll() is not None:
                    raise SystemExit(f'the first start ended with {p.returncode}: raw/setup-{a.name}.log')
                try:
                    if owned(port, p.pid) and request(dict(cmd='frame'), port)['frame'] > 120 and (data / PROGRAM).is_file():
                        break
                    time.sleep(1)
                except Exception:
                    time.sleep(1)
            took = time.monotonic() - t
            try:
                owned(port, p.pid) and request(dict(cmd='quit'), port)
            except Exception:
                pass
            print('closed after quit, exit code', p.wait(60))
        finally:
            if p.poll() is None:
                os.killpg(p.pid, signal.SIGKILL)
    print(f'first start to a running game: {took:.0f} s (6 processors, loaded machine)')
    print(f'split:{rel}:{data}')
    return 0


def cmd_try(a):
    """One short run: start, a level from the title, a saved scene, a clean close with nothing left running. No speed."""
    b = Build(a.build); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    bad = []
    with Shared():
        g = Game(b, G / f'tmp/try-{a.name}', settings('60'), STATES / 'cards', roomy=True)
        clean = False
        try:
            print(f'started in {g.start_seconds:.0f} s; runs', os.readlink(f'/proc/{g.pid}/exe').replace(str(G), 'gate'))
            g.ready(); g.boot(); f = g.frame(); g.wait_frames(300)
            print('level from the title:', g.state(), f'frames {f} -> {g.frame()}, health', g.duke()['health'])
            if not g.in_play():
                bad.append('not in a level')
            enter_scene(g, a.scene); g.keys(''); g.wait_frames(300)
            want = SCENES[a.scene][1]
            print(f'scene {a.scene}:', g.state(), 'health', g.duke()['health'])
            if not g.in_play() or g.state()['level'] != want:
                bad.append(f'scene {a.scene} is not running (level {want} wanted)')
        finally:
            clean = g.close()
            shutil.copy2(g.log_path, out / 'try.log')
    left = [d.name for d in Path('/proc').iterdir() if d.name.isdigit() and str(g.dir) in cmdline(d)]
    print('close:', g.exit, '| processes left:', left or 'none')
    if not clean:
        bad.append('no clean close')
    if left:
        bad.append('processes left behind')
    print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad)))
    return 0 if not bad else 1


# ---- what the release work found (rows of 2026-12-26) ------------------------------------------
def cmd_ring(a):
    """D23AW1: the pause page opened at the level 4 tower in the Classic renderer. The game's picture list must stay
    whole ('dma: GPU list' and 'GP0 0x' lines) and the menu font in video memory unchanged."""
    b = Build(a.build); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    conf = settings('120', world_renderer='classic'); rnd = random.Random(4); bad = []; opened = 0
    with Shared():
        g = Game(b, G / f'tmp/ring-{a.name}', conf, STATES / 'cards', roomy=True)
        try:
            g.ready(); g.boot(); g.level(4); g.god(); g.keys('play'); g.console('renderer classic'); g.wait_frames(60)
            font = lambda: g.call('vram_peek', x=960, y=8, w=32, h=32)['hex']
            broken = lambda: len(g.lines('dma: GPU list')) + len(g.lines('GP0 0x'))
            ref, was = font(), broken(); g.shot(out / 'tower.png')
            for i in range(a.openings):
                x, z = ((21340, 5316), (21746, 6267), (21500, 5700), (22000, 7000))[i % 4]
                g.goto(f'4 at {x} -4700 {z} facing {(i // 4 * 45) % 360} quiet')
                g.keys(rnd.choice(('play dx=6', 'play w dx=5', 'play mouse1 dx=-7'))); time.sleep(rnd.uniform(.15, .5))
                for _ in range(8):
                    g.keys('esc'); time.sleep(.05); g.keys(''); time.sleep(.5)
                    if g.u(0x800be56a, 2):
                        opened += 1; break
                if i == 0:
                    g.shot(out / 'page.png')
                g.resume()
                if broken() != was:
                    bad.append(f'opening {i + 1}: {broken() - was} broken lists'); was = broken()
                if font() != ref:
                    bad.append(f'opening {i + 1}: the menu font is lost'); break
        except Exception as e:
            bad.append(repr(e)[:200])
        finally:
            if not g.close(): bad.append('no clean close')
            shutil.copy2(g.log_path, out / 'ring.log')
    if opened < a.openings and not bad:
        bad.append(f'only {opened} openings')
    print(f'{opened} page openings'); print('ROW ' + ('PASS' if not bad else f'FAIL: {len(bad)} events: ' + '; '.join(bad[:6])))
    return 0 if not bad else 1


POINTER_LEVELS = [0, 4, 5, 9, 22, 23, 24, 26]


def cmd_mkloads(a):
    """One state per level with pointers into added memory, by the baseline, saved in another order than the loads run."""
    d = STATES / 'loads'; shutil.rmtree(d, ignore_errors=True)
    with Shared():
        g = Game(Build(a.base), G / 'tmp/mkloads', settings('60'), None, roomy=True)
        try:
            g.ready(); g.boot()
            for i, n in reversed(list(enumerate(POINTER_LEVELS))):
                g.level(n); g.god(); g.keys('play'); g.wait_frames(90); g.slot('save', i); print('saved', n, flush=True)
            time.sleep(1)
        finally:
            g.close()
        shutil.copytree(g.cards, d)
    return 0


def cmd_mkvan(a):
    """The arena saved by the baseline in Vanilla itself (slot 7): no Modernized costume in it, so nothing may differ."""
    with Shared():
        g = Game(Build(a.base), G / 'tmp/mkvan', settings('60'), None, vanilla=True, roomy=True)
        try:
            g.ready(); t = time.monotonic()
            while not g.in_play() and time.monotonic() - t < 100:      # title and briefing by the pad
                tap(g, 'start', 40); tap(g, 'x', 40)
            for slot, n in [(i, n) for i, n in enumerate(POINTER_LEVELS) if a.levels] or [(7, 22)]:
              g.level(n); g.god(); g.wait_frames(1500)     # no disc reading left
              for _ in range(200):              # at the game's own wait for the next picture, as make_scenes
                g.slot('save', slot); pc = g.lines(f'SAVED slot {slot} ')[-1].split('pc=')[1].split()[0]
                if pc.startswith('0x800AF0'): break
                g.wait_frames(5)
              time.sleep(1); print(n, g.state(), pc, flush=True)
        finally:
            g.close()
        to = STATES / ('vanloads' if a.levels else 'vancards')
        shutil.rmtree(to, ignore_errors=True); shutil.copytree(g.cards, to)
    return 0


def cmd_warm(a):
    """Every scene level's wall-light bake computed by this build into its own folder; the seconds each took."""
    b = Build(a.build); d = bakes(b)
    with Shared():
        g = Game(b, G / f'tmp/warm-{d.name}', settings('60'), STATES / 'cards', roomy=True)
        try:
            g.ready()
            for n in ORDER[:8]:
                k = len(g.lines('after the load')); g.slot('load', NAMES.index(n)); t = time.monotonic()
                while len(g.lines('after the load')) == k and time.monotonic() - t < 100: time.sleep(.2)
                print(n, *[l[-150:] for l in g.lines('after the load')[k:]], *[l[-150:] for l in g.lines('baked in')[-1:]], flush=True)
        finally:
            g.close()
    print(d, sum(1 for _ in d.glob('*.bake')), 'bakes')
    return 0


FIRST = ['street', 'lava', 'crowd']        # the longest bakes


class BakeCpu:
    """CPU seconds of the bake's own threads (nice 19, new since the load). The wall time jumps by seconds in both
    programs when the game falls behind, because the bake then steps back (D23AF1)."""
    def __init__(self, pid):
        import threading
        self.pid, self.stop, self.old, self.seen = pid, False, set(os.listdir(f'/proc/{pid}/task')), {}
        self.t = threading.Thread(target=self.run, daemon=True); self.t.start()

    def run(self):
        while not self.stop:
            for i in set(os.listdir(f'/proc/{self.pid}/task')) - self.old:
                try:
                    x = Path(f'/proc/{self.pid}/task/{i}/stat').read_text(); f = x[x.rindex(')') + 2:].split()
                    if int(f[16]) == 19: self.seen[i] = int(Path(f'/proc/{self.pid}/task/{i}/schedstat').read_text().split()[0]) / 1e9
                except (OSError, ValueError, IndexError): pass
            time.sleep(.02)

    def total(self):
        self.stop = True; self.t.join(); return sum(self.seen.values())


def cmd_firstvisit(a):
    """What a new player has: a level opened for the first time, no kept wall light on either side. From the load on:
    late pictures, the worst and the 99 percent interval, the game's own speed, and the seconds until the light is
    finished. Both builds in turn in one hold of the lock, a level a hold. Rules of pace: those of the speed row."""
    B = dict(A=Build(a.base), B=Build(a.cand)); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    res = {n: dict(A=[], B=[]) for n in FIRST}; again = 0
    for r in range(a.launches):
        games = {}
        try:
            for w in 'AB':
                d = G / f'tmp/firstbake-{w}'; shutil.rmtree(d, ignore_errors=True); d.mkdir()
                games[w] = Game(B[w], G / f'tmp/{a.name}-{w}', settings(a.rate), STATES / 'cards', roomy=True, env=dict(DNTTK_LAMP_BAKE_CACHE=str(d)))
                games[w].ready(); os.killpg(games[w].p.pid, signal.SIGSTOP)
            for i, n in enumerate(FIRST):
                for attempt in range(3):
                    got = {}
                    with Alone():
                        for w in ('AB' if (i + r) % 2 == 0 else 'BA'):
                            g = games[w]; os.killpg(g.p.pid, signal.SIGCONT)
                            if attempt:      # a repeat is a first visit too: away to another level, and the kept light gone
                                g.slot('load', NAMES.index('library')); time.sleep(4)
                            for f in (G / f'tmp/firstbake-{w}').glob('*.bake'): f.unlink()
                            k = len(g.lines('baked in')); cpu = BakeCpu(g.pid); g.slot('load', NAMES.index(n))
                            g.keys(SCENES[n][4]); m = measure(g, 14)      # the same stretch in both, longer than a bake
                            t = time.monotonic()
                            while len(g.lines('baked in')) == k and time.monotonic() - t < 15: time.sleep(.1)
                            p = g.lines('published'); m['light_s'] = int(re.search(r'published (\d+)', p[-1])[1]) / 1000 if len(g.lines('baked in')) > k else None
                            m['bake_cpu'] = cpu.total(); m['baked_ms'] = int(re.search(r'baked in (\d+)', g.lines('baked in')[-1])[1]) if len(g.lines('baked in')) > k else None
                            g.keys(''); got[w] = m; os.killpg(g.p.pid, signal.SIGSTOP)
                    if fair(*got.values()): break
                    again += 1
                for w in 'AB': res[n][w].append(got[w])
        finally:
            for w, g in games.items():
                try: os.killpg(g.p.pid, signal.SIGCONT)
                except ProcessLookupError: pass
                time.sleep(.3); g.close()
        print('  pair', r, {n: [res[n][w][-1]['light_s'] for w in 'AB'] for n in FIRST}, flush=True)
        (out / 'first.json').write_text(json.dumps(res))
    bad, short = [], []
    print(f"{'level':8s} {'pairs':>5s} {'light s':>13s} {'ratio (95%)':>20s} {'late/min':>13s} {'worst ms':>13s} {'99% ms':>11s} {'low steps':>11s}   measured again {again}")
    for n in FIRST:
        pairs = [(x, y) for x, y in zip(res[n]['A'], res[n]['B']) if fair(x, y)]
        lit = [(x['light_s'], y['light_s']) for x, y in pairs if x['light_s'] and y['light_s']]; work = [(x['bake_cpu'], y['bake_cpu']) for x, y in pairs if x['light_s'] and y['light_s']]
        if len(lit) < 3: short.append(f'{n}: only {len(lit)} pairs'); continue
        q, lo, hi = pair_ci(*zip(*lit)); cq, clo, chi = pair_ci(*zip(*work)); cells = {}
        for key, name, floor in (('late_min', 'LATE FRAMES', 6), ('worst', 'WORST FRAME', 2), ('p99', 'FRAME TAIL', 1), ('low_steps', 'GAME SPEED', 6)):
            sl = [(slow(x), slow(y)) for x, y in pairs]; sl = [z for z in sl if all(z)]
            if len(sl) < 3: short.append(f'{n}: too few pictures for {key}'); cells[key] = '-'; continue
            va, vb = [z[0][key] for z in sl], [z[1][key] for z in sl]; cells[key] = f'{st.mean(va):.1f}/{st.mean(vb):.1f}'
            se = (st.stdev(va) ** 2 / len(va) + st.stdev(vb) ** 2 / len(vb)) ** .5
            if st.mean(vb) > st.mean(va) + 2 * se + floor / len(vb) and st.median(vb) > sorted(va)[int(.75 * (len(va) - 1))] + (1 if key == 'worst' else 0): bad.append(f'{n}: {name}')
        if lo > SPEED_LIMIT: bad.append(f'{n}: the light is finished later ({q:.2f} times)')
        if clo > SPEED_LIMIT: bad.append(f'{n}: the bake takes more CPU ({cq:.3f})')
        elif chi > SPEED_LIMIT: short.append(f'{n}: CPU of the bake not shown within 3%')
        print(f"{n:8s} {len(pairs):5d} {st.mean(x for x, _ in lit):6.2f}/{st.mean(y for _, y in lit):6.2f} {q:7.3f} ({lo:.3f}-{hi:.3f}) bake CPU {st.mean(x for x, _ in work):.1f}/{st.mean(y for _, y in work):.1f} s {cq:.3f} ({clo:.3f}-{chi:.3f}) {cells['late_min']:>13s} {cells['worst']:>13s} {cells['p99']:>11s} {cells['low_steps']:>11s}")
    print('ROW ' + ('FAIL: ' + '; '.join(bad + short) if bad else 'NOT SHOWN: ' + '; '.join(short) if short else 'PASS'))
    return 0 if not bad and not short else 1


def pointers(f):
    """The words in a state's RAM that point at the start of a block of added memory, and the bytes there."""
    import bisect, struct
    from pst import state
    s, blocks, data, _, _ = state(f); r = []; ram = s[2]
    w = lambda a: struct.unpack_from('<I', ram, a & 0x1fffff)[0]
    # On a challenge stage only Duke's two joint tables count (the stage's and the one he wears). An older copy of the
    # table lies in memory that the game has since given to a free list; nothing refers to it (looked up 2026-12-26).
    tables = [w(w(0x800ddb14) + 4), w(PLAYER + 0x40)] if w(0x800be570) >= 22 else None
    for o in range(0x10000, 0x1ff000, 4):          # above the start-up's own stack
        if tables and not any(t <= (o | 0x80000000) < t + 0x44 + 0x28 * 19 for t in tables):
            continue
        v = struct.unpack_from('<I', ram, o)[0]
        if v >> 24 == 0x9f and (v & 0xffffff) < len(data):
            q = v & 0xffffff
            blk = next((x for x in blocks if x[0] <= q < x[0] + x[1]), None)
            if blk and not q & 15 and (q == blk[0] or blk[1] == 0x9840):
                r.append((o | 0x80000000, data[q:q + 8]))
    return r


def cmd_loads(a):
    """D22K1: every ordered pair of the pointer levels loaded one after the other. The right level, alive, and every
    saved pointer names the same bytes as when it was saved."""
    b = Build(a.build); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True)
    n = len(POINTER_LEVELS); adj = {x: [y for y in range(n) if y != x] for x in range(n)}; st_, order = [0], []
    while st_:                                  # every ordered pair once
        if adj[st_[-1]]: st_.append(adj[st_[-1]].pop())
        else: order.append(st_.pop())
    order = order[::-1]; words = {i: pointers(next((STATES / 'loads').glob(f'**/state_*_slot{i:02d}.pst'))) for i in range(n)}
    bad, res, k = [], [], 0
    while k < len(order) and sum('STOPPED' in x[2] for x in res) < 5:       # five stops are proof enough
        with Shared():
            g = Game(b, G / f'tmp/loads-{a.name}', settings('240', a.view), STATES / 'loads', roomy=True)
            try:
                g.ready(); g.boot(); g.level(6); g.god(); g.wait_frames(120)       # its own blocks first
                while k < len(order):
                    i, frm = order[k], POINTER_LEVELS[order[k - 1]] if k else 6; k += 1
                    try:
                        g.slot('load', i); g.wait_frames(60)
                        s = g.state(); r = 'ok' if s['level'] == POINTER_LEVELS[i] else f"level {s['level']}"
                        wrong = [hex(o) for o, v in words[i] if (w := g.u(o)) >> 24 == 0x9f and g.ram(w, 8) != v]
                        if wrong: r = f'{len(wrong)} wrong pointers {wrong[:3]}'
                    except Exception as e:
                        time.sleep(1); f = g.lines('FATAL'); r = f'GAME STOPPED {f[0][:80] if f else repr(e)[:80]}'
                    res.append((frm, POINTER_LEVELS[i], r))
                    if r != 'ok': bad.append(f'{frm} to {POINTER_LEVELS[i]}: {r}')
                    if 'STOPPED' in r: break
            finally:
                clean = g.close(); shutil.copy2(g.log_path, out / f'loads-{k}.log')
    (out / 'loads.json').write_text(json.dumps(res))
    print(f'{len(res)} loads, pointers checked {({POINTER_LEVELS[i]: len(w) for i, w in words.items()})}')
    print('ROW ' + ('PASS' if not bad else f'FAIL: {len(bad)} of {len(res)}: ' + '; '.join(bad[:8])))
    return 0 if not bad else 1


def key(g, w, t=.6):
    g.keys(w); time.sleep(.05); g.keys(''); time.sleep(t)


def cmd_session(a):
    """Settings confirmed in the menu and best times, each written several times in one run, then kept after quitting."""
    b = Build(a.build); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True); bad = []
    with Shared():
        g = Game(b, G / f'tmp/session-{a.name}', settings('60'), STATES / 'cards', roomy=True)
        side, prof = g.dir / 'profiles.json.menu-settings', g.dir / 'profiles.json'
        flat = lambda f: player_profiles_flat(f) if f.is_file() else {}
        times = lambda: next((f.read_text() for f in g.dir.rglob('ttk-best-times.txt')), '')
        try:
            g.ready(); g.boot(); seen, was = [], None
            for i in range(a.times):
                key(g, 'esc', 1.2)
                for _ in range(2): key(g, 'down', .3)
                key(g, 'enter', 1.2); key(g, 'enter', 1)
                for _ in range(3): key(g, 'down', .3)
                key(g, 'left' if i % 2 else 'right'); key(g, 'enter', 1); now = flat(side)
                if was is not None:
                    d = {k: (was.get(k), now.get(k)) for k in set(was) | set(now) if was.get(k) != now.get(k)}
                    seen.append(d)
                    if len(d) != 1 or list(d) != list(seen[0]): bad.append(f'write {i + 1}: changed {d}')
                was = now; g.resume()
            print('settings writes:', [list(d.items()) for d in seen])
            got = []
            for level, wait in ((0, 9), (1, 9), (0, 5), (1, 5), (0, 1), (1, 1)):      # never the same level twice running: its clock would go on
                g.level(level); g.keys('play'); time.sleep(wait); g.console('endlevel'); time.sleep(6)
                got.append(times().split('\n')[:-1])
            print('best times after each finish:', got)
            v = [{tuple(l.split()[:2]): int(l.split()[2]) for l in x} for x in got]
            k0, k1 = ('0', '1'), ('1', '1')
            if ([len(x) for x in v] != [1, 2, 2, 2, 2, 2] or not v[0][k0] == v[1][k0] > v[2][k0] == v[3][k0] > v[4][k0] == v[5][k0]
                    or not v[1][k1] == v[2][k1] > v[3][k1] == v[4][k1] > v[5][k1]):
                bad.append('best times are not kept as they should')
            g.shot(out / 'best.png')
        except Exception as e:
            bad.append(repr(e)[:200])
        finally:
            if not g.close(): bad.append('no clean close')
            shutil.copy2(g.log_path, out / 'session.log')
        k = list(seen[-1])[0] if seen and seen[-1] else None
        kept = {x: y for x, y in flat(prof).items() if k and x.endswith(k.split('.')[-1]) and 'modernized' in x}
        print('after quitting:', kept, 'wanted', was.get(k) if k else None)
        if not k or str(was.get(k)) not in map(str, kept.values()): bad.append('the last setting was not kept')
        left = [str(f.relative_to(g.dir)) for f in g.dir.rglob('*') if f.suffix in ('.tmp', '.part')]
        if left: bad.append(f'temporary files left: {left}')
    print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad)))
    return 0 if not bad else 1


def cmd_levelselect(a):
    """D08G10: does LEVEL SELECT show the levels' pictures? Missing ones are a loss for the player of the baseline."""
    import numpy as np
    b = Build(a.build); out = RAW / a.name; out.mkdir(parents=True, exist_ok=True); shots = []
    with Shared():
        g = Game(b, G / f'tmp/ls-{a.name}', settings('60'), STATES / 'cards', roomy=True)
        try:
            g.ready(); g.boot(); g.console('dnlevels'); key(g, 'esc', 1.2)
            for _ in range(5): key(g, 'down', .3)
            key(g, 'enter', 1.5)
            for i in range(20):
                g.shot(out / f'row{i}.png'); shots.append(picture(out / f'row{i}.png')); key(g, 'down', .5)
        finally:
            g.close()
    h, w, _ = shots[0].shape; box = [x[int(h * .24):int(h * .50), int(w * .655):int(w * .855)] for x in shots]
    step = [float(abs(x - y).mean()) for x, y in zip(box, box[1:])]
    n = sum(x > 8 for x in step)
    print(f'picture area changes from row to row: {[round(x, 1) for x in step]}')
    print('ROW PASS: the level pictures are there' if n >= 15 else f'ROW LOSS: names only, no level pictures ({n} of {len(step)} rows change the picture area)')
    return 0 if n >= 15 else 1


def cmdline(d):
    try:
        return (d / 'cmdline').read_bytes().replace(b'\0', b' ').decode(errors='replace')
    except OSError:
        return ''


def cmd_judge(a):
    text, ok = judge_picture(a.file) if a.file.is_dir() else judge(json.loads(a.file.read_text())); print(text); return 0 if ok else 1


HANDLERS = dict(firstvisit=lambda a: cmd_firstvisit(a), warm=lambda a: cmd_warm(a), mkvan=lambda a: cmd_mkvan(a), compare=lambda a: cmd_compare(a), session=lambda a: cmd_session(a), levelselect=lambda a: cmd_levelselect(a), ring=lambda a: cmd_ring(a), mkloads=lambda a: cmd_mkloads(a), loads=lambda a: cmd_loads(a), **{'try': lambda a: cmd_try(a)}, recount=lambda a: cmd_recount(a), setup=lambda a: cmd_setup(a), redraw=lambda a: cmd_redraw(a), saves=lambda a: cmd_saves(a), picture=lambda a: cmd_picture(a), scenes=lambda a: (make_scenes(Build(a.base)), a.no_card or make_card(Build(a.base)))[0], speed=cmd_speed, soak=cmd_soak, judge=cmd_judge)


def extra(s):
    q = s.add_parser('setup'); q.add_argument('release', type=Path); q.add_argument('--name', required=True)
    q = s.add_parser('ring'); q.add_argument('build'); q.add_argument('--name', required=True); q.add_argument('--openings', type=int, default=50)
    q = s.add_parser('firstvisit'); q.add_argument('base'); q.add_argument('cand'); q.add_argument('--name', required=True); q.add_argument('--rate', default='60'); q.add_argument('--launches', type=int, default=6)
    q = s.add_parser('warm'); q.add_argument('build')
    q = s.add_parser('mkvan'); q.add_argument('base'); q.add_argument('--levels', action='store_true')
    q = s.add_parser('compare'); q.add_argument('build'); q.add_argument('--name', required=True); q.add_argument('--scenes', default=''); q.add_argument('--seconds', type=float, default=20)
    q = s.add_parser('session'); q.add_argument('build'); q.add_argument('--name', required=True); q.add_argument('--times', type=int, default=7)
    q = s.add_parser('levelselect'); q.add_argument('build'); q.add_argument('--name', required=True)
    q = s.add_parser('mkloads'); q.add_argument('base')
    q = s.add_parser('loads'); q.add_argument('build'); q.add_argument('--name', required=True); q.add_argument('--view', default='first')
    q = s.add_parser('try'); q.add_argument('build'); q.add_argument('--name', required=True); q.add_argument('--scene', default='street')
    q = s.add_parser('recount'); q.add_argument('dirs', nargs='+'); q.add_argument('--aa', action='store_true', help='the baseline runs against each other')
    q = s.add_parser('redraw'); q.add_argument('base'); q.add_argument('cand'); q.add_argument('--name', required=True); q.add_argument('--scenes', default=''); q.add_argument('--reps', type=int, default=3); q.add_argument('--seconds', type=float, default=25)
    q = s.add_parser('saves'); q.add_argument('base'); q.add_argument('cand'); q.add_argument('--name', required=True)
    q.add_argument('--no-card', action='store_true', help='without the memory card in Vanilla')
    q.add_argument('--damage', action='store_true', help='self-test: the candidate gets damaged files')
    q = s.add_parser('picture'); q.add_argument('base'); q.add_argument('cand'); q.add_argument('--name', required=True)
    q.add_argument('--mframes', default='2,60,800,1000,1300')
    q.add_argument('--modes', default='vanilla,modernized'); q.add_argument('--scenes', default=''); q.add_argument('--reps', type=int, default=4)
    q.add_argument('--frames', default='2,60,200,400'); q.add_argument('--jobs', type=int, default=2); q.add_argument('--ctrl', default='{}')


if __name__ == '__main__':
    raise SystemExit(main())
