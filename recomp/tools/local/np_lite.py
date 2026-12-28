"""The few numpy operations the animation pack needs, in plain Python (D24).

A player's computer makes ttk-anim.pack at first start with a small packed
Python that has no numpy. The pose tools (ttk_anim, ttk_crouch_walk and the
clip tools it imports) take their arrays from here:

    from np_lite import np

`np` is numpy when it is installed, and this module otherwise or when the
environment has DNTTK_NP_LITE=1. Only what `ttk_crouch_walk.py --host-pack`
runs is covered: float (or truth-value) arrays of one or two dimensions. The
previews, renders and studies of those tools still need numpy.

One difference to keep in mind: indexing and slicing give copies, never views.
"""
import math
import os
import sys
from bisect import bisect_left, bisect_right
from contextlib import nullcontext


def _divide(a, b):
    """Division as numpy does it on floats: by zero gives inf or nan, no error."""
    try:
        return a / b
    except ZeroDivisionError:
        if a == 0 or a != a:
            return math.nan
        return math.copysign(math.inf, a) * math.copysign(1.0, b)


class Array:
    """A vector (rows is None) or a matrix, stored as one flat list by rows."""
    __slots__ = ('data', 'rows', 'cols')
    __hash__ = None

    def __init__(self, data, rows, cols):
        self.data, self.rows, self.cols = data, rows, cols

    @property
    def shape(self):
        return (self.cols,) if self.rows is None else (self.rows, self.cols)

    @property
    def T(self):
        if self.rows is None:
            return self
        d, c = self.data, self.cols
        return Array([v for i in range(c) for v in d[i::c]], c, self.rows)

    def __len__(self):
        return self.cols if self.rows is None else self.rows

    def __iter__(self):
        if self.rows is None:
            return iter(self.data)
        return iter([self[i] for i in range(self.rows)])

    def __repr__(self):
        return f'Array({self.tolist()})'

    def __bool__(self):
        if len(self.data) != 1:
            raise ValueError('the truth value of an array is ambiguous')
        return bool(self.data[0])

    def tolist(self):
        return list(self.data) if self.rows is None else [row.data for row in self]

    def copy(self):
        return Array(list(self.data), self.rows, self.cols)

    def max(self):
        return max(self.data)

    def min(self):
        return min(self.data)

    # ------------------------------------------------------------ indexing
    @staticmethod
    def _pick(key, size):
        """Positions along one axis for a slice, a truth-value array or a list."""
        if isinstance(key, slice):
            return range(*key.indices(size))
        if isinstance(key, Array) and key.rows is None and all(isinstance(v, bool) for v in key.data):
            if key.cols != size:
                raise IndexError('truth-value index of the wrong length')
            return [i for i, v in enumerate(key.data) if v]
        if isinstance(key, list) and all(type(v) is int for v in key):
            return [Array._at(v, size) for v in key]
        raise TypeError(f'np_lite: unsupported index {key!r}')

    @staticmethod
    def _at(key, size):
        i = key.__index__()
        if not -size <= i < size:
            raise IndexError(f'index {i} is out of bounds for size {size}')
        return i % size

    def __getitem__(self, key):
        d, c = self.data, self.cols
        if self.rows is None:
            if type(key) is int:
                return d[key]
            picked = [d[i] for i in self._pick(key, c)]
            return Array(picked, None, len(picked))
        if not isinstance(key, tuple):
            if hasattr(key, '__index__'):
                i = self._at(key, self.rows)
                return Array(d[i * c:(i + 1) * c], None, c)
            key = (key, slice(None))
        r, k = key
        r_one, k_one = hasattr(r, '__index__'), hasattr(k, '__index__')
        if r_one and k_one:
            return d[self._at(r, self.rows) * c + self._at(k, c)]
        rs = [self._at(r, self.rows)] if r_one else self._pick(r, self.rows)
        ks = [self._at(k, c)] if k_one else self._pick(k, c)
        if not (r_one or k_one or isinstance(r, slice) or isinstance(k, slice)):
            raise TypeError('np_lite: only one axis may be indexed by a list')
        out = [d[i * c + j] for i in rs for j in ks]
        return Array(out, None, len(out)) if r_one or k_one else Array(out, len(rs), len(ks))

    def __setitem__(self, key, value):
        """One element, or one whole row of a matrix."""
        if self.rows is None:
            self.data[self._at(key, self.cols)] = float(value)
        elif isinstance(key, tuple):
            self.data[self._at(key[0], self.rows) * self.cols + self._at(key[1], self.cols)] = float(value)
        else:
            i, row = self._at(key, self.rows), asarray(value, float)
            if row.shape != (self.cols,):
                raise ValueError(f'cannot set a row of {self.cols} from shape {row.shape}')
            self.data[i * self.cols:(i + 1) * self.cols] = row.data

    # ---------------------------------------------------------- arithmetic
    def _each(self, other, op):
        if isinstance(other, (list, tuple)):
            other = asarray(other)
        if not isinstance(other, Array):
            return Array([op(v, other) for v in self.data], self.rows, self.cols)
        if self.rows == other.rows and self.cols == other.cols:
            return Array([op(a, b) for a, b in zip(self.data, other.data)], self.rows, self.cols)
        cols = self.cols if other.cols == 1 else other.cols
        ar, br = self.rows or 1, other.rows or 1
        rows = ar if br == 1 else br
        if self.cols not in (1, cols) or ar not in (1, rows):
            raise ValueError(f'shapes {self.shape} and {other.shape} do not fit together')
        a, b, ac, bc = self.data, other.data, self.cols, other.cols
        out = [op(a[(i if ar > 1 else 0) * ac + (j if ac > 1 else 0)], b[(i if br > 1 else 0) * bc + (j if bc > 1 else 0)])
               for i in range(rows) for j in range(cols)]
        return Array(out, None if self.rows is None and other.rows is None else rows, cols)

    def __add__(self, o): return self._each(o, lambda a, b: a + b)
    def __radd__(self, o): return self._each(o, lambda a, b: b + a)
    def __sub__(self, o): return self._each(o, lambda a, b: a - b)
    def __rsub__(self, o): return self._each(o, lambda a, b: b - a)
    def __mul__(self, o): return self._each(o, lambda a, b: a * b)
    def __rmul__(self, o): return self._each(o, lambda a, b: b * a)
    def __truediv__(self, o): return self._each(o, _divide)
    def __rtruediv__(self, o): return self._each(o, lambda a, b: _divide(b, a))
    def __neg__(self): return Array([-v for v in self.data], self.rows, self.cols)
    def __gt__(self, o): return self._each(o, lambda a, b: a > b)
    def __ge__(self, o): return self._each(o, lambda a, b: a >= b)
    def __lt__(self, o): return self._each(o, lambda a, b: a < b)
    def __le__(self, o): return self._each(o, lambda a, b: a <= b)

    def __eq__(self, o):
        raise TypeError('np_lite: compare arrays through tolist()')

    def __matmul__(self, o):
        a, b = self.data, o.data
        inner = self.cols
        if inner != (o.cols if o.rows is None else o.rows):
            raise ValueError(f'shapes {self.shape} and {o.shape} do not fit together')
        if inner == 3:                               # nearly every product here
            if o.rows is None:
                x, y, z = b
                out = [a[i] * x + a[i + 1] * y + a[i + 2] * z for i in range(0, len(a), 3)]
                return out[0] if self.rows is None else Array(out, None, self.rows)
            c = o.cols
            columns = [(b[j], b[c + j], b[2 * c + j]) for j in range(c)]
            out = [a[i] * x + a[i + 1] * y + a[i + 2] * z for i in range(0, len(a), 3) for x, y, z in columns]
        else:
            c = 1 if o.rows is None else o.cols
            out = [sum([a[i + k] * b[k * c + j] for k in range(inner)]) for i in range(0, len(a), inner) for j in range(c)]
            if o.rows is None:
                return out[0] if self.rows is None else Array(out, None, self.rows)
        return Array(out, None, c) if self.rows is None else Array(out, self.rows, c)


# -------------------------------------------------------------- making arrays
def array(values, dtype=None):
    if isinstance(values, Array):
        out = values.copy()
    else:
        values = [v.data if isinstance(v, Array) and v.rows is None else v for v in values]
        if values and isinstance(values[0], (list, tuple)):
            cols = len(values[0])
            if any(len(row) != cols for row in values):
                raise ValueError('rows of different lengths')
            out = Array([v for row in values for v in row], len(values), cols)
        else:
            out = Array(values, None, len(values))
    if dtype is float:
        out.data = [float(v) for v in out.data]
    elif dtype is not None:
        raise TypeError('np_lite: float is the only dtype')
    if any(isinstance(v, (Array, list, tuple)) for v in out.data):
        raise TypeError('np_lite: arrays have one or two dimensions')
    return out


def asarray(values, dtype=None):
    return values if isinstance(values, Array) and dtype is None else array(values, dtype)


def zeros(shape):
    rows, cols = (None, shape) if isinstance(shape, int) else (None, *shape) if len(shape) == 1 else shape
    return Array([0.0] * ((1 if rows is None else rows) * cols), rows, cols)


def zeros_like(a):
    return zeros(a.shape)


def eye(n):
    return Array([1.0 if i == j else 0.0 for i in range(n) for j in range(n)], n, n)


def concatenate(parts):
    parts = [asarray(p) for p in parts]
    if len({(p.rows is None, p.rows is None or p.cols) for p in parts}) != 1:
        raise ValueError('the parts do not fit together')
    data = [v for p in parts for v in p.data]
    return Array(data, None, len(data)) if parts[0].rows is None else Array(data, sum(p.rows for p in parts), parts[0].cols)


def column_stack(columns):
    return array(columns).T


# ----------------------------------------------------------------- operations
def cross(a, b):
    (ax, ay, az), (bx, by, bz) = a, b
    return Array([ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx], None, 3)


def trace(m):
    return sum(diag(m).data)


def diag(m):
    n = min(m.shape)
    return Array([m.data[i * (m.cols + 1)] for i in range(n)], None, n)


def argmax(a):
    values = asarray(a).data
    return max(range(len(values)), key=values.__getitem__)


def clip(value, low, high):
    """One number (all the pack needs)."""
    return min(max(value, low), high)


def diff(a, axis=0):
    """Steps along a vector, or from row to row of a matrix."""
    a = asarray(a, float)
    if axis != 0:
        raise TypeError('np_lite: diff works from row to row')
    if a.rows is None:
        return Array([q - p for p, q in zip(a.data, a.data[1:])], None, a.cols - 1)
    return Array([q - p for p, q in zip(a.data, a.data[a.cols:])], a.rows - 1, a.cols)


def searchsorted(a, value, side='left'):
    values = asarray(a).data
    return bisect_right(values, value) if side == 'right' else bisect_left(values, value)


def where(test, yes, no):
    yes, no = ([v] * len(test.data) if not isinstance(v, Array) else v.data for v in (yes, no))
    if not len(test.data) == len(yes) == len(no):
        raise ValueError('where: the shapes differ')
    return Array([y if t else n for t, y, n in zip(test.data, yes, no)], test.rows, test.cols)


def errstate(**_):
    return nullcontext()             # _divide never warns


class linalg:
    @staticmethod
    def norm(a):
        return math.sqrt(sum([v * v for v in asarray(a).data]))

    @staticmethod
    def svd(m):
        """(u, singular values, vt) of a 3x3 matrix of full rank: one-sided Jacobi.

        The columns of m are turned against each other until they are at right
        angles; the signs of u and vt may differ from numpy's, their product
        u @ vt (all the tools use) does not depend on that."""
        if m.shape != (3, 3):
            raise TypeError('np_lite: svd is for 3x3 matrices')
        cols, v = [list(c) for c in m.T], [list(c) for c in eye(3)]
        for _ in range(60):
            turned = False
            for p, q in ((0, 1), (0, 2), (1, 2)):
                a, b = cols[p], cols[q]
                aa, bb, ab = (sum([x * y for x, y in zip(s, t)]) for s, t in ((a, a), (b, b), (a, b)))
                if abs(ab) <= 1e-17 * math.sqrt(aa * bb):
                    continue
                turned = True
                z = (bb - aa) / (2 * ab)
                t = math.copysign(1.0, z) / (abs(z) + math.sqrt(1 + z * z))
                c = 1 / math.sqrt(1 + t * t)
                s = c * t
                for w in (cols, v):
                    w[p], w[q] = [c * x - s * y for x, y in zip(w[p], w[q])], [s * x + c * y for x, y in zip(w[p], w[q])]
            if not turned:
                break
        sizes = [math.sqrt(sum([x * x for x in c])) for c in cols]
        order = sorted(range(3), key=lambda i: -sizes[i])
        if sizes[order[2]] <= 1e-12 * sizes[order[0]]:
            raise ValueError('np_lite: svd needs a matrix of full rank')
        u = array([[x / sizes[i] for x in cols[i]] for i in order]).T
        return u, array([sizes[i] for i in order]), array([v[i] for i in order])


def _choose():
    if os.environ.get('DNTTK_NP_LITE', '0') not in ('', '0'):
        return sys.modules[__name__]
    try:
        import numpy
    except ImportError:
        return sys.modules[__name__]
    return numpy


np = _choose()
