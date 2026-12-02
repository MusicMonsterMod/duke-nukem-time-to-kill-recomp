#!/usr/bin/env python3
"""Draw the D19Z2 menu cursor candidates as original pixel art.

Every pixel is computed here: no disc art is read. The cursors are drawn on
the menu's own texel grid (the 320x240 menu area, one texel = window height /
240) in the style of the D19F prompt icons: a near-black outline, the icons'
one-pixel shadow to the bottom right, shading lit from the top left. Colors
come only from existing project ramps: the menu lettering's Gold and the
highlighted row's Blue (font picker ramps), the prompt icons' gray RAMP and
the font picker's Stats beige.

    python3 tools/local/draw_menu_cursors.py --out DIR      # every candidate: PNGs + cursors.json
    python3 tools/local/draw_menu_cursors.py --sheet FILE   # enlarged contact sheet
    python3 tools/local/draw_menu_cursors.py --assets       # the approved cursor: assets/ui/cursor/
                                                            # and src/ttk/menu_cursor_art.inc

The approved design (D19Z2, user-accepted 2026-12-02) is the font dart in the
font picker's Stats red: assets() draws it, tests/local/test_ui_art.py keeps
the tracked PNGs and cursor.json equal to it.

Each design is a grid of characters: 'O' outline, '#' shaded fill, '.' empty,
other letters flat or shaded fills named in the design. The hotspot is given
in texels from the top-left of the grid.
"""
import argparse
import json
from pathlib import Path

from PIL import Image, ImageDraw

from draw_pc_prompt_icons import OUTLINE, RAMP, grain

HERE = Path(__file__).resolve().parent
CROSSHAIR = HERE.parents[1] / 'assets/ui/crosshair.png'  # the Modernized view crosshair, used as is

# Font picker ramps (recomp/analysis/d24a-fonts/ttk-font-picker.html), dark -> light.
GOLD16 = ['312000', '412900', '623900', '7b4a00', '9c6200', 'c57b00', 'e68b00', 'ff9c00',
          'ffac18', 'ffb439', 'ffbd4a', 'ffc55a', 'ffcd6a', 'ffd583']
BLUE16 = ['001831', '002941', '004162', '00527b', '00629c', '0083c5', '009ce6', '00acff',
          '18acff', '39bdff', '4abdff', '5ac5ff', '6ac5ff', '83cdff']
BEIGE = ['28140c', '3c2014', '6c4428', '805234', '986444', 'a87450', 'bc8e66', 'ccac80',
         'dcc298', 'ecd8b0', 'f4e4c4', 'fcf0dc']
STEEL = ['%02x%02x%02x' % c for c in RAMP]  # the prompt icons' eight grays
# The font picker's Menu silver (the D19B settings descriptions), dark -> light, for the lit steel.
SILVER = ['484850', '60606a', '787882', '90909a', 'a4a4ae', 'b8b8c0', 'c8c8d0', 'd8d8de', 'e4e4ea', 'f0f0f4']


# Shading levels for palette swaps: a fill pixel at level i is drawn as (0, 0, i);
# levels() turns it into 2 + i, the outline and shadow into 1, clear into 0.
LEVELS = ['0000%02x' % i for i in range(14)]


def rgb(h):
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


# ---- shapes ----
ARROW = [  # 10x14, tip at (0,0). The tail runs down the head's axis (halfway
    # between the vertical left edge and the 45-degree right edge, one texel right
    # every two rows; set one texel right of the exact line), not parallel to
    # the right edge
    'O.........',
    'OO........',
    'O#O.......',
    'O##O......',
    'O###O.....',
    'O####O....',
    'O#####O...',
    'O######O..',
    'O#######O.',
    'O#####OOO.',
    'O##O##O...',
    'O#O.O##O..',
    'OO..O##O..',
    '.....OO...',
]
ARROW_COMPACT = [  # 8x12, the same arrow smaller; the tail on the head's axis, two rows a step
    'O.......',
    'OO......',
    'O#O.....',
    'O##O....',
    'O###O...',
    'O####O..',
    'O#####O.',
    'O####OOO',
    'O#O##O..',
    'OO.O##O.',
    '...O##O.',
    '....OO..',
]
DART = [  # 8x12: a tail-less dart, the lower spur notched like a blade
    'O.......',
    'OO......',
    'O#O.....',
    'O##O....',
    'O###O...',
    'O####O..',
    'O#####O.',
    'O######O',
    'O###OOO.',
    'O##O....',
    'O#O.....',
    'OO......',
]
GLOVE = [  # 16x16 pointer hand (the prompt icons' cell): bare fingers, a fingerless black glove
    '.....OO.........',
    '....OssO........',
    '....OssO........',
    '....OssO........',
    '....OssOOO......',
    '....OssOssOOO...',
    '....OssOssOssOO.',
    '.OO.OssOssOssOsO',
    'OggOOggggggggOgO',
    'OgggOggggggggggO',
    '.OgggggggggggggO',
    '..OggggggggggggO',
    '..OgggggggggggO.',
    '...OggggggggggO.',
    '....OggggggggO..',
    '....OOOOOOOOOO..',
]
GLOVE_PRESS = [  # pressed: the finger one texel shorter
    '................',
    '.....OO.........',
    '....OssO........',
    '....OssO........',
    '....OssOOO......',
    '....OssOssOOO...',
    '....OssOssOssOO.',
    '.OO.OssOssOssOsO',
    'OggOOggggggggOgO',
    'OgggOggggggggggO',
    '.OgggggggggggggO',
    '..OggggggggggggO',
    '..OgggggggggggO.',
    '...OggggggggggO.',
    '....OggggggggO..',
    '....OOOOOOOOOO..',
]
GLOVE_GRAB = [  # closed fist for slider and scroll drags
    '................',
    '................',
    '................',
    '.....OO.OO.OO...',
    '....OssOssOssO..',
    '...OOggOggOggOO.',
    '..OgOggggggggOgO',
    '..OggggggggggggO',
    '..OggggggggggggO',
    '...OgggggggggggO',
    '...OggggggggggO.',
    '....OgggggggggO.',
    '....OggggggggO..',
    '....OOOOOOOOOO..',
    '................',
    '................',
]


# ---- the TTK Big Italic dart ----
# Drawn in the font's own palette indices (font picker DATA.fonts.big): 1 the
# outline, 2..13 the shaded fill (bright top surfaces, darker sides and bottom),
# plus the picker's 1-pixel drop shadow down-right (SHADOW_IDX, navy 12,12,24).
# The silhouette is the notched dart leaning like the italic letters: its left
# edge slants down-left about one texel every four rows.
SHADOW_IDX = 16
FONT_SHADOW = (12, 12, 24)
STATS_RED = ['000000', '280400', '180400', '3c0800', '601404', '78180a', '8c200c', '9c240c', 'ac280c',
             'b82c10', 'c83010', 'd83414', 'e8442a', 'f45c40', '000000', '000000']  # the picker's Stats red (project)
GOLD_FONT = ['000000', '312000', '412900', '623900', '7b4a00', '9c6200', 'c57b00', 'e68b00', 'ff9c00',
             'ffac18', 'ffb439', 'ffbd4a', 'ffc55a', 'ffcd6a', 'ffd583', '000000']  # the picker's Gold (225)
# Fill spans per row (x0, x1): the left edge steps left every three to four
# rows (the lean), the right edge runs at 45 degrees to the wing (row 7), the
# notch returns to the spur, which runs down-left to a point.
ITALIC_SPANS = [(3, 3), (3, 4), (3, 5), (2, 6), (2, 7), (2, 8), (2, 9), (1, 10), (1, 4), (1, 3), (0, 2), (0, 1)]
# The font dart: the same style on the palette dart's upright silhouette (a
# vertical left edge, the right edge at 45 degrees to the wing, a deep notch,
# a short spur: the notched dart's 2:1 head-to-spur proportion), at about the
# italic dart's size.
UPRIGHT_SPANS = [(0, 0), (0, 1), (0, 2), (0, 3), (0, 4), (0, 5), (0, 6), (0, 7), (0, 2), (0, 1), (0, 0)]



def italic_dart(shift=0, spans=ITALIC_SPANS, corner=False):
    """Index grid (rows of ints) of a Big Italic style dart; shift brightens (+) or darkens (-) the fill."""
    fill = {(x, y) for y, (a, b) in enumerate(spans) for x in range(a, b + 1)}
    ys = [p[1] for p in fill]
    y0, y1 = min(ys), max(ys)
    idx = {}
    for (x, y) in fill:
        t = (y - y0) / max(1, y1 - y0)
        lv = 10.5 - 6.5 * t
        up, left = (x, y - 1) not in fill, (x - 1, y) not in fill
        # Top surfaces take the letters' highlight; the left edge's step corners
        # (open above and to the left) only a trace of it, so the leaning edge
        # stays one even tone instead of a bright pixel at every step.
        lv += (1.0 if left and y > 0 else 3.5) * up - 2 * left  # the tip keeps its highlight
        lv -= 3 * ((x + 1, y) not in fill) + 2 * ((x, y + 1) not in fill)
        g = grain(x, y, 7)  # the letters' pixel-to-pixel texture
        lv += (g < 48) * 1.0 - (g > 207) * 1.0
        idx[(x, y)] = max(2, min(13, round(lv + shift)))
    # Harmonize the leaning left side: the three leftmost fill pixels of each row
    # below the tip are pulled halfway toward the median of their band neighbors
    # (the same position from the edge, one row up and down), so no single pixel
    # stands out bright while the texture keeps half its variation.
    band = {}
    for y, (a, b) in enumerate(spans):
        for k in range(min(3, b - a + 1)):
            band[(k, y)] = (a + k, y)
    smooth = {}
    for (k, y), p in band.items():
        if y < 3:
            continue
        nb = sorted(idx[band[(k, yy)]] for yy in (y - 1, y, y + 1) if (k, yy) in band)
        smooth[p] = round((idx[p] + nb[len(nb) // 2]) / 2)
    idx.update(smooth)
    # Left-edge fill stays clear of the outline: at level 3 or less it reads as a
    # hole in the outline beside a brighter neighbor. Floored at 4 in normal (the
    # darker press state keeps its lower floor); the spur's last row may stay dark.
    last = len(spans) - 1
    for y, (a, b) in enumerate(spans):
        if y < last:
            p = (a, y)
            idx[p] = max(idx[p], 4 + min(shift, 0))
    ring = {(x + dx, y + dy) for (x, y) in fill for dx in (-1, 0, 1) for dy in (-1, 0, 1)} - fill
    tip = min(x for x, y in fill if y == 0)
    # A one-texel point above the tip; corner=True keeps one texel either side
    # of it too (a three-texel cap) and two more above the cap's left end, so
    # the vertical left edge rises to an even two-texel point.
    ring = {(x, y) for (x, y) in ring if y >= 0 or x == tip or (corner and abs(x - tip) == 1)}
    if corner:
        ring |= {(tip - 1, -2), (tip, -2)}
    for p in ring:
        idx[p] = 1
    for (x, y) in list(idx):
        q = (x + 1, y + 1)
        if q not in idx:
            idx[q] = SHADOW_IDX
    xs = [p[0] for p in idx]
    ys = [p[1] for p in idx]
    ox, oy = min(xs), min(ys)
    w, h = max(xs) - ox + 1, max(ys) - oy + 1
    return [[idx.get((x + ox, y + oy), 0) for x in range(w)] for y in range(h)]


def font_image(rows, pal=GOLD_FONT):
    im = Image.new('RGBA', (len(rows[0]), len(rows)), (0, 0, 0, 0))
    for y, row in enumerate(rows):
        for x, v in enumerate(row):
            if v:
                im.putpixel((x, y), (FONT_SHADOW if v == SHADOW_IDX else rgb(pal[v])) + (255,))
    return im


def grid(rows):
    cells = {}
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch != '.':
                cells[(x, y)] = ch
    return cells


def shade(cells, key, ramp, lo, hi, salt=0, grainy=False, rim=True, floor=None):
    """Shade cells == key from ramp indices hi (top-left) to lo (bottom-right).

    floor: the darkest index for a corner pixel open both below and to the
    right (the arrow tail's end). It takes both rim darkenings, and the floor
    keeps it on the shadow step of its neighbors instead of a lone dark pixel."""
    mask = {p for p, c in cells.items() if c == key}
    if not mask:
        return {}
    xs = [p[0] for p in mask]
    ys = [p[1] for p in mask]
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    out = {}
    for (x, y) in mask:
        t = (x - x0) / max(1, x1 - x0) * 0.35 + (y - y0) / max(1, y1 - y0) * 0.65
        lv = hi - (hi - lo) * t
        if rim:
            lv += 1.6 * ((x, y - 1) not in mask) + 1.0 * ((x - 1, y) not in mask)
            lv -= 1.4 * ((x, y + 1) not in mask) + 1.0 * ((x + 1, y) not in mask)
        if grainy:
            g = grain(x, y, salt)
            lv += (g < 26) * 0.8 - (g > 229) * 0.8
        if floor is not None and (x, y + 1) not in mask and (x + 1, y) not in mask:
            lv = max(lv, floor)  # a corner open below and to the right
        out[(x, y)] = rgb(ramp[max(0, min(len(ramp) - 1, round(lv)))])
    return out


def render(rows, fills, shadow=True):
    """fills: key -> callable(cells) returning {pos: rgb}. 'O' is the outline."""
    cells = grid(rows)
    w = max(len(r) for r in rows) + (1 if shadow else 0)
    h = len(rows) + (1 if shadow else 0)
    px = {}
    for key, fn in fills.items():
        px.update(fn(cells, key))
    for p, c in cells.items():
        if c == 'O':
            px[p] = OUTLINE
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    if shadow:  # the prompt icons' one-pixel shadow to the bottom right
        for (x, y) in cells:
            q = (x + 1, y + 1)
            if q not in cells:
                im.putpixel(q, OUTLINE + (255,))
    for (x, y), c in px.items():
        im.putpixel((x, y), c + (255,))
    return im


def levels(im):
    """Level grid of an image rendered with LEVELS: 0 clear, 1 outline/shadow, 2.. fill (dark -> light)."""
    out = []
    for y in range(im.height):
        row = []
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            row.append(0 if a == 0 else 1 if (r, g, b) == OUTLINE else 2 + b)
        out.append(row)
    return out


def ramp_fill(ramp, lo, hi, grainy=False, salt=0, floor=None):
    return lambda cells, key: shade(cells, key, ramp, lo, hi, salt, grainy, floor=floor)


def flat(color):
    return lambda cells, key: {p: rgb(color) for p, c in cells.items() if c == key}


# ---- designs: name -> states -> (rows, fills) ----
def designs():
    # Arrow-family fills: shading floor one step above the low end (see shade()).
    gold = lambda lo, hi: {'#': ramp_fill(GOLD16, lo, hi, floor=lo + 1)}
    blue = lambda lo, hi: {'#': ramp_fill(BLUE16, lo, hi, floor=lo + 1)}
    lv = lambda lo, hi: {'#': ramp_fill(LEVELS, lo, hi, floor=lo + 1)}
    steel = lambda lo, hi, s=0: {'#': ramp_fill(STEEL, lo, hi, True, s, floor=lo + 1)}
    silver = lambda lo, hi: {'#': ramp_fill(SILVER, lo, hi, True, 2, floor=lo + 1)}
    glove = lambda hi: {'g': ramp_fill(STEEL, -3, 2, True, 3), 's': ramp_fill(BEIGE, 4, hi)}
    d = {
        'gold-arrow': {
            'title': 'Gold arrow', 'hotspot': [0, 0], 'size': 14,
            'note': 'The classic arrow in the menu lettering\'s gold ramp. Hover lights it; press darkens it.',
            'states': {'normal': (ARROW, gold(4, 12)), 'hover': (ARROW, gold(10, 14)),
                       'press': (ARROW, gold(2, 9)), 'hover-blue': (ARROW, blue(4, 12))}},
        'palette-arrow': {
            'title': 'Palette arrow', 'hotspot': [0, 0], 'size': 14, 'levels': True,
            'note': 'The gold arrow drawn in shading levels: any TTK font picker palette swaps in, by brightness, body, outline and shadow alike.',
            'states': {'normal': (ARROW, lv(4, 12)), 'hover': (ARROW, lv(10, 14)), 'press': (ARROW, lv(2, 9))}},
        'italic-dart': {
            'title': 'Italic dart', 'hotspot': None, 'size': 0, 'font': True,
            'note': 'The notched dart redrawn in TTK Big Italic\'s style: the letters\' lean, their outline and shading in the font\'s own palette indices, and the picker\'s navy drop shadow.',
            'states': {'normal': 0, 'hover': 2, 'press': -2}},
        'font-dart': {
            'title': 'Font dart', 'hotspot': None, 'size': 0, 'font': True, 'spans': UPRIGHT_SPANS, 'corner': True,
            'note': 'The palette dart\'s upright shape (a vertical left edge) in the italic dart\'s TTK Big Italic style: the font\'s outline, shading, texture and navy shadow.',
            'states': {'normal': 0, 'hover': 2, 'press': -2}},
        'palette-dart': {
            'title': 'Palette dart', 'hotspot': [0, 0], 'size': 12, 'levels': True,
            'note': 'The notched dart drawn in shading levels, swapped through any font picker palette like the palette arrow.',
            'states': {'normal': (DART, lv(4, 12)), 'hover': (DART, lv(10, 14)), 'press': (DART, lv(2, 9))}},
        'gold-arrow-compact': {
            'title': 'Gold arrow, compact', 'hotspot': [0, 0], 'size': 12,
            'note': 'The same arrow at the small font\'s height, for a lighter pointer.',
            'states': {'normal': (ARROW_COMPACT, gold(4, 12)), 'hover': (ARROW_COMPACT, gold(10, 14)),
                       'press': (ARROW_COMPACT, gold(2, 9)), 'hover-blue': (ARROW_COMPACT, blue(4, 12))}},
        'steel-arrow': {
            'title': 'Steel arrow', 'hotspot': [0, 0], 'size': 14,
            'note': 'The arrow in the prompt buttons\' gray metal with their grain. Hover lights it in the menu silver.',
            'states': {'normal': (ARROW, steel(0, 7)), 'hover': (ARROW, silver(2, 9)),
                       'press': (ARROW, steel(-2, 5, 1)), 'hover-blue': (ARROW, blue(4, 12))}},
        'notched-dart': {
            'title': 'Notched dart', 'hotspot': [0, 0], 'size': 12,
            'note': 'A tail-less dart with a notched lower spur, sharper and lighter than the arrow.',
            'states': {'normal': (DART, gold(4, 12)), 'hover': (DART, gold(10, 14)),
                       'press': (DART, gold(2, 9)), 'hover-blue': (DART, blue(4, 12))}},
        'glove': {
            'title': 'Pointing glove', 'hotspot': [5, 0], 'size': 16,
            'note': 'A black glove with a bare index finger. It points on a target and closes into a fist to drag.',
            'states': {'normal': (GLOVE, glove(9)), 'hover': (GLOVE, glove(12)),
                       'press': (GLOVE_PRESS, glove(8)), 'drag': (GLOVE_GRAB, glove(9))}},
        'crosshair-study': {
            'title': 'Crosshair (EDuke32 study)', 'hotspot': [4, 4], 'size': 9, 'literal': True,
            'note': 'Our in-game view crosshair, the same pixels at its in-game scale, used as the pointer as EDuke32 does. Kept as a study only.',
            'states': {'normal': None}},
    }
    return d


ASSETS = Path(__file__).resolve().parents[2] / 'assets/ui/cursor'
# D19Z3: the game draws the approved cursor from this include (ARGB, 0 clear).
INCLUDE = Path(__file__).resolve().parents[2] / 'src/ttk/menu_cursor_art.inc'


def assets():
    """The approved cursor: {file name: image} plus the cursor.json spec."""
    shifts = {'normal': 0, 'hover': 2, 'press': -2}
    grids = {st: italic_dart(sh, UPRIGHT_SPANS, True) for st, sh in shifts.items()}
    images = {f'font-dart-{st}.png': font_image(g, STATS_RED) for st, g in grids.items()}
    top = grids['normal'][0]
    w, h = len(grids['normal'][0]), len(grids['normal'])
    spec = {
        'design': 'font dart', 'job': 'D19Z2', 'approved': '2026-12-02',
        'palette': {'name': 'Stats red (font picker project palette)', 'steps': STATS_RED},
        'shadow_rgb': list(FONT_SHADOW),
        'size_texels': [w, h], 'hotspot_texels': [min(x for x, v in enumerate(top) if v), 0],
        'texel': 'menu texel: picture height / 240 (the 320x240 menu area)',
        'scaling': 'game-drawn: exact menu texels, nearest sampling; OS cursor: whole pixels, '
                   'round(drawable height / 240) with halves down, minimum 1',
        'alpha': '1-bit (opaque or clear)',
        'states': {st: f'font-dart-{st}.png' for st in shifts},
        'state_use': {'normal': 'default', 'hover': 'over any D19Z hotspot', 'press': 'left button held'},
        'index_grids': {'legend': '0 clear, 1 outline, 2-13 fill palette index, 16 the drop shadow', **grids},
    }
    return images, spec


def write_assets():
    images, spec = assets()
    ASSETS.mkdir(parents=True, exist_ok=True)
    for fn, im in images.items():
        im.save(ASSETS / fn)
    (ASSETS / 'cursor.json').write_text(json.dumps(spec, indent=1) + '\n')
    INCLUDE.write_text(include(images, spec))


def include(images, spec):
    """src/ttk/menu_cursor_art.inc: the three state PNGs as ARGB tables."""
    w, h = spec['size_texels']
    hx, hy = spec['hotspot_texels']
    out = ['// D19Z3: the approved menu cursor (D19Z2, note 597), the font dart in Stats red.',
           '// Written by tools/local/draw_menu_cursors.py --assets from assets/ui/cursor/;',
           '// tests/local/test_ui_art.py keeps it equal to the PNGs. Do not edit by hand.',
           f'static constexpr int k_cursor_w={w}, k_cursor_h={h}, k_cursor_hot_x={hx}, k_cursor_hot_y={hy};']
    for st in ('normal', 'hover', 'press'):
        im = images[f'font-dart-{st}.png']
        px = [((a << 24) | (r << 16) | (g << 8) | b) if a else 0 for r, g, b, a in im.getdata()]
        out.append(f'static const uint32_t k_cursor_{st}[{w * h}]={{')
        for y in range(h):
            out.append('    ' + ','.join(f'0x{v:08x}u' for v in px[y * w:(y + 1) * w]) + ',')
        out.append('};')
    return '\n'.join(out) + '\n'


def build(out):
    out.mkdir(parents=True, exist_ok=True)
    spec = {}
    for name, d in designs().items():
        states = {}
        if d.get('font'):  # index grids, applied through a palette by index like the font
            grids = {st: italic_dart(sh, d.get('spans', ITALIC_SPANS), d.get('corner', False)) for st, sh in d['states'].items()}
            top = grids['normal'][0]
            states = {}
            for st, g in grids.items():
                im = font_image(g)
                fn = f'{name}-{st}.png'
                im.save(out / fn)
                states[st] = {'file': fn, 'w': im.width, 'h': im.height}
            hot = [min(x for x, v in enumerate(top) if v), 0]
            spec[name] = {'title': d['title'], 'hotspot': hot, 'size': len(grids['normal']), 'note': d['note'],
                          'states': states, 'font_levels': grids}
            continue
        for st, art in d['states'].items():
            im = Image.open(CROSSHAIR).convert('RGBA') if art is None else render(*art)
            fn = f'{name}-{st}.png'
            im.save(out / fn)
            states[st] = {'file': fn, 'w': im.width, 'h': im.height}
        spec[name] = {k: d[k] for k in ('title', 'hotspot', 'size', 'note') if k in d} | {'states': states}
        if d.get('levels'):  # palette-swap source: level grids instead of colors (the PNGs are for reference)
            spec[name]['levels'] = {st: levels(render(*art)) for st, art in d['states'].items()}
        if d.get('literal'):
            spec[name]['literal'] = True
    (out / 'cursors.json').write_text(json.dumps(spec, indent=1) + '\n')
    return spec


def sheet(path, zoom=10):
    ds = designs()
    cols = max(len(d['states']) for d in ds.values())
    cw, ch = 16 * zoom + 20, 16 * zoom + 20
    bgs = [(20, 20, 24), (150, 150, 150), (230, 220, 200)]
    W, H = cols * cw * len(bgs) + 20, len(ds) * ch + 20
    im = Image.new('RGB', (W, H), (60, 60, 60))
    dr = ImageDraw.Draw(im)
    for r, (name, d) in enumerate(ds.items()):
        if d.get('font'):
            continue
        for c, (st, art) in enumerate(d['states'].items()):
            cur = Image.open(CROSSHAIR).convert('RGBA') if art is None else render(*art)
            big = cur.resize((cur.width * zoom, cur.height * zoom), Image.NEAREST)
            for b, bg in enumerate(bgs):
                x = 10 + (b * cols + c) * cw
                y = 10 + r * ch
                dr.rectangle([x, y, x + cw - 6, y + ch - 6], fill=bg)
                im.paste(big, (x + 8, y + 8), big)
                hx, hy = d['hotspot']
                dr.rectangle([x + 8 + hx * zoom, y + 8 + hy * zoom, x + 8 + hx * zoom + 2, y + 8 + hy * zoom + 2], fill=(255, 0, 255))
    im.save(path)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', type=Path)
    ap.add_argument('--sheet', type=Path)
    ap.add_argument('--assets', action='store_true')
    a = ap.parse_args()
    if a.assets:
        write_assets()
    if a.out:
        build(a.out)
    if a.sheet:
        sheet(a.sheet)


if __name__ == '__main__':
    main()
