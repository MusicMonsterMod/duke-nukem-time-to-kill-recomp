"""D76: STREAMER MODE. The menu row, the files the song comes from, and (with
the owned disc) that the INTRO's last frame lies in the black gap
between the last scene and the licensed song's card."""
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
TTK = ROOT / 'src/ttk'
sys.path[:0] = [str(ROOT / 'tools/local'), str(ROOT / 'tools/release')]
DISCS = sorted((ROOT / 'disc').glob('*.bin'))
FRAMES = int(re.search(r'streamer_frames=(\d+)', (TTK / 'movie_player.cpp').read_text()).group(1))


class StreamerMode(unittest.TestCase):
    def test_the_row(self):
        menu = (TTK / 'game_menu.cpp').read_text()
        at = [menu.index(s) for s in ('{"DUKE TALK",Section', '{"STREAMER MODE",Section', 'sound_test_row()', '"SWAPS THE LICENSED INTRO SONG"')]
        self.assertLess(at[0], at[1])
        self.assertLess(at[1], menu.index('sound_test_row()', at[1]))
        self.assertIn('{{"OFF","off","\\"off\\""},{"ON","on","\\"on\\""}},0}', menu[at[1]:at[1] + 400])

    def test_the_song_folder_travels(self):
        import player
        self.assertIn('streamer', player.RESOURCES)
        self.assertRegex((ROOT / 'tools/release/pack_release.py').read_text(), r"'streamer': 'audio/streamer'")
        self.assertRegex((ROOT / 'CMakeLists.txt').read_text(), r'foreach\(_ttk_dir [^)]*\baudio/streamer\b')

    def test_a_song_never_comes_without_its_credit(self):
        folder = ROOT / 'assets/audio/streamer'
        if (folder / 'intro-song.mp2').is_file():
            lines = [x.strip() for x in (folder / 'intro-song.txt').read_text(encoding='ascii').splitlines() if x.strip() and x[0] != '#']
            self.assertIn(len(lines), (1, 2))
            for line in lines:
                self.assertRegex(line.upper(), r'^[A-Z0-9 @_.,:\'"()&-]{1,60}$')
            readme = (ROOT.parent / 'README.md').read_text().upper()
            for line in lines:      # CREDITS.txt of the downloads
                self.assertIn(line.upper(), readme.replace('**', ''))
            facts = json.loads((folder / 'intro-song.json').read_text())
            self.assertEqual(facts['asset_sha256'], hashlib.sha256((folder / 'intro-song.mp2').read_bytes()).hexdigest())
            self.assertTrue(facts['license'].startswith('CC0'))

    @unittest.skipUnless(DISCS and shutil.which('c++'), 'needs the owned disc and a compiler')
    def test_the_last_frame_is_black_and_the_card_comes_later(self):
        with tempfile.TemporaryDirectory() as d:
            runtime = ROOT / 'psxrecomp/runtime'
            subprocess.run(['c++', '-std=c++17', '-O1', f'-I{TTK}', f'-I{runtime}/src', f'-I{runtime}/include', '-o', d + '/dump',
                            str(ROOT / 'tools/local/movie_dump.cpp'), str(TTK / 'movie_codec.cpp'), str(TTK / 'movie_str.cpp'),
                            '-x', 'c++', str(runtime / 'src/psx_sha256.c')], check=True, capture_output=True)
            # INTRO starts at sector 66907, ten sectors a frame: its frames 2061-2120.
            subprocess.run([d + '/dump', 'str', str(DISCS[0]), str(66907 + 20600), '600', d, '1'], check=True, capture_output=True)
            brightest = {n: Image.open(f'{d}/frame{n:05d}.png').convert('L').getextrema()[1] for n in range(2061, 2121)}
        self.assertGreater(brightest[2061], 200)        # the last scene
        for n in range(FRAMES - 4, FRAMES + 5):         # room on both sides
            self.assertEqual(brightest[n], 0, n)
        self.assertGreater(brightest[2100], 200)        # the card


if __name__ == '__main__':
    unittest.main()
