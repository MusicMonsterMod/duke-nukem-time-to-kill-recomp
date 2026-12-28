#!/usr/bin/env python3
"""D24J: build the palette pack from the owned disc (Python standard library only).

Two of our looks start from a palette of the game's: the teleporter pad's
shimmer (its disc and the two gray ramps of its metal frame; teleport_pads.h)
and FAMILY JEWELS' ridge in the sky's hue (sky_borrow.h). The palettes are read
here from the levels' raw texture images, never kept in the source.

A level's texture VRAM is its two raw images (DBnnA.RAW at (512,0) 448x256,
DBnnB.RAW at (512,256) 512x256). The pad's three palettes are the same in every
level that has a pad, so two levels must agree; the ridge's palette stands
three times in FAMILY JEWELS, and the three must agree.

Output (little endian): magic TTKPALS1, version 1, count 4, then 16 words each:
the pad's disc, its frame A, its frame B, the ridge. Retail-derived: build
output only, never committed. Loaded by src/ttk/disc_palettes.cpp.
"""
import argparse
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from disc_lab import Disc  # noqa: E402

ROOT = HERE.parents[1]
A_W, B_W, H = 448, 512, 256

# name -> every place (level, x, y) it is read from; all must be equal.
PALETTES = [
    ('pad disc', [(0, 896, 58), (3, 896, 236)]),
    ('pad frame A', [(0, 896, 59), (3, 896, 237)]),
    ('pad frame B', [(0, 896, 60), (3, 896, 238)]),
    ('ridge', [(6, 896, 162), (6, 896, 163), (6, 896, 164)]),
]


class Raws:
    """The levels' raw texture images, read once each."""

    def __init__(self, disc):
        self.disc, self.files, self.cache = disc, {f['path'].split(';')[0]: f for f in disc.files()}, {}

    def palette(self, level, x, y):
        half, width, top = ('A', A_W, 0) if y < H else ('B', B_W, H)
        path = f'/D{level // 10}/DB{level:02d}/DB{level:02d}{half}.RAW'
        if path not in self.cache:
            f = self.files.get(path)
            if f is None or f['size'] != width * H * 2:
                raise SystemExit(f'{path}: missing or not {width}x{H}')
            self.cache[path] = self.disc.read(f['lba'], f['size'])
        if not (512 <= x and x + 16 <= 512 + width):
            raise ValueError('palette outside the image')
        at = ((y - top) * width + x - 512) * 2
        return self.cache[path][at:at + 32]


def build(disc):
    raws, out = Raws(disc), [b'TTKPALS1', struct.pack('<II', 1, len(PALETTES))]
    for name, places in PALETTES:
        found = {raws.palette(*p) for p in places}
        if len(found) != 1 or not any(next(iter(found))):
            raise SystemExit(f'{name}: the disc does not have one palette at {places}')
        out.append(found.pop())
    return b''.join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--image', default=str(ROOT / 'disc/time-to-kill.bin'))
    ap.add_argument('--output', default=str(ROOT / 'build-local/ttk-palettes.pack'))
    args = ap.parse_args()
    disc = Disc(args.image)
    try:
        data = build(disc)
    finally:
        disc.close()
    Path(args.output).write_bytes(data)
    print(f'{args.output}: {len(PALETTES)} palettes')


if __name__ == '__main__':
    main()
