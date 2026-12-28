"""D24: the first start's window has its pictures, and a letter for all it says."""
import re
import sys
import unittest
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools/local'), str(ROOT / 'tools/release')]
import setup_engine  # noqa: E402

ART = ROOT / 'assets/ui/setup'
TABLES = (ROOT / 'src/ttk/setup_letters.inc').read_text()


def tables():
    for size, body in re.findall(r'letters_(\d+)\[\]=\{\n(.*?)\n\};', TABLES, re.S):
        yield int(size), [[int(v, 0) for v in row[:-1]] + [float(row[-1])]
                          for row in (re.findall(r'\{(.*)f\}', line)[0].split(',') for line in body.splitlines())]


class SetupWindow(unittest.TestCase):
    def test_letters_lie_on_the_sheet_in_order(self):
        sheet = Image.open(ART / 'letters.png')
        self.assertEqual(sheet.mode, 'LA')
        found = dict(tables())
        self.assertEqual(sorted(found), [21, 25, 28, 30])
        for size, rows in found.items():
            codes = [r[0] for r in rows]
            self.assertEqual(codes, sorted(set(codes)), size)      # the window searches by halves
            for c, x, y, w, h, *_ in rows:
                self.assertTrue(x + w <= sheet.width and y + h <= sheet.height, (size, chr(c)))
                if w:
                    self.assertTrue(sheet.crop((x, y, x + w, y + h)).getchannel('A').getbbox(), (size, chr(c)))

    def test_every_text_of_the_setup_has_its_letters(self):
        said = Path(setup_engine.__file__).read_text() + 'Setting up the game from your disc 0123456789%?'
        need = {ord(c.upper()) for c in said if c.isprintable()} | {ord(c) for c in '\u00c4\u00d6\u00dc\u00c9\u00d1\u0160\u017d'}
        for size, rows in tables():
            self.assertFalse({chr(c) for c in need - {r[0] for r in rows}}, size)

    def test_background_has_the_window_size(self):
        self.assertEqual(Image.open(ART / 'background.png').size, (960, 540))

    def test_pictures_have_their_data_in_one_piece(self):
        for f in ART.iterdir():
            self.assertEqual(f.read_bytes().count(b'IDAT'), 1, f.name)     # see save() in build_setup_art.py

    def test_the_release_carries_the_pictures(self):
        import pack_release
        for f in ART.iterdir():
            self.assertIn('ui/setup/' + f.name, pack_release.ASSETS)


if __name__ == '__main__':
    unittest.main()
