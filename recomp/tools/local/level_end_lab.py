#!/usr/bin/env python3
"""D20L level-end lab: end levels the way a player does and check the page.

Each level runs in its own private offscreen game (atlas: private profile copy,
empty private memory cards, the player's files hashed and left alone). The
level is ended for real: `goto end` and a walk (with use) into the exit, or,
on the boss levels, the boss shot dead (health set to 1, Duke placed facing
it; in the air for WING'ED DEATH). A challenge stage (levels 21-26, D20L1)
is ended at its exit pad once its enemies-left count is cleared (`goto end
open`), as when every enemy is down. Then the level-end page is checked:

  open      the page opens over the vista, the prompts at once (input after
            0.4 s), Duke unseen and in god mode, his own god flag kept
  aspect    the picture keeps the profile's widescreen (no 4:3 pillars)
  smooth    the game keeps 60 updates a second; no GPU list errors or
            starvation in the log
  pads      no teleporter pad flares under the page
  bar       on a boss level, every boss bar draw under the page hidden
  save      (--save) SAVE GAME opens over the live vista (not black, same
            aspect), Escape comes back, a save is written to slot 1 and Duke's
            own god flag is in it; loading it reopens the page
  completed (challenge stages) the stage's bit in 0x800d79f7 is set, so the
            page reads COMPLETED, and the stage's timer stands still
  continue  CONTINUE starts the next level, widescreen kept

--route timeout (D20L2, challenge stages only): the stage's timer is run out
instead (written to 300), and GIVE UP (with REALLY QUIT? YES) is chosen on
the REPLAY LEVEL / GIVE UP page. The same checks, with in place of completed:

  failed    the page is the given-up stage's (no exit held), the stage's bit
            stays clear (the page reads FAILED), the game unpaused under it
            (the death list never comes back) and the stage timer held at 0
  no reward after CONTINUE, the stage's bit is still clear in the next level

    python3 recomp/tools/local/level_end_lab.py --levels 1,27,28,29 --save
    python3 recomp/tools/local/level_end_lab.py --levels all --ws 21:9
    python3 recomp/tools/local/level_end_lab.py --levels challenges --save
    python3 recomp/tools/local/level_end_lab.py --levels challenges --route timeout --save

--levels all is the campaign; challenges the six stages; every both.

Shots and a JSON report go to --out (default research/level-end-lab/, local).
Exit status 1 when a check fails.
"""
import argparse, json, math, os, struct, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atlas  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
LEVELS = [0, 1, 2, 3, 27, 5, 6, 7, 8, 28, 9, 10, 11, 12, 29]
CHALLENGES = [21, 22, 23, 24, 25, 26]
BOSSES = (27, 28, 29)
PORTAL_LEVELS = (0, 5, 9)
# Levels whose exit the lab cannot reach yet: their page is checked by hand
# or with the framing lab (vista spot N).
LAB_CANNOT_END = {2: "MINER 69ER's exit has conditions goto end does not know",
                  9: "PIG FACTORY's portal is a barrier the receptacles' code opens"}
EXIT_STATE, GAME_MODE, LEVEL, PHASE = 0x800c5684, 0x800bcbb0, 0x800be570, 0x800ce1b0
PLAYER, GOD = 0x800d7198, 0x800c3cc6
CHALLENGES_DONE, CHALLENGE_TIMER = 0x800d79f7, 0x800d82e0
PAGE_SAVE, PAGE_STATS = 12, 15
PAUSED, PAUSE_SCREEN, DEATH_LIST = 0x800be568, 0x800be56a, 9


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


class Lab:
    def __init__(self, g, out, level):
        self.g, self.out, self.level = g, out, level
        self.checks = []
        self.skipped = False

    def check(self, name, ok, detail=''):
        self.checks.append({'check': name, 'ok': bool(ok), 'detail': str(detail)})
        print(f"  {'PASS' if ok else 'FAIL'} {name}: {detail}", flush=True)

    def vista(self):
        return find_key(self.g.call('render_replay'), 'vista_lab') or {}

    def pad_flares(self):
        return find_key(self.g.call('ttk_input'), 'pad_flares')

    def tap(self, word, hold=0.12, after=0.35):
        self.g.keys(word)
        time.sleep(hold)
        self.g.keys('')
        time.sleep(after)

    def shot(self, name):
        path = self.out / f'{self.level:02d}_{name}.png'
        self.g.shot(str(path))
        return path

    def wait(self, cond, limit):
        end = time.monotonic() + limit
        while time.monotonic() < end:
            if cond():
                return True
            time.sleep(0.05)
        return False


def picture(path):
    """(content aspect, mean brightness) of a shot: pillar bands are measured
    from the side edges (columns whose mean is near black). The height is the
    whole picture: a black sky or void across the top or bottom of a shot
    (CHALLENGE STAGE 6's arena) is not a band."""
    from PIL import Image
    im = Image.open(path).convert('L')
    w, h = im.size
    px = im.load()
    def col_dark(x): return sum(px[x, y] for y in range(0, h, 8)) / (h / 8) < 3
    left = 0
    while left < w // 2 and col_dark(left): left += 1
    right = w - 1
    while right > w // 2 and col_dark(right): right -= 1
    cw, ch = right - left + 1, h
    mean = sum(px[x, y] for x in range(0, w, 6) for y in range(0, h, 6)) / ((w // 6 + 1) * (h // 6 + 1))
    return cw / max(1, ch), mean


def end_level(lab):
    g = lab.g
    lv = lab.level
    if lv in BOSSES:
        holder = g.u(0x800de720, 4)
        boss = g.u(holder + 4, 4) if holder else 0
        if not boss:
            return 'no boss'
        bx, by, bz = struct.unpack('<3i', g.ram(boss + 4, 12))
        dx, dy, dz = struct.unpack('<3i', g.ram(PLAYER + 4, 12))
        vx, vz = dx - bx, dz - bz
        l = math.hypot(vx, vz) or 1
        g.call('write_ram', addr=hex(boss + 0x32), val='0x01')
        g.call('write_ram', addr=hex(boss + 0x33), val='0x00')
        air = lv == 28
        for _ in range(10):
            bx, by, bz = struct.unpack('<3i', g.ram(boss + 4, 12))
            px, pz = bx + vx / l * 2500, bz + vz / l * 2500
            yaw = math.degrees(math.atan2(bx - px, bz - pz)) % 360
            g.console(f'goto {px:.0f} {by} {pz:.0f} {yaw:.1f}' + (' air' if air else ' quiet'))
            g.keys('play mouse1')
            time.sleep(1.5)
            if g.u(EXIT_STATE, 1) >= 6 or g.u(boss + 0x32, 2) == 0:
                break
        g.keys('')
        return 'killed' if g.u(boss + 0x32, 2) == 0 else 'boss alive'
    reply = g.console('goto end open' if lv in CHALLENGES else 'goto end').strip()
    g.settle(30)
    if lv in PORTAL_LEVELS and g.u(EXIT_STATE, 1) == 0:
        # The portal opens once the receptacles are filled: the exit state
        # the game's own opening sets (teleport_pad_usable reads it as 1).
        g.call('write_ram', addr=hex(EXIT_STATE), val='0x01')
        g.settle(10)
    end = time.monotonic() + 10
    k = 0
    while time.monotonic() < end and g.u(EXIT_STATE, 1) < 6:
        g.keys('play w' if k % 2 else 'play w e')
        k += 1
        time.sleep(0.12)
    g.keys('')
    return reply.splitlines()[-1][:80] if reply else ''


def give_up(lab):
    """D20L2: run the stage's timer out, then GIVE UP on the death list."""
    g = lab.g
    for k, b in enumerate((300).to_bytes(4, 'little')):
        g.call('write_ram', addr=hex(CHALLENGE_TIMER + k), val=hex(b))
    if not lab.wait(lambda: g.u(PAUSED, 2) == 1 and g.u(PAUSE_SCREEN, 2) == DEATH_LIST, 15):
        return 'no REPLAY LEVEL / GIVE UP page'
    time.sleep(0.4)
    lab.shot('give_up_list')
    lab.tap('down'); lab.tap('enter')      # GIVE UP: REALLY GIVE UP? on NO
    lab.shot('give_up_ask')
    lab.tap('up'); lab.tap('enter', after=0.2)
    return 'timed out, GIVE UP'


def run_level(lv, args, out, port):
    env = {}
    if args.rate or args.ws:
        orig = json.loads
        def patched(t, *a, **k):
            d = orig(t, *a, **k)
            if isinstance(d, dict) and 'profiles' in d:
                c = d['profiles']['modernized']['controls']
                if args.rate: c['frame_rate'] = args.rate
                if args.ws: c['widescreen'] = args.ws
            return d
        atlas.json.loads = patched
    g = atlas.Game(port=port, extra_env=env or None)
    lab = Lab(g, out, lv)
    print(f'== level {lv}', flush=True)
    try:
        g.boot()
        if g.state()['level'] != lv:
            g.go_level(lv, force=True)
        g.unpause()
        g.settle(120)
        play_shot = lab.shot('play')
        play_aspect, _ = picture(play_shot)
        god_before = g.u(GOD, 2)
        failed = args.route == 'timeout'
        if failed:
            how = give_up(lab)
            lab.check('ended', how.startswith('timed out'), how)
        else:
            how = end_level(lab)
            if g.u(EXIT_STATE, 1) < 6:
                lab.shot('exit')
            ended = lab.wait(lambda: g.u(EXIT_STATE, 1) >= 6, 15)
            if not ended and lv in LAB_CANNOT_END:
                print(f'  SKIP level {lv}: the lab cannot end it yet ({LAB_CANNOT_END[lv]})', flush=True)
                lab.skipped = True
                return lab
            lab.check('ended', ended, how)
        flares_before = lab.pad_flares()   # the portal opening flares in play; none after the end
        opened = lab.wait(lambda: lab.vista().get('end') == 1, 20)
        v = lab.vista()
        lab.check('open', opened, v)
        if not opened:
            return lab
        t_open = time.monotonic()
        first = lab.shot('page_first')
        time.sleep(0.6)
        page = lab.shot('page')
        aspect, mean = picture(page)
        lab.check('aspect', abs(aspect - play_aspect) < 0.04, f'page {aspect:.3f}, play {play_aspect:.3f}')
        lab.check('vista drawn', mean > 12, f'mean brightness {mean:.1f}')
        v = lab.vista()
        lab.check('prompts', v.get('wait_ms', 1) == 0 or time.monotonic() - t_open < 0.5, f"input wait {v.get('wait_ms')} ms")
        lab.check('god held', v.get('god') == 1 and v.get('god_before') == god_before, f"god {v.get('god')}, before {v.get('god_before')} (play {god_before})")
        lab.check('unseen', v.get('unseen', 0) > 0, f"+0x89c {v.get('unseen')}")
        if failed:
            done = g.u(CHALLENGES_DONE, 1) >> (lv - 21) & 1
            time.sleep(1.0)
            v = lab.vista()
            lab.check('failed', v.get('failed') == 1 and done == 0 and g.u(PAUSED, 2) == 0 and g.u(CHALLENGE_TIMER) == 0,
                      f"page failed {v.get('failed')}, bit {done}, paused {g.u(PAUSED, 2)}, timer {g.u(CHALLENGE_TIMER)}")
        elif lv in CHALLENGES:
            done = g.u(CHALLENGES_DONE, 1) >> (lv - 21) & 1
            t0 = g.u(CHALLENGE_TIMER)
            time.sleep(1.0)
            t1 = g.u(CHALLENGE_TIMER)
            lab.check('completed', done == 1 and t0 == t1, f'bit {done}, timer {t0} -> {t1}')
        f0 = g.call('frame')['frame']; time.sleep(2.0); f1 = g.call('frame')['frame']
        lab.check('smooth', f1 - f0 >= 110, f'{f1 - f0} updates in 2 s')
        flares_after = lab.pad_flares()
        lab.check('pads', flares_before is None or flares_after is None or flares_after == flares_before,
                  f'flares {flares_before} -> {flares_after}')
        if lv in BOSSES:
            v = lab.vista()
            lab.check('bar', v.get('bar_seen', 0) == 0 or v.get('bar_hidden') == v.get('bar_seen'),
                      f"bar draws {v.get('bar_seen')}, hidden {v.get('bar_hidden')}, odd rows {v.get('bar_odd')}")
        if args.save and lv not in (29,):
            lab.tap('down'); lab.tap('enter', after=0.8)
            v = lab.vista()
            s = lab.shot('save_page')
            a2, m2 = picture(s)
            lab.check('save over vista', v.get('page') == PAGE_SAVE and v.get('end') == 1, v)
            lab.check('save aspect', abs(a2 - play_aspect) < 0.04 and m2 > 12, f'{a2:.3f}, brightness {m2:.1f}')
            lab.tap('esc', after=0.8)
            v = lab.vista()
            s = lab.shot('after_cancel')
            a3, _ = picture(s)
            lab.check('cancel back', v.get('page') == PAGE_STATS and v.get('end') == 1, v)
            lab.check('cancel aspect', abs(a3 - play_aspect) < 0.04, f'{a3:.3f}')
            lab.tap('enter', after=0.8)          # SAVE GAME (cursor came back on it)
            lab.tap('enter', after=0.3)          # slot 1 (empty: saves at once)
            saved = lab.wait(lambda: lab.vista().get('saving') == 0 and lab.vista().get('page') == PAGE_STATS, 20)
            v = lab.vista()
            lab.check('saved', saved, v)
            lab.shot('saved')   # D50F: SAVED TO SLOT 01, in the prompts' place (D19Z16)
            time.sleep(3.2)
            lab.shot('saved_later')   # the prompts are back
            lab.check('god after save', v.get('god') == 1, v.get('god'))
            g.call('savestate', op='load', slot=0)
            time.sleep(2.0)
            reopened = lab.wait(lambda: lab.vista().get('end') == 1, 20)
            v = lab.vista()
            lab.check('load reopens page', reopened and (not failed or (v.get('failed') == 1 and g.u(PAUSED, 2) == 0)), v)
            if failed:
                lab.shot('loaded')
            lab.check('loaded god', v.get('god_before') == god_before, f"god before {v.get('god_before')} (play {god_before})")
        if lab.vista().get('cursor') == 1:
            lab.tap('up')
        lab.tap('enter', after=0.5)
        nxt = lab.wait(lambda: g.u(GAME_MODE, 2) == 1 and g.u(LEVEL, 4) != lv and g.u(PHASE, 2) == 2, 60)
        if lv == 29:
            lab.check('continue', g.u(GAME_MODE, 2) != 1 or nxt, f'mode {g.u(GAME_MODE, 2)} (the ending)')
        else:
            lab.check('continue', nxt, f'level {g.u(LEVEL, 4)}, mode {g.u(GAME_MODE, 2)}')
            if failed:
                done = g.u(CHALLENGES_DONE, 1) >> (lv - 21) & 1
                lab.check('no reward', done == 0, f'bit {done} in level {g.u(LEVEL, 4)}')
            if nxt:
                g.settle(60)
                a4, _ = picture(lab.shot('next'))
                lab.check('next aspect', abs(a4 - play_aspect) < 0.04, f'{a4:.3f}')
    finally:
        log = Path(g.log_path).read_text(errors='replace')
        bad = [l for l in log.splitlines() if l.startswith('dma:') or 'starvation_watchdog' in l]
        lab.check('log', not bad, bad[:3])
        for l in log.splitlines():
            if '[TTK vista]' in l:
                print('   ' + l, flush=True)
        g.close()
    return lab


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--levels', default='all')
    p.add_argument('--ws', help='widescreen for the private profile (16:9, 21:9, auto)')
    p.add_argument('--rate', help='frame_rate for the private profile (auto, 60, 180, ...)')
    p.add_argument('--save', action='store_true', help='also SAVE GAME, cancel, save, load')
    p.add_argument('--route', choices=('exit', 'timeout'), default='exit',
                   help='timeout: a challenge stage timed out and given up (D20L2)')
    p.add_argument('--out', type=Path, default=ROOT / 'research/level-end-lab')
    p.add_argument('--port', type=int, default=9810)
    args = p.parse_args()
    named = {'all': LEVELS, 'challenges': CHALLENGES, 'every': LEVELS + CHALLENGES}
    levels = named.get(args.levels) or [int(x) for x in args.levels.split(',')]
    if args.route == 'timeout' and any(lv not in CHALLENGES for lv in levels):
        p.error('--route timeout is for the challenge stages (21-26)')
    args.out = args.out.resolve()   # the game writes the shots from its own working directory
    args.out.mkdir(parents=True, exist_ok=True)
    report, failed = [], 0
    with atlas.Guard():
        for i, lv in enumerate(levels):
            lab = run_level(lv, args, args.out, args.port + i)
            bad = [c for c in lab.checks if not c['ok']]
            failed += bool(bad)
            report.append({'level': lv, 'skipped': lab.skipped, 'checks': lab.checks})
    (args.out / 'report.json').write_text(json.dumps(report, indent=1))
    skipped = sum(r['skipped'] for r in report)
    print(f'\n{len(levels) - failed - skipped} of {len(levels)} levels passed, {skipped} skipped; report {args.out / "report.json"}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
