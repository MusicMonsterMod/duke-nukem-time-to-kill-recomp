#!/usr/bin/env python3
"""D08J12 lab: a challenge stage's own weapon survives the sidearm swap.

The stages that hand Duke a weapon equip its upgraded record itself (E2C1 28
Laser Gatling, E2C2 29 Incendiary RPG, E3C1 27 HiTemp Flamethrower), never
the base slot. Each stage runs in its own private offscreen game (atlas:
private profile copy, empty private cards, the player's files hashed and left
alone), from a new game and, with --stuff, after `dnstuff` in the campaign
(the plain base weapons owned, as in a save that already has them).

  mantle   walk into a ledge, E, then hold fire through the climb (the
           sidearm takes over, D08Z8 / D66E); let go: the stage's record is
           drawn again
  key      the sidearm's key, then the weapon's own key: the record again
  icon     the ammo box shows an icon (not the game's belt)

    python3 recomp/tools/local/challenge_weapon_lab.py
    python3 recomp/tools/local/challenge_weapon_lab.py --levels 23 --stuff

The mantle needs a ledge: each stage has a known spot (a goto and a facing),
walked into until Duke stops. Exit status 1 when a check fails.
"""
import argparse, json, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atlas  # noqa: E402

PLAYER = 0x800d7198
# level: (record, base, its key, goto spot walked from to a ledge)
STAGES = {23: (28, 7, '4', '16643 -512 612 272'),
          24: (29, 8, '5', '-20066 -260 1505 240'),
          25: (27, 9, '8', None)}


def find_key(d, key):
    if isinstance(d, dict):
        if key in d:
            return d[key]
        for v in d.values():
            r = find_key(v, key)
            if r is not None:
                return r
    elif isinstance(d, list):
        for v in d:
            r = find_key(v, key)
            if r is not None:
                return r
    return None


def held(g):
    eq, w, sel = g.ram(PLAYER + 0x3b8, 3)
    return eq, w, sel


def tap(g, word, after=1.6):
    g.keys(f'play {word}')
    time.sleep(0.15)
    g.keys('play')
    time.sleep(after)


def walk_to_ledge(g, spot, turns=(0, 90, 180, 270)):
    """Walk until Duke stops; E there. True once a mantle clip (134-140) plays."""
    if spot:
        g.console(f'goto {spot} quiet')
        atlas.wait_goto(g)
    start = atlas.duke(g)['pos']
    for t in turns:
        if t:
            g.console(f'goto {start[0]} {start[1]} {start[2]} quiet')
            atlas.wait_goto(g)
            atlas.turn(g, 90)   # a quarter turn more each time
        g.keys('play w')
        last = None
        for _ in range(25):   # at most about 4 s: a wall slide (D71B) would carry Duke past the ledge
            time.sleep(0.15)
            p = atlas.duke(g)['pos']
            if last and abs(p[0] - last[0]) < 10 and abs(p[2] - last[2]) < 10:
                break
            last = p
        g.keys('play w e')
        time.sleep(0.1)
        g.keys('play w mouse1')
        for _ in range(8):
            time.sleep(0.05)
            if 134 <= g.u(PLAYER + 0x60, 2) <= 140:
                return True
        g.keys('play')
        time.sleep(0.4)
        if spot:
            return False   # a known spot that did not mantle is a failure, not a search
    return False


def run(lv, args, port):
    record, base, key, spot = STAGES[lv]
    checks = []
    def check(name, ok, detail=''):
        checks.append(dict(level=lv, stuff=args.stuff, check=name, ok=bool(ok), detail=str(detail)))
        print(f"  {'PASS' if ok else 'FAIL'} {name}: {detail}", flush=True)
    g = atlas.Game(port=port)
    try:
        g.boot()
        g.unpause()
        g.settle(60)
        if args.stuff:
            g.cheat('dnstuff')
            time.sleep(0.4)
        g.go_level(lv, force=True)
        g.unpause()
        g.settle(90)
        g.god(True)
        f = g.u(PLAYER + 0x2c4 + 4 * record, 2)
        check('stage record', held(g)[1] == record and (f & 9) == 9, f'held {held(g)}, record flags {f:#x}')
        # The number keys: the sidearm, then the stage weapon's key.
        tap(g, '2')
        check('sidearm key', held(g)[1] == 4, held(g))
        tap(g, key)
        check('weapon key', held(g)[:2] == (2, record), held(g))
        icons = find_key(g.call('ttk_input'), 'ammo_icons') or {}
        check('icon', icons.get('view', -1) >= 0, icons)
        # The mantle with fire held through it.
        if walk_to_ledge(g, spot):
            seen = set()
            for _ in range(25):
                time.sleep(0.1)
                seen.add(held(g)[1])
            g.keys('play w')
            time.sleep(0.6)
            g.keys('play')
            time.sleep(2.5)
            cf = find_key(g.call('ttk_input'), 'climb_fire') or {}
            check('mantle sidearm', 4 in seen, f'held during {sorted(seen)}')
            check('mantle return', held(g)[:2] == (2, record),
                  f"held {held(g)}, swap_from {cf.get('swap_from')}, ground_restores {cf.get('ground_restores')}")
        else:
            check('mantle', not spot, 'no ledge found from the stage start' if not spot else 'the spot did not mantle')
        if args.shots:
            out = Path(args.shots)
            out.mkdir(parents=True, exist_ok=True)
            g.shot(str(out / f'{lv}{"_stuff" if args.stuff else ""}.png'))
    finally:
        g.close()
    return checks


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--levels', default='23,24,25')
    ap.add_argument('--stuff', action='store_true', help='dnstuff in the campaign first')
    ap.add_argument('--port', type=int, default=9736)
    ap.add_argument('--shots', help='folder for a shot per stage (local)')
    args = ap.parse_args()
    results = []
    with atlas.Guard():
        for lv in [int(x) for x in args.levels.split(',')]:
            print(f'== level {lv}{" (dnstuff)" if args.stuff else ""}', flush=True)
            results += run(lv, args, args.port)
    failed = [r for r in results if not r['ok']]
    print(json.dumps(dict(checks=len(results), failed=len(failed)), indent=None))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
