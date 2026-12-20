#!/usr/bin/env python3
"""D22J boss lab: fight each boss from full health with aimed fire, then check
the level end.

Each run is its own private offscreen game (atlas: private profile copy, empty
private memory cards, the player's files hashed and left alone), Modernized,
with the player's own aiming settings, in first or third person. Per boss level
(27 THE REAPER, 28 WING'ED DEATH, 29 MOLOCH THE GATEKEEPER):

  boss      the level's one boss (the first spawner row's actor) is alive at
            full health and its health bar is drawn
  fight     `dnstuff` (every weapon, full ammo); the camera is turned onto the
            boss's aim point (+0xEC) with real mouse counts and the weapon is
            fired with the mouse button, weapon by weapon in --weapons order
            (a weapon keeps firing while it does damage). No health or
            position writes on the boss. Duke stays where he is unless no
            damage lands for --stall seconds: then he is placed 2500 units
            from the boss, facing it (`goto`, counted as a reposition)
  win       the boss's health reaches 0 and its record lets it go
  exit      the level's own end fires (exit state 0x800c5684 >= 6) and the
            level-end page opens
  next      CONTINUE starts the game's next level (27 -> 5, 28 -> 9); after
            MOLOCH the ending starts (game mode leaves play)

--mortal leaves Duke mortal (default: god mode, so the run measures the win
and the progression, not survival; difficulty is a playtest question). Duke's
health lost is recorded either way through his own damage counter when mortal.

    python3 recomp/tools/local/boss_lab.py
    python3 recomp/tools/local/boss_lab.py --levels 29 --views third --mortal

Shots and a JSON report go to --out (default research/d22j/, local).
Exit status 1 when a check fails.
"""
import argparse, json, math, struct, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atlas  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
NEXT = {27: 5, 28: 9, 29: None}
NAMES = {27: 'THE REAPER', 28: "WING'ED DEATH", 29: 'MOLOCH THE GATEKEEPER'}
PLAYER, CAMERA, GOD = 0x800d7198, 0x800d6eb0, 0x800c3cc6
SPAWNERS, SPAWNER_COUNT, ENEMIES_LEFT = 0x800de720, 0x800c56a0, 0x800d253c
EXIT_STATE, GAME_MODE, LEVEL, PHASE = 0x800c5684, 0x800bcbb0, 0x800be570, 0x800ce1b0
# Weapon slots (player +0x3b9) and the number key that draws each.
KEY = {4: '2', 5: '3', 7: '4', 8: '5', 10: '7', 9: '8', 6: '9', 3: '9', 11: '0', 12: '6', 13: '6', 14: '6'}
WNAME = {3: 'crossbow', 4: 'desert eagle', 5: 'shotgun', 6: 'buffalo rifle', 7: 'gatling', 8: 'rpg', 9: 'flamethrower',
         10: 'energy weapon', 11: 'freezer', 12: 'pipe bomb', 13: 'holy hand grenade', 14: 'dynamite',
         27: 'hitemp flamethrower', 28: 'laser gatling', 29: 'incendiary rpg'}
UPGRADE = {27: 9, 28: 7, 29: 8}


def i3(b, o): return list(struct.unpack_from('<3i', b, o))
def wrap(d): return (d + 180) % 360 - 180
def h16(g, a): return struct.unpack('<h', g.ram(a, 2))[0]


class Fight:
    def __init__(self, g, level, view, out, args):
        self.g, self.level, self.view, self.out, self.args = g, level, view, out, args
        self.checks, self.weapons, self.repositions = [], [], 0
        self.ysign, self.xdeg, self.ydeg = -1.0, 0.1, 0.1

    def check(self, name, ok, detail=''):
        self.checks.append({'check': name, 'ok': bool(ok), 'detail': detail})
        print(f"  {'PASS' if ok else 'FAIL'} {name}: {detail}", flush=True)

    def steer(self, words='', t=0.1):
        self.g.keys('play ' + words if words else 'play')
        time.sleep(t)

    def shot(self, name):
        self.g.shot(str(self.out / f'{self.level}_{self.view}_{name}.png'))

    # -- the boss ------------------------------------------------------------
    def boss(self):
        tab = self.g.u(SPAWNERS)
        a = self.g.u(tab + 4) if tab else 0
        return a if 0x80010000 <= a < 0x80200000 else 0

    def boss_type(self):
        tab = self.g.u(SPAWNERS)
        return self.g.u(tab) if tab else None

    # -- aiming with real mouse counts ---------------------------------------
    def camera(self):
        c = self.g.ram(CAMERA, 0x20)
        f = struct.unpack_from('<3h', c, 0x0c)
        return i3(c, 0x14), f, math.degrees(math.atan2(f[0], f[2])) % 360

    @staticmethod
    def pitch(v): return math.degrees(math.atan2(-v[1], math.hypot(v[0], v[2])))

    def mouse_deg(self):
        return self.g.call('ttk_input')['input']['controls']['mouse_deg']

    def calibrate(self):
        """Degrees per mouse count, measured (the profile's sensitivity scales
        the controls' own mouse_deg): one small turn each way and back."""
        _, f0, y0 = self.camera()
        self.steer('dx=20', 0.05); self.steer('', 0.4)
        _, f1, y1 = self.camera()
        self.steer('dx=-20', 0.05); self.steer('', 0.4)
        self.steer('dy=20', 0.05); self.steer('', 0.4)
        _, f2, _ = self.camera()
        self.steer('dy=-20', 0.05); self.steer('', 0.4)
        self.xdeg = abs(wrap(y1 - y0)) / 20 or self.mouse_deg()
        dp = self.pitch(f2) - self.pitch(f0)
        self.ydeg = abs(dp) / 20 or self.mouse_deg()
        self.ysign = 1.0 if dp > 0 else -1.0
        return round(self.xdeg, 3), round(self.ydeg, 3)

    def aim(self, point, tries=3, fire=''):
        ey = ep = 99.0
        for _ in range(tries):
            eye, fwd, yaw = self.camera()
            d = [point[i] - eye[i] for i in range(3)]
            ey = wrap(math.degrees(math.atan2(d[0], d[2])) - yaw)
            ep = self.pitch(d) - self.pitch(fwd)
            if abs(ey) < 0.8 and abs(ep) < 0.8:
                break
            self.steer(f'{fire} dx={0.85 * ey / self.xdeg:.2f} dy={0.85 * self.ysign * ep / self.ydeg:.2f}'.strip(), 0.05)
            self.steer(fire, 0.08)
        return round(ey, 1), round(ep, 1)

    # -- weapons -------------------------------------------------------------
    def weapon(self): return self.g.ram(PLAYER + 0x3b8, 2)[1]

    def draw(self, slot):
        ok = lambda w: w == slot or UPGRADE.get(w) == slot
        for _ in range(6):
            if ok(self.weapon()):
                break
            self.steer(KEY[slot], 0.1)
            end = time.monotonic() + 1.6
            while time.monotonic() < end and not ok(self.weapon()):
                self.steer('', 0.1)
        self.steer('', 0.8)
        return self.weapon() if ok(self.weapon()) else None

    def refill(self):
        self.g.cheat('dnstuff')

    def reposition(self, b):
        g = self.g
        bp = i3(g.ram(b, 0x10), 4)
        dp = i3(g.ram(PLAYER, 0x10), 4)
        vx, vz = dp[0] - bp[0], dp[2] - bp[2]
        l = math.hypot(vx, vz) or 1
        px, pz = bp[0] + vx / l * 2500, bp[2] + vz / l * 2500
        yaw = math.degrees(math.atan2(bp[0] - px, bp[2] - pz)) % 360
        g.console(f'goto {px:.0f} {bp[1]} {pz:.0f} {yaw:.1f}' + (' air' if self.level == 28 else ' quiet'))
        self.repositions += 1
        time.sleep(1.0)

    def duke_dead(self):
        return bool(self.g.u(0x800be55c, 2)) or h16(self.g, PLAYER + 0x32) <= 0

    # -- the fight -----------------------------------------------------------
    def fight(self):
        g, args = self.g, self.args
        b = self.boss()
        t0 = time.monotonic()
        last_damage = t0
        hp = h16(g, b + 0x32)
        order = [int(x) for x in args.weapons.split(',')]
        wi = 0
        while time.monotonic() - t0 < args.limit:
            slot = order[wi % len(order)]
            self.refill()
            drawn = self.draw(slot)
            row = dict(slot=slot, weapon=WNAME.get(slot), drawn=WNAME.get(drawn) if drawn else None,
                       hp_before=hp, seconds=0.0, aim=None)
            ws = time.monotonic()
            throw = slot in (12, 13, 14)
            errs, dists = [], []
            while drawn and time.monotonic() - ws < args.per_weapon:
                if self.boss() != b or h16(g, b + 0x32) <= 0 or self.duke_dead():
                    break
                aim_pt = i3(g.ram(b, 0x100), 0xec)
                row['aim'] = self.aim(aim_pt)
                errs.append(max(abs(row['aim'][0]), abs(row['aim'][1])))
                dists.append(math.dist(aim_pt, i3(g.ram(PLAYER, 0x10), 4)))
                if slot == 12:
                    self.steer('mouse1', 0.2); self.steer('', 0.5); self.steer('mouse1', 0.2); self.steer('', 0.3)
                else:
                    self.steer('mouse1', 0.18 if throw else 0.45)
                    self.steer('', 0.35 if throw else 0.08)
                now = h16(g, b + 0x32) if self.boss() == b else 0
                if now < hp:
                    hp, last_damage = now, time.monotonic()
                elif time.monotonic() - last_damage > args.stall:
                    self.reposition(b)
                    last_damage = time.monotonic()
            self.steer('', 0.3)
            row['hp_after'] = h16(g, b + 0x32) if self.boss() == b else 0
            row['damage'] = row['hp_before'] - row['hp_after']
            row['seconds'] = round(time.monotonic() - ws, 1)
            if errs:
                errs.sort(); dists.sort()
                row['aim_err_median'] = round(errs[len(errs) // 2], 1)
                row['on_target'] = round(sum(e < 3 for e in errs) / len(errs), 2)
                row['distance'] = [round(dists[0]), round(dists[len(dists) // 2]), round(dists[-1])]
            self.weapons.append(row)
            print(f"   {row['weapon']}: {row['hp_before']} -> {row['hp_after']} in {row['seconds']} s (aim err median {row.get('aim_err_median')}, on target {row.get('on_target')}, distance min/median/max {row.get('distance')})", flush=True)
            hp = row['hp_after']
            if self.boss() != b or hp <= 0 or self.duke_dead():
                break
            wi += 1
        self.steer('', 0.1)
        return round(time.monotonic() - t0, 1)


def run(level, view, args, port):
    g = atlas.Game(port=port, controls={'view': view})
    f = Fight(g, level, view, args.out, args)
    print(f'== {level} {NAMES[level]}, {view} person', flush=True)
    result = dict(level=level, name=NAMES[level], view=view, mortal=args.mortal)
    try:
        g.boot()
        if g.state()['level'] != level:
            g.go_level(level, force=True)
        g.unpause()
        g.settle(120)
        g.keys('play')
        if not args.mortal:
            g.god(True)
        result['mouse_scale'] = f.calibrate()
        b = f.boss()
        hp0 = h16(g, b + 0x32) if b else None
        f.check('boss', b and hp0 and hp0 > 0, f'type {f.boss_type()} actor {b:08x} health {hp0}, enemies left {g.u(ENEMIES_LEFT, 2)}')
        f.shot('start')
        if not b:
            return f, result
        duke0 = h16(g, PLAYER + 0x32)
        secs = f.fight()
        gone = f.boss() != b
        hp1 = 0 if gone else h16(g, b + 0x32)
        result.update(boss_type=f.boss_type(), boss_health=hp0, seconds=secs, repositions=f.repositions,
                      weapons=f.weapons, duke_health=[duke0, h16(g, PLAYER + 0x32)], duke_dead=f.duke_dead())
        f.check('win', hp1 <= 0, f'health {hp0} -> {hp1} in {secs} s, {f.repositions} repositions, record let go {gone}')
        f.shot('win')
        ended = False
        end = time.monotonic() + 20
        while time.monotonic() < end:
            if g.u(EXIT_STATE, 1) >= 6:
                ended = True
                break
            time.sleep(0.1)
        f.check('exit', ended, f'exit state {g.u(EXIT_STATE, 1)}, enemies left {g.u(ENEMIES_LEFT, 2)}')
        if not ended:
            return f, result
        opened = False
        end = time.monotonic() + 25
        while time.monotonic() < end:
            v = atlas_vista(g)
            if v.get('end') == 1:
                opened = True
                break
            time.sleep(0.1)
        f.check('page', opened, atlas_vista(g))
        if not opened:
            return f, result
        time.sleep(1.0)
        f.shot('page')
        if atlas_vista(g).get('cursor') == 1:
            g.keys('up'); time.sleep(0.12); g.keys(''); time.sleep(0.35)
        g.keys('enter'); time.sleep(0.12); g.keys(''); time.sleep(0.5)
        nxt = NEXT[level]
        end = time.monotonic() + 60
        reached = False
        while time.monotonic() < end:
            mode, lv, ph = g.u(GAME_MODE, 2), g.u(LEVEL, 4), g.u(PHASE, 2)
            if nxt is None and mode != 1:
                reached = True
                break
            if nxt is not None and mode == 1 and lv == nxt and ph == 2:
                reached = True
                break
            time.sleep(0.2)
        f.check('next', reached, f'level {g.u(LEVEL, 4)}, mode {g.u(GAME_MODE, 2)} (expected {nxt if nxt is not None else "the ending"})')
        if reached and nxt is not None:
            g.settle(60)
            f.shot('next')
    finally:
        log = Path(g.log_path).read_text(errors='replace')
        bad = [l for l in log.splitlines() if 'dispatch miss' in l.lower() or 'freeze dump' in l.lower() or l.startswith('dma:')]
        f.check('log', not bad, bad[:3])
        g.close()
    return f, result


def atlas_vista(g):
    def find(d):
        if isinstance(d, dict):
            if 'vista_lab' in d:
                return d['vista_lab']
            for v in d.values():
                r = find(v)
                if r is not None:
                    return r
        return None
    try:
        return find(g.call('render_replay')) or {}
    except Exception:
        return {}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--levels', default='27,28,29')
    p.add_argument('--views', default='first,third')
    p.add_argument('--weapons', default='5,7,8,10,4,9,6',
                   help='weapon slot order (5 shotgun, 7 gatling, 8 rpg, 10 energy, 4 desert eagle, 9 flamethrower, 6 buffalo rifle)')
    p.add_argument('--per-weapon', type=float, default=12.0, help='seconds per weapon before the next')
    p.add_argument('--stall', type=float, default=10.0, help='seconds with no damage before a reposition')
    p.add_argument('--limit', type=float, default=300.0, help='seconds per fight')
    p.add_argument('--mortal', action='store_true')
    p.add_argument('--out', type=Path, default=ROOT / 'research/d22j')
    p.add_argument('--port', type=int, default=9860)
    args = p.parse_args()
    args.out = args.out.resolve()
    args.out.mkdir(parents=True, exist_ok=True)
    report, failed, i = [], 0, 0
    with atlas.Guard():
        for lv in [int(x) for x in args.levels.split(',')]:
            for view in args.views.split(','):
                f, result = run(lv, view, args, args.port + i)
                i += 1
                result['checks'] = f.checks
                failed += any(not c['ok'] for c in f.checks)
                report.append(result)
                (args.out / 'report.json').write_text(json.dumps(report, indent=1))
    print(f'\n{len(report) - failed} of {len(report)} fights passed; report {args.out / "report.json"}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
