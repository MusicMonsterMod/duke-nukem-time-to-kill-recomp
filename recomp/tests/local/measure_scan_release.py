#!/usr/bin/env python3
"""D24L: how much does the contents check miss? Run by hand; needs the owned disc.

    measure_scan_release.py IMAGE GENERATED [--each 20] [--recompiler FOLDER] [--seed 1]

Takes random stretches of 64 to 200 bytes (half of them exactly 64) from every
file of the disc and every generated C file, puts each at a random offset into
other data, plain or compressed, and asks the check for it. A stretch may only be
passed over when it is plain by content_index.py's rule, or a table of KNOWN, or
the recompiler's own text; those are counted apart. Exits 1 on any miss.
"""
import argparse
import bz2
import collections
import gzip
import io
import lzma
import random
import resource
import sys
import zipfile
import zlib
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import content_index  # noqa: E402
import disc_lab  # noqa: E402
import scan_release  # noqa: E402


def zipped(data):
    out = io.BytesIO()
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('x', data)
    return out.getvalue()


WRAPS = {'plain': bytes, 'zlib': zlib.compress, 'gzip': gzip.compress, 'xz': lzma.compress, 'bzip2': bz2.compress, 'zip': zipped}


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('image', type=Path)
    ap.add_argument('generated', type=Path)
    ap.add_argument('--each', type=int, default=20)
    ap.add_argument('--recompiler', type=Path)
    ap.add_argument('--object', type=Path, help='an object file: some stretches are put into a piece of it')
    ap.add_argument('--seed', type=int, default=1)
    a = ap.parse_args()
    rng = random.Random(a.seed)
    index = scan_release.disc_windows(a.image, a.generated, a.recompiler)
    host = a.object.read_bytes() if a.object else None
    disc = disc_lab.Disc(a.image)
    sources = [('disc', f['path'], (lambda f=f: disc.read(f['lba'], f['size']))) for f in disc.files()]
    sources += [('generated C', p.name, p.read_bytes) for p in sorted(a.generated.iterdir()) if p.suffix in ('.c', '.h')]
    count, missed, small = collections.Counter(), [], []
    for group, name, read in sources:
        data = read()
        if len(data) < content_index.MIN_LENGTH:
            small.append((group, name, len(data)))
            continue
        for _ in range(a.each):
            size = min(len(data), 64 if rng.random() < .5 else rng.randint(65, 200))
            at = rng.randint(0, len(data) - size)
            piece = data[at:at + size]
            how = rng.choice(list(WRAPS)) if rng.random() < .5 else 'plain'
            before, after = rng.randbytes(rng.randint(0, 3000)), rng.randbytes(rng.randint(0, 3000))
            if host and rng.random() < .3:
                cut = rng.randint(4096, len(host) - 8192)
                before, after = host[cut - rng.randint(0, 4096):cut], host[cut:cut + 4096]
            scan = scan_release.Scanner(index, [])
            data2 = rng.randbytes(rng.randint(0, 50)) + WRAPS[how](before + piece + after)
            scan.content(data2, len(data2), 'x.dat', 'x.dat')
            count[group, how, 'cases'] += 1
            if any(rule in ('disc', 'game-code') and ('disc contents' in text or 'generated C' in text) for rule, _, text in scan.findings):
                count[group, how, 'found'] += 1
                continue
            pieces = content_index.plain(np.frombuffer(piece, np.uint8))
            windows = np.convolve(pieces, np.ones(33, int), 'valid') == 33
            if windows.all():
                count[group, how, 'plain'] += 1
            elif scan.allowed:
                count[group, how, 'known text or table'] += 1
            else:
                count[group, how, 'MISSED'] += 1
                missed.append((group, name, at, size, how, piece[:64].hex()))
    kinds = ('cases', 'found', 'plain', 'known text or table', 'MISSED')
    print(f'{"":26}' + ''.join(f'{k:>21}' for k in kinds))
    for group in ('disc', 'generated C'):
        for how in WRAPS:
            print(f'{group + ", " + how:26}' + ''.join(f'{count[group, how, k]:21}' for k in kinds))
    total = {k: sum(n for (_, _, x), n in count.items() if x == k) for k in kinds}
    print(f'{"all":26}' + ''.join(f'{total[k]:21}' for k in kinds))
    print(f'{len(sources) - len(small)} files; too short to hold 64 bytes: ' + (', '.join(f'{n} ({s})' for _, n, s in small) or 'none'))
    print(f'miss rate {len(missed) / max(1, total["cases"] - total["plain"] - total["known text or table"]):.4%}; '
          f'peak memory {resource.getrusage(resource.RUSAGE_SELF).ru_maxrss / 1024:.0f} MB')
    for m in missed[:20]:
        print('missed', *m)
    return 1 if missed else 0


if __name__ == '__main__':
    sys.exit(main())
