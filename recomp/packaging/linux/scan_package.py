#!/usr/bin/env python3
"""D24L: check a finished Linux download, or the folder it is made from.

    scan_package.py FILE-OR-FOLDER... [--image game.bin] [--require-disc]

Opens an .AppImage, .flatpak or .tar.gz without starting anything in it, and
looks at every file inside with tools/local/scan_release.py (disc data, game
code, packs, BIOS, saves, private names and paths, the developer's window
title). On top of that it fails on:

  build-path  a folder of the build machine inside a program or library
  debug       debug sections, symbol tables of our own programs, debug files; in the
              object the setup links, which needs its names, source paths and the
              optimizer's own code
  license     a component of components.toml without its license text, or a file
              that belongs to no component
  credits     CREDITS.txt is missing, is not what README.md says today, or leaves
              out a name of the "credits" list in components.toml
  system      a program that needs a newer glibc than GLIBC_MAX, or a library
              that is neither packed nor part of glibc
  owner       an account name or number in an archive's list of files
  empty       no release folder in it

Exits 1 with findings, 2 when the check itself could not be done.
"""
import argparse
import fnmatch
import gzip
import os
import re
import struct
import subprocess
import sys
import tarfile
import tempfile
import textwrap
import tomllib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / 'tools/local'))
import scan_release  # noqa: E402

GLIBC_MAX = (2, 35)      # Ubuntu 22.04; Debian 12 has 2.36
SYSTEM_LIBRARIES = re.compile(r'^(ld-linux-x86-64|libc|libm|libdl|libpthread|librt|libutil)\.so\.\d+$')
# A folder below one of the usual places to build in. Relative names (src/x.c)
# and paths of an installed system (/usr, /etc) are not findings.
BUILD_PATH = re.compile(rb'(?<![A-Za-z0-9_.+)}>*$~%\-/])/(?:src|dl|build|builds|builddir|work|workspace|workdir|root|repo|release|mnt|media|srv|opt'
                        rb'|data|github|__w|out|output|run/(?:user|build)|tmp|var/tmp|dev/shm)/[A-Za-z0-9_.+-]+/?[A-Za-z0-9_.+/-]*')
# (path in the release folder, pattern of the found text, reason)
PUBLIC_PATHS = [
    ('app/python/*', rb'/tmp/', "temporary names in Python's own library"),
    ('app/python/*', rb'/(?:build|tools)/', "python-build-standalone's public build service"),
    ('app/program/libc.so.6', rb'/dev/shm/sem\.', "glibc's place for semaphores"),
    ('app/toolchain/*', rb'/build/[a-z0-9.+-]+-[A-Za-z0-9]{6}/', "Ubuntu's public build service"),
]
DEBUG_SECTION = re.compile(r'^\.(z?debug_.*|gnu_debugdata|gdb_index|stab(str)?|gnu\.debuglto_.*|gnu\.lto_.*)$')
PROJECT = 'https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/blob/main/'
DEBUG_FILE = re.compile(r'\.(debug|dwo|dwp|pdb|dbg|gcno)$')
TEXT_MIN = 200


class Elf:
    """Section names, needed libraries: what readelf would say, for 64-bit files."""
    def __init__(self, data):
        self.sections, self.needed, self.strings, self.sources = [], [], b'', []
        if data[:4] != b'\x7fELF' or data[4] != 2 or data[5] != 1:
            return
        at, = struct.unpack_from('<Q', data, 40)
        size, count, names = struct.unpack_from('<HHH', data, 58)
        if at and at + 64 <= len(data):                # more sections than the header can count
            count = count or struct.unpack_from('<Q', data, at + 32)[0]
            names = names if names != 0xffff else struct.unpack_from('<I', data, at + 40)[0]
        if not at or not count or at + size * count > len(data):
            return
        rows = [struct.unpack_from('<IIQQQQIIQQ', data, at + size * i) for i in range(count)]
        table = data[rows[names][4]:rows[names][4] + rows[names][5]]
        self.sections = [table[r[0]:table.index(b'\0', r[0])].decode('ascii', 'replace') for r in rows]
        for r in rows:
            if r[1] == 2:                              # SHT_SYMTAB: names of source files
                strings = rows[r[6]]
                text = data[strings[4]:strings[4] + strings[5]]
                for o in range(r[4], r[4] + r[5], 24):
                    if data[o + 4] & 15 == 4:
                        name, = struct.unpack_from('<I', data, o)
                        self.sources.append(text[name:text.index(b'\0', name)].decode('utf-8', 'replace'))
            if r[1] == 6:                              # SHT_DYNAMIC
                strings = rows[r[6]]
                text = data[strings[4]:strings[4] + strings[5]]
                for o in range(r[4], r[4] + r[5], 16):
                    tag, value = struct.unpack_from('<qQ', data, o)
                    if tag == 0:
                        break
                    if tag == 1:                       # DT_NEEDED
                        self.needed.append(text[value:text.index(b'\0', value)].decode())
                self.strings = text


def table():
    return tomllib.loads((HERE / 'components.toml').read_text(encoding='utf-8'))


def components():
    return table()['component']


def credits_text():
    """CREDITS.txt: the Credits and Disclaimer of README.md, complete, as plain text with whole addresses."""
    readme = (HERE.parents[2] / 'README.md').read_text(encoding='utf-8')
    out = ['Duke Nukem: Time to Kill - Recompiled', '']
    for title in ('Credits', 'Disclaimer'):
        part = re.search(rf'^## {title}\n(.*?)(?=^## |\Z)', readme, re.M | re.S)
        if not part:
            raise ValueError(f'README.md has no section "{title}"')
        out += [title, '=' * len(title), '']
        text = re.sub(r'\[([^\]]+)\]\(((?:[^()\s]|\([^()\s]*\))+)\)',
                      lambda m: f'{" ".join(m[1].split())} ({m[2] if "://" in m[2] else PROJECT + m[2]})', part[1])
        for block in re.split(r'\n(?=- )|\n[ >]*\n', re.sub(r'\*\*|`', '', text).strip()):
            first, rest = ('- ', '  ') if block.startswith('- ') else ('  ', '  ') if block.startswith('  ') else ('', '')
            quote = '  ' if re.match(r'\s*>', block) else ''
            words = re.sub(r'^\s*(?:- |> ?)?', '', block, flags=re.M)
            for line in words.splitlines() if quote else [' '.join(words.split())]:
                out.append(textwrap.fill(line, 100, initial_indent=first + quote, subsequent_indent=rest + quote,
                                         break_long_words=False, break_on_hyphens=False))
            out.append('')
    return '\n'.join(out)


class PackageScanner(scan_release.Scanner):
    root = ''            # the release folder's place inside the package

    def inner(self, rel):
        return rel[len(self.root):] if rel.startswith(self.root) else rel

    def content(self, data, size, name, rel):
        super().content(data, size, name, rel)
        inner = self.inner(rel)
        if DEBUG_FILE.search(name):
            self.add('debug', rel, 'debug file')
        elf = data[:4] == b'\x7fELF'
        if elf:
            facts = Elf(data)
            found = [s for s in facts.sections if DEBUG_SECTION.match(s)]
            if found:
                self.add('debug', rel, 'debug sections: ' + ' '.join(found[:4]))
            joined = data[16:18] == b'\1\0' and fnmatch.fnmatch(inner, 'app/program/*.o')
            if '.symtab' in facts.sections and joined:
                self.allowed.append(('debug', rel, 'an object the setup links with the game needs its names'))
                paths = [s for s in facts.sources if '/' in s]
                if paths:
                    self.add('debug', rel, f'source paths in the symbol table: {paths[0]}')
            elif '.symtab' in facts.sections:
                if fnmatch.fnmatch(inner, 'app/python/*'):
                    self.allowed.append(('debug', rel, "names of Python's public functions"))
                else:
                    self.add('debug', rel, 'symbol table (strip it)')
            newest = max((tuple(map(int, v.split(b'.'))) for v in re.findall(rb'\0GLIBC_(\d+\.\d+)(?=[.\0])', facts.strings)), default=(0, 0))
            if newest > GLIBC_MAX:
                self.add('system', rel, f'needs glibc {newest[0]}.{newest[1]}, more than {GLIBC_MAX[0]}.{GLIBC_MAX[1]}')
            self.glibc = max(getattr(self, 'glibc', (0, 0)), newest)
            # The libraries in app/program are read by the linker and never loaded.
            for library in facts.needed if not fnmatch.fnmatch(inner, 'app/program/*') else ():
                self.wanted.append((rel, library))
        if elf or data[:2] == b'MZ' or name.endswith(('.pyc', '.a', '.o', '.gcda')):
            for m in BUILD_PATH.finditer(data):
                text = m.group()
                reason = next((r for p, t, r in PUBLIC_PATHS if fnmatch.fnmatch(inner, p) and re.match(t, text)), None)
                if reason:
                    if ('build-path', rel, reason) not in self.allowed:
                        self.allowed.append(('build-path', rel, reason))
                    continue
                self.add('build-path', rel, f'{text[:80].decode()} at {m.start():#x}')
                break

    def archive(self, path, name, rel):
        """A single compressed file (the Flatpak's software catalog entry) is opened too."""
        with path.open('rb') as f:
            single = f.read(2) == b'\x1f\x8b' and not tarfile.is_tarfile(path)
        if not single:
            return super().archive(path, name, rel)
        with tempfile.TemporaryDirectory(prefix='scan-package-') as tmp:
            try:
                self.member(gzip.open(path), tmp, 0, f'{rel}!{Path(rel).stem}')
            except (OSError, EOFError) as e:
                self.add('opaque', rel, f'compressed file that does not open ({type(e).__name__})')

    def package(self, top):
        """A whole unpacked package."""
        self.wanted = []
        top = Path(top)
        inside = [p.parents[1] for p in top.rglob('app/VERSION')]
        if len(inside) != 1:
            self.findings.append(('empty', '.', f'{len(inside)} release folders found, one expected'))
            self.folder(top)
            return
        root = inside[0]
        self.root = '' if root == top else root.relative_to(top).as_posix() + '/'
        self.folder(top)
        self.licenses(top, root)
        packed = {p.name for p in root.rglob('*.so*') if p.parent != root / 'app/program'}
        for rel, library in self.wanted:
            if library not in packed and not SYSTEM_LIBRARIES.match(library):
                self.add('system', rel, f'needs {library}, which is not packed')

    def licenses(self, top, root):
        appimage = (top / 'AppRun').exists()
        used = [c for c in components() if c['where'] == 'release' or appimage]
        for c in used:
            for text in c['texts']:
                path = root / 'licenses' / text
                if not path.is_file() or path.stat().st_size < TEXT_MIN:
                    self.add('license', self.root + os.path.normpath('licenses/' + text), f'license text missing: {c["name"]}')
        overview = root / 'THIRD-PARTY.txt'
        text = overview.read_text(encoding='utf-8') if overview.is_file() else ''
        for c in used:
            if c['name'] not in text:
                self.add('license', self.root + 'THIRD-PARTY.txt', f'does not name {c["name"]}')
        path = root / 'CREDITS.txt'
        text = path.read_text(encoding='utf-8', errors='replace') if path.is_file() else ''
        missing = [n for n in table()['credits'] if n not in ' '.join(text.split())]
        if not text:
            self.add('credits', self.root + 'CREDITS.txt', 'missing')
        elif missing:
            self.add('credits', self.root + 'CREDITS.txt', 'does not name ' + ', '.join(missing))
        elif text != credits_text():
            self.add('credits', self.root + 'CREDITS.txt', 'is not the Credits section of README.md')
        patterns = [p for c in used for p in c['files']]
        for path in sorted(root.rglob('*')):
            rel = path.relative_to(root).as_posix()
            if (path.is_file() or path.is_symlink()) and not any(fnmatch.fnmatchcase(rel, p) for p in patterns):
                self.add('license', self.root + rel, 'belongs to no component of components.toml')


# ---- Opening the downloads ------------------------------------------------------

def run(*command):
    subprocess.run([str(c) for c in command], check=True, stdout=subprocess.DEVNULL)


def image_offset(path):
    """Where the squashfs behind an AppImage's runtime starts: the end of the ELF."""
    with path.open('rb') as f:
        head = f.read(64)
        if head[:4] != b'\x7fELF' or head[8:11] != b'AI\x02':
            raise ValueError('not a type 2 AppImage')
        at, = struct.unpack_from('<Q', head, 40)
        size, count = struct.unpack_from('<HH', head, 58)
        f.seek(at + size * count)
        if f.read(4) != b'hsqs':
            raise ValueError('no squashfs behind the runtime')
    return at + size * count


def open_package(path, out, scan):
    name = path.name.lower()
    if name.endswith('.appimage'):
        offset = image_offset(path)
        owners = subprocess.run(['unsquashfs', '-o', str(offset), '-lln', str(path)], check=True, capture_output=True, text=True).stdout
        if any(re.match(r'^[-dlrwxst]{10} (?!0/0 )', line) for line in owners.splitlines()):
            scan.findings.append(('owner', path.name, 'files that do not belong to 0/0'))
        run('unsquashfs', '-q', '-n', '-no-xattrs', '-o', offset, '-d', out / 'x', path)
        with path.open('rb') as f:
            (out / 'runtime').write_bytes(f.read(offset))
        # The runtime itself: a public program, checked for paths and names only.
        side = PackageScanner(None, scan.given)
        side.wanted = []
        side.file(out / 'runtime', 'runtime')
        scan.findings += [f for f in side.findings if f[0] != 'opaque']
    elif name.endswith('.flatpak'):
        run('ostree', f'--repo={out / "repo"}', 'init', '--mode=bare-user-only')
        run('flatpak', 'build-import-bundle', out / 'repo', path)
        refs = subprocess.run(['ostree', f'--repo={out / "repo"}', 'refs'], check=True, capture_output=True, text=True).stdout.split()
        run('ostree', f'--repo={out / "repo"}', 'checkout', '-U', refs[0], out / 'x')
    elif name.endswith(('.tar.gz', '.tgz')):
        with tarfile.open(path) as t:
            members = t.getmembers()
            if any(m.uid or m.gid or m.uname not in ('', 'root') or m.gname not in ('', 'root') for m in members):
                scan.findings.append(('owner', path.name, 'account names or numbers in the archive'))
            t.extractall(out / 'x', filter='tar')
    else:
        raise ValueError('neither a folder nor an .AppImage, .flatpak or .tar.gz')
    return out / 'x'


def check(path, windows=None, names=None, show=print):
    """Scan one package or folder; returns the scanner."""
    names = scan_release.private_names() if names is None else names
    scan = PackageScanner(windows, names)
    scan.given = names
    with tempfile.TemporaryDirectory(prefix='scan-package-') as tmp:
        if path.is_dir():
            scan.package(path)
        else:
            scan.package(open_package(path, Path(tmp), scan))
            scan.name(path.name)
            raw = path.read_bytes()          # what the wrapping itself says, outside the packed files
            if scan.names and scan.names.search(raw):
                scan.findings.append(('private', path.name, 'account or host name in the package file'))
            if scan_release.HOME.search(raw) and any(a.lower() not in scan_release.PUBLIC_ACCOUNTS and len(a) > 3
                                                     for m in scan_release.HOME.findall(raw) for a in m if a):
                scan.findings.append(('private', path.name, 'home directory in the package file'))
        groups = {}
        for rule, where, reason in sorted(set(scan.allowed)):
            groups.setdefault((rule, reason), []).append(where)
        for (rule, reason), places in groups.items():
            show(f'allowed  {rule:10} {places[0]}' + (f' and {len(places) - 1} more' if len(places) > 1 else '') + f': {reason}')
        for rule, where, text in scan.findings:
            show(f'FOUND    {rule:10} {where}: {text}')
        glibc = '.'.join(map(str, getattr(scan, 'glibc', (0, 0))))
        show(f'{path.name}: {scan.files} files, {scan.bytes / 1e6:.0f} MB, needs glibc {glibc}; disc contents '
             + scan_release.contents_checked(windows) + f'; {len(scan.findings)} findings')
    return scan


def disc_table(image, required):
    """The disc's windows for the content check, or None without a disc."""
    if image and image.is_file():
        return scan_release.disc_windows(image)
    if image or required:
        raise ValueError('no disc image: the content check cannot run')
    return None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('packages', type=Path, nargs='+')
    ap.add_argument('--image', type=Path, help='the owned disc image (default: recomp/disc/time-to-kill.bin if present)')
    ap.add_argument('--require-disc', action='store_true')
    a = ap.parse_args(argv)
    default = HERE.parents[1] / 'disc/time-to-kill.bin'
    try:
        windows = disc_table(a.image or (default if default.is_file() else None), a.require_disc)
        bad = 0
        for path in a.packages:
            bad += len(check(path, windows).findings)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        print(f'the check could not be done: {e}', file=sys.stderr)
        return 2
    return 1 if bad else 0


if __name__ == '__main__':
    raise SystemExit(main())
