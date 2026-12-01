#!/usr/bin/env python3
"""Draw the D19F PC prompt icons (keyboard keys and mouse) as original pixel art.

Every pixel is computed here: no disc art is read. The icons follow the style
of Time to Kill's PS1 prompt buttons (16x16 cell, a near-black outline with a
one-pixel shadow to the bottom right, a grey ramp lit from the top left, a
faint metal grain, and a flat one-pixel legend in a single bright colour).
Legend letters for named keys use the tracked CC0 3x5 Microfont.

    python3 tools/local/draw_pc_prompt_icons.py --out DIR [--legend action|white]
    python3 tools/local/draw_pc_prompt_icons.py --assets   # assets/ui/prompts/ (set A)
    python3 tools/local/draw_pc_prompt_icons.py --inc      # src/ttk/prompt_icons.inc from them

The game uses six of them (D19F): the prompt records 4 Triangle, 5 Circle,
6 Cross, 7 Square, 11 CHANGE and 12 SELECT of the HUD sprite table
0x800c43b4 are drawn as Escape, C, Enter, V, Left/Right and Up/Down. They
share one 16-colour palette, like the disc's prompt buttons.
"""
import argparse
import json
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
MICROFONT = ROOT / 'assets/ui/fonts/microfont/3x5-Microfont_1D.png'

OUTLINE = (0x08, 0x08, 0x08)
RAMP = [(v, v, v) for v in (0x41, 0x52, 0x62, 0x73, 0x7b, 0x8b, 0x94, 0x9c)]  # dark -> light
FLAT = [(0x41,) * 3, (0x62,) * 3, (0x73,) * 3]  # the SELECT sprite's three greys
INK = {'cross': (0x00, 0xff, 0xff), 'triangle': (0x00, 0xff, 0x00), 'circle': (0xff, 0x00, 0x00),
       'square': (0xee, 0x9c, 0x9c), 'white': (0xef, 0xef, 0xef)}


def grain(x, y, salt=0):
    h = (x * 374761393 + y * 668265263 + salt * 2246822519) & 0xffffffff
    h = ((h ^ (h >> 13)) * 1274126177) & 0xffffffff
    return (h >> 16) & 255


def rounded(x0, y0, x1, y1, r):
    """Pixel set of a rounded rectangle, inclusive bounds, corner cut of radius r (0-3)."""
    cut = {0: [], 1: [1], 2: [2, 1], 3: [3, 1, 1], 4: [4, 2, 1, 1]}[r]
    px = set()
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            dy = min(y - y0, y1 - y)
            inset = cut[dy] if dy < len(cut) else 0
            if x - x0 >= inset and x1 - x >= inset:
                px.add((x, y))
    return px


class Icon:
    def __init__(self, w=16, h=16):
        self.w, self.h = w, h
        self.px = {}

    def outline(self, mask):
        """Near-black outline around mask plus the one-pixel shadow to the bottom right."""
        ring = set()
        for (x, y) in mask:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    ring.add((x + dx, y + dy))
            ring.add((x + 1, y + 2))
            ring.add((x + 2, y + 1))
        for p in ring - set(mask):
            if 0 <= p[0] < self.w and 0 <= p[1] < self.h and p not in self.px:
                self.px[p] = OUTLINE

    def dome(self, mask, lo=0.0, hi=7.0, salt=0, rim=True):
        """Shade mask lit from the top left: bright top-left, dark bottom-right, faint grain."""
        xs = [p[0] for p in mask]
        ys = [p[1] for p in mask]
        x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
        for (x, y) in mask:
            t = ((x - x0) / max(1, x1 - x0) * 0.45 + (y - y0) / max(1, y1 - y0) * 0.55)
            # flatten the middle like the PS1 buttons' face, steeper at the rims
            s = 0.5 + (t - 0.5) * 1.0
            lv = hi - (hi - lo) * s
            if rim:
                up = (x, y - 1) not in mask
                left = (x - 1, y) not in mask
                down = (x, y + 1) not in mask
                right = (x + 1, y) not in mask
                lv += 0.9 * up + 0.6 * left - 0.9 * down - 0.7 * right
            g = grain(x, y, salt)
            lv += (g < 26) * 0.8 - (g > 229) * 0.8
            self.px[(x, y)] = RAMP[max(0, min(7, round(lv)))]

    def ink(self, points, colour):
        for p in points:
            self.px[p] = colour

    def image(self):
        im = Image.new('RGBA', (self.w, self.h), (0, 0, 0, 0))
        for (x, y), c in self.px.items():
            if 0 <= x < self.w and 0 <= y < self.h:
                im.putpixel((x, y), c + (255,))
        return im


def bitmap(rows, ox, oy):
    return {(ox + x, oy + y) for y, row in enumerate(rows) for x, ch in enumerate(row) if ch == '#'}


def micro_glyphs():
    im = Image.open(MICROFONT).convert('RGBA')
    font = {}
    for code in range(0x21, 0x7f):
        font[chr(code)] = [[im.getpixel((3 * code + x, y))[3] >= 128 for x in range(3)] for y in range(5)]
    return font


def micro_text(font, text, ox, oy):
    pts, x = set(), ox
    for ch in text:
        if ch == ' ':
            x += 2
            continue
        g = font[ch.upper()]
        pts |= {(x + gx, oy + gy) for gy in range(5) for gx in range(3) if g[gy][gx]}
        x += 4
    return pts


def micro_width(text):
    return sum(2 if c == ' ' else 4 for c in text) - 1


# Big legends, drawn for the 12x9 key face (one-pixel lines like the PS1 symbols).
BIG = {
    'enter': ['.......#',
              '.......#',
              '..#....#',
              '.##....#',
              '########',
              '.##.....',
              '..#.....'],
    'backspace': ['...#......',
                  '..##......',
                  '.##########',
                  '..##......',
                  '...#......'],
    'space': ['#........#',
              '#........#',
              '##########'],
    'up': ['...#...',
           '..###..',
           '.#####.',
           '#######'],
    'V': ['#...#', '#...#', '#...#', '#...#', '.#.#.', '.#.#.', '..#..'],
    'C': ['.###.', '#...#', '#....', '#....', '#....', '#...#', '.###.'],
    'X': ['#...#', '#...#', '.#.#.', '..#..', '.#.#.', '#...#', '#...#'],
    'Z': ['#####', '....#', '...#.', '..#..', '.#...', '#....', '#####'],
}


def rot(rows, turns):
    for _ in range(turns % 4):
        rows = [''.join(r[i] for r in reversed(rows)) for i in range(len(rows[0]))]
    return rows


def keycap(width=16, salt=0):
    """A PC keycap: outlined skirt with a lit top face; returns the icon and the face box."""
    ic = Icon(width, 16)
    outer = rounded(1, 1, width - 3, 13, 2)
    face = rounded(2, 2, width - 4, 10, 1)
    skirt = outer - face
    # skirt: a bevel lit from the top left, the front edge (bottom) in shade
    for (x, y) in skirt:
        if y >= 11:
            lv = 2.2 - (y - 11) * 0.9 + (x < 4) * 0.9 - (x > width - 6) * 0.9 - (x - 2) / max(1, width - 6) * 0.6
        elif x <= 2:
            lv = 6.4 - (y - 2) * 0.25
        elif x >= width - 4:
            lv = 2.6 - (y - 2) * 0.12
        else:
            lv = 7.0
        g = grain(x, y, salt + 7)
        lv += (g < 14) * 0.7 - (g > 241) * 0.7
        ic.px[(x, y)] = RAMP[max(0, min(7, round(lv)))]
    ic.dome(face, lo=2.6, hi=6.6, salt=salt, rim=False)
    ic.outline(outer)
    return ic, (2, 2, width - 4, 10)


def centred(face, rows):
    x0, y0, x1, y1 = face
    w, h = max(len(r) for r in rows), len(rows)
    return bitmap(rows, x0 + (x1 - x0 + 1 - w) // 2, y0 + (y1 - y0 + 1 - h) // 2)


def key_big(name, colour, salt):
    ic, face = keycap(16, salt)
    ic.ink(centred(face, BIG[name]), colour)
    return ic


def key_text(font, text, colour, salt, width=None):
    width = width or max(16, micro_width(text) + 7)
    ic, face = keycap(width, salt)
    x0, y0, x1, y1 = face
    tw = micro_width(text)
    ic.ink(micro_text(font, text, x0 + (x1 - x0 + 1 - tw) // 2, y0 + 2), colour)
    return ic


def arrow_pair(vertical=True):
    """SELECT / CHANGE: two small keys in the flat three-grey style of the PS1 Up/Down sprite."""
    ic = Icon()
    dark, mid, light = FLAT
    up = ['...#...', '..###..', '.#####.']
    for top, arrow in ((1, up), (8, list(reversed(up)))):
        key = rounded(3, top, 13, top + 6, 2)
        for (x, y) in key:
            edge_r = (x + 1, y) not in key
            edge_b = (x, y + 1) not in key
            edge_tl = (x - 1, y) not in key or (x, y - 1) not in key
            ic.px[(x, y)] = dark if (edge_r or edge_b) else mid if edge_tl else light
        ic.ink(bitmap(arrow, 5, top + 2), dark)
    if not vertical:
        rotated = Icon()
        for (x, y), c in ic.px.items():
            rotated.px[(15 - y, x)] = c  # quarter turn, as the game turns Up/Down for CHANGE
        ic = rotated
    return ic


def mouse(button, colour, salt):
    ic = Icon()
    body = rounded(3, 1, 12, 14, 4)
    ic.dome(body, lo=0.3, hi=7.0, salt=salt)
    crease = {(x, 6) for x in range(4, 12)} | {(7, y) for y in range(1, 6)}
    for p in crease:
        if p in body:
            ic.px[p] = RAMP[1]
    if button == 'left':
        ic.ink({p for p in body if p[0] <= 6 and p[1] <= 5}, colour)
    elif button == 'right':
        ic.ink({p for p in body if p[0] >= 8 and p[1] <= 5}, colour)
    elif button == 'wheel':
        ic.ink({(7, 2), (7, 3), (7, 4), (8, 2), (8, 3), (8, 4)}, colour)
    ic.outline(body)
    return ic


def build(legend):
    font = micro_glyphs()
    ink = (lambda role: INK[role]) if legend == 'action' else (lambda role: INK['white'])
    icons = {
        'enter': key_big('enter', ink('cross'), 1),
        'escape': key_text(font, 'ESC', ink('triangle'), 2),
        'backspace': key_big('backspace', ink('triangle'), 3),
        'space': key_big('space', ink('white'), 4),
        'delete': key_text(font, 'DEL', ink('white'), 5),
        'updown': arrow_pair(True),
        'leftright': arrow_pair(False),
        'key-up': key_big('up', ink('white'), 6),
        'key-x': key_big('X', ink('cross'), 7),
        'key-c': key_big('C', ink('circle'), 8),
        'key-z': key_big('Z', ink('triangle'), 9),
        'key-v': key_big('V', ink('square'), 10),
        'mouse-left': mouse('left', ink('cross'), 11),
        'mouse-right': mouse('right', ink('triangle'), 12),
        'mouse-wheel': mouse('wheel', ink('white'), 13),
    }
    for turns, name in ((1, 'key-right'), (2, 'key-down'), (3, 'key-left')):
        icons[name] = key_big('up', ink('white'), 6)
        ic, face = keycap(16, 6)
        ic.ink(centred(face, rot(BIG['up'], turns)), ink('white'))
        icons[name] = ic
    for text in ('TAB', 'F7', 'F11', 'SHIFT', 'CTRL', 'PGUP'):
        icons['key-' + text.lower()] = key_text(font, text, ink('white'), 20 + len(text))
    return {k: v.image() for k, v in icons.items()}


# ---- D19F1: the Xbox set ----
# Round buttons in the disc buttons' own shape and bevel, the letters as
# one-pixel lines in the Xbox colours; a plus-shaped D-pad in the SELECT
# sprite's flat greys with the two used arms marked.
XBOX_INK = {'A': (0x20, 0xd8, 0x20), 'B': (0xff, 0x20, 0x20), 'X': (0x20, 0x80, 0xff), 'Y': (0xff, 0xd0, 0x00)}
LETTERS = {
    'A': ['..#..', '.#.#.', '#...#', '#...#', '#####', '#...#', '#...#'],
    'B': ['####.', '#...#', '#...#', '####.', '#...#', '#...#', '####.'],
    'X': BIG['X'],
    'Y': ['#...#', '#...#', '.#.#.', '..#..', '..#..', '..#..', '..#..'],
}


def round_button(letter, salt):
    ic = Icon()
    body = {(x, y) for y in range(1, 14) for x in range(2, 15) if (x - 8) ** 2 + (y - 7) ** 2 <= 41}
    ic.dome(body, lo=0.0, hi=7.0, salt=salt)
    ic.outline(body)
    ic.ink(bitmap(LETTERS[letter], 6, 4), XBOX_INK[letter])
    return ic


def dpad(vertical=True):
    ic = Icon()
    dark, mid, light = FLAT
    arm = {(x, y) for y in range(1, 15) for x in range(6, 11)} | {(x, y) for y in range(5, 10) for x in range(2, 15)}
    used = (lambda x, y: y < 5 or y > 9) if vertical else (lambda x, y: x < 6 or x > 10)
    centre = lambda x, y: 6 <= x <= 10 and 5 <= y <= 9
    for (x, y) in arm:
        edge = (x + 1, y) not in arm or (x, y + 1) not in arm
        if used(x, y):
            ic.px[(x, y)] = mid if edge else light
        else:
            ic.px[(x, y)] = mid if centre(x, y) else dark
    marks = [(8, 2), (7, 3), (8, 3), (9, 3), (8, 12), (7, 11), (8, 11), (9, 11)]
    if not vertical:
        # centred on the horizontal arm (rows 5-9) and mirrored: arms x 2-5 and 11-14
        marks = [(3, 7), (4, 6), (4, 7), (4, 8), (13, 7), (12, 6), (12, 7), (12, 8)]
    ic.ink(set(marks), dark)
    return ic


def build_xbox():
    icons = {'xbox-y': round_button('Y', 41), 'xbox-b': round_button('B', 42), 'xbox-a': round_button('A', 43),
             'xbox-x': round_button('X', 44), 'xbox-dpad-lr': dpad(False), 'xbox-dpad-ud': dpad(True)}
    return {k: v.image() for k, v in icons.items()}


# ---- D19F2: menu sliders and scroll bar ----
# One 16-colour palette: transparent, outline, the eight greys, the fill
# (the menu lettering's gold; the highlighted row swaps in its blue) and a
# dark groove. Cells in the HUD sheet's empty block rows 96-107, x 993-1011.
GOLD = [(0xf8, 0xb0, 0x38), (0xf8, 0x98, 0x00), (0xc0, 0x78, 0x00)]
BLUE = [(0x18, 0xa8, 0xf8), (0x00, 0x98, 0xe0), (0x00, 0x80, 0xc0)]
GROOVE = [(0x1c, 0x1c, 0x1c), (0x26, 0x26, 0x26), (0x34, 0x34, 0x34)]
MENU_PALETTE = [None, OUTLINE] + RAMP + GOLD + GROOVE
MENU_BLUE = [None, OUTLINE] + RAMP + BLUE + GROOVE
MENU_CELL_Y, MENU_CLUTS = 96, ((1008, 214), (1008, 215))
HEADING_CLUT = (1008, 216)
DESC_CLUT = (1008, 217)
# The section headings' ramp: the font picker's "Stats beige" (project
# palette, the D20I LEVEL STATS values), its steps in brightness order (the
# brightest also at 14), applied by brightness to the lettering's own palette
# at run time (D19B; silver, then Title red, before).
HEADING_RAMP = [(0, 0, 0), (24, 12, 4), (40, 20, 12), (60, 32, 20), (108, 68, 40), (128, 82, 52), (152, 100, 68), (168, 116, 80),
                (188, 142, 102), (204, 172, 128), (220, 194, 152), (236, 216, 176), (244, 228, 196), (252, 240, 220), (252, 240, 220), (0, 0, 0)]
# The settings descriptions' ramp (D19B): the D19F2 heading silver, neutral,
# apart from the rows' gold, the highlight's blue and the headings' beige; in the
# font picker as "Menu silver".
SILVER = ['000000', '101012', '1c1c20', '2c2c30', '484850', '60606a', '787882', '90909a', 'a4a4ae',
          'b8b8c0', 'c8c8d0', 'd8d8de', 'e4e4ea', 'f0f0f4', 'fcfcff', '000000']
O, F1, F2, F3, G1, G2, G3 = 1, 10, 11, 12, 13, 14, 15
MENU_ART = [  # name, VRAM x, row offset, words
    ('track-full', 993, 0, 4), ('track-empty', 993, 6, 4), ('knob', 997, 0, 3),
    ('cap-left-full', 1000, 0, 1), ('cap-left-empty', 1000, 6, 1),
    ('cap-right-full', 1001, 0, 1), ('cap-right-empty', 1001, 6, 1),
    ('groove', 1002, 0, 2), ('thumb-top', 1002, 8, 2),
    ('thumb-mid', 1004, 0, 2), ('thumb-bottom', 1004, 2, 2),
    ('arrow-up', 1006, 0, 3), ('arrow-down', 1009, 0, 3)]


def grid(rows):
    return [[{'.': 0, 'O': O, 'a': F1, 'b': F2, 'c': F3, 'x': G1, 'y': G2, 'z': G3}.get(ch, None) if ch in '.Oabcxyz'
             else 2 + int(ch) for ch in row] for row in rows]


def menu_cells():
    """Texel grids (indices into MENU_PALETTE) of the slider and scroll-bar pieces."""
    cells = {
        # a 16-texel run of the track: outline, three fill rows, outline, shadow
        'track-full': grid(['O' * 16, 'a' * 16, 'b' * 16, 'c' * 16, 'O' * 16, 'O' * 16]),
        'track-empty': grid(['O' * 16, 'x' * 16, 'y' * 16, 'z' * 16, 'O' * 16, 'O' * 16]),
        'cap-left-full': grid(['.O', 'Oa', 'Ob', 'Oc', 'OO', '.O']),
        'cap-left-empty': grid(['.O', 'Ox', 'Oy', 'Oz', 'OO', '.O']),
        'cap-right-full': grid(['O..', 'cO.', 'cOO', 'cOO', 'OOO', 'OO.']),
        'cap-right-empty': grid(['O..', 'zO.', 'zOO', 'zOO', 'OOO', 'OO.']),
        # the vertical groove, 8 rows a run: outline, dark to light, outline, shadow
        'groove': grid(['Oxyyyz' + 'OO'] * 8),
        'thumb-top': grid(['.OOOOO..', 'O76665OO', 'O65554OO']),
        'thumb-mid': grid(['O65543OO'] * 2),
        'thumb-bottom': grid(['O54432OO', 'O32210OO', '.OOOOOOO', '..OOOOO.']),
    }
    # The knob: the title's radiation disc redrawn small (original pixels):
    # a lit metal rim, three light blades with dark gaps, the hub in the fill
    # colour (gold, blue on the highlighted row).
    import math
    knob = [[0] * 12 for _ in range(12)]
    cx, cy, r = 5.0, 5.0, 4.75
    body = {(x, y) for y in range(12) for x in range(12) if (x - cx) ** 2 + (y - cy) ** 2 <= r * r}
    for (x, y) in body:
        d = math.hypot(x - cx, y - cy)
        light = 0.5 - ((x - cx) + (y - cy)) / (4 * r)        # lit from the top left
        if (x, y) == (5, 5):                                   # hub
            knob[y][x] = F1
            continue
        if d > r - 1.0:                                        # rim
            lv = 1.8 + 3.4 * light
        elif d < 1.1:                                          # dark ring round the hub
            lv = 0.3
        else:
            a = (math.degrees(math.atan2(-(y - cy), x - cx)) - 90) % 120
            blade = a < 30 or a > 90                           # three 60-degree blades, one up
            lv = (5.2 + 2.6 * light) if blade else 0.2
        knob[y][x] = 2 + max(0, min(7, round(lv)))
    ring = set()
    for (x, y) in body:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                ring.add((x + dx, y + dy))
        ring.add((x + 1, y + 2)); ring.add((x + 2, y + 1))
    for (x, y) in ring - body:
        if 0 <= x < 12 and 0 <= y < 12:
            knob[y][x] = O
    cells['knob'] = knob
    # Scroll ends: the two keys of the D19F Up/Down pair.
    pair = arrow_pair(True).image()
    for name, top in (('arrow-up', 1), ('arrow-down', 8)):
        g = []
        for y in range(top, top + 7):
            row = []
            for x in range(3, 14):
                r, gg, b, a = pair.getpixel((x, y))
                row.append(0 if not a else 2 + RAMP.index((r, gg, b)))
            g.append(row)
        cells[name] = g
    return cells


def menu_image(texels, palette=MENU_PALETTE):
    h, w = len(texels), max(len(r) for r in texels)
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    for y, row in enumerate(texels):
        for x, i in enumerate(row):
            if i:
                im.putpixel((x, y), palette[i] + (255,))
    return im


def silver15():
    return [bgr15(tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))) for h in SILVER]


def heading15():
    return [bgr15(c) for c in HEADING_RAMP]


def menu_inc_lines():
    cells = menu_cells()
    lines = ['// D19F2 menu sliders and scroll bar (assets/ui/menu/): cells in the HUD',
             '// sheet block rows 96-107 from x 993, palettes A (gold fill) and B (blue).',
             f'static constexpr uint16_t menu_cell_x={MENU_ART[0][1]},menu_cell_y={MENU_CELL_Y},menu_block_words=19,menu_block_rows=12;',
             f'static constexpr uint16_t menu_clut_x={MENU_CLUTS[0][0]},menu_clut_y={MENU_CLUTS[0][1]},menu_blue_clut_y={MENU_CLUTS[1][1]};',
             f'static constexpr uint16_t heading_clut_x={HEADING_CLUT[0]},heading_clut_y={HEADING_CLUT[1]};',
             f'static constexpr uint16_t desc_clut_x={DESC_CLUT[0]},desc_clut_y={DESC_CLUT[1]};']
    for tag, pal in (('menu', MENU_PALETTE), ('menu_blue', MENU_BLUE)):
        lines.append(f'static const uint16_t k_{tag}_clut[16]={{' + ','.join(f'0x{v:04x}u' for v in [0] + [bgr15(c) for c in pal[1:]]) + '};')
    lines.append('static const uint16_t k_heading_ramp[16]={' + ','.join(f'0x{v:04x}u' for v in heading15()) + '};')
    lines.append('static const uint16_t k_desc_ramp[16]={' + ','.join(f'0x{v:04x}u' for v in silver15()) + '};')
    block = [[0] * (19 * 4) for _ in range(12)]
    for name, x, row, words in MENU_ART:
        tex = cells[name]
        assert len(tex) + row <= 12 and max(len(r) for r in tex) <= 4 * words, name
        for y, r in enumerate(tex):
            for xx, i in enumerate(r):
                block[row + y][(x - 993) * 4 + xx] = i
    words = []
    for r in block:
        words += [r[4 * i] | r[4 * i + 1] << 4 | r[4 * i + 2] << 8 | r[4 * i + 3] << 12 for i in range(19)]
    lines.append(f'static const uint16_t k_menu_block[{len(words)}]={{  // 19 VRAM words x 12 rows')
    for i in range(0, len(words), 19):
        lines.append('    ' + ','.join(f'0x{v:04x}u' for v in words[i:i + 19]) + ',')
    lines.append('};')
    lines.append('struct MenuArt {uint16_t x,y,w,h;};  // VRAM x (words), row, texels')
    for name, x, row, wds in MENU_ART:
        tex = cells[name]
        lines.append(f'static constexpr MenuArt art_{name.replace("-", "_")}={{{x},{MENU_CELL_Y + row},{max(len(r) for r in tex)},{len(tex)}}};')
    return lines


def write_menu(out):
    out.mkdir(parents=True, exist_ok=True)
    for name, tex in menu_cells().items():
        menu_image(tex).save(out / f'{name}.png')


ASSETS = ROOT / 'assets/ui/prompts'
INC = ROOT / 'src/ttk/prompt_icons.inc'
# The prompt cells: an empty block of the HUD sheet (/DATA/FONTS.RAW at VRAM
# 960,0), rows 54-69, x 995-1019, left of the D19U2 health-cross copy at 1020,54;
# the shared palette on row 213 at x 1008, below the D08A gadget palettes and
# the D08A32 ammo icon palette (row 212).
PROMPT_CELLS = [  # record, image, VRAM x, words
    (4, 'escape', 995, 5), (5, 'key-c', 1000, 4), (6, 'enter', 1004, 4),
    (7, 'key-v', 1008, 4), (11, 'leftright', 1012, 4), (12, 'updown', 1016, 4)]
PROMPT_CELL_Y, PROMPT_CLUT = 54, (1008, 213)
PALETTE = [None, OUTLINE] + RAMP + [INK[k] for k in ('cross', 'triangle', 'circle', 'square', 'white')]
# The Xbox set: the same records and cells, its own palette (one set draws at a time).
XBOX_CELLS = [(4, 'xbox-y'), (5, 'xbox-b'), (6, 'xbox-a'), (7, 'xbox-x'), (11, 'xbox-dpad-lr'), (12, 'xbox-dpad-ud')]
XBOX_PALETTE = [None, OUTLINE] + RAMP + [XBOX_INK[k] for k in 'ABXY']


def bgr15(rgb):
    return (rgb[0] >> 3) | (rgb[1] >> 3) << 5 | (rgb[2] >> 3) << 10


def indexed(im, palette=None):
    """Texel indices into PALETTE; transparent is 0."""
    palette = palette or PALETTE
    im = im.convert('RGBA')
    out = []
    for y in range(im.height):
        row = []
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            if a == 0:
                row.append(0)
                continue
            row.append(palette.index((r, g, b)))  # raises on a colour outside the set
        out.append(row)
    return out


def inc_text(folder=ASSETS):
    clut = [0] + [bgr15(c) for c in PALETTE[1:]]
    clut += [0] * (16 - len(clut))
    lines = ['// D19F PC prompt icons: generated from assets/ui/prompts/ by',
             '// tools/local/draw_pc_prompt_icons.py --inc (tests/local/test_ui_art.py keeps',
             '// them equal). Original project art, 4bpp cells (texel 0 in the low bits of',
             '// each VRAM halfword) and one shared palette.',
             f'static constexpr uint16_t prompt_cell_y={PROMPT_CELL_Y},prompt_clut_x={PROMPT_CLUT[0]},prompt_clut_y={PROMPT_CLUT[1]};',
             'static const uint16_t k_prompt_clut[16]={' + ','.join(f'0x{v:04x}u' for v in clut) + '};']
    table = []
    for record, name, x, words in PROMPT_CELLS:
        im = Image.open(folder / f'{name}.png')
        tex = indexed(im)
        cells = []
        for row in tex:
            row = row + [0] * (4 * words - len(row))
            cells += [row[4 * i] | row[4 * i + 1] << 4 | row[4 * i + 2] << 8 | row[4 * i + 3] << 12 for i in range(words)]
        ident = 'k_prompt_' + name.replace('-', '_')
        lines.append(f'static const uint16_t {ident}[{len(cells)}]={{  // {name}.png, {im.width}x{im.height}')
        for i in range(0, len(cells), words * 2):
            lines.append('    ' + ','.join(f'0x{v:04x}u' for v in cells[i:i + words * 2]) + ',')
        lines.append('};')
        table.append(f'    {{{record},{x},{words},{im.width},{ident}}},  // {name}')
    lines.append('struct PromptArt {unsigned record;uint16_t cell_x,words,width;const uint16_t* cell;};')
    lines.append('static constexpr PromptArt prompt_art[]={')
    lines += table
    lines.append('};')
    # D19F1: the Xbox set in the same cells, with its own palette
    xclut = [0] + [bgr15(c) for c in XBOX_PALETTE[1:]]
    xclut += [0] * (16 - len(xclut))
    lines.append('static const uint16_t k_xbox_clut[16]={' + ','.join(f'0x{v:04x}u' for v in xclut) + '};')
    xtable = []
    cell_of = {record: (x, words) for record, _, x, words in PROMPT_CELLS}
    for record, name in XBOX_CELLS:
        x, words = cell_of[record]
        im = Image.open(folder / f'{name}.png')
        tex = indexed(im, XBOX_PALETTE)
        cells = []
        for row in tex:
            row = row + [0] * (4 * words - len(row))
            cells += [row[4 * i] | row[4 * i + 1] << 4 | row[4 * i + 2] << 8 | row[4 * i + 3] << 12 for i in range(words)]
        ident = 'k_prompt_' + name.replace('-', '_')
        lines.append(f'static const uint16_t {ident}[{len(cells)}]={{  // {name}.png, {im.width}x{im.height}')
        for i in range(0, len(cells), words * 2):
            lines.append('    ' + ','.join(f'0x{v:04x}u' for v in cells[i:i + words * 2]) + ',')
        lines.append('};')
        xtable.append(f'    {{{record},{x},{words},{im.width},{ident}}},  // {name}')
    lines.append('static constexpr PromptArt xbox_art[]={')
    lines += xtable
    lines.append('};')
    lines += menu_inc_lines()
    return '\n'.join(lines) + '\n'


def write_set(out, legend='action'):
    out.mkdir(parents=True, exist_ok=True)
    icons = build(legend)
    icons.update(build_xbox())
    for name, im in icons.items():
        im.save(out / f'{name}.png')
    (out / 'icons.json').write_text(json.dumps({k: list(v.size) for k, v in icons.items()}, indent=2) + '\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--out')
    ap.add_argument('--legend', choices=('action', 'white'), default='action')
    ap.add_argument('--assets', action='store_true', help='write set A to assets/ui/prompts/')
    ap.add_argument('--inc', action='store_true', help='write src/ttk/prompt_icons.inc from assets/ui/prompts/')
    args = ap.parse_args()
    if args.assets:
        write_set(ASSETS)
        write_menu(ROOT / 'assets/ui/menu')
        print(ASSETS)
    if args.inc:
        INC.write_text(inc_text())
        print(INC)
    if not args.out:
        return
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    icons = build(args.legend)
    for name, im in icons.items():
        im.save(out / f'{name}.png')
    (out / 'icons.json').write_text(json.dumps({k: list(v.size) for k, v in icons.items()}, indent=2) + '\n')
    print(out)


if __name__ == '__main__':
    main()
