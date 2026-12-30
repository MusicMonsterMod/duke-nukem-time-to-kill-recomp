#!/usr/bin/env python3
"""D24I: the recompiled game code, compiled and linked on the player's computer.

The normal build compiles the generated C with the rest. The release is built
without it (CMake TTK_SPLIT_GAME_CODE) and ends in one relocatable object with
everything else, already optimized: app/program/program.o. The first start makes
the generated C from the player's disc, compiles it and links the two into the
game, with the same direct calls and variables as in the normal build. This file
is the one description of that: which files are compiled, with which flags, how
they are linked, and the key that ties them to the program. CMake, the release
packer and the first-start setup (setup_engine.py) all use it.

    game_code.py key --header FILE          write the key for the program's build
    game_code.py build --output OBJECT      compile generated/ into one object

Only the Python standard library.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import time

from held_files import in_use, make_folder, patient, replace, unlink, write  # noqa: F401
import thread_locals

ROOT = Path(__file__).resolve().parents[2]
# What the generated C includes, besides its own declarations and the C library.
HEADERS = ('cpu_state.h', 'debug_server.h', 'interrupts.h', 'pgxp_hooks.h', 'psx_cyc.h', 'psx_cycles.h', 'psx_game_code.h',
           'psx_icache.h', 'psx_runtime.h')
INCLUDE = 'psxrecomp/runtime/include'
ENTRY = 'psxrecomp/runtime/src/psx_game_code_entry.c'
TIMING = 'src/ttk/fast_timing.h'
SEEDS = 'seeds/ghidra_funcs.txt'
# Where the BIOS copies itself, as addresses: the recompiler's default (no BIOS data).
PROFILE = 'psxrecomp/bios/SCPH1001.toml'
STEM = 'SLUS_005.83'
# The definitions of CMakeLists.txt that the generated C or its headers read.
DEFINES = ('NDEBUG', 'PSX_ENABLE_BLOCK_CYCLES=1', 'PSX_NATIVE_BUILD=1', 'PSX_HAS_GAME_DISPATCH=1')
FLAGS = ('-fzero-initialized-in-bss', '-w')
# D15: these functions keep projection provenance (CMakeLists.txt).
PGXP = re.compile(rb'^void func_800(10000|11020|1205C|12960)', re.M)
# One file is a single function of 2.5 MB (80012960). At -O1 GCC 12 spends 150 s
# and more on it, in passes whose time grows with its square; 30 s without them.
HUGE, HUGE_FLAGS = 2_400_000, ['-fno-tree-pta', '-fno-tree-dominator-opts', '-fno-forward-propagate']
# The counts always fit: they ship with the program that makes the same C, and the
# early inlining is -O3's (14) in both, so counts of -O2 and -O3 fit each other. A
# function that never ran in training is compiled as without counts.
EARLY = '--param=early-inlining-insns=14'
PROFILE_FLAGS = [EARLY, '-fprofile-partial-training', '-Wno-missing-profile']
TRAIN_FLAGS = [EARLY, '-fprofile-generate', '-fprofile-update=atomic']
CLANG_COUNTS = 'game.profdata'
# D24M: a variable each thread has for itself. x86-64 code names it with an %fs:
# operand, of which Intel's performance cores finish about one a cycle, against
# three plain ones: fetch the thread's address once a function instead. The game
# code becomes part of the program, never of a shared library, so the distance
# from that address is known at the link (local-exec). -fgcse is part of -O2: it
# is for what is compiled at -O1, where the address was fetched again and again.
# GCC for x86-64 Linux only (`thread_flags`).
SEGMENT_FLAG = '-mno-tls-direct-seg-refs'
THREAD_FLAGS = (SEGMENT_FLAG, '-ftls-model=local-exec', '-fgcse')
FORMAT = 1
# Windows: a console program gets no window, and what it starts shares its hidden console.
QUIET = {'creationflags': subprocess.CREATE_NO_WINDOW} if os.name == 'nt' else {}


def config_text(config):
    """The parts of a game config that shape the generated code."""
    import tomllib
    data = tomllib.loads(Path(config).read_text(encoding='utf-8'))
    game = {k: data['game'][k] for k in ('id', 'load_address', 'entry_pc', 'text_size', 'stack_base')}
    recompiler = {k: v for k, v in data['recompiler'].items() if k not in ('out_dir', 'seeds')}
    return json.dumps([game, recompiler], sort_keys=True)


def headers(root=ROOT, start=HEADERS):
    """The runtime headers the generated code includes, followed through them."""
    include, todo, seen = Path(root) / INCLUDE, list(start), set()
    while todo:
        name = todo.pop()
        if name in seen or not (include / name).is_file():
            continue
        seen.add(name)
        todo += re.findall(r'^\s*#\s*include\s+"([^"]+)"', (include / name).read_text(encoding='utf-8', errors='replace'), re.M)
    return sorted(seen)


def key(root=ROOT, config=None, codegen_hash=''):
    """The contract between program and game code, as 32 hex digits."""
    root = Path(root)
    h = hashlib.sha256()
    parts = [str(FORMAT), codegen_hash, config_text(config or root / 'game.local.toml'),
             json.dumps([DEFINES, PGXP.pattern.decode(), THREAD_FLAGS])]
    for part in parts:
        h.update(part.encode() + b'\0')
    for name in [f'{INCLUDE}/{n}' for n in headers(root)] + [ENTRY, TIMING, SEEDS, PROFILE]:
        h.update(name.encode() + b'\0' + (root / name).read_bytes() + b'\0')
    return h.hexdigest()[:32]


def recompiler_hash(recompiler):
    out = subprocess.run([str(recompiler), '--codegen-hash'], capture_output=True, text=True, check=True, **QUIET).stdout
    return out.strip()


def image_sha256(exe):
    """The boot executable's image, without its 2048-byte header."""
    return hashlib.sha256(Path(exe).read_bytes()[2048:]).hexdigest()


def write_if_changed(path, text):
    path = Path(path)
    if not path.is_file() or path.read_text() != text:
        make_folder(path.parent)
        write(path, text)


class Canceled(Exception):
    pass


def digest(path):
    h = hashlib.sha256()
    with patient(open, path, 'rb') as f:
        while block := f.read(1 << 20):
            h.update(block)
    return h.hexdigest()


# -- A finished file is only believed with its record: NAME.ok holds its size and
# hash. What a power cut, a full disk or a crash left behind fails the check and
# counts as not there.

def record(path):
    path = Path(path)
    ok, part = path.with_name(path.name + '.ok'), path.with_name(path.name + '.ok.part')
    write(part, f'{path.stat().st_size} {digest(path)}\n')
    replace(part, ok)


def finished(path):
    path = Path(path)
    try:
        size, value = path.with_name(path.name + '.ok').read_text().split()
        return path.stat().st_size == int(size) and digest(path) == value
    except (OSError, ValueError):
        return False


# -- A tool and everything it starts end together, and with this process.

# Windows: a start that failed before the program ran is tried again. 5, 32, 33: another
# program has its file open. 731: Wine and Proton, the new process ended while it was
# being made. A program that ran and failed is never started again here.
START_AGAIN, START_PAUSES = (5, 32, 33, 731), (0.2, 0.5, 1, 2)


# Windows ended a program before it ran: a library not found, refused, or open elsewhere.
NOT_LOADED = (0xC0000135, 0xC0000022, 0xC0000043)


# Why Windows will not run a program at all; waiting does not help (winerror.h, ntstatus.h).
VIRUS, GROUP_POLICY = (225, 226), (1260,)
CODE_POLICY = (4551, 4556, 4557, 4558, 4559, 4580, 4581, 4582)       # Smart App Control, or App Control of an organization


def refused_by(error):
    """'virus', 'group' or 'policy' when a rule of Windows stopped a program or a library
    of it; None for everything else."""
    if isinstance(error, ImportError):
        return 'policy' if module_refused(str(error)) else None
    code = getattr(error, 'winerror', None)
    if isinstance(error, CompileFailed):
        # A program that started and then was refused a library ends with a status of that family.
        if (error.code or 0) >> 16 & 0xFFFF == 0xC0E9:
            return 'policy'
        # The compiler starts its linker itself and gives Windows' number: "... (0x11C7)". A step
        # in the packed Python (packs, movie and geometry routines) says it in its own error text.
        told = re.search(r'unable to execute command: .*\(0x([0-9A-Fa-f]+)\)', error.detail)
        named = re.search(r'\[WinError (\d+)\]', error.detail)
        ended = re.search(r'\(exit (-?\d+)\)', error.detail)
        if ended and int(ended[1]) >> 16 & 0xFFFF == 0xC0E9 or 'ImportError: ' in error.detail and module_refused(error.detail):
            return 'policy'
        code = int(told[1], 16) if told else int(named[1]) if named else None
    for kind, codes in (('virus', VIRUS), ('group', GROUP_POLICY), ('policy', CODE_POLICY)):
        if code in codes:
            return kind
    return None


def module_refused(text):
    """A module of the packed Python: the error has no number, and its text is in the player's
    language. With Smart App Control on that is the likely cause; else only Windows' English words tell."""
    return 'DLL load failed' in text and (smart_app_control() == 1 or 'Application Control policy' in text)


def smart_app_control():
    """Its state as Windows keeps it: 1 on, 2 only evaluating, 0 off; None when it is not
    there or cannot be read. Only read, never changed."""
    if os.name != 'nt':
        return None
    try:
        import winreg
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SYSTEM\CurrentControlSet\Control\CI\Policy') as key:
            return int(winreg.QueryValueEx(key, 'VerifiedAndReputablePolicyState')[0])
    except (ImportError, OSError, TypeError, ValueError):
        return None


def was_held(detail, code=0):
    """A tool could not open a file: an antivirus program that looks at each new
    file for a while gives the same answer as a real refusal."""
    return (code or 0) & 0xFFFFFFFF in NOT_LOADED or any(t in detail.lower() for t in ('permission denied', 'being used by another process'))


class Holds:
    """Waiting until another program lets go of a file, in a setup only (it sets the
    two hooks): about three minutes for one obstacle, then the player is asked."""
    PAUSES = (0.2, 0.5, 1, 2, 3) + (5,) * 34
    told = None         # called with what waits, and with None when it goes on
    check = None        # raises when the player cancels

    @classmethod
    def wait(cls, turn, what):
        """One pause. False: no more of them."""
        if not cls.told or turn >= len(cls.PAUSES):
            return False
        cls.told(what)
        for _ in range(round(cls.PAUSES[turn] / 0.1)):
            cls.check()
            time.sleep(0.1)
        return True

    @classmethod
    def over(cls):
        if cls.told:
            cls.told(None)


def start_patiently(start, what, log=None):
    """start(), again when the start itself was refused."""
    turn = 0
    while True:
        try:
            made = start()
            if turn > len(START_PAUSES):
                Holds.over()
            return made
        except OSError as e:
            code = getattr(e, 'winerror', None)
            if code not in START_AGAIN:
                raise
            if turn < len(START_PAUSES):
                if log:
                    log(f'start again: {what} (Windows error {code})')
                time.sleep(START_PAUSES[turn])
            elif code == 731 or not Holds.wait(turn - len(START_PAUSES), what):
                raise
            turn += 1


class Children:
    """The tools of this run. POSIX: each is the head of its own process group;
    `ledger` lists the living ones and they hold `ledger`.lock, so a later start
    can end what a killed one left (`end_leftovers`). Windows: each has a job
    object, which ends it and all it started, also when this process is gone."""
    ledger = None
    held = None
    jobs = {}
    living = set()
    log = None          # a setup's log

    @classmethod
    def keep(cls, ledger):
        cls.ledger = Path(ledger)
        if os.name != 'nt':
            cls.held = patient(open, cls.ledger.with_suffix('.lock'), 'a')
            import fcntl
            fcntl.flock(cls.held, fcntl.LOCK_SH)

    @classmethod
    def start(cls, command, **options):
        if os.name == 'nt':
            child = start_patiently(lambda: subprocess.Popen(command, **options, **QUIET),
                                    f'{Path(command[0]).name} {" ".join(command[1:])[-120:]}', cls.log)
            cls._into_job(child)
        else:
            child = subprocess.Popen(command, start_new_session=True,
                                     pass_fds=(cls.held.fileno(),) if cls.held else (), **options)
        cls.living.add(child.pid)
        cls._write()
        return child

    @classmethod
    def ended(cls, child):
        cls.living.discard(child.pid)
        cls._close_job(child)
        cls._write()

    @classmethod
    def kill(cls, child):
        try:
            if os.name == 'nt':
                cls._close_job(child)      # the compiler's own linker too
                child.kill()
            else:
                os.killpg(child.pid, signal.SIGKILL)
        except OSError:
            pass
        child.wait()
        cls.ended(child)

    @classmethod
    def _write(cls):
        if cls.ledger and os.name != 'nt':
            try:
                write(cls.ledger, ' '.join(map(str, cls.living)))
            except OSError:
                pass     # a full disk must not hide the real error

    @classmethod
    def end_leftovers(cls, ledger, programs):
        """Called while no other setup runs: ends the tools of one that was killed.
        A process counts only while the ledger's lock is held and when it is one
        of ours (`programs`: the folder they are in)."""
        ledger = Path(ledger)
        lock = ledger.with_suffix('.lock')
        if os.name == 'nt' or not lock.is_file():
            return 0
        import fcntl
        count = 0
        with patient(open, lock, 'a') as f:
            for attempt in range(50):
                try:
                    fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
                    return count
                except OSError:
                    pass
                if attempt == 0:
                    try:
                        groups = [int(x) for x in ledger.read_text().split()]
                    except (OSError, ValueError):
                        groups = []
                    for group in groups:
                        if belongs(group, programs):
                            try:
                                os.killpg(group, signal.SIGKILL)
                                count += 1
                            except OSError:
                                pass
                    if not count:
                        break       # nothing of ours: unique names keep them apart
                time.sleep(0.1)
        return count

    @classmethod
    def _into_job(cls, child):
        import ctypes
        from ctypes import wintypes
        kernel = ctypes.WinDLL('kernel32', use_last_error=True)
        kernel.CreateJobObjectW.restype = wintypes.HANDLE
        kernel.CreateJobObjectW.argtypes = (ctypes.c_void_p, wintypes.LPCWSTR)
        kernel.SetInformationJobObject.argtypes = (wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD)
        kernel.AssignProcessToJobObject.argtypes = (wintypes.HANDLE, wintypes.HANDLE)

        class Basic(ctypes.Structure):
            _fields_ = [('process_time', ctypes.c_int64), ('job_time', ctypes.c_int64), ('flags', wintypes.DWORD),
                        ('min_set', ctypes.c_size_t), ('max_set', ctypes.c_size_t), ('active', wintypes.DWORD),
                        ('affinity', ctypes.c_size_t), ('priority', wintypes.DWORD), ('scheduling', wintypes.DWORD)]

        class Extended(ctypes.Structure):
            _fields_ = [('basic', Basic), ('io', ctypes.c_uint64 * 6), ('process_memory', ctypes.c_size_t),
                        ('job_memory', ctypes.c_size_t), ('peak_process', ctypes.c_size_t), ('peak_job', ctypes.c_size_t)]
        limits = Extended()
        limits.basic.flags = 0x2000   # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        job = kernel.CreateJobObjectW(None, None)
        if job:
            kernel.SetInformationJobObject(job, 9, ctypes.byref(limits), ctypes.sizeof(limits))
            kernel.AssignProcessToJobObject(job, int(child._handle))
            cls.jobs[child.pid] = job

    @classmethod
    def _close_job(cls, child):
        job = cls.jobs.pop(child.pid, None)
        if job:
            import ctypes
            from ctypes import wintypes
            close = ctypes.WinDLL('kernel32').CloseHandle
            close.argtypes = (wintypes.HANDLE,)
            close(job)


def belongs(pid, folder):
    """Whether a process runs one of the programs in `folder` (its group's head
    may have ended before the others: then ask the group's members)."""
    try:
        listed = subprocess.run(['ps', '-A', '-o', 'pgid=', '-o', 'args='], capture_output=True, text=True, errors='replace').stdout
        lines = [line.split(None, 1) for line in listed.splitlines()]
        return any(len(x) == 2 and x[0] == str(pid) and str(folder) in x[1] for x in lines)
    except OSError:
        pass
    for entry in Path('/proc').glob('[0-9]*'):     # a system without ps
        try:
            if os.getpgid(int(entry.name)) == pid and str(folder).encode() in (entry / 'cmdline').read_bytes():
                return True
        except (OSError, ValueError):
            pass
    return False


class CompileFailed(Exception):
    """`detail` is the compiler's own output, for the log."""
    def __init__(self, name, detail, code=0):
        super().__init__(f'compiling {name} failed')
        self.name, self.detail, self.code = name, detail, code


def available_memory():
    """Free memory in bytes a new process can use, or None where unknown."""
    try:
        for line in Path('/proc/meminfo').read_text().splitlines():
            if line.startswith('MemAvailable:'):
                free = int(line.split()[1]) * 1024
                break
        else:
            return None
    except OSError:
        return windows_memory() if os.name == 'nt' else None
    # A container or a session limit can be lower than the computer's memory.
    try:
        group = Path('/sys/fs/cgroup') / Path('/proc/self/cgroup').read_text().split('::', 1)[1].strip().lstrip('/')
        while str(group).startswith('/sys/fs/cgroup'):
            top, used = group / 'memory.max', group / 'memory.current'
            if top.is_file() and top.read_text().strip() != 'max':
                cache = 0
                for line in (group / 'memory.stat').read_text().splitlines():
                    if line.startswith('inactive_file '):
                        cache = int(line.split()[1])
                free = min(free, int(top.read_text()) - int(used.read_text()) + cache)
            if group == Path('/sys/fs/cgroup'):
                break
            group = group.parent
    except (OSError, ValueError, IndexError):
        pass
    return max(0, free)


def windows_memory():
    import ctypes
    class Status(ctypes.Structure):
        _fields_ = [('length', ctypes.c_ulong), ('load', ctypes.c_ulong)] + [
            (n, ctypes.c_ulonglong) for n in ('total', 'free', 'total_page', 'free_page', 'total_virtual', 'free_virtual', 'extended')]
    status = Status(length=ctypes.sizeof(Status))
    return status.free if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)) else None


def usable_cores():
    try:
        return len(os.sched_getaffinity(0))
    except AttributeError:
        return os.cpu_count() or 2


def thread_flags(gcc, env=None, extra=(), flags=THREAD_FLAGS):
    """`flags` when this compiler makes programs for x86-64 Linux and takes them
    without a word (clang warns of -fgcse), else none."""
    def ask(*words):
        return subprocess.run([str(gcc), *extra, *words], env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors='replace', **QUIET)
    try:
        machine = ask('-dumpmachine').stdout.strip()
        if not re.fullmatch(r'x86_64-(?!.*(android|x32)).*linux.*', machine) or ask('-Werror', *flags, '-S', '-x', 'c', '-o', os.devnull, os.devnull).returncode:
            return []
    except OSError:
        return []           # the first compile says what is wrong with it
    return list(flags)


class Compiler:
    """How to run the compiler: the system's gcc, or the packed one. `windows`
    (default: this system): clang from llvm-mingw, whose training counts are
    one file, CLANG_COUNTS in the `profile` folder; clang takes those of any level.
    `profile`: a folder of training counts (NAME.gcda for each NAME.c), made
    with the same GCC version and generated C and -O2 or -O3 (they
    do not fit -O1); `sums`: their hashes, a file that differs is not used.
    `train`: make such counts, written there by the game."""
    def __init__(self, gcc='gcc', env=None, extra=(), windows=os.name == 'nt', profile=None, train=None, sums=None):
        self.gcc, self.env, self.extra = str(gcc), env, list(extra)
        self.profile = Path(profile).resolve() if profile else None
        self.train = Path(train).resolve() if train else None
        self.without = {name for name, value in (sums or {}).items()      # damaged counts
                        if self.profile and (self.profile / name).is_file() and digest(self.profile / name) != value}
        self.windows = windows
        self.huge = [] if windows else HUGE_FLAGS   # GCC's own names; clang does not need them
        self.flags = list(FLAGS)
        if not windows:
            self.flags += thread_flags(self.gcc, env, self.extra)
        if windows:
            self.flags = ['-target', 'x86_64-w64-mingw32', *self.flags]
            counts = self.profile / CLANG_COUNTS if self.profile else None
            if counts and counts.is_file() and CLANG_COUNTS not in self.without:
                self.flags += [f'-fprofile-use={counts}']
            elif self.train:
                self.flags += [f'-fprofile-generate={self.train}', '-fprofile-update=atomic']


def compile_command(cc, root, source, output, optimize):
    """To be run in `root`. Its files are named relative to it: the training
    counts are tied to file names, and no path of a computer gets into the code."""
    huge = source.name.startswith(f'{STEM}_full_') and source.stat().st_size > HUGE
    counts = cc.profile / f'{source.stem}.gcda' if cc.profile and f'{source.stem}.gcda' not in cc.without else None
    if cc.windows:
        counts = None        # in cc.flags
    if huge and cc.huge and (cc.profile or cc.train):
        optimize = '1'   # many minutes at -O2 or with counters: no counts for it
    command = [cc.gcc, *cc.extra, f'-O{optimize}', *cc.flags, *(f'-D{d}' for d in DEFINES), '-I', INCLUDE]
    if huge and int(optimize) < 2:
        command += cc.huge
    elif counts and counts.is_file():
        command += ['-fprofile-use', *PROFILE_FLAGS, *counts_name(cc.profile, source)]
    elif cc.train and not cc.windows:
        command += [*TRAIN_FLAGS, *counts_name(cc.train, source)]
    timing = source.name.startswith(f'{STEM}_full_')
    if timing and PGXP.search(source.read_bytes()):
        command.append('-DPSX_PGXP=1')
    return command + (['-include', TIMING] if timing else []) + ['-c', Path(source).relative_to(root).as_posix(), '-o', str(output)]


def counts_name(folder, source):
    """The counts of NAME.c are FOLDER/NAME.gcda, whatever the output is called."""
    return ['-dumpdir', f'{folder}/', '-dumpbase', source.name, '-dumpbase-ext', source.suffix]


def memory_estimate(size, optimize):
    """Bytes one compiler takes at its peak for a source file of `size` bytes
    (above every measured peak of GCC 12 on all 69 files)."""
    return int(100e6 + size * (360 if int(optimize) < 2 else 610))


def compile_all(cc, root, generated, objects, optimize, jobs=None, progress=None, canceled=None, log=None, attempt=''):
    """Compile every generated file into `objects`; a finished object is kept
    and not compiled again (a canceled or interrupted setup continues). Returns
    the objects. Jobs: up to `jobs` (default: every core), fewer while memory is
    short; the largest files first. `attempt` makes the
    names of unfinished files this run's own."""
    root, generated, objects = Path(root), Path(generated), Path(objects)
    make_folder(objects)
    sources = sorted(generated.glob(f'{STEM}_*.c'), key=lambda p: (-p.stat().st_size, p.name))
    if not sources:
        raise FileNotFoundError(f'no generated code in {generated}')
    total = sum(p.stat().st_size for p in sources)
    done, waiting, running, stats = 0, [], {}, []
    for source in sources:
        out = objects / (source.stem + '.o')
        if finished(out) and out.stat().st_mtime >= source.stat().st_mtime:
            done += source.stat().st_size
        else:
            waiting.append((source, out))
    jobs = max(1, jobs or usable_cores())
    reserve = 300e6
    retried, said, turn = set(), 0, 0       # turn: pauses since the last finished file

    def stop():
        for child, _, _, _, (errors, _) in running.values():
            Children.kill(child)
            errors.close()

    try:
        while waiting or running:
            if canceled and canceled():
                raise Canceled()
            while waiting and len(running) < jobs:
                free = available_memory()
                pending = sum(max(0, need - rss(child.pid)) for child, _, _, need, _ in running.values())
                pick = None
                for i, (source, _) in enumerate(waiting):   # the largest file that fits
                    need = memory_estimate(source.stat().st_size, optimize)
                    if not running or free is None or free - pending - reserve >= need:
                        pick = i
                        break
                if pick is None:
                    break
                source, out = waiting.pop(pick)
                part = out.with_suffix(f'{attempt}.part')
                command = compile_command(cc, root, source, part, optimize)
                errors = patient(open, out.with_suffix('.log'), 'w+b')
                try:
                    child = Children.start(command, cwd=root, env=cc.env, stdin=subprocess.DEVNULL, stdout=errors, stderr=errors)
                except BaseException:       # refused: Windows cannot delete the log while it is open here
                    errors.close()
                    raise
                running[child.pid] = (child, source, out, need, (errors, time.monotonic()))
            time.sleep(0.05)
            held, finished_one = None, False
            for pid, (child, source, out, need, (errors, began)) in list(running.items()):
                code = child.poll()
                if code is None:
                    continue
                del running[pid]
                Children.ended(child)
                errors.seek(0)
                detail = errors.read().decode('utf-8', 'replace')
                errors.close()
                if code:
                    # Out of memory: once more, alone, before giving up.
                    if source not in retried and (code == -getattr(signal, 'SIGKILL', 9) or 'Killed' in detail
                                                  or 'out of memory' in detail):
                        retried.add(source)
                        waiting.insert(0, (source, out))
                        jobs = max(1, min(jobs, len(running)))
                        continue
                    if was_held(detail, code) and Holds.told:
                        waiting.insert(0, (source, out))
                        held = CompileFailed(source.name, detail, code)
                        continue
                    # Counts the compiler cannot read: this file without them.
                    if cc.profile and not cc.windows and '-fprofile-use' in child.args:
                        cc.without.add(f'{source.stem}.gcda')
                        waiting.insert(0, (source, out))
                        if log:
                            log(f'{source.name}: again without the training counts (exit {code})\n{detail[-2000:]}')
                        continue
                    raise CompileFailed(source.name, detail, code)
                replace(out.with_suffix(f'{attempt}.part'), out)
                record(out)
                unlink(out.with_suffix('.log'))
                finished_one = True
                done += source.stat().st_size
                stats.append((source.name, source.stat().st_size, time.monotonic() - began))
                if log:
                    log(f'{source.name}: {time.monotonic() - began:.1f} s')
            if turn and finished_one:
                turn = 0
                if not held:
                    Holds.over()
            if held:        # one pause for all that met it
                if log and said < 3:
                    said += 1
                    log(f'{held.name}: again, a file could not be opened (exit {held.code})\n{held.detail[-2000:]}')
                if not Holds.wait(turn, held.name):
                    raise held
                turn += 1
            if progress:   # a running file counts by its time so far, against the pace of the finished ones
                now, spent = time.monotonic(), sum(t for _, _, t in stats)
                pace = sum(n for _, n, _ in stats) / spent if spent else 0
                part = sum(min(0.9 * source.stat().st_size, pace * (now - began))
                           for _, source, _, _, (_, began) in running.values())
                progress((done + part) / total)
    except BaseException:
        stop()
        raise
    return [objects / (p.stem + '.o') for p in sources]


def rss(pid):
    """Memory of a compiler and its children now (Linux; 0 elsewhere)."""
    total = 0
    try:
        for line in Path(f'/proc/{pid}/status').read_text().splitlines():
            if line.startswith('VmRSS:'):
                total = int(line.split()[1]) * 1024
        for child in Path(f'/proc/{pid}/task/{pid}/children').read_text().split():
            total += rss(int(child))
    except (OSError, ValueError):
        pass
    return total


def run_linker(cc, command, cwd, output, what):
    """Into place whole, or not at all."""
    part = output.with_name(output.name + '.part')
    with patient(open, output.with_name(output.name + '.log'), 'w+b') as out:
        child = Children.start([str(c) for c in command] + ['-o', str(part)], cwd=cwd, env=cc.env, stdin=subprocess.DEVNULL, stdout=out, stderr=out)
        try:
            code = child.wait()
            Children.ended(child)
        except BaseException:
            Children.kill(child)
            raise
        out.seek(0)
        text = out.read().decode('utf-8', 'replace')
    if code:
        raise CompileFailed(what, text, code)
    replace(part, output)


def combine(cc, root, objects, output, game_key, image):
    """The objects and what they say about themselves (psx_game_code.h) as one
    file: one object, or with lld, which cannot join objects, one archive."""
    output = Path(output)
    make_folder(output.parent)
    about = [*cc.flags, *(f'-D{d}' for d in DEFINES), '-I', INCLUDE,
             f'-DPSX_GAME_CODE_KEY="{game_key}"', f'-DPSX_GAME_CODE_IMAGE_SHA256="{image}"']
    if cc.windows:
        entry = output.with_name('entry.o')
        run_linker(cc, [cc.gcc, *cc.extra, '-O1', *about, '-c', ENTRY], root, entry, 'the game code')
        write_archive([*objects, entry], output)
        unlink(entry)
        return
    # The list goes through a file: a command line has a length limit.
    listed = output.with_name(output.name + '.files')
    write(listed, ''.join('"%s"\n' % str(o).replace('\\', '/').replace('"', '\\"') for o in objects))
    run_linker(cc, [cc.gcc, *cc.extra, '-O1', *about, '-r', '-nostdlib', '-Wl,-x', ENTRY, f'@{listed}'], root, output, 'the game code')
    unlink(listed)


def write_archive(files, output):
    """Objects behind each other in the ar format, whole or not at all. It has no
    table of names, so a link has to take it whole."""
    part = output.with_name(output.name + '.part')
    with patient(open, part, 'wb') as out:
        out.write(b'!<arch>\n')
        for i, name in enumerate(files):
            data = Path(name).read_bytes()
            out.write(b'%-16s%-12d%-6d%-6d%-8o%-10d`\n' % (b'%d.o/' % i, 0, 0, 0, 0o644, len(data)))
            out.write(data + b'\n' * (len(data) & 1))
    replace(part, output)


def link_program(cc, folder, game, output):
    """The game: the program's object, the game code and the few files of the C
    library a program starts with. `folder` (app/program) has all but the game
    code, and in link.json the order; the release packer writes it."""
    folder, output = Path(folder), Path(output)
    if cc.windows:
        thread_locals.check([folder / 'program.o', game])     # lld would say nothing
    names = {'GAME': str(game)}
    line = [names.get(w) or (str(folder / w) if (folder / w).is_file() else w)
            for w in json.loads((folder / 'link.json').read_text(encoding='utf-8'))]
    run_linker(cc, [cc.gcc, *cc.extra, *line], folder, output, 'the game')


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('action', choices=('key', 'build'))
    p.add_argument('--config', type=Path, default=ROOT / 'game.local.toml')
    p.add_argument('--recompiler', type=Path, default=ROOT / 'build-recompiler' / ('psxrecomp-game' + ('.exe' if os.name == 'nt' else '')))
    p.add_argument('--header', type=Path)
    p.add_argument('--generated', type=Path, default=ROOT / 'generated')
    p.add_argument('--exe', type=Path, default=ROOT / 'disc/SLUS_005.83')
    p.add_argument('--objects', type=Path)
    p.add_argument('--output', type=Path)
    p.add_argument('--optimize', default='1', choices=('1', '2', '3'))
    p.add_argument('--jobs', type=int)
    p.add_argument('--gcc', default='gcc')
    p.add_argument('--windows', action='store_true', help='--gcc is a clang that makes Windows objects')
    p.add_argument('--train', type=Path, help='code that counts, and the folder the counts go to')
    p.add_argument('--counts', type=Path, help='use the counts of that folder')
    a = p.parse_args()
    value = key(ROOT, a.config, recompiler_hash(a.recompiler))
    if a.action == 'key':
        if a.header:
            write_if_changed(a.header, f'/* Written by tools/local/game_code.py; do not edit. */\n'
                                       f'#define PSX_GAME_CODE_KEY "{value}"\n')
        else:
            print(value)
        return 0
    if not a.output:
        p.error('build needs --output')
    objects = a.objects or a.output.parent / f'game-code-O{a.optimize}{"-train" if a.train else "-counts" if a.counts else ""}-{value[:8]}'
    cc = Compiler(a.gcc, profile=a.counts, train=a.train, windows=a.windows or os.name == 'nt')
    began = time.monotonic()
    try:
        made = compile_all(cc, ROOT, a.generated, objects, a.optimize, a.jobs, log=lambda t: print(t, flush=True))
        combine(cc, ROOT, made, a.output, value, image_sha256(a.exe))
    except CompileFailed as e:
        print(f'{e}\n{e.detail}', file=sys.stderr)
        return 1
    print(f'{a.output}: {a.output.stat().st_size / 1e6:.1f} MB in {time.monotonic() - began:.0f} s')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
