"""D24L: the check of the Linux downloads, on made-up packages. Each thing that
must not ship is planted once and must be found; the clean package must pass."""
import contextlib
import gzip
import io
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'packaging/linux'), str(ROOT / 'tools/local')]
import scan_package as sp  # noqa: E402
import scan_release as sr  # noqa: E402

HOME = b'/ho' + b'me/'          # not a literal home path, for check_repo.py
FOLDER = 'duke-ttk-recomp'


def elf(sections=(), needed=(), glibc='2.35', body=b''):
    """A 64-bit ELF with these section names, libraries and glibc version."""
    strings = b'\0' + b''.join(n.encode() + b'\0' for n in needed) + b'GLIBC_' + glibc.encode() + b'\0'
    dynamic, at = b'', 1
    for n in needed:
        dynamic += struct.pack('<qQ', 1, at)
        at += len(n) + 1
    dynamic += struct.pack('<qQ', 0, 0)
    names, table = ['', '.dynstr', '.dynamic', *sections, '.shstrtab'], b''
    offsets = []
    for n in names:
        offsets.append(len(table))
        table += n.encode() + b'\0'
    data = bytearray(64) + body
    parts = []
    for content in (b'', strings, dynamic, *(b'x' * 8 for _ in sections), table):
        parts.append((len(data), len(content)))
        data += content
    start = len(data)
    for i, (o, n) in enumerate(parts):
        data += struct.pack('<IIQQQQIIQQ', offsets[i], {1: 3, 2: 6}.get(i, 1), 0, 0, o, n, 1 if i == 2 else 0, 0, 1, 0)
    data[:16] = b'\x7fELF\2\1\1' + bytes(9)
    struct.pack_into('<Q', data, 40, start)
    struct.pack_into('<HHH', data, 58, 64, len(parts), len(parts) - 1)
    return bytes(data)


class ScanPackage(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix='test-scan-package-'))
        self.addCleanup(shutil.rmtree, self.tmp)
        self.top = self.tmp / 'x'
        text = 'License text. ' * 40
        files = {'duke-ttk': elf(needed=['libc.so.6']), 'app/VERSION': b'1.0\n', 'app/BUILD': b'0123\n', 'README.txt': b'Read me.\n',
                 'app/Duke_Nukem__Time_to_Kill_Recompiled': elf(needed=['libm.so.6']), 'app/python/bin/python3': elf(['.symtab'], glibc='2.17'),
                 'app/toolchain/bin/gcc': elf(needed=['libisl.so.23'], body=b'\0/build/gcc-12-ALHxjy/gcc-12-12.3.0/x.c\0'),
                 'app/toolchain/lib/libisl.so.23': elf()}
        used = [c for c in sp.components() if c['where'] == 'release']
        for c in used:
            files |= {str(Path('licenses') / t): text.encode() for t in c['texts'] if not t.startswith('..')}
            files |= {t[3:]: text.encode() for t in c['texts'] if t.startswith('..')}
        files['THIRD-PARTY.txt'] = '\n'.join(c['name'] for c in used).encode()
        files['CREDITS.txt'] = sp.credits_text().encode()
        for name, data in files.items():
            self.put(name, data)

    def put(self, name, data):
        path = self.top / FOLDER / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    def rules(self, path=None, windows=None, names=()):
        lines = []
        scan = sp.check(path or self.top, windows, list(names), lines.append)
        return {r for r, _, _ in scan.findings}, lines

    def test_clean(self):
        found, lines = self.rules()
        self.assertEqual(found, set(), lines)

    def test_each_planted_thing_is_found(self):
        disc = bytes(range(7, 250)) * 3 + b'\x03some words of the disc that nobody else has: 0123456789 QWERTYUIOP zxcvbnm' * 2
        windows = sr.content_index.ContentIndex()
        windows.add(disc)
        windows.finish()
        program = 'app/Duke_Nukem__Time_to_Kill_Recompiled'
        planted = {
            'disc image': ('disc', 'app/resources/lights/x.dat', bytes(16 * 2048) + b'\x01CD001\x01\0PLAYSTATION' + bytes(99)),
            'disc contents': ('disc', 'app/resources/lights/x.dat', b'abc' + disc + b'xyz'),
            'disc pack': ('pack', 'app/resources/ttk-sky.pack', b'TTKSKY1\0' + bytes(99)),
            'generated C': ('game-code', 'app/src/code.c', b'void func_' + b'8001205C(CPUState* cpu) {}\n'),
            'memory card': ('save', 'app/resources/card1.mcd', b'x'),
            'player settings': ('save', 'app/resources/settings.toml', b'x'),
            'home directory': ('private', 'app/tools/local/x.py', b'# ' + HOME + b'somebody/game\n'),
            'account name': ('private', 'app/tools/local/x.py', b'# made by quuxly\n'),
            'build path': ('build-path', program, elf(body=b'\0/src/recomp/src/ttk/x.cpp\0')),
            'debug sections': ('debug', program, elf(['.debug_info'])),
            'symbol table': ('debug', program, elf(['.symtab'])),
            'debug file': ('debug', 'app/tools/game.debug', b'x'),
            'window title': ('developer', program, elf(body=b'\0Time to Kill - Local ' + b'Development\0')),
            'new glibc': ('system', program, elf(glibc='2.38')),
            'optimizer code': ('debug', program, elf(['.gnu.lto_main.1'])),
            'unpacked library': ('system', program, elf(needed=['libfoo.so.3'])),
            'unknown program': ('license', 'app/extra/helper', elf()),
        }
        for what, (rule, name, data) in planted.items():
            with self.subTest(what):
                path = self.top / FOLDER / name
                before = path.read_bytes() if path.exists() else None
                self.put(name, data)
                found, lines = self.rules(windows=windows, names=['quuxly'])
                self.assertIn(rule, found, lines)
                self.assertEqual(found - {rule, 'license'}, set(), lines)
                path.unlink()
                if before is not None:
                    path.write_bytes(before)
        self.assertEqual(self.rules(windows=windows, names=['quuxly'])[0], set())

    def test_every_license_text_is_required(self):
        for text in ['licenses/SDL3.txt', 'licenses/common/GPL-3', 'app/toolchain/licenses/SOURCES.txt', 'THIRD-PARTY.txt']:
            with self.subTest(text):
                path = self.top / FOLDER / text
                data = path.read_bytes()
                path.unlink()
                self.assertEqual(self.rules()[0], {'license'})
                path.write_bytes(b'short')
                self.assertEqual(self.rules()[0], {'license'})
                path.write_bytes(data)

    def test_credits_are_required(self):
        path = self.top / FOLDER / 'CREDITS.txt'
        text = path.read_text(encoding='utf-8')
        self.assertEqual(self.rules()[0], set())
        for name in sp.table()['credits']:
            self.assertIn(name, ' '.join(text.split()))
        for changed in (None, '', text.replace('IdoBerg', 'someone'), text.replace('Lee Jackson', ''), text[:len(text) // 2], text + 'x'):
            path.unlink(missing_ok=True)
            if changed is not None:
                path.write_text(changed, encoding='utf-8')
            self.assertEqual(self.rules()[0], {'credits'})

    @unittest.skipUnless(shutil.which('gcc'), 'needs gcc')
    def test_the_object_of_the_program(self):
        source = self.tmp / 'part.c'
        place = self.top / FOLDER / 'app/program/program.o'
        place.parent.mkdir()
        for code, options, rule in (('int f(void) { return 1; }', [], None), ('int f(void) { return 1; }', ['-g'], 'debug'),
                                    ('int f(void) { return 1; }', ['-flto'], 'debug'), ('__asm__(".file \\"src/secret/part.c\\"");', [], 'debug'),
                                    ('int func_' + '8001205C(void) { return 1; }', [], 'game-code')):
            with self.subTest(code=code, options=options):
                source.write_text(code + '\n')
                subprocess.run(['gcc', '-c', *options, 'part.c', '-o', place], cwd=self.tmp, check=True)
                found = self.rules()[0]          # -g also writes the build folder's path
                self.assertEqual(found - ({'build-path', 'private'} if '-g' in options else set()), {rule} - {None})

    def test_inside_an_archive(self):
        def pack(name, uid=0):
            out = self.tmp / name
            with tarfile.open(out, 'w:gz') as t:
                def entry(info):
                    info.uid = info.gid = uid
                    info.uname = info.gname = 'root'
                    return info
                t.add(self.top / FOLDER, FOLDER, filter=entry)
            return out
        self.assertEqual(self.rules(pack('a.tar.gz'))[0], set())
        self.assertEqual(self.rules(pack('b.tar.gz', 1000))[0], {'owner'})
        self.put('app/resources/list.xml.gz', gzip.compress(b'<x>' + HOME + b'somebody/x</x>'))
        self.assertEqual(self.rules(pack('c.tar.gz'))[0], {'private'})

    @unittest.skipUnless(shutil.which('mksquashfs') and shutil.which('unsquashfs'), 'needs squashfs-tools')
    def test_inside_an_appimage(self):
        self.put('app/src/code.c', b'void func_' + b'8001205C(CPUState* cpu) {}\n')
        image = self.tmp / 'i'
        subprocess.run(['mksquashfs', self.top, image, '-quiet', '-no-progress', '-all-root'], check=True, stdout=subprocess.DEVNULL)
        runtime = bytearray(elf())
        runtime[8:11] = b'AI\x02'
        out = self.tmp / 'x.AppImage'
        out.write_bytes(bytes(runtime) + image.read_bytes())
        self.assertEqual(self.rules(out)[0], {'game-code'})

    def test_not_a_release(self):
        shutil.rmtree(self.top / FOLDER / 'app')
        self.assertIn('empty', self.rules()[0])
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(sp.main([str(self.tmp / 'missing.zip')]), 2)


if __name__ == '__main__':
    unittest.main()
