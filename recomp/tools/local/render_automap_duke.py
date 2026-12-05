#!/usr/bin/env python3
"""D70B: Duke's sprite on the level map, pre-rendered from his own model, one
four-frame sheet per costume.

The method is documented in documentation/614-d70b-automap-sprite-method.md
(the pose, camera, lights and sprite finish, and how to make a sprite for a new
character the same way). In short: each costume's Duke model, rig and walk
from the owned disc, posed and rendered from above in Blender
(automap_duke_blender.py), then finished as a 90s pre-rendered sprite:
box-filtered down so the figure spans 64 texels, composited over near-black
and keyed with hard edges (the dark fringe of a sprite rendered over black), a
little contrast and saturation (a little more on blue denim), one 48-color
palette per costume for its four frames, no dither, and a soft dark halo so he
reads on any floor. 80x80 canvas, the figure centered with a clear border.
Four walk frames facing up, frame 0 (standing) the most compact.

The costume of each level comes from the disc: every level's group has Duke
as hierarchy 1, and its meshes are matched to the five costumes' (so the map
always shows the outfit the game loads).

    python3 recomp/tools/local/render_automap_duke.py            # check only
    python3 recomp/tools/local/render_automap_duke.py --assets   # render all, write the PNGs, the table and the .inc
    python3 recomp/tools/local/render_automap_duke.py --assets --costume roman   # one costume

--assets needs Blender and the owned disc (ttk_anim.py); its work files go to
recomp/analysis/d70b-render/ (ignored). Writes
recomp/assets/ui/automap/duke-COSTUME-N.png, costumes.json and
recomp/src/ttk/automap_duke_art.inc; tests/local/test_ui_art.py keeps the
.inc equal to them.
"""
import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
ASSETS = ROOT / 'assets/ui/automap'
TABLE = ASSETS / 'costumes.json'
INC = ROOT / 'src/ttk/automap_duke_art.inc'
WORK = ROOT / 'analysis/d70b-render'
SIZE, FIGURE, FRAMES = 80, 64, 4   # canvas, the render's square at sprite scale, walk frames
LEVELS = 32                        # level indices; one disc group DBnn each
# The five costumes, in sheet order, and the level group each is rendered from.
COSTUMES = (('modern', 0), ('oldwest', 1), ('medieval', 6), ('roman', 10), ('commando', 13))
DUKE = 1                           # Duke's hierarchy in every group
COLORS = 48
KEY_ALPHA = 96                     # coverage kept as sprite (of 255)
BLACK = (14, 10, 8)
HALO_RADIUS, HALO_ALPHA = 3, 0.55
JEANS = 1.0                        # strength of the denim lift (0 = off)


def png(costume, frame):
    return ASSETS / f'duke-{costume}-{frame}.png'


def render(group, work):
    work.mkdir(parents=True, exist_ok=True)
    blend = work / 'duke.blend'
    subprocess.run([sys.executable, str(HERE / 'ttk_anim.py'), 'blender-export', '--group', str(group),
                    '--animation', '10', '--animation', '72', '--animation', '74', str(blend)],
                   check=True, cwd=ROOT.parent, stdout=subprocess.DEVNULL)
    subprocess.run(['blender', '-b', str(blend), '--python', str(HERE / 'automap_duke_blender.py'), '--',
                    str(work / 'renders')], check=True, stdout=subprocess.DEVNULL)
    return [Image.open(work / f'renders/top_{k}.png').convert('RGBA') for k in range(FRAMES)]


def costume_of_levels():
    """Each level's costume: its group's Duke meshes matched to the five."""
    sys.path.insert(0, str(HERE))
    import ttk_anim

    def signature(group):
        try:
            g = ttk_anim.Group(group)
            model, _ = ttk_anim.blender_model_json(g, DUKE)
        except Exception:
            return None
        h = hashlib.sha256()
        for joint, mesh in sorted(zip(model['joints'], model['meshes']), key=lambda jm: jm[0]['rot_id']):
            h.update(bytes([joint['rot_id']]))
            for v in mesh['vertices']:
                h.update(b'%d,%d,%d;' % tuple(round(c) for c in v))
        return h.hexdigest()

    known = {signature(group): name for name, group in COSTUMES}
    table = []
    for level in range(LEVELS):
        sig = signature(level)
        table.append(known.get(sig, 'modern') if sig else 'modern')
    return table


def punch(c):
    import numpy as np
    lum = c.mean(-1, keepdims=True)
    c = lum + (c - lum) * 1.25
    c = np.clip((c - 128) * 1.12 + 128 + 6, 0, 255)
    # Denim: blue-leaning pixels a little more saturated and lighter, so the
    # jeans read as blue next to the leather (other hues untouched).
    r, g, b = c[..., 0], c[..., 1], c[..., 2]
    blue = np.clip((b - np.maximum(r, g)) / 24.0, 0, 1)[..., None] * JEANS
    lum = c.mean(-1, keepdims=True)
    boosted = np.clip(lum + (c - lum) * 1.6, 0, 255) * 1.12
    boosted[..., 2] += 10
    return np.clip(c + (boosted - c) * blue, 0, 255)


def sprites(renders):
    """512 px renders -> the finished 80x80 frames (one costume)."""
    import numpy as np   # render path only (the check runs without it)
    black = np.array(BLACK, float)
    small = []
    for im in renders:
        canvas = Image.new('RGBA', (SIZE, SIZE))
        canvas.paste(im.resize((FIGURE, FIGURE), Image.BOX), ((SIZE - FIGURE) // 2, (SIZE - FIGURE) // 2))
        small.append(np.array(canvas).astype(float))
    rgb = [punch(f[..., :3] * (f[..., 3:] / 255) + black * (1 - f[..., 3:] / 255)) for f in small]
    mask = [f[..., 3] >= KEY_ALPHA for f in small]
    pix = np.concatenate([r[m] for r, m in zip(rgb, mask)]).astype(np.uint8)
    palette = Image.fromarray(pix.reshape(1, -1, 3)).quantize(COLORS, method=Image.MEDIANCUT, dither=Image.Dither.NONE)
    out = []
    for r, m in zip(rgb, mask):
        q = np.array(Image.fromarray(r.astype(np.uint8)).quantize(palette=palette, dither=Image.Dither.NONE).convert('RGB'))
        sprite = Image.fromarray(np.dstack([q, np.where(m, 255, 0).astype(np.uint8)]), 'RGBA')
        glow = Image.fromarray(np.where(m, 255, 0).astype(np.uint8)).filter(ImageFilter.GaussianBlur(HALO_RADIUS))
        halo = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
        halo.putalpha(glow.point(lambda v: int(v * HALO_ALPHA)))
        frame = Image.new('RGBA', (SIZE, SIZE))
        frame.alpha_composite(halo)
        frame.alpha_composite(sprite)
        out.append(frame)
    return out


def argb(im):
    return [(a << 24) | (r << 16) | (g << 8) | b for r, g, b, a in im.getdata()]


def inc_text(sheets, table):
    """sheets: {costume: [four frames]}; table: costume name per level."""
    names = [name for name, _ in COSTUMES]
    lines = ['// D70B: Duke\'s top-down sprite on the level map, pre-rendered from his own',
             '// model: one sheet per costume (four walk frames side by side, facing up)',
             '// and each level\'s costume. Written by tools/local/render_automap_duke.py',
             '// --assets from assets/ui/automap/; tests/local/test_ui_art.py keeps it equal',
             '// to the PNGs and costumes.json. Do not edit by hand.',
             f'static constexpr int k_duke_w={SIZE}, k_duke_h={SIZE}, k_duke_frames={FRAMES}, k_duke_costumes={len(names)};',
             '// ' + ', '.join(f'{i} {n}' for i, n in enumerate(names)),
             f'static const uint8_t k_duke_costume_of_level[{LEVELS}]={{' + ','.join(str(names.index(c)) for c in table) + '};',
             f'static const uint32_t k_duke_sheet[{len(names) * SIZE * SIZE * FRAMES}]={{']
    for name in names:
        lines.append(f'    // {name}')
        px = [argb(f) for f in sheets[name]]
        for y in range(SIZE):
            row = []
            for f in px:
                row.extend(f[y * SIZE:(y + 1) * SIZE])
            for k in range(0, len(row), 16):
                lines.append('    ' + ','.join(f'0x{v:08x}u' for v in row[k:k + 16]) + ',')
    lines.append('};')
    return '\n'.join(lines) + '\n'


def load():
    sheets = {name: [Image.open(png(name, k)).convert('RGBA') for k in range(FRAMES)] for name, _ in COSTUMES}
    return sheets, json.loads(TABLE.read_text())['levels']


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--assets', action='store_true', help='render, write the PNGs, the table and the .inc')
    ap.add_argument('--costume', action='append', help='only these costumes (default: all)')
    a = ap.parse_args()
    if a.assets:
        ASSETS.mkdir(parents=True, exist_ok=True)
        for name, group in COSTUMES:
            if a.costume and name not in a.costume:
                continue
            for n, f in enumerate(sprites(render(group, WORK / name))):
                f.save(png(name, n))
            print(f'rendered {name} (DB{group:02d})')
        table = costume_of_levels()
        TABLE.write_text(json.dumps({'costumes': [n for n, _ in COSTUMES], 'levels': table}, indent=1) + '\n')
        sheets, table = load()
        INC.write_text(inc_text(sheets, table))
        print(f'wrote {INC.relative_to(ROOT)}; levels: ' + ' '.join(f'{i}:{c}' for i, c in enumerate(table)))
        return
    sheets, table = load()
    ok = INC.read_text() == inc_text(sheets, table)
    print('automap_duke_art.inc matches the PNGs' if ok else 'automap_duke_art.inc differs from the PNGs')
    raise SystemExit(0 if ok else 1)


if __name__ == '__main__':
    main()
