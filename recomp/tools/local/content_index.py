#!/usr/bin/env python3
"""D24L: find any piece of a set of files inside other files, at any offset.

Guarantee: a stretch of MIN_LENGTH = 64 bytes that is the same on both sides is
found, wherever it lies on either side, unless every PIECE = 32 bytes in it are
plain (see below). Nothing is sampled and nothing shorter is reported.

How: every 32-byte piece at every offset has a hash. Of each 33 neighbors (the
pieces of one 64-byte window) the index keeps the smallest hash. The same window
elsewhere has the same pieces and so the same smallest one: looking up every
piece of the other file must meet it. Each meeting is then compared byte by byte,
so a hash alone never makes a finding.

Plain pieces are left out, because any two programs share them. A 32-byte piece
is plain when
  - at least 26 of its bytes are 0, or 26 are 255 (empty space and masks), or
  - it repeats itself every 1, 2, 3, 4, 6, 8, 12 or 16 bytes, or counts (each byte
    is a fixed step from the one 1, 2 or 4 before), with at most 2 places that break
    the rule (3 for a repeated single byte: up to four runs).

Needs numpy. The index lives in memory only: about 1.3 GB at most for the disc and the generated C.
"""
import re

import numpy as np

PIECE, MIN_LENGTH = 32, 64
NEIGHBORS = MIN_LENGTH - PIECE + 1
FAULTS, FILL_OTHERS = 2, 6
REPEATS, COUNTS = (1, 2, 3, 4, 6, 8, 12, 16), (1, 2, 4)
BLOCK = 1 << 20
NONE = np.uint64(0xffffffffffffffff)
BITS = 29
_rng = np.random.default_rng(583)
_BYTES = _rng.integers(0, 1 << 63, 256, dtype=np.uint64) * np.uint64(2) + np.uint64(1)
_MIX = [np.uint64(int(x) | 1) for x in _rng.integers(1 << 40, 1 << 63, 5)]


def plain(data):
    """For each 32-byte piece of data (uint8 array): is it plain?"""
    n = len(data) - PIECE + 1
    out = np.zeros(n, bool)

    def rule(bad, span, faults=FAULTS):
        """bad[i]: the rule is broken at i; a piece holds span such places."""
        total = np.zeros(len(bad) + 1, np.int32)
        np.cumsum(bad, out=total[1:])
        np.logical_or(out, (total[span:] - total[:-span])[:n] <= faults, out=out)
    for p in REPEATS:
        rule(data[p:] != data[:-p], PIECE - p, FAULTS + (p == 1))
    for fill in (0, 255):
        rule(data != fill, PIECE, FILL_OTHERS)
    for p in COUNTS:
        step = data[p:] - data[:-p]
        rule(step[p:] != step[:-p], PIECE - 2 * p)
    return out


def pieces(data):
    """The hash of the 32 bytes at every offset; NONE for a plain piece."""
    h = _BYTES[data]
    k = 1
    for m in _MIX:
        h = h[:-k] * m + h[k:]
        k *= 2
    h ^= h >> np.uint64(29)
    h[plain(data)] = NONE
    return h


def _slide(op, h, n):
    """op over n neighbors, from each place on."""
    k = 1
    while 2 * k <= n:
        h = op(h[:-k], h[k:])
        k *= 2
    return op(h[:len(h) - (n - k)], h[n - k:]) if n > k else h


def chosen(h):
    """The places whose hash is the smallest of some 33 neighbors."""
    if len(h) < NEIGHBORS:
        return np.zeros(0, np.int64)
    low = _slide(np.minimum, h, NEIGHBORS)
    pad = np.zeros(NEIGHBORS - 1, np.uint64)
    high = _slide(np.maximum, np.concatenate([pad, low, pad]), NEIGHBORS)
    return np.nonzero((high == h) & (h != NONE))[0]


class ContentIndex:
    def __init__(self, capacity=0):
        """capacity: the bytes that will come, if known; saves memory."""
        self.data, self.names, self.size = np.empty(capacity, np.uint8), [], 0
        self.hashes, self.places = [], []
        self.sorted = None

    def add(self, data, name=''):
        """One continuous piece of content."""
        data = np.frombuffer(data, np.uint8)
        if len(data) < MIN_LENGTH:
            return
        reach = MIN_LENGTH - 1 + NEIGHBORS       # blocks overlap, so that no window is cut
        for a in range(0, len(data), BLOCK):
            block = data[a:a + BLOCK + reach]
            if len(block) < MIN_LENGTH:
                break
            h = pieces(block)
            at = chosen(h)
            at = at[at < BLOCK + NEIGHBORS]
            self.hashes.append(h[at])
            self.places.append((at + a + self.size).astype(np.uint32))
        if self.size + len(data) > len(self.data):
            self.data = np.concatenate([self.data[:self.size], np.empty(max(self.size // 2, len(data)), np.uint8)])
        self.data[self.size:self.size + len(data)] = data
        self.names.append((self.size, name))
        self.size += len(data)

    def finish(self):
        self.data = self.data[:self.size]
        self.starts = np.array([s for s, _ in self.names] + [self.size], np.int64)
        places = np.concatenate(self.places) if self.places else np.zeros(0, np.uint32)
        self.places = None
        hashes = np.concatenate(self.hashes) if self.hashes else np.zeros(0, np.uint64)
        self.hashes = None
        order = np.argsort(hashes)
        self.sorted = hashes[order]
        del hashes
        self.at = places[order]
        del places, order
        self.bits = np.zeros(1 << (BITS - 3), np.uint8)
        for a in range(0, len(self.sorted), 1 << 22):
            key = (self.sorted[a:a + (1 << 22)] >> np.uint64(64 - BITS)).astype(np.int64)
            np.bitwise_or.at(self.bits, key >> 3, (1 << (key & 7)).astype(np.uint8))
        return self

    def source(self, place):
        i = int(np.searchsorted(self.starts, place, 'right')) - 1
        return self.names[i][1], place - int(self.starts[i])

    def told(self, place):
        """(is it generated C, the name of the file it comes from)."""
        return False, self.source(place)[0]

    def written(self, text):
        """Is this text the recompiler's own?"""
        return False

    def _around(self, data, i, low, high):
        """The common stretches of 64 bytes or more through the piece at i, as (length, start, place). Every place
        of the piece is compared 32 bytes to each side, which is as far as a 64-byte window with this piece goes;
        of those, one place for each reach that no other place covers is followed to its end."""
        size = len(data)
        here = np.arange(i - PIECE, i + 2 * PIECE)
        inside = (here >= 0) & (here < size)
        own = data[np.clip(here, 0, size - 1)]
        reach = {}                               # bytes to the left: (bytes to the right, place)
        for a in range(low, high, 1 << 16):
            at = self.at[a:min(high, a + (1 << 16))].astype(np.int64)
            part = np.searchsorted(self.starts, at, 'right') - 1
            there = at[:, None] + np.arange(-PIECE, 2 * PIECE)
            valid = inside & (there >= self.starts[part][:, None]) & (there < self.starts[part + 1][:, None])
            same = (self.data[np.clip(there, 0, len(self.data) - 1)] == own) & valid
            left = np.logical_and.accumulate(same[:, PIECE - 1::-1], 1).sum(1)
            right = np.logical_and.accumulate(same[:, 2 * PIECE:], 1).sum(1)
            good = np.nonzero(same[:, PIECE:2 * PIECE].all(1) & (left + right >= MIN_LENGTH - PIECE))[0]
            _, first = np.unique(left[good] * 64 + right[good], return_index=True)
            for j in good[first].tolist():
                if int(right[j]) > reach.get(int(left[j]), (-1, 0))[0]:
                    reach[int(left[j])] = int(right[j]), int(at[j])
        out, best = [], -1
        for before in sorted(reach, reverse=True):
            after, p = reach[before]
            if after <= best:
                continue
            best = after
            part = int(np.searchsorted(self.starts, p, 'right')) - 1
            left = self._same(data, i, p, int(self.starts[part]), -1)
            right = self._same(data, i + PIECE, p + PIECE, int(self.starts[part + 1]), 1)
            out.append((left + PIECE + right, i - left, p - left))
        return out

    def _same(self, data, i, p, limit, way):
        done, step = 0, 64
        while True:
            if way > 0:
                n = min(step, len(data) - i - done, limit - p - done)
                if n <= 0:
                    return done
                bad = np.nonzero(data[i + done:i + done + n] != self.data[p + done:p + done + n])[0]
            else:
                n = min(step, i - done, p - done - limit)
                if n <= 0:
                    return done
                bad = np.nonzero(data[i - done - n:i - done][::-1] != self.data[p - done - n:p - done][::-1])[0]
            if len(bad):
                return done + int(bad[0])
            done += n
            step = min(step * 4, 1 << 22)

    def matches(self, data):
        """The common stretches of 64 bytes or more: (offset in data, length, place in the index). Every common
        64-byte window that is not plain lies inside one of them."""
        data = np.frombuffer(data, np.uint8)
        begin = end = 0
        told = set()
        for a in range(0, max(0, len(data) - PIECE + 1), BLOCK):
            h = pieces(data[a:a + BLOCK + PIECE - 1])
            index = (h >> np.uint64(64 - BITS)).astype(np.int64)
            maybe = np.nonzero(((self.bits[index >> 3] >> (index & 7).astype(np.uint8)) & 1 != 0) & (h != NONE))[0]
            h = h[maybe]
            low = np.searchsorted(self.sorted, h, 'left')
            high = np.searchsorted(self.sorted, h, 'right')
            for i, x, y in zip((maybe[low < high] + a).tolist(), low[low < high].tolist(), high[low < high].tolist()):
                if begin <= i - PIECE and i + 2 * PIECE <= end:
                    continue                     # every window with this piece is inside the stretch told last
                for length, start, place in self._around(data, i, x, y):
                    if (start, length) not in told:
                        told.add((start, length))
                        begin, end = start, start + length
                        yield start, length, place


LITERAL = re.compile(r'''//[^\n]*|/\*.*?\*/|'(?:\\.|[^'\\\n])+'|R"(\w*)\((.*?)\)\1"|"((?:\\.|[^"\\\n])*)"|[^\s/'"]+|.''', re.S)
ESCAPES = {'n': '\n', 't': '\t', 'r': '\r', '0': '\0'}


def literals(source):
    """The string literals of a C++ file, neighbors joined as the compiler does, each once as written and once as
    fmt::format prints its double braces; zero bytes between them."""
    out, now = [], []
    for m in LITERAL.finditer(source + ' ;'):
        text = m.group()
        if m.group(2) is not None:
            now.append(m.group(2))
        elif m.group(3) is not None:
            now.append(re.sub(r'\\(.)', lambda e: ESCAPES.get(e.group(1), e.group(1)), m.group(3), flags=re.S))
        elif not text.isspace() and not text.startswith(('//', '/*')) and now:
            whole = ''.join(now)
            out += {whole, whole.replace('{{', '{').replace('}}', '}')}
            now = []
    return '\0'.join(out).encode()


class DiscIndex(ContentIndex):
    """All user data of a disc image (disc_lab.Disc): files, directories and what lies between them; and the
    C files the recompiler made from it. `sources` are the recompiler's own files: text of the generated C that
    is a literal there comes from the recompiler and not from the game (written())."""
    def __init__(self, disc, generated=(), sources=()):
        generated = list(generated)
        super().__init__(int(disc.count * 2400) + sum(f.stat().st_size for f in generated))
        raw = np.frombuffer(disc.raw, np.uint8).reshape(-1, 2352)
        self.streams = []
        self.literals = b'\0'.join(literals(f.read_text(encoding='utf-8')) for f in sources)
        self.files = sorted((f['lba'], f['size'], f['path']) for f in disc.files())
        form2 = (raw[:, 18] & 0x20) != 0
        # Data sectors in a row (files; a movie without its sound), then each sound channel. A copy of another kind
        # joins sectors differently: those joints follow, 63 bytes of each side.
        self._sectors(raw, np.nonzero(~form2)[0], 2048)
        second = np.nonzero(form2)[0]
        for channel in np.unique(raw[second, 17]).tolist():
            self._sectors(raw, second[raw[second, 17] == channel], 2324)
        near = np.nonzero(form2[:-1] | form2[1:])[0]
        for size in (2048, 2324):
            at = near if size == 2048 else near[form2[near]]
            if len(at):
                self.streams.append((at, 126))
                self.add(np.concatenate([raw[at, 24 + size - 63:24 + size], raw[at + 1, 24:24 + 63]], 1).reshape(-1), len(self.streams) - 1)
        for f in generated:
            self.add(f.read_bytes(), f.name)
        self.finish()

    def _sectors(self, raw, sectors, size):
        # In parts of 8 MB that overlap by a window, so that no second copy of the disc is made.
        for a in range(0, len(sectors), 4096):
            part = sectors[a:a + 4097]
            self.streams.append((part, size))
            self.add(raw[part, 24:24 + size].reshape(-1), len(self.streams) - 1)

    def written(self, text):
        """Is this text, as a whole, in one literal of the recompiler's published source?"""
        return bytes(text) in self.literals

    def told(self, place):
        name, offset = self.source(place)
        if isinstance(name, str):
            return True, name
        sectors, size = self.streams[name]
        lba = int(sectors[offset // size])
        for start, length, path in self.files:
            if start <= lba < start + (length + 2047) // 2048:
                return False, path.rsplit('/', 1)[-1].split(';')[0]
        return False, f'sector {lba}'
