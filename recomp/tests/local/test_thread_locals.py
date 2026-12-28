"""D24N: Windows objects that disagree about a thread-local variable must not be linked."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import game_code  # noqa: E402
import thread_locals  # noqa: E402

SECREL, REL32 = 0x0B, 4


def coff(defines=(), uses=(), empty=0):
    """An object that defines (name, thread-local) and uses (name, thread-local) variables."""
    body, symbols, strings = b'', b'', b''
    sections = [b'.text', *[b'.rdata'] * empty, b'.tls$', b'.data']
    names = [n for n, _ in defines] + [n for n, _ in uses]
    for name, section in [(n, empty + (2 if local else 3)) for n, local in defines] + [(n, 0) for n, _ in uses]:
        symbols += struct.pack('<IIIHHBB', 0, 4 + len(strings), 0, section, 0, 2, 0)
        strings += name.encode() + b'\0'
    for i, (_, local) in enumerate(uses):
        body += struct.pack('<IIH', 0, len(defines) + i, SECREL if local else REL32)
    start = 20 + 40 * len(sections)
    data = struct.pack('<HHIIIHH', 0x8664, len(sections), 0, start + len(body), len(names), 0, 0)
    for i, name in enumerate(sections):
        data += struct.pack('<8sIIIIIIHHI', name, 0, 0, 0, 0, start, 0, len(uses) if i == 0 else 0, 0, 0)
    return data + body + symbols + struct.pack('<I', 4 + len(strings)) + strings


class ThreadLocals(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)

    def put(self, name, **what):
        (self.dir / name).write_bytes(coff(**what))
        return self.dir / name

    def test_agreement(self):
        program = self.put('program.o', defines=[('own', True), ('shared', False)])
        game = self.put('game.o', uses=[('own', True), ('shared', False)])
        self.assertEqual(thread_locals.check([program, game]), ['own'])
        self.assertEqual(thread_locals.defined(program), {'own', 'shared'})
        self.assertEqual(thread_locals.main([str(program), str(game)]), 0)

    def test_many_sections(self):
        program = self.put('program.o', defines=[('own', True)], uses=[('mine', True)], empty=40000)
        self.assertEqual(thread_locals.check([program, self.put('game.o', uses=[('own', True)])]), ['own'])

    def test_one_side_only(self):
        program = self.put('program.o', defines=[('own', True), ('shared', False)])
        for name, local in (('own', False), ('shared', True)):
            game = self.put('game.o', uses=[(name, local)])
            with self.assertRaisesRegex(thread_locals.Mismatch, f'{name}: '):
                thread_locals.check([program, game])

    def test_in_an_archive(self):
        program = self.put('program.o', defines=[('own', True)])
        archive = self.dir / 'game-code.o'
        game_code.write_archive([self.put('good.o', uses=[('own', True)]), self.put('bad.o', uses=[('own', False)])], archive)
        with self.assertRaisesRegex(thread_locals.Mismatch, r'\(1\.o\)'):
            thread_locals.check([program, archive])

    def test_nothing_to_look_at(self):
        (self.dir / 'x.o').write_bytes(b'\x7fELF' + bytes(60))
        with self.assertRaisesRegex(thread_locals.Mismatch, 'no Windows object'):
            thread_locals.check([self.dir / 'x.o'])


if __name__ == '__main__':
    unittest.main()
