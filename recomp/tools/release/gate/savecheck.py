#!/usr/bin/env python3
"""savecheck.py NAME BUILD: every savestate slot in states/cards (copied; an earlier release made them) must load and run on; cards must be accepted; a new save must load too."""
import sys, os, json, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gate import *
name, spec = sys.argv[1:3]; out = RAW / name; out.mkdir(parents=True, exist_ok=True); rows = []; bad = 0
slots = sorted(int(re.search(r'slot(\d+)\.pst$', p.name)[1]) for p in (STATES / 'cards').rglob('*.pst'))
conf = settings('60'); conf['profiles']['modernized']['presentation'].update(internal_scale=1, window_width=1280)
import signal; signal.signal(signal.SIGTERM, lambda *a: (_ for _ in ()).throw(KeyboardInterrupt()))
g = Game(Build(spec), G / f'tmp/{name}', conf, STATES / 'cards', roomy=True)
try:
    g.ready()
    for s in slots:
        try: g.slot('load', s); g.wait_frames(60, 20); rows.append((s, 'ok'))
        except Exception as e: rows.append((s, 'FAIL ' + repr(e)[:120])); bad += 1
    try: g.slot('save', 11); g.wait_frames(20, 20); g.slot('load', 11); g.wait_frames(60, 20); rows.append(('new 11', 'ok'))
    except Exception as e: rows.append(('new 11', 'FAIL ' + repr(e)[:120])); bad += 1
finally: clean = g.close(); t = g.log_path.read_text(errors='replace'); (out / 'game.log').write_text(t)
rej = re.findall(r'boot_state: reject.*', t); loaded = len(re.findall(r'savestate: LOADED slot', t)); cards = re.findall(r'card slot=(\d).*?outcome=(\w+)', t)
res = dict(slots=slots, rows=rows, loaded=loaded, rejects=rej, cards=cards, clean=str(clean), verdict='PASS' if not bad and not rej and loaded == len(slots) + 1 and clean else 'FAIL')
(out / 'result.json').write_text(json.dumps(res, indent=1)); print(json.dumps(res))
print('ROW ' + ('PASS' if res['verdict'] == 'PASS' else 'FAIL: ' + '; '.join([str(x) for x in rows if x[1] != 'ok'] + rej + ([] if clean else ['no clean close'])))); sys.exit(res['verdict'] != 'PASS')
