#!/usr/bin/env python3
"""D24: the long tests of finished downloads, unattended, now or some other night.

    python3 recomp/tools/release/release.py test [--tests NAMES]      (the usual way)
    python3 recomp/tools/release/long_tests.py --work FOLDER --downloads FOLDER --disc FOLDER [--tests NAMES]

One after the other; a failure does not stop the others. Every run gets a folder
WORK/tests/runs/DATE-TIME with one log for each test and SUMMARY.txt: a line for
each and the result. The exit code is 0 when nothing failed.

  packages  the same files again, byte for byte; planted pieces of the disc are found
  systems   first starts on Ubuntu, Fedora and in the Flatpak sandbox, an update
  saves     savestates and settings of the last release still work
  drawing   the drawing threads against exact copies; loads and the pause page
  pictures  memory and pictures, frame for frame, against the last release
  freeze    three games repeat the steps of old freezes on a busy computer
  soak      an hour through all levels: loads, saves, enemies, movies, memory
  speed     processor time and late frames against the last release. Leave the
            computer alone during this one.

Only Modernized: Vanilla is checked by one short start in the everyday run.
Those that compare need an earlier release (`release.py published` keeps it).
The rows of the game itself are in gate/; they need Linux.
"""
import argparse
import datetime
import json
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys
import tarfile
import time

HERE = Path(__file__).resolve().parent
RECOMP = HERE.parents[1]
GATE = HERE / 'gate'
NAMES = ('packages', 'systems', 'saves', 'drawing', 'pictures', 'freeze', 'soak', 'speed')
MINUTES = dict(packages=15, systems=75, saves=10, drawing=35, pictures=45, freeze=60, soak=60)     # measured on a busy desktop


class Impossible(Exception):
    """A test that cannot be done here, and why."""


def one(folder, pattern):
    found = sorted(folder.glob(pattern))
    if len(found) != 1:
        raise Impossible(f'{len(found)} files {pattern} in {folder}')
    return found[0]


def unpacked(download, folder):
    """The release folder of a .tar.gz download."""
    if not folder.is_dir():
        part = folder.with_name(folder.name + '.part')
        shutil.rmtree(part, ignore_errors=True)
        with tarfile.open(download) as t:
            t.extractall(part, filter='tar')
        os.replace(part, folder)
    return folder / 'duke-ttk-recomp'


class Tests:
    def __init__(self, a):
        self.a, self.work = a, a.work / 'tests'
        self.work.mkdir(parents=True, exist_ok=True)
        self.folder = self.work / 'runs' / datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
        self.folder.mkdir(parents=True)
        self.rows, self.specs = [], {}
        self.env = dict(os.environ, GATE_WORK=str(self.work), GATE_DISC=str(a.disc))

    def run(self, name, command, minutes, **env):
        """One row. A test that takes far too long is ended; its games are closed by it."""
        log, began = self.folder / f'{name}.log', time.monotonic()
        print(f'{datetime.datetime.now():%H:%M}  {name} ...', flush=True)
        with log.open('w') as f:
            p = subprocess.Popen([str(c) for c in command], stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                 env={**self.env, **env}, start_new_session=True)
            try:
                code, why = p.wait(minutes * 60), ''
            except (subprocess.TimeoutExpired, KeyboardInterrupt) as e:
                os.killpg(p.pid, signal.SIGTERM)
                try:
                    p.wait(90)
                except subprocess.TimeoutExpired:
                    os.killpg(p.pid, signal.SIGKILL)
                    p.wait()
                if isinstance(e, KeyboardInterrupt):
                    self.row(name, 'STOPPED', began, 'by the user')
                    raise
                code, why = 1, f'ended after {minutes} minutes'
        lines = log.read_text(errors='replace').splitlines()
        said = next((x for x in reversed(lines) if x.startswith('ROW ')), '')
        if not why and code:
            why = said[4:] or next((x for x in reversed(lines) if x.strip()), f'exit code {code}')
        self.row(name, 'FAILED' if code else 'passed', began, why)
        return code == 0

    def row(self, name, result, began=None, why=''):
        minutes = 0 if began is None else (time.monotonic() - began) / 60
        self.rows.append(dict(test=name, result=result, minutes=round(minutes, 1), why=why[:400]))
        print(f'{result:8} {name}{": " + why[:400] if why else ""}', flush=True)
        self.summary()

    def summary(self):
        failed = sum(r['result'] == 'FAILED' for r in self.rows)
        text = [f'{r["result"]:12} {r["minutes"]:5.0f} min  {r["test"]}{": " + r["why"] if r["why"] else ""}' for r in self.rows]
        text.append(f'\n{sum(r["result"] == "passed" for r in self.rows)} passed, {failed} failed, {sum(r["result"] == "not possible" for r in self.rows)} not possible')
        (self.folder / 'SUMMARY.txt').write_text('\n'.join(text) + '\n')
        (self.folder / 'summary.json').write_text(json.dumps(self.rows, indent=1) + '\n')
        return '\n'.join(text)

    # The builds the rows of gate/ compare: a release folder and the data folder of its first start.
    def spec(self, which):
        if which in self.specs:
            return self.specs[which]
        folder = self.a.downloads if which == 'new' else self.a.previous
        if not folder or not folder.is_dir():
            raise Impossible('no earlier release to compare with (release.py published keeps one)')
        archive = one(folder, '*-Linux-x64.tar.gz')
        tag = f'{which}-{(folder / "SHA256SUMS").stat().st_mtime_ns if (folder / "SHA256SUMS").is_file() else archive.stat().st_mtime_ns}'
        release, data = self.work / 'rel' / tag, self.work / 'rel' / f'{tag}-data'
        if not (data / 'ready').is_file():
            for old in (self.work / 'rel').glob(f'{which}-*'):       # of an earlier download
                shutil.rmtree(old)
            source = unpacked(archive, self.work / 'rel' / f'{which}-download')
            if not self.run(f'setup-{which}', [sys.executable, '-u', GATE / 'gate.py', 'setup', source, '--name', tag], 60):
                raise Impossible(f'the first start of the {"new" if which == "new" else "earlier"} release failed')
            shutil.rmtree(source.parent)
            (data / 'ready').touch()
        self.specs[which] = f'split:{release}:{data}'
        return self.specs[which]

    def states(self):
        """The savestates and cards most rows begin with, made once, by the earlier release when there is one."""
        if (self.work / 'states/ready').is_file():
            return
        try:
            base = self.spec('previous')
        except Impossible:
            base = self.spec('new')
        for step in ('scenes', 'mkloads'):
            if not self.run(f'prepare-{step}', [sys.executable, '-u', GATE / 'gate.py', step, base, *(['--no-card'] if step == 'scenes' else [])], 60):
                raise Impossible('the savestates for it could not be made')
        (self.work / 'states/ready').touch()

    def gate(self, name, minutes, *command, script='gate.py'):
        return self.run(name, [sys.executable, '-u', GATE / script, *command], minutes)

    def downloads(self, name, steps, minutes):
        a = self.a
        if not a.release or not (a.release / 'app/BUILD').is_file():
            raise Impossible('the packed release folder is gone')
        self.run(name, [sys.executable, '-B', RECOMP / 'packaging/linux/make_downloads.py', '--release', a.release, '--output', a.packages,
                        '--disc', a.disc, '--date', a.date, '--cache', a.cache, '--port', a.port, '--jobs', a.jobs, '--steps', steps], minutes)

    def packages(self):
        self.downloads('packages', 'again,trial', 90)

    def systems(self):
        self.downloads('systems', 'appimage,tar,flatpak', 240)

    def saves(self):
        self.states()
        self.gate('saves-load', 20, 'saves-load', self.spec('new'), script='savecheck.py')
        self.gate('saves-same', 40, 'saves', self.spec('previous'), self.spec('new'), '--no-card', '--name', 'saves')

    def drawing(self):
        self.states()
        new = self.spec('new')
        self.gate('drawing-loads', 20, 'loads', new, '--name', 'loads')
        self.gate('drawing-pause-page', 20, 'ring', new, '--name', 'ring')
        self.gate('drawing-threads', 30, 'compare', new, '--name', 'compare', '--seconds', '25')
        self.gate('drawing-exact', 90, 'redraw', self.spec('previous'), new, '--name', 'redraw')

    def pictures(self):
        self.states()
        self.gate('pictures', 180, 'picture', self.spec('previous'), self.spec('new'), '--modes', 'modernized', '--name', 'pictures', '--jobs', '1')

    def freeze(self):
        self.states()
        new = self.spec('new')
        library = self.work / 'ptr.so'
        if not library.is_file() and shutil.which('cc'):
            subprocess.run(['cc', '-shared', '-fPIC', '-o', str(library), str(GATE / 'ptr.c')], check=False)
        minutes, lanes, began = self.a.freeze_minutes, [], time.monotonic()
        env = {**self.env, 'GATE_SEATS': '3'}
        print(f'{datetime.datetime.now():%H:%M}  freeze, three games ...', flush=True)
        load = [subprocess.Popen([sys.executable, '-c', 'while True: sum(range(20000))']) for _ in range(max(1, (os.cpu_count() or 2) * 3 // 5))]
        try:
            for name, mode, seed in (('freeze-1', 'again+light', 61), ('freeze-2', 'again+light+twelve', 62), ('freeze-3', 'again+light+heavy', 63)):
                with (self.folder / f'{name}.log').open('w') as f:
                    lanes.append((name, subprocess.Popen([sys.executable, '-u', str(GATE / 'freeze.py'), name, new, mode, str(seed), str(minutes)],
                                                         env=env, stdout=f, stderr=subprocess.STDOUT, start_new_session=True)))
                time.sleep(7)
            for name, p in lanes:
                try:
                    code = p.wait(max(60, minutes * 60 + 1800 - (time.monotonic() - began)))
                except subprocess.TimeoutExpired:
                    code = 'no end'
                said = [x for x in (self.folder / f'{name}.log').read_text(errors='replace').splitlines() if x.startswith('ROW ')]
                self.row(name, 'FAILED' if code else 'passed', began, (said[-1][4:] if said else f'exit code {code}') if code else '')
        finally:
            for p in load:
                p.kill()
                p.wait()
            for _, p in lanes:
                if p.poll() is None:
                    os.killpg(p.pid, signal.SIGTERM)
                    try:
                        p.wait(90)
                    except subprocess.TimeoutExpired:
                        os.killpg(p.pid, signal.SIGKILL)

    def soak(self):
        self.states()
        known = self.work / 'soak-known.json'         # log lines the last good soak wrote as well
        if self.gate('soak', 120, 'soak', self.spec('new'), '--name', 'soak', '--minutes', '60', *(['--base', known] if known.is_file() else [])):
            shutil.copyfile(self.work / 'raw/soak/soak.json', known)

    def speed(self):
        self.states()
        old, new = self.spec('previous'), self.spec('new')
        self.gate('speed-warm-old', 60, 'warm', old)
        self.gate('speed-warm-new', 60, 'warm', new)
        for name, more in (('speed-60', ['--rate', '60', '--launches', '8', '--most', '16']), ('speed-240', ['--rate', '240', '--launches', '12', '--most', '24'])):
            self.gate(name, 480, 'speed', old, new, '--name', 'speed', *more)


def run(a, names):
    """[{test, result, minutes, why}] and the folder of the run."""
    t = Tests(a)
    try:
        for name in names:
            try:
                getattr(t, name)()
            except Impossible as e:
                t.row(name, 'not possible', None, str(e))
            except (OSError, ValueError, tarfile.TarError) as e:
                t.row(name, 'FAILED', None, repr(e))
    except KeyboardInterrupt:
        pass
    print('\n' + t.summary() + f'\nLogs: {t.folder}')
    return t.rows, t.folder


def chosen(text):
    names = NAMES if text == 'all' else tuple(text.split(','))
    if set(names) - set(NAMES):
        raise ValueError(f'the long tests are {", ".join(NAMES)}')
    return names


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--work', type=Path, required=True)
    p.add_argument('--downloads', type=Path, required=True, help='the finished downloads')
    p.add_argument('--packages', type=Path, help="make_downloads.py's own output folder (default: the downloads)")
    p.add_argument('--release', type=Path, help='the packed release folder, for packages and systems')
    p.add_argument('--previous', type=Path, help='the downloads of the last release')
    p.add_argument('--disc', type=Path, required=True)
    p.add_argument('--cache', type=Path, default=Path.home() / '.cache/dnttk-packages')
    p.add_argument('--date', default=datetime.date.today().isoformat())
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--port', type=int, default=9870)
    p.add_argument('--freeze-minutes', type=int, default=60)
    p.add_argument('--tests', default='all')
    a = p.parse_args()
    for n in ('work', 'downloads', 'packages', 'release', 'previous', 'disc', 'cache'):
        if getattr(a, n):
            setattr(a, n, getattr(a, n).resolve())
    a.packages = a.packages or a.downloads
    try:
        names = chosen(a.tests)
    except ValueError as e:
        p.error(str(e))
    rows, _ = run(a, names)
    return 1 if any(r['result'] in ('FAILED', 'STOPPED') for r in rows) else 0


if __name__ == '__main__':
    raise SystemExit(main())
