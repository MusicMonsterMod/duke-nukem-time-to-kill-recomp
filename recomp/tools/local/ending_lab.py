#!/usr/bin/env python3
"""D22M ending lab: the end of the campaign by play, then a new game.

Each run is its own private offscreen game (atlas: private profile copy, empty
private memory cards, the player's files hashed and left alone), Modernized
unless --vanilla, first or third person:

  start     a new game from the title (Enter through PRESS START, the main
            menu and ONE PLAYER); Duke's state on arrival in the first level
            is the reference (player record, weapons, inventory, health and
            the game's cheat and difficulty words)
  boss      MOLOCH THE GATEKEEPER (index 29) by `level force #29`, killed by
            aimed mouse fire as in the D22J boss lab (boss_lab.Fight; god
            mode for the fight, switched off again before the kill's level
            end is used); --endlevel takes the console's `endlevel` instead
            (Vanilla, where the lab's aiming is not the player's)
  page      the level's own end fires and the level-end page opens; Enter at
            its CONTINUE
  ending    the ending's movies through the recomp's player: VICTRY, KILT
            when the difficulty is 3 (--kilt writes it before the fight, a
            RAM fixture), CREDIT; --credit-skip N presses Escape after N s of
            CREDIT (0: it plays out); each clip once
  title     the game comes back to the title by itself (game mode 0,
            PRESS START) with no key pressed after CREDIT
  again     a new game from that title reaches the first level; Duke's state
            equals the reference (nothing kept from the finished campaign:
            weapons, ammo, items, health, god mode), the Modernized controls
            lease is active in first person and W walks him

Shots and a JSON report go to --out (default research/d22m/, local).
Exit status 1 when a check fails.

    python3 recomp/tools/local/ending_lab.py
    python3 recomp/tools/local/ending_lab.py --views third --kilt --credit-skip 0
    python3 recomp/tools/local/ending_lab.py --vanilla --endlevel
"""
import argparse, json, struct, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atlas  # noqa: E402
from boss_lab import Fight, atlas_vista, h16, PLAYER, GOD, EXIT_STATE, GAME_MODE, LEVEL  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
DIFFICULTY, MOVIE_SELECT, FRONT = 0x800c3d7c, 0x800c3d80, 0x800d24e4
# What a new game must not keep: Duke's record (health +0x32; weapons, ammo,
# gadgets and mission items +0x2c4..+0x3c0 with the held item +0x3b8; the
# challenge and upgrade bytes +0x85e..+0x85f) and the game's cheat word. Bytes
# that move by themselves (the level timer +0x398, the facing vector) are
# masked. Not compared: +0x858, the energy weapon's last lock list (nodes of
# the list pool 0x800ce418, built once at startup), which the next
# acquisition frees; it may hold a lock from the last level.
REGIONS = {'health': (0x32, 2), 'inventory': (0x2c4, 0xfc), 'upgrades': (0x85e, 2)}


def snapshot(g):
    rec = g.ram(PLAYER, 0x900)
    s = {k: rec[o:o + n].hex() for k, (o, n) in REGIONS.items()}
    s.update(level=g.u(LEVEL, 4), god=g.u(GOD, 2), difficulty=g.u(DIFFICULTY, 2), record=rec.hex())
    return s


def record_diff(a, b, mask):
    x, y = bytes.fromhex(a), bytes.fromhex(b)
    idx = [i for i in range(len(x)) if x[i] != y[i] and i not in mask]
    runs = []
    for i in idx:
        if runs and i <= runs[-1][1] + 2:
            runs[-1][1] = i
        else:
            runs.append([i, i])
    return [f'+{s:#x}..+{e:#x}' for s, e in runs]


class Run:
    def __init__(self, view, args, port):
        self.view, self.args = view, args
        self.g = atlas.Game(port=port, controls={'view': view}, vanilla=args.vanilla)
        self.fight = Fight(self.g, 29, view, args.out, args)
        self.check = self.fight.check
        self.tag = f"{'vanilla' if args.vanilla else 'modern'}_{view}"
        self.media = []

    def shot(self, name):
        self.g.shot(str(self.args.out / f'{self.tag}_{name}.png'))

    def tap(self, word, hold=0.12, wait=0.35):
        self.g.keys(word); time.sleep(hold); self.g.keys(''); time.sleep(wait)

    def reference(self):
        """Duke's state on arrival, and the bytes of his record that move by
        themselves in a quiet second (animation, timers): masked."""
        g = self.g
        g.settle(120)
        a = snapshot(g); time.sleep(1.0); b = snapshot(g); time.sleep(1.0); c = snapshot(g)
        x, y, z = (bytes.fromhex(s['record']) for s in (a, b, c))
        mask = {i for i in range(len(x)) if x[i] != y[i] or x[i] != z[i]}
        return c, mask

    def walk(self):
        g = self.g
        p0 = struct.unpack('<3i', g.ram(PLAYER + 4, 12))
        lease = set()
        if self.args.vanilla:    # the original controls: the pad's Up (active low)
            g.call('press', buttons=0xFFFF ^ 0x0010, frames=60)
        else:
            g.keys('play w')
        end = time.monotonic() + 1.2
        while time.monotonic() < end:
            try:
                c = g.call('ttk_input')['input']['controls']
                lease.add(str(c.get('fp', {}).get('reason')))
            except Exception:
                pass
            time.sleep(0.3)
        g.keys(''); time.sleep(0.6)
        p1 = struct.unpack('<3i', g.ram(PLAYER + 4, 12))
        return round(((p1[0] - p0[0]) ** 2 + (p1[2] - p0[2]) ** 2) ** 0.5), sorted(lease)

    def kill(self):
        g, f = self.g, self.fight
        if not self.args.vanilla:
            f.calibrate()
        g.god(True)
        g.cheat('dnstuff')     # weapons and ammo the new game must not keep
        b = f.boss()
        hp0 = h16(g, b + 0x32) if b else None
        self.check('boss', b and hp0 and hp0 > 0, f'type {f.boss_type()} health {hp0}')
        if not b:
            return False
        if self.args.endlevel:
            g.god(False)     # cheats are not taken once the level has ended
            reply = g.console('endlevel')
            self.check('endlevel', True, reply.strip()[-120:])
        else:
            secs = f.fight()
            gone = f.boss() != b
            hp1 = 0 if gone else h16(g, b + 0x32)
            self.check('win', hp1 <= 0, f'health {hp0} -> {hp1} in {secs} s, {f.repositions} repositions')
            self.shot('win')
            g.god(False)
        self.check('god off', not g.u(GOD, 2), f'cheat word {g.u(GOD, 2)}')
        end = time.monotonic() + 20
        while time.monotonic() < end and g.u(EXIT_STATE, 1) < 6 and g.u(GAME_MODE, 2) == 1:
            time.sleep(0.1)
        self.check('exit', g.u(EXIT_STATE, 1) >= 6 or g.u(GAME_MODE, 2) != 1, f'exit state {g.u(EXIT_STATE, 1)}')
        return True

    def page_and_continue(self):
        g = self.g
        if self.args.vanilla:
            # The original's statistics screen: Start / Cross until play ends.
            end = time.monotonic() + 40
            while time.monotonic() < end and g.u(GAME_MODE, 2) == 1:
                time.sleep(0.5)
            # Cross on the statistics screen until the guest's MDEC decodes
            # (the original player: the ending has started), then no key.
            m0 = g.call('fmv_state').get('mdec_decode_count') or 0
            end = time.monotonic() + 40
            started = False
            while time.monotonic() < end:
                if (g.call('fmv_state').get('mdec_decode_count') or 0) > m0:
                    started = True
                    break
                g.call('press', buttons=0xFFFF ^ 0x4000, frames=6)
                time.sleep(0.8)
            self.check('page', started, 'statistics screen passed with Cross; the guest decodes the ending')
            return started
        opened = False
        end = time.monotonic() + 25
        while time.monotonic() < end:
            if atlas_vista(g).get('end') == 1:
                opened = True
                break
            time.sleep(0.1)
        self.check('page', opened, atlas_vista(g))
        if not opened:
            return False
        time.sleep(1.0)
        self.shot('page')
        if atlas_vista(g).get('cursor') == 1:
            self.tap('up')
        self.tap('enter', wait=0.5)
        return True

    def movie(self):
        try:
            m = self.g.call('ttk_media').get('media', {})
        except Exception:
            return None
        return m.get('name') if m.get('kind') == 'movie' else None

    def ending(self):
        """Clip by clip until the title; no key after CREDIT."""
        g, args = self.g, self.args
        t0 = time.monotonic()
        seen, credit_at, skipped, title_at = [], None, False, None
        mdec0 = g.call('fmv_state').get('mdec_decode_count')
        n = 0
        while time.monotonic() - t0 < args.limit_ending:
            name = self.movie()
            mode = g.u(GAME_MODE, 2)
            if name and (not seen or seen[-1][0] != name):
                seen.append([name, round(time.monotonic() - t0, 1)])
                self.shot(f'movie_{len(seen)}_{name}')
            if args.vanilla:
                mdec = g.call('fmv_state').get('mdec_decode_count') or 0
                if mdec > (mdec0 or 0) and not seen:
                    seen.append(['(guest player)', round(time.monotonic() - t0, 1)])
                if seen:
                    seen[0].append(mdec)
            if name == 'CREDIT' and credit_at is None:
                credit_at = time.monotonic()
            if credit_at and args.credit_skip and not skipped and time.monotonic() - credit_at >= args.credit_skip:
                self.tap('esc', wait=0.0)
                skipped = True
            # Modernized: our PRESS START page (front state 12); Vanilla: the
            # original's title (the shot shows which page).
            if mode == 0 and (g.u(FRONT, 2) == 12 or args.vanilla) and not name and seen:
                title_at = round(time.monotonic() - t0, 1)
                break
            if n % 20 == 0:
                print(f'   {round(time.monotonic() - t0)} s: mode {mode} movie {name} front {g.u(FRONT, 2)}', flush=True)
            n += 1
            time.sleep(0.25)
        if args.vanilla and seen:
            seen = [[seen[0][0], seen[0][1], f'{seen[0][-1] - (mdec0 or 0)} guest MDEC decodes']]
        names = [s[0] for s in seen]
        want = ['VICTRY'] + (['KILT'] if g.u(DIFFICULTY, 2) == 3 else []) + ['CREDIT']
        if not args.vanilla:
            self.check('ending', names == want, f'{seen}, expected {want}, CREDIT {"skipped after " + str(args.credit_skip) + " s" if skipped else "played out"}')
            self.check('owned player', g.call('fmv_state').get('mdec_decode_count') == mdec0, 'no emulated MDEC decodes')
        self.check('title', title_at is not None, f'the title at {title_at} s (front state {g.u(FRONT, 2)}), level index {g.u(LEVEL, 4)}')
        if title_at is not None:
            time.sleep(1.5)
            self.shot('title')
        return title_at is not None

    def run(self):
        g, args = self.g, self.args
        result = dict(view=self.view, vanilla=args.vanilla, kilt=args.kilt, credit_skip=args.credit_skip, endlevel=args.endlevel)
        print(f"== {self.tag}", flush=True)
        try:
            g.boot()
            s = g.state()
            self.check('start', s['level'] == 0, f'first new game in level {s["level"]}')
            ref, mask = self.reference()
            result['reference'] = {k: v for k, v in ref.items() if k != 'record'}
            self.shot('start')
            g.go_level(29, force=True)
            g.unpause(); g.settle(120); g.keys('play')
            if args.kilt:
                g.call('write_ram', addr=hex(DIFFICULTY), val='3', size=2)
            if not self.kill() or not self.page_and_continue() or not self.ending():
                return result
            g.boot()
            s = g.state()
            self.check('again', s['level'] == 0, f'new game after the ending in level {s["level"]}')
            now, _ = self.reference()
            self.shot('again')
            result['after'] = {k: v for k, v in now.items() if k != 'record'}
            x, y = bytes.fromhex(ref['record']), bytes.fromhex(now['record'])
            bad = [k for k, (o, n) in REGIONS.items() if any(x[i] != y[i] and i not in mask for i in range(o, o + n))]
            bad += ['god'] if now['god'] != ref['god'] else []
            self.check('fresh', not bad, f'differs from the first new game: {bad}' if bad else 'health, weapons, ammo, items, upgrades and god mode as at the first new game')
            result['record_diff'] = record_diff(ref['record'], now['record'], mask)
            print(f"   record bytes that differ (masked {len(mask)} moving): {result['record_diff'][:16]}", flush=True)
            if args.kilt:
                result['difficulty'] = [ref['difficulty'], now['difficulty']]
            moved, lease = self.walk()
            ok = moved > 300 and (self.view != 'first' or args.vanilla or 'active' in lease)
            self.check('play', ok, f"{'Up' if args.vanilla else 'W'} walked {moved}, first-person lease {lease}")
        finally:
            log = Path(g.log_path).read_text(errors='replace')
            bad = [l for l in log.splitlines() if 'dispatch miss' in l.lower() or 'freeze dump' in l.lower() or l.startswith('dma:')]
            self.check('log', not bad, bad[:3])
            g.close()
        return result


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--views', default='first,third')
    p.add_argument('--vanilla', action='store_true')
    p.add_argument('--endlevel', action='store_true', help='the console endlevel instead of the fight')
    p.add_argument('--kilt', action='store_true', help='difficulty 3 (KILT plays)')
    p.add_argument('--credit-skip', type=float, default=20.0, help='Escape after this much CREDIT (0: plays out)')
    p.add_argument('--limit-ending', type=float, default=330.0)
    p.add_argument('--weapons', default='5,7,8,10,4,9,6')
    p.add_argument('--per-weapon', type=float, default=12.0)
    p.add_argument('--stall', type=float, default=10.0)
    p.add_argument('--limit', type=float, default=300.0, help='seconds for the fight')
    p.add_argument('--out', type=Path, default=ROOT / 'research/d22m')
    p.add_argument('--port', type=int, default=9880)
    args = p.parse_args()
    args.mortal = False
    args.out = args.out.resolve()
    args.out.mkdir(parents=True, exist_ok=True)
    report, failed = [], 0
    with atlas.Guard():
        for i, view in enumerate(args.views.split(',')):
            r = Run(view, args, args.port + i)
            result = r.run()
            result['checks'] = r.fight.checks
            failed += any(not c['ok'] for c in r.fight.checks)
            report.append(result)
            name = 'report-vanilla.json' if args.vanilla else 'report.json'
            (args.out / name).write_text(json.dumps(report, indent=1))
    print(f'\n{len(report) - failed} of {len(report)} runs passed')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
