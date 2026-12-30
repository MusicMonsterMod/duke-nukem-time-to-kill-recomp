"""What Windows shows in the file properties of our programs: honest, whole and of this version."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/release'))
import build_windows  # noqa: E402


class VersionData(unittest.TestCase):
    def made(self, folder, version):
        def windres(*command, **kw):
            Path(command[-1]).write_bytes(Path(command[-2]).read_bytes())
        with mock.patch.object(build_windows, 'run', windres):
            return build_windows.resource('tool', 'A title', version, Path(folder), Path('/nowhere'), 'tool.exe')

    def test_names_and_version(self):
        with tempfile.TemporaryDirectory() as folder:
            text = self.made(folder, '0.1.0-beta.2').read_text()
        for line in ('"FileVersion", "0.1.0-beta.2"', 'FILEVERSION 0,1,0,2', '"CompanyName", "MusicMonsterMod"', '"OriginalFilename", "tool.exe"',
                     '"FileDescription", "A title"', '"LegalCopyright", "Copyright (c) 2026 MusicMonsterMod"', '1 ICON '):
            self.assertIn(line, text)
        self.assertNotIn('@TTK_', text)
        self.assertIn('Copyright (c) 2026 MusicMonsterMod', (ROOT.parent / 'LICENSE').read_text())

    def test_new_version_new_name(self):
        """The recompiler is linked again only when its command changes: it once stayed at an old version."""
        with tempfile.TemporaryDirectory() as folder:
            first = self.made(folder, '0.1.0-beta.1')
            second = self.made(folder, '0.1.0-beta.2')
            self.assertNotEqual(first.name, second.name)
            self.assertEqual([second], list(Path(folder).glob('*.res')))

    def test_the_recompiler_has_its_own_version(self):
        self.assertEqual('1,0,63014,18143', build_windows.tool_version('f62646df'))
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(build_windows, 'run', lambda *c, **kw: Path(c[-1]).write_bytes(Path(c[-2]).read_bytes())):
            text = build_windows.resource('tool', 'A title', '1.0 (code generator f62646df)', Path(folder), Path('/nowhere'), 'tool.exe', '1,0,63014,18143').read_text()
        self.assertIn('FILEVERSION 1,0,63014,18143', text)
        self.assertIn('"FileVersion", "1.0 (code generator f62646df)"', text)

    def test_the_start_program_knows_no_release(self):
        """duke-ttk.exe is one file for every release: no release version, no time, and a build that says when it changed."""
        commands = []

        def built(*command, **kw):
            commands.append([str(c) for c in command])
            Path(command[-1] if 'windres' in str(command[0]) else command[command.index('-o') + 1]).write_bytes(b'made')
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(build_windows, 'run', built), mock.patch('builtins.print'):
            made = build_windows.start_program(Path('/nowhere'), Path(folder))
            text = (Path(folder) / 'start.rc').read_text()
            self.assertRaises(SystemExit, build_windows.start_check, made)
            build_windows.start_check(made, new=True)
            with mock.patch.object(build_windows, 'START_SHA256', hashlib.sha256(b'made').hexdigest()):
                build_windows.start_check(made)
        self.assertIn('FILEVERSION 1,0,0,0', text)
        self.assertIn('"FileVersion", "1.0"', text)
        self.assertNotIn((ROOT / 'VERSION').read_text().strip(), text)
        self.assertIn('-Wl,--no-insert-timestamp', commands[-1])


if __name__ == '__main__':
    unittest.main()
