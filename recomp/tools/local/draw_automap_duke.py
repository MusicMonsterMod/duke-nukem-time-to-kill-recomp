"""D70: Duke's own sprite for the level map, seen from above (original art).

An original top-down Duke in the Time to Kill style: flat-top blond hair,
the brown leather vest with its straps, bare arms, blue jeans and boots, the pistol held forward.
Four walk frames (EDuke32's top-down player tile animates the same way),
facing up. Painted at 4x (his look checked against the game's own third-person model) and reduced, so the edges are smooth at any size.

    python3 recomp/tools/local/draw_automap_duke.py           # check only
    python3 recomp/tools/local/draw_automap_duke.py --assets  # write the PNGs and the .inc

Writes recomp/assets/ui/automap/duke-top-N.png and
recomp/src/ttk/automap_duke_art.inc; tests/local/test_ui_art.py keeps the
.inc equal to the PNGs.
"""
import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / 'assets/ui/automap'
INC = ROOT / 'src/ttk/automap_duke_art.inc'
SIZE, SS, FRAMES = 64, 4, 4

OUTLINE = (20, 12, 8, 255)
SKIN, SKIN_DARK, SKIN_LIGHT = (214, 150, 104, 255), (150, 94, 60, 255), (240, 186, 140, 255)
SHIRT, SHIRT_DARK, SHIRT_LIGHT = (92, 52, 28, 255), (50, 28, 14, 255), (128, 78, 42, 255)   # the leather vest
STRAP, COLLAR, BAND = (30, 16, 10, 255), (170, 34, 26, 255), (24, 22, 24, 255)
JEANS, JEANS_DARK = (52, 78, 138, 255), (28, 42, 82, 255)
BOOT = (46, 30, 22, 255)
HAIR, HAIR_DARK, HAIR_LIGHT = (226, 190, 84, 255), (150, 114, 40, 255), (252, 230, 150, 255)
GUN, GUN_LIGHT = (58, 60, 66, 255), (150, 154, 162, 255)


def frame(n):
    S = SIZE * SS
    img = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = S / 2
    u = SS  # one final pixel

    def ell(cx, cy, rx, ry, fill, outline=None, width=0):
        d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=fill, outline=outline, width=width)

    def poly(points, fill):
        d.polygon(points, fill=fill)

    # Walk: legs and arms swing opposite (frames 1 and 3), 0 and 2 pass through.
    swing = (0, 1, 0, -1)[n]
    # Shadow on the ground.
    shadow = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse([c - 21 * u, c - 17 * u, c + 21 * u, c + 19 * u], fill=(0, 0, 0, 110))
    img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(3 * u)))
    # Boots and legs (seen past the hips, front and back).
    for side in (-1, 1):
        step = swing * side          # 1: this leg forward, -1: back, 0: passing
        hx, hy = c + side * 6 * u, c + 5 * u
        fx, fy = c + side * 7 * u, (c - 15 * u if step > 0 else c + 17 * u if step < 0 else c + 12 * u)
        d.line([(hx, hy), (fx, fy)], fill=OUTLINE, width=int(10 * u))
        d.line([(hx, hy), (fx, fy)], fill=JEANS, width=int(8 * u))
        d.line([(hx + side * 2 * u, hy), (fx + side * 2 * u, fy)], fill=JEANS_DARK, width=int(3 * u))
        ell(fx, fy + (-2 * u if step > 0 else 2 * u), 4.2 * u, 4 * u, OUTLINE)
        ell(fx, fy + (-2 * u if step > 0 else 2 * u), 3.3 * u, 3.1 * u, BOOT)
    # Arms: the left swings, the right holds the pistol forward.
    arm = swing * 4 * u
    ell(c - 17 * u, c + 1 * u + arm, 5 * u, 9 * u, OUTLINE)
    ell(c - 17 * u, c + 1 * u + arm, 4 * u, 8 * u, SKIN)
    ell(c - 18.5 * u, c + 2 * u + arm, 2 * u, 6 * u, SKIN_DARK)
    d.rectangle([c - 20.5 * u, c + 4 * u + arm, c - 13 * u, c + 6 * u + arm], fill=BAND)
    ell(c - 16.5 * u, c + 8 * u + arm, 3.4 * u, 3.2 * u, SKIN_DARK)
    # Right arm reaching forward to the gun.
    poly([(c + 11 * u, c - 5 * u), (c + 19 * u, c - 3 * u), (c + 13 * u, c - 17 * u), (c + 7 * u, c - 16 * u)], OUTLINE)
    poly([(c + 12 * u, c - 5 * u), (c + 18 * u, c - 4 * u), (c + 12.5 * u, c - 16 * u), (c + 8 * u, c - 15.5 * u)], SKIN)
    poly([(c + 15 * u, c - 4.5 * u), (c + 18 * u, c - 4 * u), (c + 12.5 * u, c - 16 * u), (c + 11 * u, c - 15.5 * u)], SKIN_DARK)
    # The pistol, pointing ahead.
    d.rectangle([c + 7.5 * u, c - 28 * u, c + 12.5 * u, c - 14 * u], fill=OUTLINE)
    d.rectangle([c + 8.5 * u, c - 27 * u, c + 11.5 * u, c - 15 * u], fill=GUN)
    d.rectangle([c + 9.3 * u, c - 26 * u, c + 10.2 * u, c - 16 * u], fill=GUN_LIGHT)
    ell(c + 10 * u, c - 15 * u, 3.6 * u, 3.2 * u, OUTLINE)
    ell(c + 10 * u, c - 15 * u, 2.7 * u, 2.4 * u, SKIN_LIGHT)
    # Torso: broad shoulders in the leather vest.
    ell(c, c, 17 * u, 11 * u, OUTLINE)
    ell(c, c, 16 * u, 10 * u, SHIRT)
    ell(c - 3 * u, c + 3 * u, 12 * u, 6 * u, SHIRT_DARK)
    ell(c + 2 * u, c - 3 * u, 11 * u, 5 * u, SHIRT_LIGHT)
    ell(c, c - 1 * u, 13 * u, 7 * u, SHIRT)
    # The vest's straps crossing the back, and its red collar.
    d.line([(c - 11 * u, c - 6 * u), (c + 9 * u, c + 8 * u)], fill=STRAP, width=int(2.2 * u))
    d.line([(c + 11 * u, c - 6 * u), (c - 9 * u, c + 8 * u)], fill=STRAP, width=int(2.2 * u))
    ell(c, c - 3 * u, 9.5 * u, 6 * u, COLLAR)
    # Bare shoulders where the vest ends.
    for side in (-1, 1):
        ell(c + side * 14 * u, c - 1 * u, 4 * u, 5 * u, SKIN)
        ell(c + side * 15 * u, c, 2.4 * u, 3.6 * u, SKIN_DARK)
    # Neck and head: the flat-top, a little ahead of the shoulders.
    ell(c, c - 3 * u, 7 * u, 7 * u, SKIN_DARK)
    ell(c, c - 4 * u, 8.6 * u, 9 * u, OUTLINE)
    ell(c, c - 4 * u, 7.6 * u, 8 * u, SKIN)   # ears and nape show at the rim
    d.rounded_rectangle([c - 6.8 * u, c - 11.5 * u, c + 6.8 * u, c + 2.5 * u], radius=3 * u, fill=HAIR_DARK)
    d.rounded_rectangle([c - 6 * u, c - 10.8 * u, c + 6 * u, c + 1.6 * u], radius=2.6 * u, fill=HAIR)
    d.rounded_rectangle([c - 4.2 * u, c - 9.6 * u, c + 2.6 * u, c - 2 * u], radius=2 * u, fill=HAIR_LIGHT)
    for k in range(-2, 3):   # the flat-top's bristles
        x = c + k * 2.4 * u
        d.line([(x, c - 9.8 * u), (x, c + 0.6 * u)], fill=HAIR_DARK, width=max(1, u // 2))
    # The sunglasses' arms over the ears, a hint of his look from above.
    d.line([(c - 7.4 * u, c - 9 * u), (c - 7.8 * u, c - 2 * u)], fill=OUTLINE, width=u)
    d.line([(c + 7.4 * u, c - 9 * u), (c + 7.8 * u, c - 2 * u)], fill=OUTLINE, width=u)
    return img.resize((SIZE, SIZE), Image.LANCZOS)


def argb(img):
    out = []
    for r, g, b, a in img.getdata():
        if a == 0:
            out.append(0)
        else:
            out.append((a << 24) | (r << 16) | (g << 8) | b)
    return out


def inc_text(frames):
    lines = ['// D70: Duke\'s top-down sprite on the level map (original art, four walk frames',
             '// side by side, facing up). Written by tools/local/draw_automap_duke.py --assets',
             '// from assets/ui/automap/; tests/local/test_ui_art.py keeps it equal to the PNGs.',
             '// Do not edit by hand.',
             f'static constexpr int k_duke_w={SIZE}, k_duke_h={SIZE}, k_duke_frames={FRAMES};',
             f'static const uint32_t k_duke_sheet[{SIZE * SIZE * FRAMES}]={{']
    px = [argb(f) for f in frames]
    for y in range(SIZE):
        row = []
        for f in px:
            row.extend(f[y * SIZE:(y + 1) * SIZE])
        for k in range(0, len(row), 16):
            lines.append('    ' + ','.join(f'0x{v:08x}u' for v in row[k:k + 16]) + ',')
    lines.append('};')
    return '\n'.join(lines) + '\n'


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--assets', action='store_true', help='write the PNGs and the .inc')
    a = ap.parse_args()
    frames = [frame(n) for n in range(FRAMES)]
    if a.assets:
        ASSETS.mkdir(parents=True, exist_ok=True)
        for n, f in enumerate(frames):
            f.save(ASSETS / f'duke-top-{n}.png')
        loaded = [Image.open(ASSETS / f'duke-top-{n}.png').convert('RGBA') for n in range(FRAMES)]
        INC.write_text(inc_text(loaded))
        print(f'wrote {FRAMES} frames and {INC.relative_to(ROOT)}')
    else:
        loaded = [Image.open(ASSETS / f'duke-top-{n}.png').convert('RGBA') for n in range(FRAMES)]
        ok = INC.read_text() == inc_text(loaded)
        print('automap_duke_art.inc matches the PNGs' if ok else 'automap_duke_art.inc differs from the PNGs')
        raise SystemExit(0 if ok else 1)


if __name__ == '__main__':
    main()
