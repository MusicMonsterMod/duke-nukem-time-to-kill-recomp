#!/usr/bin/env python3
"""D22I1 spawn lab: does `spawn enemy` put flyers and turrets where they belong,
and do they take damage and die?

Each case is a private offscreen game (atlas: private profile copy and memory
cards, the player's files hashed and left alone), Modernized, god
mode, at the level's start:

  placed   the creature is created in front of Duke, facing him, with a clear
           line to it: a flyer inside a flight zone that holds Duke too, a
           turret on the level's own stand
  holds    a flyer stays inside its zones for 3 seconds; a turret stays put
  damage   weapon by weapon (--weapons), a fresh one each: the health that a
           few seconds of aimed fire takes, and whether it dies
  later    after all that, more spawns (a walker, then the type again) work

    python3 recomp/tools/local/spawn_lab.py                    # every flyer and turret
    python3 recomp/tools/local/spawn_lab.py --cases 3:44 1:540 --weapons 5,8

A turret that nothing hurts (605) and one only explosives hurt (540) are the
game's own rules (note 412): damage is reported, not judged. Up to --jobs games
run at once. Shots and report.json go to --out (default research/d22i1/, local).
Exit status 1 when placed, holds or later fails.
"""
import argparse, json, math, re, struct, subprocess, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atlas  # noqa: E402
from boss_lab import Fight, WNAME  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
CASES = ['2:847', '3:44', '7:44', '11:44', '12:848', '0:204', '1:540', '3:605', '9:204']
WALKER = {0: 57, 1: 57, 2: 57, 3: 57, 7: 57, 9: 57, 11: 95, 12: 57}
PLAYER = 0x800d7198
ZONES, ZONE_COUNT = 0x800deb60, 0x800df0e8
FLYERS = {44, 847, 848}


class Lab:
    def __init__(self, g):
        self.g = g

    def lines(self):
        return [l for l in self.g.log_path.read_text(errors='replace').splitlines() if l.startswith('[TTK spawn]')]

    def spawn(self, kind):
        """The new actor, or None with the tool's own last line."""
        seen = len(self.lines())
        self.g.console(f'spawn enemy {kind}')
        end = time.monotonic() + 4
        while time.monotonic() < end:
            new = self.lines()[seen:]
            if any(re.search(r'\] \d+ of \d+ enemy', l) for l in new):
                got = [int(m[1], 16) for l in new if (m := re.search(r'actor ([0-9a-f]{8})', l))]
                return (got[-1] if got else None), new[-1]
            time.sleep(0.05)
        return None, 'no answer'

    def duke(self):
        return struct.unpack('<3i', self.g.ram(PLAYER + 4, 12))

    def actor(self, a, kind):
        b = self.g.ram(a, 0x100)
        flags, hp, t = struct.unpack_from('<I', b)[0], struct.unpack_from('<h', b, 0x32)[0], struct.unpack_from('<H', b, 0x2c)[0]
        return dict(alive=bool(flags & 1) and not flags & 2 and t == kind and hp != 0, hp=hp & 0xffff, pos=struct.unpack_from('<3i', b, 4),
                    yaw=struct.unpack_from('<h', b, 0x1c)[0], aim=struct.unpack_from('<3i', b, 0xec))

    def zones(self):
        at, n = self.g.u(ZONES), self.g.u(ZONE_COUNT)
        raw = self.g.ram(at, 32 * n) if n else b''
        return [(struct.unpack_from('<3i', raw, 32 * k), struct.unpack_from('<3i', raw, 32 * k + 16)) for k in range(n)]

    @staticmethod
    def inside(p, zones):
        return [k for k, (lo, hi) in enumerate(zones) if all(lo[i] - 8 <= p[i] <= hi[i] + 8 for i in range(3))]


def run_case(case, args, port):
    level, kind = map(int, case.split(':'))
    out, checks = args.out, []
    g = atlas.Game(port=port, controls={'view': args.view}, alongside=True)
    lab = Lab(g)
    result = dict(level=level, type=kind, checks=checks, damage=[])

    def check(name, ok, detail=''):
        checks.append(dict(check=name, ok=bool(ok), detail=str(detail)))
        print(f"{'PASS' if ok else 'FAIL'} {name}: {detail}", flush=True)
    try:
        g.boot()
        if g.state()['level'] != level:
            g.go_level(level, force=True)
        g.unpause(); g.settle(30); g.keys('play'); g.god(True); g.cheat('dnstuff')
        f = Fight(g, level, args.view, out, args)
        f.calibrate()
        a, said = lab.spawn(kind)
        if not a:
            check('placed', False, said)
            return result
        x, d = lab.actor(a, kind), lab.duke()
        g.shot(str(out / f'{level}_{kind}_placed.png'))
        first, zones = x['pos'], lab.zones()
        dist = math.dist(first, d)
        turn = (math.atan2(d[0] - first[0], d[2] - first[2]) / math.tau * 4096 - x['yaw'] + 2048) % 4096 - 2048
        if kind in FLYERS:
            shared = set(lab.inside(first, zones)) & set(lab.inside(d, zones))
            check('placed', shared and dist < 4000, f'{dist:.0f} from Duke, zone {sorted(shared)}')
        else:
            check('placed', dist < 6100 and abs(turn) < 200, f'{dist:.0f} from Duke, {turn * 360 / 4096:.0f} degrees off facing him')
        away, far, end = 0, 0.0, time.monotonic() + 3
        while time.monotonic() < end:
            x = lab.actor(a, kind)
            if not x['alive']:
                break
            far = max(far, math.dist(x['pos'], first))
            away += not lab.inside(x['pos'], zones) if kind in FLYERS else math.dist(x['pos'], first) > 8
            time.sleep(0.1)
        check('holds', not away, f'moved up to {far:.0f}, {away} samples out of place')
        for slot in [int(s) for s in args.weapons.split(',')]:
            if not lab.actor(a, kind)['alive']:
                a, said = lab.spawn(kind)
                if not a:
                    break
            drawn = f.draw(slot)
            hp0 = hp = lab.actor(a, kind)['hp']
            t, dead = time.monotonic(), False
            while drawn and time.monotonic() - t < args.seconds:
                x = lab.actor(a, kind)
                if not x['alive']:
                    hp, dead = 0, True
                    break
                hp = x['hp']
                f.aim(x['aim'], tries=2)
                f.steer('mouse1', 0.15); f.steer('', 0.1)
            f.steer('', 0.1)
            row = dict(weapon=WNAME[slot], drawn=bool(drawn), before=hp0, after=hp, died=dead, seconds=round(time.monotonic() - t, 1))
            result['damage'].append(row)
            print(f"     {row['weapon']}: {hp0} -> {hp}{' (died)' if dead else ''} in {row['seconds']} s", flush=True)
        g.shot(str(out / f'{level}_{kind}_after.png'))
        later = [lab.spawn(t) for t in (WALKER[level], kind, WALKER[level], kind)]
        check('later', all(a for a, _ in later), [s.split('] ', 1)[-1] for a, s in later if not a] or 'four more spawned')
        bad = [l for l in g.log_path.read_text(errors='replace').splitlines() if 'dispatch miss' in l.lower() or 'freeze dump' in l.lower()]
        check('log', not bad, bad[:2])
    finally:
        g.close()
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--cases', nargs='+', default=CASES, metavar='LEVEL:TYPE')
    p.add_argument('--weapons', default='5,8', help='weapon slots, in order (5 shotgun, 8 rpg, 4 desert eagle, 10 energy weapon ...)')
    p.add_argument('--seconds', type=float, default=8.0, help='seconds of fire per weapon')
    p.add_argument('--view', choices=('first', 'third'), default='first')
    p.add_argument('--jobs', type=int, default=4, help='games at once')
    p.add_argument('--port', type=int, default=9880)
    p.add_argument('--out', type=Path, default=ROOT / 'research/d22i1')
    p.add_argument('--one', action='store_true', help=argparse.SUPPRESS)
    args = p.parse_args()
    args.out = args.out.resolve()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.one:
        r = run_case(args.cases[0], args, args.port)
        (args.out / f"{args.cases[0].replace(':', '_')}.json").write_text(json.dumps(r, indent=1))
        return 0
    todo, running, report = list(enumerate(args.cases)), [], []
    with atlas.Guard():
        while todo or running:
            if todo and len(running) < args.jobs:
                i, case = todo.pop(0)
                (args.out / f"{case.replace(':', '_')}.json").unlink(missing_ok=True)
                running.append((case, subprocess.Popen(
                    [sys.executable, __file__, '--one', '--cases', case, '--weapons', args.weapons, '--seconds', str(args.seconds), '--view', args.view,
                     '--port', str(args.port + i), '--out', str(args.out)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)))
                time.sleep(2)   # one launcher at a time: they share the build's mod state
                continue
            for case, proc in list(running):
                if proc.poll() is None:
                    continue
                running.remove((case, proc))
                print(f'== level {case.replace(":", ", enemy ")}\n{proc.stdout.read()}', end='', flush=True)
                f = args.out / f"{case.replace(':', '_')}.json"
                report.append(json.loads(f.read_text()) if f.is_file() else dict(case=case, checks=[dict(check='run', ok=False)]))
            time.sleep(0.2)
    (args.out / 'report.json').write_text(json.dumps(report, indent=1))
    failed = sum(any(not c['ok'] for c in r['checks']) or not r['checks'] for r in report)
    print(f'\n{len(report) - failed} of {len(report)} cases passed; report {args.out / "report.json"}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
