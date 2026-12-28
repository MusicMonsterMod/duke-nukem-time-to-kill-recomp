#!/usr/bin/env python3
"""D24N: no Windows download without the whole contents check, on made-up data only."""
import contextlib
import io
import os
from pathlib import Path
import random
import sys
import tempfile
import types
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'packaging/windows'))
import build_zip as bz  # noqa: E402

LEVEL = random.Random(1).randbytes(20000)
CODE = b'void func_' + b'80012345(void)\n{\n' + b''.join(b'    cpu->gpr[%d] = cpu->gpr[%d] + %dU;\n' % (i % 32, i * 7 % 32, i * 97) for i in range(200)) + b'}\n'


class Disc:
    def __init__(self, image): pass
    def files(self): return [dict(path='LEVEL00.BIN', lba=5, size=len(LEVEL)), dict(path='X.BIN', lba=9, size=90000)]
    def read(self, lba, size): return LEVEL
    def close(self): pass


class Index:
    """Finds the two planted pieces, or is blind to one of them."""
    files, literals, blind = [(5, 20000, 'LEVEL00.BIN')], b'text', b''

    def matches(self, data):
        text = bytes(data)
        return [(0, len(text), whole is CODE) for whole in (LEVEL, CODE) if whole is not self.blind and len(text) >= 64 and text in whole]

    def told(self, place): return place, 'SLUS_005.83_full_00.c' if place else 'LEVEL00.BIN'
    def written(self, text): return False


class BuildZip(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.top = Path(tmp.name)
        for name, data in {'release/app/VERSION': b'1\n', 'release/app/resources/a.txt': b'ours', 'release/README.txt': b'Hello\n',
                           'release/game/put.txt': b'here\n', 'release/game/disc.bin': b'disc', 'disc.bin': b'disc',
                           'generated/SLUS_005.83_full_00.c': CODE, 'generated/SLUS_005.83_dispatch.c': b'x', 'recompiler/a.cpp': b'"text"'}.items():
            (self.top / name).parent.mkdir(parents=True, exist_ok=True)
            (self.top / name).write_bytes(data)
        self.index = Index()
        environment = dict(os.environ, DNTTK_GENERATED=str(self.top / 'generated'), DNTTK_RECOMPILER=str(self.top / 'recompiler'))
        for patch in (mock.patch.dict(os.environ, environment), mock.patch.object(bz.disc_lab, 'Disc', Disc),
                      mock.patch.object(bz.scan_release, 'content_index', types.SimpleNamespace(MIN_LENGTH=64)),
                      mock.patch.object(bz.scan_release, 'disc_windows', lambda *a: self.index),
                      mock.patch.object(bz, 'use_windows_table', lambda: None), mock.patch.object(bz, 'texts', lambda folder: None),
                      mock.patch.object(bz.scan_package.PackageScanner, 'licenses', lambda *a: None)):
            patch.start()
            self.addCleanup(patch.stop)

    def build(self):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = bz.main(['--release', str(self.top / 'release'), '--output', str(self.top / 'out'), '--image', str(self.top / 'disc.bin')])
        return code, len(list((self.top / 'out').glob('*'))), out.getvalue() + err.getvalue()

    def refused(self, code, text):
        got, files, said = self.build()
        self.assertEqual((got, files), (code, 0), said)
        self.assertIn(text, said)

    def test_download_and_report(self):
        code, files, said = self.build()
        self.assertEqual((code, files), (0, 2), said)
        for text in ('disc image disc.bin (1 files)', 'generated C (2 files', 'recompiler source (1 files)', 'refused, as it must be: app/resources/planted-level.dat',
                     'refused, as it must be: app/resources/planted-code.dat', '; 0 findings'):
            self.assertIn(text, said)
        made = next((self.top / 'out').glob('*.zip'))
        self.assertRegex(made.name, r'^Duke-Nukem-Time-to-Kill-Recompiled-v[^-]+-Windows-x64\.zip$')        # as the Linux downloads
        with bz.zipfile.ZipFile(made) as z:
            self.assertEqual([n for n in z.namelist() if 'planted' in n or n.endswith('.bin')], [])

    def test_nothing_without_its_sources(self):
        self.build()             # an older download does not stay beside a refusal
        for name, text in (('DNTTK_GENERATED', 'generated C'), ('DNTTK_RECOMPILER', 'recompiler')):
            with self.subTest(name), mock.patch.dict(os.environ, {name: str(self.top / 'nowhere')}):
                self.refused(2, text)
        with mock.patch.object(bz.scan_release, 'content_index', None):
            self.refused(2, 'numpy')
        (self.top / 'disc.bin').unlink()
        self.refused(2, 'no disc image')

    def test_a_blind_check_is_no_check(self):
        for blind, name in ((LEVEL, 'planted-level'), (CODE, 'planted-code')):
            self.index.blind = blind
            self.refused(2, 'the check is blind: app/resources/' + name)

    def test_a_real_piece_in_the_release(self):
        for data, text in ((LEVEL[100:200], 'disc contents: 100 bytes'), (CODE[100:200], 'generated C: 100 bytes')):
            (self.top / 'release/app/resources/a.txt').write_bytes(data)
            self.refused(1, text)


if __name__ == '__main__':
    unittest.main()
