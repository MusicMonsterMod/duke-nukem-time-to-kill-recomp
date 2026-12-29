#!/usr/bin/env python3
"""D24L: make the three Linux downloads from a release folder and check them, with one command.

    python3 recomp/packaging/linux/make_downloads.py --release FOLDER --output FOLDER --disc FOLDER [--date YYYY-MM-DD]

1. build    build_packages.py: AppImage, .tar.gz and .flatpak, each scanned; SHA256SUMS
2. again    the same once more; the files must be the same, byte for byte
3. trial    an "update" with another program and a planted piece of the disc: every
            download must be refused. Its Flatpak is the update of step 6.
4. appimage first_start.py on Ubuntu 22.04 and on Fedora, the disc in `game` beside it
5. tar      first_start.py on Ubuntu 22.04
6. flatpak  check_flatpak.py on a small desktop: sandbox, disc dialogs, first and
            second start, update

--steps runs some of them. Needs podman and, for the Flatpak SDK, about 5 GB in
--cache. DISC is a folder with .cue and .bin; it is only read. Uploads nothing.
"""
import argparse
import datetime
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
RECOMP = HERE.parents[1]
STEPS = ('build', 'again', 'trial', 'appimage', 'tar', 'flatpak')
PERSON = """What only a person can see, on a real desktop:
  - AppImage: allow the downloaded file to run, double-click it; its icon in the file manager
  - tar.gz: unpack with the desktop's own program, double-click duke-ttk
  - Flatpak: open the file in the software center; the picture, texts and age 18 there; the menu entry
  - the desktop's own file dialog behind CHOOSE FILE and CHOOSE FOLDER
  - the icon in the taskbar, on Wayland and on X11; fullscreen and back
  - sound, a controller (also plugged in while the game runs), mouse
  - speed and picture on real graphics cards: AMD, Intel, NVIDIA"""


class Failed(Exception):
    pass


def run(*command, **options):
    print('+ ' + ' '.join(map(str, command)), flush=True)
    done = subprocess.run([str(c) for c in command], **options)
    if done.returncode:
        raise Failed(f'{next((Path(c).name for c in map(str, command) if c.endswith(".py")), command[0])} ended with {done.returncode}')


def image(name):
    run('podman', 'build', '-q', '-t', f'ttk-plain:{name}', '-f', HERE / f'test-systems/{name}.Containerfile', HERE / 'test-systems')
    return f'ttk-plain:{name}'


def packages(a, release, output, *more):
    run(sys.executable, '-B', HERE / 'build_packages.py', '--release', release, '--output', output, '--cache', a.cache, '--date', a.date,
        '--disc', a.image, '--require-disc', '--jobs', a.jobs, *more)


def later(version):
    """0.1.0 -> 0.1.1, 0.1.0-alpha.1 -> 0.1.0-alpha.2"""
    first, _, last = version.rpartition('.')
    return f'{first}.{int(last) + 1}'


def updated(a):
    """The release as a later version: another program object, the same game code."""
    folder = a.cache / 'update/duke-ttk-recomp'
    shutil.rmtree(folder.parent, ignore_errors=True)
    shutil.copytree(a.release, folder, symlinks=True)
    app = folder / 'app'
    program = app / 'program/program.o'
    note = a.cache / 'update/note'
    note.write_text('a later version')
    # In the container that builds the packages: this computer may have no binutils.
    run('podman', 'run', '--rm', '-v', f'{a.cache.resolve()}/update:/u', 'ttk-package:13', 'objcopy', '--add-section', '.comment.later=/u/note',
        '/u/duke-ttk-recomp/app/program/program.o')
    if program.read_bytes() == (a.release / 'app/program/program.o').read_bytes():
        raise Failed('the trial program is not another one')
    (app / 'VERSION').write_text(later((app / 'VERSION').read_text().strip()) + '\n')
    (app / 'BUILD').write_text('trial\n')
    code = ('import sys; sys.path.insert(0, "tools/local"); import setup_engine as s; from pathlib import Path; '
            's.write_json(Path("parts.json").resolve(), s.part_keys(Path.cwd())); '
            's.write_json(Path(s.FILES).resolve(), s.file_sizes(Path.cwd()))')
    run(app / 'python/bin/python3', '-B', '-c', code, cwd=app)
    old, new = (json.loads((r / 'app/parts.json').read_text()) for r in (a.release, folder))
    if {k for k in new if new[k] != old.get(k)} != {'game'}:
        raise Failed('the trial update changes more than the program')
    return folder


def first_start(a, release, system):
    run(sys.executable, '-B', RECOMP / 'tools/release/first_start.py', release, '--disc', a.disc, '--container', image(system),
        '--port', a.port, '--threads', a.jobs, '--patience', 1500)      # these systems may draw without the graphics card


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--release', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--disc', type=Path, required=True)
    p.add_argument('--generated', type=Path, default=RECOMP / 'generated', help='the generated C of this release, for the contents check')
    p.add_argument('--recompiler', type=Path, default=RECOMP / 'psxrecomp/recompiler/src', help="the recompiler's source, for the same")
    p.add_argument('--cache', type=Path, default=Path.home() / '.cache/dnttk-packages')
    p.add_argument('--date', default=datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d'))
    p.add_argument('--jobs', type=int, default=4, help='processor threads')
    p.add_argument('--port', type=int, default=9870)
    p.add_argument('--steps', default=','.join(STEPS))
    a = p.parse_args()
    steps = a.steps.split(',')
    if set(steps) - set(STEPS):
        p.error(f'the steps are {", ".join(STEPS)}')
    for name in ('release', 'output', 'disc', 'cache'):
        setattr(a, name, getattr(a, name).resolve())
    a.image = next(iter(sorted(a.disc.glob('*.bin'))), None)
    if not a.image or not list(a.disc.glob('*.cue')):
        p.error('the disc folder needs .cue and .bin')
    if not (a.release / 'app/BUILD').is_file():
        p.error(f'{a.release} is no release folder')
    for name, folder, kind in (('DNTTK_GENERATED', a.generated, '*.c'), ('DNTTK_RECOMPILER', a.recompiler, '*.cpp')):
        if not list(folder.glob(kind)):
            p.error(f'no {kind} files in {folder}: the contents check needs them')
        os.environ[name] = str(folder.resolve())
    a.cache.mkdir(parents=True, exist_ok=True)
    trial = a.cache / 'trial'

    def made(kind, folder=a.output):
        found = list(folder.glob(f'*-Linux-x64.{kind}'))
        if len(found) != 1:
            raise Failed(f'{len(found)} files *.{kind} in {folder}')
        return found[0]

    results = []
    for step in (s for s in STEPS if s in steps):
        began, result = time.monotonic(), 'PASSED'
        print(f'\n=== {step}', flush=True)
        try:
            if step == 'build':
                packages(a, a.release, a.output)
            elif step == 'again':
                packages(a, a.release, a.cache / 'again')
                same = (a.cache / 'again/SHA256SUMS').read_text() == (a.output / 'SHA256SUMS').read_text()
                shutil.rmtree(a.cache / 'again')
                if not same:
                    raise Failed('the second build is not the same')
            elif step == 'trial':
                packages(a, updated(a), trial, '--planted')
                shutil.rmtree(a.cache / 'update')
            elif step == 'appimage':
                for system in ('ubuntu', 'fedora'):
                    first_start(a, made('AppImage'), system)
            elif step == 'tar':
                unpacked = a.cache / 'unpacked'
                shutil.rmtree(unpacked, ignore_errors=True)
                unpacked.mkdir()
                run('tar', '-xzf', made('tar.gz'), '-C', unpacked)
                first_start(a, unpacked / 'duke-ttk-recomp', 'ubuntu')
                shutil.rmtree(unpacked)
            elif step == 'flatpak':
                later = ['--update', f'/trial/{made("flatpak", trial).name}'] if trial.is_dir() else []
                mounts = ['-v', f'{trial}:/trial:ro'] if later else []
                if not later:
                    print('no trial package: the update is NOT checked')
                run('podman', 'run', '--rm', '--name', f'ttk-check-flatpak-{a.port}', '--privileged', '--network', 'none',
                    '-v', f'{a.cache}/flatpak:/var/lib/flatpak:ro', '-v', f'{RECOMP}:/repo/recomp:ro', '-v', f'{a.output}:/packages:ro', *mounts,
                    '-v', f'{a.disc}:/mnt/My discs:ro', image('desktop'), 'python3', '-B', '/repo/recomp/packaging/linux/check_flatpak.py',
                    f'/packages/{made("flatpak").name}', '--disc', '/mnt/My discs', *later, '--port', a.port, '--threads', a.jobs)
        except (Failed, OSError, ValueError) as e:
            result = f'FAILED: {e}'
        results.append((step, time.monotonic() - began, result))
        print(f'=== {step}: {result}', flush=True)
        if step in ('build', 'trial') and result != 'PASSED':
            break
    print('\n' + '\n'.join(f'{step:9} {seconds:5.0f} s  {result}' for step, seconds, result in results))
    skipped = [s for s in STEPS if s not in [r[0] for r in results]]
    print(f'{"all":9} {sum(r[1] for r in results):5.0f} s' + (f'  NOT run: {", ".join(skipped)}' if skipped else ''))
    if (a.output / 'SHA256SUMS').is_file():
        print('\n' + (a.output / 'SHA256SUMS').read_text())
    print(PERSON)
    return 0 if all(r[2] == 'PASSED' for r in results) else 1


if __name__ == '__main__':
    raise SystemExit(main())
