#!/usr/bin/env python3
"""D24N: the Windows x64 release program, cross-built on Linux with llvm-mingw
(github.com/mstorsjo/llvm-mingw, ucrt, the release for this computer).

    build_windows.py --llvm-mingw DIR --build DIR train
    build_windows.py --llvm-mingw DIR --build DIR merge PROFRAW...
    build_windows.py --llvm-mingw DIR --build DIR use

Whole-program and profile-guided optimization, as build_program.sh does for
Linux: `train` makes the program that counts, whole, with the generated game code
of this tree linked in (it is not for shipping); play it (pgo_train.py --wine)
and `merge` its counts; `use` makes the program that ships. The counts
of the game code go to BUILD/game-counts/game.profdata, for the player's compile.
pack_release.py --windows makes the download of it.
"""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
EXE = 'Duke_Nukem__Time_to_Kill_Recompiled.exe'
PROGRAM = 'program-pgo'


def run(*command, **kw):
    print('+', ' '.join(str(c) for c in command)[:400], flush=True)
    subprocess.run([str(c) for c in command], check=True, **kw)


def file_version(version):
    """Windows' four numbers, as CMakeLists.txt makes them: 0.1.0-alpha.1 is 0,1,0,1."""
    return ','.join((re.findall('[0-9]+', version) + ['0'] * 4)[:4])


def resource(name, title, version, work, tool, icon=True):
    """Icon, UTF-8 paths and version data of a small program of ours, as an object."""
    text = (ROOT / 'assets/windows/app.rc.in').read_text().replace('@CMAKE_CURRENT_SOURCE_DIR@', ROOT.as_posix())
    text = text.replace('@TTK_RC_VERSION@', file_version(version)).replace('@TTK_VERSION_TEXT@', version).replace('Duke Nukem: Time to Kill - Recompiled', title)
    if icon:
        text += f'\n1 ICON "{(ROOT / "assets/psxrecomp.ico").as_posix()}"\n'
    (work / f'{name}.rc').write_text(text)
    run(tool / 'x86_64-w64-mingw32-windres', '-O', 'coff', work / f'{name}.rc', work / f'{name}.res')
    return work / f'{name}.res'


def counts_for(text, root, build, deps=None):
    """Training counts as text, with the folders of this build. Clang names a static function by its whole source
    path; in another folder those functions, a third of the program, would lose their counts without a word."""
    moved = {}
    if trained := re.search(r'^(/.+)/src/ttk/[^/;]+;', text, re.M):
        moved[trained[1]] = root.as_posix()
    for old, name in set(re.findall(r'^(/.+)/([a-z0-9_]+-src)/', text, re.M)):
        new = deps / name if deps and (deps / name).is_dir() else build / PROGRAM / '_deps' / name
        moved[f'{old}/{name}'] = new.as_posix()
    if not moved:
        return text
    one = '|'.join(re.escape(old) for old in sorted(moved, key=len, reverse=True))
    return re.sub(f'({one})(?=/)', lambda m: moved[m[1]], text)


def counts_here(tools, build, deps):
    """BUILD/all.profdata for this build's folders. Its name has its hash: new counts compile everything again."""
    text, new = build / 'counts.txt', build / 'counts.profdata'
    run(tools / 'llvm-profdata', 'merge', '-text', '-o', text, build / 'all.profdata')
    text.write_text(counts_for(text.read_text(), ROOT, build, deps))
    run(tools / 'llvm-profdata', 'merge', '-o', new, text)
    text.unlink()
    named = build / f'counts-{hashlib.sha256(new.read_bytes()).hexdigest()[:12]}.profdata'
    for old in build.glob('counts-*.profdata'):
        if old != named:
            old.unlink()
    os.replace(new, named)
    return named


def configure(source, build, tools, *options):
    run('cmake', '-S', source, '-B', build, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', f'-DPython3_EXECUTABLE={sys.executable}', *options)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('step', choices=('train', 'merge', 'use'))
    p.add_argument('counts', nargs='*', type=Path, help='merge: the .profraw files')
    p.add_argument('--llvm-mingw', type=Path, required=True)
    p.add_argument('--build', type=Path, required=True)
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--deps', type=Path, help='unpacked sdl3-src and psx_libchdr-src, instead of a download')
    a = p.parse_args()
    tools, build = a.llvm_mingw.resolve() / 'bin', a.build.resolve()
    clang, build_env = tools / 'x86_64-w64-mingw32-clang', dict(os.environ, CMAKE_BUILD_PARALLEL_LEVEL=str(a.jobs))
    counts, version = build / 'game-counts/game.profdata', (ROOT / 'VERSION').read_text().strip()
    build.mkdir(parents=True, exist_ok=True)
    if a.step == 'merge':
        counts.parent.mkdir(exist_ok=True)
        run(tools / 'llvm-profdata', 'merge', '-o', build / 'all.profdata', *a.counts)
        # The player's compile needs the functions of the game code only.
        run(tools / 'llvm-profdata', 'merge', '-o', counts, '--function=^(func_8|psx_dispatch_game|psx_game_|dispatch_|ttk_ft_)', build / 'all.profdata')
        return 0

    # Paths of the build machine stay out of the programs (assertions, __FILE__).
    paths = f'-ffile-prefix-map={ROOT.parent}=. -ffile-prefix-map={build}=./build'
    cross = [f'-DCMAKE_TOOLCHAIN_FILE={ROOT / "cmake/mingw-w64-x86_64.cmake"}', f'-DLLVM_MINGW_ROOT={a.llvm_mingw.resolve()}']
    if a.deps:
        cross += [f'-DFETCHCONTENT_SOURCE_DIR_{n}={a.deps.resolve() / d}' for n, d in (('SDL3', 'sdl3-src'), ('PSX_LIBCHDR', 'psx_libchdr-src'))]
    # The recompiler: this computer's, for the key and the training code, and the one that ships.
    host = build / 'recompiler-host'
    configure(ROOT / 'psxrecomp/recompiler', host, tools, '-DPSXRECOMP_ENABLE_CHD=OFF')
    run('cmake', '--build', host, '--target', 'psxrecomp-game', 'psxrecomp-bios', '--parallel', a.jobs)
    if a.step == 'train':       # as build_program.sh: made by the recompiler of this source; `use` links the same OpenBIOS
        run(sys.executable, 'psxrecomp/psxrecomp_cli.py', 'generate', '--config', 'game.local.toml', '--project-root', ROOT, '--disc', 'disc/time-to-kill.cue',
            '--force-bios', cwd=ROOT, env=dict(os.environ, PSXRECOMP_GAME=str(host / 'psxrecomp-game'), PSXRECOMP_BIOS=str(host / 'psxrecomp-bios')))
    res = resource('recompiler', 'Duke Nukem: Time to Kill - Setup', version, build, tools, icon=False)
    configure(ROOT / 'psxrecomp/recompiler', build / 'recompiler', tools, *cross, '-DPSXRECOMP_ENABLE_CHD=OFF',
              f'-DCMAKE_C_FLAGS={paths}', f'-DCMAKE_CXX_FLAGS={paths}', f'-DCMAKE_EXE_LINKER_FLAGS=-static -s {res}')
    run('cmake', '--build', build / 'recompiler', '--target', 'psxrecomp-game', '--parallel', a.jobs)

    raw = '-fprofile-update=atomic'
    profile = f'-fprofile-generate -DPSX_COUNTING_BUILD {raw}' if a.step == 'train' else f'-fprofile-use={counts_here(tools, build, a.deps and a.deps.resolve())} -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date'
    link = '-fprofile-generate' if a.step == 'train' else ''
    tree = build / PROGRAM
    configure(ROOT, tree, tools, *cross, '-DPSX_STATIC_RUNTIME=ON', '-DPSX_DEBUG_TOOLS=ON', '-DPSX_RECOMP_UI=OFF',
              '-DPSX_ENABLE_VULKAN=OFF', '-DPSX_NETPLAY=OFF', '-DTTK_SPLIT_GAME_CODE=ON', f'-DTTK_RECOMPILER={host / "psxrecomp-game"}',
              f'-DCMAKE_C_FLAGS=-flto {paths} {profile}', f'-DCMAKE_CXX_FLAGS=-flto {paths} {profile}', f'-DCMAKE_EXE_LINKER_FLAGS={link}')
    run('cmake', '--build', tree, '--target', 'psx-runtime', '--parallel', a.jobs, env=build_env)
    if a.step == 'train':
        sys.path.insert(0, str(ROOT / 'tools/local'))
        import game_code
        made = build / 'game-train/game-code.o'
        run(sys.executable, ROOT / 'tools/local/game_code.py', 'build', '--recompiler', host / 'psxrecomp-game', '--jobs', a.jobs, '--optimize', '2',
            '--windows', '--gcc', clang, '--train', build / 'unused', '--objects', build / 'game-train', '--output', made)
        game_code.link_program(game_code.Compiler(clang, windows=True), tree / 'player-link', made, tree / EXE)
    res = resource('start', 'Duke Nukem: Time to Kill - Recompiled', version, build, tools)
    run(clang, '-O2', '-s', '-Wall', '-municode', '-mwindows', '-static', '-o', build / 'duke-ttk.exe', ROOT / 'tools/release/launcher.c', res)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
