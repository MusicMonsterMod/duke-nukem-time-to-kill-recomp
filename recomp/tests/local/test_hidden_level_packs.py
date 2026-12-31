"""D61B: the hidden levels' sound and look packs (synthetic banks; disc runs skip in CI)."""
import struct, subprocess, sys, tempfile, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
IMAGE = ROOT / 'disc/time-to-kill.bin'
sys.path.insert(0, str(ROOT / 'tools/local'))
import build_ttk_sound as snd  # noqa: E402
try:
    import build_ttk_look as look  # noqa: E402
except ImportError:   # Pillow
    look = None


def bank(groups, samples, used=None):
    """A synthetic SND.DAT: groups {g: [entry bytes]}, samples [bytes] (index k = sample k)."""
    counts = [len(groups.get(g, [])) for g in range(snd.GROUPS)]
    body, ptrs, at = b'', [], snd.ENTRIES
    for g in range(snd.GROUPS):
        ptrs.append(0x400000 + at)
        for e in groups.get(g, []):
            body += e
            at += 16
    table_size = snd.ENTRIES + len(body)
    sizes = [0] + [len(s) // 8 for s in samples] + [0] * (255 - len(samples))
    vh = bytearray(0x800)
    vh[:4] = b'pBAV'
    struct.pack_into('<H', vh, 0x16, len(samples) if used is None else used)
    vh[-0x200:] = struct.pack('<256H', *sizes)
    vb = b''.join(samples if used is None else samples[:used])
    head = struct.pack('<III', table_size, len(vh), len(vb))
    head += b''.join(struct.pack('<II', c, p) for c, p in zip(counts, ptrs))
    return snd.Bank(head + body + bytes(vh) + vb)


def entry(k, disabled=False):
    return bytes([k >> 4, k & 15, 10, 0, 0x80 if disabled else 6, 0x40, 0x46, 0x34]) + bytes(8)


class SoundPatch(unittest.TestCase):
    def test_missing_gadget_group_and_disabled_ids(self):
        s = [bytes([i]) * 16 for i in range(6)]
        donor = bank({0: [entry(0)], 1: [entry(1), entry(2)], 28: [entry(3), entry(4, True), entry(5)]}, s)
        hidden = bank({0: [entry(0)], 1: [entry(1, True), entry(1)]}, s[:2])
        entries, samples = snd.patch(hidden, donor)
        ids = [i for i, _ in entries]
        # the menu group, the disabled id 0x1000, the whole gadget group; not 0x1001 (own variant)
        self.assertEqual(ids, [0x0, 0x1000, 0x1c000, 0x1c001, 0x1c002])
        # each donor sample once, at the next free index
        self.assertEqual([k for k, _ in samples], [2, 3, 4, 5])
        by_id = dict(entries)
        self.assertEqual(snd.index(by_id[0x1c000]), 4)        # donor sample 3 -> new index 4
        self.assertTrue(snd.disabled(by_id[0x1c001]))          # a disabled donor entry stays disabled
        self.assertEqual(dict(samples)[4], s[3])

    def test_challenge_stage_gets_the_gadget_group_alone(self):
        # D08S1: every gadget entry disabled; the menu group and other disabled ids stay as shipped.
        s = [bytes([i]) * 16 for i in range(6)]
        donor = bank({0: [entry(0)], 1: [entry(1)], 28: [entry(3), entry(5)]}, s)
        stage = bank({0: [entry(1)], 1: [entry(1, True)], 28: [entry(0, True), entry(0, True)]}, s[:2])
        entries, samples = snd.patch(stage, donor, True)
        self.assertEqual([i for i, _ in entries], [0x1c000, 0x1c001])
        self.assertFalse(any(snd.disabled(e) for _, e in entries))
        self.assertEqual(samples, [(2, s[3]), (3, s[5])])
        self.assertEqual(snd.STAGES, {21: 0, 22: 1, 24: 5, 25: 10})

    def test_stale_sizes_past_the_sample_count(self):
        s = [bytes([i]) * 16 for i in range(3)]
        b = bank({0: [entry(0)]}, s, used=2)   # the VB holds 2 samples, the size table 3
        self.assertEqual(b.used, 2)


@unittest.skipUnless(look, 'Pillow required')
class CartSkull(unittest.TestCase):
    """D17CM: the skull's painting and tiles (no disc)."""

    def test_the_painting_fills_every_tile_but_the_side(self):
        px, palette = look.skull_sheet('cart-skull.png')
        self.assertEqual(len(set(palette[1:])), 15)
        for name, (sx, w, h, _) in look.SKULL_TILES.items():
            tile = [px[y * 128 + sx + x] for y in range(h) for x in range(w)]
            self.assertEqual(any(tile) if name == 'side' else not all(tile), False, name)   # the side view comes from the disc

    def test_faces_stay_inside_their_tiles_on_one_page(self):
        self.assertEqual(len(look.SKULL_FACES), 38)
        uvs = look.skull_uvs([[(0, 0), (31, 31), (17, 17), (15, 2)]] * 38)
        for i, tile in enumerate(look.SKULL_FACES):
            _, w, h, (x, y) = look.SKULL_TILES[tile]
            self.assertEqual(look.page5(x, y), 28)
            for uv in uvs[i]:
                self.assertTrue(0 <= (uv & 255) - x % 64 * 4 < w and 0 <= (uv >> 8) - y % 256 < h)

    def test_only_the_background_is_filled(self):
        k, p, d = (0, 0, 0), (200, 200, 200), (8, 8, 8)
        out = look.fill_background([k, k, k, k, k,  k, p, p, p, k,  k, p, d, p, k,  k, p, p, p, k,  k, k, k, k, k], 5, 5)
        self.assertEqual(out[12], d)   # an eye socket stays dark
        self.assertEqual([c for i, c in enumerate(out) if i != 12], [p] * 24)


@unittest.skipUnless(IMAGE.exists(), 'prepared owned disc required')
class DiscPacks(unittest.TestCase):
    def test_build(self):
        with tempfile.TemporaryDirectory() as tmp:
            for tool, magic in (('build_ttk_sound.py', b'TTKSND1\0'), ('build_ttk_look.py', b'TTKLOOK2')):
                out = Path(tmp) / tool
                subprocess.run([sys.executable, str(ROOT / 'tools/local' / tool), '--image', str(IMAGE),
                                '--output', str(out)], check=True, capture_output=True)
                self.assertEqual(out.read_bytes()[:8], magic)
            # D08A51: the gold Holy Hand Grenade pickup (model 1129) where it loads untextured.
            b = (Path(tmp) / 'build_ttk_look.py').read_bytes()
            import struct
            o, models = 16, {}
            for _ in range(struct.unpack_from('<I', b, 12)[0]):
                level, fixes, uploads = struct.unpack_from('<III', b, o); o += 12
                for _ in range(fixes):
                    model, verts, total, clut, page, du, dv, mode, n = struct.unpack_from('<HHHHBBBBI', b, o); o += 16
                    models.setdefault(level, []).append((model, verts, total, n))
                    o += 2 * n + (8 * n if mode == 2 else 0)
                for _ in range(uploads):
                    x, y, w, h = struct.unpack_from('<4H', b, o); o += 8 + 2 * w * h
            self.assertEqual(o, len(b))
            # D17CM: all 38 faces of the object in TIME TO KILL's shopping cart.
            self.assertEqual(models[0], [(518, 32, 38, 38)])
            for level in (9, 13, 14, 30):
                self.assertIn((1129, 35, 23, 15), models[level])
                self.assertIn((1129, 35, 23, 8), models[level])
            # D63A2: the challenge stages' weapons (the RPG 124, the Crossbow 117 and
            # models 116, 125, 167, 195, 974), textured from three campaign blocks.
            for level in (21, 22, 25, 26):
                got = {m for m, *_ in models[level]}
                self.assertEqual(got, {116, 117, 124, 125, 167, 195, 974})
                self.assertIn((124, 60, 73, 0), models[level])   # every untextured face (mode 1)
                self.assertIn((116, 52, 67, 12), models[level])
                self.assertIn((116, 52, 67, 2), models[level])
            self.assertEqual({m for m, *_ in models[23]}, {116, 117, 125})
            self.assertNotIn(24, models)
            # D08A51: TIME TO KILL (0) never loads the pickup; ttk-hhg.pack carries it.
            out = Path(tmp) / 'hhg.pack'
            subprocess.run([sys.executable, str(ROOT / 'tools/local/build_ttk_hhg.py'), '--image', str(IMAGE),
                            '--output', str(out)], check=True, capture_output=True)
            b = out.read_bytes()
            self.assertEqual(b[:8], b'TTKHHG01')
            level, nv, words, uploads = struct.unpack_from('<IHHI', b, 16)
            self.assertEqual((level, nv, uploads), (0, 35, 4))
            faces = struct.unpack_from(f'<{words}I', b, 28 + 8 * nv)
            self.assertEqual(faces[-1] & 0xffff, 0xff)
            self.assertEqual(faces[2] >> 16, (122 << 6) | 784 // 16)   # the first face (after the group header): the placed CLUT


if __name__ == '__main__':
    unittest.main()
