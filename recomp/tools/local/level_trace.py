#!/usr/bin/env python3
"""D17BT: the game's collision segment trace, decoded.

Walls in TIME TO KILL are not stored anywhere. `LEVELxx.COL` holds only
floors and ceilings, a stack of layers per 1024 x 1024 cell
(level_collision.py, note 617 section 1.9). A wall is the edge between two
cells where the moving point cannot enter the next cell's open space. Every
line the game tests against the level goes through one routine:

    0x80060980(start, end, &depth, &point, &normal, &entry)

Duke's movement probes (0x800774cc, from the walking query 0x8007926c),
line of sight and blasts (note 588) all call it. This module reproduces it in
the game's own integer arithmetic (32-bit products, truncating division), so
its answers equal the game's to the unit (recomp/analysis/d17bt/compare.py
runs the game's code on RAM dumps against it).

The routine, as read from the code (CODE evidence):

1. Start. The floor query 0x8005d358 at the start point. Outside the
   collision box, in a square with no cell, or not inside a layer (above its
   ceiling or below its floor): the segment starts in solid and the answer is
   2, with the start as the point and the normal pointing back along the
   segment.
2. Walk. A 2D cell walk (DDA) along X and Z: each step runs from the current
   point to where the segment leaves the current cell (the direction is
   taken again each step, end minus current point): to the first unit of
   the next cell (cell + 1024 going up, cell - 1 going down), or to the end.
   The step remembers which edge it leaves by: 0 the low Z edge (moving -Z),
   1 the high Z edge, 2 the low X edge, 3 the high X edge (4 none).
3. Per cell (0x80060774, 0x8005f748, 0x8006030c). The current point is where
   the segment entered this cell. Its stack must exist (a square with no
   cell is solid), and in a diagonally split cell the point's triangle is
   used, and a step that crosses the diagonal is cut there, the far part
   tested against the other triangle's layers. For the entry point P:
   - the layer is the first of the stack (lowest first) whose ceiling is not
     above P; none: a WALL (the edge's normal, 0x800c3818);
   - P below that layer's floor: a WALL;
   - else the piece P -> next point is tested against the layer's floor and
     ceiling planes (0x8005ff7c, 0x800741c0); the nearer crossing, if any, is
     a FLOOR or CEILING hit with the plane's normal.
   So a wall is any cell edge where the segment, at the height it reaches the
   edge, is not inside a layer of the next cell: a step up higher than the
   segment, a ceiling lower than it, or a missing cell.
4. The answer: 0 clear, 1 a hit (point, normal, the layer's entry), 2 the
   start is in solid.

Pure reading: no game, no saves, no cards.

    python3 recomp/tools/local/level_trace.py LEVEL X Y Z X2 Y2 Z2 [--dir DIR]
"""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from level_collision import Collision, COLUMNS  # noqa: E402

M32 = 0xffffffff
MAX = 0x7fffffff
EDGE = ((0, 0, 4096), (0, 0, -4096), (4096, 0, 0), (-4096, 0, 0), (0, 0, 0))   # 0x800c3818
DIAG = ((2896, 0, -2896), (-2896, 0, -2896), (-2896, 0, 2896), (2896, 0, 2896), (0, 0, 0))   # 0x800c3868
OTHER = {0: 2, 1: 3, 2: 0, 3: 1}
CLEAR, HIT, START_SOLID = 0, 1, 2


def s32(v):
    v &= M32
    return v - (1 << 32) if v & 0x80000000 else v


def mul(a, b):
    """mult + mflo: the low 32 bits, signed."""
    return s32(a * b)


def div(a, b):
    """div + mflo: truncating."""
    q = abs(a) // abs(b)
    return s32(-q if (a < 0) != (b < 0) else q)


def tr12(v):
    """(v + 0xfff if v < 0) >> 12: division by 4096 toward zero."""
    return (v + 0xfff if v < 0 else v) >> 12


class Tracer:
    def __init__(self, col):
        self.c = col if isinstance(col, Collision) else Collision(col)
        self.d = self.c.data
        self.min, self.max = self.c.min, self.c.max
        self.floors, self.ceils = self.c.floor_slopes, self.c.ceil_slopes
        self.steps = 0

    # --- entries (file offsets, as the game's pointers) ------------------
    def last(self, e): return self.d[e + 6] & 1
    def tri(self, e): return (self.d[e + 6] >> 5) & 3

    def stack(self, p):
        """0x8005f4d0: the first entry of the stack under p (the box includes
        Y), or None."""
        x, y, z = p
        if not all(self.min[k] <= p[k] <= self.max[k] for k in range(3)):
            return None
        cx, cz = (x - self.min[0]) >> 10, (z - self.min[2]) >> 10
        if cx >= COLUMNS:
            return None
        col = self.c.columns[cx]
        for zc, first in col['cells']:
            if zc == cz:
                return col['at'] + 2 * len(col['cells']) + 7 * first
        return None

    @staticmethod
    def triangle(p, flags):
        fx, fz = p[0] & 0x3ff, p[2] & 0x3ff
        if (flags >> 5) & 1:
            return 1 if fx + fz < 0x400 else 3
        return 2 if fz >= fx else 0

    # --- planes ----------------------------------------------------------
    @staticmethod
    def plane(p0, p1, a, n):
        """0x800741c0: the line p0 -> p1 against the plane through a with
        normal n (4096 = 1). (code, point, t): code 0 met at t (4096 = p1),
        1 the line lies in the plane, -1 parallel."""
        D = [p1[k] - p0[k] for k in range(3)]
        den = sum(mul(n[k], D[k]) >> 12 for k in range(3))
        num = sum(mul(n[k], a[k] - p0[k]) >> 12 for k in range(3))
        if den == 0:
            return (-1, None, None) if num else (1, list(p0), 0)
        t = div(s32(num << 12), den)
        return 0, [p0[k] + div(mul(D[k], num), den) for k in range(3)], t

    def ref(self, p, e):
        if self.tri(e) == 3:
            return p[0] | 0x3ff, p[2] | 0x3ff
        return p[0] & ~0x3ff, p[2] & ~0x3ff

    def height(self, p, e, ceiling):
        """0x8005cd4c: the floor (ceiling) of entry e at p's X, Z."""
        b = self.d[e + (2 if ceiling else 0)]
        base = self.max[1] - b * 128
        slope = self.d[e + (3 if ceiling else 1)]
        if not slope:
            return base
        n = (self.ceils if ceiling else self.floors)[slope]
        rx, rz = self.ref(p, e)
        code, out, _t = self.plane((p[0], base - 1024, p[2]), (p[0], base + 1024, p[2]), (rx, base, rz), n)
        return base if code == -1 else out[1]

    # --- the floor query --------------------------------------------------
    def query(self, p):
        """0x8005d358: (code, entry, floor, ceiling). Code 0: p is inside the
        layer; 1: no layer here (or p above its ceiling or below its floor);
        2: outside the collision box."""
        y = p[1]
        if not all(self.min[k] <= p[k] <= self.max[k] for k in range(3)):
            return 2, None, y, y
        e = self.stack(p)
        if e is None:
            return 1, None, y, y
        tri = -1
        if self.d[e + 6] & 0x80:
            tri = self.triangle(p, self.d[e + 6])
            while self.tri(e) != tri:
                if self.last(e):
                    return 1, None, y, y
                e += 7
        if y < self.height(p, e, True):
            while True:
                if self.last(e):
                    return 1, None, y, y
                e += 7
                if tri > 0 and self.tri(e) != tri:    # (tri 0 is not checked: the game's blez)
                    return 1, None, y, y
                if not y < self.height(p, e, True):
                    break
        f, c = self.height(p, e, False), self.height(p, e, True)
        return (1 if y < c or f < y else 0), e, f, c

    # --- the trace --------------------------------------------------------
    def trace(self, p0, p1, limit=4096):
        """0x80060980: dict(code, point, normal, entry, depth) like the
        game's outputs (point and normal only on a hit)."""
        out = dict(code=CLEAR, point=None, normal=None, entry=None, depth=0)
        code, e, f, _c = self.query(p0)
        if code:
            v = [p0[k] - p1[k] for k in range(3)]
            n = sum(x * x for x in v) ** 0.5 or 1
            return dict(code=START_SOLID, point=list(p0), normal=[round(x * 4096 / n) for x in v], entry=e, depth=p0[1] - f)
        if list(p0) == list(p1):
            out.update(entry=e, point=[0, 0, 0], normal=[0, 0, 0])
            return out
        cur, prev_side, side = list(p0), 4, 4
        for _ in range(limit):
            d = [p1[k] - cur[k] for k in range(3)]     # again every step (0x80060afc)
            nxt, side = self.step(cur, p1, d, side)
            self.steps += 1
            hit = self.cell_step(cur, nxt, d, prev_side, out)
            if hit:
                out.update(hit, code=HIT)
                return out
            cur, prev_side = nxt, side
            if not any((d[k] > 0 and nxt[k] < p1[k]) or (d[k] < 0 and p1[k] < nxt[k]) for k in range(3)):
                return out
        raise RuntimeError('trace did not end')

    def step(self, cur, end, d, side):
        """One DDA step: the next point (where the segment leaves the current
        cell, or the end) and the edge it leaves by."""
        dx, dy, dz = d
        cx, cz = cur[0] & ~0x3ff, cur[2] & ~0x3ff
        if dz == 0 and dx == 0:
            return list(end), side
        if dz == 0:
            return self.x_edge(cur, end, d, cx, cz, clamp=False)
        if dx == 0:
            return self.z_edge(cur, end, d, cx, cz, clamp=False)
        ex = cx + 0x400 if dx > 0 else cx - 1
        ez = cz + 0x400 if dz > 0 else cz - 1
        if abs(dx) < abs(dz):
            xa = cur[0] + div(mul(ez - cur[2], dx), dz)
            x_first = xa > cx + 0x3ff if dx > 0 else xa < cx
        else:
            za = cur[2] + div(mul(ex - cur[0], dz), dx)
            x_first = not (za > cz + 0x3ff if dz > 0 else za < cz)
        if x_first:
            return self.x_edge(cur, end, d, cx, cz, clamp=True)
        return self.z_edge(cur, end, d, cx, cz, clamp=True)

    @staticmethod
    def x_edge(cur, end, d, cx, cz, clamp):
        dx, dy, dz = d
        nx = min(cx + 0x400, end[0]) if dx > 0 else max(cx - 1, end[0])
        z = cur[2]
        if clamp:
            z = cur[2] + div(mul(nx - cur[0], dz), dx)
            z = min(z, cz + 0x3ff) if dz > 0 else max(z, cz)
        return [nx, cur[1] + div(mul(nx - cur[0], dy), dx), z], (3 if dx > 0 else 2)

    @staticmethod
    def z_edge(cur, end, d, cx, cz, clamp):
        dx, dy, dz = d
        nz = min(cz + 0x400, end[2]) if dz > 0 else max(cz - 1, end[2])
        x = cur[0]
        if clamp:
            x = cur[0] + div(mul(nz - cur[2], dx), dz)
            x = min(x, cx + 0x3ff) if dx > 0 else max(x, cx)
        return [x, cur[1] + div(mul(nz - cur[2], dy), dz), nz], (1 if dz > 0 else 0)

    def cell_step(self, cur, nxt, d, side, out):
        """0x80060774: the piece cur -> nxt inside cur's cell, entered by
        edge `side`."""
        code, e, dp, e2, tri, tri2 = self.split(cur, nxt, d)
        if code == 0 or e is None:
            n = EDGE[side] if 0 <= side < 4 else [nxt[k] - cur[k] for k in range(3)]
            out['entry'] = None
            return dict(point=list(cur), normal=list(n), depth=0, entry=None, kind='wall')
        if code == 1:
            return self.cell(cur, nxt, e, tri, EDGE[side], out)
        hit = self.cell(cur, dp, e, tri, EDGE[side], out)
        if hit:
            return hit
        return self.cell(dp, nxt, e2, tri2, DIAG[tri], out)

    def split(self, cur, nxt, d):
        """0x8005f748: (code, entry, diagonal point, other entry, triangle,
        other triangle). Code 0 no stack, 1 one piece, 2 the step crosses the
        cell's diagonal at the diagonal point."""
        e0 = self.stack(cur)
        if e0 is None:
            return 0, None, None, None, 4, 4
        if not self.d[e0 + 6] & 0x80:
            return 1, e0, None, None, 4, 4
        tri = self.triangle(cur, self.d[e0 + 6])
        e = e0
        while self.tri(e) != tri:
            if self.last(e):
                return 0, None, None, None, 4, 4
            e += 7
        dx, dy, dz = d
        if dx == 0 and dz == 0:
            return 1, e, None, None, tri, 4
        cx, cz = cur[0] & ~0x3ff, cur[2] & ~0x3ff
        if tri in (0, 2):
            A, B = (cx, cz), (cx + 0x3ff, cz + 0x3ff)
            ok = dx < dz if tri == 0 else not dx < dz
        else:
            A, B = (cx, cz + 0x3ff), (cx + 0x3ff, cz)
            ok = -dx < dz if tri == 1 else not -dx < dz
        if not ok:
            return 1, e, None, None, tri, 4
        r, ix = self.cross2d(cur, nxt, A, B)
        if r < 0:
            return 1, e, None, None, tri, 4
        lo, hi = {0: (A[0], B[0] - 1), 1: (A[0] + 1, B[0]), 2: (A[0] + 1, B[0]), 3: (A[0], B[0] - 1)}[tri]
        ix = lo if ix < lo else hi if hi < ix else ix
        iz = {0: A[1] + (ix - A[0] + 1), 1: A[1] - (ix - A[0] - 1),
              2: A[1] + (ix - A[0] - 1), 3: A[1] - (ix - A[0] + 1)}[tri]
        if abs(dx) < abs(dz):
            iy = cur[1] + div(mul(iz - cur[2], dy), dz)
        else:
            iy = cur[1] + div(mul(ix - cur[0], dy), dx)
        tri2 = OTHER[tri]
        e2 = e0
        while self.tri(e2) != tri2:
            if self.last(e2):
                e2 = None
                break
            e2 += 7
        return 2, e, [ix, iy, iz], e2, tri, tri2

    @staticmethod
    def cross2d(p0, p1, A, B):
        """0x8005f60c: where p0 -> p1 meets the diagonal A -> B, in X only
        (12-bit fixed point). (-1, None) when it does not."""
        t3, bz = B[0] - A[0], B[1] - A[1]
        num = tr12(mul(p0[2] - A[1], t3)) - tr12(mul(p0[0] - A[0], bz))
        dxs = p1[0] - p0[0]
        den = tr12(mul(dxs, bz)) - tr12(mul(p1[2] - p0[2], t3))
        if den == 0:
            return (-1, None) if num else (1, p0[0])
        t = div(s32(num << 12), den)
        if (t & M32) >= 0x1001:
            return -1, None
        return 0, p0[0] + tr12(mul(dxs, t))

    def cell(self, P, Q, e, tri, edge, out):
        """0x8006030c: the piece P -> Q against the layers of stack e (of
        triangle tri; 4 the whole cell). P is where the piece entered."""
        def wall(at):
            out['entry'] = at
            return dict(point=list(P), normal=list(edge), depth=0, entry=at, kind='wall')
        if e is None:
            out['entry'] = None
            return dict(point=list(P), normal=list(edge), depth=0, entry=None, kind='wall')
        y, top = P[1], self.max[1]
        any_tri = tri == 4
        # Coarse pass: past layers whose ceiling is over 1024 above P.
        s = e
        to_check = True
        if not self.last(s):
            while True:
                if not y < top - self.d[s + 2] * 128 - 0x400:
                    to_check = False
                    break
                if any_tri or self.tri(s) == tri:
                    s += 7
                    if self.last(s):
                        break
                else:
                    break
        if to_check and y < top - self.d[s + 2] * 128 - 0x400:
            return wall(s)
        if not (any_tri or self.tri(s) == tri):
            return wall(s)
        # Exact pass: the first layer whose ceiling is not above P.
        c = self.height(P, s, True)
        above = None
        if not self.last(s):
            while True:
                if not y < c:
                    above = False
                    break
                if any_tri or self.tri(s) == tri:
                    s += 7
                    c = self.height(P, s, True)
                    if self.last(s):
                        break
                else:
                    break
        if above is None and y < c:
            return wall(s)
        if not (any_tri or self.tri(s) == tri):
            return wall(s)
        # The layer: P below its floor is a wall; else the planes.
        f0 = top - self.d[s] * 128
        c0 = top - self.d[s + 2] * 128
        if y < f0 - 0x400 and Q[1] < f0 - 0x400 and c0 + 0x400 < Q[1]:
            out['entry'] = s
            return None
        if self.height(P, s, False) < y:
            return wall(s)
        out['entry'] = s
        return self.planes(P, Q, s)

    def planes(self, P, Q, e):
        """0x8005ff7c: P -> Q against the layer's floor and ceiling planes."""
        rx, rz = self.ref(P, e)
        top = self.max[1]
        res = []
        for ceiling in (False, True):
            b = self.d[e + (2 if ceiling else 0)]
            n = (self.ceils if ceiling else self.floors)[self.d[e + (3 if ceiling else 1)]]
            code, pt, t = self.plane(P, Q, (rx, top - b * 128, rz), n)
            if code < 0 or t < 0 or t > 0x1000:
                t = MAX
            res.append((t, pt, n))
        (tf, pf, nf), (tc, pc, nc) = res
        if tf == MAX and tc == MAX:
            return None
        if not tc < tf:
            return dict(point=pf, normal=list(nf), entry=e, kind='floor')
        return dict(point=pc, normal=list(nc), entry=e, kind='ceiling')


def main():
    import argparse
    import level_collision
    ap = argparse.ArgumentParser(description='The game\'s segment trace 0x80060980 on a level\'s LEVELxx.COL.')
    ap.add_argument('level', type=int)
    ap.add_argument('coords', type=int, nargs=6, metavar='X Y Z X2 Y2 Z2', help='from (x, y, z) to (x2, y2, z2); y grows down')
    ap.add_argument('--dir', help='a folder with extracted LEVELxx.COL files (default: the owned disc)')
    a = ap.parse_args()
    r = Tracer(level_collision.load(a)[a.level]).trace(a.coords[:3], a.coords[3:])
    if r['code'] == CLEAR:
        print('clear')
    elif r['code'] == START_SOLID:
        print(f"starts in solid at {r['point']}")
    else:
        print(f"{r['kind']} at {r['point']} normal {r['normal']} entry {r['entry']}")


if __name__ == '__main__':
    main()
