#!/usr/bin/env python3
"""D24M: memory a redraw worker thread allocates for itself goes with it.

A worker ends and is replaced in play (a stopped job). A PSX_RL pointer to
heap memory is that thread's own, so nothing but the module's worker_exit
(psx_replay_local.h) can free it.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FILES = [*(ROOT / 'psxrecomp/runtime/src').glob('*.c'), *(ROOT / 'psxrecomp/runtime/src').glob('*.cpp'),
         *(ROOT / 'src').rglob('*.c'), *(ROOT / 'src').rglob('*.cpp'), *(ROOT / 'src').rglob('*.inc')]
POINTER = re.compile(r'^\s*(?:static\s+)?PSX_RL\s+(?:const\s+)?\w+(?:::\w+)*\s*\*\s*(\w+)', re.M)
ALLOCATES = r'\b{0}\s*=\s*(?:\([^()]*\)\s*)?(?:std::)?(?:malloc|calloc|realloc|new)\b'


def unfreed(text):
    """The per-thread pointers that get heap memory and that no worker_exit frees."""
    exits = ''
    for m in re.finditer(r'\.worker_exit\s*=\s*(\w+)', text):
        body = re.search(r'\bvoid ' + m[1] + r'\(void\)\s*\{(.*?)(?:^\}|\}\n)', text, re.S | re.M)
        exits += body[1] if body else ''
    for m in re.finditer(r'static PsxRlModule \w+ = \{(.*?)\};\n', text, re.S):   # C++: in place
        exits += m[1]
    found = []
    for name in dict.fromkeys(POINTER.findall(text)):
        if re.search(ALLOCATES.format(name), text) and not re.search(r'free\(' + name + r'\)', exits):
            found.append(name)
    return found


class WorkerMemory(unittest.TestCase):
    def test_every_thread_owned_block_is_freed_at_the_end_of_the_thread(self):
        self.assertGreater(len(FILES), 50)
        self.assertEqual({p.name: n for p in FILES if (n := unfreed(p.read_text(errors='replace')))}, {})

    def test_the_check_sees_a_missing_free(self):
        leak = 'static PSX_RL Table *s_table = NULL;\nvoid f(void) { s_table = (Table *)calloc(1, 4); }\n'
        self.assertEqual(unfreed(leak), ['s_table'])
        freed = leak + 'static void done(void) { free(s_table); }\nstatic PsxRlModule m = { .worker_exit = done };\n'
        self.assertEqual(unfreed(freed), [])


if __name__ == '__main__':
    unittest.main()
