#!/usr/bin/env python3
"""D24N: the Windows download from a finished release folder:

    python3 recomp/packaging/windows/build_zip.py --release FOLDER --output FOLDER --image game.bin

FOLDER is what tools/release/pack_release.py --windows wrote. The result: one .zip
that Windows opens by itself, and its SHA-256. It adds the license texts,
THIRD-PARTY.txt and CREDITS.txt. The folder and then the finished .zip are checked
by packaging/linux/scan_package.py's rules and these:

  debug     debug sections in a program or object of ours
  system    a program that needs a DLL that is neither packed nor part of
            Windows, or one of ours that opens a command window
  long      a path that leaves the player too little room (tools/local/player.py)

The contents check needs numpy, the owned disc, the generated C of this release and the
source of the recompiler (DNTTK_GENERATED and DNTTK_RECOMPILER, or recomp/generated and
recomp/psxrecomp/recompiler/src). Without one of them there is no download. Every build
also proves the check: a piece of a level file and a piece of the generated C lie in the
finished folder during its scan, and both must be found.

A finding stops it (exit 1; 2 when a check could not be done) and leaves no download
behind. The same folder gives the same bytes.
"""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import struct
import sys
import tempfile
import tomllib
import zipfile

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / 'linux'), str(HERE.parents[1] / 'tools/local')]
import disc_lab  # noqa: E402
import player  # noqa: E402
import scan_package  # noqa: E402
import scan_release  # noqa: E402

FOLDER = 'duke-ttk-recomp'
NAME = 'Duke-Nukem-Time-to-Kill-Recompiled'
SKIP = ('appimage', 'GCC-runtime-exception.txt', 'python-libraries.txt')
COMMON = 'CC-BY-4.0'       # of licenses/common: the others are the Linux compiler's
SYSTEM = re.compile(r'^(kernel32|user32|gdi32|shell32|advapi32|ole32|oleaut32|imm32|winmm|version|setupapi|opengl32|comdlg32|ws2_32|iphlpapi|dbghelp'
                    r'|dinput8|winspool|ntdll|bcrypt|propsys|rpcrt4|msvcrt|shlwapi|crypt32|pathcch|ucrtbase|wbemuuid|propsys|api-ms-win-[a-z0-9-]+)\.(dll|drv)$')
OURS = ('duke-ttk.exe', 'app/Duke_Nukem__Time_to_Kill_Recompiled.exe')
WINDOW = 2                 # IMAGE_SUBSYSTEM_WINDOWS_GUI
PUBLIC = [('app/toolchain/*', rb'/(?:build|tmp|root|src)/', "llvm-mingw's public build service"),
          ('app/program/lib*.a', rb'/(?:build|tmp|root|src)/', "llvm-mingw's public build service"),
          ('app/program/crt*.o', rb'/(?:build|tmp|root|src)/', "llvm-mingw's public build service"),
          ('app/toolchain/bin/lib[Lc]*.dll', rb'/opt/', 'places where Clang looks for other compilers')]
ALLOW = [('game-code', '*app/psxrecomp-game.exe', 'the recompiler holds the text it writes, not its result'),
         ('game-code', '*app/counts/game.profdata', 'how often each branch ran in training: function names (addresses) and numbers'),
         ('private', '*app/python/python3*.zip!pydoc_data/topics.pyc', "an example in Python's own help")]
THIRD = ('app/toolchain/', 'app/python/')
PIECE = 3000               # bytes planted for the trial
PLANTED = {'app/resources/planted-level.dat': 'disc', 'app/resources/planted-code.dat': 'game-code'}


class Pe:
    """Sections, needed DLLs and subsystem of a 64-bit Windows program."""
    def __init__(self, data):
        self.sections, self.needed, self.subsystem = [], [], 0
        at = struct.unpack_from('<I', data, 60)[0]
        if data[:2] != b'MZ' or data[at:at + 4] != b'PE\0\0':
            return
        count, optional = struct.unpack_from('<H', data, at + 6)[0], struct.unpack_from('<H', data, at + 20)[0]
        top = at + 24
        if struct.unpack_from('<H', data, top)[0] != 0x20b:
            return
        self.subsystem = struct.unpack_from('<H', data, top + 68)[0]
        rows = [struct.unpack_from('<8sIIII', data, top + optional + 40 * i) for i in range(count)]
        self.sections = [r[0].rstrip(b'\0').decode('latin1') for r in rows]

        def place(address):
            for _, size, start, raw, offset in rows:
                if start <= address < start + max(size, raw):
                    return address - start + offset
            raise ValueError('address outside the program')
        entry = struct.unpack_from('<I', data, top + 112 + 8)[0]
        row = place(entry) if entry else None
        while row and (name := struct.unpack_from('<I', data, row + 12)[0]):
            text = place(name)
            self.needed.append(data[text:data.find(b'\0', text)].decode('latin1').lower())
            row += 20


class WindowsScanner(scan_package.PackageScanner):
    def content(self, data, size, name, rel):
        super().content(data, size, name, rel)
        inner = self.inner(rel)
        if data[:2] == b'MZ':
            facts = Pe(data)
            if not inner.startswith(THIRD) and any(s.startswith(('.debug', '/')) for s in facts.sections):
                self.add('debug', rel, 'debug sections')
            if inner in OURS and facts.subsystem != WINDOW:
                self.add('system', rel, 'opens a command window')
            self.dlls.append((rel, facts.needed))
        elif inner == 'app/program/program.o' and re.search(rb'\.debug_(info|line|str)', data):
            self.add('debug', rel, 'debug sections')
        if inner.startswith('app/') and len(inner) - len('app') > player.IN_APP:
            self.add('long', rel, f'{len(inner)} characters, more than player.IN_APP allows')

    def package(self, top):
        self.dlls = []
        super().package(top)
        packed = {}
        for p in Path(top).rglob('*'):
            if p.suffix.lower() in ('.dll', '.pyd'):
                packed.setdefault(p.parent, set()).add(p.name.lower())
        for rel, needed in self.dlls:
            beside = packed.get((Path(top) / rel).parent, set())
            for library in needed:
                if library not in beside and not SYSTEM.match(library):
                    self.add('system', rel, f'needs {library}, which is not packed')


def use_windows_table():
    scan_package.table = lambda: tomllib.loads((HERE / 'components.toml').read_text(encoding='utf-8'))
    scan_package.PUBLIC_PATHS = [*scan_package.PUBLIC_PATHS, *PUBLIC]
    scan_release.ALLOW = [*scan_release.ALLOW, *ALLOW]


def third_party():
    lines = ['What is in this download, and its licenses', '', 'Who made what: CREDITS.txt.', '',
             'The license texts are in the folder "licenses", those of the packed compiler in',
             '"app/toolchain/licenses".', '']
    for c in scan_package.components():
        lines += [c['name'], '    License: ' + c['license']]
        if c['texts']:
            lines.append('    Texts:   ' + ', '.join(t[3:] if t.startswith('../') else 'licenses/' + t for t in c['texts']))
        lines.append('    Source:  ' + c['source'])
        if c.get('note'):
            lines.append('    Note:    ' + c['note'])
        lines.append('')
    return '\n'.join(lines)


def texts(target):
    """What the folder of pack_release.py has not: every license text and the two lists."""
    linux = HERE.parent / 'linux/licenses'
    for f in sorted(linux.rglob('*')):
        rel = f.relative_to(linux)
        if f.is_file() and rel.parts[0] not in SKIP and (rel.parts[0] != 'common' or rel.name == COMMON):
            (target / 'licenses' / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(f, target / 'licenses' / rel)
    for name, text in (('THIRD-PARTY.txt', third_party()), ('CREDITS.txt', scan_package.credits_text())):
        (target / name).write_text(text, encoding='utf-8', newline='\r\n')
    for f in (target / 'README.txt', *(target / 'game').glob('*.txt')):
        f.write_bytes(f.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))


class NotDone(Exception):
    """A check could not be made: no download."""


def compared(image):
    """What the contents are compared with, as (index, generated C files, the line for the report)."""
    if not image.is_file():
        raise NotDone(f'no disc image {image.name}')
    if scan_release.content_index is None:
        raise NotDone('the contents check needs numpy')
    generated = Path(os.environ.get('DNTTK_GENERATED') or scan_release.ROOT / 'generated')
    recompiler = Path(os.environ.get('DNTTK_RECOMPILER') or scan_release.ROOT / 'psxrecomp/recompiler/src')
    made = sorted(generated.glob('SLUS_005.83_full_*.c'))
    if not made or not (generated / 'SLUS_005.83_dispatch.c').is_file():
        raise NotDone('no generated C of the game: set DNTTK_GENERATED')
    sources = [p for p in recompiler.glob('*') if p.suffix in ('.cpp', '.h', '.hpp')]
    if not any(p.suffix == '.cpp' for p in sources):
        raise NotDone('no source of the recompiler: set DNTTK_RECOMPILER')
    try:
        index = scan_release.disc_windows(image, generated, recompiler)
    except ValueError as e:
        raise NotDone(str(e))
    if not index.files or not index.literals:
        raise NotDone('the index of the disc or of the recompiler is empty')
    files = [p for p in generated.iterdir() if p.suffix in ('.c', '.h')]
    return index, made, (f'compared with: disc image {image.name} ({len(index.files)} files), generated C ({len(files)} files, '
                         f'{sum(f.stat().st_size for f in files) / 1e6:.0f} MB), recompiler source ({len(sources)} files)')


def pieces(image, made):
    """A piece of a level file, and one of the generated C without the names that other rules look for."""
    disc = disc_lab.Disc(image)
    try:
        level = max((f for f in disc.files() if 'LEVEL' in f['path'].upper()), key=lambda f: f['size'], default=None)
        disc_piece = bytes(disc.read(level['lba'], level['size'])[4000:4000 + PIECE]) if level else b''
    finally:
        disc.close()
    code = max((part for f in made for part in scan_release.GAME_FUNC.split(f.read_bytes())), key=len)[:PIECE]
    if len(disc_piece) != PIECE or len(code) < 300 or scan_release.GAME_MARKERS.search(code):
        raise NotDone('no pieces for the trial')
    return dict(zip(PLANTED, (disc_piece, code)))


def scan(folder, disc, against, planted=(), show=print):
    """The findings. Planted files must each be found by the rule for their contents, and are not among them."""
    names = scan_release.private_names()
    found = WindowsScanner(disc, names)
    found.given = names
    found.package(folder)
    for rule, where, reason in sorted(set(found.allowed)):
        show(f'allowed  {rule:10} {where}: {reason}')
    findings = [f for f in found.findings if f[1] not in planted]
    for rule, where, text in findings:
        show(f'FOUND    {rule:10} {where}: {text}')
    for rel in planted:
        of_it = [(rule, text) for rule, where, text in found.findings if where == rel]
        wanted = {'disc': 'disc contents: ', 'game-code': 'generated C: '}[PLANTED[rel]]
        if [rule for rule, _ in of_it] != [PLANTED[rel]] or not of_it[0][1].startswith(wanted):
            raise NotDone(f'the check is blind: {rel} gave {of_it or "nothing"}')
        show(f'trial: refused, as it must be: {rel}: {of_it[0][1]}')
    show(against)
    show(f'{Path(folder).name}: {found.files - len(planted)} files, {found.bytes / 1e6:.0f} MB; {len(findings)} findings')
    return findings


def pack(folder, path):
    """Fixed times and order; the player's program must not depend on file modes."""
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(folder.rglob('*')):
            if f.is_file():
                info = zipfile.ZipInfo(f'{FOLDER}/{f.relative_to(folder).as_posix()}', (2020, 1, 1, 0, 0, 0))
                info.compress_type, info.external_attr = zipfile.ZIP_DEFLATED, 0o100644 << 16
                z.writestr(info, f.read_bytes())


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('--release', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--image', type=Path, required=True, help='the owned disc image, for the contents check')
    a = p.parse_args(argv)
    use_windows_table()
    try:
        return build(a)
    except NotDone as e:
        print(f'NO DOWNLOAD: {e}', file=sys.stderr)
        return 2


def build(a):
    version = (a.release / 'app/VERSION').read_text().strip()
    a.output.mkdir(parents=True, exist_ok=True)
    path = a.output / f'{NAME}-v{version}-Windows-x64.zip'      # as the Linux downloads (build_packages.py)
    for old in (path, path.with_name(path.name + '.sha256')):      # not left beside a refusal
        old.unlink(missing_ok=True)
    disc, made_c, against = compared(a.image)
    with tempfile.TemporaryDirectory(dir=a.output, prefix='.build-') as tmp:
        folder = Path(tmp) / FOLDER
        shutil.copytree(a.release, folder, ignore=lambda at, names: [n for n in names if Path(at) == a.release / 'game' and not n.endswith('.txt')])
        texts(folder)
        trial = pieces(a.image, made_c)
        for rel, data in trial.items():
            (folder / rel).write_bytes(data)
        if scan(folder, disc, against, trial):
            return 1
        for rel in trial:
            (folder / rel).unlink()
        made = Path(tmp) / path.name
        pack(folder, made)
        shutil.rmtree(folder)
        with zipfile.ZipFile(made) as z:
            z.extractall(Path(tmp) / 'again')
            names = z.namelist()
        if any(rel.rsplit('/', 1)[-1] in name for rel in trial for name in names):
            raise NotDone('a planted file is in the download')
        if scan(Path(tmp) / 'again', disc, against):
            return 1
        made.replace(path)
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    path.with_name(path.name + '.sha256').write_text(f'{digest}  {path.name}\n')
    print(f'{path.name}: {path.stat().st_size / 1e6:.1f} MB, SHA-256 {digest}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
