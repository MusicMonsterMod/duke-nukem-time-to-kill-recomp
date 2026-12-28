#!/usr/bin/env python3
"""freeze.py NAME BUILD MODE SEED [MINUTES]: the steps at which a build once froze, again and again. MODE: words of
plain, again (level 2, its enemies and a rate change; twelve, heavy: more of them), fresh, light, stop (SIGSTOP of the
whole group, 3 s often, now and then 60-190 s), pin (2 processors). A freeze: every thread's state and stack, twice, in
raw/NAME/freeze.txt; with GATE_KEEP_FROZEN=1 the game is LEFT ALIVE until raw/NAME/release exists.
The last line is ROW PASS or ROW FAIL and why."""
import sys, random
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gate import *
STATES = Path(os.environ.get('GATE_STATES', STATES))
name, spec, mode, seed = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]); minutes = float(sys.argv[5]) if len(sys.argv) > 5 else 40
out = RAW / name; out.mkdir(parents=True, exist_ok=True); L = open(out / 'rounds.jsonl', 'a')
rnd = random.Random(seed); put = lambda **d: (L.write(json.dumps(dict(at=time.strftime('%H:%M:%S'), **d)) + '\n'), L.flush())

def stacks(g):
    with open(out / 'freeze.txt', 'w') as o:
        ps = g.group()
        for turn in range(2):
            for p in ps:
                for t in sorted(os.listdir(f'/proc/{p}/task'), key=int):
                    q = Path(f'/proc/{p}/task/{t}')
                    def rd(n):
                        try: return (q / n).read_text().strip()
                        except OSError: return '?'
                    s = rd('stat'); o.write(f"{p}/{t} {rd('comm')} {s.rsplit(')', 1)[-1].split()[0:1]} cpu {rd('schedstat')} wchan {rd('wchan')} syscall {rd('syscall')}\n")
            o.write('--\n'); o.flush(); time.sleep(2)
        for turn in range(2):
            for p in ps:
                try: o.write(subprocess.run(['timeout', '80', 'gdb', '-p', str(p), '-batch', '-nx', '-ex', 'set pagination off', '-ex', 'thread apply all bt 40', '-ex', 'thread apply all info registers rip rsp'], capture_output=True, text=True, stdin=subprocess.DEVNULL).stdout)
                except Exception as e: o.write(repr(e))
                o.write(f'\n===== {p} turn {turn}\n'); o.flush()

class Lock:                             # shared; whoever waits for it alone goes first, the game is not stopped for that
    def __init__(self): self.f = None; self.t = 0
    def turn(self):
        if self.f and time.monotonic() - self.t < 40: return
        if self.f: self.f.close()
        self.f = open(LOCK); ino = f':{os.fstat(self.f.fileno()).st_ino} '; t = time.monotonic()
        while any('->' in l and ' WRITE ' in l and ino in l for l in open('/proc/locks')) and time.monotonic() - t < 120: time.sleep(1)
        fcntl.flock(self.f, fcntl.LOCK_SH); self.t = time.monotonic()

signal.signal(signal.SIGTERM, lambda *a: (_ for _ in ()).throw(KeyboardInterrupt()))
bad = []; lock = Lock(); lock.turn(); stops = 0; r = 0; t0 = time.monotonic()
conf = settings('240')
if 'light' in mode: conf['profiles']['modernized']['presentation'].update(internal_scale=1, window_width=1280)
g = Game(Build(spec), G / f'tmp/{name}', conf, STATES / 'cards', roomy=True, env=dict(LD_PRELOAD=str(G / 'ptr.so')) if (G / 'ptr.so').is_file() else None, pin={6, 7} if 'pin' in mode else ALL)

def pause(where):
    global stops
    if 'stop' not in mode: return
    x = rnd.random(); s = rnd.choice((1.5, 2.2, 4.2, 6)) if 'short' in mode and x < .5 else 0 if 'short' in mode else rnd.uniform(60, 190) if x < .02 else 3 if x < .3 else 0
    if s:
        os.killpg(g.p.pid, signal.SIGSTOP); time.sleep(s); os.killpg(g.p.pid, signal.SIGCONT); stops += 1
        if s > 30: put(kind='long stop', s=round(s), where=where, round=r)
try:
    g.ready(); g.slot('load', 0); g.god()
    while time.monotonic() - t0 < minutes * 60:
        r += 1; lock.turn(); step = 'level'
        try:
            if 'again' in mode:          # exactly the end of freeze 1, on level 2 every time
                g.console('option frame_rate 240'); step = 'again level'; g.level(2)
                if r % 2: g.console('option frame_rate 120')
                g.god(); g.console('dnstuff')
                for x in (57, 50, 26, 57, 57, 50) * (4 if 'heavy' in mode else 2 if 'twelve' in mode else 1): g.console(f'spawn enemy {x}')
                if not r % 2: g.console('option frame_rate 120')
                step = 'again fight'
                for w in ('play s', 'play space w', 'play mouse1 dx=3', 'play 5'): g.keys(w); time.sleep(1.5)
                step = 'again frame'; g.frame(); g.keys('play'); g.wait_frames(20, 20)
                if r % 5 == 0: put(kind='round', n=r, load=round(os.getloadavg()[0], 1))
                continue
            if 'fresh' in mode:          # as before freeze 1: other levels, movie, rate change, then level 2 at 120 and at once the fight
                n = rnd.choice([x for x in LEVELS if x != 2]); step = f'fresh {n}'; g.level(n); g.god()
                if rnd.random() < .3: g.slot('load', rnd.randrange(7)); g.god()
                if rnd.random() < .3: g.console('movie logo'); time.sleep(2); g.keys('esc'); time.sleep(.4); g.keys(''); time.sleep(.8); g.keys('play')
                if rnd.random() < .5: g.console(f"option frame_rate {rnd.choice(('60', '240', 'original'))}")
                g.console('option frame_rate 120')
            if r % 4 == 1 or 'fresh' in mode:
                pause('before level'); g.level(2); g.god(); g.console('dnstuff')
                for _ in range(12): g.console(f'spawn enemy {rnd.choice((26, 57, 50))}')
                g.console('option frame_rate 120' if r % 8 == 1 or 'fresh' in mode else 'option frame_rate 240')
            pause('before fight'); step = 'fight'
            for w in ('play s', 'play space w', 'play mouse1 dx=3', 'play 5'):
                g.keys(w); time.sleep(rnd.uniform(.2, 1.5)); 
                if rnd.random() < .2: pause('in the fight')
            g.keys('play'); step = 'frame after fight'; g.wait_frames(20, 20)
            if 'fresh' in mode and rnd.random() < .7:
                if r % 5 == 0: put(kind='round', n=r, load=round(os.getloadavg()[0], 1))
                continue
            step = 'save'; g.slot('save', 11); step = 'after save'; g.wait_frames(20, 20); step = 'load'; g.slot('load', 11); step = 'after load'; g.wait_frames(20, 20)
            if r % 10 == 0: put(kind='round', n=r, stops=stops, load=round(os.getloadavg()[0], 1))
        except Exception as e:
            if g.p.poll() is not None: bad.append(f'the game ended in round {r} ({step})'); put(kind='EXIT', n=r, step=step, what=repr(e)[:200], code=g.p.returncode); break
            put(kind='trouble', n=r, step=step, what=repr(e)[:200], stops=stops); f = None; ok = False; t = time.monotonic()
            while time.monotonic() - t < 25 and not ok:
                try:
                    q = request(dict(cmd='frame'), g.port); ok = bool(q.get('ok')) and f is not None and q['frame'] > f + 5; f = q.get('frame', f)
                except Exception: pass
                time.sleep(1)
            if ok: put(kind='went on', n=r); continue
            bad.append(f'a freeze in round {r} ({step})'); put(kind='FREEZE', n=r, step=step, pid=g.pid, port=g.port, stops=stops, load=os.getloadavg()[0]); lock.f.close(); stacks(g); put(kind='stacks written')
            while os.environ.get('GATE_KEEP_FROZEN') and not (out / 'release').exists(): time.sleep(2)
            break
    put(kind='end', n=r, stops=stops)
finally:
    if g.p.poll() is None: os.killpg(g.p.pid, signal.SIGCONT)
    clean = g.close(); print('clean exit', clean); shutil.copy2(g.log_path, out / 'game.log')
if not clean and not bad: bad.append('no clean close')
print(f'{r} rounds'); print('ROW ' + ('PASS' if not bad else 'FAIL: ' + '; '.join(bad))); sys.exit(bool(bad))
