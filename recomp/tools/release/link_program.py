#!/usr/bin/env python3
"""D24I: the link of the release program. CMake calls it in place of the linker
(TTK_SPLIT_GAME_CODE), with the command line it would have used.

  1. The normal link of a whole program, with psx_game_code_none.c where the
     game code belongs. Link-time optimization sees that nothing but the names
     in USED is used from outside, and treats the rest as it does in the
     monolithic build.
  2. The machine code of that link, with our static libraries and the C++
     library, as one relocatable object: program.o. The player's computer links
     it with the game code made there. The folder player-link beside the program
     gets it, with the C library's few files a link needs and their order
     (link.json, game_code.link_program).
  3. The program as it is shipped: program.o with psx_game_code_none.c.

Windows (D24N): clang and lld. lld cannot join objects (-r), and does not need to:
whole-program optimization ends in one object there, which it can leave behind.
Our static libraries are optimized with the rest and are in it. The C and
C++ libraries go beside it as they are.
"""
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'local'))
import game_code  # noqa: E402
import thread_locals  # noqa: E402

NONE = 'psx_game_code_none.c'
OBJECT = 'program.o'
# What the generated code uses of the program. The optimizer removes or renames
# what nobody uses, so these are named to it. A name that is missing here fails
# the link with the game code, which every training build does (build_program.sh).
USED = """
    debug_server_cyc_observe debug_server_log_call_entry dirty_ram_text_native_ok_ranges
    dirty_ram_text_native_ok_ranges_from g_debug_last_store_pc g_ds_recording g_event_step_conservative
    g_ls_mode g_ls_replay_active g_psx_cps_mode g_psx_cyc_batch g_psx_cyc_batch_limit g_psx_cyc_bb_defer
    g_psx_cyc_local_acc g_psx_last_fn_entry g_psx_load_delay g_psx_precise_slice g_psx_ram
    g_psx_render_untimed gte_execute gte_precision_store_word gte_read_ctrl gte_read_data gte_write_ctrl
    gte_write_data g_ttk_ft_budget g_ttk_ft_frac g_ttk_ft_instr_q8 g_ttk_ft_load_cycles g_ttk_ft_quiet i_mask
    i_stat psx_advance_cycles_slow psx_check_interrupts_at psx_check_interrupts_dispatch_entry psx_cycle_count
    psx_cyc_load_byte psx_cyc_load_half_slow psx_cyc_load_word_slow psx_cyc_lwc2_read
    psx_devices_service_to_now psx_gte_read psx_gte_stall psx_icache_fetch psx_in_device_service
    psx_load_delay_enabled psx_mod_function_entry psx_muldiv_set psx_muldiv_stall psx_mult_latency_s
    psx_mult_latency_u psx_next_service_cycle psx_pgxp_alu psx_pgxp_cop2 psx_pgxp_load psx_pgxp_muldiv
    psx_pgxp_store psx_restore_state_escape psx_slice_block_impl psx_syscall psx_vsync_query_hle_try
    ttk_ft_edge_slow ttk_ft_on
""".split()
START, END = ('Scrt1.o', 'crti.o', 'crtbeginS.o'), ('crtendS.o', 'crtn.o')


def ask(compiler, name):
    return subprocess.run([compiler, f'-print-file-name={name}'], capture_output=True, text=True, check=True).stdout.strip()


def split(command):
    """(flags, objects, the empty dispatcher, static libraries, shared libraries, output) of a link command."""
    flags, objects, none, static, shared, output = [], [], None, [], [], None
    words = iter(command)
    for word in words:
        if word == '-o':
            output = Path(next(words))
        elif word.endswith(('.o', '.obj', '.res')) and not word.startswith('-'):
            if Path(word).name.startswith(NONE):
                none = word
            else:
                objects.append(word)
        elif word.endswith('.a') and not word.startswith('-'):
            static.append(word)
        elif word.startswith('-l') or re.search(r'\.so(\.\d+)*$', word):
            shared.append(word)
        else:
            flags.append(word)
    return flags, objects, none, static, shared, output


def main(argv):
    compiler, *rest = argv
    flags, objects, none, static, shared, output = split(rest)
    if none is None or output is None:
        raise SystemExit('link_program.py: not the link of a release program')
    folder = output.with_name('player-link')
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir()
    program = folder / OBJECT
    if 'windows' in ask_machine(compiler):
        return windows(compiler, folder.resolve(), program.resolve(), flags, objects, none, static, shared, output.resolve())
    cxx = [ask(compiler, name) for name in ('libstdc++.a', 'libgcc.a', 'libgcc_eh.a')]
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        code = [*objects, *static]
        if '-flto' in flags:
            # No debug information: nobody can use it here. -save-temps keeps what the optimizer made.
            jobs = str(len(os.sched_getaffinity(0)) if hasattr(os, 'sched_getaffinity') else os.cpu_count())
            jobs = os.environ.get('CMAKE_BUILD_PARALLEL_LEVEL') or jobs
            # The optimizer writes the machine code here: the option of the compile lines (game_code.THREAD_FLAGS) again.
            segment = game_code.thread_flags(compiler, flags=(game_code.SEGMENT_FLAG,))
            subprocess.run([compiler, *(f for f in flags if f != '-flto'), *segment, f'-flto={jobs}', '-g0', '-save-temps', '-o', f'{tmp}/whole',
                            *(f'-Wl,-u,{name}' for name in USED),
                            *objects, none, *static, *shared], check=True)
            code = sorted(map(str, Path(tmp).glob('*.ltrans.o')))
            if not code:
                raise SystemExit('link_program.py: the compiler left no optimized objects')
            code += static      # a library of plain machine code (zlib) is not in them
        # muldefs: the optimizer has its own copies of a few templates of the C++ library; the first is taken.
        subprocess.run([compiler, '-r', '-nostdlib', '-fno-lto', '-Wl,-z,muldefs', '-Wl,--strip-debug', '-o', str(program), *code, *cxx], check=True)
    subprocess.run([compiler, *(f for f in flags if not f.startswith('-flto')), '-static-libgcc', '-Wl,--strip-debug', '-o', str(output),
                    str(program), none, *shared], check=True)
    player_link(compiler, folder, shared)


def ask_machine(compiler):
    return subprocess.run([compiler, '-dumpmachine'], capture_output=True, text=True, check=True).stdout.strip()


def windows(compiler, folder, program, flags, objects, none, static, shared, output):
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        resources = [o for o in objects if o.endswith('.res')]
        # lld takes -u for a wish and lets the optimizer drop the name.
        command = [compiler, *flags, *(f'-Wl,-Xlink=-include:{name}' for name in USED), *(o for o in objects if o not in resources), *resources, none, *static, *shared]
        subprocess.run([*command, '-Wl,-Xlink=-lldsavetemps', '-o', f'{tmp}/whole.exe'], cwd=output.parent, check=True)
        made = Path(tmp) / 'whole.exe.lto.obj'
        if not made.is_file() or list(Path(tmp).glob('*.lto.*.obj')):
            raise SystemExit('link_program.py: the linker did not leave one optimized object (build with -flto, not -flto=thin)')
        # Built without debug information. (llvm-objcopy --strip-debug writes the empty memory out: 1.5 GB.)
        shutil.copyfile(made, program)
        # The linker's own command line: the C library's files and their order.
        said = subprocess.run([*command, '-###', '-o', f'{tmp}/whole.exe'], cwd=output.parent, capture_output=True, text=True, check=True).stderr
        line = shlex.split(said.strip().splitlines()[-1])[1:]
    ours, folders, link = {*objects, none, *static}, [w[2:] for w in line if w.startswith('-L')], []
    plain = [o for o in [*objects, *static] if not optimized(o)]      # machine code from the start: resources, assembly
    names = {}

    def ship(path):
        path = Path(path)
        name = names.setdefault(str(path.resolve()), path.name if path.name not in names.values() else f'{len(names)}-{path.name}')
        shutil.copyfile(path, folder / name)
        if name not in link:
            link.append(name)

    words = iter(line)
    for word in words:
        if word in ('-o', '-m'):
            next(words)
        elif word in ours:
            if 'GAME' not in link:
                link += [OBJECT, '-Wl,--whole-archive', 'GAME', '-Wl,--no-whole-archive']
                for o in plain:
                    ship(output.parent / o)
        elif word.startswith('-l'):
            wanted = [word[3:]] if word.startswith('-l:') else [f'lib{word[2:]}.a', f'lib{word[2:]}.dll.a']
            ship(next(Path(d) / n for n in wanted for d in folders if (Path(d) / n).is_file()))
        elif word.startswith(('-L', '--start-group', '--end-group', '-u', '-Xlink=-include:', '-plugin-opt', '-Xlink=-lto', '-Xlink=-lldsavetemps')) or word in USED:
            pass
        elif Path(word).is_file():
            ship(word)
        elif word == '--subsystem':
            link.append(f'-Wl,--subsystem,{next(words)}')
        elif word == '--stack':
            link.append(f'-Wl,--stack,{next(words)}')
        elif word.startswith('-'):
            link.append(f'-Wl,{word}')
        else:
            raise SystemExit(f'link_program.py: what is {word} in the link of Windows?')
    if '-fprofile-generate' in flags:       # the counters name functions the optimizer dropped
        link.append('-Wl,-Xlink=-force:unresolved')
    (folder / 'link.json').write_text(json.dumps(['-target', 'x86_64-w64-mingw32', '-nostdlib', '-fuse-ld=lld', '-s', *link]) + '\n')
    # The probe uses every name the game code does: one that is gone fails this link.
    probe, empty = agree(compiler, folder, output.parent), output.parent / 'no-game-code.a'
    game_code.write_archive([output.parent / none, probe], empty)
    try:
        game_code.link_program(game_code.Compiler(compiler, windows=True), folder, empty, output)
    except game_code.CompileFailed as e:
        raise SystemExit(f'link_program.py: {e.detail}')
    empty.unlink()
    shutil.rmtree(probe.parent)


def optimized(path):
    """Whether an object or library waits for the whole-program optimization (LLVM bitcode)."""
    data = Path(path).read_bytes()
    if data[:8] == b'!<arch>\n':
        return any(data[at:at + 4] == b'BC\xc0\xde' for _, at, _ in thread_locals.members(data, ''))
    return data[:4] == b'BC\xc0\xde'


def agree(compiler, folder, tmp):
    """The player's computer compiles against our headers: every name of the program
    that generated code uses, taken from those headers with the player's flags,
    must be thread-local there exactly when it is in the program."""
    root, timing = game_code.ROOT, tmp / 'probe' / game_code.TIMING
    timing.parent.mkdir(parents=True, exist_ok=True)
    (tmp / 'probe/generated').mkdir(exist_ok=True)
    shutil.copyfile(root / game_code.TIMING, timing)       # it includes the generated declarations: none here
    (tmp / f'probe/generated/{game_code.STEM}_decls.h').write_text('')
    probe, names, bare = tmp / 'probe/probe.c', list(USED), set()
    cc = game_code.Compiler(compiler, windows=True)
    for attempt in range(2):
        probe.write_text(''.join(f'#include "{h}"\n' for h in game_code.HEADERS) + f'#include "{game_code.TIMING}"\n'
                         'const void *ttk_probe(int i) {\n    switch (i) {\n'
                         + ''.join(f'    case {i}: return (const void *)&{name};\n' for i, name in enumerate(names)) + '    }\n    return 0;\n}\n')
        done = subprocess.run([compiler, '-x', 'c', '-O1', *cc.flags, *(f'-D{d}' for d in game_code.DEFINES), '-I', root / game_code.INCLUDE,
                               '-ferror-limit=0', '-Wno-implicit-function-declaration', '-c', probe, '-o', probe.with_suffix('.o')], capture_output=True, text=True)
        if not done.returncode:
            break
        # The generated code declares a few itself, always as plain.
        bare = set(re.findall(r"undeclared identifier '(\w+)'", done.stderr))
        names = [n for n in names if n not in bare]
    else:
        raise SystemExit(f'link_program.py: the headers do not compile\n{done.stderr[-3000:]}')
    try:
        found = thread_locals.check([folder / OBJECT, probe.with_suffix('.o')])
    except thread_locals.Mismatch as e:
        raise SystemExit(f'link_program.py: {e}')
    gone = set(USED) - thread_locals.defined(folder / OBJECT)
    if gone:
        raise SystemExit(f'link_program.py: the optimizer dropped names the game code uses: {sorted(gone)}')
    if bare & set(found):
        raise SystemExit(f'link_program.py: thread-local, but declared in no header the game code includes: {sorted(bare & set(found))}')
    print(f'thread-local variables agree: {sorted(set(found) & set(USED)) or "none of them is used by the game code"}')
    return probe.with_suffix('.o')


def player_link(compiler, folder, shared):
    """What step 2 took from this system, for the same step on the player's: the
    start files and the shared libraries. The game runs with the player's own."""
    needed = []
    for word in dict.fromkeys([*shared, '-lm', '-lc']):
        if word in ('-ldl', '-lpthread', '-lrt'):       # part of the C library since glibc 2.34
            continue
        path = Path(os.path.realpath(ask(compiler, f'lib{word[2:]}.so') if word.startswith('-l') else word))
        if path.suffix == '.so' and path.read_bytes()[:4] != b'\x7fELF':      # a linker script: libc.so, libm.so
            path = Path(os.path.realpath(re.search(r'(/\S+\.so\S*)', path.read_text())[1]))
        name = re.search(r'SONAME.*\[(.+)\]', subprocess.run(['readelf', '-d', str(path)], capture_output=True, text=True, check=True).stdout)[1]
        shutil.copyfile(path, folder / name)
        needed.append(name)
    for name in (*START, *END, 'libc_nonshared.a'):
        shutil.copyfile(ask(compiler, name), folder / name)
    (folder / 'link.json').write_text(json.dumps(
        ['-pie', '-nostdlib', '-s', '-Wl,-O1', '-Wl,--eh-frame-hdr', '-Wl,--as-needed', '-Wl,--allow-shlib-undefined', *START, OBJECT, 'GAME',
         *needed, 'libc_nonshared.a', *END]) + '\n')


def symbols(path):
    """{name: (thread-local, defined here)} of an object's global names."""
    out = {}
    text = subprocess.run(['readelf', '-sW', str(path)], capture_output=True, text=True, check=True).stdout
    for line in text.splitlines():
        f = line.split()
        if len(f) >= 8 and f[0].rstrip(':').isdigit() and f[4] in ('GLOBAL', 'WEAK'):
            out[f[7]] = f[3] == 'TLS', f[6] != 'UND'
    return out


def segment_uses(path):
    """Instructions of an object that reach a thread-local variable by an %fs: operand:
    all but the fetch of the thread's address (%fs:0x0 without a relocation, which would
    name a variable) and the stack guard (%fs:0x28)."""
    lines = subprocess.Popen(['objdump', '-dr', '--no-show-raw-insn', str(path)], stdout=subprocess.PIPE, text=True)
    count, bare = 0, False
    for line in lines.stdout:
        if '%fs:' in line:
            bare = re.search(r'%fs:(0x0|0x28)(,|$)', line) is not None
            count += not bare
        elif bare and 'TPOFF' in line and 'R_X86_64_' in line:
            count += 1
            bare = False
        elif 'R_X86_64_' not in line:
            bare = False
    lines.stdout.close()
    if lines.wait():
        raise SystemExit(f'link_program.py: objdump cannot read {path}')
    return count


def check(program, game, header):
    """Do both halves agree which variables each thread has for itself? `game` is
    the game code of the training build, made with the headers the player gets."""
    key = re.search(r'KEY "(\w+)"', Path(header).read_text())[1]
    if key.encode() not in Path(game).read_bytes():
        raise SystemExit(f'link_program.py: {game} was made with other headers; build `train` again')
    ours, theirs = symbols(program), symbols(game)
    used = {n: local for n, (local, here) in theirs.items() if not here and n in ours}
    missing = sorted(set(USED) - set(ours))
    wrong = sorted(n for n, local in used.items() if ours[n][0] != local)
    if missing or wrong:
        raise SystemExit(f'link_program.py: not in the program: {missing}; thread-local on one side only: {wrong}')
    local = sorted(n for n, is_local in used.items() if is_local)
    if game_code.thread_flags('cc', flags=(game_code.SEGMENT_FLAG,)):      # slow on Intel's performance cores (game_code.THREAD_FLAGS)
        print(f'thread-local variables named with an %fs: operand: {segment_uses(program)} in the program, {segment_uses(game)} in the game code (0 expected)')
    print(f'{len(used)} names used by the game code, {len(local)} thread-local in both halves: {" ".join(local)}')


if __name__ == '__main__':
    if sys.argv[1] == '--check':
        check(*sys.argv[2:])
    else:
        main(sys.argv[1:])
