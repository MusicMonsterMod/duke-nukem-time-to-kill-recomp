#!/usr/bin/env python3
"""D24L: the Linux downloads from a finished release folder, with one command:

    python3 recomp/packaging/linux/build_packages.py --release FOLDER --output FOLDER

FOLDER is what tools/release/pack_release.py wrote. The result: an AppImage, a
.tar.gz and a .flatpak with the same program, SHA256SUMS and packages.json.
Needs only podman: everything runs in the image of the Containerfile beside
this script; the AppImage runtime is built in a second one (runtime/). The
network is used for those images and the Flatpak SDK, the first time; the SDK
stays in --cache. Nothing is uploaded.

The same release folder, --date and image give the same bytes. Every download
is opened again and checked (scan_package.py); a finding stops the build and
leaves no download behind.
"""
import argparse
import datetime
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import sys
import tarfile

HERE = Path(__file__).resolve().parent
RECOMP = HERE.parents[1]
APP_ID = 'io.github.musicmonstermod.DukeTTKRecomp'
FOLDER = 'duke-ttk-recomp'                       # inside every package
FILES = 'Duke-Nukem-Time-to-Kill-Recompiled'     # of the downloads
IMAGE = 'ttk-package:13'
RUNTIME_IMAGE = 'ttk-runtime:20251108'           # the AppImage runtime, runtime/Containerfile
FLATHUB = 'https://dl.flathub.org/repo/flathub.flatpakrepo'
ICON = RECOMP / 'assets/psxrecomp.png'
ICON_SIZES = (16, 22, 24, 32, 48, 64, 96, 128, 256)   # the picture is 256 pixels wide


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as f:
        while block := f.read(1 << 20):
            digest.update(block)
    return digest.hexdigest()


def run(*command, **more):
    print('+', ' '.join(map(str, command)), flush=True)
    return subprocess.run([str(c) for c in command], check=True, **more)


def write(path, text, mode=0o644):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8')
    path.chmod(mode)


# ---- The common contents ----------------------------------------------------------

def copy_tree(source, target, skip=()):
    """Files with plain modes: 755 for programs and folders, 644 for the rest."""
    for path in sorted(source.rglob('*')):
        rel = path.relative_to(source)
        if rel.parts[0] in skip:
            continue
        out = target / rel
        if path.is_symlink():
            out.parent.mkdir(parents=True, exist_ok=True)
            out.symlink_to(os.readlink(path))
        elif path.is_dir():
            out.mkdir(parents=True, exist_ok=True)
        else:
            out.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, out)
            out.chmod(0o755 if path.stat().st_mode & 0o100 else 0o644)
    for path in [target, *target.rglob('*')]:
        if path.is_dir() and not path.is_symlink():
            path.chmod(0o755)


def third_party(components):
    lines = ['What is in this download, and its licenses', '', 'Who made what: CREDITS.txt.', '',
             'The license texts are in the folder "licenses", those of the packed compiler in',
             '"app/toolchain/licenses".', '']
    for c in components:
        lines += [c['name'], '    License: ' + c['license']]
        texts = [os.path.normpath('licenses/' + t) for t in c['texts']]
        if len(texts) > 6:
            texts = ['licenses/common', 'app/toolchain/licenses']
        if texts:
            lines.append('    Texts:   ' + ', '.join(texts))
        lines.append('    Source:  ' + c['source'])
        if c.get('note'):
            lines.append('    Note:    ' + c['note'])
        lines.append('')
    lines += ['Source of the GPL and LGPL programs', '',
              'GCC, binutils, glibc, GMP, MPFR, MPC and ISL are separate programs and libraries under the',
              'GNU licenses, packed as Ubuntu 22.04 distributes them. You may copy, change and replace',
              'them. Their complete source is available without charge from the addresses in',
              'app/toolchain/licenses/SOURCES.txt; how they were packed is in',
              'recomp/tools/release/pack_toolchain.py of this project\'s source.', '']
    return '\n'.join(lines)


PLANTED = 'app/resources/planted.dat'
AGE = 18            # as the original game; the user's decision


def minimum_age(metainfo):
    """The age software centers show for the content rating, from AppStream's own table."""
    import gi
    gi.require_version('AppStream', '1.0')
    from gi.repository import AppStream, Gio
    data = AppStream.Metadata()
    data.parse_file(Gio.File.new_for_path(str(metainfo)), AppStream.FormatKind.XML)
    return data.get_component().get_content_rating('oars-1.1').get_minimum_age()


def metainfo(text, version, date):
    """With this release in it. 0.1.0-alpha.1 is marked as a development release, 0.1.0 as a stable one."""
    kind = 'development' if '-' in version else 'stable'
    return text.replace('@TYPE@', kind).replace('@VERSION@', version).replace('@DATE@', date)


def prepare(release, work, date, version):
    """work/program: the release folder without game/, with all license texts;
    work/share: icon, desktop file and metainfo."""
    import scan_package
    from PIL import Image
    program, share = work / 'program', work / 'share'
    copy_tree(release, program, skip=('game',))
    copy_tree(HERE / 'licenses', program / 'licenses', skip=('appimage',))
    write(program / 'THIRD-PARTY.txt', third_party([c for c in scan_package.components() if c['where'] == 'release']))
    write(program / 'CREDITS.txt', scan_package.credits_text())
    picture = Image.open(ICON).convert('RGBA')
    for size in ICON_SIZES:
        out = share / f'icons/hicolor/{size}x{size}/apps/{APP_ID}.png'
        out.parent.mkdir(parents=True, exist_ok=True)
        (picture if size == picture.width else picture.resize((size, size), Image.LANCZOS)).save(out, optimize=True)
        out.chmod(0o644)
    write(share / f'applications/{APP_ID}.desktop', (HERE / f'{APP_ID}.desktop').read_text(encoding='utf-8'))
    text = (HERE / f'{APP_ID}.metainfo.xml').read_text(encoding='utf-8')
    write(share / f'metainfo/{APP_ID}.metainfo.xml', metainfo(text, version, date))
    run('desktop-file-validate', share / f'applications/{APP_ID}.desktop')
    run('appstreamcli', 'validate', '--no-net', '--explain', share / f'metainfo/{APP_ID}.metainfo.xml')
    age = minimum_age(share / f'metainfo/{APP_ID}.metainfo.xml')
    if age != AGE:
        raise SystemExit(f'the content rating gives age {age}, not {AGE}')
    return program, share


# ---- The three packages -------------------------------------------------------------

def make_tar(program, release, out, epoch):
    def entry(info):
        info.uid = info.gid = 0
        info.uname = info.gname = 'root'
        info.mtime = epoch
        return info
    with out.open('wb') as raw, gzip.GzipFile('', 'wb', 9, raw, mtime=epoch) as z, \
            tarfile.open(fileobj=z, mode='w', format=tarfile.PAX_FORMAT) as t:
        t.add(program, FOLDER, recursive=False, filter=entry)
        for base in (program, release):
            for path in sorted(base.rglob('*')):
                rel = path.relative_to(base)
                if base is program or rel.parts[0] == 'game':
                    t.add(path, f'{FOLDER}/{rel}', recursive=False, filter=entry)


def make_appimage(program, share, out, epoch, work, jobs):
    import scan_package
    top = work / 'AppDir'
    copy_tree(program, top / 'usr/lib' / FOLDER)
    copy_tree(HERE / 'licenses/appimage', top / 'usr/lib' / FOLDER / 'licenses/appimage')
    write(top / 'usr/lib' / FOLDER / 'THIRD-PARTY.txt', third_party(scan_package.components()))
    copy_tree(share, top / 'usr/share')
    (top / 'usr/bin').mkdir()
    (top / 'usr/bin/duke-ttk').symlink_to(f'../lib/{FOLDER}/duke-ttk')
    shutil.copyfile(HERE / 'AppRun', top / 'AppRun')
    (top / 'AppRun').chmod(0o755)
    shutil.copyfile(share / f'applications/{APP_ID}.desktop', top / f'{APP_ID}.desktop')
    # .DirIcon is a file, not a link: some file managers do not follow it.
    for name in (f'{APP_ID}.png', '.DirIcon'):
        shutil.copyfile(share / f'icons/hicolor/256x256/apps/{APP_ID}.png', top / name)
        (top / name).chmod(0o644)
    image = work / 'image.squashfs'
    # The dates are given here; the tool refuses them twice.
    plain = {k: v for k, v in os.environ.items() if k != 'SOURCE_DATE_EPOCH'}
    run('mksquashfs', top, image, '-noappend', '-quiet', '-no-progress', '-all-root', '-no-xattrs', '-comp', 'zstd',
        '-Xcompression-level', '22', '-b', '256K', '-mkfs-time', epoch, '-all-time', epoch, '-processors', jobs, env=plain)
    with out.open('wb') as f:
        f.write((work / 'runtime-x86_64').read_bytes())
        with image.open('rb') as s:
            shutil.copyfileobj(s, f, 1 << 20)
    out.chmod(0o755)


def make_flatpak(work, out, epoch, cache, jobs):
    env = {**os.environ, 'FLATPAK_USER_DIR': str(cache / 'flatpak'), 'SOURCE_DATE_EPOCH': str(epoch)}
    shutil.copyfile(HERE / f'{APP_ID}.yml', work / f'{APP_ID}.yml')
    run('flatpak', '--user', 'remote-add', '--if-not-exists', 'flathub', FLATHUB, env=env)
    repo = work / 'repo'
    run('flatpak-builder', '--user', '--install-deps-from=flathub', '--disable-rofiles-fuse', '--disable-cache', '--force-clean',
        f'--jobs={jobs}', f'--state-dir={work / "state"}', f'--repo={repo}', '--default-branch=stable',
        f'--override-source-date-epoch={epoch}', work / 'flatpak', work / f'{APP_ID}.yml', env=env, cwd=work)
    # The bundle holds the time it was made; the release date is used instead.
    day = datetime.datetime.fromtimestamp(epoch, datetime.timezone.utc).strftime('%Y-%m-%d %H:%M:%S')
    run('faketime', '-f', day, 'flatpak', 'build-bundle', f'--runtime-repo={FLATHUB}', repo, out, APP_ID, 'stable', env={**env, 'TZ': 'UTC'})


def make_flatpark(share, out, version, tarball, facts):
    """The files of a FlatPark entry: its package downloads the .tar.gz of a release at install time."""
    source = HERE.parent / 'flatpark'
    for path in sorted(source.iterdir()):
        text = path.read_text(encoding='utf-8')
        for name, value in {'VERSION': version, 'TARBALL': tarball, 'SHA256': facts['sha256'], 'SIZE': facts['bytes']}.items():
            text = text.replace(f'@{name}@', str(value))
        write(out / path.name, text, 0o755 if path.stat().st_mode & 0o100 else 0o644)
    for path in (share / f'applications/{APP_ID}.desktop', share / f'metainfo/{APP_ID}.metainfo.xml', share / f'icons/hicolor/256x256/apps/{APP_ID}.png'):
        shutil.copyfile(path, out / path.name)
    # FlatPark's rule for a package whose license is not an open-source one: reports go to them first.
    about = out / f'{APP_ID}.metainfo.xml'
    text = about.read_text(encoding='utf-8')
    about.write_text(re.sub(r'(<url type="bugtracker">)[^<]*', r'\1https://github.com/flatpark/flatpark/issues', text), encoding='utf-8')


def try_compiler(program, work):
    """The packed compiler, assembler and linker make a library that the packed Python can use, with nothing
    of the system in the way. A folder that is laid out wrong otherwise fails only on the player's computer."""
    folder, tools = work / 'try', program / 'app/toolchain'
    folder.mkdir()
    write(folder / 'a.c', '#include <math.h>\n#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\n'
                          'int32_t f(int32_t a) { char t[9]; snprintf(t, 9, "%d", a); return (int32_t)strlen(t) + 40; }\n')
    clean = {'PATH': '/nowhere', 'LC_ALL': 'C', 'TMPDIR': str(folder), 'C_INCLUDE_PATH': str(tools / 'include')}
    for line in (['-O2', '-fPIC', '-c', 'a.c', '-o', 'a.o'], ['-shared', '-nostdlib', '-o', 'a.so', 'a.o']):
        done = subprocess.run([tools / 'bin/gcc', *line], cwd=folder, env=clean, capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f'the packed compiler does not work: gcc {" ".join(line)}\n{done.stderr}')
    code = 'import ctypes; assert ctypes.CDLL("./a.so").f(12) == 42'
    if subprocess.run([program / 'app/python/bin/python3', '-I', '-B', '-c', code], cwd=folder, env=clean).returncode:
        raise SystemExit('the packed compiler made a library that does not work')
    shutil.rmtree(folder)


def plant(program, disc):
    """A file with a piece of a level and a line of generated code: every download made with it must be refused."""
    import disc_lab
    if not disc:
        raise SystemExit('the trial needs the disc')
    source = disc_lab.Disc(disc)
    level = max((f for f in source.files() if 'LEVEL' in f['path'].upper()), key=lambda f: f['size'])
    piece = source.read(level['lba'], level['size'])[4000:7000]
    source.close()
    (program / PLANTED).write_bytes(piece + b'\nvoid func_' + b'8001205C(CPUState* cpu) {}\n')


def inside(a):
    """In the container."""
    import scan_package
    release, output, cache, work = Path('/release'), Path('/output'), Path('/cache'), Path('/work')
    version = (release / 'app/VERSION').read_text().strip()
    epoch = int(datetime.datetime.strptime(a.date, '%Y-%m-%d').replace(tzinfo=datetime.timezone.utc).timestamp())
    os.umask(0o022)
    disc = Path('/disc') / a.disc_name if a.disc_name else None
    windows = scan_package.disc_table(disc, a.require_disc)
    program, share = prepare(release, work, a.date, version)
    if scan_package.check(program, windows).findings:
        raise SystemExit('the release folder must not be packed; see the findings above')
    try_compiler(program, work)
    if a.planted:
        plant(program, disc)
    names = {kind: f'{FILES}-v{version}-Linux-x64.{kind}' for kind in ('AppImage', 'tar.gz', 'flatpak')}
    done = work / 'done'
    done.mkdir()
    if 'tar' in a.only:
        make_tar(program, release, done / names['tar.gz'], epoch)
    if 'appimage' in a.only:
        make_appimage(program, share, done / names['AppImage'], epoch, work, a.jobs)
    if 'flatpak' in a.only:
        make_flatpak(work, done / names['flatpak'], epoch, cache, a.jobs)
    made = sorted(done.iterdir())
    found = {path: scan_package.check(path, windows).findings for path in made}
    if a.planted:
        for path, findings in found.items():
            rules = {rule for rule, where, _ in findings if where.endswith(PLANTED)}
            if rules != {'disc', 'game-code'} or len({where for _, where, _ in findings}) != 1:
                raise SystemExit(f'{path.name}: the planted file gave {sorted(rules)}, not disc and game-code')
            print(f'refused, as it must be: {path.name}')
    elif any(found.values()):
        raise SystemExit('a download must not be published; see the findings above')
    tools = {t: subprocess.run([t, '--version'], capture_output=True, text=True).stdout.split('\n')[0]
             for t in ('flatpak', 'flatpak-builder', 'appstreamcli')}
    record = {'version': version, 'date': a.date, 'program build': (release / 'app/BUILD').read_text().strip(),
              'disc contents checked': windows is not None, 'tools': tools,
              'AppImage runtime': sha256(work / 'runtime-x86_64') if 'appimage' in a.only else None,
              'unpacked bytes': sum(f.stat().st_size for f in program.rglob('*') if f.is_file() and not f.is_symlink()),
              'files': {p.name: {'bytes': p.stat().st_size, 'sha256': sha256(p)} for p in made}}
    for old in output.glob(f'{FILES}-*'):
        old.unlink()
    for path in made:
        shutil.copy2(path, output / path.name)
    shutil.rmtree(output / 'flatpark', ignore_errors=True)
    if 'tar' in a.only:
        make_flatpark(share, output / 'flatpark' / APP_ID, version, names['tar.gz'], record['files'][names['tar.gz']])
    write(output / 'packages.json', json.dumps(record, indent=1) + '\n')
    write(output / 'SHA256SUMS', ''.join(f'{v["sha256"]}  {n}\n' for n, v in record['files'].items()))
    for name, facts in record['files'].items():
        print(f'{facts["bytes"] / 1e6:7.1f} MB  {name}')


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('--release', type=Path, required=True, help='the folder pack_release.py wrote')
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--cache', type=Path, default=Path.home() / '.cache/dnttk-packages')
    p.add_argument('--date', default=datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d'), help='release date, YYYY-MM-DD')
    p.add_argument('--disc', type=Path, help='the owned disc image, for the contents check (default: recomp/disc/time-to-kill.bin)')
    p.add_argument('--require-disc', action='store_true', help='stop when there is no disc to compare with')
    p.add_argument('--only', default='tar,appimage,flatpak')
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--planted', action='store_true', help='a trial: plant a piece of the disc in every download, which must be refused')
    p.add_argument('--inside', action='store_true', help=argparse.SUPPRESS)
    p.add_argument('--disc-name', default='', help=argparse.SUPPRESS)
    a = p.parse_args()
    if a.inside:
        sys.path.insert(0, str(HERE))
        return inside(a)
    if not (a.release / 'app/VERSION').is_file():
        p.error(f'{a.release} is no release folder')
    disc = a.disc or RECOMP / 'disc/time-to-kill.bin'
    if a.disc and not disc.is_file():
        p.error(f'{disc} does not exist')
    a.output.mkdir(parents=True, exist_ok=True)
    work = a.cache / 'work'
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    run('podman', 'build', '-q', '-t', IMAGE, '-f', HERE / 'Containerfile', HERE)
    if 'appimage' in a.only:
        # A runtime from an older build is used again, so that the same inputs keep giving the same bytes.
        kept = a.cache / 'runtime-x86_64'
        recipe = sha256(HERE / 'runtime/Containerfile') + sha256(HERE / 'runtime/extract-without-fuse.patch')
        note = a.cache / 'runtime-x86_64.recipe'
        if not kept.is_file() or not note.is_file() or note.read_text() != recipe:
            run('podman', 'build', '-q', '-t', RUNTIME_IMAGE, HERE / 'runtime')
            with kept.open('wb') as f:
                run('podman', 'run', '--rm', '--network', 'none', RUNTIME_IMAGE, 'cat', '/runtime-x86_64', stdout=f)
            note.write_text(recipe)
        shutil.copyfile(kept, work / 'runtime-x86_64')
    # The account and host names of this computer, for the contents check only.
    private = Path.home() / '.config/dnttk/private-names'
    names = {Path.home().name, socket.gethostname().split('.')[0], *(private.read_text().split() if private.is_file() else ())}
    mounts = ['-v', f'{RECOMP}:/repo/recomp:ro', '-v', f'{RECOMP.parent / "README.md"}:/repo/README.md:ro',
              '-v', f'{a.release.resolve()}:/release:ro', '-v', f'{a.output.resolve()}:/output',
              '-v', f'{a.cache.resolve()}:/cache', '-v', f'{work.resolve()}:/work']
    more = []
    if disc.is_file():
        real = disc.resolve()
        mounts += ['-v', f'{real.parent}:/disc:ro']
        more = ['--disc-name', real.name]
        # The generated C and the recompiler's source, for the same check.
        for name, folder in (('DNTTK_GENERATED', 'generated'), ('DNTTK_RECOMPILER', 'psxrecomp/recompiler/src')):
            place = Path(os.environ.get(name) or RECOMP / folder).resolve()
            if place.is_dir():
                mounts += ['-v', f'{place}:/{name.lower()}:ro', '-e', f'{name}=/{name.lower()}']
    try:
        # --privileged is that of the user's own account: flatpak-builder makes its own sandbox inside.
        run('podman', 'run', '--rm', '--privileged', '-e', 'DNTTK_PRIVATE_NAMES', *mounts, IMAGE, 'python3', '-B',
            '/repo/recomp/packaging/linux/build_packages.py', '--inside', '--release', '/release', '--output', '/output', '--date', a.date,
            '--only', a.only, '--jobs', a.jobs, *(['--require-disc'] if a.require_disc else []), *(['--planted'] if a.planted else []), *more,
            env={**os.environ, 'DNTTK_PRIVATE_NAMES': ','.join(sorted(names))})
    except subprocess.CalledProcessError as e:
        return e.returncode
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
