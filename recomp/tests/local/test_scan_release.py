"""D24: the release scanner, on made-up data only."""
import bz2
import contextlib
import gzip
import hashlib
import io
import lzma
import math
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import scan_release as sr  # noqa: E402
content_index = sr.content_index

HOME = b'/ho' + b'me/'   # not a literal home path, for check_repo.py


def noise(seed, n):
    return random.Random(seed).randbytes(n)


class ScanRelease(unittest.TestCase):
    def scan(self, files, windows=None, names=()):
        with tempfile.TemporaryDirectory() as tmp:
            for name, data in files.items():
                path = Path(tmp) / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
            s = sr.Scanner(windows, list(names))
            s.folder(tmp)
        return s

    def rules(self, files, **kw):
        return {(rule, path) for rule, path, _ in self.scan(files, **kw).findings}

    def test_clean_release(self):
        s = self.scan({'Duke': b'\x7fELF' + noise(1, 90000), 'README.md': b'Put the disc in game/. See func_80012345.',
                       'game/README.md': b'x', 'ttk-inv-digits.pack': b'TTKDIG3\0abc', 'game.toml': b'[game]\n',
                       'assets/lights/level00.lights': b'lamp 1 2 3\n', 'bin.dat': noise(2, 5000)})
        self.assertEqual(s.findings, [])
        self.assertEqual([path for _, path, _ in s.allowed], ['ttk-inv-digits.pack'])

    def test_disc_names_and_headers(self):
        volume = bytes(16 * 2048) + b'\x01CD001\x01\0PLAYSTATION' + bytes(100)
        program = noise(3, 40) + b'PS-X EXE' + bytes(8) + struct.pack('<IIII', 0x80010000, 0, 0x80010000, 2048) + bytes(64)
        sector = sr.SECTOR_SYNC + b'\x00\x02\x00\x02' + bytes(2336)
        for name, data in {'a/SLUS_005.83': b'x', 'SYSTEM.CNF': b'x', 'DB00A.RAW': b'x', 'INTROA.STR': b'x', 'g.cue': b'x',
                           'x.dat': volume, 'y.dat': program, 'z.dat': noise(4, 77) + sector * 2}.items():
            with self.subTest(name):
                self.assertIn(('disc', name), self.rules({name: data}))
        self.assertEqual(self.rules({'loader': b'\x7fELF PS-X EXE\0expected' + noise(5, 99)}), set())

    def index(self, *contents):
        w = content_index.ContentIndex()
        for c in contents:
            w.add(c, 'made up')
        w.finish()
        return w

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_every_64_bytes_are_found(self):
        secret = noise(6, 6000)
        w = self.index(noise(20, 777), secret, noise(21, 64))
        rng = random.Random(1)
        for n in range(400):
            at = rng.randint(0, len(secret) - 64)
            data = noise(100 + n, rng.randint(0, 300)) + secret[at:at + 64] + noise(900 + n, rng.randint(0, 300))
            self.assertEqual([m[1] >= 64 for m in w.matches(data)], [True], (n, at))
        self.assertTrue(list(w.matches(noise(21, 64))))              # a content of exactly 64 bytes
        self.assertEqual(list(w.matches(noise(21, 63))), [])
        self.assertEqual(list(w.matches(secret[-40:] + noise(21, 64)[:40])), [])       # not across two contents
        self.assertEqual(self.rules({'lib.so': noise(9, 200000)}, windows=w), set())

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_blocks_do_not_cut(self):
        big = noise(12, 3 << 20)
        w = self.index(big)
        for border in (1 << 20, 2 << 20):
            for d in range(-100, 40, 7):
                at = border + d
                self.assertTrue(list(w.matches(noise(13, 50) + big[at:at + 64] + noise(14, 50))), at)
                self.assertTrue(list(w.matches(bytes(noise(15, at)) + big[5000:5064] + noise(16, 90))), at)

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_every_place_of_a_piece_counts(self):
        # The same 40 bytes with two surroundings: a long stretch at one place must not hide the other.
        core, a, b = noise(30, 40), noise(31, 300), noise(32, 300)
        w = self.index(a + core + b, noise(33, 90) + core + b[:20] + noise(34, 90))
        self.assertGreaterEqual(len(list(w.matches(noise(33, 90)[-30:] + core + b))), 2)

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_plain_data_proves_nothing(self):
        for plain in (bytes(range(256)) * 4, bytes(500), bytes(200) + b'\xff' * 90, b'\1\0\2\0' * 40,
                      b''.join(struct.pack('<I', i) for i in range(200)), bytes(40) + b'\1\0\0\0' * 5 + bytes(40)):
            self.assertEqual(self.rules({'t': plain}, windows=self.index(plain)), set())
        # One stretch of real data between is enough.
        mixed = bytes(500) + noise(40, 64) + bytes(500)
        self.assertEqual(self.rules({'t': noise(40, 64)}, windows=self.index(mixed)), {('disc', 't')})

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_known_tables(self):
        cosines = struct.pack('<64h', *(math.floor((math.cos(math.pi * u * (2 * x + 1) / 16) if u else math.sqrt(.5)) * 32768)
                                        for u in range(8) for x in range(8)))
        w = self.index(noise(41, 500) + cosines + noise(42, 500))
        s = self.scan({'t': noise(43, 99) + cosines + noise(44, 99)}, windows=w)
        self.assertEqual((s.findings, len(s.allowed)), ([], 1))
        self.assertEqual(self.rules({'t': (noise(41, 500) + cosines)[-160:]}, windows=w), {('disc', 't')})

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_contents_inside_compressed_data(self):
        secret = noise(50, 4000)
        w = self.index(secret)
        inner = noise(51, 700) + secret[1000:1064] + noise(52, 9000)
        png = b''.join(struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d)) for k, d in (
            (b'IHDR', struct.pack('>IIBBBBB', 64, 2, 8, 2, 0, 0, 0)),
            (b'IDAT', zlib.compress(b'\1' + bytes(192) + b'\2' + (noise(53, 20) + secret[:172]))), (b'IEND', b'')))
        zipped = io.BytesIO()
        with zipfile.ZipFile(zipped, 'w', zipfile.ZIP_DEFLATED) as z:
            z.writestr('a', inner)
        forms = {'zlib': zlib.compress(inner), 'gzip': gzip.compress(inner), 'xz': lzma.compress(inner), 'bzip2': bz2.compress(inner),
                 'cut': zlib.compress(inner)[:4000], 'damaged': zlib.compress(inner, 1)[:-300] + noise(54, 300),
                 'twice': gzip.compress(noise(55, 80) + zlib.compress(inner)), 'png': b'\x89PNG\r\n\x1a\n' + png, 'zip': zipped.getvalue()}
        if shutil.which('zstd'):
            forms['zstd'] = subprocess.run(['zstd', '-qc'], input=inner, capture_output=True, check=True).stdout
        for name, data in forms.items():
            with self.subTest(name):
                found = self.rules({'t.bin': noise(56, 333) + data + noise(57, 40)}, windows=w)
                self.assertTrue(any(rule == 'disc' and ('!' in path or name == 'zstd') for rule, path in found), found)

    @unittest.skipUnless(content_index, 'needs numpy')
    def test_the_recompilers_own_text(self):
        source = 'x += fmt::format("  own text of the tool, long enough to count: {{ a = {}; }}\\n"\n   "and its second line"); // "no"\n'
        w = self.index(b'  own text of the tool, long enough to count: { a = 5; }\nand its second line' + noise(60, 99) +
                       b'cpu->gpr[2] = cpu->read_word((cpu->gpr[29] + 16)); cpu->gpr[3] = 0x12u;')
        w.told = lambda place: (True, 'game_00.c')
        w.literals = b'\0'.join(content_index.literals(s) for s in (source, 'y("extern int  a_function_of_the_runtime(uint32_t address);  /* what it is for */\\n");'))
        w.written = lambda text: bytes(text) in w.literals
        self.assertIn(b'count: { a = {}; }\nand its second', w.literals)
        self.assertNotIn(b'no', w.literals.split(b'\0'))
        self.assertEqual(self.rules({'t': b'cpu->gpr[2] = cpu->read_word((cpu->gpr[29] + 16)); cpu->gpr[3] = 0x12u;'}, windows=w), {('game-code', 't')})
        line = b'extern int  a_function_of_the_runtime(uint32_t address);  /* what it is for */\n'
        w2 = self.index(line)
        w2.told, w2.written = w.told, w.written
        self.assertEqual(self.rules({'t': noise(61, 40) + line}, windows=w2), set())

    def test_game_code(self):
        name = b'func_' + b'8001205C'
        self.assertIn(('game-code', 'p'), self.rules({'p': b'\x7fELF\0' + name + b'\0'}))
        self.assertIn(('game-code', 'n.md'), self.rules({'n.md': b' '.join(b'func_80012%03X' % i for i in range(9))}))
        self.assertIn(('game-code', 'g/SLUS_005.83_full_03.c'), self.rules({'g/SLUS_005.83_full_03.c': b'int x;'}))
        self.assertIn(('game-code', 'd.c'), self.rules({'d.c': b'/* Generated by PSXRecomp - dynamic dispatch table */'}))
        self.assertEqual(self.rules({'OpenBIOS_full.c': b'void OpenBIOS_func_1FC0DDF0(void);'}), set())
        # A stripped program with the game linked in still holds its addresses.
        code = b''.join(b'\xc7\x47' + struct.pack('<I', 0x80012000 + 4 * i) for i in range(sr.TEXT_WORD_LIMIT + 500))
        self.assertIn(('game-code', 'x.exe'), self.rules({'x.exe': b'MZ' + code}))
        self.assertEqual(self.rules({'x.exe': b'MZ' + code[:6 * 3000]}), set())

    def test_packs(self):
        for magic in sr.DISC_PACKS:
            self.assertIn(('pack', 'renamed.dat'), self.rules({'renamed.dat': magic + b'data'}))
        self.assertIn(('pack', 'ttk-new.pack'), self.rules({'ttk-new.pack': b'TTKNEW1\0'}))
        # An own-art name does not cover a disc pack.
        self.assertIn(('pack', 'ttk-sky.pack'), self.rules({'ttk-sky.pack': b'TTKSKY1\0'}))
        self.assertIn(('pack', 'ttk-mission-items.pack'), self.rules({'ttk-mission-items.pack': b'TTKSKY1\0'}))

    def test_every_builder_magic_is_known(self):
        import re
        found = set()
        for path in (ROOT / 'tools/local').glob('*.py'):
            if path.name == 'scan_release.py':
                continue
            for text in re.findall(r"b'(TTK[A-Z0-9]+(?:\\0)*)'", path.read_text(encoding='utf-8')):
                found.add(text.replace('\\0', '\0').encode())
        self.assertGreater(len(found), 12)
        self.assertEqual({m for m in found if m not in sr.DISC_PACKS and m not in sr.OWN_PACKS}, set())

    def test_bios(self):
        self.assertIn(('bios', 'b.bin'), self.rules({'b.bin': noise(10, sr.BIOS_BYTES)}))
        self.assertIn(('bios', 'bios/openbios.bin'), self.rules({'bios/openbios.bin': b'short'}))
        self.assertIn(('bios', 'bios/SCPH1001.BIN'), self.rules({'bios/SCPH1001.BIN': b'x'}))
        self.assertIn(('bios', 'q'), self.rules({'q': noise(11, 50) + b'Sony Computer ' + b'Entertainment Inc.'}))
        image, profile = ROOT / 'psxrecomp/bios/openbios.bin', ROOT / 'psxrecomp/bios/OpenBIOS.toml'
        if image.is_file():
            self.assertIn(sr.OPENBIOS_SHA256, profile.read_text(encoding='utf-8'))
            self.assertEqual(hashlib.sha256(image.read_bytes()).hexdigest(), sr.OPENBIOS_SHA256)
            self.assertEqual(self.rules({'bios/openbios.bin': image.read_bytes()}), set())

    def test_saves_and_settings(self):
        for name in ('card1.mcd', 'state_a_slot1.pst', 'settings.toml', 'bios.cfg', 'keybinds.ini', 'logs/s.log',
                     'psx_last_run_report.json'):
            with self.subTest(name):
                self.assertIn(('save', name), self.rules({name: b'x'}))
        card = b'MC' + bytes(125) + b'\x0e' + (b'\xa0' + bytes(127)) * 15 + bytes(131072 - 16 * 128)
        self.assertIn(('save', 'data.bin'), self.rules({'data.bin': card}))

    def test_private(self):
        self.assertIn(('private', 'a'), self.rules({'a': b'at ' + HOME + b'somebody/src/x.c'}))
        self.assertIn(('private', 'a'), self.rules({'a': b'C:\\Us' + b'ers\\Somebody\\x'}))
        self.assertIn(('private', 'a'), self.rules({'a': ('C:\\Us' + 'ers\\Somebody\\x').encode('utf-16-le')}))
        self.assertIn(('private', 'a'), self.rules({'a': b'built by zanzibar.'}, names=['zanzibar']))
        self.assertIn(('private', 'zanzibar/a'), self.rules({'zanzibar/a': b'x'}, names=['zanzibar']))
        self.assertEqual(self.rules({'a': HOME + b'runner/work ' + b'zanzibars'}, names=['zanzibar']), set())
        # The report never repeats the name.
        s = self.scan({'a': HOME + b'zanzibar/x'}, names=['zanzibar'])
        self.assertTrue(s.findings and not any('zanzibar' in text for _, _, text in s.findings))

    def test_archives(self):
        out = io.BytesIO()
        with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
            z.writestr('../in/DB00A.RAW', b'x')
            z.writestr('ok.txt', b'x')
        self.assertEqual(self.rules({'p.zip': out.getvalue()}), {('disc', 'p.zip!../in/DB00A.RAW')})
        self.assertIn(('opaque', 'p.7z'), self.rules({'p.7z': b"7z\xbc\xaf'\x1c" + bytes(40)}))
        self.assertIn(('opaque', 'p.gz'), self.rules({'p.gz': b'\x1f\x8b\x08' + bytes(40)}))

    def test_developer_title(self):
        self.assertEqual(self.rules({'game.toml': b'window_title = "Duke Nukem: Time to Kill - Local Development"\n'}),
                         {('developer', 'game.toml')})
        self.assertEqual(self.rules({'game.toml': b'window_title = "Duke Nukem: Time to Kill - Recompiled"\n'}), set())

    def test_exit_codes(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            missing = str(Path(tmp) / 'none.bin')
            folder = Path(tmp) / 'release'
            folder.mkdir()
            (folder / 'a.sav').write_bytes(b'x')
            self.assertEqual(sr.main([str(folder), '--image', missing]), 2)
            self.assertEqual(sr.main([str(Path(tmp) / 'absent')]), 2)
            old, sr.ROOT = sr.ROOT, Path(tmp)
            try:
                self.assertEqual(sr.main([str(folder)]), 1)
                self.assertEqual(sr.main([str(folder), '--require-disc']), 2)
                (folder / 'a.sav').unlink()
                (folder / 'a.txt').write_bytes(b'x')
                self.assertEqual(sr.main([str(folder)]), 0)
            finally:
                sr.ROOT = old


if __name__ == '__main__':
    unittest.main()
