"""D17BR level geometry survey (tools/local/level_geometry_survey.py) on
synthetic data: vertex decoding, face classification and roof detection.
No game, no retail data."""
import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/local'))
import level_geometry_survey as gs  # noqa: E402


def roof_room(left, right, crown=0, pitch=512, rows=2, ridge_y=-4096):
    """A room whose roof falls `left` cells to -x and `right` cells to +x
    from a ridge (or a flat crown `crown` cells wide), `rows` cells long in z.
    Faces are GT4 records over one piece (corners in 2x2 order)."""
    org = [0, ridge_y, 0]
    width = left + crown + right
    verts, faces = [], []

    def vid(p):
        verts.append(dict(pos=list(p), grid=(0, 0, 0), top=0, rgb=0x808080, w1top=0))
        return len(verts) - 1

    ridge_lo = left * gs.CELL
    ridge_hi = ridge_lo + crown * gs.CELL
    for z in range(rows):
        z0, z1 = z * gs.CELL, (z + 1) * gs.CELL
        for k in range(left):          # high edge at ridge_lo - k cells
            xh, xl = ridge_lo - k * gs.CELL, ridge_lo - (k + 1) * gs.CELL
            yh, yl = ridge_y + k * pitch, ridge_y + (k + 1) * pitch
            ids = [vid((xh, yh, z0)), vid((xl, yl, z0)), vid((xh, yh, z1)), vid((xl, yl, z1))]
            faces.append(dict(type=gs.GT4, idx=ids, tex=1, flags=0, spare=None))
        for k in range(crown):
            x0, x1 = ridge_lo + k * gs.CELL, ridge_lo + (k + 1) * gs.CELL
            ids = [vid((x0, ridge_y, z0)), vid((x1, ridge_y, z0)), vid((x0, ridge_y, z1)), vid((x1, ridge_y, z1))]
            faces.append(dict(type=gs.GT4, idx=ids, tex=1, flags=0, spare=None))
        for k in range(right):
            xh, xl = ridge_hi + k * gs.CELL, ridge_hi + (k + 1) * gs.CELL
            yh, yl = ridge_y + k * pitch, ridge_y + (k + 1) * pitch
            ids = [vid((xh, yh, z0)), vid((xl, yl, z0)), vid((xh, yh, z1)), vid((xl, yl, z1))]
            faces.append(dict(type=gs.GT4, idx=ids, tex=1, flags=0, spare=None))
    room = dict(index=7, org=org, pieces=[dict(verts=verts, faces=faces)])
    size = [width * gs.CELL, 8192, rows * gs.CELL]
    return room, size


class VertexDecode(unittest.TestCase):
    def test_grid_bytes(self):
        rel, grid = gs.decode_vertex(0x00030201 | 0x10 << 24)
        self.assertEqual(rel, (1024, 256, 3072))
        self.assertEqual(grid, (1, 2, 3))

    def test_x_byte_32_wraps_negative(self):
        rel, _grid = gs.decode_vertex(0x20)
        self.assertEqual(rel[0], -32768)

    def test_y_never_wraps(self):
        rel, _grid = gs.decode_vertex(0xFF << 8)
        self.assertEqual(rel[1], 32640)


class Classify(unittest.TestCase):
    def test_kinds(self):
        flat = [(0, 0, 0), (1024, 0, 0), (1024, 0, 1024), (0, 0, 1024)]
        wall = [(0, 0, 0), (1024, 0, 0), (1024, 1024, 0), (0, 1024, 0)]
        diag = [(0, 0, 0), (1024, 0, 1024), (1024, 1024, 1024), (0, 1024, 0)]
        slope = [(0, 0, 0), (1024, 512, 0), (1024, 512, 1024), (0, 0, 1024)]
        self.assertEqual(gs.classify(flat)[0], 'flat')
        self.assertEqual(gs.classify(wall)[:2], ('wall', 'z'))
        self.assertEqual(gs.classify(diag)[:2], ('wall', 'diagonal'))
        self.assertEqual(gs.classify(slope), ('slope', 'x', 512))


class Roofs(unittest.TestCase):
    def test_off_center_gable(self):
        room, size = roof_room(4, 5)
        g = [x for x in gs.find_gables(room, size) if x['crown'] == 0]
        self.assertEqual(len(g), 1)
        self.assertEqual(g[0]['cells'], [4, 5])
        self.assertEqual(g[0]['rises'], [512, 512])
        self.assertEqual(g[0]['eaves'], [-4096 + 4 * 512, -4096 + 5 * 512])

    def test_flat_crown(self):
        room, size = roof_room(4, 4, crown=1)
        g = [x for x in gs.find_gables(room, size) if x['crown']]
        self.assertEqual(len(g), 1)
        self.assertEqual((g[0]['crown'], g[0]['cells']), (1, [4, 4]))
        self.assertEqual(g[0]['ridge_from_room'], [4, 4])


if __name__ == '__main__':
    unittest.main()
