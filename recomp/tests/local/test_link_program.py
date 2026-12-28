"""D24I with D24M: the release's build stops when the program and the game code
disagree about which variables each thread has for itself."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/release'))
import link_program  # noqa: E402

KEY = '0123456789abcdef0123456789abcdef'


@unittest.skipUnless(shutil.which('gcc') and shutil.which('readelf') and sys.platform.startswith('linux'), 'the Linux build tools')
class ThreadLocalNames(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)
        self.header = self.dir / 'key.h'
        self.header.write_text(f'#define PSX_GAME_CODE_KEY "{KEY}"\n')
        self.program = self.object('program', '__thread int own; int shared; void work(void) {}')
        used = mock.patch.object(link_program, 'USED', ['own', 'shared', 'work'])
        used.start()
        self.addCleanup(used.stop)

    def object(self, name, text):
        (self.dir / f'{name}.c').write_text(text)
        subprocess.run(['gcc', '-O1', '-c', f'{name}.c', '-o', f'{name}.o'], cwd=self.dir, check=True)
        return self.dir / f'{name}.o'

    def game(self, own, shared='extern int shared;', key=KEY):
        return self.object('game', f'const char key[] = "{key}"; {own} {shared} void work(void); int f(void) {{ work(); return own + shared; }}')

    def test_agreement(self):
        with mock.patch('builtins.print') as said:
            link_program.check(self.program, self.game('extern __thread int own;'), self.header)
        self.assertIn('3 names used by the game code, 1 thread-local in both halves: own', said.call_args[0][0])

    def test_one_side_only(self):
        with self.assertRaisesRegex(SystemExit, r"one side only: \['own'\]"):
            link_program.check(self.program, self.game('extern int own;'), self.header)
        with self.assertRaisesRegex(SystemExit, r"one side only: \['shared'\]"):
            link_program.check(self.program, self.game('extern __thread int own;', 'extern __thread int shared;'), self.header)

    @unittest.skipUnless(shutil.which('objdump') and link_program.game_code.thread_flags('gcc'), 'GCC for x86-64 Linux')
    def test_segment_operands_are_counted(self):
        text = '__thread int own; extern __thread int other; int f(int i) { own += i; return other; }'
        def uses(name, *flags):
            self.object(name, text)
            subprocess.run(['gcc', '-O1', *flags, '-c', f'{name}.c', '-o', f'{name}.o'], cwd=self.dir, check=True)
            return link_program.segment_uses(self.dir / f'{name}.o')
        self.assertEqual(uses('plain', '-ftls-model=local-exec'), 2)
        self.assertGreaterEqual(uses('initial', '-fPIE', '-ftls-model=initial-exec'), 2)
        self.assertEqual(uses('flags', '-ftls-model=local-exec', '-mno-tls-direct-seg-refs'), 0)
        self.assertEqual(uses('guard', '-ftls-model=local-exec', '-mno-tls-direct-seg-refs', '-fstack-protector-all'), 0)

    def test_other_headers_and_a_missing_name(self):
        with self.assertRaisesRegex(SystemExit, 'other headers'):
            link_program.check(self.program, self.game('extern __thread int own;', key='f' * 32), self.header)
        with mock.patch.object(link_program, 'USED', ['gone']), self.assertRaisesRegex(SystemExit, r"not in the program: \['gone'\]"):
            link_program.check(self.program, self.game('extern __thread int own;'), self.header)


if __name__ == '__main__':
    unittest.main()
