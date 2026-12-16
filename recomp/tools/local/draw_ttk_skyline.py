#!/usr/bin/env python3
"""D17CE2: draw the Los Angeles night skyline band (original art).

The project's own horizon band for the Los Angeles night sky, drawn for TIME
TO KILL's horizon ring (DUKE HILL's 0x612 mountain band: 36 faces of 10
degrees, one 64 x 64 4-bit tile each, one 16-entry palette with entry 15
clear, the silhouette in the upper rows and the body fading to black toward
the horizon).

Its subject and manner follow the Los Angeles parallax sky of Duke Nukem 3D's
first level, an interpretation, not a copy: near-black towers barely parted
from one another, read by sparse, irregular lit windows (single slits, a lit
floor, an office block) in yellow-green, cream and olive; red aviation lights
on roof corners and masts; a few lit crowns; low blocks and hills behind with
a fine scatter of distant lights; and the HOLLYWOOD sign on a dark hill with
a radio mast. That sky is a quantized photograph, so this band is painted
the same way: each scene is drawn soft at four times the size, box-filtered
down, given a fine grain and error-diffused (Floyd-Steinberg) into the
palette, which is taken from the reference's own window, beacon and crown
colors (on the PlayStation's 5-bit steps). The buildings, their layout and
every texel are this script's own (seeded, so the output is reproducible).

The band is sixteen tiles in five groups (Hollywood Hills 3, downtown 4,
midtown 3, an eastern cluster 4, a low district 2). Every group begins and
ends on the same seam patch (a low block and the hill line, no towers), so
groups join in any order. The 36 faces run H D L M E L D M L E L M: the sign
once round the horizon, the other groups two to four times, never side by
side with themselves. The face order is stored in the PNG (text chunk
ttk-faces) for build_ttk_sky.py.

Output: the indexed PNG (1024 x 64, mode P, entry 15 transparent),
recomp/assets/sky/la-skyline.png; --preview FILE writes the full 360-degree
band (2304 x 64, RGB over a night gradient) for review.
"""
import argparse, math, random
from pathlib import Path
import numpy as np
from PIL import Image, PngImagePlugin

SEED = 1996
SS = 4            # paint at four times the size, then box-filter
H = 64
TILE = 64

# The palette, 8-bit on the PlayStation's 5-bit steps (multiples of 8). The
# windows, beacons and crown are the reference's own measured colors, the
# darks a step under the TIME TO KILL night sky at the horizon.
PALETTE = [
    (0, 0, 0),        # 0 black (opaque)
    (8, 8, 8),        # 1 tower
    (8, 8, 16),       # 2 hill
    (24, 24, 32),     # 3 hill crest, haze
    (40, 40, 24),     # 4 window, faint
    (72, 64, 40),     # 5 window, dim olive
    (120, 112, 72),   # 6 window, olive
    (160, 176, 96),   # 7 window, yellow-green
    (176, 216, 104),  # 8 window, bright yellow-green
    (240, 208, 120),  # 9 window, cream
    (248, 240, 168),  # 10 window, hot
    (232, 232, 232),  # 11 crown, sign
    (96, 24, 8),      # 12 beacon, dark
    (184, 40, 16),    # 13 beacon
    (56, 48, 40),     # 14 warm gray (crown shade, sign supports)
    (0, 0, 0),        # 15 clear
]
CLEAR = 15
PAL = np.array(PALETTE[:15], dtype=np.float32)

# Lit window colors and their weights, as measured on the reference.
WINDOWS = [((176, 216, 108), 0.30), ((164, 176, 96), 0.25), ((120, 116, 72), 0.18),
           ((244, 208, 124), 0.15), ((252, 240, 172), 0.05), ((68, 64, 40), 0.07)]
TOWER = (4.5, 4.5, 5.5)
FAR = (3.0, 3.0, 5.0)
HILL = (8.0, 8.0, 15.0)
SEAM_HILL, SEAM_FAR = 45, 50     # the seam patch: hill line and low block tops
SEAM = 4                         # seam columns on each side of a group joint

GROUPS = {   # name: tiles
    'hills': 3, 'downtown': 4, 'midtown': 3, 'east': 4, 'low': 2}
ORDER = ['hills', 'downtown', 'midtown', 'east', 'low']
FACES = ['hills', 'downtown', 'low', 'midtown', 'east', 'low',
         'downtown', 'midtown', 'low', 'east', 'low', 'midtown']


class Scene:
    """One group, painted at SS times the size."""
    def __init__(self, width, rng, nprng):
        self.w, self.rng, self.nprng = width, rng, nprng
        self.rgb = np.zeros((H * SS, width * SS, 3), np.float32)
        self.a = np.zeros((H * SS, width * SS), np.float32)
        self.marks = []   # (x, y, index): crisp texels laid over after the dither

    def rect(self, x0, y0, x1, y1, c, alpha=True):
        X0, Y0 = max(0, round(x0 * SS)), max(0, round(y0 * SS))
        X1, Y1 = min(self.w * SS, round(x1 * SS)), min(H * SS, round(y1 * SS))
        if X1 <= X0 or Y1 <= Y0:
            return
        self.rgb[Y0:Y1, X0:X1] = c
        if alpha:
            self.a[Y0:Y1, X0:X1] = 1

    def column(self, X, top, c):
        """Fill one painting column (SS units) from row top (SS units) down."""
        if 0 <= X < self.w * SS:
            t = max(0, int(top))
            self.rgb[t:, X] = c
            self.a[t:, X] = 1

    # -- background ---------------------------------------------------------
    def hill_line(self, crest=None):
        """The hills behind the city, on SEAM_HILL at both ends."""
        r = self.rng
        p1, p2 = r.uniform(0, 6.3), r.uniform(0, 6.3)
        for X in range(self.w * SS):
            x = X / SS
            e = math.sin(math.pi * x / self.w)   # 0 at the ends
            y = SEAM_HILL - e * (2.5 + 2.0 * math.sin(x / 13 + p1) + 1.2 * math.sin(x / 5.3 + p2))
            if crest:
                y = min(y, crest(x))
            self.column(X, y * SS, HILL)
            Y = int(y * SS)
            if 0 <= Y < H * SS:
                self.rgb[Y:Y + 2, X] = (16, 15, 24)   # the crest catches the sky
        # house lights on the slopes: a fine scatter
        for _ in range(int(self.w * 1.6)):
            x = r.uniform(1, self.w - 1)
            top = min(crest(x), SEAM_HILL) if crest else SEAM_HILL - 2
            self.light(x, r.uniform(top + 2, SEAM_FAR + 2), r.uniform(0.35, 0.9), size=0.75 if r.random() < 0.3 else 0.5)

    def far_blocks(self):
        """Low blocks in front of the hills; SEAM_FAR blocks at both ends."""
        r = self.rng
        x = 0.0
        while x < self.w:
            bw = r.uniform(4, 13)
            top = r.uniform(SEAM_FAR - 7, SEAM_FAR + 3)
            if x < 8 or x + bw > self.w - 8:
                top = SEAM_FAR
            self.rect(x, top, x + bw, H, FAR)
            for _ in range(int(bw * (H - top) * 0.05)):
                self.light(r.uniform(x + 0.5, x + bw - 0.5), r.uniform(top + 1, H - 3), r.uniform(0.2, 0.7), size=0.5)
            x += bw + (r.uniform(0, 3) if r.random() < 0.3 else 0)

    def light(self, x, y, k, size=0.75, color=None):
        """A point light, soft: size in texels."""
        c = color or self.window_color()
        s = max(1, round(size * SS))
        X, Y = round(x * SS), round(y * SS)
        self.rgb[Y:Y + s, X:X + s] = [v * k for v in c]

    def window_color(self):
        u, acc = self.rng.random(), 0.0
        for c, w in WINDOWS:
            acc += w
            if u <= acc:
                return c
        return WINDOWS[0][0]

    # -- towers -------------------------------------------------------------
    def tower(self, x, w, top, lit=0.08, floors=None, crown=None, beacons='corners',
              mast=0, spire=False, steps=(), dim=1.0):
        """A tower from row top to the ground, its windows sparse and uneven.

        crown: 'band' (a lit band across the top), 'box' (a lit box at one
        side), 'glass' (a lit top stage); steps: setbacks as (width, rows)
        from the main roof up; mast: its height in rows above the roof."""
        r = self.rng
        body = [(x, w, top)]
        t = top
        for sw, rows in steps:   # setbacks: narrower stages on top
            cx = x + (w - sw) / 2
            body.insert(0, (cx, sw, t - rows))
            t -= rows
        for bx, bw, bt in body:
            self.rect(bx, bt, bx + bw, H, TOWER)
        roof = body[0]
        if spire:
            rx, rw, rt = roof
            half = int(rw * SS / 2)
            for k in range(half):
                h = (rw / 2) * 1.6 * (k + 1) / half
                self.column(round(rx * SS) + k, (rt - h) * SS, TOWER)
                self.column(round((rx + rw) * SS) - 1 - k, (rt - h) * SS, TOWER)
        # windows: floors every 1.75-2.5 rows, bays every 1.5-2 texels
        fh = floors or r.uniform(1.75, 2.5)
        cw = r.uniform(1.5, 2.0)
        ww, wh = r.choice([(4, 4), (4, 6), (3, 6), (4, 5)])   # SS units: slits and small panes
        for bx, bw, bt in body:
            nb = max(1, int((bw - 1.5) / cw))
            margin = (bw - nb * cw) / 2
            nf = int((H - 2 - bt) / fh)
            # lit runs: a lit floor here and there, office blocks
            office = set()
            for _ in range(r.randint(1, 3 + nf // 5)):
                f0, b0 = r.randrange(max(1, nf)), r.randrange(nb)
                for f in range(f0, f0 + r.randint(1, 3)):
                    for b in range(b0, b0 + r.randint(2, 6)):
                        office.add((f, b))
            for f in range(nf):
                y = bt + 1.5 + f * fh
                floor_lit = r.random() < 0.16
                span = (r.randrange(nb), r.randrange(nb)) if floor_lit else None
                for b in range(nb):
                    p = lit
                    if span and min(span) <= b <= max(span):
                        p = 0.8
                    if (f, b) in office:
                        p = 0.65
                    if r.random() >= p:
                        continue
                    k = r.uniform(0.85, 1.25) * dim * (1 - max(0, y - 52) / 14)
                    c = self.window_color()
                    X = round((bx + margin + b * cw) * SS) & ~1
                    Y = round(y * SS)
                    self.rgb[Y:Y + wh, X:X + ww] = [min(255, v * k) for v in c]
        rx, rw, rt = roof
        if crown == 'band':
            self.rect(rx + 1, rt + 0.75, rx + rw - 1, rt + 2.5, (236, 232, 228), alpha=False)
            self.rect(rx + 1, rt + 2.5, rx + rw - 1, rt + 3.25, (90, 84, 64), alpha=False)
        elif crown == 'box':
            self.rect(rx + 1.5, rt + 1, rx + 1.5 + rw * 0.4, rt + 2.75, (244, 216, 140), alpha=False)
        elif crown == 'glass':
            self.rect(rx + 0.5, rt + 0.5, rx + rw - 0.5, rt + 4, (200, 210, 150), alpha=False)
            for k in range(int(rw)):
                if k % 2:
                    self.rect(rx + k, rt + 0.5, rx + k + 0.5, rt + 4, (60, 60, 40), alpha=False)
        if mast:
            mx = rx + rw * r.choice([0.5, 0.3, 0.7])
            self.rect(mx, rt - mast, mx + 0.5, rt, (20, 20, 26))
            self.marks.append((int(mx), int(rt - mast), 13))
            if mast > 6:
                self.marks.append((int(mx), int(rt - mast / 2), 12))
        if beacons == 'corners':
            self.marks.append((int(rx), int(rt), 13))
            self.marks.append((int(rx + rw - 1), int(rt), 13))
        elif beacons == 'one':
            self.marks.append((int(rx + rw - 1), int(rt), 13))

    # -- the sign -----------------------------------------------------------
    GLYPHS = {
        'H': ['X.X', 'X.X', 'XXX', 'X.X', 'X.X'],
        'O': ['XXX', 'X.X', 'X.X', 'X.X', 'XXX'],
        'L': ['X..', 'X..', 'X..', 'X..', 'XXX'],
        'Y': ['X.X', 'X.X', '.X.', '.X.', '.X.'],
        'W': ['X...X', 'X...X', 'X.X.X', 'X.X.X', '.X.X.'],
        'D': ['XX.', 'X.X', 'X.X', 'X.X', 'XX.'],
    }

    def sign(self, x, y, word='HOLLYWOOD'):
        """The sign's letters, texel-crisp over the dithered hill."""
        r = self.rng
        for ch in word:
            g = self.GLYPHS[ch]
            for j, row in enumerate(g):
                for i, v in enumerate(row):
                    if v == 'X':
                        u = r.random()
                        self.marks.append((x + i, y + j, 10 if u < 0.5 else 9 if u < 0.8 else 7))
            for i in range(len(g[0])):   # the supports and the slope's shadow
                if r.random() < 0.5:
                    self.marks.append((x + i, y + 5, 14))
            x += len(g[0]) + 1
        return x

    # -- finish -------------------------------------------------------------
    def finish(self):
        """Box-filter, grain, fade to black at the horizon, dither."""
        h, w = H, self.w
        rgb = self.rgb.reshape(h, SS, w, SS, 3).mean(axis=(1, 3))
        a = self.a.reshape(h, SS, w, SS).mean(axis=(1, 3))
        rgb += self.nprng.normal(0, 2.2, rgb.shape).astype(np.float32)
        rgb *= np.clip(1 - (np.arange(h) - 54) / 11, 0.08, 1)[:, None, None]
        out = np.full((h, w), CLEAR, np.uint8)
        err = np.zeros_like(rgb)
        weight = np.array((0.30, 0.59, 0.11), np.float32)
        for y in range(h):
            d = 1 if y % 2 == 0 else -1
            for x in (range(w) if d > 0 else range(w - 1, -1, -1)):
                if a[y, x] < 0.5:
                    continue
                v = np.clip(rgb[y, x] + err[y, x], 0, 255)
                k = int(np.argmin((((PAL - v) ** 2) * weight).sum(axis=1)))
                out[y, x] = k
                e = (v - PAL[k]) * 0.9
                for dx, dy, f in ((d, 0, 7 / 16), (-d, 1, 3 / 16), (0, 1, 5 / 16), (d, 1, 1 / 16)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and ny < h and a[ny, nx] >= 0.5:
                        err[ny, nx] += e * f
        for x, y, k in self.marks:
            if 0 <= x < w and 0 <= y < h:
                out[y, x] = k
        return out


def scene(name, rng, nprng):
    s = Scene(GROUPS[name] * TILE, rng, nprng)
    T = s.tower
    if name == 'hills':
        peak = 104

        def crest(x):
            return 21 + 20 * ((x - peak) / 78) ** 2
        s.hill_line(crest)
        s.far_blocks()
        T(14, 9, 33, lit=0.17, beacons='one')
        T(146, 13, 28, lit=0.19, mast=5)
        T(162, 10, 36, lit=0.16)
        # the radio mast on the crest and a second down the ridge
        s.rect(peak + 26, 9, peak + 26.5, crest(peak + 26), (20, 20, 26))
        s.marks += [(peak + 26, 9, 13), (peak + 26, 16, 12)]
        s.rect(peak - 40, 20, peak - 39.5, crest(peak - 40), (20, 20, 26))
        s.marks += [(peak - 40, 20, 13)]
        s.sign(72, 29)
    elif name == 'downtown':
        s.hill_line()
        s.far_blocks()
        for x, w, t in ((44, 10, 22), (110, 12, 20), (196, 10, 26)):   # behind
            T(x, w, t, lit=0.05, dim=0.7, beacons=None)
        T(12, 14, 20, lit=0.18)
        T(26, 22, 6, lit=0.20, crown='band')
        T(56, 10, 21, lit=0.17, mast=9, beacons=None)
        T(68, 16, 14, lit=0.19, steps=((10, 4), (5, 3)), beacons='one')
        T(88, 24, 16, lit=0.20)
        T(116, 11, 7, lit=0.17, mast=6, beacons=None)
        T(130, 18, 13, lit=0.18, crown='glass', beacons=None)
        T(152, 13, 23, lit=0.19)
        T(168, 22, 10, lit=0.21, crown='box')
        T(193, 12, 27, lit=0.17, beacons='one')
        T(208, 18, 19, lit=0.19, steps=((12, 3),))
        T(229, 13, 29, lit=0.16, beacons=None)
    elif name == 'midtown':
        s.hill_line()
        s.far_blocks()
        T(60, 10, 25, lit=0.15, dim=0.7, beacons=None)
        T(12, 15, 30, lit=0.18)
        T(28, 12, 21, lit=0.17, mast=7, beacons=None)
        T(42, 24, 17, lit=0.21)
        T(70, 13, 27, lit=0.18, beacons='one')
        T(86, 20, 13, lit=0.19, crown='band')
        T(110, 10, 25, lit=0.17, spire=True, beacons=None)
        T(124, 22, 19, lit=0.20, steps=((14, 3),))
        T(150, 14, 29, lit=0.17)
        T(166, 12, 33, lit=0.16, beacons='one')
    elif name == 'east':
        s.hill_line()
        s.far_blocks()
        for x, w, t in ((30, 10, 24), (140, 12, 22), (214, 10, 28)):   # behind
            T(x, w, t, lit=0.05, dim=0.7, beacons=None)
        T(12, 14, 27, lit=0.17, beacons='one')
        T(36, 13, 9, lit=0.19, spire=True, beacons=None)       # the twin towers
        T(53, 13, 9, lit=0.19, spire=True, beacons=None)
        T(72, 20, 18, lit=0.20)
        T(96, 11, 29, lit=0.16, mast=5, beacons=None)
        T(110, 26, 12, lit=0.20, crown='band')
        T(140, 10, 21, lit=0.17, mast=10, beacons=None)
        T(154, 18, 16, lit=0.19, steps=((11, 4),), beacons='one')
        T(176, 14, 25, lit=0.18)
        T(194, 22, 20, lit=0.19, crown='box')
        T(220, 13, 30, lit=0.16)
    elif name == 'low':
        s.hill_line()
        s.far_blocks()
        T(18, 10, 36, lit=0.17, beacons='one')
        T(44, 16, 30, lit=0.18, mast=6, beacons=None)
        T(72, 8, 38, lit=0.16, beacons=None)
        T(90, 13, 33, lit=0.17)
    return s


def seam_patch(rng, nprng):
    """The joint between groups: the hill line and a low block, 2 x SEAM wide."""
    s = Scene(2 * SEAM, rng, nprng)
    s.rect(0, SEAM_HILL, 2 * SEAM, H, HILL)
    s.rect(0, SEAM_HILL, 2 * SEAM, SEAM_HILL + 0.5, (16, 15, 24))
    s.rect(0, SEAM_FAR, 2 * SEAM, H, FAR)
    s.light(2.5, SEAM_FAR + 4, 0.6, size=0.5)
    s.light(5.5, SEAM_FAR + 8, 0.5, size=0.5)
    return s.finish()


def draw():
    rng = random.Random(SEED)
    nprng = np.random.default_rng(SEED)
    seam = seam_patch(rng, nprng)
    groups = {}
    for name in ORDER:
        g = scene(name, rng, nprng).finish()
        g[:, :SEAM] = seam[:, SEAM:]
        g[:, -SEAM:] = seam[:, :SEAM]
        groups[name] = g
    tiles, first = [], {}
    for name in ORDER:
        first[name] = len(tiles)
        tiles += [groups[name][:, TILE * k:TILE * (k + 1)] for k in range(GROUPS[name])]
    faces = [first[n] + k for n in FACES for k in range(GROUPS[n])]
    assert len(faces) == 36 and len(tiles) == 16
    return np.concatenate(tiles, axis=1), faces


def save(strip, faces, path):
    im = Image.fromarray(strip, 'P')
    pal = [v for c in PALETTE for v in c]
    im.putpalette(pal + [0] * (768 - len(pal)))
    info = PngImagePlugin.PngInfo()
    info.add_text('ttk-faces', ','.join(map(str, faces)))
    info.add_text('Comment', 'D17CE2 Los Angeles skyline band, original art (draw_ttk_skyline.py)')
    path.parent.mkdir(parents=True, exist_ok=True)
    im.save(path, transparency=CLEAR, pnginfo=info)


def preview(strip, faces, path):
    """The 36 faces in order over a night gradient, RGB."""
    band = np.concatenate([strip[:, TILE * t:TILE * (t + 1)] for t in faces], axis=1)
    sky = np.zeros(band.shape + (3,), np.uint8)
    for y in range(H):
        f = y / H
        sky[y] = (int(30 - 14 * f), int(24 - 12 * f), int(52 - 24 * f))
    rgb = np.array(PALETTE, np.uint8)[band]
    out = np.where((band == CLEAR)[..., None], sky, rgb)
    Image.fromarray(out, 'RGB').save(path)


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('--out', type=Path, default=Path(__file__).resolve().parents[2] / 'assets/sky/la-skyline.png')
    p.add_argument('--preview', type=Path)
    a = p.parse_args()
    strip, faces = draw()
    save(strip, faces, a.out)
    if a.preview:
        preview(strip, faces, a.preview)
    print(f'{a.out.name}: {strip.shape[1]} x {strip.shape[0]}, faces {faces}')


if __name__ == '__main__':
    main()
