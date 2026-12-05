#!/usr/bin/env python3
"""D17BR level geometry survey: measure the world grid, the room and
world-piece format and the level-design conventions of every level.

Reads the atlas RAM dumps (`research/atlas/raw/levelNN.ram`, made by
`atlas.py capture`) and, when the owned disc is present, the level files
(`LEVELxx.BIN`) to tell file fields from fields the game fills in at load.
Writes `research/level-geometry/` (local: it is derived from retail data):
`survey.json` (every statistic), `levelNN.json` (per room) and `summary.md`.

Pure reading: no game, no saves, no cards. See
documentation/617-d17br-level-geometry-guide.md for what the numbers mean.

    python3 recomp/tools/local/level_geometry_survey.py            # all dumps
    python3 recomp/tools/local/level_geometry_survey.py 10 3       # some levels
    python3 recomp/tools/local/level_geometry_survey.py --no-disc
"""
import argparse
import json
import math
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from level_atlas import Ram, ROOMS, ROOM_COUNT, ROOM_SIZE, LEVEL_INDEX, string_table, level_name  # noqa: E402

WORKSPACE = HERE.parents[2]
RAW = WORKSPACE / 'research/atlas/raw'
OUT = WORKSPACE / 'research/level-geometry'
TEXTURES = 0x800D67A8 + 0x58          # the level's texture entry table (12 bytes an entry)
CELL, STEP = 1024, 128                # x/z grid and height grid
GT3, GT4, END = 0x60, 0x61, 0xFF
RING4 = (0, 1, 3, 2)                  # a GT4's corners around the face
CAMPAIGN = [0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12]
BOSSES = [27, 28, 29]
CHALLENGE = [21, 22, 23, 24, 25, 26]
HIDDEN = [4, 13, 14, 30, 31]
ARENAS = [15, 16, 17, 18, 19, 20]


def s16(x):
    return x - 0x10000 if x >= 0x8000 else x


def decode_vertex(w0):
    """Grid bytes of a vertex word -> room-relative offsets (as the game and
    sky_borrow.cpp decode them: x/z << 10, y << 7, wrapped to 16 bits)."""
    bx, by, bz = w0 & 0xFF, (w0 >> 8) & 0xFF, (w0 >> 16) & 0xFF
    return (s16((bx << 10) & 0xFFFF), s16((by << 7) & 0xFFFF), s16((bz << 10) & 0xFFFF)), (bx, by, bz)


def texture_entry(r, table, k):
    a = table + 12 * (k & 0xFFFF)
    if not r.ok(a, 12):
        return None
    b = r.m[a - 0x80000000:a - 0x80000000 + 12]
    uv = [(b[0], b[1]), (b[4], b[5]), (b[8], b[9]), (b[10], b[11])]
    clut = b[2] | b[3] << 8
    tpage = b[6] | b[7] << 8
    return dict(uv=uv, clut=clut, tpage=tpage)


def tpage_info(tp):
    return dict(x=(tp & 0xF) * 64, y=((tp >> 4) & 1) * 256, abr=(tp >> 5) & 3, depth=(4, 8, 16, 16)[(tp >> 7) & 3])


def newell(poly):
    nx = ny = nz = 0.0
    for i in range(len(poly)):
        x1, y1, z1 = poly[i]
        x2, y2, z2 = poly[(i + 1) % len(poly)]
        nx += (y1 - y2) * (z1 + z2)
        ny += (z1 - z2) * (x1 + x2)
        nz += (x1 - x2) * (y1 + y2)
    ln = math.sqrt(nx * nx + ny * ny + nz * nz)
    return (nx / ln, ny / ln, nz / ln, ln / 2) if ln else (0.0, 0.0, 0.0, 0.0)


def planar(poly):
    if len(poly) < 4:
        return True
    a, b, c, d = poly
    u = [b[i] - a[i] for i in range(3)]
    v = [c[i] - a[i] for i in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    ln = math.sqrt(sum(x * x for x in n)) or 1
    return abs(sum(n[i] * (d[i] - a[i]) for i in range(3))) / ln < 1


def classify(poly):
    nx, ny, nz, area = newell(poly)
    if area < 1:
        return 'degenerate', None, None
    if abs(ny) > 0.999:
        return 'flat', None, None
    if abs(ny) < 0.001:
        axis = 'x' if abs(nx) > 0.999 else 'z' if abs(nz) > 0.999 else 'diagonal'
        return 'wall', axis, None
    rise = round(CELL * math.sqrt(nx * nx + nz * nz) / abs(ny))     # height change per 1024 across
    axis = 'x' if abs(nz) < 0.001 else 'z' if abs(nx) < 0.001 else 'both'
    return 'slope', axis, rise


def read_rooms(r):
    """Every room record, piece, vertex and face, raw and decoded."""
    table, count = r.w(ROOMS), r.w(ROOM_COUNT)
    textab = r.w(TEXTURES)
    rooms = []
    for k in range(count):
        a = table + ROOM_SIZE * k
        rec = r.m[a - 0x80000000:a - 0x80000000 + ROOM_SIZE]
        org = list(struct.unpack_from('<3i', rec, 0))
        room = dict(index=k, addr=a, org=org, copy=list(struct.unpack_from('<3i', rec, 0x10)),
                    max=list(struct.unpack_from('<3i', rec, 0x20)), flags=struct.unpack_from('<I', rec, 0xC)[0],
                    portal_count=rec[0x30], byte31=rec[0x31], piece_count=rec[0x32], byte33=rec[0x33],
                    zone=struct.unpack_from('<I', rec, 0x34)[0], tail=struct.unpack_from('<I', rec, 0x54)[0],
                    raw=rec.hex(), pieces=[], portals=[])
        pl = r.w(a + 0x38)
        for p in range(rec[0x30] if r.ok(pl, 36 * rec[0x30]) else 0):
            q = pl + 36 * p
            corners = [[org[c] + r.sh(q + 8 * j + 2 * c) for c in range(3)] for j in range(4)]
            room['portals'].append(dict(to=r.sh(q + 14), flags=r.sh(q + 6), corners=corners,
                                        raw=r.m[q - 0x80000000:q - 0x80000000 + 36].hex()))
        lst = r.w(a + 0x40)
        for i in range(rec[0x32]):
            piece = r.w(lst + 4 * i)
            if not r.ok(piece, 0x1C) or piece > 0x801F0000:
                continue
            count_v = r.h(piece + 0x14)
            if not count_v or count_v > 256 or not r.ok(piece + 0x1C, 8 * count_v):
                continue
            hdr = r.m[piece - 0x80000000:piece - 0x80000000 + 0x1C]
            verts = []
            for j in range(count_v):
                w0, w1 = r.w(piece + 0x1C + 8 * j), r.w(piece + 0x20 + 8 * j)
                rel, grid = decode_vertex(w0)
                verts.append(dict(pos=[org[0] + rel[0], org[1] + rel[1], org[2] + rel[2]], grid=grid,
                                  top=w0 >> 24, rgb=w1 & 0xFFFFFF, w1top=w1 >> 24))
            faces = []
            groups = []
            cur = piece + r.w(piece + 0x18)
            for _ in range(257):
                hd = r.w(cur)
                cur += 4
                t, m = hd & 0xFFFF, hd >> 16
                if t == END or t not in (GT3, GT4) or not m or m > 4096 or not r.ok(cur, 8 * m):
                    groups.append(('end', hd))
                    break
                groups.append((t, m))
                for _k in range(m):
                    word, tex, fl = r.w(cur), r.sh(cur + 4), r.h(cur + 6)
                    nc = 3 if t == GT3 else 4
                    idx = [(word >> (8 * j)) & 0xFF for j in range(nc)]
                    if max(idx) < count_v:
                        faces.append(dict(addr=cur, type=t, idx=idx, tex=tex, flags=fl,
                                          spare=(word >> 24) & 0xFF if nc == 3 else None))
                    cur += 8
            room['pieces'].append(dict(addr=piece, header=hdr.hex(), verts=verts, faces=faces, groups=groups,
                                       end=cur))
        rooms.append(room)
    return rooms, textab


def file_vs_ram(disc_files, level, r, rooms):
    """Locate LEVELxx.BIN in RAM by the room table and diff it: which bytes the
    game rewrites at load (pointers, counts, vertex top bytes)."""
    if disc_files is None:
        return None
    b = disc_files.get(level)
    if b is None:
        return None
    table = r.w(ROOMS)
    rec = r.m[table - 0x80000000:table - 0x80000000 + 12]
    fo = b.find(rec)
    if fo < 0:
        return dict(found=False)
    base = table - fo
    out = dict(found=True, base=f'{base:08x}', size=len(b), room_table_offset=fo,
               texture_table_offset=r.w(TEXTURES) - base)
    # Room record bytes changed at load.
    changed = Counter()
    for k in range(len(rooms)):
        f = b[fo + 88 * k:fo + 88 * k + 88]
        m = r.m[table - 0x80000000 + 88 * k:][:88]
        for o in range(88):
            if f[o] != m[o]:
                changed[o] += 1
    out['room_bytes_changed'] = {f'{o:#04x}': n for o, n in sorted(changed.items())}
    # Vertex words: which bytes change.
    vb = Counter()
    pieces_in_file = 0
    tops = Counter()
    for rm in rooms:
        for pc in rm['pieces']:
            o = pc['addr'] - base
            if not (0 <= o < len(b)):
                continue
            pieces_in_file += 1
            n = len(pc['verts'])
            for j in range(n):
                f = b[o + 0x1C + 8 * j:o + 0x24 + 8 * j]
                m = r.m[pc['addr'] - 0x80000000 + 0x1C + 8 * j:][:8]
                for q in range(8):
                    if f[q] != m[q]:
                        vb[q] += 1
                if f[3] != m[3]:
                    tops[(f[3], m[3])] += 1
            hf = b[o:o + 0x1C]
            hm = r.m[pc['addr'] - 0x80000000:][:0x1C]
            for q in range(0x1C):
                if hf[q] != hm[q]:
                    vb[f'header+{q:#04x}'] += 1
    out['pieces_in_file'] = pieces_in_file
    out['vertex_bytes_changed'] = {str(k): v for k, v in vb.items()}
    out['vertex_top_byte_file_to_ram'] = [[f'{a:#04x}', f'{c:#04x}', n] for (a, c), n in tops.most_common(24)]
    out['texture_table_same'] = None
    t = r.w(TEXTURES)
    if 0 <= t - base < len(b):
        n = min(len(b) - (t - base), 12 * 2048)
        out['texture_table_same'] = b[t - base:t - base + n] == r.m[t - 0x80000000:t - 0x80000000 + n]
    return out


def survey_level(path, disc_files):
    data = path.read_bytes()
    r = Ram(data)
    level = r.w(LEVEL_INDEX)
    strings = string_table(r)
    name, _sid = level_name(r, strings, level)
    rooms, textab = read_rooms(r)
    st = defaultdict(Counter)
    rows = []
    gables = []
    tex_used = Counter()
    edge_world = Counter()          # unordered world edges across the level, by room set
    edge_rooms = defaultdict(set)
    for rm in rooms:
        org = rm['org']
        st['origin_x_mod_1024'][org[0] % CELL] += 1
        st['origin_z_mod_1024'][org[2] % CELL] += 1
        st['origin_y_mod_128'][org[1] % STEP] += 1
        st['origin_y_mod_1024'][org[1] % CELL] += 1
        st['copy_equals_origin'][rm['copy'] == org] += 1
        st['room_flags'][f"{rm['flags']:#x}"] += 1
        st['portals_per_room'][rm['portal_count']] += 1
        st['pieces_per_room'][rm['piece_count']] += 1
        size = [rm['max'][i] - org[i] for i in range(3)]
        st['box_x_cells'][size[0] / CELL] += 1
        st['box_z_cells'][size[2] / CELL] += 1
        st['box_height'][size[1]] += 1
        st['box_on_grid'][(size[0] % CELL == 0, size[1] % STEP == 0, size[2] % CELL == 0)] += 1
        allv = [v for pc in rm['pieces'] for v in pc['verts']]
        info = dict(room=rm['index'], org=org, box=size, flags=rm['flags'], portals=rm['portal_count'],
                    pieces=rm['piece_count'], verts=len(allv), faces=0, gt3=0, gt4=0, walls=0, flats=0,
                    slopes=0, open_edges=0, t_junctions=0, slope_rises=Counter(), textures=0)
        if allv:
            ext = [[min(v['pos'][i] for v in allv), max(v['pos'][i] for v in allv)] for i in range(3)]
            info['vertex_extent'] = ext
            inside = all(org[i] <= ext[i][0] and ext[i][1] <= rm['max'][i] for i in range(3))
            st['vertices_inside_box'][inside] += 1
            st['box_equals_vertex_extent'][all(ext[i] == [org[i], rm['max'][i]] for i in range(3))] += 1
        for v in allv:
            bx, by, bz = v['grid']
            st['grid_byte_x'][bx] += 1
            st['grid_byte_y'][by] += 1
            st['grid_byte_z'][bz] += 1
            st['vertex_top'][f"{v['top']:#04x}"] += 1
            st['w1_top'][f"{v['w1top']:#04x}"] += 1
            rgb = v['rgb']
            rr, gg, bb = rgb & 0xFF, (rgb >> 8) & 0xFF, rgb >> 16
            st['color_gray'][rr == gg == bb] += 1
            st['color_brightness_16'][(max(rr, gg, bb) // 16) * 16] += 1
            st['color_over_128'][max(rr, gg, bb) > 128] += 1
        room_edges = Counter()
        room_points = set()
        tex_room = set()
        flat_heights = Counter()
        for pc in rm['pieces']:
            st['verts_per_piece'][len(pc['verts'])] += 1
            st['faces_per_piece'][len(pc['faces'])] += 1
            st['piece_header_words'][tuple(struct.unpack_from('<7I', bytes.fromhex(pc['header'])))[:5] == (0,) * 5] += 1
            for g in pc['groups']:
                st['group_kind'][g[0] if g[0] == 'end' else f'{g[0]:#x}'] += 1
            for f in pc['faces']:
                nc = len(f['idx'])
                order = range(3) if nc == 3 else RING4
                poly = [tuple(pc['verts'][f['idx'][j]]['pos']) for j in order]
                cols = [pc['verts'][f['idx'][j]]['rgb'] for j in order]
                info['faces'] += 1
                info['gt3' if nc == 3 else 'gt4'] += 1
                tex_used[f['tex']] += 1
                tex_room.add(f['tex'])
                st['face_flags'][f"{f['flags']:#06x}"] += 1
                if f['spare'] is not None:
                    st['gt3_fourth_byte'][f"{f['spare']:#04x}"] += 1
                st['face_planar'][planar(poly)] += 1
                st['face_color_uniform'][len(set(cols)) == 1] += 1
                kind, axis, rise = classify(poly)
                st['face_kind'][kind] += 1
                xs, ys, zs = [p[0] for p in poly], [p[1] for p in poly], [p[2] for p in poly]
                span = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
                # One texture tile per grid cell: the face lies within one 1024 cell.
                cx = (max(xs) - min(xs)) <= CELL and math.floor((min(xs) - 0) / CELL) == math.floor((max(xs) - 1) / CELL) if max(xs) > min(xs) else True
                cz = (max(zs) - min(zs)) <= CELL and math.floor(min(zs) / CELL) == math.floor((max(zs) - 1) / CELL) if max(zs) > min(zs) else True
                st['face_in_one_cell'][(kind, cx and cz)] += 1
                if kind == 'wall':
                    info['walls'] += 1
                    st['wall_axis'][axis] += 1
                    st['wall_height'][span[1]] += 1
                    st['wall_width'][max(span[0], span[2]) if axis != 'diagonal' else round(math.hypot(span[0], span[2]))] += 1
                    if axis == 'diagonal':
                        st['diagonal_wall_run'][(span[0], span[2])] += 1
                elif kind == 'flat':
                    info['flats'] += 1
                    st['flat_size'][(span[0], span[2])] += 1
                    flat_heights[poly[0][1]] += 1
                elif kind == 'slope':
                    info['slopes'] += 1
                    st['slope_axis'][axis] += 1
                    st['slope_rise_per_cell'][rise] += 1
                    st['slope_rise_on_128'][rise % STEP == 0] += 1
                    info['slope_rises'][rise] += 1
                    st['slope_footprint'][(span[0], span[2])] += 1
                    nx, ny, nz, _a = newell(poly)
                    st['slope_gradient_xz'][tuple(sorted((round(CELL * abs(nx / ny)), round(CELL * abs(nz / ny)))))] += 1
                    upper = (sum(ys) / len(ys) - org[1]) < size[1] / 2 if size[1] else False
                    st['slope_rise_upper_half' if upper else 'slope_rise_lower_half'][rise] += 1
                # Texture entry: corner mapping and texel density.
                te = texture_entry(r, textab, f['tex'])
                if te:
                    uv = te['uv'][:nc]
                    us, vs = [u for u, _ in uv], [v for _, v in uv]
                    tw, th = max(us) - min(us), max(vs) - min(vs)
                    st['tex_rect'][(tw, th)] += 1
                    st['tex_depth'][tpage_info(te['tpage'])['depth']] += 1
                    st['tex_abr'][tpage_info(te['tpage'])['abr']] += 1
                    if nc == 4 and kind in ('wall', 'flat', 'slope'):
                        e01 = math.dist(poly[0], poly[1])
                        u01 = math.dist(uv[0], uv[1])
                        if e01 and u01:
                            st['texels_per_1024'][round(CELL * u01 / e01)] += 1
                    if nc == 4 and kind == 'wall' and span[1] and max(span[0], span[2]) == CELL:
                        # Which texture corner is top-left on a 1024 wall tile?
                        top = min(ys)
                        st['wall_uv0_on_top'][poly[0][1] == top] += 1
                for j in range(nc):
                    p, q = poly[j], poly[(j + 1) % nc]
                    if p == q:
                        continue
                    e = (min(p, q), max(p, q))
                    room_edges[e] += 1
                    edge_world[e] += 1
                    edge_rooms[e].add(rm['index'])
                    room_points.add(p)
        info['textures'] = len(tex_room)
        info['open_edges'] = sum(1 for e, n in room_edges.items() if n == 1)
        info['over_shared_edges'] = sum(1 for e, n in room_edges.items() if n > 2)
        # T-junctions: a corner of the room lying strictly inside another edge.
        tj = 0
        pts_by_line = defaultdict(list)
        for p in room_points:
            pts_by_line[(p[0], p[2])].append(p)
        for (a, b), n in room_edges.items():
            if n != 1:
                continue
            for p in room_points:
                if p in (a, b):
                    continue
                if min(a[0], b[0]) <= p[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= p[1] <= max(a[1], b[1]) and \
                        min(a[2], b[2]) <= p[2] <= max(a[2], b[2]):
                    d = [b[i] - a[i] for i in range(3)]
                    e = [p[i] - a[i] for i in range(3)]
                    cr = (d[1] * e[2] - d[2] * e[1], d[2] * e[0] - d[0] * e[2], d[0] * e[1] - d[1] * e[0])
                    if cr == (0, 0, 0):
                        tj += 1
                        break
        info['t_junctions'] = tj
        info['flat_levels'] = sorted(flat_heights)
        if len(info['flat_levels']) >= 2 and size[1]:
            st['room_flat_spread'][info['flat_levels'][-1] - info['flat_levels'][0]] += 1
        for h in flat_heights:
            st['flat_height_mod_1024'][(h - org[1]) % CELL] += 1
        info['slope_rises'] = dict(info['slope_rises'])
        gables.extend(find_gables(rm, size))
        rows.append(info)
    # Portals.
    pstat = defaultdict(Counter)
    for rm in rooms:
        for p in rm['portals']:
            c = p['corners']
            xs, ys, zs = [q[0] for q in c], [q[1] for q in c], [q[2] for q in c]
            plane = 'x' if len(set(xs)) == 1 else 'z' if len(set(zs)) == 1 else 'y' if len(set(ys)) == 1 else 'other'
            pstat['plane'][plane] += 1
            on = all(q[0] % CELL == 0 and q[2] % CELL == 0 and q[1] % STEP == 0 for q in c)
            pstat['corners_on_world_grid'][on] += 1
            rel = all((q[0] - rm['org'][0]) % CELL == 0 and (q[2] - rm['org'][2]) % CELL == 0 and
                      (q[1] - rm['org'][1]) % STEP == 0 for q in c)
            pstat['corners_on_room_grid'][rel] += 1
            pstat['width_cells'][(max(xs) - min(xs) if plane != 'x' else max(zs) - min(zs)) / CELL] += 1
            pstat['height'][max(ys) - min(ys)] += 1
            pstat['flags'][f"{p['flags']:#x}"] += 1
            to = p['to']
            back = 0 <= to < len(rooms) and any(q['to'] == rm['index'] for q in rooms[to]['portals'])
            pstat['reciprocal'][back] += 1
            if 0 <= to < len(rooms):
                same = 0 <= to < len(rooms) and any(sorted(map(tuple, q['corners'])) == sorted(map(tuple, c))
                                                    for q in rooms[to]['portals'] if q['to'] == rm['index'])
                pstat['same_corners_both_sides'][same] += 1
    # Edges shared between rooms (seams at portals).
    seam = Counter()
    for e, rs in edge_rooms.items():
        seam[len(rs)] += 1
    origins_grid = Counter((rm['org'][0] % CELL == 0 and rm['org'][2] % CELL == 0 and rm['org'][1] % STEP == 0)
                           for rm in rooms)
    used = sorted(tex_used)
    return dict(level=level, name=name, rooms=len(rooms), stats={k: dict(v) for k, v in st.items()},
                portals={k: dict(v) for k, v in pstat.items()}, edges_by_room_count=dict(seam),
                origins_on_grid=dict(origins_grid), texture_entries_used=len(used),
                texture_index_range=[used[0], used[-1]] if used else None,
                faces=sum(x['faces'] for x in rows), gt3=sum(x['gt3'] for x in rows),
                gt4=sum(x['gt4'] for x in rows), verts=sum(x['verts'] for x in rows),
                gables=gables, room_rows=rows, file=file_vs_ram(disc_files, level, r, rooms))


def find_gables(rm, size):
    """Gable roofs (and ridged floors): chains of 1024 faces sloping along one
    axis, one pitch per chain, descending both ways from one ridge line.
    Each side is walked cell by cell from the ridge (a face whose high edge is
    at the ridge, then the face whose high edge is at the first face's low
    edge, ...), so a side's length is its count of cells."""
    org = rm['org']
    out = []
    for axis, ax in (('x', 0), ('z', 2)):
        other = 2 - ax
        tiles = defaultdict(list)     # (high line, high y, direction, rise) -> rows
        for pc in rm['pieces']:
            for f in pc['faces']:
                nc = len(f['idx'])
                order = range(3) if nc == 3 else RING4
                poly = [tuple(pc['verts'][f['idx'][j]]['pos']) for j in order]
                kind, sax, rise = classify(poly)
                if kind != 'slope' or sax != axis:
                    continue
                ys = [p[1] for p in poly]
                hi = min(ys)
                high = {p[ax] for p in poly if p[1] == hi}
                low = {p[ax] for p in poly if p[1] == max(ys)}
                if len(high) != 1 or len(low) != 1:
                    continue
                h, lo = high.pop(), low.pop()
                if abs(lo - h) != CELL:
                    continue
                rows = (min(p[other] for p in poly), max(p[other] for p in poly))
                tiles[(h, hi, 1 if lo > h else -1, rise)].append(rows)
        flats = defaultdict(list)     # flat faces by height: their span along the axis
        for pc in rm['pieces']:
            for f in pc['faces']:
                order = range(3) if len(f['idx']) == 3 else RING4
                poly = [tuple(pc['verts'][f['idx'][j]]['pos']) for j in order]
                if classify(poly)[0] == 'flat':
                    flats[poly[0][1]].append((min(p[ax] for p in poly), max(p[ax] for p in poly)))
        # Flat crowns: a chain falling to -axis and one falling to +axis whose
        # high lines are 1-4 cells apart at one height, with flat faces at that
        # height between them (D17BQ's rebuilt roof is one such).
        starts = defaultdict(lambda: defaultdict(set))
        for (h, hi, d, rise) in tiles:
            if (h - d * CELL, hi - rise, d, rise) not in tiles:
                starts[(hi, rise)][d].add(h)
        for (hi, rise), dd in starts.items():
            for h1 in dd.get(-1, ()):
                cands = [h2 for h2 in dd.get(1, ()) if CELL <= h2 - h1 <= 4 * CELL]
                if not cands:
                    continue
                h2 = min(cands)
                cover = sum(1 for lo, hi2 in flats.get(hi, ()) if h1 <= lo and hi2 <= h2)
                if not cover:
                    continue
                n = {}
                for d, h in ((-1, h1), (1, h2)):
                    cur, y, k = h, hi, 0
                    while (cur, y, d, rise) in tiles:
                        cur += d * CELL
                        y += rise
                        k += 1
                    n[d] = (k, y)
                out.append(dict(room=rm['index'], axis=axis, crown=(h2 - h1) / CELL, crown_faces=cover, ridge=h1,
                                ridge_y=hi, cells=[n[-1][0], n[1][0]], rises=[rise, rise], eaves=[n[-1][1], n[1][1]],
                                room_cells=size[ax] / CELL,
                                ridge_from_room=[(h1 - org[ax]) / CELL, (org[ax] + size[ax] - h2) / CELL],
                                upper=bool(size[1] and (hi - org[1]) < size[1] / 2), length_cells=None, faces=None))
        ridges = defaultdict(dict)
        for (h, hi, d, rise) in tiles:
            ridges[(h, hi)].setdefault(d, set()).add(rise)
        for (h, hi), sides in sorted(ridges.items()):
            if -1 not in sides or 1 not in sides:
                continue
            res = {}
            for d in (-1, 1):
                best = None
                for rise in sides[d]:
                    cur, y, n, rows = h, hi, 0, []
                    while (cur, y, d, rise) in tiles:
                        rows.extend(tiles[(cur, y, d, rise)])
                        cur += d * CELL
                        y += rise
                        n += 1
                    if best is None or n > best[0]:
                        best = (n, rise, y, rows)
                res[d] = best
            # A lower chain that starts where a longer chain of the same pitch
            # passes is part of it, not a ridge.
            rows = res[-1][3] + res[1][3]
            span = (min(r[0] for r in rows), max(r[1] for r in rows))
            upper = size[1] and (hi - org[1]) < size[1] / 2
            room_lo, room_hi = org[ax], org[ax] + size[ax]
            out.append(dict(room=rm['index'], axis=axis, crown=0, ridge=h, ridge_y=hi,
                            cells=[res[-1][0], res[1][0]], rises=[res[-1][1], res[1][1]],
                            eaves=[res[-1][2], res[1][2]], length_cells=(span[1] - span[0]) / CELL,
                            room_cells=size[ax] / CELL, ridge_from_room=[(h - room_lo) / CELL, (room_hi - h) / CELL],
                            upper=bool(upper), faces=len(rows)))
    return out


def load_disc():
    try:
        import contextlib
        import io
        import disc_lab
        with contextlib.redirect_stdout(io.StringIO()):
            dump = disc_lab.find_valid_dump(create_game_dir=False)
    except Exception:
        return None
    if not dump:
        return None
    try:
        image, _kind = disc_lab.resolve_image(dump)
        d = disc_lab.Disc(str(image))
        out = {}
        for f in d.files():
            name = f['path'].rsplit('/', 1)[-1]
            if name.startswith('LEVEL') and name.endswith('.BIN;1'):
                out[int(name[5:7])] = d.read(f['lba'], f['size'])
        d.close()
        return out
    except Exception as e:  # the survey still runs without the file diff
        print(f'[survey] disc not read: {e}', file=sys.stderr)
        return None


def merge(levels, which):
    tot = defaultdict(Counter)
    for lv in levels:
        if lv['level'] not in which:
            continue
        for k, v in lv['stats'].items():
            for kk, n in v.items():
                tot[k][kk] += n
    return tot


def fmt(c, n=12, key=None):
    items = sorted(c.items(), key=key) if key else c.most_common(n)
    total = sum(c.values()) or 1
    return ', '.join(f'{k}: {v} ({100 * v / total:.1f}%)' for k, v in items[:n])


def summary(levels):
    lines = ['# D17BR level geometry survey (local, derived from retail data)', '']
    lines.append('| Index | Name | Rooms | Pieces | Vertices | Faces | GT3 | GT4 | Walls | Flats | Slopes | '
                 'Texture entries | Gables | Origins on grid |')
    lines.append('| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |')
    for lv in levels:
        k = lv['stats'].get('face_kind', {})
        pieces = sum(lv['stats'].get('pieces_per_room', {}).get(n, 0) * n for n in lv['stats'].get('pieces_per_room', {}))
        lines.append(f"| {lv['level']} | {lv['name']} | {lv['rooms']} | {pieces} | {lv['verts']} | {lv['faces']} | "
                     f"{lv['gt3']} | {lv['gt4']} | {k.get('wall', 0)} | {k.get('flat', 0)} | {k.get('slope', 0)} | "
                     f"{lv['texture_entries_used']} | {len(lv['gables'])} | "
                     f"{lv['origins_on_grid'].get(True, 0)}/{lv['rooms']} |")
    for title, which in (('Campaign', CAMPAIGN), ('Bosses', BOSSES), ('Challenge', CHALLENGE),
                         ('Hidden', HIDDEN), ('Arenas', ARENAS)):
        tot = merge(levels, which)
        if not tot:
            continue
        lines += ['', f'## {title} ({", ".join(str(x) for x in which)})', '']
        for k in sorted(tot):
            lines.append(f'- `{k}`: {fmt(tot[k], 16)}')
    lines += ['', '## Gables', '']
    for lv in levels:
        for g in lv['gables']:
            lines.append(f"- {lv['level']} room {g['room']}: {'roof' if g['upper'] else 'low'} axis {g['axis']}, "
                         f"crown {g['crown']:g}, "
                         f"sides {g['cells'][0]}|{g['cells'][1]} cells, rises {g['rises']}, eaves {g['eaves']}, "
                         f"ridge y {g['ridge_y']}, ridge {g['ridge_from_room'][0]:g}|{g['ridge_from_room'][1]:g} "
                         f"from the room box ({g['room_cells']:g} cells), length {g['length_cells']}, {g['faces']} faces")
    lines += ['', '## Level files', '']
    for lv in levels:
        f = lv.get('file')
        if f:
            lines.append(f"- {lv['level']}: {json.dumps(f)}")
    return '\n'.join(lines) + '\n'


def jsonable(x):
    if isinstance(x, dict):
        return {str(k): jsonable(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [jsonable(v) for v in x]
    return x


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('levels', nargs='*', type=int)
    p.add_argument('--no-disc', action='store_true')
    p.add_argument('--raw', type=Path, default=RAW)
    p.add_argument('--out', type=Path, default=OUT)
    a = p.parse_args()
    paths = sorted(a.raw.glob('level*.ram'))
    if a.levels:
        paths = [q for q in paths if int(q.stem[5:]) in a.levels]
    if not paths:
        sys.exit(f'no dumps in {a.raw} (run atlas.py capture first)')
    disc = None if a.no_disc else load_disc()
    a.out.mkdir(parents=True, exist_ok=True)
    levels = []
    for q in paths:
        lv = survey_level(q, disc)
        levels.append(lv)
        (a.out / f"level{lv['level']:02d}.json").write_text(json.dumps(jsonable(lv), indent=1))
        print(f"[survey] level {lv['level']:2d} {lv['name']:<22} rooms {lv['rooms']:3d} faces {lv['faces']:5d} "
              f"gables {len(lv['gables'])}")
    (a.out / 'survey.json').write_text(json.dumps(jsonable([{k: v for k, v in lv.items() if k != 'room_rows'}
                                                             for lv in levels]), indent=1))
    (a.out / 'summary.md').write_text(summary(levels))
    print(f'[survey] wrote {a.out}')


if __name__ == '__main__':
    main()
