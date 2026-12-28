#!/usr/bin/env python3
"""D24: the whole release with one command. It publishes nothing.

    python3 recomp/tools/release/release.py               the everyday release
    python3 recomp/tools/release/release.py --tour        and a look at every level
    python3 recomp/tools/release/release.py check         only say what changed and what would be done
    python3 recomp/tools/release/release.py test          the long tests of the finished downloads
    python3 recomp/tools/release/release.py published     note that these downloads are the release now

The everyday release: build the Linux and the Windows programs if their source changed,
pack the four downloads (AppImage, Flatpak, .tar.gz, Windows .zip), look for the game's
own data in each, start each once as a player would. The result lies in WORK/downloads
with release.json: version, source, hashes, which checks ran and which did not.

It says whether the tour or the long tests are worth their time, and why; they are
always the owner's choice. Two things are not: the contents check, and programs built
from the present source.

It stops at the first failure. The same command goes on from the failed step while the
source is the same; --again starts over. WORK is ~/.cache/dnttk-build or --work; its
paths.json names folders that are elsewhere. documentation/705-d24-release-guide.md
"""
import argparse
import concurrent.futures
import datetime
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import zipfile

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'local')]
import long_tests  # noqa: E402
import release_state as state  # noqa: E402

RECOMP = state.ROOT
IMAGE = 'ttk-build:release'
# Folders below WORK, unless paths.json has another place for them.
PLACES = dict(
    linux_build='linux/build', linux_toolchain='linux/toolchain', linux_python='linux/python',
    windows_build='windows/build', windows_toolchain='windows/toolchain', windows_python='windows/python',
    windows_deps='windows/deps', llvm_mingw='windows/llvm-mingw', packages_cache='packages-cache')
KINDS = ('*-Linux-x64.AppImage', '*-Linux-x64.flatpak', '*-Linux-x64.tar.gz', '*-Windows-x64.zip')
TELLING = ('FAILED', 'Error', 'error:', 'ERROR', 'finding', 'refused', 'no download', 'FAIL')


class Failed(Exception):
    pass


class NotPossible(Exception):
    """A start that cannot be tried on this computer."""


def say(text=''):
    sys.stdout.write(f'{text}\n')          # in one piece: steps side by side say something at the same time
    sys.stdout.flush()


def write_json(path, data):
    part = path.with_name(path.name + '.part')
    part.write_text(json.dumps(data, indent=1) + '\n')
    os.replace(part, path)


def reason(log):
    """The line of a log that tells most."""
    lines = [x.strip() for x in log.read_text(errors='replace').splitlines() if x.strip()]
    return next((x for x in reversed(lines) if any(w in x for w in TELLING)), lines[-1] if lines else 'no output')[:400]


class Release:
    def __init__(self, a):
        self.a, self.work = a, a.work
        self.work.mkdir(parents=True, exist_ok=True)
        places = state.read_json(self.work / 'paths.json', {})
        unknown = set(places) - {*PLACES, 'disc'}
        if unknown:
            raise Failed(f'{self.work / "paths.json"}: unknown names {", ".join(sorted(unknown))}')
        for name, below in PLACES.items():
            setattr(self, name, Path(places.get(name, self.work / below)).expanduser().resolve())
        self.disc = Path(a.disc or places.get('disc') or RECOMP.parent / 'game').expanduser().resolve()
        self.folders = {s: self.work / s / 'release/duke-ttk-recomp' for s in state.SYSTEMS}
        self.made = {s: self.work / s / 'downloads' for s in state.SYSTEMS}
        self.output, self.previous = self.work / 'downloads', self.work / 'previous'
        self.date = datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d')
        self.done, self.lock, self.stop = {}, threading.Lock(), threading.Event()
        self.logs = self.work / 'logs'

    # ---- what there is
    def look(self):
        import pack_release
        self.files = state.source(RECOMP, set(pack_release.scripts()))
        self.version = (RECOMP / 'VERSION').read_text().strip()

    def last(self):
        return state.read_json(self.previous / 'source.json')

    def compiler(self, system):
        """What tells one compiler from another; '' when there is none yet."""
        if system == 'linux':
            r = subprocess.run(['podman', 'image', 'inspect', '-f', '{{.Id}}', IMAGE], capture_output=True, text=True)
            return r.stdout.strip() if r.returncode == 0 else ''
        clang = self.llvm_mingw / 'bin/clang'
        return state.digest(clang.resolve()) if clang.is_file() else ''

    def why_build(self):
        return {s: state.stale(getattr(self, f'{s}_build'), s, self.files, self.compiler(s)) for s in state.SYSTEMS}

    def why_generate(self):
        if not list((RECOMP / 'generated').glob('*_full_*.c')):
            return 'there is no generated game code'
        known = state.read_json(self.work / 'generated.json')
        if not known:
            return 'it is not known what made the one that is here'
        return '' if known == self.generated() else 'the recompiler or what it reads changed'

    def generated(self):
        return dict(generator=state.together(state.generator_part(self.files)), code=state.folder_hash([RECOMP / 'generated'], RECOMP))

    def missing(self):
        """What must be there before anything starts."""
        out = [f'{n}: {getattr(self, n)}' for n in PLACES if n not in ('packages_cache', 'linux_build', 'windows_build') and not getattr(self, n).is_dir()]
        for s in state.SYSTEMS:
            if not state.counts(getattr(self, f'{s}_build'), s) or not (getattr(self, f'{s}_build') / 'game-counts').is_dir():
                out.append(f'{s}_build: {getattr(self, f"{s}_build")} has no training counts')
        if len(list(self.disc.glob('*.bin'))) != 1 or not list(self.disc.glob('*.cue')):
            out.append(f'disc: {self.disc} needs one .bin and its .cue')
        for tool in ('podman', 'cmake', 'ninja'):
            if not shutil.which(tool, path=self.tools_path()):
                out.append(f'the program {tool}')
        return out

    @staticmethod
    def tools_path():
        return os.pathsep.join((str(Path(sys.executable).parent), os.environ.get('PATH', '')))

    # ---- steps
    def run(self, step, *command, cwd=None, **env):
        """Every command of a step writes to the step's log."""
        with (self.logs / f'{step}.log').open('a') as log:
            log.write('+ ' + ' '.join(map(str, command)) + '\n')
            log.flush()
            r = subprocess.run([str(c) for c in command], stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, cwd=cwd,
                               env=dict(os.environ, PATH=self.tools_path(), PYTHONDONTWRITEBYTECODE='1', **env))
        if r.returncode:
            raise Failed(reason(self.logs / f'{step}.log'))

    def step(self, name, text, work):
        """One step, unless this same release has done it already."""
        if name in self.done:
            say(f'  done     {text}')
            return
        say(f'{datetime.datetime.now():%H:%M}  {text} ...')
        (self.logs / f'{name}.log').write_text('')
        began, note = time.monotonic(), {}
        try:
            result = work(name)
            note = result if isinstance(result, dict) else {}
            what = 'passed'
        except NotPossible as e:
            what = f'not possible: {e}'
        except (Failed, OSError, ValueError, KeyError, tarfile.TarError, zipfile.BadZipFile) as e:
            raise Failed(f'{text}: {e}\n  The log: {self.logs / (name + ".log")}') from e
        seconds = time.monotonic() - began
        with self.lock:
            self.done[name] = dict(result=what, seconds=round(seconds), **note)
            write_json(self.work / 'run.json', dict(key=self.key, date=self.date, done=self.done))
        say(f'  {seconds / 60:4.1f} min {text}{"" if what == "passed" else ": " + what}')

    def side_by_side(self, *lanes):
        """Lanes of steps at the same time; a list in a lane is lanes again. After a failure the steps that run come to
        their end, and no other begins."""
        errors = []

        def lane(steps):
            for s in steps:
                if self.stop.is_set():
                    return
                try:
                    if isinstance(s, list):
                        self.side_by_side(*s)
                    else:
                        self.step(*s)
                except Failed as e:
                    if not self.stop.is_set():
                        say(f'  FAILED   {s[1]}; what still runs comes to its end')
                    self.stop.set()
                    errors.append(e)
        with concurrent.futures.ThreadPoolExecutor(len(lanes)) as pool:
            list(pool.map(lane, lanes))
        if errors:
            raise errors[0]

    def same_source(self):
        before = self.files
        self.look()
        changed = state.differences(before, self.files)
        if changed:
            raise Failed(f'{state.some(changed)} changed meanwhile; run it again')

    def container(self, step, kind):
        self.run(step, 'podman', 'run', '--rm', '--name', f'ttk-release-{os.getpid()}', '-v', f'{RECOMP.parent}:/src', '-v', f'{self.linux_build}:/dl/build',
                 '-v', f'{self.linux_python}:/dl/python/x/python:ro', IMAGE,         # the counts are found by these very paths
                 'sh', '/src/recomp/tools/release/build_program.sh', '/src', '/dl/build', '/dl/python/x/python/bin/python3', self.a.jobs, kind)

    def image(self, step):
        self.run(step, 'podman', 'build', '-t', IMAGE, '-f', HERE / 'Containerfile', HERE)

    def generate(self, step):
        self.container(step, 'generate')
        self.look()                         # OpenBIOS is a part of the program
        write_json(self.work / 'generated.json', self.generated())

    def inputs(self, tree):
        """The build system's own list. Asked of a copy: this ninja may be a newer one than the container's."""
        said = ''
        with tempfile.TemporaryDirectory() as tmp:
            for name in ('build.ninja', 'CMakeFiles/rules.ninja', '.ninja_deps', '.ninja_log'):
                (Path(tmp) / name).parent.mkdir(exist_ok=True)
                shutil.copyfile(tree / name, Path(tmp) / name)
            for question in (['inputs', 'psx-runtime'], ['deps']):
                r = subprocess.run(['ninja', '-C', tmp, '-t', *question], capture_output=True, text=True, env=dict(os.environ, PATH=self.tools_path()))
                if r.returncode:
                    raise Failed(f'ninja does not tell what the program is made of: {r.stderr[-300:].strip()}')
                said += r.stdout
        if 'game_menu.cpp' not in said:
            raise Failed('the list of what the program is made of is not complete')
        return said

    def build(self, system):
        def work(step):
            folder = getattr(self, f'{system}_build')
            notes = folder / state.LOST_NOTES
            before, complete = state.lost_before(folder, system)
            notes.unlink(missing_ok=True)                       # a build that stops leaves objects nobody read about
            (folder / state.STAMP).unlink(missing_ok=True)      # valid again only after a whole build
            if system == 'linux':
                self.container(step, 'use')
            else:
                self.run(step, sys.executable, '-B', HERE / 'build_windows.py', '--llvm-mingw', self.llvm_mingw, '--build', folder, '--deps', self.windows_deps,
                         '--jobs', self.a.jobs, 'use')
            wrong = state.check_inputs(self.inputs(folder / 'program-pgo'), '/src/recomp' if system == 'linux' else RECOMP.as_posix())
            if wrong:
                raise Failed(f'release_state.py does not know that {state.some(wrong)} is a part of the program')
            log = (self.logs / f'{step}.log').read_text(errors='replace')
            lost = state.lost_counts(log, before)
            self.same_source()
            state.write_stamp(folder, system, self.files, self.compiler(system), lost, complete)
            stamp = state.read_json(folder / state.STAMP)
            write_json(notes, dict(counts=stamp['counts'], results=stamp['results'], lost=lost, complete=complete))
            return dict(lost_counts=sorted(lost), lost_complete=complete) if lost or not complete else None
        return work

    def pack(self, system):
        def work(step):
            build, windows = getattr(self, f'{system}_build'), system == 'windows'
            stale = state.stale(build, system, self.files, self.compiler(system))
            if stale:                       # not a matter of choice
                raise Failed(f'the {system} programs are not those of this source: {stale}')
            for pack, maker in state.OWN_PACKS.items():
                self.run(step, sys.executable, '-B', RECOMP / f'tools/local/{maker}.py', '--output', build / 'program-pgo' / pack)
            self.folders[system].parent.mkdir(parents=True, exist_ok=True)
            self.run(step, sys.executable, '-B', HERE / 'pack_release.py', '--build', build, '--program', 'program-pgo', '--counts', build / 'game-counts',
                     '--toolchain', getattr(self, f'{system}_toolchain'), '--python', getattr(self, f'{system}_python'), '--output', self.folders[system],
                     *(['--windows'] if windows else []))
            self.same_source()
            return dict(build=(self.folders[system] / 'app/BUILD').read_text().strip())
        return work

    def make(self, system):
        def work(step):
            image, out = one(self.disc, '*.bin'), self.made[system]
            out.mkdir(parents=True, exist_ok=True)
            for f in out.iterdir():
                if f.is_file():
                    f.unlink()
            if system == 'linux':
                self.linux_tool(step, 'build')
            else:
                self.run(step, sys.executable, '-B', RECOMP / 'packaging/windows/build_zip.py', '--release', self.folders[system], '--output', out, '--image', image)
            wanted = KINDS[:3] if system == 'linux' else KINDS[3:]
            return dict(files={(f := one(out, k)).name: state.digest(f) for k in wanted})
        return work

    def linux_tool(self, step, steps):
        self.run(step, sys.executable, '-B', RECOMP / 'packaging/linux/make_downloads.py', '--release', self.folders['linux'], '--output', self.made['linux'],
                 '--disc', self.disc, '--cache', self.packages_cache, '--date', self.date, '--jobs', self.a.jobs, '--port', self.a.port + 9, '--steps', steps)

    def start(self, kind, port):
        def work(step):
            tool = [sys.executable, '-B', HERE / 'first_start.py']
            rest = ['--disc', self.disc, '--port', self.a.port + port]
            if kind == 'appimage':
                self.run(step, *tool, one(self.made['linux'], KINDS[0]), *rest)
                return
            data, folder = self.work / 'starts' / f'{kind}-data', self.work / 'starts' / kind
            for f in (data, folder):
                shutil.rmtree(f, ignore_errors=True)
            folder.mkdir(parents=True)
            if kind == 'tar':
                with tarfile.open(one(self.made['linux'], KINDS[2])) as t:
                    t.extractall(folder, filter='tar')
                self.run(step, *tool, folder / 'duke-ttk-recomp', *rest, '--data', data, '--vanilla')      # both are kept for the tour
                return
            if not shutil.which('wine') or not (os.environ.get('DISPLAY') or os.environ.get('WAYLAND_DISPLAY')):
                raise NotPossible('no Wine or no desktop here; try the .zip on a Windows computer')
            with zipfile.ZipFile(one(self.made['windows'], KINDS[3])) as z:
                z.extractall(folder)
            self.run(step, *tool, next(folder.rglob('duke-ttk.exe')).parent, *rest, '--data', data, '--wine', '--patience', 900)     # slow without a graphics card
            shutil.rmtree(data)
            shutil.rmtree(folder)
        return work

    def tour(self, step):
        folder, data = self.work / 'starts/tar', self.work / 'starts/tar-data'
        shutil.rmtree(self.work / 'tour', ignore_errors=True)
        self.run(step, sys.executable, '-B', HERE / 'level_tour.py', folder / 'duke-ttk-recomp', '--disc', self.disc, '--data', data,
                 '--output', self.work / 'tour', '--port', self.a.port + 5)

    # ---- the whole
    def make_all(self):
        self.look()
        if self.missing():
            raise Failed('these are missing (see the release guide, "The first time"):\n  ' + '\n  '.join(self.missing()))
        self.advice()
        wanted = self.question()
        self.logs.mkdir(exist_ok=True)
        recipe, stamp = 'tools/release/Containerfile', state.read_json(self.linux_build / state.STAMP)
        if not self.compiler('linux') or stamp and stamp['source'].get(recipe) != self.files.get(recipe):
            self.key = ''
            self.step('image', 'the Linux build system', self.image)
            self.done = {}
        generate = self.why_generate()
        if generate:
            say(f'Generating the game code: {generate}.')
            self.key = ''
            self.step('generate', 'generate the game code', self.generate)
            self.done = {}
        self.key = state.together({**self.files, **{s: self.compiler(s) for s in state.SYSTEMS}})
        self.resume()
        for s, why in self.why_build().items():
            self.done.pop(f'build-{s}', None)                       # the stamp decides, not the notes
            if why:
                for later in [d for d in self.done if not d.startswith('build-')]:
                    del self.done[later]
                say(f'The {s.title()} programs need a build: {why}.')
                self.step(f'build-{s}', f'build for {s.title()}', self.build(s))
        for s in state.SYSTEMS:
            self.step(f'pack-{s}', f'pack the {s.title()} folder', self.pack(s))
        starts = [[('start-appimage', 'start the AppImage', self.start('appimage', 0)), ('start-tar', 'start the .tar.gz', self.start('tar', 1))],
                  [('start-flatpak', 'start the Flatpak', lambda step: self.linux_tool(step, 'flatpak'))]]
        self.side_by_side(
            [('linux', 'three Linux downloads, contents check', self.make('linux')), starts],
            [('windows', 'the Windows download, contents check', self.make('windows')), ('start-windows', 'start the Windows .zip under Wine', self.start('windows', 2))])
        if self.a.tour:
            self.step('tour', 'look at every level', self.tour)
        self.finish()
        if wanted:
            self.long_tests('all')

    def resume(self):
        old = state.read_json(self.work / 'run.json', {})
        if self.a.again or old.get('key') != self.key:
            return
        if self.output.is_dir() and (state.read_json(self.output / 'release.json') or {}).get('key') == self.key and not (self.a.tour and 'tour' not in old['done']):
            say('These downloads are finished already; everything is made once more.')
            return
        self.done, self.date = old['done'], old['date']
        if self.done:
            say('Going on where it stopped (--again starts over).')

    def advice(self):
        """What changed, and what that is worth. Never more than a few lines, never a refusal."""
        self.level, lines = state.suggestion(self.last(), self.files)
        say(f'Version {self.version}')
        for line in lines:
            say(line)
        known = state.read_json(self.previous / 'release.json')
        if known and known['version'] == self.version and state.differences(self.last() or {}, self.files):
            say(f'recomp/VERSION still says {self.version}, as in the last release.')

    def question(self):
        if self.a.skip_long_tests or self.a.long_tests or not sys.stdin.isatty():
            return self.a.long_tests
        hours = sum(long_tests.MINUTES.values()) / 60
        return input(f'Run the long tests afterwards (more than {hours:.0f} hours)? [y/N] ').strip().lower() in ('y', 'yes')

    def finish(self):
        """The four files and the record in one folder. Until here the folder keeps the release before."""
        files = {**self.done['linux']['files'], **self.done['windows']['files']}
        for s in state.SYSTEMS:
            for name in self.done[s]['files']:
                if state.digest(self.made[s] / name) != files[name]:
                    raise Failed(f'{name} is not the file that was checked; run it again with --again')
        new = self.work / 'downloads.new'
        shutil.rmtree(new, ignore_errors=True)
        new.mkdir()
        for s in state.SYSTEMS:
            for name in self.done[s]['files']:
                try:
                    os.link(self.made[s] / name, new / name)
                except OSError:
                    shutil.copyfile(self.made[s] / name, new / name)
        (new / 'SHA256SUMS').write_text(''.join(f'{h}  {n}\n' for n, h in sorted(files.items())))
        git = lambda *w: subprocess.run(['git', '--no-optional-locks', '-C', str(RECOMP.parent), *w], capture_output=True, text=True).stdout.strip()  # noqa: E731
        stamps = {s: state.read_json(getattr(self, f'{s}_build') / state.STAMP) for s in state.SYSTEMS}
        checks = {'contents, Linux': 'passed', 'contents, Windows': 'passed', **{n: r['result'] for n, r in self.done.items() if n.startswith('start-')},
                  'tour': self.done['tour']['result'] if 'tour' in self.done else 'skipped', **{f'long test {n}': 'skipped' for n in long_tests.NAMES}}
        self.record = dict(
            version=self.version, date=self.date, made=datetime.datetime.now(datetime.timezone.utc).isoformat(timespec='seconds'),
            commit=git('rev-parse', 'HEAD'), uncommitted_changes=bool(git('status', '--porcelain', '--untracked-files=no')),
            source=state.together(self.files), programs={s: dict(source=state.together(v['source']), results=v['results'], build=self.done[f'pack-{s}']['build'],
                                                                 lost_counts=sorted(v['lost_counts']),
                                                                 lost_complete=v.get('lost_complete', False)) for s, v in stamps.items()},
            downloads=files, suggested=self.level or 'nothing more', checks=checks, seconds={n: r['seconds'] for n, r in self.done.items()}, key=self.key)
        write_json(new / 'release.json', self.record)
        write_json(self.work / 'source.json', dict(key=self.key, files=self.files))
        old = self.work / 'downloads.old'
        shutil.rmtree(old, ignore_errors=True)
        if self.output.exists():
            os.replace(self.output, old)
        os.replace(new, self.output)
        shutil.rmtree(old, ignore_errors=True)
        say(f'\nREADY: {self.output}')
        for name in files:
            say(f'  {(self.output / name).stat().st_size / 1e6:6.1f} MB  {name}')
        skipped = [n for n, r in checks.items() if r != 'passed' and not n.startswith('long test')]
        say('Contents check and starts passed.' + (f' Not run: {", ".join(skipped)}.' if skipped else ''))
        if 'tour' in self.done:
            say(f'The level pictures: {self.work / "tour/level-tour.png"}')
        lost = sorted({f for v in stamps.values() for f in v['lost_counts']})
        if lost:
            say(f'Built without their training counts, so perhaps slower: {state.some(lost, 6)}. The long test "speed" shows whether it matters.')
        unknown = [s for s, v in stamps.items() if not v.get('lost_complete')]
        if unknown:
            say(f'Which functions were built without their training counts is not fully known ({", ".join(unknown)}): some of the build folder was '
                'compiled outside this script or by a build that stopped. A build in an empty folder with the same counts names them all.')
        say('Now play it. Nothing was published.')

    def long_tests(self, names):
        record = state.read_json(self.output / 'release.json')
        if not record:
            raise Failed(f'no finished downloads in {self.output}')
        for name, known in record['downloads'].items():
            if not (self.output / name).is_file() or state.digest(self.output / name) != known:
                raise Failed(f'{name} is not the file of release.json')
        build = self.folders['linux'] / 'app/BUILD'
        whole = build.is_file() and build.read_text().strip() == record['programs']['linux']['build']
        rows, folder = long_tests.run(argparse.Namespace(
            work=self.work, downloads=self.output, packages=self.made['linux'], release=self.folders['linux'] if whole else None,
            previous=self.previous / 'downloads' if (self.previous / 'downloads').is_dir() else None, disc=self.disc, cache=self.packages_cache,
            date=record['date'], jobs=self.a.jobs, port=self.a.port + 9, freeze_minutes=60), long_tests.chosen(names))
        for n in long_tests.chosen(names):
            mine = [r['result'] for r in rows if r['test'] == n or r['test'].startswith(n + '-')]
            if mine:
                record['checks'][f'long test {n}'] = next((x for x in ('FAILED', 'STOPPED', 'not possible') if x in mine), 'passed')
        write_json(self.output / 'release.json', record)
        if any(r['result'] in ('FAILED', 'STOPPED') for r in rows):
            raise Failed(f'long tests: see {folder / "SUMMARY.txt"}')

    def check(self):
        self.look()
        self.advice()
        for line in self.missing():
            say(f'missing: {line}')
        if self.why_generate():
            say(f'Generate the game code: {self.why_generate()}.')
        for s, why in self.why_build().items():
            say(f'{s.title()} programs: ' + (f'a build is needed, {why}.' if why else 'they fit, no build.'))

    def published(self):
        """This computer's note of what was released: the next release is compared with it."""
        record, source = state.read_json(self.output / 'release.json'), state.read_json(self.work / 'source.json')
        if not record or not source or source['key'] != record['key']:
            raise Failed(f'no finished downloads in {self.output}')
        new = self.work / 'previous.new'
        shutil.rmtree(new, ignore_errors=True)
        shutil.copytree(self.output, new / 'downloads')
        write_json(new / 'source.json', source['files'])
        write_json(new / 'release.json', record)
        shutil.rmtree(self.previous, ignore_errors=True)
        os.replace(new, self.previous)
        say(f'{record["version"]} is the last release now. The next one is compared with it.')


def one(folder, pattern):
    found = sorted(folder.glob(pattern))
    if len(found) != 1:
        raise Failed(f'{len(found)} files {pattern} in {folder}')
    return found[0]


def main(words=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('command', nargs='?', default='make', choices=('make', 'check', 'test', 'published'))
    p.add_argument('--tour', action='store_true', help='also visit every level and take its picture (about 10 minutes)')
    p.add_argument('--long-tests', action='store_true', help='run the long tests afterwards, without a question')
    p.add_argument('--skip-long-tests', action='store_true', help='do not ask about the long tests')
    p.add_argument('--tests', default='all', help=f'test: some of {", ".join(long_tests.NAMES)}')
    p.add_argument('--again', action='store_true', help='start over instead of going on')
    p.add_argument('--work', type=Path, default=Path.home() / '.cache/dnttk-build')
    p.add_argument('--disc', type=Path, help='the folder with .cue and .bin (default: game)')
    p.add_argument('--jobs', type=int, default=max(1, min(8, (os.cpu_count() or 4) // 2)))
    p.add_argument('--port', type=int, default=9560, help='the first of ten free ports for the test games')
    a = p.parse_args(words)
    a.work = a.work.expanduser().resolve()
    began = time.monotonic()
    try:
        r = Release(a)
        {'make': r.make_all, 'check': r.check, 'published': r.published, 'test': lambda: r.long_tests(a.tests)}[a.command]()
    except (Failed, ValueError) as e:
        say(f'\nFAILED  {e}')
        if a.command == 'make':
            say('Put it right and give the same command: it goes on from there.')
        return 1
    except KeyboardInterrupt:
        say('\nStopped. The same command goes on from there.')
        return 130
    if a.command in ('make', 'test'):
        say(f'{(time.monotonic() - began) / 60:.0f} minutes in all.')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
