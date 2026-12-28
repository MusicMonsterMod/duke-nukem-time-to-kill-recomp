#!/usr/bin/env python3
"""D24: check that a release folder holds nothing it must not ship.

    python3 recomp/tools/local/scan_release.py <folder> [--image game.bin]

Exits 1 with a list when it finds:
  disc       the disc image, its sectors or its files, by name, by header and,
             when the owned disc is available, by content anywhere in any file
  game-code  recompiler output: generated C, func_800xxxxx names, its marker
             strings, or a program with the game's code addresses all through it
  pack       the packs build_ttk_*.py makes from the disc
  bios       any BIOS image other than the pinned OpenBIOS
  save       memory cards, savestates, player settings, session logs, reports
  private    home directories, this computer's account and host names
  developer  the developer build's window title
  opaque     an archive this script cannot open (unpack it and scan the result)
Exits 2 when the scan itself could not be done.

Content check (content_index.py): every stretch of 64 bytes or more that is also
on the disc or in the generated C is found, from any place and at any offset. Only
empty space, short repeats and plain counts are not evidence; content_index.py says
exactly which. Nothing is sampled. KNOWN lists the few public or accepted tables, each by
its own hash. Zlib, gzip, bzip2, xz and Zstandard data inside any file is unpacked
and checked as well, and PNG pictures as their rows. The index is in memory only
and never written.
Limits: data that was changed is not recognized (other compression, encryption,
recoded pictures and sound, numbers written as text, compiled game code; the last has
its own rule). Without the disc, the name, header and marker rules still run and
the report says so.

The content check needs numpy; everything else is the standard library.
"""
import argparse
import bz2
import fnmatch
import getpass
import hashlib
import lzma
import mmap
import os
import re
import shutil
import socket
import struct
import subprocess
import sys
import tarfile
import tempfile
import zipfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
try:
    import content_index  # noqa: E402
except ImportError:         # no numpy: everything but the content check
    content_index = None
ROOT = HERE.parents[1]

# recomp/psxrecomp/bios/OpenBIOS.toml pins the same image (MIT, PCSX-Redux).
OPENBIOS_SHA256 = 'fabe498fbf224e4721f12f31b6f5fe0659205e341dc4e5c5f91b9bd1a1011c57'
BIOS_BYTES = 512 * 1024
SECTOR_SYNC = b'\x00' + b'\xff' * 10 + b'\x00'

# Magic -> pack, all made from the disc. The project's own art is in OWN_PACKS.
DISC_PACKS = {b'TTKSKY1\0': 'sky', b'TTKSKYM1': 'sky', b'TTKSKYC1': 'sky', b'TTKWALL1': 'walls',
              b'TTKCOS1\0': 'costume', b'TTKSND1\0': 'sound', b'TTKLOOK2': 'look', b'TTKHHG01': 'hhg',
              b'TTKFONT3': 'fonts', b'TTKUI1\0\0': 'ui', b'TTKICO2\0': 'inventory icons', b'TTKANIM1': 'animations',
              b'TTKLVL1\0': 'level pictures', b'TTKPALS1': 'palettes', b'TTKCORT1': 'forecourt faces', b'TTKTX01\0': 'texture samples'}
OWN_PACKS = {b'TTKDIG3\0', b'TTKMIS1\0', b'TTKSEC1\0'}

# (rule, path pattern, reason). Matched on the lower-case path in the release.
ALLOW = [
    ('pack', '*ttk-inv-digits.pack', 'digits from the CC0 Microfont'),
    ('pack', '*ttk-mission-items.pack', "the project's own item art"),
    ('pack', '*ttk-security-monitor.pack', "the project's own monitor art"),
    ('game-code', '*psxrecomp-game', 'the recompiler holds the text it writes, not its result'),
    ('game-code', '*src/ttk/fast_timing.h', 'includes the declarations made at setup'),
    ('game-code', '*app/counts/*.gcda', 'how often each branch ran in training: numbers only (pack_release.py checks the header)'),
]
# Account names in paths that name nobody: build services and documentation.
PUBLIC_ACCOUNTS = {b'runner', b'runneradmin', b'builder', b'build', b'user', b'username', b'name', b'you', b'me',
                   b'example', b'...', b'barney', b'linuxbrew', b'public', b'default', b'all'}

NAME_RULES = [
    ('disc', re.compile(r'\.(iso|img|cue|ccd|sub|chd|ecm|mds|mdf|nrg|pbp|cso)$'), 'disc image file'),
    ('disc', re.compile(r'^s[lc][eup][sm][_-]?\d{3}\.?\d{2}(;1)?$|^system\.cnf$'), 'disc program or boot file'),
    ('disc', re.compile(r'\.(str|xa|ovr|idf)(;1)?$|^cdfix\.dat$|^texactrl\.dat$|^fonts\.raw$|^db\d\d[ab]\.raw$'
                        r'|^level\d\d\.bin$|^db\d\d(mod|hie|lp)\.bin$|^demo\d+lp\.bin$'), 'disc file name'),
    ('disc', re.compile(r'^time-to-kill\.(bin|cue)$|^duke nukem.*\.bin$'), 'disc image file'),
    ('game-code', re.compile(r'^s[lc][eup][sm][_-]\d{3}\.\d{2}_.*\.(c|h|cpp|o|obj|json)$|^slus.*_(full_\d+|dispatch|decls)\.'),
     'recompiler output'),
    ('game-code', re.compile(r'^scph\d+_(full|dispatch).*\.(c|o|obj)$'), 'recompiled retail BIOS'),
    ('bios', re.compile(r'^(us-|ps-|psx-)*scph[-_]?\d+.*\.(bin|rom)$|^psxonpsp.*\.bin$'), 'retail BIOS file name'),
    ('save', re.compile(r'\.(mcd|mcr|mcs|gme|vmp|pst|srm|sav|psv)$'), 'memory card or savestate'),
    ('save', re.compile(r'^(settings\.toml|bios\.cfg|disc\.cfg|input\.ini|keybinds\.ini|state\.toml|game\.local\.toml'
                        r'|.*profiles?\.local\.json)$'), 'player settings'),
    ('save', re.compile(r'^(psx_last_run_report|psx_freeze_heartbeat|psx_cps_exit_trace|overlay_captures|overlay_fp'
                        r'|event_ring|dirty_insn_log|dirty_block_log|import-receipt)\.json$|\.log$|^core(\.\d+)?$|\.dmp$'),
     'session log or report'),
]

GAME_FUNC = re.compile(rb'(?<![0-9A-Za-z])_?func_80[01][0-9A-Fa-f]{5}(?![0-9A-Za-z])')
DEVELOPER = re.compile(rb'Local[ _-]Development')   # the old title of a developer build
GAME_MARKERS = re.compile(rb'Generated by PSXRecomp - dynamic dispatch table|SLUS_005\.83_decls\.h')
# Lines of notes and settings may name a few routines; code and programs may not.
PROSE = ('.md', '.txt', '.toml', '.json', '.html')
SONY = re.compile(rb'Sony Computer Entertainment Inc|Licensed +by\s+Sony Computer|'
                  rb'System ROM Version \d|PS-X Realtime Kernel')
HOME = re.compile(rb'(?<![A-Za-z0-9_.])/(?:home|Users)/([A-Za-z0-9_.-]+)|[A-Za-z]:[\\/]+Users[\\/]+([A-Za-z0-9_.-]+)', re.I)
HOME16 = re.compile(rb'[A-Za-z]\0:\0(?:[\\/]\0)+U\0s\0e\0r\0s\0(?:[\\/]\0)+((?:[A-Za-z0-9_.-]\0)+)'
                    rb'|/\0(?:h\0o\0m\0e|U\0s\0e\0r\0s)\0/\0((?:[A-Za-z0-9_.-]\0)+)', re.I)
# A little-endian word in the game's program text, as compiled game code holds
# them (every return address and jump target is one).
TEXT_LO, TEXT_HI = 0x80010000, 0x800c0000
TEXT_WORD = re.compile(rb'(?s)(?=([\x00\x04\x08\x0c\x10\x14\x18\x1c\x20\x24\x28\x2c\x30\x34\x38\x3c\x40\x44\x48\x4c'
                       rb'\x50\x54\x58\x5c\x60\x64\x68\x6c\x70\x74\x78\x7c\x80\x84\x88\x8c\x90\x94\x98\x9c\xa0\xa4'
                       rb'\xa8\xac\xb0\xb4\xb8\xbc\xc0\xc4\xc8\xcc\xd0\xd4\xd8\xdc\xe0\xe4\xe8\xec\xf0\xf4\xf8\xfc]'
                       rb'.[\x01-\x0b]\x80))')
TEXT_WORD_LIMIT = 12000

# Tables that are on the disc and in our files by nature: (length, SHA-256, reason). A match is excused when it is
# this table and at most 16 bytes around it.
KNOWN = [
    (128, 'b128878a4faf48a10681b904435430150bc932b420b87a5b4cf42ae2da5a0e63', "the movie decoder chip's cosine table, public hardware documentation"),
    (64, 'd34ad617de20553845be63f05333eb034e615af8b40866b9d7de0edefe7c1cce', "the movie decoder chip's standard quantization table, public hardware documentation"),
    (64, '70f8210b3e5c516a519a3522e526f1b5770bef3f466149425cc216e54dcc442d', "enemy_reach.inc: the original's number of enemies for each level, which our larger pool starts from"),
]
KNOWN_AROUND = 16
STREAMS = re.compile(rb'(?s)[\x08\x18\x28\x38\x48\x58\x68\x78](?=.)|\x1f\x8b\x08|BZh[1-9]1AY&SY|\xfd7zXZ\0|\x28\xb5\x2f\xfd|\x89PNG\r\n\x1a\n|PK\x03\x04')
STREAM_LIMIT, STREAM_DEPTH = 1 << 28, 3


def known(data, start, length):
    for size, digest, reason in KNOWN:
        if size <= length <= size + KNOWN_AROUND:
            for a in range(start, start + length - size + 1):
                if hashlib.sha256(data[a:a + size]).hexdigest() == digest:
                    return reason
    return None


def png_rows(data, at):
    """The rows of a PNG picture, unfiltered and without the filter bytes."""
    at, packed, head = at + 8, [], None
    while at + 8 <= len(data):
        size, kind = struct.unpack_from('>I4s', data, at)
        if kind == b'IHDR':
            head = struct.unpack_from('>IIBBBBB', data, at + 8)
        elif kind == b'IDAT':
            packed.append(data[at + 8:at + 8 + size])
        elif kind == b'IEND':
            break
        at += size + 12
    if not head or not packed:
        return b''
    raw = zlib.decompressobj().decompress(b''.join(packed), STREAM_LIMIT)
    width, _, depth, color, _, _, interlaced = head
    bits = depth * {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(color, 1)
    row, step = (width * bits + 7) // 8, max(1, bits // 8)
    if interlaced:
        return raw
    out, above = bytearray(), bytes(row)
    for a in range(0, len(raw) - row, row + 1):
        kind, line = raw[a], bytearray(raw[a + 1:a + 1 + row])
        if kind == 1:
            for i in range(step, row):
                line[i] = (line[i] + line[i - step]) & 255
        elif kind == 2:
            line = bytearray((x + y) & 255 for x, y in zip(line, above))
        elif kind in (3, 4):
            for i in range(row):
                left, up = line[i - step] if i >= step else 0, above[i]
                if kind == 3:
                    line[i] = (line[i] + (left + up) // 2) & 255
                else:
                    corner = above[i - step] if i >= step else 0
                    p = left + up - corner
                    line[i] = (line[i] + min((left, up, corner), key=lambda v: abs(p - v))) & 255
        out += line
        above = bytes(line)
    return bytes(out)


def streams(data):
    """(kind and offset, or the name of a zip member; content) of the compressed data inside a file."""
    end = 0
    for m in STREAMS.finditer(data):
        at, magic = m.start(), m.group()
        if at < end:
            continue
        out, used, first, member = b'', 0, 0, ''
        try:
            if magic[:4] == b'\x89PNG':
                kind, out = 'PNG', png_rows(data, at)
            elif len(magic) == 1:
                if (magic[0] << 8 | data[at + 1]) % 31 or data[at + 1] & 0x20:
                    continue
                kind, reader = 'zlib', zlib.decompressobj()
            elif magic[:2] == b'PK':
                # A member of a zip archive, also in the middle of a file.
                method, = struct.unpack_from('<H', data, at + 8)
                if method != 8:
                    continue                     # stored: the bytes are in view
                kind, reader, first = 'zip', zlib.decompressobj(-15), 30 + sum(struct.unpack_from('<HH', data, at + 26))
                used, member = first, data[at + 30:at + 30 + int.from_bytes(data[at + 26:at + 28], 'little')].decode('utf-8', 'replace')
            elif magic[0] == 0x1f:
                kind, reader = 'gzip', zlib.decompressobj(31)
            elif magic[:3] == b'BZh':
                kind, reader = 'bzip2', bz2.BZ2Decompressor()
            elif magic[0] == 0xfd:
                kind, reader = 'xz', lzma.LZMADecompressor()
            elif shutil.which('zstd'):
                kind = 'zstd'
                out = subprocess.run(['zstd', '-dcq', '--no-check'], input=data[at:], capture_output=True).stdout
            else:
                raise ValueError('Zstandard data, and no zstd program to open it')
            if kind not in ('PNG', 'zstd'):
                parts, size = [], 0
                while at + used < len(data) and not reader.eof:
                    block = data[at + used:at + used + (65536 if size else 4096)]
                    used += len(block)
                    try:
                        parts.append(reader.decompress(block))
                    except (zlib.error, lzma.LZMAError, OSError, EOFError, ValueError):
                        # What came out before the fault counts as well.
                        parts += _byte_by_byte(kind, data[at + first:at + used], size)
                        break
                    size += len(parts[-1])
                    if size > STREAM_LIMIT:
                        raise ValueError('more than 256 MB in one compressed stream')
                out = b''.join(parts)
                if reader.eof and kind not in ('zlib', 'zip'):
                    end = at + used - len(reader.unused_data)
        except (zlib.error, struct.error, OverflowError):
            continue
        if len(out) >= content_index.MIN_LENGTH:
            yield f'{kind}@{at:#x}' if not member else member, out


def _byte_by_byte(kind, data, done):
    """The part of a damaged deflate stream before the damage, after the first `done` bytes."""
    if kind not in ('zlib', 'gzip', 'zip'):
        return []
    reader, out = zlib.decompressobj({'zlib': 15, 'gzip': 31, 'zip': -15}[kind]), bytearray()
    try:
        for i in range(len(data)):
            out += reader.decompress(data[i:i + 1])
    except zlib.error:
        pass
    return [bytes(out[done:])]


def disc_windows(image, generated=None, recompiler=None):
    """The index of the owned disc, and of the C files in the folder `generated`; `recompiler` is the folder of
    the recompiler's source, which tells its own text from the game's. DNTTK_GENERATED and DNTTK_RECOMPILER name
    them for every tool that uses this check; else they are recomp/generated and recomp/psxrecomp/recompiler/src."""
    generated = generated or os.environ.get('DNTTK_GENERATED') or (ROOT / 'generated' if (ROOT / 'generated').is_dir() else None)
    made = sorted(p for p in Path(generated).iterdir() if p.suffix in ('.c', '.h')) if generated else []
    recompiler = Path(recompiler or os.environ.get('DNTTK_RECOMPILER') or ROOT / 'psxrecomp/recompiler/src')
    sources = sorted(p for p in recompiler.glob('*') if p.suffix in ('.cpp', '.h', '.hpp')) if made else []
    if generated and not (made and sources):
        raise ValueError(f'no generated C in {Path(generated).name}' if not made else 'the source of the recompiler is missing')
    if content_index is None:
        raise ValueError('the content check needs numpy')
    from disc_lab import Disc
    disc = Disc(image)
    try:
        return content_index.DiscIndex(disc, made, sources)
    finally:
        try:
            disc.close()
        except BufferError:        # numpy still looks at the mapping; it goes with the process
            pass


def private_names():
    """This computer's account and host names, and an untracked local list."""
    names = set()
    for get in (getpass.getuser, lambda: Path.home().name, socket.gethostname):
        try:
            names.add(get().split('.')[0])
        except (OSError, KeyError, RuntimeError):
            pass
    listed = Path.home() / '.config/dnttk/private-names'
    if listed.is_file():
        names |= set(listed.read_text(encoding='utf-8').split())
    names |= set(os.environ.get('DNTTK_PRIVATE_NAMES', '').replace(',', ' ').split())
    return sorted(n for n in names if len(n) >= 4 and n.lower().encode() not in PUBLIC_ACCOUNTS | {b'root', b'localhost'})


class Scanner:
    def __init__(self, windows=None, names=None):
        self.windows, self.findings, self.allowed, self.files, self.bytes = windows, [], [], 0, 0
        names = private_names() if names is None else names
        forms = [re.escape(n.encode()) for n in names] + [re.escape(n.encode('utf-16-le')) for n in names]
        self.names = re.compile(rb'(?i)(?<![A-Za-z0-9])(?:' + b'|'.join(forms) + rb')(?![A-Za-z0-9])') if forms else None

    def add(self, rule, path, text):
        for r, pattern, reason in ALLOW:
            if r == rule and fnmatch.fnmatch(path.lower(), pattern):
                self.allowed.append((rule, path, reason))
                return
        self.findings.append((rule, path, text))

    def folder(self, top, shown=''):
        top = Path(top)
        for folder, dirs, files in os.walk(top):
            dirs.sort()
            for name in sorted(files + [d for d in dirs if (Path(folder) / d).is_symlink()]):
                path = Path(folder) / name
                rel = shown + path.relative_to(top).as_posix()
                if path.is_symlink():
                    target = os.readlink(path)
                    if os.path.isabs(target):
                        self.add('private', rel, 'link to an absolute path')
                    if not path.exists():
                        continue
                    if not path.resolve().is_relative_to(top.resolve()):
                        self.add('opaque', rel, 'link out of the folder')
                    continue   # its target is scanned at its own place
                if path.is_file():
                    self.file(path, rel)

    def name(self, rel):
        name = rel.rsplit('/', 1)[-1].lower()
        for rule, pattern, text in NAME_RULES:
            if pattern.search(name):
                self.add(rule, rel, text)
        if self.names and self.names.search(rel.encode('utf-8', 'surrogateescape')):
            self.add('private', rel, 'private name in the file name')
        return name

    def file(self, path, rel):
        name = self.name(rel)
        size = path.stat().st_size
        self.files += 1
        self.bytes += size
        if not size:
            return
        with path.open('rb') as handle, mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as data:
            self.content(data, size, name, rel)
        self.archive(path, name, rel)

    def content(self, data, size, name, rel, depth=0):
        head = data[:16]
        # Disc image and disc files.
        if head[:12] == SECTOR_SYNC or data.find(SECTOR_SYNC) >= 0 and self.sectors(data):
            self.add('disc', rel, 'raw disc sectors')
        at = data.find(b'\x01CD001\x01')
        while at >= 0:
            if data[at + 8:at + 19] == b'PLAYSTATION' or at in (16 * 2048, 16 * 2352 + 24):
                self.add('disc', rel, 'disc volume descriptor')
                break
            at = data.find(b'\x01CD001\x01', at + 1)
        at = data.find(b'PS-X EXE' + b'\0' * 8)
        while at >= 0:
            if 0x80010000 <= int.from_bytes(data[at + 24:at + 28], 'little') < 0x80200000:
                self.add('disc', rel, f'PlayStation program at {at:#x}')
                break
            at = data.find(b'PS-X EXE' + b'\0' * 8, at + 1)
        # Packs.
        if head[:8] in DISC_PACKS:
            self.findings.append(('pack', rel, f'disc pack ({DISC_PACKS[head[:8]]})'))   # no name excuses it
        elif name.endswith('.pack') and head[:8] not in OWN_PACKS:
            self.findings.append(('pack', rel, 'unknown pack'))
        elif name.endswith('.pack'):
            self.add('pack', rel, "our own pack's header under an unknown name")
        # BIOS.
        pinned = size == BIOS_BYTES and hashlib.sha256(data).hexdigest() == OPENBIOS_SHA256
        if size == BIOS_BYTES and not pinned:
            self.add('bios', rel, '512 KiB image that is not the pinned OpenBIOS')
        elif name == 'openbios.bin' and not pinned:
            self.add('bios', rel, 'OpenBIOS image that is not the pinned one')
        m = SONY.search(data)
        if m and not pinned:
            self.add('bios', rel, f'Sony system text at {m.start():#x}')
        # Memory cards: "MC" and a frame checksum, 15 directory frames.
        if size >= 131072 and any(data[o:o + 2] == b'MC' and data[o + 127] == 0x0e and data[o + 128] in b'\x51\x52\x53\xa0\xa1\xa2\xa3'
                                  for o in (0, 0x40, 0x80, 0xf40) if o + 129 < size):
            self.add('save', rel, 'memory card')
        # Recompiled game code.
        m = GAME_MARKERS.search(data)
        if m:
            self.add('game-code', rel, 'recompiler marker: ' + m.group()[:40].decode())
        functions = set()
        for m in GAME_FUNC.finditer(data):
            functions.add(m.group())
            if len(functions) >= 5:
                break
        if functions and (len(functions) >= 5 or not name.endswith(PROSE)):
            self.add('game-code', rel, 'game function names, such as ' + min(functions).decode())
        if head[:4] in (b'\x7fELF', b'\xcf\xfa\xed\xfe') or head[:2] == b'MZ' or name.endswith(('.o', '.obj', '.a', '.lib')):
            words = {m.group(1) for m in TEXT_WORD.finditer(data)}
            if len(words) >= TEXT_WORD_LIMIT:
                self.add('game-code', rel, f'{len(words)} different game code addresses (limit {TEXT_WORD_LIMIT})')
        m = DEVELOPER.search(data)
        if m:
            self.add('developer', rel, f'"Local Development" at {m.start():#x}')
        # Private paths and names.
        seen = set()
        for pattern in (HOME, HOME16):
            for m in pattern.finditer(data):
                account = (m.group(1) or m.group(2)).replace(b'\0', b'').lower()
                if account not in PUBLIC_ACCOUNTS and account not in seen:
                    seen.add(account)
                    self.add('private', rel, f'home directory of an account at {m.start():#x}')
                if len(seen) >= 3:
                    break
        if self.names:
            m = self.names.search(data)
            if m:
                self.add('private', rel, f'account or host name of this computer at {m.start():#x}')
        if self.windows is not None:
            self.disc_content(data, rel)
            if depth < STREAM_DEPTH:
                try:
                    for inside, out in streams(data):
                        Scanner.content(self, out, len(out), name, f'{rel}!{inside}', depth + 1)
                except ValueError as e:
                    self.add('opaque', rel, str(e))

    def disc_content(self, data, rel):
        found = {False: [], True: []}
        for start, length, place in self.windows.matches(data):
            reason = known(data, start, length)
            if reason:
                self.allowed.append(('disc', f'{rel} at {start:#x}', reason))
                continue
            made, source = self.windows.told(place)
            if made and self.windows.written(data[start:start + length]):
                self.allowed.append(('game-code', f'{rel} at {start:#x}', "a text in the recompiler's published source"))
                continue
            found[made].append(f'{length} bytes at {start:#x} from {source}')
        for made, rule, text in ((False, 'disc', 'disc contents: '), (True, 'game-code', 'generated C: ')):
            if found[made]:
                more = len(found[made]) - 3
                self.findings.append((rule, rel, text + ', '.join(found[made][:3]) + (f' and {more} more' if more > 0 else '')))

    @staticmethod
    def sectors(data):
        at = data.find(SECTOR_SYNC)
        while at >= 0:
            if data[at + 15:at + 16] == b'\x02' and data[at + 2352:at + 2364] == SECTOR_SYNC:
                return True
            at = data.find(SECTOR_SYNC, at + 1)
        return False

    def archive(self, path, name, rel):
        with path.open('rb') as f:
            head = f.read(16)
        # Python packages and tar streams are opened; anything else is a finding.
        if head[:4] == b'PK\x03\x04':
            with tempfile.TemporaryDirectory(prefix='scan-release-') as tmp:
                try:
                    with zipfile.ZipFile(path) as z:
                        for n, info in enumerate(i for i in z.infolist() if not i.is_dir()):
                            self.member(z.open(info), tmp, n, f'{rel}!{info.filename}')
                except (zipfile.BadZipFile, NotImplementedError, RuntimeError, EOFError, ValueError) as e:
                    self.add('opaque', rel, f'zip archive that does not open ({type(e).__name__})')
            return
        if head[:2] == b'\x1f\x8b' or head[:3] == b'BZh' or head[:6] == b'\xfd7zXZ\0' or name.endswith('.tar'):
            with tempfile.TemporaryDirectory(prefix='scan-release-') as tmp:
                try:
                    with tarfile.open(path, 'r|*') as t:
                        for n, info in enumerate(t):
                            if info.isfile():
                                self.member(t.extractfile(info), tmp, n, f'{rel}!{info.name}')
                except (tarfile.TarError, EOFError, OSError) as e:
                    self.add('opaque', rel, f'compressed file that is not a tar archive ({type(e).__name__})')
            return
        if head[8:10] == b'AI' and head[:4] == b'\x7fELF':
            self.add('opaque', rel, 'AppImage: unpack it (--appimage-extract) and scan the result')
        elif head[:6] == b"7z\xbc\xaf'\x1c" or head[:4] in (b'(\xb5/\xfd', b'hsqs', b'Rar!', b'MSCF') or head[:7] == b'flatpak':
            self.add('opaque', rel, 'archive this script cannot open: unpack it and scan the result')

    def member(self, source, tmp, n, rel):
        """An archive member, under a name of ours: its own never touches the disk."""
        out = Path(tmp) / f'member-{n}'
        with source, out.open('wb') as f:
            while block := source.read(1 << 20):
                f.write(block)
        self.file(out, rel)
        out.unlink()


def contents_checked(windows):
    if windows is None:
        return 'NOT checked (no disc image)'
    return 'checked, generated C ' + ('checked' if getattr(windows, 'literals', b'') else 'NOT checked (no folder of it)')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('folder', type=Path)
    ap.add_argument('--image', type=Path, help='the owned disc image (default: recomp/disc/time-to-kill.bin if present)')
    ap.add_argument('--generated', type=Path, help='the folder of generated C (default: recomp/generated if present)')
    ap.add_argument('--require-disc', action='store_true', help='fail when no disc image is available')
    args = ap.parse_args(argv)
    if not args.folder.is_dir():
        print(f'{args.folder}: not a folder (unpack an archive first)', file=sys.stderr)
        return 2
    image, windows = args.image or ROOT / 'disc/time-to-kill.bin', None
    if image.is_file():
        try:
            windows = disc_windows(image, args.generated)
        except ValueError as e:
            print(f'{image.name}: {e}', file=sys.stderr)
            return 2
    elif args.image or args.require_disc:
        print('no disc image: the content check cannot run', file=sys.stderr)
        return 2
    scan = Scanner(windows)
    scan.folder(args.folder)
    if not scan.files:
        print('the folder is empty', file=sys.stderr)
        return 2
    for rule, path, reason in scan.allowed:
        print(f'allowed  {rule:9} {path}: {reason}')
    for rule, path, text in scan.findings:
        print(f'FOUND    {rule:9} {path}: {text}')
    print(f'{scan.files} files, {scan.bytes / 1e6:.0f} MB; disc contents '
          + contents_checked(windows)
          + f'; {len(scan.findings)} findings')
    return 1 if scan.findings else 0


if __name__ == '__main__':
    sys.exit(main())
