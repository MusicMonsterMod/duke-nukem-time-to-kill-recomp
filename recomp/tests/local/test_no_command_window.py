#!/usr/bin/env python3
"""D24N: on Windows no command window opens during a setup or a start.

The release runs on pythonw.exe, which has no console: a console program it starts opens
one unless it is told not to (game_code.QUIET), and so does every program below a second
pythonw.exe. The setup's tools therefore run on python.exe with QUIET, and everything they
start shares that hidden console."""
import ast
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools/local'), str(ROOT / 'tools/release')]
import game_code  # noqa: E402
import pack_release  # noqa: E402
import setup_engine  # noqa: E402

STARTS = {'run', 'Popen', 'call', 'check_call', 'check_output', 'getoutput', 'getstatusoutput', 'system', 'startfile', 'popen'}
# The scripts of pythonw.exe itself; all others are tools the setup starts (Setup.python).
TOOLS = {Path(name).name for name, *_ in setup_engine.PACKS} | {'build_movie_overlay.py', 'build_math_overlay.py'}
# Starts without the flag there, each with its reason.
NO_FLAG = {
    'run.py: subprocess.call(command': 'the game, a windowed program',
    'run.py: subprocess.Popen(command': 'the game, a windowed program',
    'player.py: subprocess.Popen(command': 'the game, a windowed program',
    'updater.py: subprocess.Popen([*command': 'pythonw.exe or the AppImage: the new version itself, without a console',
    "gpu_auto.py: subprocess.run([str(exe), '--gpu-probe']": 'the game, a windowed program',
    'player.py: subprocess.run([str(place.program), \'--check-opengl\']': 'not asked on Windows, and a windowed program',
    "run.py: subprocess.run([sys.executable, str(ROOT / 'tools/local/build_math_overlay.py')": 'source tree only, started from a console',
    "run.py: subprocess.run([sys.executable, str(ROOT / 'tools/local/build_movie_overlay.py')": 'source tree only, started from a console',
    "run.py: subprocess.run(['cc'": 'Linux only',
    "game_code.py: subprocess.run(['ps'": 'POSIX only',
    'game_code.py: subprocess.Popen(command': 'the POSIX branch of Children.start; the Windows one has the flag',
    'disc_lab.py: subprocess.run([str(Path(integrity).resolve())': 'the disc import of the source tree',
}


def starts(path):
    """(start of the call, has the flag) for every process a script starts."""
    source = path.read_text(encoding='utf-8')
    for node in ast.walk(ast.parse(source)):
        if (isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute) and node.func.attr in STARTS
                and isinstance(node.func.value, ast.Name) and node.func.value.id in ('subprocess', 'os')):
            text = ast.get_source_segment(source, node)
            yield f'{path.name}: {text}', any(k.arg is None and 'QUIET' in ast.unparse(k.value) for k in node.keywords)


class NoCommandWindow(unittest.TestCase):
    def test_every_start_of_pythonw_is_quiet(self):
        shipped = {f.name: f for name in pack_release.scripts() for f in [ROOT / 'tools/local' / f'{name}.py']}
        own = {f.name for f in setup_engine.imports(ROOT, 'player')} & set(shipped)      # optimized_build.py stays at home
        self.assertLess({'player.py', 'setup_engine.py', 'game_code.py', 'run.py', 'gpu_auto.py'}, own)
        used, bare = set(), []
        for name in sorted(own - TOOLS):
            for text, quiet in starts(shipped[name]):
                reason = next((k for k in NO_FLAG if text.startswith(k)), None)
                if not quiet:
                    used.add(reason)
                    bare += [text] if reason is None else []
        self.assertEqual(bare, [], 'starts that open a window: pass **game_code.QUIET')
        self.assertEqual(sorted(set(NO_FLAG) - used), [], 'listed, but gone')

    def test_tools_run_on_python_with_a_hidden_console(self):
        source = (ROOT / 'tools/local/setup_engine.py').read_text(encoding='utf-8')
        self.assertNotIn('sys.executable', source.replace("Path(sys.executable).with_name('python.exe') if os.name == 'nt' else sys.executable", ''))
        for node in ast.walk(ast.parse(source)):       # the tools: through Setup.run, which is Children.start
            if isinstance(node, ast.Starred) and ast.unparse(node.value) == 'self.python':
                break
        else:
            self.fail('Setup.python is not used')
        with mock.patch.object(game_code.os, 'name', 'nt'), mock.patch.object(game_code, 'QUIET', {'creationflags': 0x08000000}), \
                mock.patch.object(game_code.Children, '_into_job', create=True), mock.patch.object(game_code.Children, '_write'), \
                mock.patch('subprocess.Popen') as started:
            game_code.Children.start(['tool'])
        self.assertEqual(started.call_args.kwargs['creationflags'], 0x08000000)

    def test_the_download_has_both_pythons(self):
        with tempfile.TemporaryDirectory() as folder:
            source, target = Path(folder, 'a'), Path(folder, 'b')
            source.mkdir()
            for name in ('python.exe', 'pythonw.exe', 'python314.dll', 'python314._pth', 'python314.zip', 'python.cat', '_ssl.pyd'):
                (source / name).write_text('')
            pack_release.pack_python_windows(source, target)
            self.assertEqual(sorted(f.name for f in target.iterdir()), ['python.exe', 'python314._pth', 'python314.dll', 'python314.zip', 'pythonw.exe'])

    def test_the_player_never_starts_python_itself(self):
        """What is double-clicked is duke-ttk.exe, and it runs pythonw.exe."""
        launcher = (ROOT / 'tools/release/launcher.c').read_text(encoding='utf-8')
        self.assertIn('pythonw.exe', launcher)
        self.assertNotIn('python.exe', launcher)
        for path in sorted((ROOT / 'packaging/windows').rglob('*')):
            if path.is_file():
                self.assertNotIn('python.exe', path.read_text(encoding='utf-8', errors='replace'), path)


if __name__ == '__main__':
    unittest.main()
