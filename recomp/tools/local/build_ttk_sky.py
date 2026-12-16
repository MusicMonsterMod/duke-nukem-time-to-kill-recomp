#!/usr/bin/env python3
"""D17AO1: build the borrowed-sky pack (Duke Hill's sky) from the owned disc.

Source (owned USA SLUS-00583 disc, read only), DUKE HILL (level 1):
  /D0/DB01/DB01MOD.BIN  the level's model file. The game loads it unchanged at
      the model table address (word 0x800ddb18): one 32-bit offset per model
      id (0xffffffff none), then the meshes. A mesh's +8, +0x10 and +0x14
      fields are offsets from the mesh (relocated at load; +0xc is cleared and
      +0 takes the id). Sky layers: backdrop 0x611 (8 G4), fixed ring 0x612
      (36 FT4), slow and fast cloud bands 0x613/0x614 (72 FT4 each).
  /D0/DB01/DB01A.RAW, DB01B.RAW  raw 16-bit VRAM images the game uploads to
      (512,0) 448x256 and (512,256) 512x256 (note 184). The sky's 4-bit pages
      (704,0)/(704,256) and their CLUTs lie inside them.

Cloud deck (the project's own geometry, D17AO1; rebuilt by D17CD): the cloud
bands cover only 10..31 degrees above the horizon, so a skylight overhead
would show the flat fill color. Each band's top ring (36 vertices, y -250,
radius ~410) is closed by a low dome through that ring (a sphere about the
eye): a 6x6 grid in plan cut to the ring, its points lifted onto the sphere and
fanned into FT3 faces. The faces sample a seamless 128 x 128 cloud texture of
our own (periodic value noise matched to the tones of the band's puffy tile,
page 0x3b u 193-254 v 1-59), written 2 x 2 into page 0x0c of the bank's Duke
Hill image (x 768, y 0, unused by the sky), half a period per cell, with the
puffy tile's CLUT and flags. The deck turns with its band, so the slow and
fast decks drift against each other. D17AO1 first used a flat deck of the
first panorama tile, mirrored cell by cell; through GOLD AND GUNS' room 1
skylight its mirror symmetry and streaks read as bands.

D61B, the modern sky for Modern 4 (level 13, whose cloud bands load with
unresolved textures, CLUT 0xffff, and draw magenta): TIME TO KILL's
/D0/DB00/DB00MOD.BIN backdrop 0x61b (4 G3) and cloud bands 0x619/0x61a (72 FT4
each, page 0x3b u 64-255 v 0-127, six CLUTs at x 704 y 407-412). Duke Hill
holds x 512..1023 of the second texture bank, so the bands' texels go to page
7's lower half (x 464-511, y 256-383, the same u and v) and their CLUTs to x
448: each face's page 0x3b becomes 0x37 and its CLUT index drops by 0x10.

Output: a TTKSKY1 pack (little endian): magic, source level, mesh count; each
mesh as id, byte size and the file's bytes (relative offsets kept); then the
two VRAM images; then (D61B) "TTKSKYM1", the modern set's mesh count, its
meshes as above (faces rewritten), and its bank rectangles: count, then x, y,
w, h (u16) and w*h VRAM words each; then (D17CE2) "TTKSKYC1", the city
horizon: the ring 0x612's bytes with its 36 faces moved onto the skyline's
twelve tiles, and its bank rectangles as above. Retail-derived: build output only, never committed. Loaded by
src/ttk/sky_borrow.cpp. See documentation/398-d17ao1-borrowed-sky.md.
"""
import argparse, hashlib, math, struct, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from disc_lab import Disc  # noqa: E402

ROOT = HERE.parents[1]
LEVEL = 1
FILES = {
    'mod': ('/D0/DB01/DB01MOD.BIN;1', 217448),
    'a': ('/D0/DB01/DB01A.RAW;1', 448 * 256 * 2),
    'b': ('/D0/DB01/DB01B.RAW;1', 512 * 256 * 2),
}
MODERN = {
    'mod': ('/D0/DB00/DB00MOD.BIN;1', 187212),
    'a': ('/D0/DB00/DB00A.RAW;1', 448 * 256 * 2),
    'b': ('/D0/DB00/DB00B.RAW;1', 512 * 256 * 2),
}
MODERN_IDS = (0x619, 0x61a, 0x61b)
MODERN_PAGE, MODERN_BANK_PAGE = 0x3b, 0x37
MODERN_TEXELS = (720, 256, 48, 128, 464)       # source x, y, w, h; bank x (same y)
MODERN_CLUTS = (704, 407, 16, 6, 448)
TABLE = 2048 * 4
SKY_IDS = (0x611, 0x612, 0x613, 0x614)
RECORD_SIZE = {0x20: 8, 0x28: 8, 0x30: 12, 0x38: 12, 0x24: 16, 0x2c: 16, 0x34: 20, 0x3c: 20}


# D17CE2: the Los Angeles skyline (recomp/assets/sky/la-skyline.png, the
# project's own art, draw_ttk_skyline.py): a 1024 x 64, 16-color strip of
# sixteen 64 x 64 tiles for DUKE HILL's horizon ring geometry (36 faces of 10
# degrees, each a 64 x 64 tile there too), with the faces' tile order in its
# ttk-faces text chunk (the HOLLYWOOD hills once round). The tiles go to the bank's free page 0x13
# (x 192-255, y 256-511: four tiles across, four rows) and the palette to
# x 448, y 417 (after the night ring's CLUT rows, y 413-416).
CITY_PNG = ROOT / 'assets/sky/la-skyline.png'
CITY_PAGE = 0x13
CITY_TEXELS = (192, 256, 64, 256)
CITY_CLUT = (448, 417)
CITY_TILES = 16


def city_horizon(ring):
    """The ring with its faces on the skyline's tiles, and its bank rectangles."""
    from PIL import Image
    im = Image.open(CITY_PNG)
    if im.mode != 'P' or im.size != (64 * CITY_TILES, 64):
        raise SystemExit(f'{CITY_PNG}: expected a 1024 x 64 indexed image')
    px = list(im.getdata())
    if max(px) > 15:
        raise SystemExit(f'{CITY_PNG}: more than 16 colors')
    try:   # the faces' tiles, in order round the ring (draw_ttk_skyline.py)
        faces = [int(t) for t in im.info['ttk-faces'].split(',')]
    except (KeyError, ValueError):
        raise SystemExit(f'{CITY_PNG}: no ttk-faces face order')
    if len(faces) != 36 or not all(0 <= t < CITY_TILES for t in faces):
        raise SystemExit(f'{CITY_PNG}: the face order needs 36 tiles of {CITY_TILES}')
    pal = im.getpalette()[:48]
    clear = im.info.get('transparency')
    clut = []
    for i in range(16):
        r, g, b = (round(v * 31 / 255) for v in pal[3 * i:3 * i + 3])
        clut.append(0 if i == clear else 0x8000 | r | g << 5 | b << 10)
    body = bytearray(ring)
    polygons = struct.unpack_from('<I', body, 0x14)[0]
    header = struct.unpack_from('<I', body, polygons)[0]
    if header & 0xffff != 0x2c or header >> 16 != 36:
        raise SystemExit('city horizon: expected the ring\'s 36 FT4 faces')
    at = [polygons + 4 + 16 * k for k in range(36)]
    # Follow the faces round the ring: each face's second corner is the next
    # face's first (the texture runs from corner 0 to corner 1).
    by_first = {body[a]: a for a in at}
    order, cur = [], at[0]
    while cur not in order:
        order.append(cur)
        cur = by_first.get(body[cur + 1])
        if cur is None:
            raise SystemExit('city horizon: the ring\'s faces do not chain')
    if len(order) != 36:
        raise SystemExit('city horizon: the chain misses faces')
    # Seen from inside the ring, corner 1 lies left of corner 0 and the chain
    # runs right to left: so the strip's last face goes first, and each face
    # takes its tile mirrored (u from 63 at corner 0 to 0 at corner 1), for
    # the band, and the sign, to read left to right.
    for k, a in enumerate(order):
        tile = faces[35 - k]
        u0, v0 = 64 * (tile % 4), 64 * (tile // 4)
        tpage = struct.unpack_from('<H', body, a + 10)[0]
        struct.pack_into('<BBH', body, a + 4, u0 + 63, v0, CITY_CLUT[1] << 6 | CITY_CLUT[0] >> 4)
        struct.pack_into('<BBH', body, a + 8, u0, v0, (tpage & ~0x1f) | CITY_PAGE)
        struct.pack_into('<4B', body, a + 12, u0 + 63, v0 + 63, u0, v0 + 63)
    bx, by, bw, bh = CITY_TEXELS
    words = []
    for v in range(bh):
        for hx in range(bw):
            w = 0
            for n in range(4):
                u = 4 * hx + n
                tile = (v // 64) * 4 + u // 64
                w |= px[(v % 64) * 64 * CITY_TILES + tile * 64 + u % 64] << (4 * n)
            words.append(w)
    return bytes(body), [(bx, by, bw, bh, words), (CITY_CLUT[0], CITY_CLUT[1], 16, 1, clut)]


def mesh_bytes(mod, ident):
    """The mesh's span in the model file: header to the end of its polygon list."""
    offset = struct.unpack_from('<I', mod, 4 * ident)[0]
    if offset == 0xffffffff or offset + TABLE + 0x18 > len(mod):
        raise SystemExit(f'model {ident:#x} missing from the model file')
    offset += TABLE
    count = mod[offset + 6]
    vertices, polygons = (struct.unpack_from('<I', mod, offset + k)[0] for k in (0x10, 0x14))
    if not count or not 0x18 <= vertices < polygons:
        raise SystemExit(f'model {ident:#x}: unexpected layout')
    cursor = offset + polygons
    while True:
        header = struct.unpack_from('<I', mod, cursor)[0]
        cursor += 4
        kind, n = header & 0xffff, header >> 16
        if kind == 0xff:
            break
        if kind not in RECORD_SIZE or not n:
            raise SystemExit(f'model {ident:#x}: unknown polygon group {header:#x}')
        cursor += n * RECORD_SIZE[kind]
    return mod[offset:cursor]


DECK = (0x613, 0x614)   # the slow and fast cloud bands
DECK_CELLS = 6          # grid cells across the deck's diameter
# D17CD: the deck takes the CLUT and flags of the band's puffy tile (a gray
# ramp, index 0 brightest, 15 clear) and samples its own seamless cloud
# texture, written into an unused page of the bank's Duke Hill image.
DECK_TILE = (0x3b, 192, 0, 255, 63)   # tpage, u0, v0, u1, v1 of the template face
DECK_SOURCE = (193, 1, 254, 59)       # the puffy tile's texels: the texture's brightness spread
DECK_PAGE = 0x0c                      # VRAM x 768, y 0: no borrowed mesh samples it
DECK_SIZE = 128                       # texture period in texels (2 x 2 copies fill the page)
DECK_SEED = 0x17cd
# D17CD: the dome fades in from its ring (where the band's clouds fade out
# into its black top rows) so no seam shows: GT3 faces, each corner's color
# from a gray ramp, black at the ring (adds nothing, the faces are additive)
# up to neutral 0x808080 (the texture as is, as the flat faces drew it:
# measured equal through the room 1 skylight) at DECK_FADE of the radius
# inward.
DECK_FADE = 0.45
DECK_SHADES = 32
DECK_FULL = 0x80


def cloud_texture(b_image):
    """D17CD: a seamless 128 x 128 cloud texture (4-bit indices).

    Periodic value noise (five octaves, 32 down to 2 texels), so it tiles by
    translation without the mirror symmetry that banded, then matched to the
    histogram of the band's puffy tile so it has the authored clouds' tones.
    """
    import random
    rng = random.Random(DECK_SEED)
    n = DECK_SIZE
    field = [0.0] * (n * n)
    for cell, amp in ((32, 1.0), (16, 0.55), (8, 0.3), (4, 0.16), (2, 0.08)):
        g = n // cell
        grid = [[rng.random() for _ in range(g)] for _ in range(g)]
        for y in range(n):
            gy, fy = divmod(y / cell, 1)
            gy = int(gy)
            wy = (1 - math.cos(fy * math.pi)) / 2
            for x in range(n):
                gx, fx = divmod(x / cell, 1)
                gx = int(gx)
                wx = (1 - math.cos(fx * math.pi)) / 2
                a, b = grid[gy][gx], grid[gy][(gx + 1) % g]
                c, d = grid[(gy + 1) % g][gx], grid[(gy + 1) % g][(gx + 1) % g]
                top, bottom = a + (b - a) * wx, c + (d - c) * wx
                field[y * n + x] += amp * (top + (bottom - top) * wy)
    u0, v0, u1, v1 = DECK_SOURCE
    x0, y0 = (0x3b & 15) * 64, 256 * (0x3b >> 4 & 1)
    source = []
    for v in range(v0, v1 + 1):
        for u in range(u0, u1 + 1):
            word = struct.unpack_from('<H', b_image, ((y0 - 256 + v) * 512 + x0 - 512 + u // 4) * 2)[0]
            source.append(word >> 4 * (u & 3) & 15)
    source.sort(key=lambda i: -i)   # dark (high index) first, like the field's low values
    order = sorted(range(n * n), key=lambda k: field[k])
    texture = [0] * (n * n)
    for rank, k in enumerate(order):
        texture[k] = source[rank * len(source) // (n * n)]
    return texture


def put_cloud_page(a_image, texture):
    """Write the texture 2 x 2 times into page DECK_PAGE of the A image (x 512..959)."""
    out = bytearray(a_image)
    n = DECK_SIZE
    px, py = (DECK_PAGE & 15) * 64, 256 * (DECK_PAGE >> 4 & 1)
    for y in range(256):
        for hx in range(64):
            word = 0
            for k in range(4):
                u = hx * 4 + k
                word |= texture[(y % n) * n + u % n] << 4 * k
            struct.pack_into('<H', out, ((py + y) * 448 + px - 512 + hx) * 2, word)
    return bytes(out)


def clip(polygon, a, b):
    """Sutherland-Hodgman: the part of `polygon` left of the edge a->b."""
    out = []
    side = lambda p: (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
    for i, p in enumerate(polygon):
        q = polygon[(i + 1) % len(polygon)]
        sp, sq = side(p), side(q)
        if sp >= 0:
            out.append(p)
        if (sp >= 0) != (sq >= 0):
            t = sp / (sp - sq)
            out.append((p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])))
    return out


def cloud_deck(blob):
    """Close the band's top ring with a cloud dome (FT3 group)."""
    count = blob[6]
    vertices = [list(struct.unpack_from('<3hH', blob, 0x28 + 8 * i)) for i in range(count)]
    polygons = struct.unpack_from('<I', blob, 0x14)[0]
    if polygons != 0x28 + 8 * count:
        raise SystemExit('cloud band: unexpected layout')
    header = struct.unpack_from('<I', blob, polygons)[0]
    end = blob[polygons + 4 + 16 * (header >> 16):]
    if header & 0xffff != 0x2c or len(end) != 4 or end[0] != 0xff:
        raise SystemExit('cloud band: expected one FT4 group')
    records = [blob[polygons + 4 + 16 * k:polygons + 20 + 16 * k] for k in range(header >> 16)]
    top = min(v[1] for v in vertices)
    rim = sorted((i for i, v in enumerate(vertices) if v[1] == top),
                 key=lambda i: math.atan2(vertices[i][2], vertices[i][0]))
    if len(rim) != 36:
        raise SystemExit('cloud band: expected a 36-vertex top ring')
    ring = [(vertices[i][0], vertices[i][2]) for i in rim]
    # The template tile's CLUT and page/flag word (semi-transparent, two-sided).
    tpage, u0, v0, u1, v1 = DECK_TILE
    template = None
    for r in records:
        t1, t2, t3 = struct.unpack_from('<3I', r, 4)
        uvs = [t1 & 0xffff, t2 & 0xffff, t3 & 0xffff, t3 >> 16]
        if (t2 >> 16) & 0x1ff == tpage and {(uv & 0xff, uv >> 8) for uv in uvs} == {(u0, v0), (u1, v0), (u0, v1), (u1, v1)}:
            template = (t1 >> 16, t2 >> 16)
    if not template:
        raise SystemExit('cloud band: deck tile not found')
    clut, flags = template
    flags = flags & ~0x1f | DECK_PAGE   # the cloud page; semi-transparency and depth kept
    half = DECK_SIZE // 2   # texels per cell: neighbors continue the seamless texture
    index = {(vertices[i][0], vertices[i][2]): i for i in rim}
    reach = max(math.hypot(x, z) for x, z in ring)
    # D17CD: a dome through the ring, not a flat lid: seen at a slant through
    # a skylight a flat deck's texels crowd toward the ring (by 1/sin^2 of the
    # elevation); on the sphere through the ring they do not.
    dome = math.hypot(reach, top)

    def vertex(x, z):
        key = (round(x), round(z))
        if key not in index:
            index[key] = len(vertices)
            # On the ring's edge (between its corners): the band's own height, no crack.
            on_ring = math.hypot(*key) >= reach * math.cos(math.pi / 36) - 1
            y = top if on_ring else -math.sqrt(max(dome * dome - key[0] ** 2 - key[1] ** 2, top * top))
            vertices.append([key[0], round(y), key[1], vertices[rim[0]][3]])
        return index[key]

    size = 2 * reach / DECK_CELLS
    triangles = []
    for i in range(DECK_CELLS):
        for j in range(DECK_CELLS):
            x0, z0 = -reach + i * size, -reach + j * size
            cell = [(x0, z0), (x0 + size, z0), (x0 + size, z0 + size), (x0, z0 + size)]
            for k in range(36):
                cell = clip(cell, ring[k], ring[(k + 1) % 36])
                if not cell:
                    break
            if len(cell) < 3:
                continue

            def uv(p):
                s, t = (p[0] - x0) / size, (p[1] - z0) / size
                s, t = min(max(s, 0), 1), min(max(t, 0), 1)
                return round((i & 1) * half + s * half) | round((j & 1) * half + t * half) << 8
            corners = [(vertex(*p), uv(p)) for p in cell]
            for k in range(1, len(corners) - 1):
                tri = (corners[0], corners[k], corners[k + 1])
                if len({c[0] for c in tri}) == 3:
                    triangles.append(tri)
    if len(vertices) > 255:
        raise SystemExit(f'cloud band: deck needs {len(vertices)} vertices')
    def shade(k):
        r = math.hypot(vertices[k][0], vertices[k][2])
        t = min(max((reach - r) / (DECK_FADE * reach), 0.0), 1.0)
        return round(t * t * (3 - 2 * t) * (DECK_SHADES - 1))

    body = bytearray(blob[:0x28])
    body[6] = len(vertices)
    for v in vertices:
        body += struct.pack('<3hH', *v)
    # The gouraud color table follows the vertices (as in the backdrop 0x611).
    for q in range(DECK_SHADES):
        gray = round(DECK_FULL * q / (DECK_SHADES - 1))
        body += struct.pack('<I', gray | gray << 8 | gray << 16)
    struct.pack_into('<I', body, 0x14, len(body))
    body += struct.pack('<I', header)
    for r in records:
        body += r
    body += struct.pack('<I', 0x34 | len(triangles) << 16)
    for (a, ua), (b, ub), (c, uc) in triangles:
        body += struct.pack('<4B3I4B', a, b, c, 0, ua | clut << 16, ub | flags << 16, uc,
                            shade(a), shade(b), shade(c), 0)
    body += end
    return bytes(body)


def vram_rect(a, b, x, y, w, h):
    """VRAM words of a level's two raw images (A at (512,0) 448 wide, B at (512,256))."""
    out = []
    for j in range(y, y + h):
        for i in range(x, x + w):
            if 512 <= i < 960 and j < 256:
                out.append(struct.unpack_from('<H', a, (j * 448 + i - 512) * 2)[0])
            elif 512 <= i < 1024 and 256 <= j < 512:
                out.append(struct.unpack_from('<H', b, ((j - 256) * 512 + i - 512) * 2)[0])
            else:
                raise SystemExit(f'({i},{j}) is outside the level images')
    return out


def modern_band(blob):
    """A modern cloud band with its faces moved to the bank's page and CLUTs."""
    body = bytearray(blob)
    cursor = struct.unpack_from('<I', body, 0x14)[0]
    while True:
        header = struct.unpack_from('<I', body, cursor)[0]
        cursor += 4
        kind, n = header & 0xffff, header >> 16
        if kind == 0xff:
            break
        for k in range(n):
            r = cursor + RECORD_SIZE[kind] * k
            if kind in (0x24, 0x2c):
                t1, t2 = struct.unpack_from('<2I', body, r + 4)
                clut, page = t1 >> 16, (t2 >> 16) & 0x1ff
                cx, cy = (clut & 0x3f) * 16, clut >> 6
                sx, sy, _, ch, bx = MODERN_CLUTS
                if page != MODERN_PAGE or cx != sx or not sy <= cy < sy + ch:
                    raise SystemExit(f'modern band: unexpected texture word {t1:#x} {t2:#x}')
                struct.pack_into('<I', body, r + 4, (t1 & 0xffff) | (clut - (sx - bx) // 16) << 16)
                struct.pack_into('<I', body, r + 8, t2 & ~(0x1ff << 16) | MODERN_BANK_PAGE << 16)
        cursor += n * RECORD_SIZE[kind]
    return bytes(body)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--image', default=str(ROOT / 'disc/time-to-kill.bin'), help='prepared MODE2/2352 image')
    ap.add_argument('--output', default=str(ROOT / 'build-local/ttk-sky.pack'))
    args = ap.parse_args()

    disc = Disc(args.image)
    try:
        entries = {f['path']: f for f in disc.files()}
        data = {}
        for key, (path, size) in FILES.items():
            entry = entries.get(path)
            if not entry or entry['size'] != size:
                raise SystemExit(f'{path} not found with the expected size')
            data[key] = disc.read(entry['lba'], entry['size'])
        modern = {}
        for key, (path, size) in MODERN.items():
            entry = entries.get(path)
            if not entry or entry['size'] != size:
                raise SystemExit(f'{path} not found with the expected size')
            modern[key] = disc.read(entry['lba'], entry['size'])
    finally:
        disc.close()

    out = bytearray(b'TTKSKY1\0')
    out += struct.pack('<II', LEVEL, len(SKY_IDS))
    for ident in SKY_IDS:
        blob = mesh_bytes(data['mod'], ident)
        if ident in DECK:
            blob = cloud_deck(blob)
        out += struct.pack('<II', ident, len(blob)) + blob
    out += put_cloud_page(data['a'], cloud_texture(data['b'])) + data['b']
    # D61B: TIME TO KILL's sky for Modern 4.
    out += b'TTKSKYM1' + struct.pack('<I', len(MODERN_IDS))
    for ident in MODERN_IDS:
        blob = mesh_bytes(modern['mod'], ident)
        if ident != 0x61b:
            blob = modern_band(blob)
        out += struct.pack('<II', ident, len(blob)) + blob
    rects = []
    for sx, sy, w, h, bx in (MODERN_TEXELS, MODERN_CLUTS):
        rects.append((bx, sy, w, h, vram_rect(modern['a'], modern['b'], sx, sy, w, h)))
    out += struct.pack('<I', len(rects))
    for x, y, w, h, words in rects:
        if not any(words):
            raise SystemExit('modern sky: empty texture rectangle')
        out += struct.pack('<4H', x, y, w, h) + struct.pack(f'<{w * h}H', *words)
    # D17CE2: the city horizon.
    ring, rects = city_horizon(mesh_bytes(data['mod'], 0x612))
    out += b'TTKSKYC1' + struct.pack('<I', len(ring)) + ring + struct.pack('<I', len(rects))
    for x, y, w, h, words in rects:
        out += struct.pack('<4H', x, y, w, h) + struct.pack(f'<{w * h}H', *words)
    Path(args.output).parent.mkdir(parents=True, exist_ok=True)
    Path(args.output).write_bytes(out)
    print(f'{args.output}: {len(out)} bytes, sha256 {hashlib.sha256(out).hexdigest()}')


if __name__ == '__main__':
    main()
