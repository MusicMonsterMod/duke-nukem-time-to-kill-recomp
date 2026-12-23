#!/usr/bin/env python3
"""D08G10: the LEVEL SELECT pictures, all 21 levels at once, from the owned disc.

The built game itself takes them: private offscreen launches (tools/local/
atlas.py: a private settings copy, empty memory cards) travel to each level and
photograph one of its vista spots (assets/atlas/vistas.txt). The levels are
shared between a few launches that run side by side.

    python3 tools/local/build_level_pictures.py          # when missing or the spots changed
    python3 tools/local/build_level_pictures.py --force

Output: ttk-levels.pack beside the game ("TTKLVL1\\0", count, width, height,
then per level its index and RGB rows, little endian), loaded by game_menu.cpp.
Retail-derived: local build output only, never tracked. Without it the page
shows the names and no pictures. documentation/678-d08g10-cheat-review.md.
"""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
SPOTS = ROOT / 'assets/atlas/vistas.txt'
W, H = 128, 96      # SAVESTATE_THUMB_W, SAVESTATE_THUMB_H
MAGIC = b'TTKLVL1\0'
# Level index -> which of its spots (in vistas.txt order) shows it best.
LEVELS = {0: 0, 1: 0, 2: 1, 3: 0, 27: 0, 21: 0, 22: 0,
          5: 0, 6: 0, 7: 0, 8: 1, 28: 0, 23: 1, 24: 0,
          9: 1, 10: 0, 11: 0, 12: 0, 29: 1, 25: 1, 26: 0}


def spots(text):
    """Level index -> its spots, each the six words `vista at` takes."""
    out = {}
    for line in text.splitlines():
        f = line.split('#')[0].split()
        if f:
            out.setdefault(int(f[0]), []).append(f[1:7])
    return out


def chosen(text):
    table = spots(text)
    return {n: table[n][i] for n, i in LEVELS.items()}


def stamp(text):
    return hashlib.sha256(repr(sorted(chosen(text).items())).encode()).hexdigest()


def pack(pictures):
    out = [MAGIC, struct.pack('<III', len(pictures), W, H)]
    for n, rgb in sorted(pictures.items()):
        if len(rgb) != W * H * 3:
            raise ValueError(f'level {n}: {len(rgb)} bytes')
        out += [struct.pack('<I', n), rgb]
    return b''.join(out)


def picture(path):
    """The 4:3 middle of a shot (its black bars off) at the thumbnail's size, as RGB bytes."""
    from PIL import Image
    im = Image.open(path).convert('RGB')
    box = im.getbbox() or (0, 0, im.width, im.height)
    bar_x = min(box[0], im.width - box[2])      # a letterboxed picture: the same bar on both sides
    bar_y = min(box[1], im.height - box[3])
    im = im.crop((bar_x, bar_y, im.width - bar_x, im.height - bar_y))
    w = min(im.width, im.height * 4 // 3)
    h = min(im.height, w * 3 // 4)
    x, y = (im.width - w) // 2, (im.height - h) // 2
    return im.crop((x, y, x + w, y + h)).resize((W, H), Image.LANCZOS).tobytes()


def take(levels, port, out):
    """One launch: a picture per level into out/."""
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import atlas
    where = chosen(SPOTS.read_text())
    game = atlas.Game(port=port, alongside=True)
    try:
        game.boot()
        for n in levels:
            game.go_level(n, 60, True)
            game.settle(20)
            game.console('vista at ' + ' '.join(where[n]))
            game.settle(14)
            if not game.shot(out / f'{n}.png'):
                raise SystemExit(f'level {n}: no picture')
            game.console('vista off')
            game.settle(4)
            print(f'level {n}', flush=True)
    finally:
        game.close()


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('--output', type=Path, default=ROOT / 'build-local/ttk-levels.pack')
    p.add_argument('--force', action='store_true', help='take them again')
    p.add_argument('--launches', type=int, default=max(2, min(5, (os.cpu_count() or 4) // 4)), help='games side by side (default: by the processor, 2 to 5)')
    p.add_argument('--port', type=int, default=9740)
    p.add_argument('--part', help=argparse.SUPPRESS)
    p.add_argument('--shots', type=Path, help=argparse.SUPPRESS)
    a = p.parse_args()
    if a.part:
        take([int(n) for n in a.part.split(',')], a.port, a.shots)
        return 0
    want = stamp(SPOTS.read_text())
    note = a.output.with_suffix('.stamp')
    if not a.force and a.output.is_file() and note.is_file() and note.read_text().strip() == want:
        print('level pictures: up to date')
        return 0
    if subprocess.run(['pgrep', '-x', 'Duke_Nukem__Tim'], capture_output=True).stdout:
        print('level pictures: a game is running; close it and run this again', file=sys.stderr)
        return 1
    levels = list(LEVELS)
    n = max(1, min(a.launches, len(levels)))
    with tempfile.TemporaryDirectory(prefix='ttk-levels-') as tmp:
        tmp = Path(tmp)
        missing = levels
        for count in (n, 1):    # what a launch missed, once more on its own
            jobs = []
            for i in range(min(count, len(missing))):
                jobs.append(subprocess.Popen([sys.executable, __file__, '--part', ','.join(map(str, missing[i::count])),
                                              '--port', str(a.port + i), '--shots', str(tmp)]))
                time.sleep(3)   # two launches in the same instant fail to start (one shared state file)
            for j in jobs:
                j.wait()
            missing = [k for k in levels if not (tmp / f'{k}.png').is_file()]
            if not missing:
                break
        if missing:
            print(f'level pictures: levels {missing} could not be photographed; nothing written', file=sys.stderr)
            return 1
        data = pack({k: picture(tmp / f'{k}.png') for k in levels})
    part = a.output.with_suffix('.part')
    part.write_bytes(data)
    os.replace(part, a.output)
    note.write_text(want + '\n')
    print(f'level pictures: {len(levels)} levels in {a.output.name}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
