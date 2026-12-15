# D17CF - FAMILY JEWELS' mountain ridge: cloud squares and a magenta outline

2026-12-15. Status: Done, user-accepted 2026-12-15. Polymorph. Builds on the D17AH sky
painter rule (note 319) and the sky layers of note 92.

Evidence labels: **M** measured in a private offscreen run (private profile
copy, empty private cards, the player's files hashed before and after);
**R** read from the game's own code or data in a private RAM/VRAM dump.

## The view

FAMILY JEWELS (level 6), the level-end spot `vista at 13818 1454 16134 61.3
20.2 16` (`vista spot 1`), 21:9, sway off. Before: light squares of cloud
texture on the black mountain peaks (one peak's slope in particular, moving as
the clouds turn), and a magenta outline along every ridge.

## The sky layers (R)

The sky routine `0x800388e4` draws four meshes, each with the object renderer
(`0x80010000`) into the ordering table:

| Selector | Model | What |
| --- | --- | --- |
| `0x800da464` | `0x618` | backdrop, 5 G4, vertex colored |
| `0x800da344` | `0x615` | fixed horizon ring (the mountains): 36 FT4, y -83..0, radius 474-480, page `0x2e`, three CLUTs `0x28b8`/`0x28f8`/`0x2938` (x 896, y 162-164, all the same ramp) |
| `0x800da45c` | `0x616` | slow cloud band: 72 FT4, y -83..-250, scaled to 0.625 in y (`0xa00` at `0x80038d58`), additive |
| `0x800da46c` | `0x617` | fast cloud band, the same geometry unscaled, additive |

Levels with a fixed ring: DUKE HILL (1, `0x612`), FAMILY JEWELS (6), HOLY
TERROR (8), levels 10 and 11 (`0x5ed`), WING'ED DEATH (28), and D17CE1's lent
ring on THE REAPER and MOLOCH (27, 29). Each ring has its own texture.

## Cause 1: the cloud squares (R, M)

The slow band is drawn squashed: its lowest row spans y -52..-104 at radius
451-474, over the ring's top 31 units (y -52..-83) and slightly nearer than
the ring (radius 474-480). Every sky face sorts by its own AVSZ; the game
gives the ring's faces one slot of lead (face flag 4, bias -1), which is not
always enough: where a band face sorts nearer than the ring face behind it,
its additive clouds are painted over the black rock. Turning each layer off
in RAM (selectors written to 0) settled it: with the slow band off the
squares are gone; with the fast band off they remain. The original draws the
same order; the D17AH painter rule keeps the native slots.

## Cause 2: the magenta outline (R, M)

The ring's texture is a silhouette: CLUT entries 0-4 clear, 13-15 opaque
black (`0x8000`), and 5-12 an anti-aliasing ramp from `0x9c06` (red 6, green
0, blue 7) down to `0x8401`: pure purple, green 0. The faces are opaque and
drawn with the context's neutral color `0x808080`, so entry 5 comes out at
exactly (0x31, 0x00, 0x39), the measured outline pixel. The sky behind the
ridge is a gray violet (about (0x30, 0x28, 0x31) at the horizon, brighter
with clouds), so a ramp with no green reads as a magenta line. The outline
stays with both cloud bands off and with the backdrop off: it is the ring's
own texels. Original art, the same on the PS1 GPU.

(A VRAM note: the debug port's `vram_peek` and `gl_fbo_peek` print each word
as four hex digits, high byte first; parse them as big-endian words.)

## Change

`recomp/src/ttk/near_clip.cpp` and `sky_borrow.h`/`sky_borrow.cpp`,
Modernized, in the near-clip sky path (checked with Polymorph):

1. **The horizon ring is the nearest sky layer.** The ring's faces (the sky
   draw at return address `0x80038cf0`, `f.sky_ring`) take
   `sky_ring_lead` = 4 more slots of lead, so they are painted after every
   cloud face; the bands show only between the peaks. One slot is about 32
   units of average view depth; the band-to-ring difference is under two
   slots even at the edges of a 21:9 view. The sky stays in painter order
   behind the world. Applies to every ring above. Developer
   `DNTTK_SKY_RING_LEAD=0` keeps the game's one slot.
2. **FAMILY JEWELS' ridge ramp in the sky's hue.** Ring faces on page `0x2e`
   with one of the three ridge CLUTs draw their palette from the second bank
   at (256, 483): the same 16 entries with green = 0.83 x red (the backdrop's
   ratio at the horizon), red, blue and the STP bit kept, clear and black
   entries unchanged. Texels, UVs and the opaque body are the game's. The
   identity is the texture (page and CLUTs) on the ring draw, as D17AO1's
   painted-sky table. Developer `DNTTK_SKY_RIDGE_EDGE=0` keeps the original
   ramp.

Vanilla is unchanged.

## Results (M)

- The level-end view, before and after at 0.05 s and 4 s after the view is
  set: the squares and the outline are gone; the castle walls and tower
  still cover the ring.
- A full turn (8 yaws at pitch -12 and 5, 16:9): the outline in every
  "before" view, none after; no cloud squares on the peaks; the world in front
  of the ring in every view.
- Level-end spots 0 and 1 on levels 1, 8, 10, 11, 27, 28, 29 and 6, before
  and after: only animation differs (clouds, the dragon, flames); no ring
  over any wall.
- `ttk-near-test`, `ttk-sky-test` (with new ridge palette checks) pass.
- Before/after: `research/before-after/d17cf/` (local).

## Remaining

The other rings'
edges were not judged for color (no report); the ring lead covers them all.
