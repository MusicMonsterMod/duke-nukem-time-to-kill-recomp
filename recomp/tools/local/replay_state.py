"""Check that no new writable global escapes the redraw workers' per-thread state (D24M).

A redraw worker is a thread beside the live machine. Everything it may write,
and everything it reads that the game changes, has to be thread-local
(PSX_RL, PSX_RL_COPY, PSX_RL_OBJ in psx_replay_local.h). This reads the built
objects and lists every writable variable that all threads share. Those in
tests/local/replay-shared-state.txt were there when D24M was finished; a new one
fails until somebody has looked at it. The list is not proof that a name is safe:
what redraws write was found by tracing them and by reading the writers their code
can reach (documentation note of D24M), which a new name needs as well.

  replay_state.py            check the normal build
  replay_state.py --update   write the list again (look at the diff)
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LIST = ROOT / 'tests/local/replay-shared-state.txt'
TARGET = 'CMakeFiles/psx-runtime.dir/'
# Never run in a replay: the render thread's own copies of the GPU sources.
SKIP = ('render_copy/',)
NOT_COPIED = ' (per thread, not copied)'
SYMBOL = re.compile(r'^[0-9a-f]+ (.{7}) (\S+)\t[0-9a-f]+\s+(?:\.hidden )?(.+)$')


def shared(obj):
    out = subprocess.run(['objdump', '-tC', str(obj)], capture_output=True, text=True, check=True).stdout
    names = set()
    copied = set(re.findall(r'psx_rl_regm?_(\w+)', out))
    for line in out.splitlines():
        m = SYMBOL.match(line)
        if m and m[2].startswith(('.tbss', '.tdata')) and not m[3].startswith(('.', 'guard variable', '__tls_guard')):
            # Per thread, but a worker does not get the live value: right for scratch and keyed
            # caches, wrong for anything carried from one picture to the next.
            name = re.sub(r'\.\d+$', '', m[3].replace('(anonymous namespace)::', '').replace('[abi:cxx11]', ''))
            if name.split('::')[-1] not in copied:
                names.add(name + NOT_COPIED)
            continue
        if not m or m[1][6] != 'O':
            continue
        section, name = m[2], m[3]
        if not section.startswith(('.data', '.bss', '*COM*')) or section.startswith('.data.rel.ro'):
            continue
        if 'psx_rl_reg_' in name or 'psx_rl_regm_' in name or name.startswith(('guard variable', 'psx_rl::', 'vtable', 'typeinfo', 'DW.ref', 'std::')):
            continue
        name = name.replace('(anonymous namespace)::', '').replace('[abi:cxx11]', '')
        name = re.sub(r'\.(\d+|lto_priv.*|isra.*|part.*)$', '', name)
        names.add('(registration)' if re.fullmatch(r'v', name) else name)
    names.discard('(registration)')
    return names


def scan(build):
    base = Path(build) / TARGET
    found = {}
    for part in ('src', 'psxrecomp/runtime/src', 'generated'):
        for obj in sorted((base / part).rglob('*.o')):
            rel = obj.relative_to(base).as_posix()[:-2]
            if any(s in rel for s in SKIP):
                continue
            key = 'generated/' if part == 'generated' else rel
            names = shared(obj)
            if names:
                found.setdefault(key, set()).update(names)
    return found


def load(path=LIST):
    reviewed = {}
    for line in path.read_text(encoding='utf-8').splitlines():
        if line and not line.startswith('#'):
            key, name = line.split('\t', 1)
            reviewed.setdefault(key, set()).add(name)
    return reviewed


def save(found, path=LIST):
    head = ('# Writable variables all threads share (tools/local/replay_state.py, D24M).\n'
            '# A redraw worker must not write one, or read one the game changes while workers run.\n'
            '# (per thread, not copied): a worker starts without the live value; scratch, counters and keyed caches only.\n'
            '# ttk_base_path()::home: made once, guarded by the compiler. ttk::disc_palettes: filled under a once flag that every\n'
            '# drawing thread passes first; disc_palettes_loaded is stored with release and read with acquire.\n')
    rows = [f'{k}\t{n}\n' for k in sorted(found) for n in sorted(found[k])]
    path.write_text(head + ''.join(rows), encoding='utf-8')


def new(found, reviewed):
    return [(k, n) for k in sorted(found) for n in sorted(found[k] - reviewed.get(k, set()))]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=str(ROOT / 'build-local'))
    ap.add_argument('--update', action='store_true')
    a = ap.parse_args()
    found = scan(a.build)
    if not found:
        sys.exit('No objects in ' + a.build + ': build first (an LTO build has no usable symbols).')
    if a.update:
        save(found)
        print(sum(map(len, found.values())), 'variables written to', LIST.relative_to(ROOT))
        return 0
    fresh = new(found, load())
    for key, name in fresh:
        print(f'{key}: {name}' + ('' if name.endswith(NOT_COPIED) else ' is shared by every thread'))
    if fresh:
        print('If a redraw can write it, or reads it while the game changes it, declare it PSX_RL or\n'
              'PSX_RL_COPY (psx_replay_local.h); one that carries something from picture to picture needs\n'
              'PSX_RL_COPY. Otherwise add it: replay_state.py --update.')
    else:
        print('replay state: no new shared variable')
    return bool(fresh)


if __name__ == '__main__':
    sys.exit(main())
