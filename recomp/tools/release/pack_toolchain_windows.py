#!/usr/bin/env python3
"""D24N: a trimmed llvm-mingw for the first start on Windows.

    pack_toolchain_windows.py --llvm-mingw DIR --windows DIR --output DIR

--llvm-mingw is the release for this computer (it finds the headers the generated
code includes), --windows the unpacked release that runs on Windows x64, of
the same version. The result compiles C and links it with nothing installed on the
player's computer; pack_toolchain.py is the same for Linux.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pack_toolchain import LIBC_HEADERS  # noqa: E402

TARGET = 'x86_64-w64-mingw32'
SOURCES = '''The programs, libraries and headers in this folder are unchanged files of llvm-mingw {release}
(UCRT), https://github.com/mstorsjo/llvm-mingw/releases/tag/{release} . Its sources:

{versions}

LLVM, Clang, LLD, compiler-rt, libc++, libunwind   https://github.com/llvm/llvm-project
MinGW-w64 headers, start files, winpthreads        https://github.com/mingw-w64/mingw-w64

The scripts at the llvm-mingw address above name the exact revisions and build all of it.
'''


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ('llvm-mingw', 'windows', 'output'):
        p.add_argument(f'--{name}', type=Path, required=True)
    p.add_argument('--release', help='its tag (default: from the folder name llvm-mingw-TAG-...)')
    a = p.parse_args()
    host, source, root = a.llvm_mingw.resolve(), a.windows.resolve(), a.output
    if root.exists():
        p.error(f'{root} exists')
    release = a.release or source.name.split('-')[2]
    clang = next((source / 'bin').glob('clang-[0-9]*.exe'))
    version = clang.stem.split('-')[1]
    inner = f'lib/clang/{version}'
    wanted = [f'bin/{clang.name}', 'bin/ld.lld.exe', 'bin/mingw32-common.cfg', 'bin/x86_64-w64-windows-gnu.cfg',
              *(f'bin/{n}.dll' for n in ('libc++', 'libclang-cpp', f'libLLVM-{version}', 'libunwind', 'libwinpthread-1')),
              f'{inner}/lib/windows/libclang_rt.builtins-x86_64.a',
              # What the link of a small library (the two native routines) takes.
              *(f'{TARGET}/lib/{n}' for n in ('dllcrt2.o', 'crtbegin.o', 'crtend.o', *(f'lib{n}.a' for n in (
                  'mingw32', 'mingwex', 'moldname', 'msvcrt', 'm', 'unwind', 'advapi32', 'shell32', 'user32', 'kernel32'))))]
    with tempfile.TemporaryDirectory() as tmp:
        probe = Path(tmp) / 'probe.c'
        probe.write_text(''.join(f'#include <{n}.h>\n' for n in LIBC_HEADERS))
        for level in ('-O1', '-O2'):
            text = subprocess.run([host / f'bin/{TARGET}-clang', '-M', level, probe], capture_output=True, text=True, check=True).stdout
            for name in text.replace('\\\n', ' ').split()[2:]:
                path = Path(name).resolve()
                # Both keep the C headers in a folder all targets share, under other names.
                name = path.relative_to(host).as_posix()
                if name.startswith(('generic-w64-mingw32/', 'include/')):
                    name = 'include/' + name.split('include/', 1)[1]
                wanted.append(name)
    for name in dict.fromkeys(wanted):
        target = root / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source / name, target)
    notices = root / 'licenses'
    notices.mkdir()
    shutil.copyfile(source / 'LICENSE.TXT', notices / 'LLVM.txt')
    for f in sorted((source / TARGET / 'share/mingw32').glob('COPYING*')):
        if 'winstorecompat' not in f.name:
            shutil.copyfile(f, notices / (f.name if f.suffix == '.txt' else f.name + '.txt'))
    said = subprocess.run([host / 'bin/clang', '--version'], capture_output=True, text=True, check=True).stdout.splitlines()[0]
    (notices / 'SOURCES.txt').write_text(SOURCES.format(release=release, versions=said))
    (root / 'VERSION').write_text(f'llvm-mingw {release} ucrt; {said.split(" (")[0]}\n')
    files = [f for f in root.rglob('*') if f.is_file()]
    print(f'{root}: {len(files)} files, {sum(f.stat().st_size for f in files) / 1e6:.1f} MB, {(root / "VERSION").read_text().strip()}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
