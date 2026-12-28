#!/usr/bin/env python3
"""D24J: a trimmed copy of the build system's GCC for the first start.

Copies the driver, the C compiler proper, the assembler, the linker, the shared
libraries they need and the few C headers the generated code includes into one
relocatable folder. It compiles C and links it with the program without anything
installed on the player's computer. Run on the (old) system the release is
built on; needs gcc and patchelf.

    pack_toolchain.py --output DIR [--gcc gcc]
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

LIBC_HEADERS = ('assert', 'limits', 'math', 'stdarg', 'stdbool', 'stddef', 'stdint', 'stdio', 'stdlib', 'string')
# The system's own C library is the only thing taken from the player's computer.
SYSTEM = re.compile(r'^(linux-vdso|ld-linux.*|libc|libm|libdl|libpthread|librt)\.so')
# Bare links: no C runtime files and no C library. The game's link names its own
# (link_program.py); the two shards' few calls resolve in the game that loads them.
SPECS = ''.join(f'*{name}:\n\n\n' for name in ('startfile', 'endfile', 'lib', 'libgcc'))


def out(*command):
    return subprocess.run(list(map(str, command)), capture_output=True, text=True, check=True).stdout.strip()


def libraries(binary):
    found = {}
    for line in out('ldd', binary).splitlines():
        m = re.match(r'\s*(\S+) => (/\S+)', line)
        if m and not SYSTEM.match(m.group(1)):
            found[m.group(1)] = Path(m.group(2))
    return found


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--gcc', default='gcc')
    a = p.parse_args()
    root = a.output
    if root.exists():
        shutil.rmtree(root)
    machine, version = out(a.gcc, '-dumpmachine'), out(a.gcc, '-dumpversion')
    private = root / 'lib/gcc' / machine / version
    tools = root / machine / 'bin'
    # The compiler proper: lib/gcc/... up to GCC 12, libexec/gcc/... in Ubuntu's later ones.
    inner = root / Path(out(a.gcc, '-print-prog-name=cc1')).parent.relative_to('/usr')
    for d in (root / 'bin', private / 'include', inner, tools, root / 'lib', root / 'include'):
        d.mkdir(parents=True, exist_ok=True)
    programs = {root / 'bin/gcc': shutil.which(a.gcc), inner / 'cc1': out(a.gcc, '-print-prog-name=cc1'),
                inner / 'liblto_plugin.so': out(a.gcc, '-print-file-name=liblto_plugin.so'),
                inner / 'collect2': out(a.gcc, '-print-prog-name=collect2'),
                tools / 'as': shutil.which(out(a.gcc, '-print-prog-name=as')),
                tools / 'ld': shutil.which(out(a.gcc, '-print-prog-name=ld'))}
    shared = {}
    for target, source in programs.items():
        shutil.copy2(os.path.realpath(source), target)
        shared.update(libraries(target))
    for name, source in shared.items():
        shutil.copy2(os.path.realpath(source), root / 'lib' / name)
        subprocess.run(['patchelf', '--set-rpath', '$ORIGIN', root / 'lib' / name], check=True)
    for target in programs:
        up = os.path.relpath(root / 'lib', target.parent)
        if libraries(target):
            subprocess.run(['patchelf', '--set-rpath', f'$ORIGIN/{up}', target], check=True)
    # The headers those C library headers pull in, in their own layout.
    with tempfile.TemporaryDirectory() as tmp:
        probe = Path(tmp) / 'probe.c'
        probe.write_text(''.join(f'#include <{n}.h>\n' for n in LIBC_HEADERS))
        listed = out(a.gcc, '-M', '-O2', probe).replace('\\\n', ' ').split()[2:]
    own = os.path.realpath(out(a.gcc, '-print-file-name=include'))
    for name in listed:
        real = os.path.realpath(name)
        if real.startswith(own + '/'):
            target = private / 'include' / os.path.relpath(real, own)
        else:
            rest = re.sub(rf'^/usr/include/({re.escape(machine)}/)?', '', os.path.normpath(name))
            target = root / 'include' / rest
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(real, target)
    (private / 'specs').write_text(SPECS)
    (root / 'lib/libm.a').write_bytes(b'!<arch>\n')   # an empty archive for "-lm"
    (private / 'libm.a').write_bytes(b'!<arch>\n')
    # License texts, and the exact source packages (GPL: the release names where they are).
    notices, sources = root / 'licenses', set()
    notices.mkdir()
    owners = [out('dpkg', '-S', '*/' + Path(os.path.realpath(f)).name).split(': ')[0].split(',')[0]
              for f in [*programs.values(), *shared.values()]] + ['libc6-dev', 'linux-libc-dev', 'libgcc-13-dev',
              'libc6', 'zlib1g-dev', 'libstdc++-13-dev']     # and what a link needs (link_program.py)
    for package in sorted({o.split(':')[0] for o in owners}):
        sources.add(out('dpkg-query', '-W', '-f', '${source:Package} ${source:Version}\\n', package).splitlines()[0])
        shutil.copy2(os.path.realpath(f'/usr/share/doc/{package}/copyright'), notices / f'{package}.txt')
    (notices / 'SOURCES.txt').write_text(
        'These programs, libraries and headers are unchanged parts of Ubuntu 22.04 (only their library\n'
        'search path is set). Their source packages, at https://launchpad.net/ubuntu/+source/NAME/VERSION ;\n'
        'the compiler (~ppa in its version) at https://launchpad.net/~ubuntu-toolchain-r/+archive/ubuntu/test :\n\n'
        + '\n'.join(sorted(sources)) + '\n')
    (root / 'VERSION').write_text(out(a.gcc, '--version').splitlines()[0] + '\n' + out(programs[tools / 'ld'], '--version').splitlines()[0] + '\n')
    total = sum(f.stat().st_size for f in root.rglob('*') if f.is_file())
    print(f'{root}: {total / 1e6:.1f} MB, {(root / "VERSION").read_text().strip()}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
