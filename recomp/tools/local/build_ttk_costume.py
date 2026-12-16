#!/usr/bin/env python3
"""D18E: build the challenge stage costume pack from the owned disc.

The challenge stages (levels 21-26) load the modern Duke (hierarchy 1 of their
own groups). Three of them belong to an era whose campaign levels dress Duke
for it: the cowboy (Old West, group 1), the knight (medieval, group 6) and the
Roman (group 10). This pack carries, per era, Duke's 19 meshes from that
group's model file and the texels and palettes they sample.

Source (owned USA SLUS-00583 disc, read only): /Dn/DBnn/DBnnHIE.BIN (the
hierarchy table: 256 offsets; a hierarchy is a 0x44-byte header and 0x28-byte
joint records, +0x24 the joint's model id, the ROT joint id from the header's
+0x24 map), DBnnMOD.BIN (2048 offsets counted from the table's end, then the
meshes; a mesh's +8, +0x10 and +0x14 fields are offsets from the mesh) and
DBnnA.RAW / DBnnB.RAW (VRAM (512,0) 448x256 and (512,256) 512x256, note 184).

The era Duke's faces are GT3 (0x24) and GT4 (0x2c) records (16 bytes: corner
indices, u0 v0 clut, u1 v1 tpage, u2 v2 [u3 v3]) on 4-bit pages 43-46
(VRAM x 704-959, y 0-255). Their texels and palettes go to the title's second
texture bank (src/ttk/sky_borrow.cpp ttk_foreign_vram), where the copies are
drawn from: the texel block each era uses on each page (its UV bounds plus one
halfword of the page round it, for filtering) is placed in a free page column
at x 0-191, y 256-511 (three 4-bit pages; x 192-255 is D17CE2's city
skyline),
and each palette at x 256-447, y 160-255 (between D53's camera feeds and the
key card palettes). Each face's page, palette and UVs are rewritten onto the
moved block: page x and y, v shifted by the block's move, u by four texels a
halfword. The semi-transparency and depth bits are kept.

Output: a TTKCOS1 pack (little endian): magic, version 1, era count; each era
as its group, mesh count, then per mesh the ROT joint id, byte size and the
mesh bytes (relative offsets kept, faces rewritten); then the bank rectangles:
count, then x, y, w, h (u16) and w*h VRAM words each. Retail-derived: build
output only, never committed. Loaded by src/ttk/challenge_era.cpp. See
documentation/652-d18e-challenge-stage-eras.md.
"""
import argparse, struct, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from disc_lab import Disc  # noqa: E402

ROOT = HERE.parents[1]
ERAS = (1, 6, 10)            # cowboy, medieval, Roman
TABLE = 2048 * 4
RECORD_SIZE = {0x20: 8, 0x28: 8, 0x30: 12, 0x38: 12, 0x24: 16, 0x2c: 16, 0x34: 20, 0x3c: 20}
DUKE = 1                     # hierarchy
TEXEL_COLUMNS = (0, 64, 128)   # bank page columns, rows 256-511 (192: the city skyline)
CLUT_AREA = (256, 160, 448, 256)    # x0, y0, x1, y1


def group_files(entries, disc, group):
    out = {}
    for key in ('HIE.BIN', 'MOD.BIN', 'A.RAW', 'B.RAW'):
        name = f'/DB{group:02d}/DB{group:02d}{key};1'
        hits = [e for p, e in entries.items() if p.startswith('/D') and p.endswith(name) and p.index(name) <= 3]
        if len(hits) != 1:
            raise SystemExit(f'DB{group:02d}{key} not found on the disc')
        out[key] = disc.read(hits[0]['lba'], hits[0]['size'])
    if len(out['A.RAW']) != 448 * 256 * 2 or len(out['B.RAW']) != 512 * 256 * 2:
        raise SystemExit(f'group {group}: unexpected VRAM image sizes')
    return out


def duke_joints(hie):
    offset = struct.unpack_from('<I', hie, 4 * DUKE)[0]
    count = hie[offset]
    rot_of = {record: rot for rot, record in enumerate(hie[offset + 0x24:offset + 0x44]) if record != 0xff}
    joints = []
    for r in range(count):
        model = struct.unpack_from('<I', hie, offset + 0x44 + 0x28 * r + 0x24)[0]
        joints.append((rot_of[r], model))
    if count != 19 or len({rot for rot, _ in joints}) != 19:
        raise SystemExit('Duke hierarchy: unexpected joints')
    return joints


def mesh_bytes(mod, ident):
    offset = struct.unpack_from('<I', mod, 4 * ident)[0]
    if offset == 0xffffffff or offset + TABLE + 0x18 > len(mod):
        raise SystemExit(f'model {ident} missing from the model file')
    offset += TABLE
    vertices, polygons = (struct.unpack_from('<I', mod, offset + k)[0] for k in (0x10, 0x14))
    if not mod[offset + 6] or not 0x18 <= vertices < polygons:
        raise SystemExit(f'model {ident}: unexpected layout')
    cursor = offset + polygons
    while True:
        header = struct.unpack_from('<I', mod, cursor)[0]
        cursor += 4
        kind, n = header & 0xffff, header >> 16
        if kind == 0xff:
            break
        if kind not in RECORD_SIZE or not n:
            raise SystemExit(f'model {ident}: unknown polygon group {header:#x}')
        cursor += n * RECORD_SIZE[kind]
    return bytearray(mod[offset:cursor])


def faces(blob):
    """(offset, corner count) of each textured face record in a mesh."""
    cursor = struct.unpack_from('<I', blob, 0x14)[0]
    while True:
        header = struct.unpack_from('<I', blob, cursor)[0]
        cursor += 4
        kind, n = header & 0xffff, header >> 16
        if kind == 0xff:
            return
        for i in range(n):
            if kind in (0x24, 0x2c):
                yield cursor + i * 16, 4 if kind == 0x2c else 3
        cursor += n * RECORD_SIZE[kind]


UV_AT = (4, 8, 12, 14)


def vram_of(files):
    vram = [[0] * 1024 for _ in range(512)]
    a, b = files['A.RAW'], files['B.RAW']
    for y in range(256):
        vram[y][512:960] = struct.unpack_from('<448H', a, y * 896)
        vram[256 + y][512:1024] = struct.unpack_from('<512H', b, y * 1024)
    return vram


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--image', default=str(ROOT / 'disc/time-to-kill.bin'), help='prepared MODE2/2352 image')
    ap.add_argument('--output', default=str(ROOT / 'build-local/ttk-costume.pack'))
    args = ap.parse_args()

    disc = Disc(args.image)
    try:
        entries = {f['path']: f for f in disc.files()}
        groups = {g: group_files(entries, disc, g) for g in ERAS}
    finally:
        disc.close()

    eras, blocks, cluts = {}, [], []
    for g in ERAS:
        files = groups[g]
        meshes = [(rot, mesh_bytes(files['MOD.BIN'], model)) for rot, model in duke_joints(files['HIE.BIN'])]
        eras[g] = meshes
        used = {}
        for _, blob in meshes:
            for at, k in faces(blob):
                tpage = struct.unpack_from('<H', blob, at + 10)[0]
                if (tpage >> 7) & 3:
                    raise SystemExit(f'group {g}: a face not on a 4-bit page')
                page = tpage & 0x1f
                us = [blob[at + UV_AT[c]] for c in range(k)]
                vs = [blob[at + UV_AT[c] + 1] for c in range(k)]
                box = used.setdefault(page, [255, 255, 0, 0])
                box[0], box[1] = min(box[0], *us), min(box[1], *vs)
                box[2], box[3] = max(box[2], *us), max(box[3], *vs)
                clut = struct.unpack_from('<H', blob, at + 6)[0]
                if (g, clut) not in cluts:
                    cluts.append((g, clut))
        for page, (u0, v0, u1, v1) in used.items():
            # Halfwords of the page, one more each side for filtering.
            x0, x1 = max(0, u0 // 4 - 1), min(63, u1 // 4 + 1)
            y0, y1 = max(0, v0 - 1), min(255, v1 + 1)
            blocks.append(dict(group=g, page=page, x0=x0, y0=y0, w=x1 - x0 + 1, h=y1 - y0 + 1))

    # Texel blocks: tallest first, first fit in the free page columns.
    placed = {c: [] for c in TEXEL_COLUMNS}

    def free(c, x, y, w, h):
        return all(x + w <= px or px + pw <= x or y + h <= py or py + ph <= y for px, py, pw, ph in placed[c])
    for b in sorted(blocks, key=lambda b: (-b['h'], -b['w'])):
        spot = next(((c, x, y) for c in TEXEL_COLUMNS for y in range(0, 257 - b['h'])
                     for x in range(0, 65 - b['w']) if free(c, x, y, b['w'], b['h'])), None)
        if spot is None:
            raise SystemExit('the costume texels do not fit the bank')
        c, x, y = spot
        placed[c].append((x, y, b['w'], b['h']))
        b.update(column=c, nx=x, ny=y)
    clut_at = {}
    per_row = (CLUT_AREA[2] - CLUT_AREA[0]) // 16
    if len(cluts) > per_row * (CLUT_AREA[3] - CLUT_AREA[1]):
        raise SystemExit('the costume palettes do not fit the bank')
    for i, key in enumerate(cluts):
        clut_at[key] = (CLUT_AREA[0] + 16 * (i % per_row), CLUT_AREA[1] + i // per_row)

    # Rewrite the faces onto the moved blocks.
    by_page = {(b['group'], b['page']): b for b in blocks}
    for g, meshes in eras.items():
        for _, blob in meshes:
            for at, k in faces(blob):
                tpage = struct.unpack_from('<H', blob, at + 10)[0]
                b = by_page[(g, tpage & 0x1f)]
                for c in range(k):
                    u, v = blob[at + UV_AT[c]], blob[at + UV_AT[c] + 1]
                    nu, nv = u + 4 * (b['nx'] - b['x0']), v + (b['ny'] - b['y0'])
                    if not (0 <= nu <= 255 and 0 <= nv <= 255):
                        raise SystemExit('a moved UV left its page')
                    blob[at + UV_AT[c]], blob[at + UV_AT[c] + 1] = nu, nv
                struct.pack_into('<H', blob, at + 10, (tpage & ~0x1f) | (b['column'] // 64) | 0x10)
                cx, cy = clut_at[(g, struct.unpack_from('<H', blob, at + 6)[0])]
                struct.pack_into('<H', blob, at + 6, (cy << 6) | (cx >> 4))

    out = bytearray(b'TTKCOS1\0')
    out += struct.pack('<II', 1, len(ERAS))
    for g in ERAS:
        out += struct.pack('<II', g, len(eras[g]))
        for rot, blob in eras[g]:
            out += struct.pack('<II', rot, len(blob)) + blob
    vram = {g: vram_of(groups[g]) for g in ERAS}
    rects = []
    for b in blocks:
        px, py = (b['page'] & 0xf) * 64, ((b['page'] >> 4) & 1) * 256
        words = [vram[b['group']][py + b['y0'] + j][px + b['x0'] + i] for j in range(b['h']) for i in range(b['w'])]
        rects.append((b['column'] + b['nx'], 256 + b['ny'], b['w'], b['h'], words))
    for (g, clut), (x, y) in clut_at.items():
        sx, sy = (clut & 0x3f) * 16, clut >> 6
        rects.append((x, y, 16, 1, vram[g][sy][sx:sx + 16]))
    out += struct.pack('<I', len(rects))
    for x, y, w, h, words in rects:
        out += struct.pack('<4H', x, y, w, h) + struct.pack(f'<{w * h}H', *words)
    Path(args.output).write_bytes(out)
    print(f'{args.output}: {len(eras)} eras, {sum(len(m) for m in eras.values())} meshes, '
          f'{len(blocks)} texel blocks, {len(cluts)} palettes, {len(out)} bytes')


if __name__ == '__main__':
    main()
