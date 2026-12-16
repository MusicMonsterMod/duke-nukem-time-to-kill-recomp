# D17CE2 - A Los Angeles city skyline for the Los Angeles horizon

Job: [D17CE2](../jobs/graphics.md#d17ce2---a-los-angeles-city-skyline-for-the-la-stages-horizon).
Status: Done, user-accepted 2026-12-16. Built and checked offscreen (Modernized, Polymorph).

From the D18E playtest: mountains should not appear on a Los Angeles level.
The Los Angeles levels now end their night sky in a city skyline of the
project's own, and pieces of the horizon ring no longer show at the edges
of the full automap (every level).

## Which levels

User mapping, 2026-12-16 (after the first build put the skyline on all three
lent-sky challenge stages):

| Level | Sky | Horizon |
| --- | --- | --- |
| E1L1 TIME TO KILL (0) | its own Los Angeles sky | city skyline (added) |
| E2L1 OBEY OR DIE (5) | its own Los Angeles sky | city skyline (added) |
| E3L1 PIG FACTORY (9) | its own Los Angeles sky | city skyline (added) |
| E1C1 (21) | lent Los Angeles sky (D18E) | city skyline |
| E3L5 MOLOCH THE GATEKEEPER (29) | lent Los Angeles sky (D17CE) | city skyline: a Los Angeles level (the cut MODERN 4 puts his lair in Los Angeles) |
| E1C2 (22), Old West | lent Los Angeles sky (D18E) | night mountains (D17CE1) |
| E3C2 (26), ancient Rome | lent Los Angeles sky (D18E) | night mountains |
| E1L5 THE REAPER (27) | lent Los Angeles sky (D17CE) | night mountains |

OPTIONS > ADVANCED > GRAPHICS > LA HORIZON: SKYLINE (the default) or
ORIGINAL (the Los Angeles sky as the game draws it: the cloud bands end in a
flat line, no ring). Profile schema 89 `la_horizon` (`skyline` /
`original`), `run.py --la-horizon`, environment `DNTTK_LA_HORIZON` read
live (the console's `option la_horizon original` switches it at once).
Vanilla always ORIGINAL. The mountains on 22, 26 and 27 are not part of the
setting.

## Reference study

**Duke Nukem 3D's first level.** Hollywood Holocaust's parallaxed ceilings
use tile 89 (`LA` in `names.h`; read from E1L1.MAP's sectors: 38 parallax
sectors, all tile 89). EDuke32's `G_InitMultiPsky` lays it out as eight
128 x 300 panels from tiles 89-93 in the order 90, 91, 90, 92, 93, 89, 91,
92 (`horizfrac` 17408). Studied in a local copy of the game data (never
distributed). Measured, second pass:

- It is a quantized photograph, not drawn pixel art: about 90 colors over
  the five tiles; black (0,0,0) and near-black (4,4,4) cover most of it,
  and the towers are parted from one another only by those two and by their
  windows, not by outlines or lit edges.
- Lit windows are sparse and irregular: single slits one texel wide and two
  or three tall, small panes, a floor lit along part of its length, a lit
  office block of two or three floors; most of a facade is dark. Their
  colors: yellow-green 176,216,108 and 164,176,96 (the most), olive
  120,116,72 and 68,64,40, cream 244,208,124, hot 252,240,172.
- Red aviation lights (156-200, 36-48, 12-16, with darker 96,20,4 around)
  on roof corners and mast tops; a few bright cream crowns and signs.
- Tile 89 holds the HOLLYWOOD sign: pale letters about 35 texels wide on a
  dark hill, a radio mast with a red light beside it, house lights
  scattered on the slopes, and a fine speckle of distant city lights below.
- Clouds: gray-brown streaks (24-56) behind the towers.

**TIME TO KILL's horizon band.** DUKE HILL's fixed ring `0x612`: 36 FT4
faces of 10 degrees at radius 474-480, y -83 (top) to 0 (horizon), each
face one 64 x 64 4-bit tile with one 16-entry ramp (entry 15 clear). The
silhouette lies in the top rows; the body darkens to near black at the
bottom with scattered single-texel dithering, so the band meets the
routine's black fill under the horizon without a seam.

## The band

`recomp/assets/sky/la-skyline.png`: 1024 x 64 texels, 16 colors (entry 15
clear), sixteen 64 x 64 tiles, with the faces' tile order in its
`ttk-faces` text chunk. Original art, drawn by
`recomp/tools/local/draw_ttk_skyline.py` (seeded, reproducible; `--preview`
writes the whole 360-degree band). Painted the way the reference was made:

1. Each scene is painted soft at four times the size (towers, setbacks,
   spires, masts, crowns, windows as small panes, hills, low blocks, point
   lights).
2. Box-filtered to the band's size, so thin panes and lights become mixed
   texels as a photograph's would.
3. A fine grain (sigma 2.2) and the fade to black over the lowest ten rows.
4. Error-diffused (Floyd-Steinberg, serpentine, 90% error) into the palette.
   The red lights and the sign's letters are then set texel-crisp.

Palette (8-bit, on the 5-bit steps): black; tower 8,8,8; hill 8,8,16;
crest 24,24,32; windows 40,40,24 / 72,64,40 / 120,112,72 / 160,176,96 /
176,216,104 / 240,208,120 / 248,240,168; crown and sign 232,232,232; red
96,24,8 and 184,40,16; warm gray 56,48,40. The windows, red and crown are
the reference's measured colors; the darks sit under the TIME TO KILL night
sky at the horizon (about 14-22, 10-20, 26-32 on screen), so the towers read
as silhouettes against it.

**Groups.** Five scenes: the Hollywood Hills (three tiles: the sign on a
broad dark hill, two radio masts, a few low towers), downtown (four: the
tallest towers, a crown band, a lit glass top, setbacks, masts), midtown
(three), an eastern cluster (four: twin spires, crown and box signs) and a
low district (two). Every scene starts and ends on one seam patch (the hill
line at row 45 and a low block at row 50, no towers within eight texels of
a joint), so any scene can follow any other. The ring's 36 faces run hills,
downtown, low, midtown, east, low, downtown, midtown, low, east, low,
midtown: the sign once round the horizon, as tile 89 is once in Duke Nukem
3D's panorama.

**Direction.** Seen from inside the ring, a face's corner 1 lies left of its
corner 0, and the faces chain right to left. The pack therefore gives each
face its tile mirrored (u 63 at corner 0, 0 at corner 1) and walks the face
order backward, so the band and the sign read left to right. (The first
build, a symmetric city, did not show it; the sign did.)

The first pass (2026-12-16, 768 x 64, twelve tiles three times round) drew
full window grids, a dithered facade ramp and moonlit tower edges; the
second pass follows the reference's sparse windows, black towers and photo
grain, and adds the sign.

## Pack and runtime

`build_ttk_sky.py` appends a `TTKSKYC1` section to `ttk-sky.pack`: the ring
`0x612`'s bytes with its faces re-pointed, then two bank rectangles (the
texels, 4-bit indices of the PNG, at x 192-255, y 256-511: four tiles across
page `0x13`, four rows; one CLUT at x 448, y 417, after the night ring's
CLUT rows 413-416). The faces are followed corner to corner round the ring;
the CLUT word and page change, the semi-transparency and other tpage bits
are kept. CMake rebuilds the pack when the PNG changes. Check: the pack's
texels, read back, equal the PNG (16 tiles, 0 of 65,536 texels different).
The block x 192-255, y 448-511 was free: D18E's costumes end at x 191 and
D53's security atlas at row 255.

`sky_borrow.cpp` loads the section (rectangles accepted only inside that
page and CLUT row) and paints it into the second bank with the sky. Horizon
kinds: `off`, `day`, `night`, `city`; `city_horizon_levels` (0, 5, 9, 21,
29) take the city unless LA HORIZON is ORIGINAL; the other lent skies take
the night range.

- Lent sky (21, 29): the ring in the lent set's table, as D17CE1.
- Own sky (0, 5, 9, `ring_only`): these levels load TIME TO KILL's sky
  words (no ring, bands `0x619`-`0x61b`). For the sky call the ring word
  becomes `0x612` and the table pointer the lent table, whose ring entry is
  the city copy and whose other entries are the level's own table entries,
  so the level's own cloud bands draw from its own meshes and textures.
  Restored with the other words at `0x8002e850`.
- Without the section a city level gets no ring (never the mountains).
  Developer `DNTTK_BOSS_HORIZON`: `city` puts the skyline on every lent sky;
  `night`, `day` and `off` apply to the lent skies and the city levels.

D18E's costume texels stay in x 0-191 of the bank (`build_ttk_costume.py`
columns 0, 64, 128 and its loader's check).

## Full automap

The full map (`automap.cpp`, D70) hides the world by emptying its
ordering-table buckets; pieces of the fixed horizon ring still reached the
picture at the map's edges (seen on 21, 22 and 26; why they got through was
not traced). `sky_borrow.cpp` zeroes the ring word `0x800da344` for the sky
call on a full-map frame (`automap_full_frame()`: a redraw keeps its frame's
choice, a live frame decides now) after any lent or added ring is written,
and sets it back at `0x8002e850` before the other words are restored.
Applies to every level.

## Evidence

Offscreen (Xvfb, `recomp/analysis/d18e/`, local), vista camera raised over
the walls:

- 0, 5, 9, 21 and 29: the skyline round the horizon; on 0, 5 and 9 above the
  street walls under the level's own clouds. 21 at eight headings: the sign
  once, reading left to right.
- 22, 26 and 27: the night range.
- LA HORIZON switched live with `option la_horizon`: on 0 and 21 the ring
  goes and comes back in place (ORIGINAL: the flat line).
- Full map on 0, 5, 9 and 29 (and earlier 21, 22, 26 and DUKE HILL): no ring.
- Profile tests: schema 89 migration, `--la-horizon`, Vanilla `original`.
- Shots: `research/before-after/d17ce2/` (local).

Not yet seen on the real display.
