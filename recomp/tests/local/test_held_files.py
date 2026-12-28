#!/usr/bin/env python3
"""D24N: Windows refuses to move or delete a file that another program has open;
the setup waits for it instead of stopping."""
import ast
import importlib.util
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import game_code  # noqa: E402
import held_files  # noqa: E402
import player_profiles  # noqa: E402
import setup_engine  # noqa: E402


CHANGING = {'replace', 'rename', 'unlink', 'remove', 'rmdir', 'removedirs', 'rmtree', 'move', 'copy', 'copy2', 'copyfile', 'copytree', 'write_text',
            'write_bytes', 'touch', 'mkdir', 'makedirs', 'link', 'symlink', 'chmod', 'truncate', 'TemporaryDirectory', 'NamedTemporaryFile',
            'mkstemp', 'mkdtemp', 'extractall', 'save', 'tofile'}
WAITING = {'held_files', 'game_code', 'profiles', 'host_power'}


def direct_calls(source):
    """The lines that change, delete or create files without held_files."""
    lines, out = source.splitlines(), []

    def look(node, safe):
        if isinstance(node, ast.Call):
            f = node.func
            name, owner = (f.attr, getattr(f.value, 'id', '')) if isinstance(f, ast.Attribute) else (getattr(f, 'id', ''), None)
            safe = safe or name in ('patient', '_patient')
            words = [a.value for a in [*node.args, *(k.value for k in node.keywords)] if isinstance(a, ast.Constant) and isinstance(a.value, str)]
            if name == 'open':
                bad = any(re.fullmatch('[rwaxbt+]+', w) and set(w) & set('wax+') for w in words)
            elif name == 'replace' and owner != 'os':        # a text has two arguments
                bad = owner is not None and len(node.args) == 1
            elif name in ('copy', 'remove') and owner not in ('os', 'shutil'):     # a dictionary, a list
                bad = False
            else:
                bad = owner is not None and name in CHANGING
            if bad and not safe and owner not in WAITING:
                out.append(lines[node.lineno - 1].strip())
        for child in ast.iter_child_nodes(node):
            look(child, safe)
    look(ast.parse(source), False)
    return out


def overlay_tool():
    spec = importlib.util.spec_from_file_location('overlay_tool', ROOT / 'psxrecomp/tools/compile_overlays.py')
    tool = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tool)
    return tool


def held(real, times, code=32):
    """A file call that is refused the first few times."""
    left = [times]

    def call(*arguments, **more):
        if left[0]:
            left[0] -= 1
            error = PermissionError(13, 'in use')
            if code:
                error.winerror = code
            raise error
        return real(*arguments, **more)
    return call


class HeldFiles(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.a, self.b = Path(folder.name, 'a'), Path(folder.name, 'b')
        self.a.write_text('new')
        self.b.write_text('old')

    def test_move_and_delete_wait(self):
        with mock.patch('os.replace', held(os.replace, 3)):
            game_code.replace(self.a, self.b)
        self.assertEqual(self.b.read_text(), 'new')
        with mock.patch.object(Path, 'unlink', held(Path.unlink, 3)):
            game_code.unlink(self.b)
        self.assertFalse(self.b.exists())
        game_code.unlink(self.b)     # nothing there: not an error

    def test_open_has_no_windows_number(self):
        with mock.patch.object(game_code.os, 'name', 'nt'):
            self.assertTrue(game_code.in_use(PermissionError(13, 'Permission denied')))
            self.assertFalse(game_code.in_use(FileNotFoundError(2, 'absent')))
        self.assertFalse(game_code.in_use(PermissionError(13, 'Permission denied')))

    def test_other_errors_are_not_waited_for(self):
        with mock.patch('time.sleep', side_effect=AssertionError('waited')), self.assertRaises(OSError):
            game_code.replace(self.a.with_name('absent'), self.b)

    def test_overlay_tool_waits(self):
        tool = overlay_tool()
        with mock.patch('os.replace', held(os.replace, 3)):
            tool._replace(self.a, self.b)
        with mock.patch('os.unlink', held(os.unlink, 3)):
            tool._unlink(self.b)
        self.assertFalse(self.b.exists())

    def test_no_call_goes_around(self):
        """Every script of a setup and a start. A new direct call fails here: use
        held_files, or say in direct-file-calls.txt why it meets no other program."""
        names = {Path(f).name for name in ('player', *(Path(script).stem for script, *_ in setup_engine.PACKS))
                 for f in setup_engine.imports(ROOT, name)} - {'held_files.py'}
        self.assertLess({'player.py', 'setup_engine.py', 'game_code.py', 'player_profiles.py', 'run.py'}, names)
        found = {f'{path.name}: {line}' for path in [*(ROOT / 'tools/local' / n for n in names), ROOT / 'psxrecomp/tools/compile_overlays.py']
                 for line in direct_calls(path.read_text(encoding='utf-8'))}
        listed = {line for line in (ROOT / 'tests/local/direct-file-calls.txt').read_text(encoding='utf-8').splitlines()
                  if line and not line.startswith('#')}
        self.assertEqual(sorted(found - listed), [], 'file calls that do not wait for other programs')
        self.assertEqual(sorted(listed - found), [], 'listed, but gone')

    def test_the_search_sees_direct_calls(self):
        for code in ('os.replace(a, b)', 'a.replace(b)', 'a.unlink()', 'shutil.rmtree(a)', 'with open(a, "w") as f: pass', 'a.open("ab")',
                     'path.write_text(t)', 'tempfile.TemporaryDirectory()', 'shutil.copyfile(a, b)', 'a.mkdir()', 'open(a, mode="r+b")',
                     'held_files.patient(b, 1); a.rename(b)', 'shutil.copytree(a, b, copy_function=held_files.copy)'):
            self.assertEqual(len(direct_calls(code)), 1, code)
        for code in ('text.replace("a", "b")', 'open(a)', 'open(a, "rb")', 'patient(os.replace, a, b)', 'patient(lambda: a.unlink())',
                     'held_files.replace(a, b)', 'game_code.unlink(a)', 'patient(open, a, "w")', 'os.environ.copy()'):
            self.assertEqual(direct_calls(code), [], code)

    def test_settings_and_folders_wait(self):
        with mock.patch('os.replace', held(os.replace, 3)):
            player_profiles.save(self.a, player_profiles.defaults())
        self.assertIn('profiles', self.a.read_text())
        folder = self.a.with_name('folder')
        with mock.patch.object(Path, 'mkdir', held(Path.mkdir, 3, 5)):
            held_files.make_folder(folder)
        (folder / 'file').write_text('x')
        with mock.patch('shutil.copyfile', held(shutil.copyfile, 3)):
            held_files.copy_tree(folder, self.a.with_name('other'))
        self.assertEqual((self.a.with_name('other') / 'file').read_text(), 'x')
        with mock.patch('shutil.rmtree', held(shutil.rmtree, 3)):
            held_files.remove_tree(folder)
        self.assertFalse(folder.exists())
        held_files.remove_tree(folder)

    def test_a_held_temporary_folder_does_not_fail_a_finished_shard(self):
        """Antivirus kept seeds.txt open and the whole setup failed (Windows 11)."""
        overlays, real, calls = overlay_tool(), shutil.rmtree, []
        def held(folder, ignore_errors=False):
            calls.append(ignore_errors)
            if len(calls) < 3 or (always and not ignore_errors):
                error = PermissionError(13, 'in use'); error.winerror = 32
                raise error
            real(folder, ignore_errors=ignore_errors)
        for always in (False, True):
            calls.clear()
            clock = iter(range(0, 10000, 7))
            with mock.patch.object(overlays.shutil, 'rmtree', held), mock.patch.object(overlays.time, 'sleep'), \
                    mock.patch.object(overlays.time, 'monotonic', lambda: next(clock)):
                with overlays._temporary_folder() as folder:
                    Path(folder, 'seeds.txt').write_text('x')
            self.assertFalse(Path(folder).exists())
            self.assertEqual(calls[-1], always)


if __name__ == '__main__':
    unittest.main()
