#!/usr/bin/env python3
"""D24: what a release is made of, and whether the built programs still belong to it.

Every file of the source has one kind:

  program   goes into the program or decides how it is built. Everything that is
            not known to be something else is of this kind, so a new file is safe.
  pack      goes into the downloads as it is, or packs and checks them
  none      documents, tests and developer tools: not in a download

A successful build writes a stamp into its build folder: the hashes of its source,
its training counts, its compiler and its results. The programs may be packed
only while all of that is still so; otherwise release.py builds again.
"""
import hashlib
import json
import os
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]      # recomp/
STAMP = 'release-stamp.json'
SYSTEMS = ('linux', 'windows')
SKIP_DIRS = {'.git', '.venv', '__pycache__', '.github'}
SKIP_TOP = ('analysis', 'config', 'disc', 'docs', 'generated', 'patches', 'recomp-ui', 'saves', 'tests')
CARDS = ('.mcd', '.mcr')
REPORTS = ('psx_last_run_report.json', 'disc_probe.json', 'catalog_identity.json')     # what a run leaves there

# Tools that make a part of the program. (check_inputs() finds one that is missing here.)
PROGRAM_TOOLS = {'tools/release/' + n for n in ('build_program.sh', 'build_windows.py', 'link_program.py', 'launcher.c', 'Containerfile')} | {
    'tools/local/' + n for n in ('game_code.py', 'thread_locals.py', 'embed_night_vision_audio.py', 'fix_sdl_x11_time.py')}
# They try finished downloads: a repair of one of them does not ask for new downloads.
CHECKS = {'tools/release/' + n for n in ('first_start.py', 'level_tour.py', 'long_tests.py', 'release.py', 'release_state.py', 'update_file.py')} | {'packaging/linux/check_flatpak.py'}
# Made again for every release by release.py, so they may change without a build.
OWN_PACKS = {'ttk-inv-digits.pack': 'build_ttk_inv_digits', 'ttk-mission-items.pack': 'build_ttk_mission_items',
             'ttk-security-monitor.pack': 'build_ttk_security_monitor'}
REMADE = {f'tools/local/{n}.py' for n in (*OWN_PACKS.values(), 'build_ttk_inv_icons')}
PROGRAM_ASSETS = ('assets/audio/', 'assets/windows/', 'assets/psxrecomp.')

# Which game code the recompiler writes. A change here needs the generated C once more.
GENERATOR = ('psxrecomp/recompiler/', 'psxrecomp/bios/', 'psxrecomp/psxrecomp_cli.py', 'seeds/', 'game.local.toml')
# (pattern, what it is, the tests that show a fault in it)
WORTH_TESTING = (
    (r'(psxrecomp/recompiler|psxrecomp/bios|seeds)/|game\.local\.toml$', 'decides how the game itself is translated', 'long'),
    (r'CMakeLists\.txt$|cmake/|\.cmake$|tools/release/(build_|link_|Containerfile)', 'decides how the programs are built', 'long'),
    (r'psxrecomp/runtime/.*(thread|worker|render|replay|gpu|gl_|savestate|cycle|timing|event|dma|traps|memory|interp|overlay|spu|cdrom|interrupt|irq|data_shards)', 'runs, times or draws the game', 'long'),
    (r'src/ttk/.*(replay|view_clock|fast_timing|redraw|native_|lamp_bake|snapshot|worker|render)', 'runs, times or draws the game', 'long'),
    (r'tools/local/(setup_engine|player|run|game_code|held_files|host_power|gpu_auto)\.py$|tools/release/launcher\.c$', 'sets the game up and starts it', 'systems'),
    (r'packaging/linux/|packaging/windows/|tools/release/pack_', 'packs the downloads', 'systems'),
)


def kind(name, shipped=()):
    """The kind of a file, by its path below recomp/ (or '../NAME' for the repository's own)."""
    if name.startswith('../'):
        return 'pack' if name in ('../README.md', '../LICENSE') else 'none'
    top = name.split('/')[0]
    if top in SKIP_TOP or name in REPORTS or name.endswith('.md') or name.startswith(('.', 'psxrecomp/.', 'psxrecomp/docs/')) \
            or '/tests/' in name or name.endswith(CARDS):
        return 'none'
    if name in CHECKS or name.startswith('tools/release/gate/'):
        return 'none'
    if name in PROGRAM_TOOLS:
        return 'program'
    if name.startswith('tools/local/'):
        return 'pack' if name in REMADE or Path(name).stem in shipped else 'none'
    if name.startswith('tools/release/'):
        return 'pack'
    if name.startswith('tools/'):
        return 'none'
    if name.startswith('assets/'):
        return 'program' if name.startswith(PROGRAM_ASSETS) else 'pack'
    if top == 'packaging' or name in ('VERSION', 'game_options.toml'):
        return 'pack'
    return 'program'


def digest(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        while part := f.read(1 << 20):
            h.update(part)
    return h.hexdigest()


def together(rows):
    """One hash of a {name: hash} table."""
    return hashlib.sha256(json.dumps(sorted(rows.items())).encode()).hexdigest()


def source(root=ROOT, shipped=()):
    """{name: hash} of every file that is in a release or makes one."""
    out = {}
    for folder, dirs, files in os.walk(root):
        here = Path(folder)
        dirs[:] = sorted(d for d in dirs if d not in SKIP_DIRS and not (here == root and (d in SKIP_TOP or d.startswith('build'))))
        for f in files:
            name = (here / f).relative_to(root).as_posix()
            if kind(name, shipped) != 'none' and (here / f).is_file():
                out[name] = digest(here / f)
    for name in ('../README.md', '../LICENSE'):
        if (root / name).is_file():
            out[name] = digest(root / name)
    return out


def program_part(files, system):
    """The files a system's program is built from. The version is in the properties of the Windows programs."""
    return {n: h for n, h in files.items() if kind(n) == 'program' or system == 'windows' and n == 'VERSION'}


def generator_part(files):
    return {n: h for n, h in files.items() if n.startswith(GENERATOR)}


def folder_hash(paths, base):
    """One hash of files and of everything in folders."""
    rows = {}
    for p in paths:
        for f in sorted(p.rglob('*')) if p.is_dir() else [p]:
            if f.is_file():
                rows[f.relative_to(base).as_posix()] = digest(f)
    return together(rows)


def results(build, system):
    """What pack_release.py takes from a build folder. The own packs are not here: they are made again."""
    exe = '.exe' if system == 'windows' else ''
    tree = build / 'program-pgo'
    return [build / f'duke-ttk{exe}', build / f'recompiler/psxrecomp-game{exe}', tree / f'Duke_Nukem__Time_to_Kill_Recompiled{exe}',
            tree / 'player-link', tree / 'game-code-key', tree / 'bios', tree / 'mods', build / 'game-counts']


def counts(build, system):
    """The training counts the build reads."""
    if system == 'windows':
        return [build / 'all.profdata'] if (build / 'all.profdata').is_file() else []
    return sorted((build / 'program-pgo').rglob('*.gcda'))


def write_stamp(build, system, files, compiler, lost=(), complete=True):
    missing = [p.name for p in results(build, system) if not p.exists()]
    if missing:
        raise ValueError(f'the build left no {", ".join(missing)}')
    (build / STAMP).write_text(json.dumps(dict(
        source=program_part(files, system), compiler=compiler,
        counts=folder_hash(counts(build, system), build), results=folder_hash(results(build, system), build), lost_counts=dict(lost), lost_complete=complete), indent=1) + '\n')


# GCC, then Clang: a function that changed since the training, and one the training never saw. (Clang names the
# second kind only with -Wprofile-instr-unprofiled; build_windows.py leaves it off, most of it is code nobody ran.)
LOST = (r"([^/\s]+):\d+:\d+: warning: [^\n]*?function ['\u2018](.+?)['\u2019] does not match its profile data",
        r'([^/\s]+): function control flow change detected \(hash mismatch\) (\S+)', r'([^/\s]+): no profile data available for function (\S+)')
LOST_NOTES = 'release-lost-counts.json'         # of all builds with the same counts
STAND_INS = ('psx_dispatch_game_compiled', 'psx_game_text_native_ok', 'psx_game_text_native_ok_full')     # the player's game code replaces them


def lost_counts(log, before=()):
    """{function: file} that a build is optimized without its training counts. A build names only what it compiled:
    before is what the builds until now named; it stays, but for the files compiled again."""
    found = {name: file for pattern in LOST for file, name in re.findall(pattern, log) if name not in STAND_INS}
    return dict(sorted({**{n: f for n, f in dict(before).items() if f'/{f}.o' not in log}, **found}.items()))


def compiled(build):
    """Whether a build folder holds compiled code of the program."""
    tree = build / 'program-pgo'
    return any(p.suffix in ('.o', '.obj') for p in tree.rglob('*.o*')) if tree.is_dir() else False


def lost_before(build, system):
    """(what the builds of this folder until now named, whether that is all of it). A build names only what it
    compiled, so the list is whole only when every object here was made under our eyes: the folder was empty, or our
    last build with these counts left it as it is now. Code compiled by hand, or by a build that stopped, was not seen."""
    known = read_json(build / LOST_NOTES)
    if not compiled(build):
        return {}, True
    if not known or known.get('counts') != folder_hash(counts(build, system), build):
        return {}, False
    here = all(p.exists() for p in results(build, system)) and folder_hash(results(build, system), build)
    noted = (build / LOST_NOTES).stat().st_mtime_ns
    if any(p.stat().st_mtime_ns > noted for p in (build / 'program-pgo').rglob('*.o*') if p.suffix in ('.o', '.obj')):
        return known['lost'], False                  # compiled after our note: by hand, or by a build that stopped before its link
    return known['lost'], bool(known.get('complete') and known.get('results') == here)


def read_json(path, default=None):
    try:
        return json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return default


def differences(old, new):
    return sorted(n for n in {*old, *new} if old.get(n) != new.get(n))


def stale(build, system, files, compiler):
    """Why this build folder needs a build, in plain words; '' when its programs are those of the source."""
    stamp = read_json(build / STAMP)
    if not stamp:
        return 'no build of it is recorded here'
    changed = differences(stamp['source'], program_part(files, system))
    if changed:
        return some(changed) + ' changed'
    if stamp['compiler'] != compiler:
        return 'the compiler is another one'
    if stamp['counts'] != folder_hash(counts(build, system), build):
        return 'the training counts are new'
    if any(not p.exists() for p in results(build, system)) or stamp['results'] != folder_hash(results(build, system), build):
        return 'its programs are not the ones that were built'
    return ''


def some(names, most=3):
    names = [Path(n).name if len(names) > 1 else n for n in names]
    return ', '.join(names[:most]) + (f' and {len(names) - most} more' if len(names) > most else '')


def suggestion(before, files):
    """(level, plain lines): level is '', 'tour', 'systems' or 'long'. before is the source of the last release."""
    if before is None:
        return 'long', ['No earlier release is recorded here: long tests suggested.']
    changed = differences(before, files)
    if not changed:
        return '', ['Nothing in the downloads changed since the last release.']
    found = {}
    for name in changed:
        for pattern, what, tests in WORTH_TESTING:
            if re.search(pattern, name):
                found.setdefault(tests, []).append((name, what))
                break
    lines = []
    for tests, words in (('long', 'long tests suggested'), ('systems', 'the long tests "packages" and "systems" suggested')):
        if tests in found:
            names, what = [n for n, _ in found[tests]], found[tests][0][1]
            lines.append(f'{some(names)} changed ({what}): {words}.')
    if lines:
        return ('long' if 'long' in found else 'systems'), lines
    if any(kind(n) == 'program' for n in changed):
        return 'tour', [f'{some([n for n in changed if kind(n) == "program"])} changed: a level tour (--tour) is enough.']
    return '', [f'{some(changed)} changed: the everyday checks are enough.']


def check_inputs(text, prefix):
    """The files `ninja -t inputs` and `ninja -t deps` name below prefix, that kind() does not take for the program's."""
    wrong = set()
    for name in set(re.findall(re.escape(prefix.rstrip('/')) + r'/([^\s:|]+)', text)):
        name = os.path.normpath(name)
        if name.startswith(('generated/', 'build')) or name in REMADE or name.startswith('assets/ui/'):
            continue
        if kind(name) != 'program' and name != 'VERSION':
            wrong.add(name)
    return sorted(wrong)
