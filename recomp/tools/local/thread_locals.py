#!/usr/bin/env python3
"""D24N: do Windows objects agree about which variables belong to a thread?

A variable is thread-local (PSX_RL, psx_tls.h) in the object that defines it and
in every object that uses it, or the program is wrong: a use compiled without it
reads and writes one fixed place that no thread looks at. GNU ld refuses such a
link; lld for Windows makes it without a word. So every link of the game goes
through here first (game_code.link_program): ours and the one on the player's
computer.

What an object says is in its relocations. A thread-local variable is reached
by its offset in the thread's block (SECREL), anything else by an address.

    thread_locals.py OBJECT...      exit code 1 and the names when they disagree

Reads COFF objects for x86-64, also in archives. Only the Python standard library.
"""
import mmap
from pathlib import Path
import struct
import sys

SECREL = 0x0B           # IMAGE_REL_AMD64_SECREL
SECTION_NUMBER = 0x0A   # IMAGE_REL_AMD64_SECTION, only in debug information
EXTERNAL, WEAK = 2, 105
OVERFLOW = 0x01000000   # IMAGE_SCN_LNK_NRELOC_OVFL
BIG = bytes.fromhex('c7a1bad1eebaa94baf20faf66aa4dcb8')      # the class ID of the large object format
# The C runtime's own description of the thread's block.
RUNTIME = {'_tls_start', '_tls_end', '_tls_used', '_tls_index'}


class Mismatch(Exception):
    pass


def members(data, name):
    """(name, start, size) of every object: the file itself or an archive's members."""
    if data[:8] != b'!<arch>\n':
        yield name, 0, len(data)
        return
    at, long_names = 8, b''
    while at + 60 <= len(data):
        title, size = data[at:at + 16].rstrip(), int(data[at + 48:at + 58])
        if title == b'//':
            long_names = data[at + 60:at + 60 + size]
        elif title not in (b'/', b'/SYM64/', b'/<ECSYMBOLS>/'):
            if title[:1] == b'/' and title[1:].isdigit():
                title = long_names[int(title[1:]):].split(b'\n', 1)[0]
            yield f'{name}({title.decode("utf-8", "replace").rstrip("/")})', at + 60, size
        at += 60 + size + (size & 1)


def names(data, base, size, defined, used, name):
    """Adds what one object defines and uses. False when it is not such an object."""
    if size < 20:
        return False
    machine, sections, _, table, symbols, optional, _ = struct.unpack_from('<HHIIIHH', data, base)
    record, layout, special, start = 18, '<IHHBB', 0xFF00, base + 20 + optional     # up to 65279 sections, so not a signed number
    if machine == 0 and sections == 0xFFFF and data[base + 12:base + 28] == BIG:
        sections, table, symbols = struct.unpack_from('<III', data, base + 44)
        record, layout, special, start = 20, '<IIHBB', 0xFFFFFF00, base + 56
        machine = struct.unpack_from('<H', data, base + 6)[0]
    if machine != 0x8664:
        return False
    strings = base + table + symbols * record

    def text(raw):
        if raw[:4] == b'\0\0\0\0':
            at = strings + struct.unpack_from('<I', raw, 4)[0]
            return data[at:data.find(b'\0', at)].decode('utf-8', 'replace')
        return raw.rstrip(b'\0').decode('utf-8', 'replace')

    headers, local = [], []      # local: thread-local by section number
    for i in range(sections):
        raw = data[start + i * 40:start + i * 40 + 40]
        title = raw[:8].rstrip(b'\0')
        if title[:1] == b'/' and title[1:].isdigit():
            at = strings + int(title[1:])
            title = data[at:data.find(b'\0', at)]
        _, relocations, _, count, _, flags = struct.unpack_from('<IIIHHI', raw, 20)
        headers.append((title, relocations, count, flags))
        local.append(title == b'.tls' or title.startswith(b'.tls$'))
    table += base
    known = {}

    def symbol(index):
        """(name or None for the object's own, thread-local here or None where it is not defined here)"""
        if index not in known:
            at = table + index * record
            _, section, _, storage, _ = struct.unpack_from(layout, data, at + 8)
            title = text(data[at:at + 8])
            here = None if section == 0 else section < special and local[section - 1]
            known[index] = (title if storage in (EXTERNAL, WEAK) else None, here, title)
        return known[index]

    index = 0
    while index < symbols:
        title, here, _ = symbol(index)
        if title and here is not None:
            defined.setdefault(title, {}).setdefault(here, name)
        index += 1 + data[table + index * record + record - 1]
    for title, at, count, flags in headers:
        if not count or title.startswith(b'.debug'):
            continue
        at += base
        if flags & OVERFLOW and count == 0xFFFF:
            count = struct.unpack_from('<I', data, at)[0] - 1
            at += 10
        seen = {(target, kind == SECREL) for _, target, kind in struct.iter_unpack('<IIH', data[at:at + count * 10])
                if kind != SECTION_NUMBER}
        for target, by_thread in seen:
            title, here, shown = symbol(target)
            if shown in RUNTIME or shown.startswith('.'):    # a section's own name: its offsets say the same thing twice
                continue
            if title:
                used.setdefault(title, {}).setdefault(by_thread, name)
            elif here is not None and here != by_thread:
                raise Mismatch(f'{shown}: {name} contradicts itself')
    return True


def disagreements(paths):
    """Text lines, one for each variable the objects do not agree about; and
    the names that are thread-local."""
    defined, used, count = {}, {}, 0
    for path in paths:
        with open(path, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
            for name, at, size in members(data, Path(path).name):
                count += names(data, at, size, defined, used, name)
    if not count:
        raise Mismatch('no Windows object to look at')
    said = lambda yes: 'thread-local' if yes else 'one for all threads'
    lines = []
    for title in sorted(set(defined) | set(used)):
        views = {**{(yes, 'defined'): n for yes, n in defined.get(title, {}).items()},
                 **{(yes, 'used'): n for yes, n in used.get(title, {}).items()}}
        if len({yes for yes, _ in views}) > 1:
            lines.append(f'{title}: ' + ', '.join(f'{how} as {said(yes)} in {n}' for (yes, how), n in sorted(views.items(), reverse=True)))
    return lines, sorted(t for t, v in defined.items() if True in v and t not in RUNTIME)


def defined(path):
    """The names an object defines."""
    found = {}
    with open(path, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
        for name, at, size in members(data, Path(path).name):
            names(data, at, size, found, {}, name)
    return set(found)


def check(paths):
    lines, found = disagreements(paths)
    if lines:
        raise Mismatch('objects disagree about thread-local variables:\n' + '\n'.join(lines))
    return found


def main(argv):
    try:
        found = check(argv)
    except Mismatch as e:
        print(e, file=sys.stderr)
        return 1
    print(f'{len(argv)} files agree; {len(found)} thread-local names' + (': ' + ' '.join(found) if found else ''))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
