import re, struct, subprocess, sys, tempfile, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
UI = ROOT / 'assets/ui'
try:
    from PIL import Image
except ImportError:  # pragma: no cover
    Image = None


@unittest.skipUnless(Image, 'Pillow required')
class ProjectUiArt(unittest.TestCase):
    """The original UI art in assets/ui is what the game uses (D24A)."""

    def test_crosshair_source_matches_png(self):
        source = (ROOT / 'src/ttk/weapon_aim.cpp').read_text()
        table = re.search(r'k_crosshair\[81\]=\{(.*?)\};', source, re.S).group(1)
        compiled = [int(v, 16) for v in re.findall(r'0x([0-9a-fA-F]{8})u', table)]
        im = Image.open(UI / 'crosshair.png').convert('RGBA')
        self.assertEqual(im.size, (9, 9))
        expected = [((a << 24) | (r << 16) | (g << 8) | b) if a else 0 for r, g, b, a in im.getdata()]
        self.assertEqual(compiled, expected)

    def test_medkit_hud_cell_matches_png(self):
        # D08A7: k_medkit_cell / k_medkit_clut are gadget-medkit-15col.png as a 4bpp
        # cell: index 0 transparent, then colors (PSX 15-bit) in raster order.
        self.check_hud_cell('medkit', 'gadget-medkit-15col.png')

    def test_challenge_hud_cell_matches_png(self):
        # D08A20 option A: active 14x14 art (full 16x16 stays under 16px/).
        self.check_hud_cell('challenge', 'hud-challenge-15col.png')

    def test_steroids_hud_cell_matches_png(self):
        # D08A4: the steroids box icon, reduced by tools/local/reduce_icon_15col.py.
        self.check_hud_cell('steroids', 'hud-steroids-15col.png')

    def test_powerup_hud_cells_match_png(self):
        # D08A17: the power-up coin boxes, the user's D08A16 art.
        for name, png in [('invincibility', 'hud-invincibility-15col.png'), ('invisibility', 'hud-invisibility-15col.png'),
                          ('double_duke', 'hud-double-duke-15col.png')]:
            with self.subTest(name=name):
                self.check_hud_cell(name, png)

    def test_hud_reductions_are_reproducible(self):
        sys.path.insert(0, str(ROOT / 'tools/local'))
        from reduce_icon_15col import reduce
        # D08A21: the medkit (and the D08A20 challenge icon) are made by the same tool.
        for name in ('hud-steroids', 'hud-invincibility', 'hud-invisibility', 'hud-double-duke', 'gadget-medkit', 'hud-challenge'):
            with self.subTest(name=name):
                made = reduce(Image.open(UI / f'items/{name}.png'))
                self.assertEqual(list(made.getdata()),
                                 list(Image.open(UI / f'items/{name}-15col.png').convert('RGBA').getdata()))

    def test_hud_icons_leave_a_border(self):
        # D08A21: the active HUD icons keep their art inside the inner 14x14.
        for name in ('hud-steroids', 'hud-invincibility', 'hud-invisibility', 'hud-double-duke', 'gadget-medkit', 'hud-challenge'):
            with self.subTest(name=name):
                for png in (f'{name}.png', f'{name}-15col.png'):
                    left, top, right, bottom = Image.open(UI / 'items' / png).convert('RGBA').getbbox()
                    self.assertTrue(left >= 1 and top >= 1 and right <= 15 and bottom <= 15, png)
                self.assertTrue((UI / 'items/16px' / f'{name}.png').exists())

    def test_ammo_icons_header_matches_pngs(self):
        # D08A32: src/ttk/ammo_icons.h is assets/ui/ammo/ammo.json's -15col frames.
        result = subprocess.run([sys.executable, str(ROOT / 'tools/local/build_ammo_icons.py'), '--check'],
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_ammo_icons_cover_every_weapon(self):
        # The Gatling gun (slot 7) keeps the game's belt; every other weapon 1-14 has frames,
        # the Laser Gatling (record 28, D08A40) has its own, and so does the Boot (slot 0, D08A57).
        import json
        weapons = {w['slot']: w for w in json.loads((UI / 'ammo/ammo.json').read_text())['weapons']}
        self.assertEqual(sorted(weapons), list(range(0, 15)) + [28])
        for slot, w in weapons.items():
            with self.subTest(slot=slot):
                self.assertEqual(bool(w['frames']), slot != 7)
                for f in w['frames']:
                    self.assertTrue((UI / 'ammo' / f).exists() and (UI / 'ammo' / f.replace('-15col', '')).exists(), f)

    def check_hud_cell(self, name, png):
        source = (ROOT / 'src/ttk/gadget_hud.inc').read_text()
        def table(name):
            return [int(v, 16) for v in re.findall(r'0x([0-9a-fA-F]+)u', re.search(name + r'\[\d+\]=\{(.*?)\};', source, re.S).group(1))]
        im = Image.open(UI / 'items' / png)
        self.assertEqual((im.mode, im.size), ('RGBA', (16, 16)))
        palette, texels = [0], []
        for r, g, b, a in im.getdata():
            if not a:
                texels.append(0)
                continue
            self.assertEqual(a, 255)
            colour = (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10 or 0x8000
            self.assertEqual(((r >> 3) << 3 | r >> 5, (g >> 3) << 3 | g >> 5, (b >> 3) << 3 | b >> 5), (r, g, b))
            if colour not in palette:
                palette.append(colour)
            texels.append(palette.index(colour))
        self.assertLessEqual(len(palette), 16)
        self.assertEqual(table(f'k_{name}_clut'), palette + [0] * (16 - len(palette)))
        cell = [sum(texels[y * 16 + half * 8 + i] << 4 * i for i in range(8)) for y in range(16) for half in range(2)]
        self.assertEqual(table(f'k_{name}_cell'), cell)

    def test_switcher_digits_come_from_microfont(self):
        sheet = Image.open(UI / 'fonts/microfont/3x5-Microfont_1D.png').convert('RGBA')
        self.assertTrue((UI / 'fonts/microfont/LICENSE').read_text().count('CC0 1.0 Universal'))
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / 'digits.pack'
            for _ in range(2):
                subprocess.run([sys.executable, str(ROOT / 'tools/local/build_ttk_inv_digits.py'), '--output', str(out)],
                               check=True, capture_output=True)
                first = out.read_bytes() if _ == 0 else first
            data = out.read_bytes()
        self.assertEqual(data, first)
        self.assertEqual(data[:8], b'TTKDIG3\0')
        self.assertEqual(struct.unpack_from('<I', data, 8)[0], 11)
        offset = 12
        for tile, ch in [(3010 + d, str(d)) for d in range(10)] + [(3076, '%')]:
            t, w, h = struct.unpack_from('<HHH', data, offset)
            self.assertEqual((t, w, h), (tile, 3, 5))
            pixels = data[offset + 6:offset + 6 + 60]
            for y in range(5):
                for x in range(3):
                    lit = sheet.getpixel((3 * ord(ch) + x, y))[3] >= 128
                    self.assertEqual(pixels[(y * 3 + x) * 4 + 3] == 255, lit, (ch, x, y))
            offset += 66
        self.assertEqual(offset, len(data))

    def test_item_icons_cover_every_design(self):
        import json
        manifest = json.loads((UI / 'items/items.json').read_text())
        names = {item['name'] for item in manifest['items']}
        expected = {'SUBWAY SECURITY KEY', 'TRANSPORT ROOM ID', 'WAREHOUSE KEY', 'GANTRY KEY', 'VALVE KEY', 'LAB KEY',
                    'VALVE ROOM KEY', 'RED ENERGY CRYSTAL', 'BLUE ENERGY CRYSTAL', 'GREEN ENERGY CRYSTAL', 'SKELETON KEY',
                    'SCRAP OF PAPER', 'OLD NOTE', 'TORN PAPER', 'FAMILY JEWEL', 'FAMILY JEWEL BLUE', 'FAMILY JEWEL GREEN',
                    'FAMILY JEWEL RED', 'STEROIDS', 'MEDKIT',
                    'INVINCIBILITY', 'INVISIBILITY', 'DOUBLE DUKE', 'CHALLENGE ITEM'}  # D08A20 option A
        self.assertEqual(names, expected)
        for item in manifest['items']:
            for key in ('file', 'hud_file'):
                if key in item:
                    im = Image.open(UI / 'items' / item[key])
                    self.assertEqual((im.mode, im.size), ('RGBA', (16, 16)), item[key])
        used = {item[key] for item in manifest['items'] for key in ('file', 'hud_file') if key in item}
        on_disk = {p.name for p in (UI / 'items').glob('*.png')} - {'mark-used.png', 'mark-socket.png'}  # D08A19 tick, D22H3 socket mark: read by the mission pack builder
        self.assertEqual(used, on_disk)

    def test_item_frame_is_rgba_25x23(self):
        im = Image.open(UI / 'item-frame.png')
        self.assertEqual((im.mode, im.size), ('RGBA', (25, 23)))

@unittest.skipUnless(Image, 'Pillow required')
class PcPromptIcons(unittest.TestCase):
    """D19F: assets/ui/prompts is the generator's own drawing, and the game's
    prompt_icons.inc is those PNGs as 4bpp cells and one palette."""

    @classmethod
    def setUpClass(cls):
        sys.path.insert(0, str(ROOT / 'tools/local'))
        import draw_pc_prompt_icons
        cls.gen = draw_pc_prompt_icons

    def test_pngs_are_the_generator_drawing(self):
        # D19F1: the Xbox set too; D19AG: the gamepad list's glyphs, device icons and the Switch Pro set
        drawn = {**self.gen.build('action'), **self.gen.build_xbox(), **self.gen.build_pad(), **self.gen.build_switch()}
        tracked = sorted(p.stem for p in (UI / 'prompts').glob('*.png'))
        self.assertEqual(tracked, sorted(drawn))
        for name, im in drawn.items():
            with Image.open(UI / 'prompts' / f'{name}.png') as png:
                self.assertEqual(list(png.convert('RGBA').getdata()), list(im.getdata()), name)
        self.assertIn('key-f11', drawn)
        for _, name in self.gen.XBOX_CELLS:
            self.gen.indexed(Image.open(UI / 'prompts' / f'{name}.png'), self.gen.XBOX_PALETTE)

    def test_pad_art_fits_its_scratch_cell(self):
        # D19AG: every piece is drawn through Escape's 5-word cell with its own palette
        for name in self.gen.PAD_ART:
            with Image.open(UI / 'prompts' / f'{name}.png') as im:
                self.assertLessEqual(im.height, 16, name)
                self.assertLessEqual((im.width + 3) // 4, 5, name)
                self.assertLessEqual(len(self.gen.own_palette(im)), 16, name)
        self.assertIn((self.gen.PAD_CELL[0], 5), [(x, w) for _, _, x, w in self.gen.PROMPT_CELLS])
        for _, name in self.gen.SWITCH_CELLS:
            self.gen.indexed(Image.open(UI / 'prompts' / f'{name}.png'))

    def test_inc_matches_pngs(self):
        self.assertEqual((ROOT / 'src/ttk/prompt_icons.inc').read_text(), self.gen.inc_text())

    def test_menu_art_pngs_and_block(self):
        # D19F2: sliders and scroll bar, rows 96-107 from x 993, palettes 214-215
        cells = self.gen.menu_cells()
        tracked = sorted(p.stem for p in (UI / 'menu').glob('*.png'))
        self.assertEqual(tracked, sorted(cells))
        for name, tex in cells.items():
            with Image.open(UI / 'menu' / f'{name}.png') as png:
                self.assertEqual(list(png.convert('RGBA').getdata()), list(self.gen.menu_image(tex).getdata()), name)
        spans = sorted((x, x + w, row, row + len(cells[n])) for n, x, row, w in self.gen.MENU_ART)
        for i, a in enumerate(spans):
            self.assertGreaterEqual(a[0], 993)
            self.assertLessEqual(a[1], 1012)
            self.assertLessEqual(a[3], 12)
            for b in spans[i + 1:]:
                self.assertFalse(a[0] < b[1] and b[0] < a[1] and a[2] < b[3] and b[2] < a[3], (a, b))
        self.assertEqual(len(self.gen.MENU_PALETTE), 16)

    def test_cells_fit_the_empty_block(self):
        # rows 54-69, x 995-1019 of the HUD sheet; the D19U2 copy starts at 1020
        cells = sorted((x, x + words) for _, _, x, words in self.gen.PROMPT_CELLS)
        self.assertGreaterEqual(cells[0][0], 995)
        self.assertLessEqual(cells[-1][1], 1020)
        for (a0, a1), (b0, b1) in zip(cells, cells[1:]):
            self.assertLessEqual(a1, b0)
        self.assertEqual(self.gen.PROMPT_CELL_Y, 54)
        self.assertEqual(self.gen.PROMPT_CLUT, (1008, 213))
        self.assertLessEqual(len(self.gen.PALETTE), 16)
        for record, name, x, words in self.gen.PROMPT_CELLS:
            with Image.open(UI / 'prompts' / f'{name}.png') as im:
                self.assertEqual(im.height, 16)
                self.assertLessEqual(im.width, 4 * words)
        self.assertEqual([r for r, *_ in self.gen.PROMPT_CELLS], [4, 5, 6, 7, 11, 12])


@unittest.skipUnless(Image, 'Pillow required')
class MenuCursor(unittest.TestCase):
    """D19Z2: assets/ui/cursor is the approved font dart in Stats red, exactly
    as tools/local/draw_menu_cursors.py draws it, with its cursor.json spec."""

    @classmethod
    def setUpClass(cls):
        sys.path.insert(0, str(ROOT / 'tools/local'))
        import draw_menu_cursors
        cls.images, cls.spec = draw_menu_cursors.assets()

    def test_pngs_are_the_generator_drawing(self):
        tracked = sorted(p.name for p in (UI / 'cursor').glob('*.png'))
        self.assertEqual(tracked, sorted(self.images))
        for name, im in self.images.items():
            with Image.open(UI / 'cursor' / name) as png:
                self.assertEqual(png.size, im.size, name)
                self.assertEqual(list(png.convert('RGBA').getdata()), list(im.getdata()), name)

    def test_spec_matches(self):
        import json
        self.assertEqual(json.loads((UI / 'cursor/cursor.json').read_text()), json.loads(json.dumps(self.spec)))

    def test_hotspot_is_opaque_and_alpha_is_one_bit(self):
        hx, hy = self.spec['hotspot_texels']
        for name, im in self.images.items():
            self.assertEqual(im.getpixel((hx, hy))[3], 255, name)
            self.assertEqual({a for *_, a in im.getdata()} - {0, 255}, set(), name)

    def test_game_include_is_the_pngs(self):
        # D19Z3: the game draws src/ttk/menu_cursor_art.inc.
        source = (ROOT / 'src/ttk/menu_cursor_art.inc').read_text()
        import draw_menu_cursors
        self.assertEqual(source, draw_menu_cursors.include(self.images, self.spec))
        w, h = self.spec['size_texels']
        for st in ('normal', 'hover', 'press'):
            table = re.search(rf'k_cursor_{st}\[{w * h}\]=\{{(.*?)\}};', source, re.S).group(1)
            compiled = [int(v, 16) for v in re.findall(r'0x([0-9a-f]{8})u', table)]
            with Image.open(UI / f'cursor/font-dart-{st}.png') as png:
                expected = [((a << 24) | (r << 16) | (g << 8) | b) if a else 0 for r, g, b, a in png.convert('RGBA').getdata()]
            self.assertEqual(compiled, expected, st)


if __name__ == '__main__':
    unittest.main()


@unittest.skipUnless(Image, 'Pillow required')
class AutomapDukeArt(unittest.TestCase):
    """D70 / D70B: Duke's top-down sprite on the level map, one four-frame sheet
    per costume (pre-rendered from his models by render_automap_duke.py), and
    each level's costume; the game draws exactly the PNGs and costumes.json
    (src/ttk/automap_duke_art.inc)."""

    @classmethod
    def setUpClass(cls):
        sys.path.insert(0, str(ROOT / 'tools/local'))
        import render_automap_duke
        cls.tool = render_automap_duke
        cls.sheets, cls.table = render_automap_duke.load()

    def test_include_matches_pngs(self):
        self.assertEqual((ROOT / 'src/ttk/automap_duke_art.inc').read_text(), self.tool.inc_text(self.sheets, self.table))

    def test_frames_are_square_and_framed(self):
        for frames in self.sheets.values():
            for im in frames:
                self.assertEqual(im.size, (self.tool.SIZE, self.tool.SIZE))
                # a clear border: a turned sprite is never clipped, the halo never cut
                for corner in ((0, 0), (self.tool.SIZE - 1, self.tool.SIZE - 1)):
                    self.assertEqual(im.getpixel(corner)[3], 0)

    def test_walk_frames_differ(self):
        for frames in self.sheets.values():
            self.assertNotEqual(frames[0].tobytes(), frames[1].tobytes())
            self.assertNotEqual(frames[1].tobytes(), frames[3].tobytes())

    def test_every_level_has_a_known_costume(self):
        names = [n for n, _ in self.tool.COSTUMES]
        self.assertEqual(len(self.table), self.tool.LEVELS)
        self.assertTrue(set(self.table) <= set(names))
        # the eras of note 560: Old West, medieval, Roman, Modern 4's Commando
        self.assertEqual([self.table[i] for i in (1, 6, 10, 13)], ['oldwest', 'medieval', 'roman', 'commando'])
