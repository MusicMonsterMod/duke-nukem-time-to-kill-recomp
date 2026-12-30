#!/usr/bin/env python3
"""D24K: the release folder, from finished parts. No game code and nothing of
the disc goes in; scan_release.py checks that afterwards.

    pack_release.py --build DIR --toolchain DIR --python DIR --output DIR

--build is build_program.sh's folder, --toolchain pack_toolchain.py's and
--python an unpacked python-build-standalone "install_only_stripped" archive.
The folder it writes is complete: an AppImage, an archive or a Flatpak wraps it
as it is.

--windows makes the one for Windows, on Linux: --build is build_windows.py's folder,
--toolchain pack_toolchain_windows.py's, --python the unpacked "embeddable" archive of
python.org.
"""
import argparse
import ast
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
LOCAL = ROOT / 'tools/local'
sys.path.insert(0, str(LOCAL))
import game_code  # noqa: E402
import setup_engine  # noqa: E402

PROGRAM = 'Duke_Nukem__Time_to_Kill_Recompiled'
# Standard library parts nothing here uses.
UNUSED = ('test', 'tests', 'idlelib', 'tkinter', 'turtledemo', 'ensurepip', 'lib2to3', 'pydoc_data', 'site-packages',
          'unittest', 'venv', 'distutils', 'sqlite3', 'dbm', 'curses', 'wsgiref', 'xmlrpc', 'turtle.py', 'pydoc.py',
          'doctest.py', 'asyncio', 'multiprocessing', 'xml', 'unittest', '__pycache__')
UNUSED_MODULES = ('config-', '_test', '_xxtest', '_tkinter', 'xxlimited', '_sqlite3', '_dbm', '_gdbm', 'readline', '_curses',
                  '_codecs_', '_decimal', '_ssl', '_uuid', 'pyexpat', '_elementtree', '_asyncio', '_multiprocessing', '_crypt',
                  'nis', 'ossaudiodev', '_zoneinfo', '_xxsub', '_xxinterp', 'audioop')
ASSETS = ('psxrecomp.png', 'ui/setup/background.png', 'ui/setup/letters.png', 'ui/fonts/microfont/3x5-Microfont_1D.png', 'ui/item-frame.png', 'ui/items/gadget-medkit.png',
          'ui/items/hud-steroids.png', 'sky/la-skyline.png', 'hidden-levels/true-grit-totem-wing.png',
          'props/cart-skull.png')
OWN_PACKS = ('ttk-inv-digits.pack', 'ttk-mission-items.pack', 'ttk-security-monitor.pack')


def copy(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)


def scripts():
    """player.py, the pack builders and every tools/local module they import."""
    todo, seen = ['player', *(Path(b).stem for b, _, _ in setup_engine.PACKS)], set()
    while todo:
        name = todo.pop()
        if name in seen or not (LOCAL / f'{name}.py').is_file():
            continue
        seen.add(name)
        for node in ast.walk(ast.parse((LOCAL / f'{name}.py').read_text())):
            if isinstance(node, ast.Import):
                todo += [a.name.split('.')[0] for a in node.names]
            elif isinstance(node, ast.ImportFrom) and node.module and not node.level:
                todo.append(node.module.split('.')[0])
    return sorted(seen - {'optimized_build'})   # a developer build's label


def runtime_headers():
    """What compile_overlays.py's C includes, followed through the headers."""
    return game_code.headers(ROOT, [*game_code.HEADERS, 'overlay_api.h', 'overlay_codegen_hash.h', 'overlay_dispatch_preamble.c.inc', 'overlay_export_win.h'])


def release_config(text):
    """game.local.toml without the developer's names."""
    out = re.sub(r'\A(#[^\n]*\n)+', '# Duke Nukem: Time to Kill - Recompiled\n', text)
    out = re.sub(r'^disc = .*$', 'disc = ""', out, flags=re.M)
    return out


# Libraries of Python for Windows nothing here uses. (_socket and select: the debug client.)
UNUSED_WINDOWS = ('_asyncio', '_bz2', '_decimal', '_elementtree', '_hashlib', '_multiprocessing', '_overlapped', '_remote_debugging',
                  '_sqlite3', '_ssl', '_uuid', '_zoneinfo', '_zstd', 'libcrypto', 'libssl', 'libtommath', 'pyexpat', 'sqlite3', 'winsound', 'python.cat')
WINDOWS_PATHS = ('.', '..\\tools\\local', '..\\psxrecomp\\tools')


def pack_python_windows(source, target):
    """The files as they come. The ._pth file names the only folders this Python looks in."""
    paths = next(source.glob('python3*._pth'))
    for f in sorted(source.iterdir()):
        if f != paths and f.name != 'LICENSE.txt' and not f.name.startswith(UNUSED_WINDOWS):
            copy(f, target / f.name)
    (target / paths.name).write_text('\n'.join((f'{paths.stem}.zip', *WINDOWS_PATHS)) + '\n')


def pack_python(source, target):
    lib = next((source / 'lib').glob('python3.*'))
    copy(source / 'bin' / lib.name, target / 'bin/python3')
    shutil.copytree(lib, target / 'lib' / lib.name, ignore=lambda folder, names: [
        n for n in names if n in UNUSED or n.startswith(UNUSED_MODULES)])
    python = str((source / 'bin' / lib.name).resolve())
    # Compiled once here: the folder is read-only for the player.
    subprocess.run([python, '-m', 'compileall', '-q', '-b', '-s', str(target), '--invalidation-mode', 'unchecked-hash',
                    str(target / 'lib' / lib.name)], check=True)
    for f in (target / 'lib' / lib.name).rglob('*.py'):
        f.unlink()
    return python


def source_of(program, project):
    path = Path(re.search(rf'^{project}_SOURCE_DIR:STATIC=(.+)$', (program / 'CMakeCache.txt').read_text(), re.M)[1])
    return path if path.is_dir() else program / '_deps' / path.name      # built in a container: another name there


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ('build', 'toolchain', 'python', 'output'):
        p.add_argument(f'--{name}', type=Path, required=True)
    p.add_argument('--version')
    p.add_argument('--program', default='program', help='its tree in the build folder (program-pgo: the optimized one)')
    p.add_argument('--counts', type=Path, help='training counts of the game code (NAME.gcda)')
    p.add_argument('--windows', action='store_true')
    a = p.parse_args()
    exe = '.exe' if a.windows else ''
    out, app = a.output, a.output / 'app'
    if out.exists():
        if not (app / 'VERSION').is_file() and any(out.iterdir()):
            p.error(f'{out} is not a release folder')
        shutil.rmtree(out)
    app.mkdir(parents=True)
    (app / 'VERSION').write_text((a.version or (ROOT / 'VERSION').read_text().strip()) + '\n')
    program = a.build / a.program
    copy(a.build / f'duke-ttk{exe}', out / f'duke-ttk{exe}')
    for source in (program / f'{PROGRAM}{exe}', a.build / f'recompiler/psxrecomp-game{exe}'):
        if a.windows:            # linked without symbols
            copy(source, app / source.name)
        else:
            subprocess.run(['strip', '-o', str(app / source.name), str(source)], check=True)
    shutil.copytree(program / 'player-link', app / setup_engine.PROGRAM)
    shutil.copytree(a.toolchain, app / 'toolchain', symlinks=True)
    if not a.windows and os.uname().machine == 'x86_64' and not game_code.thread_flags(app / 'toolchain/bin/gcc'):
        raise SystemExit('pack_release.py: the packed compiler does not take game_code.THREAD_FLAGS; the game would be slower')
    python = pack_python_windows(a.python, app / 'python') if a.windows else pack_python(a.python, app / 'python')

    # The source tree's layout, so the tools find their files as they do there.
    for name in scripts():
        copy(LOCAL / f'{name}.py', app / 'tools/local' / f'{name}.py')
    copy(ROOT / 'psxrecomp/tools/compile_overlays.py', app / 'psxrecomp/tools/compile_overlays.py')
    for name in runtime_headers():
        copy(ROOT / game_code.INCLUDE / name, app / game_code.INCLUDE / name)
    for name in (game_code.ENTRY, game_code.TIMING, game_code.SEEDS, game_code.PROFILE, 'src/ttk/input_bindings.def', 'src/ttk/pad_bindings.def'):
        copy(ROOT / name, app / name)
    if a.counts:
        for f in sorted(a.counts.glob('*.profdata' if a.windows else '*.gcda')):
            if not f.read_bytes().startswith(b'\xfflprofi\x81' if a.windows else b'adcg'):
                raise SystemExit(f'{f} is no file of training counts')
            copy(f, app / setup_engine.COUNTS / f.name)
        setup_engine.write_json(app / 'counts.json', {f.name: game_code.digest(f) for f in sorted((app / setup_engine.COUNTS).iterdir())})
    for name in ASSETS:
        copy(ROOT / 'assets' / name, app / 'assets' / name)
    (app / setup_engine.CONFIG).write_text(release_config((ROOT / 'game.local.toml').read_text()))
    if python:
        subprocess.run([python, '-m', 'compileall', '-q', '-s', str(app), '--invalidation-mode', 'unchecked-hash',
                        str(app / 'tools/local')], check=True)

    # Copied into the player's home folder at setup.
    resources = app / 'resources'
    copy(ROOT / 'assets/psxrecomp.png', resources / 'assets/psxrecomp.png')
    for name, source in {'atlas': 'atlas', 'lights': 'lights', 'streamer': 'audio/streamer'}.items():
        shutil.copytree(ROOT / 'assets' / source, resources / name)
    for name in ('bios', 'mods'):
        shutil.copytree(program / name, resources / name)
    for name in OWN_PACKS:
        copy(program / name, resources / name)
    copy(ROOT / 'game_options.toml', resources / 'game_options.toml')

    # Program, recompiler and game code must share one contract.
    key = game_code.key(app, app / setup_engine.CONFIG, game_code.recompiler_hash(a.build / 'recompiler-host/psxrecomp-game' if a.windows else app / 'psxrecomp-game'))
    baked = re.search(r'"([0-9a-f]{32})"', (program / 'game-code-key/psx_game_code_key.h').read_text()).group(1)
    if key != baked:
        raise SystemExit(f'the program was built for another game code ({baked}, now {key}); build it again')
    (app / 'game-code-key').write_text(key + '\n')

    setup_engine.write_json(app / 'parts.json', setup_engine.part_keys(app))
    setup_engine.write_json(app / setup_engine.FILES, setup_engine.file_sizes(app))

    # Another build of the same version still refreshes the player's copies.
    digest = hashlib.sha256()
    for f in sorted(f for f in app.rglob('*') if f.is_file()):
        digest.update(str(f.relative_to(app)).encode() + b'\0' + hashlib.sha256(f.read_bytes()).digest())
    (app / 'BUILD').write_text(digest.hexdigest()[:16] + '\n')

    licenses = out / 'licenses'
    for name, source in {'psxrecomp': ROOT / 'psxrecomp/LICENSE', 'OpenBIOS': ROOT / 'psxrecomp/bios/OpenBIOS.LICENSE',
                         'this-project': ROOT.parent / 'LICENSE', 'SDL3': source_of(program, 'SDL3') / 'LICENSE.txt',
                         'libchdr': source_of(program, 'chdr') / 'LICENSE.txt',
                         'python': a.python / 'LICENSE.txt' if a.windows else next((a.python / 'lib').glob('python3.*/LICENSE.txt'), None)}.items():
        if source and source.is_file():
            copy(source, licenses / f'{name}.txt')
        else:
            raise SystemExit(f'pack_release.py: license missing: {name}')
    copy(HERE / ('README-windows.txt' if a.windows else 'README.txt'), out / 'README.txt')
    (out / 'game').mkdir()
    (out / 'game/Put your disc image here.txt').write_text(
        'Duke Nukem: Time to Kill, USA (SLUS-00583): .cue with .bin, .img with .ccd, .bin or .chd.\n')
    size = sum(f.stat().st_size for f in out.rglob('*') if f.is_file())
    print(f'{out}: {size / 1e6:.1f} MB, version {(app / "VERSION").read_text().strip()}, key {key}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
