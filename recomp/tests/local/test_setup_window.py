"""D24: the first start's window has its pictures, and a letter for all it says."""
import re
import sys
import types
import unittest
from pathlib import Path, PureWindowsPath
from unittest import mock

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools/local'), str(ROOT / 'tools/release')]
import setup_engine  # noqa: E402

ART = ROOT / 'assets/ui/setup'
SMALL, MEDIUM = 21, 25      # setup_ui.cpp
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

    def rows(self, text, size=SMALL):
        """How the window breaks a page's text (setup_ui.cpp wrap)."""
        wide = {r[0]: r[-1] / 2 for r in dict(tables())[size]}
        width = lambda word: sum(wide[ord(c)] for c in word.upper())
        out = []
        for line in text.split('\n'):
            row = ''
            for word in line.split(' '):
                while width(word) > 628:
                    if row:
                        out.append(row)
                        row = ''
                    cut = max(i for i in range(1, len(word)) if width(word[:i]) <= 628)
                    out.append(word[:cut])
                    word = word[cut:]
                if row and width(row + ' ' + word) > 628:
                    out.append(row)
                    row = ''
                row += (' ' if row else '') + word
            out.append(row)
        return out

    def test_pages_of_a_refused_program_fit(self):
        """Nothing is drawn below the buttons' edge, so a longer text would lose its end."""
        data = PureWindowsPath('C:/', 'Users', 'a longer first and last name', 'AppData/Local/duke-ttk-recomp')
        place = types.SimpleNamespace(data=data, log_file=data / 'logs/setup.log')
        with mock.patch.object(setup_engine.game_code, 'smart_app_control', lambda: 1):
            pages = [setup_engine.blocked(kind, place) for kind in ('virus', 'group', 'policy')]
        pages.append(setup_engine.not_opened(data / 'setup'))
        for page in pages:
            titles = self.rows(page.title, MEDIUM)
            self.assertEqual(len(titles), 1, page.title)
            y = 196 + 30 * len(titles) + 4
            for row in self.rows(page.body):
                self.assertLessEqual(y, 434, f'{page.title}: {row}')
                y += 26 if row else 14

    def test_the_notice_for_recording_fits_beside_cancel(self):
        """D76: each line in one row, left of the button (setup_ui.cpp draws CANCEL from the right)."""
        text = (ROOT / 'src/ttk/setup_ui.cpp').read_text()
        constant = lambda name: re.search(rf'\b{name}="([^"]*)"', text).group(1)
        room = float(re.search(r'notice_room=(\d+)', text).group(1))
        width = lambda line, size: sum({r[0]: r[-1] / 2 for r in dict(tables())[size]}[ord(c)] for c in line.upper())
        self.assertEqual((constant('notice_ask').upper(), constant('notice_how').upper()),
                         ('RECORDING OR STREAMING? THE INTRO HAS A LICENSED SONG.',
                          'SKIP THE INTRO WITH ENTER, THEN TURN ON STREAMER MODE IN OPTIONS, SOUND.'))
        self.assertLessEqual(width(constant('notice_ask'), MEDIUM), room)
        self.assertLessEqual(width(constant('notice_how'), SMALL), room)
        self.assertLessEqual(48 + room, 960 - 48 - width('CANCEL', MEDIUM) - 40)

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
