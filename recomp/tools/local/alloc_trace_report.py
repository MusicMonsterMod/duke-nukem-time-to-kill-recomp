#!/usr/bin/env python3
"""D23BD: summarize an allocation trace from run.py --trace-allocations.

Reads build-local/logs/alloc-*.log (the newest by default) and its .maps copy,
resolves the game's own return addresses with addr2line (other libraries are
shown as library+offset) and prints:

  - the logged bytes in each 10-second window, so a jump stands out;
  - the burst seconds (over 64 MiB allocated within one second);
  - the call stacks that allocated the most, overall or in a time range.

Times are CLOCK_MONOTONIC seconds, the clock of the session log's
[TTK memory] lines ("at <seconds>"). Example, the minute of a jump:

  python3 recomp/tools/local/alloc_trace_report.py --after 1254900 --before 1254960
"""
import argparse
import bisect
import collections
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
EVENT = re.compile(r't=([\d.]+) tid=(\d+) name=(\S*) (\w+) (\d+) \|(.*)')
SECOND = re.compile(r't=(\d+) second (\d+)')


def load_maps(path):
    spans = []
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) < 6 or 'x' not in parts[1]:
            continue
        lo, hi = (int(x, 16) for x in parts[0].split('-'))
        spans.append((lo, hi, int(parts[2], 16), parts[5]))
    spans.sort()
    return spans


def module_of(spans, starts, addr):
    i = bisect.bisect_right(starts, addr) - 1
    if i >= 0 and spans[i][0] <= addr < spans[i][1]:
        return spans[i]
    return None


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('log', nargs='?', type=Path, help='the trace (default: the newest build-local/logs/alloc-*.log)')
    p.add_argument('--after', type=float, default=0.0, help='only events at or after this monotonic second')
    p.add_argument('--before', type=float, default=float('inf'), help='only events before this monotonic second')
    p.add_argument('--top', type=int, default=12, help='how many stacks to list (default 12)')
    p.add_argument('--depth', type=int, default=8, help='frames shown a stack (default 8)')
    a = p.parse_args(argv)
    log = a.log or max((ROOT / 'build-local' / 'logs').glob('alloc-*.log'), key=lambda f: f.stat().st_mtime, default=None)
    if not log or not log.exists():
        raise SystemExit('no allocation trace (run.py --trace-allocations writes build-local/logs/alloc-*.log)')
    maps = Path(str(log) + '.maps')
    spans = load_maps(maps) if maps.exists() else []
    starts = [s[0] for s in spans]

    events, seconds = [], []
    for line in log.read_text(errors='replace').splitlines():
        m = EVENT.match(line)
        if m:
            t = float(m.group(1))
            if a.after <= t < a.before:
                events.append((t, m.group(3), m.group(4), int(m.group(5)), [int(x, 16) for x in m.group(6).split()]))
            continue
        m = SECOND.match(line)
        if m and a.after <= int(m.group(1)) < a.before:
            seconds.append((int(m.group(1)), int(m.group(2))))
    print(f'{log.name}: {len(events)} events, {sum(e[3] for e in events) / 2**20:.0f} MiB logged')

    # Resolve: the game's addresses through addr2line in one batch.
    exe_offsets, frames_of = {}, {}
    for e in events:
        for addr in e[4]:
            if addr in frames_of:
                continue
            span = module_of(spans, starts, addr)
            if not span:
                frames_of[addr] = hex(addr)
                continue
            lo, _, off, path = span
            base = min(s[0] - s[2] for s in spans if s[3] == path)
            rel = addr - base - 1   # a return address: the call is the byte before
            if path.endswith('Recompiled'):
                exe_offsets.setdefault(path, set()).add((addr, rel))
            frames_of[addr] = f'{Path(path).name}+{rel:#x}'
    for exe, pairs in exe_offsets.items():
        pairs = sorted(pairs, key=lambda x: x[1])
        out = subprocess.run(['addr2line', '-Cfpi', '-e', exe] + [hex(r) for _, r in pairs],
                             capture_output=True, text=True).stdout
        # -i prints inlined frames on extra lines starting with " (inlined by)"
        blocks, cur = [], []
        for line in out.splitlines():
            if line.startswith(' (inlined by)') and cur:
                cur.append(line.strip())
            else:
                if cur:
                    blocks.append(cur)
                cur = [line]
        if cur:
            blocks.append(cur)
        for (addr, _), block in zip(pairs, blocks):
            frames_of[addr] = block[0].replace(str(ROOT.parent) + '/', '')

    print('\nlogged bytes per 10 s window (MiB):')
    windows = collections.Counter()
    for e in events:
        windows[int(e[0] // 10) * 10] += e[3]
    for w in sorted(windows):
        if windows[w] >= 32 << 20:
            print(f'  {w:>10}  {windows[w] / 2**20:8.0f}')
    if seconds:
        print('\nburst seconds (all allocations, MiB):')
        for s, total in seconds:
            print(f'  {s:>10}  {total / 2**20:8.0f}')

    stacks = collections.defaultdict(lambda: [0, 0, set(), 0.0, 0.0])
    game = {addr for pairs in exe_offsets.values() for addr, _ in pairs}
    for t, name, kind, n, addrs in events:
        key = tuple(frames_of[x] for x in addrs[:a.depth])
        if not any(x in game for x in addrs[:a.depth]):   # a library's stack: who called it
            caller = next((x for x in addrs if x in game), None)
            if caller is not None:
                key += ('... called from ' + frames_of[caller],)
        s = stacks[key]
        s[0] += n
        s[1] += 1
        s[2].add(name)
        s[3] = s[3] or t
        s[4] = t
    print(f'\ntop {a.top} stacks by bytes:')
    for key, (total, count, names, first, last) in sorted(stacks.items(), key=lambda kv: -kv[1][0])[:a.top]:
        print(f'\n  {total / 2**20:.0f} MiB in {count} blocks, threads {",".join(sorted(names))}, t {first:.1f}-{last:.1f}')
        for f in key:
            print(f'    {f}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
