#!/usr/bin/env python3
"""D24: a tour through every level of a finished download, and one sheet of pictures.

    python3 recomp/tools/release/level_tour.py RELEASE --disc FOLDER --output FOLDER

RELEASE is the unpacked .tar.gz. Every campaign level and challenge stage is loaded;
one picture is taken at its best view (assets/atlas/vistas.txt); then Duke walks about
for ten seconds, and the game must go on, new pictures must come and Duke must have
moved. Offscreen, with data folders of its own; two games side by side (--games).

OUTPUT gets level-tour.png (all pictures with names), level-tour.txt (a line for each
level) and the logs. The pictures are of the retail game: they stay on this computer.
Exit code 0 when every level passed.
"""
import argparse
import json
from pathlib import Path
import re
import shutil
import sys
import tempfile
import threading
import time
import types

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'local')]
import build_level_pictures as spots  # noqa: E402
import first_start  # noqa: E402

WATCH = 10                    # seconds of play in each level
UPDATES, PICTURES = 20, 10    # a second at the very least; the game makes 30 or 60 updates
MOVED = first_start.WALK / 3  # units: more than Duke drifts while he stands
EMPTY = 4                     # a picture of one color has less spread than this
WIDTH, COLUMNS, LABEL = 480, 4, 26
WAYS = ('play w', 'play w dx=6', 'play w', 'play w dx=-9', 'play s', 'play w dx=6')


class Problem(Exception):
    pass


def level_name(reply, number):
    """The console answers `Opening #3 TOXIC WASTE...`."""
    found = re.search(r'Opening #\d+ (.+?)\.\.\.', reply)
    return found[1].strip() if found else f'level {number}'


def judge(updates, pictures, seconds, moved, spread):
    """What is wrong with a visit; nothing when it is good."""
    bad = []
    if updates < UPDATES * seconds:
        bad.append(f'the game stood still ({updates / seconds:.0f} updates a second)')
    if pictures < PICTURES * seconds:
        bad.append(f'too few pictures ({pictures / seconds:.0f} a second)')
    if moved < MOVED:
        bad.append(f'Duke did not walk ({moved:.0f} units)')
    if spread < EMPTY:
        bad.append('the picture is empty')
    return bad


def spread(path):
    from PIL import Image, ImageStat
    with Image.open(path) as im:
        return max(ImageStat.Stat(im.convert('L')).stddev)


def visit(game, number, spot, picture, patience):
    """(name, what is wrong) of one level."""
    game.keys('play')
    names = []
    say, game.console = game.console, lambda line: names.append(say(line)) or names[-1]
    try:
        took = game.go_level(number, patience)
    finally:
        del game.console                    # the method again
    name = level_name(names[0] if names else '', number)
    game.god()
    game.settle(20)
    game.console('vista at ' + ' '.join(spot))
    game.settle(14)
    shot = game.shot(picture)
    game.console('vista off')
    game.settle(4)
    if not shot or not picture.is_file():
        return name, ['no picture']
    frames, shown = game.call('frame')['frame'], game.call('gl_present_ring', n=1)['total']
    start, moved, began, i = game.place(), 0, time.monotonic(), 0
    while (seconds := time.monotonic() - began) < WATCH:
        game.keys(WAYS[i % len(WAYS)])
        time.sleep(0.5)
        moved, i = max(moved, game.away(start)), i + (time.monotonic() - began > (i + 1) * WATCH / len(WAYS))
    game.keys('play')
    bad = judge(game.call('frame')['frame'] - frames, game.call('gl_present_ring', n=1)['total'] - shown, seconds, moved, spread(picture))
    if game.state()['level'] != number:
        bad.append('another level is running')
    print(f'{name}: loaded in {took:.0f} s, walked {moved:.0f}', flush=True)
    return name, bad


def lane(a, number, levels, where, results, data):
    """One game: its levels one after the other. A game that ends or hangs is started again for the next level."""
    b = types.SimpleNamespace(**vars(a))
    b.port, starts, game = a.port + number, 0, None
    try:
        for n in levels:
            name, bad = f'level {n}', []
            for attempt in range(2):          # the second time in a fresh game: it tells the level from the game before it
                try:
                    if game is None:
                        starts += 1
                        game = first_start.Start(b, data, starts)
                        game.wait_port(a.limit)
                        game.boot(a.patience)
                    name, bad = visit(game, n, where[n], a.output / f'level-{n:02d}.png', a.patience)
                    break
                except (first_start.Failed, SystemExit, RuntimeError, OSError, ValueError) as e:
                    gone = game is not None and game.p.poll() is not None
                    bad = [f'{"the game ended" if gone else "stopped"}: {e}']
                    if game is not None:
                        game.kill()
                        shutil.copy2(game.output, a.output / f'game-{number}-{starts}.log')
                        game = None
            else:
                bad.append('twice')
            results[n] = (name, bad)
        if game is not None:
            game.leave()
    except (first_start.Failed, OSError) as e:      # at the end of the lane
        results[f'end of game {number + 1}'] = (f'the end of game {number + 1}', [str(e)])
    finally:
        if game is not None:
            game.kill()


def sheet(results, folder, target):
    from PIL import Image, ImageDraw, ImageFont
    font = ImageFont.load_default(16)
    height = WIDTH * 9 // 16
    levels = [n for n in results if isinstance(n, int)]
    rows = -(-len(levels) // COLUMNS)
    whole = Image.new('RGB', (COLUMNS * WIDTH, max(1, rows) * (height + LABEL)), (20, 20, 20))
    draw = ImageDraw.Draw(whole)
    for i, n in enumerate(levels):
        x, y = i % COLUMNS * WIDTH, i // COLUMNS * (height + LABEL)
        name, bad = results[n]
        file = folder / f'level-{n:02d}.png'
        if file.is_file():
            with Image.open(file) as im:
                small = im.convert('RGB')
                small.thumbnail((WIDTH, height))
                whole.paste(small, (x + (WIDTH - small.width) // 2, y + (height - small.height) // 2))
        draw.text((x + 6, y + height + 4), f'{n:2d}  {name}' + ('  FAILED' if bad else ''), (255, 90, 80) if bad else (230, 230, 230), font)
    whole.save(target)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('release', type=Path)
    p.add_argument('--disc', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--data', type=Path, help='a data folder that first_start.py --data left: saves the setup')
    p.add_argument('--levels', default=','.join(map(str, spots.LEVELS)))
    p.add_argument('--games', type=int, default=2)
    p.add_argument('--port', type=int, default=9560)
    p.add_argument('--threads', type=int, default=0)
    p.add_argument('--patience', type=int, default=120)
    p.add_argument('--limit', type=int, default=1500, help='seconds for the setup')
    a = p.parse_args()
    a.release, a.disc, a.output = a.release.resolve(), a.disc.resolve(), a.output.resolve()
    a.start, a.container, a.wine = a.release / 'duke-ttk', None, False
    if not a.start.is_file():
        p.error(f'no start program {a.start}')
    where = spots.chosen(spots.SPOTS.read_text())
    levels = [int(n) for n in a.levels.split(',')]
    a.output.mkdir(parents=True, exist_ok=True)
    began, results = time.monotonic(), {}
    with tempfile.TemporaryDirectory(prefix='ttk-tour-', ignore_cleanup_errors=True) as tmp:
        folders = [Path(tmp) / str(i) for i in range(max(1, min(a.games, len(levels))))]
        first = folders[0]
        if a.data:
            shutil.copytree(a.data, first, symlinks=True)
        else:
            (first / 'duke-ttk-recomp').mkdir(parents=True)
            (first / 'duke-ttk-recomp/game').symlink_to(a.disc)
        try:
            if not a.data or len(folders) > 1:      # one start: sets up what is missing, once for all lanes
                game = first_start.Start(a, first, 0)
                try:
                    game.wait_port(a.limit)
                    game.leave()
                finally:
                    game.kill()
        except (first_start.Failed, OSError) as e:
            print(f'FAILED: {e}\nThe log: {a.output / "setup.log"}')
            shutil.copy2(first / 'start0.log', a.output / 'setup.log')
            return 1
        for f in folders[1:]:
            shutil.copytree(first, f, symlinks=True)
        lanes = [threading.Thread(target=lane, args=(a, i, levels[i::len(folders)], where, results, f)) for i, f in enumerate(folders)]
        for t in lanes:
            t.start()
            time.sleep(3)
        for t in lanes:
            t.join()
    for n in levels:
        results.setdefault(n, (f'level {n}', ['not visited']))
    results = {n: results[n] for n in [*levels, *(n for n in results if n not in levels)]}
    lines = [f'{"FAILED" if bad else "passed":7} {n if isinstance(n, int) else "":>2}  {name}{": " + ", ".join(bad) if bad else ""}' for n, (name, bad) in results.items()]
    failed = sum(bool(bad) for _, bad in results.values())
    lines.append(f'{len(results) - failed} passed, {failed} failed, {(time.monotonic() - began) / 60:.0f} minutes')
    (a.output / 'level-tour.txt').write_text('\n'.join(lines) + '\n')
    (a.output / 'level-tour.json').write_text(json.dumps({str(n): dict(name=name, problems=bad) for n, (name, bad) in results.items()}, indent=1) + '\n')
    sheet(results, a.output, a.output / 'level-tour.png')
    print('\n'.join(lines) + f'\nPictures: {a.output / "level-tour.png"}')
    return 1 if failed else 0


if __name__ == '__main__':
    raise SystemExit(main())
