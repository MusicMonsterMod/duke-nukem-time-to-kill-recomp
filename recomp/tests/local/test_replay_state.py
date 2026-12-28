"""D24M: a new writable global must be per thread or reviewed (tools/local/replay_state.py)."""
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / 'psxrecomp/runtime'
sys.path.insert(0, str(ROOT / 'tools/local'))
import replay_state  # noqa: E402


def block(text, start):
    depth, end = 1, start
    while depth and end < len(text):
        depth += {'{': 1, '}': -1}.get(text[end], 0)
        end += 1
    return text[start:end - 1]


def per_thread_names(text):
    names = set(re.findall(r'PSX_RL_COPY\((\w+)\)', text))
    for line in re.findall(r'PSX_RL(?:_OBJ)? ([^;(){]*)', text):
        names.update(re.findall(r'\b([a-zA-Z_]\w*)\s*(?=[=,\[]|$)', line))
    return {n for n in names if len(n) > 1}   # v, k and so on are locals everywhere


def written(body, names):
    return {n for n in names if n in body and re.search(
        r'(?<![\w.>*&] )(?<![\w.>])' + n + r'(?:\[[^\]]*\])*\s*(?:=(?!=)|\+\+|[+|]=)', body)}


def setter_functions(text):
    """Small functions that store into a per-thread variable, by name."""
    names, found = per_thread_names(text), {}
    for match in re.finditer(r'^(?:static |extern "C" )*void (\w+)\([^)]*\) ?\{', text, re.M):
        stores = written(block(text, match.end()), names)
        if stores:
            found[match.group(1)] = stores
    return found


def per_thread_setters(paths):
    found = {}
    for path in paths:
        found.update(setter_functions(path.read_text(errors='replace')))
    return found


def once_only_writes(text, setters=None):
    names, setters = per_thread_names(text), {**(setters or {}), **setter_functions(text)}
    found = set()
    once = [m.end() for m in re.finditer(r'static (?!PSX_RL)[^;=(){}]*=\s*\[[^\]]*\]\s*(?:\(\))?\s*(?:->\s*[\w: ]+)?\{', text)]
    once += [m.end() for m in re.finditer(r'call_once\(\w+, ?\[[^\]]*\]\s*(?:\(\))?\s*\{', text)]
    for start in once:
        body = block(text, start)
        found |= written(body, names - set(re.findall(r'(?:auto|int|double|unsigned|bool|uint\d+_t|char|float|long|const)[*&]? ?(\w+) ?[=\[;{,]', body)))
        for call in re.findall(r'(?<![.>\w])(\w+) ?\(', body):
            found |= setters.get(call, set())
    return sorted(found)


def referred(text, name, at):
    """The variables a store at `at` goes to: `name`, or when that is a reference
    parameter of the lambda around it, what each call of the lambda passes there."""
    for m in re.finditer(r'\bauto (\w+)=\[[^\]]*\]\(', text):
        parameters = arguments(text, m.end())
        end = m.end() + sum(map(len, parameters)) + len(parameters)
        body = text.find('{', end)
        index = [i for i, p in enumerate(parameters) if re.search(r'&\s*' + name + r'$', p.strip())]
        if index and body <= at < body + 1 + len(block(text, body + 1)):
            rest = text[body + 2 + len(block(text, body + 1)):]
            rest = rest[:(re.search(r'^\}', rest, re.M) or re.search(r'$', rest)).start()]      # the function that holds it
            return [arguments(rest, c.end())[index[0]].strip() for c in re.finditer(r'(?<![\w.>])' + m[1] + r'\(', rest)]
    return [name]


def arguments(text, start):
    """The comma-separated parts of a parenthesis that opened just before `start`."""
    depth, parts = 0, ['']
    for c in text[start:]:
        if c == ')' and not depth:
            return parts
        depth += (c in '([{') - (c in ')]}')
        if c == ',' and not depth:
            parts.append('')
        else:
            parts[-1] += c
    return parts


@unittest.skipUnless(shutil.which('objdump') and shutil.which('cc'), 'needs objdump and a C compiler')
class ReplayState(unittest.TestCase):
    def test_finds_shared_variables_and_uncopied_thread_ones(self):
        source = '''#include <stdint.h>
static int shared_one; static __thread int own_one, copied_one; void *psx_rl_reg_copied_one(void) {return &copied_one;} static const int fixed_one[2]={1,2};
int f(void) {static int inside; return ++shared_one + ++own_one + fixed_one[own_one&1] + ++inside;}'''
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'a.c').write_text(source)
            subprocess.run(['cc', '-c', 'a.c', '-o', 'a.o'], cwd=d, check=True)
            self.assertEqual(replay_state.shared(Path(d) / 'a.o'), {'shared_one', 'inside', 'own_one' + replay_state.NOT_COPIED})

    def test_build_has_no_unreviewed_shared_variable(self):
        found = replay_state.scan(ROOT / 'build-local')
        if not found:
            self.skipTest('no local build')
        self.assertEqual(replay_state.new(found, replay_state.load()), [])

    def test_no_shared_pointer_to_the_machine_memory(self):
        """A static pointer filled from the RAM, scratchpad or VRAM address is right for the
        thread that filled it only: a redraw thread interpreted the live RAM that way."""
        found = []
        for f in sorted((RUNTIME / 'src').glob('*.c*')) + sorted((ROOT / 'src/ttk').glob('*.*')):
            text = f.read_text(encoding='utf-8', errors='replace')
            for m in re.finditer(r'\bstatic\b(?![^;=(]*(?:PSX_RL|\())[^;=(]*\*\s*(\w+)\s*(?:=[^;]*)?;', text):
                if re.search(r'\b%s\s*=\s*(?:\([^)]*\)\s*)?(?:memory_get_\w+_ptr\s*\(|g_psx_ram\b)' % m[1], text[m.start():m.start() + 600]):
                    found.append(f'{f.name}: {m[1]}')
        self.assertEqual(found, [])

    def test_no_once_only_code_fills_a_per_thread_variable(self):
        """Code that runs once in the program fills one thread's copy: every other thread keeps zeros."""
        self.assertEqual(once_only_writes('PSX_RL int table[4];\nint f() {static const bool ready=[]{\n table[1]=2;return true;}();return table[0];}'), ['table'])
        self.assertEqual(once_only_writes('PSX_RL int mode;\nvoid set(int v) {mode=v;}\nint f() {static const bool on=[]{bool q=true;set(q);return q;}();return on;}'), ['mode'])
        self.assertEqual(once_only_writes('int table[4];\nint f() {static const bool ready=[]{\n table[1]=2;return true;}();return table[0];}'), [])
        found = []
        runtime = ROOT / 'psxrecomp/runtime/src'
        setters = per_thread_setters([*runtime.glob('*.c'), *runtime.glob('*.cpp')])
        for path in sorted([*(ROOT / 'src/ttk').glob('*.cpp'), *(ROOT / 'src/ttk').glob('*.inc'), *runtime.glob('*.c'), *runtime.glob('*.cpp')]):
            found += [f'{path.name}: {name}' for name in once_only_writes(path.read_text(errors='replace'), setters)]
        self.assertEqual(found, [])

    def test_what_a_fork_child_resets_is_not_copied(self):
        """A redraw thread never runs pthread_atfork handlers: what one resets has to start clear in a thread too."""
        found = []
        for path in [*(ROOT / 'src/ttk').glob('*.cpp'), *(RUNTIME / 'src').glob('*.c'), *(RUNTIME / 'src').glob('*.cpp')]:
            text = path.read_text(errors='replace')
            for m in re.finditer(r'pthread_atfork\([^,]*,[^,]*,\s*(\w+)\)', text):
                body = block(text, text.index('void ' + m[1]))
                for name in re.findall(r'(\w+)(?:\[[^\]]*\])?\s*=[^=]', body):
                    if re.search(r'PSX_RL_COPY\(%s\)' % name, text) or not re.search(r'PSX_RL [^;]*\b%s\b' % name, text):
                        found.append(f'{path.name}: {name}')
        self.assertEqual(found, [])

    # A block's address in a variable all threads share: only where no redraw can reach the writer (D24M, TH08).
    SHARED_BLOCKS = {
        'costume_copy': 'the challenge costume, made by the live game (tests for a replay)',
        'pole_array': 'look_update, the level update; hidden_look_after_load, a savestate load of the live game',
        'wheel_list': 'the same two',
        'quake_scratch': 'the shake call, game logic; the composition does not reach it',
        'pin_base': 'start-up', 'horde_base': 'start-up', 'cast_base': 'start-up', 'arena': 'start-up', 'sound_slider': 'start-up',
        'doom_sight_block': 'start-up', 'reach_far_point': 'enemy logic', 'vista_center_point': 'enemy logic',
        'sleep_pool': 'enemy logic', 'base': 'a local variable; the owner tests for a replay or runs at start-up',
        'feed_block': 'security_monitor.cpp, tests for a replay', 'mem': 'a local variable, job memory',
    }

    def test_a_memory_block_is_kept_per_thread(self):
        files = {p: p.read_text(errors='replace') for p in sorted((ROOT / 'src/ttk').glob('*')) if p.suffix in ('.cpp', '.inc', '.h')}
        everything = '\n'.join(files.values())
        found = 0
        for path, text in files.items():
            for m in re.finditer(r'([\w.:\[\]]+)\s*=\s*psx_mod_alloc_(\w+)\(', text):
                found += 1
                names = referred(text, re.sub(r'\[.*|\..*', '', m[1]).split('::')[-1], m.start())
                self.assertTrue(names, f'{path.name}: {m[1]} is a reference to nothing')
                for name in names:
                    own = re.search(r'PSX_RL(?:_OBJ)?\s[^;\n]*\b' + name + r'\b', everything) or f'PSX_RL_COPY({name})' in everything
                    self.assertTrue(own or name in self.SHARED_BLOCKS, f'{path.name}: {name} keeps a block for all threads')
        self.assertGreater(found, 60)

    def test_a_reference_is_followed_to_the_variables(self):
        text = 'void f() {auto move=[&](int n,int& ours,bool (*ok)(int,int)) {if(!ours) ours=psx_mod_alloc_guest_memory(n,16);};move(g(1,2),first,nullptr);move(3,second,ok);}\nvoid h() {ours=psx_mod_alloc_guest_memory(1,1);}'
        self.assertEqual(referred(text, 'ours', text.index('ours=psx')), ['first', 'second'])
        self.assertEqual(referred(text, 'ours', text.rindex('ours=psx')), ['ours'])
        look = (ROOT / 'src/ttk/hidden_level_look.cpp').read_text(encoding='utf-8')
        self.assertEqual(referred(look, 'ours', look.index('ours=psx_mod_alloc')), ['pole_array', 'wheel_list', 'lamp_list'])

    def test_only_the_redraw_code_takes_job_memory(self):
        users = [p.name for p in sorted((ROOT / 'src/ttk').glob('*')) if p.suffix in ('.cpp', '.inc') and 'psx_mod_alloc_job_memory(' in p.read_text(errors='replace')]
        self.assertEqual(users, ['frame_replay.cpp', 'redraw_n2.inc'])

    def test_live_machine_functions_refuse_a_redraw_thread(self):
        for name, function in (('psx_cycles.c', 'void psx_devices_service_to_now(void) {'),
                               ('psx_cycles.c', 'void psx_advance_cycles_slow(uint32_t cycles) {'),
                               ('interrupts.c', 'void psx_restore_state_escape(void) {'),
                               ('traps.c', 'int psx_syscall(CPUState* cpu, uint32_t code) {'),
                               ('dirty_ram_interp.c', 'int psx_slice_block_impl(CPUState *cpu, uint32_t block_addr, uint32_t bcyc, int side_effects) {')):
            text = (RUNTIME / 'src' / name).read_text(encoding='utf-8')
            start = text.index(function)
            self.assertRegex(text[start:start + 900], r'psx_rl_worker == PSX_RL_THREAD|psx_rl_stop_job\(', name + ' ' + function)

    def test_a_redraw_does_not_read_live_machine_flags(self):
        interrupts = (RUNTIME / 'src/interrupts.c').read_text(encoding='utf-8')
        self.assertIn('int psx_get_in_exception(void) { return psx_rl_worker ? 0 : in_exception; }', interrupts)
        dma = (RUNTIME / 'src/dma.c').read_text(encoding='utf-8')
        for name in ('channels', 'dpcr', 'dicr'):
            self.assertIn('PSX_RL_COPY(%s)' % name, dma)


if __name__ == '__main__':
    unittest.main()
