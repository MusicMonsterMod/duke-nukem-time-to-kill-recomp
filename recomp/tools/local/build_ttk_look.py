#!/usr/bin/env python3
"""D61B: build the hidden levels' look pack (textures for untextured models).

Some models in True Grit (4) and Modern 4 (13) load with faces whose texture
the level's set does not have: the loader leaves CLUT 0xffff on page 0x20, and
the face draws the frame buffer (True Grit's striped totem wings, Modern 4's
magenta bar fronts and crates). Their UVs are local coordinates on the missing
texture (a 32x32 box from 0,0, say). documentation/561-d61b-hidden-levels.md.

Each fix names a model, the faces to texture (in polygon-list order, textured
faces only), and a source:
  donor  the same model in a shipped level (the same vertices, measured from
         RAM): its texture block (VRAM words, read here from the donor's raw
         images) and CLUT are copied into free VRAM of the hidden level;
  own    a texture the hidden level already has (no upload);
  art    the project's own painting (recomp/assets/hidden-levels), uploaded
         and drawn through a CLUT of the level's own;
  drak   (True Grit's totem head, user 2026-11-26: texture the head like
         one of the Draks, colored to match the totem pole) the lizard guardian's own head profile
         and scales from True Grit's raw image, recolored by brightness into
         the totem's gold ramp (CLUT 0x1438), with UVs projected from the
         head's vertices (DB04MOD.BIN): side faces take the profile (snout
         forward), the top, underside and back the scales;
  skull  (TIME TO KILL's object in the shopping cart, D17CM) the project's own
         painting (recomp/assets/props) with a side view from the disc.
A level's texture VRAM is its two raw images (DBnnA.RAW at (512,0) 448x256,
DBnnB.RAW at (512,256) 512x256). Every place a block or CLUT goes was chosen
all zero in the hidden level's raw image and clear of every texture its world
and models name (D61B lab, from RAM); the builder checks the zeros again.

Output: a TTKLOOK2 pack (little endian): magic, version 2, level count; per
level: index, model-fix count, upload count; per fix: model id, vertex count,
face count, CLUT, page (5 bits), du, dv, mode (0 listed faces, 1 every
untextured face, 2 explicit UVs), then the face indices (and, mode 2, four
UVs per face); per upload:
x, y, w, h (u16) and w*h words. Retail-derived (the donor blocks): build output
only, never committed. Loaded by src/ttk/hidden_level_look.cpp.
"""
import argparse, hashlib, struct, sys
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from disc_lab import Disc  # noqa: E402

ROOT = HERE.parents[1]
ART = ROOT / 'assets/hidden-levels'
PROPS = ROOT / 'assets/props'
A_W, B_W, H = 448, 512, 256

# level -> fixes. donor: (level, x, y, w, h, clut x, y) source; place: (x, y) of
# the block, (cx, cy) of its CLUT copy; du, dv shift the local UVs onto it.
HEAD_FACES = [1, 2, 48, 49, 53, 54] + list(range(56, 70))   # model 87's head (y above -1380), untextured on the disc
# D08A51: the Holy Hand Grenade pickup (type 608, model 1129: 35 vertices, 23
# textured faces). Pig Factory (9), Modern 4 (13), the animation test (14) and
# the empty room (30) load it with every face CLUT 0xffff and local UVs on two
# 16x24 boxes (u 0-15, v 0-23), the shipped art minus each box's origin; the
# other levels keep its texture on page 0x2b (u 176-191 / 216-231, v 48-71).
# Faces 0-14 take the first box and CLUT, 15-22 the second; donor level 6:
# blocks at x 748 / 758, y 48 (4x24 words each), CLUTs 0xc7a / 0xcba at
# (928, 49) / (928, 50). The gold grenade is then the one D08A47 puts in
# Duke's hand. Places: zero in the level's raw image with a 2-texel margin, at
# y 32 or below, and zero in VRAM ten seconds into the level (D08A51 lab).
def grenade(block, clut):
    (bx, by), (cx, cy) = block, clut
    return [dict(model=1129, verts=35, faces=list(range(15)), total=23, donor=(6, 748, 48, 4, 24, 928, 49),
                 place=(bx, by), clut=(cx, cy), du=(bx % 64) * 4, dv=by % 256),
            dict(model=1129, verts=35, faces=list(range(15, 23)), total=23, donor=(6, 758, 48, 4, 24, 928, 50),
                 place=(bx + 4, by), clut=(cx, cy + 1), du=((bx + 4) % 64) * 4, dv=by % 256)]


# D63A2: the challenge stages (21-23, 25, 26) load seven weapon meshes with
# faces whose texture the stage's set lacks (CLUT 0xffff on page 0x20): they
# drew the frame buffer, flickering patches on the RPG's tube ends (model 124),
# the Crossbow (117) and the weapons of models 116, 125, 167, 195 and 974.
# Every such face (measured from RAM, every level 0-29) comes from one of three
# blocks that every campaign level has on page 0x2b (x 704), its local UVs
# that block's own minus the block's origin, the same faces on every stage:
#   A  u 92-139 v 84-91, CLUT 0x3eec: 117 (24 faces), 116 (12)
#   B  u 128-143 v 32-42, CLUT 0x3f2c: 116 (faces 37, 38), 125 (1)
#   C  u 116-139 v 60-83, CLUT 0x2a6c: 124 (2), 167 (2), 195 (1), 974 (3)
# Donor TIME TO KILL (0). Places: page 10 (y 32-71) and three CLUTs, zero
# with an 8-texel margin (CLUTs 4) in all five stages' raw images and in their
# live VRAM with every weapon drawn (D63A2 lab; stage 2 fills page 10 from y
# 128 at run time). A block goes up once; its other models take its CLUT and
# page (own). Stage 3 (23) needs A and B only.
STAGE_A, STAGE_B, STAGE_C = (648, 32), (668, 32), (648, 48)
STAGE_CLUTS = [(928, 46), (928, 58), (672, 68)]
STAGE_PAGE = 10


def stage_weapons(blocks='ABC'):
    def du(place):
        return (place[0] % 64) * 4
    def own(k):
        cx, cy = STAGE_CLUTS[k]
        return (cy << 6 | cx // 16, STAGE_PAGE)
    out = []
    if 'A' in blocks:
        out += [dict(model=116, verts=52, faces=[0, 1, 28, 29, 30, 31, 32, 33, 34, 35, 36, 39], total=67,
                     donor=(0, 727, 84, 12, 8, 704, 251), place=STAGE_A, clut=STAGE_CLUTS[0], du=du(STAGE_A), dv=STAGE_A[1]),
                dict(model=117, verts=48, faces='unresolved', total=100, own=own(0), du=du(STAGE_A), dv=STAGE_A[1])]
    if 'B' in blocks:
        out += [dict(model=116, verts=52, faces=[37, 38], total=67,
                     donor=(0, 736, 32, 4, 11, 704, 252), place=STAGE_B, clut=STAGE_CLUTS[1], du=du(STAGE_B), dv=STAGE_B[1]),
                dict(model=125, verts=46, faces='unresolved', total=53, own=own(1), du=du(STAGE_B), dv=STAGE_B[1])]
    if 'C' in blocks:
        out += [dict(model=124, verts=60, faces='unresolved', total=73,
                     donor=(0, 733, 60, 6, 24, 704, 169), place=STAGE_C, clut=STAGE_CLUTS[2], du=du(STAGE_C), dv=STAGE_C[1])]
        out += [dict(model=m, verts=v, faces='unresolved', total=t, own=own(2), du=du(STAGE_C), dv=STAGE_C[1])
                for m, v, t in ((167, 38, 38), (195, 73, 69), (974, 46, 76))]
    return out


# D17CM: the object in TIME TO KILL's shopping cart (type 223, model 518). No
# level has its texture: every face names CLUT 0xffff on every level that loads
# it (0, 3, 12), and only level 0 places it. The mesh and the UVs the disc kept
# are a human skull's: a face mirrored about its center line (u 15), a side
# view, the back, the cranium's top and base. documentation/698.
# assets/props/cart-skull.png is the project's painting, one 16-color sheet;
# its side view (u 16-47) is blank there and is made here from the skull MINER
# 69ER's dead man wears (type 755), in the sheet's bone colors. Tile: (sheet x,
# width, height, place in level 0's VRAM); all on page 28, zero with a margin in
# the raw image and in a player's session nine minutes into the level.
SKULL_TILES = {'front': (0, 16, 32, (770, 432)), 'side': (16, 32, 32, (784, 450)), 'back': (48, 16, 32, (775, 432)),
               'flank': (64, 16, 32, (794, 450)), 'cap': (80, 16, 18, (780, 432)), 'base': (96, 16, 18, (780, 452)),
               'inner': (112, 16, 8, (770, 465))}
SKULL_CLUT = (976, 424)
SKULL_FACES = (['back', 'side', 'side', 'side', 'back', 'side', 'side', 'back', 'back', 'side', 'side', 'side', 'flank',
                'inner', 'inner', 'flank', 'front', 'front', 'front', 'inner', 'inner', 'front'] + ['cap'] * 8 + ['base'] * 8)
SKULL_DONOR = (2, 576, 24, 488, 24, 24, 0x2638)   # level, page x, u, y, w, h, CLUT
SKULL_BONE = (176, 168, 134)                      # the painting's bone, 8-bit
SKULL_LIGHT = (206, 196, 160)                     # its brightest

FIXES = {
    0: [dict(model=518, verts=32, faces=list(range(38)), total=38, skull='cart-skull.png')],
    21: stage_weapons(), 22: stage_weapons(), 23: stage_weapons('AB'), 25: stage_weapons(), 26: stage_weapons(),
    9: grenade((628, 136), (816, 86)) + [
        # D66A: the valve wheel (type 1001, model 482; rooms 40 and 53): faces
        # 0-5 load CLUT 0xffff with local UVs on a missing 16x32 box, and drew
        # the frame buffer (a flickering ring of blue and pink dots behind the
        # hub). Level 0 ships the same model whole: faces 0-2 on page 0x2a
        # (u 0-23 v 104-127, CLUT 0x1d79), faces 3-5 on page 0x38 (u 128-139
        # v 160-191, CLUT 0x3838), with UVs of their own layout, so they take
        # the donor's own UVs (explicit, moved onto the copied blocks).
        dict(model=482, verts=24, faces=[0, 1, 2], total=17, donor=(0, 640, 104, 6, 24, 912, 117),
             place=(786, 140), clut=(880, 0), uvs={0: [(23, 116), (17, 127), (17, 104), (5, 104)],
                                                   1: [(23, 116), (17, 104), (5, 127), (5, 104)],
                                                   2: [(5, 104), (17, 127), (0, 116), (5, 127)]}, uv0=(0, 104)),
        dict(model=482, verts=24, faces=[3, 4, 5], total=17, donor=(0, 544, 416, 3, 32, 896, 224),
             place=(537, 132), clut=(880, 1), uvs={i: [(138, 162), (138, 189), (128, 160), (128, 191)] for i in (3, 4, 5)},
             uv0=(128, 160)),
    ],
    5: [
        # D17CH: the counter desk (type 196, model 471; rooms 8, 12, 13). On
        # OBEY OR DIE its body (faces 6-17: the sides, top and recessed panel)
        # is a plain near-black tile (page 0x3a u c0-cf v 90-9f, CLUT 0x17b8).
        # TIME TO KILL ships the same model with a textured gray tile (page
        # 0x28 u a0-af v 70-7f, CLUT 0x0339) that the room's light colors;
        # the body takes that tile, with its own UVs (the same corners, faces
        # in another order). The red strips keep the level's own texture.
        dict(model=471, verts=12, faces=list(range(6, 18)), total=18, donor=(0, 552, 112, 4, 16, 912, 12),
             place=(714, 8), clut=(816, 44), uv0=(160, 112), uvs=dict(zip(range(6, 18), [
                 [(175, 114), (160, 112), (160, 127), (160, 127)],   # 8 7 2
                 [(175, 127), (160, 112), (175, 112), (175, 112)],   # 2 5 7
                 [(160, 127), (175, 126), (175, 127), (175, 127)],   # 11 9 10
                 [(160, 127), (175, 114), (175, 126), (175, 126)],   # 11 3 9
                 [(160, 127), (160, 112), (175, 114), (175, 114)],   # 11 5 3
                 [(175, 114), (160, 127), (175, 126), (175, 126)],   # 8 2 0
                 [(175, 112), (160, 127), (160, 112), (160, 112)],   # 6 5 7
                 [(160, 127), (175, 112), (175, 127), (175, 127)],   # 5 6 4
                 [(175, 114), (160, 112), (175, 112), (175, 112)],   # 3 5 4
                 [(175, 114), (175, 112), (160, 112), (160, 112)],   # 8 6 7
                 [(175, 126), (160, 127), (175, 127), (175, 127)],   # 0 2 1
                 [(160, 112), (175, 127), (160, 127), (160, 127)],   # 5 2 11
             ]))),
    ],
    14: grenade((552, 32), (608, 32)),
    30: grenade((776, 32), (800, 32)),
    13: grenade((812, 76), (912, 32)) + [
        # The club's bar front (type 79, room 12): TIME TO KILL page 0x239 u e0-ff v 20-3f, CLUT 0xe38.
        dict(model=85, verts=8, faces=[0, 1, 2, 3], total=5, donor=(0, 632, 288, 8, 32, 896, 56),
             place=(796, 152), clut=(928, 131), du=112, dv=152),
        # Type 232 (room 13): page 0x2a u 60-7f v 68-7b (CLUT 0x2bf9) and page 0x2e u b0-c7 v 11-34 (0x2bb9).
        dict(model=528, verts=6, faces=[0], total=2, donor=(0, 664, 104, 8, 20, 912, 175),
             place=(796, 188), clut=(928, 134), du=112, dv=188),
        dict(model=528, verts=6, faces=[1], total=2, donor=(0, 940, 17, 6, 36, 912, 174),
             place=(840, 392), clut=(912, 146), du=32, dv=136),
        # Types 472/594 (rooms 6, 8): page 0x2b u 68-85 v 0-17, CLUT 0x322c.
        dict(model=872, verts=8, faces=[0, 1, 2, 3, 4, 5], total=6, donor=(0, 730, 0, 8, 24, 704, 200),
             place=(900, 228), clut=(928, 149), du=16, dv=228),
        # Room 15's crates (types 596, 602; no shipped twin): the level's own crate (type 20).
        dict(model=1103, verts=8, faces=[0, 1, 2, 3, 4], total=5, own=(0x16fb, 0x38), du=0x80, dv=0),
        dict(model=1109, verts=14, faces=[0, 1, 2, 3, 4, 5, 11], total=13, own=(0x16fb, 0x38), du=0x80, dv=0),
    ],
    4: [
        # The totem poles' head (type 81, room 25): a Drak's face in the totem's gold.
        dict(model=87, verts=81, faces=HEAD_FACES, total=106, drak=0x1438, place=(912, 72)),
        # The totem poles' wings (no shipped twin): our painting, the totem's CLUT 0x1438.
        dict(model=87, verts=81, faces='unresolved', total=106, art=('true-grit-totem-wing.png', 24, 32, 0x1438),
             place=(664, 64), du=96, dv=64),
    ],
}


# The guardian's head textures in True Grit (page 0x2c, x 768): the profile
# (CLUT 0x2171, u 64-95 v 160-175) and the scales (CLUT 0x2271, u 72-95 v 216-231).
DRAK_PROFILE = (768, 64, 160, 32, 16, 0x2171)
DRAK_SCALES = (768, 72, 216, 24, 16, 0x2271)
MODEL_TABLE = 2048 * 4
RECORD = {0x20: 8, 0x28: 8, 0x30: 12, 0x38: 12, 0x24: 16, 0x2c: 16, 0x34: 20, 0x3c: 20}


def model_mesh(mod, ident, uvs=None):
    """Vertices and textured faces (type, vertex indices) of a model in a level's model file; uvs takes four (u, v) a face."""
    offset = struct.unpack_from('<I', mod, 4 * ident)[0]
    if offset == 0xffffffff:
        raise SystemExit(f'model {ident} missing')
    m = MODEL_TABLE + offset
    count = mod[m + 6]
    vp, fp = (struct.unpack_from('<I', mod, m + k)[0] for k in (0x10, 0x14))
    verts = [struct.unpack_from('<3h', mod, m + vp + 8 * i) for i in range(count)]
    faces, cur = [], m + fp
    while True:
        header = struct.unpack_from('<I', mod, cur)[0]
        cur += 4
        kind, n = header & 0xffff, header >> 16
        if kind == 0xff:
            return verts, faces
        if kind not in RECORD:
            raise SystemExit(f'model {ident}: unknown polygon group {header:#x}')
        for k in range(n):
            if kind in (0x24, 0x2c):
                w = struct.unpack_from('<I', mod, cur + RECORD[kind] * k)[0]
                faces.append((kind, [(w >> (8 * j)) & 0xff for j in range(4 if kind == 0x2c else 3)]))
                if uvs is not None:
                    t = struct.unpack_from('<6H', mod, cur + RECORD[kind] * k + 4)
                    uvs.append([(c & 0xff, c >> 8) for c in (t[0], t[2], t[4], t[5])])
        cur += n * RECORD[kind]


def texels(vram, x0, u0, v0, w, h, clut):
    """Colors (15-bit) of a 4-bit texture box through its CLUT."""
    cx, cy = (clut & 0x3f) * 16, clut >> 6
    out = []
    for v in range(v0, v0 + h):
        for u in range(u0, u0 + w):
            i = (vram.px(x0 + u // 4, v) >> (4 * (u & 3))) & 0xf
            out.append(vram.px(cx + i, cy))
    return out


def luma(c):
    return 0.299 * (c & 31) + 0.587 * ((c >> 5) & 31) + 0.114 * ((c >> 10) & 31)


def drak_block(vram, ramp_clut):
    """The head block, 32x32 4-bit (8x32 words): profile on top, scales below, in the ramp's order."""
    cx, cy = (ramp_clut & 0x3f) * 16, ramp_clut >> 6
    ramp = [luma(vram.px(cx + i, cy)) for i in range(16)]
    usable = [i for i in range(16) if vram.px(cx + i, cy)]   # color 0 is transparent
    profile = texels(vram, *DRAK_PROFILE)
    x0, u0, v0, w, h, clut = DRAK_SCALES
    scales = texels(vram, x0, u0, v0, w, h, clut)
    scales = [scales[(i // 32) * w + (i % 32) % w] for i in range(32 * h)]   # 24 wide, repeated to 32
    out = []
    for part in (profile, scales):
        ls = [luma(c) for c in part]
        lo, hi = min(ls), max(ls)
        rlo, rhi = min(ramp[i] for i in usable), max(ramp[i] for i in usable)
        for l in ls:
            t = rlo + (l - lo) / max(hi - lo, 1e-6) * (rhi - rlo)
            out.append(min(usable, key=lambda i: abs(ramp[i] - t)))
    return [sum(out[y * 32 + 4 * i + k] << (4 * k) for k in range(4)) for y in range(32) for i in range(8)]


def head_uvs(verts, faces, indices, u0, v0):
    """Projected UVs per face: sides the profile (rows 0-15), the rest the scales (rows 16-31)."""
    head = {j for i in indices for j in faces[i][1]}
    xs, ys, zs = ([verts[j][k] for j in head] for k in range(3))
    span = lambda a, lo, hi, n: round((a - lo) / max(hi - lo, 1) * n)
    out = {}
    for i in indices:
        kind, idx = faces[i]
        a, b, c = (verts[j] for j in idx[:3])
        nx = (b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1])
        ny = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2])
        nz = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        uvs = []
        for j in idx:
            x, y, z = verts[j]
            if abs(nz) >= max(abs(nx), abs(ny)):        # a side: the profile, snout at the head's front (-x)
                u, v = span(x, min(xs), max(xs), 31), span(y, min(ys), max(ys), 15)
            elif abs(ny) >= abs(nx):                    # top or underside: scales across x and z
                u, v = span(x, min(xs), max(xs), 31), 16 + span(z, min(zs), max(zs), 15)
            else:                                       # the back: scales across z and y
                u, v = span(z, min(zs), max(zs), 31), 16 + span(y, min(ys), max(ys), 15)
            uvs.append((v0 + v) << 8 | (u0 + u))
        while len(uvs) < 4:
            uvs.append(0)
        out[i] = uvs
    return out


def fill_background(px, w, h, dark=60):
    """The dark background joined to the picture's border takes the nearest painted texel."""
    todo = [(x, y) for y in range(h) for x in range(w)
            if (x in (0, w - 1) or y in (0, h - 1)) and sum(px[y * w + x]) < dark]
    back = set(todo)
    while todo:
        x, y = todo.pop()
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= a < w and 0 <= b < h and (a, b) not in back and sum(px[b * w + a]) < dark:
                back.add((a, b))
                todo.append((a, b))
    painted = [(x, y) for y in range(h) for x in range(w) if (x, y) not in back]
    if not painted:
        raise SystemExit('the skull donor is empty')
    out = list(px)
    for x, y in back:
        a, b = min(painted, key=lambda p: (p[0] - x) ** 2 + (p[1] - y) ** 2)
        out[y * w + x] = px[b * w + a]
    return out


def skull_side(vram, palette):
    """D17CM: the side view, 32x32 palette indices: the donor turned to face u 31, in the sheet's bone."""
    _, x0, u0, v0, w, h, clut = SKULL_DONOR
    px = [tuple((c >> s & 31) * 8 for s in (0, 5, 10)) for c in texels(vram, x0, u0, v0, w, h, clut)]
    px = fill_background(px, w, h)
    big = [px[(2 * y + 1) * h // 64 * w + w - 1 - (2 * x + 1) * w // 64] for y in range(32) for x in range(32)]
    gain = [0.98 * SKULL_BONE[k] * len(big) / sum(c[k] for c in big) for k in range(3)]
    out = []
    for c in big:
        c = [v * g for v, g in zip(c, gain)]
        c = [min(v, m + (v - m) * 0.12) for v, m in zip(c, SKULL_LIGHT)]
        out.append(min(range(1, 16), key=lambda i: sum((a - b) ** 2 for a, b in zip(c, palette[i]))))
    return out


def skull_sheet(name):
    """The painting's 128x32 indices and its 16 colors (8-bit; index 0 is unused)."""
    img = Image.open(PROPS / name)
    if img.mode != 'P' or img.size != (128, 32):
        raise SystemExit(f'{name}: expected a 128x32 indexed image')
    px, pal = list(img.getdata()), img.getpalette()
    if max(px) > 15 or len(pal) < 48:
        raise SystemExit(f'{name}: expected 16 colors')
    return px, [tuple(pal[3 * i:3 * i + 3]) for i in range(16)]


def skull_uvs(faces):
    """The disc's own local UVs, moved onto each face's tile (kept inside it)."""
    out = {}
    for i, (tile, uv) in enumerate(zip(SKULL_FACES, faces)):
        _, w, h, (x, y) = SKULL_TILES[tile]
        out[i] = [(y % 256 + min(v, h - 1)) << 8 | ((x % 64) * 4 + min(u, w - 1)) for u, v in uv]
    return out


def raw_path(level, part):
    return f'/D{level // 10}/DB{level:02d}/DB{level:02d}{part}.RAW;1'


class Vram:
    def __init__(self, a, b):
        if len(a) != A_W * H * 2 or len(b) != B_W * H * 2:
            raise SystemExit('unexpected raw image size')
        self.a, self.b = a, b

    def px(self, x, y):
        if 512 <= x < 512 + A_W and 0 <= y < H:
            return struct.unpack_from('<H', self.a, (y * A_W + x - 512) * 2)[0]
        if 512 <= x < 1024 and H <= y < 2 * H:
            return struct.unpack_from('<H', self.b, ((y - H) * B_W + x - 512) * 2)[0]
        raise SystemExit(f'({x},{y}) is outside the level images')

    def rect(self, x, y, w, h):
        return [self.px(x + i, y + j) for j in range(h) for i in range(w)]


def art_words(name, w, h):
    """Our indexed painting as 4-bit VRAM words (four texels a word, low nibble first)."""
    img = Image.open(ART / name)
    if img.mode != 'P' or img.size != (4 * w, h):
        raise SystemExit(f'{name}: expected a {4 * w}x{h} indexed image')
    px = list(img.getdata())
    if max(px) > 15:
        raise SystemExit(f'{name}: more than 16 colors')
    return [sum(px[y * 4 * w + 4 * i + k] << (4 * k) for k in range(4)) for y in range(h) for i in range(w)]


def page5(x, y):
    return (x // 64) | (y // 256) << 4


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--image', default=str(ROOT / 'disc/time-to-kill.bin'), help='prepared MODE2/2352 image')
    ap.add_argument('--output', default=str(ROOT / 'build-local/ttk-look.pack'))
    args = ap.parse_args()

    levels = set(FIXES) | {f['donor'][0] for fixes in FIXES.values() for f in fixes if 'donor' in f} | {SKULL_DONOR[0]}
    disc = Disc(args.image)
    try:
        files = {f['path']: f for f in disc.files()}
        def read(path):
            e = files.get(path)
            if not e:
                raise SystemExit(f'{path} not found')
            return disc.read(e['lba'], e['size'])
        vram = {lv: Vram(read(raw_path(lv, 'A')), read(raw_path(lv, 'B'))) for lv in levels}
        mods = {lv: read(f'/D0/DB{lv:02d}/DB{lv:02d}MOD.BIN;1') for lv in (0, 4)}
    finally:
        disc.close()

    out = bytearray(b'TTKLOOK2') + struct.pack('<II', 2, len(FIXES))
    for level, fixes in sorted(FIXES.items()):
        own = vram[level]
        entries, uploads = [], []
        def put(x, y, w, h, words):
            if any(own.rect(x, y, w, h)):
                raise SystemExit(f'level {level}: ({x},{y}) {w}x{h} is not free')
            if x % 64 + w > 64:
                raise SystemExit(f'level {level}: ({x},{y}) crosses a texture page')
            for ux, uy, uw, uh, _ in uploads:
                if x < ux + uw and ux < x + w and y < uy + uh and uy < y + h:
                    raise SystemExit(f'level {level}: ({x},{y}) {w}x{h} overlaps ({ux},{uy}) {uw}x{uh}')
            uploads.append((x, y, w, h, words))
        for f in fixes:
            if 'donor' in f:
                dl, dx, dy, w, h, dcx, dcy = f['donor']
                block, clut = vram[dl].rect(dx, dy, w, h), vram[dl].rect(dcx, dcy, 16, 1)
                if not any(block) or not any(clut):
                    raise SystemExit(f'model {f["model"]}: empty donor texture')
                (px, py), (cx, cy) = f['place'], f['clut']
                put(px, py, w, h, block)
                put(cx, cy, 16, 1, clut)
                clut_id, page = cy << 6 | cx // 16, page5(px, py)
                if 'uvs' in f:   # D66A: the donor's own UVs, moved onto the copied block (4-bit pages)
                    u0, v0 = f['uv0']
                    pu, pv = (px % 64) * 4, py % 256
                    uvs = {i: [((v - v0 + pv) << 8) | (u - u0 + pu) for u, v in f['uvs'][i]] for i in f['faces']}
                    entries.append((f['model'], f['verts'], f['total'], clut_id, page, 0, 0, 2, f['faces'], uvs))
                    continue
            elif 'drak' in f:
                px, py = f['place']
                put(px, py, 8, 32, drak_block(own, f['drak']))
                clut_id, page = f['drak'], page5(px, py)
                verts, faces = model_mesh(mods[level], f['model'])
                if len(verts) != f['verts'] or len(faces) != f['total']:
                    raise SystemExit(f'model {f["model"]}: unexpected mesh')
                uvs = head_uvs(verts, faces, f['faces'], (px % 64) * 4, py % 256)
                entries.append((f['model'], f['verts'], f['total'], clut_id, page, 0, 0, 2, f['faces'], uvs))
                continue
            elif 'skull' in f:   # D17CM
                uv = []
                verts, faces = model_mesh(mods[level], f['model'], uv)
                if len(verts) != f['verts'] or len(faces) != f['total']:
                    raise SystemExit(f'model {f["model"]}: unexpected mesh')
                sheet, palette = skull_sheet(f['skull'])
                side = skull_side(vram[SKULL_DONOR[0]], palette)
                for name, (sx, w, h, (px, py)) in SKULL_TILES.items():
                    tile = side if name == 'side' else [sheet[y * 128 + sx + x] for y in range(h) for x in range(w)]
                    if not all(tile):
                        raise SystemExit(f'{f["skull"]}: a hole in the {name} tile')
                    put(px, py, w // 4, h, [sum(tile[i + k] << (4 * k) for k in range(4)) for i in range(0, w * h, 4)])
                put(*SKULL_CLUT, 16, 1, [0x8000 | sum((c * 31 + 127) // 255 << (5 * k) for k, c in enumerate(rgb)) for rgb in palette])
                px, py = SKULL_TILES['front'][3]
                entries.append((f['model'], f['verts'], f['total'], SKULL_CLUT[1] << 6 | SKULL_CLUT[0] // 16, page5(px, py), 0, 0, 2,
                                f['faces'], skull_uvs(uv)))
                continue
            elif 'own' in f:
                clut_id, page = f['own'][0], f['own'][1] & 0x1f
            else:
                name, w, h, clut_id = f['art']
                px, py = f['place']
                put(px, py, w, h, art_words(name, w, h))
                page = page5(px, py)
            faces = f['faces']
            flag = 0
            if faces == 'unresolved':
                faces, flag = [], 1   # every face that names CLUT 0xffff
            entries.append((f['model'], f['verts'], f['total'], clut_id, page, f['du'], f['dv'], flag, faces, None))
        out += struct.pack('<III', level, len(entries), len(uploads))
        for model, verts, total, clut_id, page, du, dv, flag, faces, uvs in entries:
            out += struct.pack('<HHHHBBBBI', model, verts, total, clut_id, page, du, dv, flag, len(faces))
            out += struct.pack(f'<{len(faces)}H', *faces)
            if flag == 2:   # explicit UVs, four per face
                for i in faces:
                    out += struct.pack('<4H', *uvs[i])
        for x, y, w, h, words in uploads:
            out += struct.pack('<4H', x, y, w, h) + struct.pack(f'<{w * h}H', *words)
        print(f'level {level}: {len(entries)} model fixes, {len(uploads)} uploads')
    Path(args.output).parent.mkdir(parents=True, exist_ok=True)
    Path(args.output).write_bytes(out)
    print(f'{args.output}: {len(out)} bytes, sha256 {hashlib.sha256(out).hexdigest()}')


if __name__ == '__main__':
    main()
