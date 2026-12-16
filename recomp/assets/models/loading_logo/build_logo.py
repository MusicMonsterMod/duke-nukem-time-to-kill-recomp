#!/usr/bin/env python3
"""D17U2: the loading screen's radiation logo, an original mesh and atlas.

A closed steel coin, the same on both faces: a raised beveled lip and
chamfered edge, a recessed field, and the radiation trefoil (three blades and a
hub) raised from it with sloped walls. Built as a heightfield on a polar grid
(24 sectors of 15 degrees), so every wall closes against its neighbor and the
mesh is watertight. Style: note 265 (coarse silhouette, flat faces, nearest sampling); the
material is the D17U2 skin lab's machined steel (mid-90s PC texture style).

Units are the original's model units (the original logo is about 500 across
its radius, drawn at a distance of 3072 with a screen distance of 386).
x right, y up, z toward the viewer (the front face is +z).

Writes:
  src/ttk/loading_logo_mesh.h      triangles, regions, atlas (BGRA words)
  assets/models/loading_logo/logo-atlas.png   the painted atlas (with --paint)
  assets/models/loading_logo/mesh-stats.json

Run from the repository root:  python3 recomp/assets/models/loading_logo/build_logo.py
(--paint repaints logo-atlas.png first; without it the stored atlas is used)
"""
import json, math, sys
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent
RECOMP = HERE.parents[2]
HEADER = RECOMP / 'src/ttk/loading_logo_mesh.h'

N = 24                       # sectors
STEP = 2 * math.pi / N
INSET = 10.0                 # top edges step in this far where the neighbor is lower (sloped walls)
# rings: (inner radius, outer radius, name)
RINGS = [(0, 70, 'hub'), (70, 110, 'groove'), (110, 390, 'blades'), (390, 420, 'groove'),
         (420, 462, 'lip'), (462, 500, 'chamfer')]
R_EDGE, Z_EDGE = 500.0, 70.0  # the outer band: radius and half thickness
H_HIGH, H_BLADE, H_LOW, H_LIP = 96.0, 92.0, 62.0, 100.0
# Duke's nuke symbol is the radiation trefoil inverted: one blade straight up,
# two down (the Duke Nukem 3D screens and logo, the Duke Nukem Forever icon),
# not the hazard sign's two up and one down. Blades centered at 90, 210 and
# 330 degrees (x right, y up), 60 degrees wide.
BLADE_STARTS = (60, 180, 300)
BLADE_SECTORS = {j for c in BLADE_STARTS for j in range(c // 15, c // 15 + 4)}


def height(i, j):
    name = RINGS[i][2]
    j %= N
    if name == 'hub': return H_HIGH
    if name == 'blades': return H_BLADE if j in BLADE_SECTORS else H_LOW
    if name == 'lip': return H_LIP
    if name == 'groove': return H_LOW
    return None   # chamfer: sloped, handled apart


# ---- atlas -----------------------------------------------------------------
# Machined steel (chosen in the D17U2 skin lab): painted large with photo-like
# grain, scratches, pits and grime, the bevel, keyline and crevice shadow baked
# in, then reduced to 64 texels across the face and a 64-color palette with
# error diffusion, the way mid-90s PC art was made. Layout (texels):
#   face  0,0 64x64     both faces, planar (x, y); the back reads as the front
#   wall  0,64 192x4    round the circumference, top lit to floor
#   cham  0,68 192x4    the chamfer, lip to band
#   band  0,72 192x8    the outer band, front to back
FACE = 64
AW, AH = FACE * 3, FACE + FACE // 4
REG = {'plate': (0, 0, FACE, FACE), 'recess': (0, 0, FACE, FACE), 'wall': (0, FACE, AW, FACE // 16),
       'band': (0, FACE + FACE // 8, AW, FACE // 8), 'chamfer': (0, FACE + FACE // 16, AW, FACE // 16)}
S = 1024                      # face, painted
EW, EH = 3072, 256            # edge strip, painted
PAINT = '--paint' in sys.argv
if PAINT:
    import numpy as np
    rng = np.random.default_rng(1996)
    rng_grain = np.random.default_rng(64)


def up(a, shape):
    return np.asarray(Image.fromarray(a.astype(np.float32), 'F').resize((shape[1], shape[0]), Image.BICUBIC))


def fbm(shape, base=4, octaves=7, persist=0.55, aniso=(1, 1)):
    out = np.zeros(shape, np.float32); amp = 1.0; tot = 0
    for o in range(octaves):
        n = base * 2 ** o
        gy, gx = max(2, int(n / aniso[0])), max(2, int(n / aniso[1]))
        if gy > shape[0] or gx > shape[1]: break
        out += amp * up(rng.standard_normal((gy, gx)), shape); tot += amp; amp *= persist
    out /= tot
    return out / (out.std() + 1e-6)


def _box(a, k, axis):
    p = np.pad(a, [(k, k) if i == axis else (0, 0) for i in range(2)], mode='edge')
    c = np.cumsum(p, axis=axis, dtype=np.float64)
    c = np.concatenate([np.zeros_like(np.take(c, [0], axis)), c], axis)
    n = a.shape[axis]
    return ((np.take(c, range(2 * k + 1, 2 * k + 1 + n), axis) - np.take(c, range(0, n), axis)) / (2 * k + 1)).astype(np.float32)


def blur(a, r):   # three box passes, about a Gaussian of radius r
    k = max(1, int(round(r * 0.8)))
    a = a.astype(np.float32)
    for _ in range(3): a = _box(_box(a, k, 0), k, 1)
    return a


def mix(a, b, t): t = np.clip(t, 0, 1)[..., None]; return a * (1 - t) + b * t
def col(c): return np.array(c, np.float32) / 255.0
def fill(shape, c): return np.broadcast_to(col(c), shape + (3,)).copy()


def scratches(img, n, length, colors, mask=None, spun=False):
    hh, ww = img.shape[:2]
    for _ in range(n):
        c = col(colors[rng.integers(len(colors))])
        y, x = rng.uniform(0, hh), rng.uniform(0, ww)
        ang = rng.uniform(0, np.pi); L = rng.uniform(length * 0.3, length)
        if spun:   # along the circle through it, as on a lathe
            r0 = math.hypot(x - ww / 2, y - hh / 2); a0 = math.atan2(y - hh / 2, x - ww / 2)
            pts = [(ww / 2 + r0 * math.cos(a0 + t / max(r0, 1)), hh / 2 + r0 * math.sin(a0 + t / max(r0, 1))) for t in np.arange(0, L, 0.7)]
        else:
            pts = [(x + t * math.cos(ang), y + t * math.sin(ang)) for t in np.arange(0, L, 0.7)]
        for px, py in pts:
            ix, iy = int(px) % ww, int(py)
            if 0 <= iy < hh and (mask is None or mask[iy, ix]): img[iy, ix] = img[iy, ix] * 0.4 + c * 0.6


def paint():
    # the face's own rings and sectors (model units, y up), as the mesh has them
    ys, xs = np.mgrid[0:S, 0:S]
    X = (xs + 0.5) / S * 1000 - 500; Y = 500 - (ys + 0.5) / S * 1000
    R = np.hypot(X, Y); A = np.mod(np.arctan2(Y, X), 2 * np.pi)
    blade = np.zeros((S, S), bool)
    for c in BLADE_STARTS:
        a0, a1 = math.radians(c), math.radians(c + 60)
        edge_d = np.minimum(R * np.sin(np.clip(A - a0, 0, np.pi / 2)), R * np.sin(np.clip(a1 - A, 0, np.pi / 2)))
        blade |= (A >= a0) & (A <= a1) & (edge_d > INSET) & (R > 110 + INSET) & (R < 390 - INSET)
    raised = blade | (R < 70 - INSET) | ((R > 420 + INSET) & (R < 462))
    H = np.where(raised, 1.0, 0.0) + np.where(R >= 462, 0.6, 0)
    gy, gx = np.gradient(blur(H * 1.0, 6))
    light = np.clip(-gx * 0.7 + gy * 0.7, -1, 1) * 9     # upper-left light on the bevels
    ao = np.clip(blur(H, 18) - H, 0, 1)                  # crevice shadow by the walls
    wear = np.clip(H - blur(H, 4), 0, 1)                 # bright worn top edges
    key = np.clip(1 - np.abs(blur(raised * 1.0, 2.0) - 0.5) * 4, 0, 1)   # dark keyline round every part
    # raised parts: spun stainless; the field: oily gunmetal
    face = fill((S, S), (150, 148, 146))
    g = fbm((512, 2048), base=6, aniso=(1, 24))
    grain = g[np.clip(R / 500 * 511, 0, 511).astype(int), (A / (2 * np.pi) * 2047).astype(int)] * 0.07
    face += grain[..., None] + (fbm((S, S), 3) * 0.05)[..., None]
    face = mix(face, col((70, 62, 50)), np.clip(fbm((S, S), 5) - 0.6, 0, 2) * 0.35)
    rec = fill((S, S), (50, 52, 56)) + (fbm((S, S), 24, 5) * 0.035)[..., None] + (fbm((S, S), 4) * 0.03)[..., None]
    rec = mix(rec, col((24, 22, 22)), np.clip(fbm((S, S), 6) - 0.4, 0, 2) * 0.5)
    face = np.where(raised[..., None], face, rec)
    scratches(face, 900, 60, [(220, 218, 214), (230, 228, 224), (80, 78, 76)], raised, spun=True)
    scratches(face, 250, 30, [(210, 206, 200), (30, 30, 32)], raised)
    for _ in range(400):   # pits with a lit rim
        y, x = rng.integers(2, S - 3, 2)
        if raised[y, x]: face[y:y + 2, x:x + 2] = col((60, 58, 56)); face[y + 2, x:x + 2] = col((200, 198, 194))
    face *= (1 - 0.55 * key)[..., None]
    face *= (1 - 0.75 * ao)[..., None]
    face *= (1 + 0.55 * light)[..., None]
    face = mix(face, face * 0.3 + col((236, 234, 228)) * 0.7, wear * 0.8)
    # edge strip: walls (top lit), chamfer (polished), band (brushed, a highlight, two grooves)
    ey = np.mgrid[0:EH, 0:EW][0]
    T = (ey + 0.5) / EH
    wall, cham, band = T < 0.25, (T >= 0.25) & (T < 0.5), T >= 0.5
    tw, tc, tb = T / 0.25, (T - 0.25) / 0.25, (T - 0.5) / 0.5
    edge = fill((EH, EW), (120, 118, 116))
    gu = fbm((EH, EW), 6, aniso=(1, 40))
    edge += (gu * 0.06)[..., None]
    edge = np.where(wall[..., None], mix(col((210, 206, 200)), col((30, 30, 32)), tw ** 0.8) + (gu * 0.04)[..., None], edge)
    edge = np.where(cham[..., None], mix(col((232, 230, 226)), col((120, 118, 116)), tc) + (gu * 0.05)[..., None], edge)
    bandc = mix(col((70, 70, 74)), col((206, 204, 200)), np.exp(-((tb - 0.38) / 0.12) ** 2)) + (gu * 0.07)[..., None]
    bandc = np.where(((np.abs(tb - 0.12) < 0.03) | (np.abs(tb - 0.88) < 0.03))[..., None], bandc * 0.45, bandc)
    edge = np.where(band[..., None], bandc, edge)
    scratches(edge, 900, 50, [(230, 228, 224), (40, 40, 42)])

    def grainy(a, size):   # resample, then scan grain at the final texel size
        im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).resize(size, Image.LANCZOS)
        g = np.asarray(im).astype(np.float32) + rng_grain.normal(0, 7, (size[1], size[0], 1))
        return Image.fromarray(np.clip(g, 0, 255).astype(np.uint8))
    both = Image.new('RGB', (AW, AH))
    both.paste(grainy(face, (FACE, FACE)), (0, 0)); both.paste(grainy(edge, (AW, FACE // 4)), (0, FACE))
    return both.quantize(64, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG).convert('RGB')


# ---- geometry --------------------------------------------------------------
def polar(r, a): return (r * math.cos(a), r * math.sin(a))


def corner(i, j, side_r, side_a):
    """Top corner of cell (ring i, sector j): side_r 0 inner / 1 outer edge,
    side_a 0 start / 1 end angle. Steps in where the neighbor is lower."""
    h = height(i, j)
    r = RINGS[i][side_r]
    if h is not None:
        if side_r == 0 and i > 0 and height(i - 1, j) is not None and height(i - 1, j) < h: r += INSET
        if side_r == 1 and i + 1 < len(RINGS) and height(i + 1, j) is not None and height(i + 1, j) < h: r -= INSET
    a = (j + side_a) * STEP
    x, y = polar(r, a)
    if h is not None and r > 0:
        nb = height(i, j - 1) if side_a == 0 else height(i, j + 1)
        if nb is not None and nb < h:
            t = (-math.sin(a), math.cos(a)) if side_a == 0 else (math.sin(a), -math.cos(a))
            x += INSET * t[0]; y += INSET * t[1]
    return (x, y, h)


tris = []   # (v0, v1, v2, region, kind) with v = (x, y, z, u, v)


def sub(a, b): return [a[k] - b[k] for k in range(3)]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def dot(a, b): return sum(a[k] * b[k] for k in range(3))


def add_tri(p, region, uv, want):
    """p: three xyz; uv: three (u, v); want: a direction the normal must face."""
    n = cross(sub(p[1], p[0]), sub(p[2], p[0]))
    if dot(n, want) < 0: p = [p[0], p[2], p[1]]; uv = [uv[0], uv[2], uv[1]]
    if dot(n, n) < 1e-6: return
    tris.append(([(*p[k], *uv[k]) for k in range(3)], region))


def add_quad(p, region, uv, want):
    add_tri([p[0], p[1], p[2]], region, [uv[0], uv[1], uv[2]], want)
    add_tri([p[0], p[2], p[3]], region, [uv[0], uv[2], uv[3]], want)


# The geometry passes provisional UVs along; assign_uvs below sets the final ones.
def planar(region, x, y):
    rx, ry, rw, rh = REG[region]
    return (rx + (x + 500.0) / 1000.0 * rw, ry + (500.0 - y) / 1000.0 * rh)


def strip(region, f_along, f_across):
    rx, ry, rw, rh = REG[region]
    return (rx + f_along * rw, ry + f_across * rh)


UP = (0, 0, 1)
# tops
for i, (r0, r1, name) in enumerate(RINGS):
    for j in range(N):
        if name == 'chamfer':
            a0, a1 = j * STEP, (j + 1) * STEP
            p = [(*polar(r0, a0), H_LIP), (*polar(r0, a1), H_LIP), (*polar(r1, a1), Z_EDGE), (*polar(r1, a0), Z_EDGE)]
            f0, f1 = (j % 4) / 4.0, (j % 4 + 1) / 4.0
            uv = [strip('chamfer', f0, 0.02), strip('chamfer', f1, 0.02), strip('chamfer', f1, 0.98), strip('chamfer', f0, 0.98)]
            mid = (math.cos(a0 + STEP / 2), math.sin(a0 + STEP / 2), 1.0)
            add_quad(p, 'chamfer', uv, mid)
            continue
        h = height(i, j)
        region = 'recess' if h == H_LOW else 'plate'
        if r0 == 0:
            p = [(0.0, 0.0, h), corner(i, j, 1, 0), corner(i, j, 1, 1)]
            add_tri(p, region, [planar(region, q[0], q[1]) for q in p], UP)
        else:
            p = [corner(i, j, 0, 0), corner(i, j, 0, 1), corner(i, j, 1, 1), corner(i, j, 1, 0)]
            add_quad(p, region, [planar(region, q[0], q[1]) for q in p], UP)


def wall(hi, lo, outward):
    """hi, lo: two top corners each along the shared edge (same order)."""
    length = math.dist(hi[0][:2], hi[1][:2])
    u1 = min(1.0, length / 31.0 / REG['wall'][2])
    p = [hi[0], hi[1], lo[1], lo[0]]
    uv = [strip('wall', 0, 0.02), strip('wall', u1, 0.02), strip('wall', u1, 0.98), strip('wall', 0, 0.98)]
    add_quad(p, 'wall', uv, (outward[0], outward[1], 0.0))


# walls between rings (circumferential)
for i in range(len(RINGS) - 1):
    for j in range(N):
        ha, hb = height(i, j), height(i + 1, j)
        if ha is None or hb is None or ha == hb: continue
        a_mid = (j + 0.5) * STEP
        out = (math.cos(a_mid), math.sin(a_mid))
        if i == 0:
            e_in = [corner(i, j, 1, 0), corner(i, j, 1, 1)]
        else:
            e_in = [corner(i, j, 1, 0), corner(i, j, 1, 1)]
        e_out = [corner(i + 1, j, 0, 0), corner(i + 1, j, 0, 1)]
        if ha > hb: wall(e_in, e_out, out)
        else: wall(e_out, e_in, (-out[0], -out[1]))
# walls between sectors (radial)
for i, (r0, r1, name) in enumerate(RINGS):
    if name in ('chamfer', 'hub'): continue
    for j in range(N):
        ha, hb = height(i, j), height(i, j + 1)
        if ha == hb: continue
        a = (j + 1) * STEP
        t = (-math.sin(a), math.cos(a))   # toward sector j + 1
        e_a = [corner(i, j, 0, 1), corner(i, j, 1, 1)]
        e_b = [corner(i, (j + 1) % N, 0, 0), corner(i, (j + 1) % N, 1, 0)]
        if ha > hb: wall(e_a, e_b, t)
        else: wall(e_b, e_a, (-t[0], -t[1]))

front = list(tris)
tris.clear()
# the back face: the front mirrored through z = 0 (wound the other way)
for vs, region in front:
    m = [(x, y, -z, u, v) for (x, y, z, u, v) in vs]
    tris.append(([m[0], m[2], m[1]], region))
tris[:0] = front
# the outer band
for j in range(N):
    a0, a1 = j * STEP, (j + 1) * STEP
    p = [(*polar(R_EDGE, a0), Z_EDGE), (*polar(R_EDGE, a1), Z_EDGE), (*polar(R_EDGE, a1), -Z_EDGE), (*polar(R_EDGE, a0), -Z_EDGE)]
    f0, f1 = (j % 4) / 4.0, (j % 4 + 1) / 4.0
    uv = [strip('band', f0, 0.02), strip('band', f1, 0.02), strip('band', f1, 0.98), strip('band', f0, 0.98)]
    add_quad(p, 'band', uv, (math.cos(a0 + STEP / 2), math.sin(a0 + STEP / 2), 0.0))


# ---- UVs (texels) ------------------------------------------------------------
def assign_uvs(vs, region):
    """Faces planar (the back mirrored so it reads as the front); walls, chamfer
    and band round the circumference of the edge strip."""
    if region in ('plate', 'recess'):
        cz = sum(v[2] for v in vs) / 3
        return [(x, y, z, ((500 - x) if cz < 0 else (x + 500)) / 1000 * FACE, (500 - y) / 1000 * FACE) for (x, y, z, _, _) in vs]
    rx, ry, rw, rh = REG[region]
    ang = [(math.atan2(v[1], v[0]) / (2 * math.pi)) % 1.0 for v in vs]
    if max(ang) - min(ang) > 0.5: ang = [a + 1 if a < 0.5 else a for a in ang]
    rad = [math.hypot(v[0], v[1]) for v in vs]
    radial = (max(ang) - min(ang)) * 2 * math.pi * 500 < max(rad) - min(rad)   # a wall between sectors
    out = []
    for (x, y, z, _, _), a, r in zip(vs, ang, rad):
        if region == 'wall': t = (H_LIP - abs(z)) / (H_LIP - H_LOW)
        elif region == 'chamfer': t = (r - RINGS[-1][0]) / (R_EDGE - RINGS[-1][0])
        else: t = (Z_EDGE - z) / (2 * Z_EDGE)
        u = r / (2 * math.pi * R_EDGE) if region == 'wall' and radial else a
        out.append((x, y, z, rx + u * rw, ry + min(max(t, 0.02), 0.98) * rh))
    return out


tris = [(assign_uvs(vs, region), region) for vs, region in tris]


# ---- checks ----------------------------------------------------------------
def key(v): return (round(v[0], 3), round(v[1], 3), round(v[2], 3))


edges = {}
for vs, _ in tris:
    for k in range(3):
        a, b = key(vs[k]), key(vs[(k + 1) % 3])
        edges[(a, b)] = edges.get((a, b), 0) + 1
open_edges = sum(1 for (a, b), n in edges.items() if edges.get((b, a), 0) != n)
# signed volume (positive: outward winding)
vol = sum(dot(vs[0][:3], cross(vs[1][:3], vs[2][:3])) for vs, _ in tris) / 6.0

# ---- output ----------------------------------------------------------------
# The painted atlas is the stored source art: repainting depends on numpy and
# Pillow's resampling and quantizer, so it runs only on request.
if PAINT: paint().save(HERE / 'logo-atlas.png')
atlas = Image.open(HERE / 'logo-atlas.png').convert('RGB')
assert atlas.size == (AW, AH), atlas.size
colors = len(set(atlas.getdata()))
regions = list(REG)
lines = ['// Generated by recomp/assets/models/loading_logo/build_logo.py (D17U2). Do not edit.',
         '// The loading screen\'s radiation logo: an original closed mesh and its painted atlas.',
         '#pragma once', '#include <cstdint>', 'namespace ttk {',
         'struct LoadingLogoVertex {float x,y,z,u,v;};',
         'struct LoadingLogoTri {LoadingLogoVertex v[3];uint8_t region;};',
         f'inline constexpr int loading_logo_atlas_w={AW}, loading_logo_atlas_h={AH};',
         '// regions: x, y, w, h (texels): ' + ', '.join(regions),
         'inline constexpr uint16_t loading_logo_regions[][4]={' + ','.join('{%d,%d,%d,%d}' % REG[r] for r in regions) + '};',
         'inline constexpr LoadingLogoTri loading_logo_mesh[]={']
for vs, region in tris:
    lines.append('{{' + ','.join('{%.2ff,%.2ff,%.2ff,%.4ff,%.4ff}' % v for v in vs) + '},%d},' % regions.index(region))
lines.append('};')
lines.append('// BGRA words, row by row from the top')
words = ['0x%08x' % (0xff000000 | (r << 16) | (g << 8) | b) for (r, g, b) in atlas.getdata()]
lines.append('inline constexpr uint32_t loading_logo_atlas[]={')
for k in range(0, len(words), 16): lines.append(','.join(words[k:k + 16]) + ',')
lines.append('};')
lines.append('}')
HEADER.write_text('\n'.join(lines) + '\n')
stats = {'triangles': len(tris), 'front_face_triangles': len(front), 'open_edges': open_edges,
         'signed_volume': round(vol), 'atlas': [AW, AH], 'atlas_colors': colors,
         'regions': {r: REG[r] for r in regions}}
(HERE / 'mesh-stats.json').write_text(json.dumps(stats, indent=1) + '\n')
print(json.dumps(stats))
