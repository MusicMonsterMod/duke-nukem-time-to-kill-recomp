#!/usr/bin/env python3
"""D18F movie lab: prove the recomp's own movie and still pictures (note 657).

Runs the player build offscreen (atlas.Game: a private settings copy, empty
private cards, SDL offscreen on the real GPU, the player's files hashed and
left alone) and records what the screen shows through the startup sequence.

  decode            decode every STR clip and .BS still of the owned disc with
                    the recomp's own decoder (ttk-movie-dump): per-frame hashes
                    of the 15-bit picture, sample PNGs
  original          the original's own playback (DNTTK_MOVIES=original): grab
                    the exact 15-bit display area (screenshot_file) every few
                    fields through the intro, the logos and the copyright
                    card, then match every grab against the decoded frames:
                    the original's MDEC output must equal one of ours, pixel
                    for pixel
  ending-original   the ending's VICTRY through the game's own player, every
                    grab matched against the decoded frames (D22L)
  owned             the recomp's playback: presented shots, the player's log
                    and timings (fill in with --skip-spam for the Escape route)

Output: research/d18f-movie-lab/<run>/ (local: retail-derived pictures).
"""
import argparse
import hashlib
import json
import shutil
import os
from pathlib import Path
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atlas  # noqa: E402
from disc_lab import Disc  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]            # recomp/
OUT = ROOT.parent / 'research' / 'd18f-movie-lab'
IMAGE = ROOT / 'disc' / 'time-to-kill.bin'
CLIPS = {0: 'LOGO', 1: 'GTLOGO', 2: 'INTRO', 3: 'VICTRY', 4: 'RTOPEN', 5: 'CREDIT', 6: 'KILT', 7: '3DRLOGO'}
STILLS = ['WARNING', 'COPY'] + [f'FAIL0{i}' for i in range(7)]


def dump_tool():
    for p in (ROOT / 'build-local' / 'ttk-movie-dump', ROOT / 'build-local' / 'tools' / 'ttk-movie-dump'):
        if p.exists():
            return p
    raise SystemExit('build ttk-movie-dump first: cmake --build --preset local-dev --target ttk-movie-dump')


def disc_files():
    d = Disc(IMAGE)
    try:
        return {f['path']: f for f in d.files()}
    finally:
        d.close()


def decode(out):
    files = disc_files()
    tool = dump_tool()
    report = {'clips': {}, 'stills': {}}
    for cid, name in CLIPS.items():
        f = files[f'/MOV/{name}A.STR;1']
        d = out / 'decoded' / name
        d.mkdir(parents=True, exist_ok=True)
        r = subprocess.run([str(tool), 'str', str(IMAGE), str(f['lba']), str(f['size'] // 2048), str(d), '50'],
                           capture_output=True, text=True)
        report['clips'][name] = {'id': cid, 'lba': f['lba'], 'sectors': f['size'] // 2048,
                                 'result': r.stdout.strip(), 'exit': r.returncode}
        print(name, r.stdout.strip(), flush=True)
    d = Disc(IMAGE)
    try:
        for name in STILLS:
            f = files[f'/DATA/{name}.BS;1']
            raw = d.read(f['lba'], f['size'])
            p = out / 'decoded' / 'stills'
            p.mkdir(parents=True, exist_ok=True)
            (p / f'{name}.bs').write_bytes(raw)
            r = subprocess.run([str(tool), 'bs', str(p / f'{name}.bs'), '512', '240', str(p / f'{name}.png')],
                               capture_output=True, text=True)
            report['stills'][name] = {'lba': f['lba'], 'bytes': f['size'], 'result': r.stdout.strip(), 'exit': r.returncode}
            print(r.stdout.strip(), flush=True)
    finally:
        d.close()
    (out / 'decode.json').write_text(json.dumps(report, indent=1))
    return report


def hash555(arr):
    """The dump tool's hash of a picture: SHA-256 of each channel's 5 bits."""
    return hashlib.sha256(arr.astype('uint8').tobytes()).hexdigest()


def load_hashes(out):
    table = {}
    for name in CLIPS.values():
        rows = (out / 'decoded' / name / 'frames.tsv').read_text().splitlines()[1:]
        for line in rows:
            c = line.split('\t')
            table.setdefault(c[7], []).append((name, int(c[0]), int(c[4]), int(c[5]), 15))
            table.setdefault(c[8], []).append((name, int(c[0]), int(c[4]), int(c[5]), 24))
    for name in STILLS:
        line = (out / 'decode.json')
        r = json.loads(line.read_text())['stills'][name]['result']
        table.setdefault(r.split('hash555=')[1].split()[0], []).append((name, 0, 512, 240, 15))
        table.setdefault(r.split('hash888=')[1].split()[0], []).append((name, 0, 512, 240, 24))
    return table


def match(path, table, sizes):
    """The grab against every decoded frame, at every row a picture can sit
    in the display, horizontally centered: as 15-bit (the grab's 5 bits a
    channel, a 15-bit display) and as 24-bit (a 24-bit display: the grab
    holds the MDEC's 8-bit output itself)."""
    import numpy as np
    from PIL import Image
    full = np.asarray(Image.open(path).convert('RGB')).astype(np.uint8)
    five = full >> 3
    H, W = full.shape[:2]
    for (w, h) in sizes:
        if w > W or h > H:
            continue
        x = (W - w) // 2
        for y in range(0, H - h + 1):
            for a in (five, full):
                hh = hashlib.sha256(np.ascontiguousarray(a[y:y + h, x:x + w]).tobytes()).hexdigest()
                if hh in table:
                    return table[hh], (x, y)
    return None, None


def original(out, seconds, port):
    import numpy as np  # noqa: F401  (match needs it)
    shots = out / 'grabs'
    shots.mkdir(parents=True, exist_ok=True)
    log = []
    with atlas.Guard():
        g = atlas.Game(port, extra_env={'DNTTK_MOVIES': 'original'})
        try:
            t0 = time.monotonic()
            n = 0
            skipped_intro = False
            while time.monotonic() - t0 < seconds:
                f = g.call('frame')['frame']
                mode = g.u(0x800bcbb0, 2)
                lba = g.call('cdrom_state').get('last_sector', {}).get('lba', -1)
                path = shots / f'grab{n:04d}.png'
                try:
                    g.call('screenshot_file', path=str(path))
                    ok = True
                except RuntimeError as e:
                    ok = False
                    log.append({'n': n, 'frame': f, 'error': str(e)[:120]})
                if ok:
                    log.append({'n': n, 'frame': f, 'mode': mode, 'lba': lba, 't': round(time.monotonic() - t0, 2)})
                n += 1
                # Skip the intro after a while so the logos and the card come sooner.
                if not skipped_intro and time.monotonic() - t0 > 40:
                    g.keys('enter'); time.sleep(0.15); g.keys('')
                    skipped_intro = True
                time.sleep(0.25)
        finally:
            g.close()
    (out / 'grabs.json').write_text(json.dumps(log, indent=1))
    return compare(out)


def compare(out):
    """Every grab against the decoded frames and stills (match())."""
    log = json.loads((out / 'grabs.json').read_text())
    table = load_hashes(out)
    sizes = sorted({(w, h) for v in table.values() for (_, _, w, h, _) in v})
    results = []
    for row in log:
        if 'error' in row:
            continue
        hit, at = match(out / 'grabs' / f"grab{row['n']:04d}.png", table, sizes)
        row['match'] = [list(x) for x in hit] if hit else None
        row['at'] = at
        results.append(row)
    summary = {'grabs': len(results), 'matched': sum(1 for r in results if r['match'])}
    by_clip = {}
    for r in results:
        if r['match']:
            by_clip.setdefault(r['match'][0][0], []).append(r['match'][0])
    summary['by_clip'] = {k: {'grabs': len(v), 'depth': sorted({m[4] for m in v}),
                              'frames': sorted({m[1] for m in v})} for k, v in by_clip.items()}
    summary['unmatched_by_mode'] = {}
    for r in results:
        if not r['match']:
            summary['unmatched_by_mode'][str(r['mode'])] = summary['unmatched_by_mode'].get(str(r['mode']), 0) + 1
    (out / 'original.json').write_text(json.dumps({'summary': summary, 'rows': results}, indent=1))
    print(json.dumps({k: v for k, v in summary.items() if k != 'by_clip'}),
          {k: (v['grabs'], v['depth']) for k, v in summary['by_clip'].items()}, flush=True)
    return summary


def survey(out, port, extra_env=None, script=None, spam=None, seconds=None):
    """Presented screenshots (what the window shows) through a scripted route,
    with the game's state at each: the startup by default (the intro, Enter
    after 20 s, the logos, the copyright card, the title's load, PRESS START).
    Times are from the launch. script: [(at_seconds, keys_word or None)]."""
    shots = out / 'present'
    shots.mkdir(parents=True, exist_ok=True)
    script = list(script if script is not None else [(20.0, 'enter')])
    rows = []
    with atlas.Guard():
        g = atlas.Game(port, extra_env=extra_env or {})
        try:
            t0 = time.monotonic()
            n = 0
            end = seconds or (max(t for t, _ in script) + 45 if script else 90)
            while time.monotonic() - t0 < end:
                t = time.monotonic() - t0
                while script and script[0][0] <= t:
                    _, word = script.pop(0)
                    if word:
                        g.keys(word); time.sleep(0.12); g.keys('')
                if spam and t > 1.0:
                    g.keys(spam); time.sleep(0.1); g.keys('')
                path = shots / f'shot{n:04d}.png'
                row = {'n': n, 't': round(t, 2), 'frame': g.call('frame')['frame'], 'mode': g.u(0x800bcbb0, 2),
                       'front': g.u(0x800d24e4, 2), 'sub': g.u(0x800d24e2, 2),
                       'mdec': g.call('fmv_state').get('mdec_decode_count')}
                try:
                    row['media'] = g.call('ttk_media')
                except Exception:
                    pass
                row['shot'] = g.shot(path)
                rows.append(row)
                n += 1
                time.sleep(0.4)
        finally:
            try:
                shutil.copy2(g.log_path, out / 'run.log')
            except OSError:
                pass
            g.close()
    (out / 'survey.json').write_text(json.dumps(rows, indent=1))
    return rows


def card(out, port, extra_env=None, rounds=2, leave_after=2.0, selector=0):
    """Quit to the menu from play (pause, MAIN MENU, YES): the game over
    screen's card, with presented shots and the player's state; Escape
    leaves it after leave_after seconds (0: wait for CONTINUE, then Enter)."""
    shots = out / 'card'
    shots.mkdir(parents=True, exist_ok=True)
    rows = []
    def tap(g, word, wait=0.35):
        g.keys(word); time.sleep(0.12); g.keys(''); time.sleep(wait)
    with atlas.Guard():
        g = atlas.Game(port, extra_env=extra_env or {})
        try:
            g.boot()
            for r in range(rounds):
                if r:
                    g.boot()
                time.sleep(2.0)
                if selector:   # the movie-replay pad cheats' selector (note 560), set as the cheat sets it
                    g.call('write_ram', addr='800c3d80', val=str(selector))
                tap(g, 'esc', 0.8)          # pause
                tap(g, 'up'); tap(g, 'up')  # RESUME -> QUIT GAME -> MAIN MENU
                tap(g, 'enter', 0.6)        # MAIN MENU? (NO first)
                tap(g, 'up'); tap(g, 'enter', 0.2)
                t0 = time.monotonic()
                left = False
                n = 0
                while time.monotonic() - t0 < (14 if not selector else 70):
                    t = time.monotonic() - t0
                    mode = g.u(0x800bcbb0, 2)
                    row = {'round': r, 'n': n, 't': round(t, 2), 'mode': mode, 'front': g.u(0x800d24e4, 2),
                           'media': g.call('ttk_media').get('media'), 'mdec': g.call('fmv_state').get('mdec_decode_count')}
                    row['shot'] = g.shot(shots / f'r{r}_{n:03d}.png')
                    rows.append(row)
                    n += 1
                    if mode == 3 and not left and t >= (leave_after or 6.5) and row['media'].get('kind') != 'movie':
                        tap(g, 'esc' if leave_after else 'enter', 0.0)
                        left = True
                    if left and mode == 0 and g.u(0x800d24e4, 2) == 12:
                        break
                    time.sleep(0.25)
        finally:
            try:
                shutil.copy2(g.log_path, out / 'run.log')
            except OSError:
                pass
            g.close()
    (out / 'card.json').write_text(json.dumps(rows, indent=1))
    return rows


def ending(out, port, extra_env=None, kilt=False, credit_skip=20.0, seconds=150, dense=False, after=0.0):
    """The campaign's ending through the game's own code: the last level
    (index 29, MOLOCH), the console's endlevel (the level-end screen), Enter
    at its CONTINUE, then the ending's movies (VICTRY, KILT on difficulty 3,
    CREDIT). kilt: difficulty 3 written first (a RAM fixture). Escape skips
    CREDIT after credit_skip seconds of it (0: it plays out). dense: a shot
    every sample, about 20 a second (the cut from the level end). after: keep
    recording this many seconds once CREDIT has gone (into the title's load)."""
    shots = out / 'ending'
    shots.mkdir(parents=True, exist_ok=True)
    rows = []
    with atlas.Guard():
        g = atlas.Game(port, extra_env=extra_env or {})
        try:
            g.boot()
            g.go_level(29)
            time.sleep(2.0)
            if kilt:
                g.call('write_ram', addr='800c3d7c', val='3', size=2)
            reply = g.console('endlevel')
            t0 = time.monotonic()
            n = 0
            credit_at = None
            gone_at = None
            skipped = False
            movies_seen = False
            while time.monotonic() - t0 < seconds:
                t = time.monotonic() - t0
                m = g.call('ttk_media').get('media', {})
                row = {'n': n, 't': round(t, 2), 'mode': g.u(0x800bcbb0, 2), 'level': g.u(0x800bc570, 2),
                       'front': g.u(0x800d24e4, 2), 'media': m, 'mdec': g.call('fmv_state').get('mdec_decode_count')}
                if dense or n % 4 == 0:
                    row['shot'] = g.shot(shots / f'e{n:04d}.png')
                rows.append(row)
                n += 1
                if m.get('kind') == 'movie':
                    movies_seen = True
                if m.get('kind') != 'movie' and row['mode'] not in (3,) and t > 3 and not movies_seen:
                    g.keys('enter'); time.sleep(0.1); g.keys('')   # the level end's CONTINUE
                if m.get('name') == 'CREDIT' and m.get('kind') == 'movie' and credit_at is None:
                    credit_at = t
                if credit_at is not None and credit_skip and not skipped and t - credit_at >= credit_skip:
                    g.keys('esc'); time.sleep(0.12); g.keys('')
                    skipped = True
                if credit_at is not None and m.get('kind') == 'none' and gone_at is None:
                    gone_at = t
                if gone_at is not None and t - gone_at >= after and (after or (row['mode'] == 0 and row['front'] == 12)):
                    break
                time.sleep(0.02 if dense else 0.25)
            rows.insert(0, {'endlevel': reply})
        finally:
            try:
                shutil.copy2(g.log_path, out / 'run.log')
            except OSError:
                pass
            g.close()
    (out / 'ending.json').write_text(json.dumps(rows, indent=1))
    return rows


def resume(out, port, extra_env=None):
    """A savestate made during the INTRO (private temporary card folder):
    load it 4 s later and check the clip resumes where it was and plays on;
    then the debug quit during GTLOGO ends the program cleanly."""
    rows = {}
    with atlas.Guard():
        g = atlas.Game(port, extra_env=extra_env or {})
        try:
            tw = time.monotonic()
            def media():
                m = g.call('ttk_media').get('media', {})
                m['wall'] = round(time.monotonic() - tw, 2)
                m['frame_no'] = g.call('frame')['frame']
                return m
            t0 = time.monotonic()
            while time.monotonic() - t0 < 60 and not (media().get('name') == 'INTRO' and media().get('frame', 0) >= 90):
                time.sleep(0.2)
            saved = media()
            rows['save_reply'] = g.call('savestate', op='save', slot=0)
            time.sleep(0.5)
            rows['saved'] = media()
            time.sleep(4.0)
            rows['before_load'] = media()
            rows['load_reply'] = g.call('savestate', op='load', slot=0)
            time.sleep(1.5)
            rows['after_load'] = media()
            g.shot(out / 'resume_after_load.png')
            time.sleep(3.0)
            rows['later'] = media()
            g.keys('esc'); time.sleep(0.12); g.keys('')
            t1 = time.monotonic()
            while time.monotonic() - t1 < 20 and media().get('name') != 'GTLOGO':
                time.sleep(0.2)
            time.sleep(1.0)
            rows['gtlogo'] = media()
            try:
                g.call('quit')
            except Exception as e:
                rows['quit_reply'] = str(e)
            for _ in range(100):
                if g.p.poll() is not None:
                    break
                time.sleep(0.1)
            rows['exit_code'] = g.p.poll()
        finally:
            try:
                shutil.copy2(g.log_path, out / 'run.log')
            except OSError:
                pass
            g.close()
    (out / 'resume.json').write_text(json.dumps(rows, indent=1))
    print(json.dumps({k: (v if not isinstance(v, dict) or 'frame' not in v else {x: v.get(x) for x in ('name', 'frame', 't', 'resumes', 'skips', 'wall', 'frame_no')}) for k, v in rows.items()}, indent=1))
    return rows


def ending_original(out, port, seconds=12.0, table_run='baseline'):
    """D22L: the ending's first movie (VICTRY) through the game's own player
    (DNTTK_MOVIES=original): from level 29, endlevel and Enter at CONTINUE,
    then the exact display area (screenshot_file) as fast as the debug port
    allows for `seconds` once the emulated MDEC starts decoding. Every grab is
    matched against the recomp's decoded frames (the table from `table_run`'s
    decode): what the original shows, pixel for pixel, frame by frame."""
    shots = out / 'grabs'
    shots.mkdir(parents=True, exist_ok=True)
    log = []
    with atlas.Guard():
        g = atlas.Game(port, extra_env={'DNTTK_MOVIES': 'original'})
        try:
            g.boot()
            g.go_level(29)
            time.sleep(2.0)
            mdec0 = g.call('fmv_state').get('mdec_decode_count') or 0   # the startup's own decodes
            g.console('endlevel')
            t0 = time.monotonic()
            started = None
            n = 0
            while time.monotonic() - t0 < 60:
                mdec = g.call('fmv_state').get('mdec_decode_count') or 0
                if mdec > mdec0 + 2 and started is None:
                    started = time.monotonic()
                if started is None:
                    if time.monotonic() - t0 > 3 and g.u(0x800bcbb0, 2) == 1:   # the level end's CONTINUE only
                        g.keys('enter'); time.sleep(0.1); g.keys('')
                    time.sleep(0.1)
                    continue
                if time.monotonic() - started > seconds:
                    break
                path = shots / f'grab{n:04d}.png'
                try:
                    g.call('screenshot_file', path=str(path))
                    log.append({'n': n, 'mdec': mdec, 'mode': g.u(0x800bcbb0, 2),
                                't': round(time.monotonic() - started, 2)})
                except RuntimeError as e:
                    log.append({'n': n, 'error': str(e)[:120]})
                n += 1
        finally:
            try:
                shutil.copy2(g.log_path, out / 'run.log')
            except OSError:
                pass
            g.close()
    (out / 'grabs.json').write_text(json.dumps(log, indent=1))
    table = load_hashes(OUT / table_run)
    sizes = sorted({(w, h) for v in table.values() for (_, _, w, h, _) in v})
    for row in log:
        if 'error' in row:
            continue
        hit, at = match(shots / f"grab{row['n']:04d}.png", table, sizes)
        row['match'] = [list(x) for x in hit] if hit else None
        row['at'] = at
    ok = [r for r in log if r.get('match')]
    summary = {'grabs': sum(1 for r in log if 'error' not in r), 'matched': len(ok),
               'frames': sorted({m[1] for r in ok for m in r['match'] if m[0] == 'VICTRY'})}
    (out / 'original.json').write_text(json.dumps({'summary': summary, 'rows': log}, indent=1))
    print(json.dumps(summary), flush=True)
    return summary


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('step', choices=('decode', 'original', 'compare', 'survey', 'card', 'ending', 'ending-original', 'resume'))
    p.add_argument('--run', default='run1')
    p.add_argument('--seconds', type=float, default=110)
    p.add_argument('--port', type=int, default=9741)
    p.add_argument('--spam', default='', help='survey: press this key word every step from 1 s (esc, enter)')
    p.add_argument('--rounds', type=int, default=2, help='card: quits to the menu')
    p.add_argument('--leave', type=float, default=2.0, help='card: Escape after this many seconds (0: Enter at CONTINUE)')
    p.add_argument('--selector', type=int, default=0, help='card: the replay selector first (1 INTRO, 2 VICTRY, 3 CREDIT, 4 KILT)')
    p.add_argument('--kilt', action='store_true', help='ending: difficulty 3 (KILT plays)')
    p.add_argument('--credit-skip', type=float, default=20.0, help='ending: Escape after this much CREDIT (0: plays out)')
    p.add_argument('--dense', action='store_true', help='ending: a shot every sample')
    p.add_argument('--after', type=float, default=0.0, help='ending: keep recording this long after CREDIT')
    p.add_argument('--natural', action='store_true', help='survey: no keys at all')
    p.add_argument('--movies', default='', help='DNTTK_MOVIES for the run (original: the guest plays them)')
    a = p.parse_args()
    out = OUT / a.run
    out.mkdir(parents=True, exist_ok=True)
    if a.step == 'decode':
        decode(out)
    elif a.step == 'original':
        if not (out / 'decode.json').exists():
            decode(out)
        original(out, a.seconds, a.port)
    elif a.step == 'compare':
        compare(out)
    elif a.step == 'ending':
        env = {'DNTTK_MOVIES': a.movies} if a.movies else {}
        ending(out, a.port, env, kilt=a.kilt, credit_skip=a.credit_skip, seconds=a.seconds, dense=a.dense, after=a.after)
    elif a.step == 'ending-original':
        ending_original(out, a.port, seconds=a.seconds)
    elif a.step == 'resume':
        resume(out, a.port)
    elif a.step == 'card':
        env = {'DNTTK_MOVIES': a.movies} if a.movies else {}
        card(out, a.port, env, rounds=a.rounds, leave_after=a.leave, selector=a.selector)
    elif a.step == 'survey':
        env = {'DNTTK_MOVIES': a.movies} if a.movies else {}
        script = [] if a.spam or a.natural else None
        survey(out, a.port, env, script=script, spam=a.spam or None, seconds=a.seconds if (a.spam or a.natural) else None)


if __name__ == '__main__':
    main()
