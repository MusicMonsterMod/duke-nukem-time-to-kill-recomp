#!/usr/bin/env python3
"""D24: the pictures of the first start's window (src/ttk/setup_ui.cpp).

    python3 tools/local/build_setup_art.py

Writes assets/ui/setup/background.png, assets/ui/setup/letters.png (title and
letters, white, at twice the window's size) and src/ttk/setup_letters.inc (where
each letter is). They are tracked; run this only to change the look. Our own
art and two open fonts (assets/ui/fonts/anton, barlow-condensed): this window
runs before the disc is read, so nothing here comes from the game.
"""
import io
import struct
import zlib
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT, FONTS = ROOT / 'assets/ui/setup', ROOT / 'assets/ui/fonts'
TITLE, TEXT = FONTS / 'anton/Anton-Regular.ttf', FONTS / 'barlow-condensed/BarlowCondensed-SemiBoldItalic.ttf'
W, H = 960, 540      # the window
S = 2                # letters are drawn at twice its size
SIZES = (21, 25, 28, 30)
# The window shows capitals only, as the game does; letters without one stay small.
LETTERS = [c for c in (*range(0x20, 0x7f), *range(0xa0, 0x180), 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2026)
           if chr(c) == chr(c).upper() or len(chr(c).upper()) > 1]
TITLES = (('DUKE NUKEM: TIME TO KILL', 46), ('RECOMPILED', 74))
SLANT = .2
SHEET = 2048


def background():
    """Scorched metal: dark brushed plate, fire from the left and embers below."""
    w, h, rng = W * S, H * S, np.random.default_rng(4)

    def noise(rows, columns):
        a = Image.fromarray((rng.random((rows, columns)) * 255).astype('uint8'))
        return np.asarray(a.resize((w, h), Image.BICUBIC), float) / 255

    y, x = np.mgrid[0:h, 0:w]
    u, v = x / w, y / h
    n = .5 * noise(9, 16) + .3 * noise(20, 34) + .2 * noise(60, 100)
    base = np.array([22, 17, 15.]) * (.55 + .55 * n)[..., None] * (.86 + .28 * noise(h // 2, 14))[..., None]
    fire = np.exp(-((u - .12) ** 2 / .10 + (v - .42) ** 2 / .16)) * (.45 + .8 * n)
    embers = np.clip((v - .72) / .28, 0, 1) ** 2 * (.35 + n)
    base += fire[..., None] * np.array([120, 40, 8.]) + embers[..., None] * np.array([70, 16, 4.])
    base *= (1 - .55 * np.clip(((u - .5) ** 2 / .30 + (v - .5) ** 2 / .36) - .35, 0, 1))[..., None]
    return Image.fromarray(np.clip(base, 0, 255).astype('uint8')).resize((W, H), Image.LANCZOS)


def save(image, path):
    """A PNG with its data in one piece: scan_release.py also reads a file's streams without knowing PNG, and takes
    the header of a second piece for data; what it gets after that is noise that can equal bytes of the disc."""
    raw = io.BytesIO()
    image.save(raw, 'PNG', optimize=True)
    raw, at, head, data = raw.getvalue(), 8, b'', b''
    while at < len(raw):
        size, kind = struct.unpack('>I4s', raw[at:at + 8])
        if kind == b'IDAT':
            data += raw[at + 8:at + 8 + size]
        elif kind != b'IEND':
            head += raw[at:at + 12 + size]
        at += 12 + size
    path.write_bytes(raw[:8] + head + b''.join(struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d))
                                               for k, d in ((b'IDAT', data), (b'IEND', b''))))


def slanted(text, size):
    font, m = ImageFont.truetype(str(TITLE), size * S), Image.new('L', (SHEET, size * S * 2))
    draw, x = ImageDraw.Draw(m), 40.
    for c in text:
        draw.text((x, 0), c, 255, font=font)
        x += font.getlength(c) + 3 * S
    foot = m.getbbox()[3]
    m = m.transform(m.size, Image.AFFINE, (1, SLANT, -SLANT * foot, 0, 1, 0), Image.BICUBIC)
    return m.crop(m.getbbox())


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    save(background(), OUT / 'background.png')
    sheet, x, y, tall = Image.new('L', (SHEET, SHEET)), 2, 2, 0
    lines = ['// Made by tools/local/build_setup_art.py; do not edit. Places on assets/ui/setup/letters.png,',
             '// which is drawn at twice the size of the window: x, y, width, height.',
             'constexpr SDL_FRect title_at[]={']

    def place(m):
        nonlocal x, y, tall
        if x + m.width + 2 > SHEET:
            x, y, tall = 2, y + tall + 2, 0
        sheet.paste(m, (x, y))
        at = (x, y)
        x, tall = x + m.width + 2, max(tall, m.height)
        return at

    for text, size in TITLES:
        m = slanted(text, size)
        lines.append('    {%d,%d,%d,%d},   // %s' % (*place(m), m.width, m.height, text))
    lines += ['};', '// letter, x, y, width, height, left, top, advance (all in the sheet\'s pixels; left and top from the pen)',
              'struct Letter {Uint32 c;short x,y,w,h,left,top;float advance;};']
    for size in SIZES:
        font = ImageFont.truetype(str(TEXT), size * S)
        missing = font.getmask('\U000f0000').getbbox(), font.getlength('\U000f0000')
        lines.append(f'constexpr Letter letters_{size}[]={{')
        for c in LETTERS:
            left, top, right, bottom = font.getbbox(chr(c))
            w, h = right - left, bottom - top
            advance = font.getlength(chr(c))
            if (font.getmask(chr(c)).getbbox(), advance) == missing:
                continue                 # the font has no such letter
            at = (0, 0)
            if w > 0 and h > 0:
                m = Image.new('L', (w, h))
                ImageDraw.Draw(m).text((-left, -top), chr(c), 255, font=font)
                at = place(m)
            else:
                w = h = 0
            lines.append('    {0x%x,%d,%d,%d,%d,%d,%d,%.2ff},' % (c, *at, w, h, left, top, advance))
        lines.append('};')
    white = Image.new('RGBA', (SHEET, y + tall + 2), 'white')
    white.putalpha(sheet.crop((0, 0, *white.size)))
    save(white.convert('LA'), OUT / 'letters.png')   # white, so gray and opacity say it all
    (ROOT / 'src/ttk/setup_letters.inc').write_text('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
