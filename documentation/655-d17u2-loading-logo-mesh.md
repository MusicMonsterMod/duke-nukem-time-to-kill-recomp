# D17U2 - The loading screen's logo as a mesh of our own

Job: [D17U2](../jobs/graphics.md#d17u2---the-loading-screens-logo-as-a-proper-mesh-of-our-own).
Builds on [D17U](141-d17u-loading-screens.md) (the logo's draw and its three
callers) and [D17U1](654-d17u1-loading-screen-fades.md) (the fades). Art
follows the [native mesh style guide](265-native-mesh-art-style.md).
Status: Done (2026-12-16). User accepted.

## The judder, measured first

The original logo turns only when the guest draws a loading image: the angle
`0x800beaf8` gains the field delta inside the logo routine `0x80025554`, and
D17U's redraws interpolate between two drawn images. Per present (offscreen,
120 Hz, a new developer trace of the angle each redraw shows), through a level
load from TIME TO KILL:

| Load | Presents | Presents that did not move | Stalls over 40 ms | Per-present rate (p10 / median / p90, units of 4096 a second) |
| --- | --- | --- | --- | --- |
| DUKE HILL, before | 868 | 97 | 58, 133, 233, 79 ms | 121 / 242 / 363 |
| TIME TO KILL, before | 670 | 84 | 158, 333 ms | 120 / 242 / 362 |
| DUKE HILL, after | 1008 | 0 | none | 299.6 / 299.7 / 299.8 |
| TIME TO KILL, after | 809 | 0 | none | 299.6 / 299.7 / 299.8 |

Two causes: the stalls are the guest's own gaps in drawing (blocking CD
reads), which the redraws cannot cross; and the angle is an integer, so a
present advanced 2 or 3 units (a 50 percent unevenness at 120). Both come from
the emulated CPU, as the user suspected.

## What changed

Modernized with the OpenGL presenter (Polymorph):

- **Our mesh.** `recomp/assets/models/loading_logo/build_logo.py` builds an
  original closed coin: a polar heightfield of 24 sectors (15 degrees), so
  every wall closes against its neighbor (0 open edges, wound outward, checked
  by the script and `recomp/tests/local/test_loading_logo_mesh.py`). Both faces
  carry Duke's nuke symbol: the radiation trefoil inverted, one blade
  straight up and two down (as in the Duke Nukem 3D screens and the Duke
  Nukem Forever icon; the hazard sign's two up and one down is not Duke's),
  and a hub,
  raised from a recessed field, a raised lip, a chamfered edge and a thick
  band; the raised tops step in by 10 units, so every wall slopes and catches
  light. 888 triangles (420 a face, 48 the band), radius 500 and 200 thick in
  the original's model units, so it sits where the original did at its size
  (0.52 of the picture height, center 0.515 down).
- **Painted atlas: machined steel.** Chosen from four original skins in a
  private 3D skin lab (machined steel, hazard button, atomic bronze, hazard
  paint, at 64, 128, 192 and 256 texels across the face). The look is the
  mid-90s PC one: painted large with photo-like grain, spun scratches, pits,
  grime and an oily gunmetal field, the bevel, a dark keyline round every
  raised part and the crevice shadow baked in, then reduced to a 64-color
  palette with error diffusion. 192x80 storage: the face 64x64 (planar, both
  faces, the back reading as the front) and an edge strip 192x16 round the
  circumference (walls 4 rows, chamfer 4, band 8). **64 texels across** the
  face: at about 0.52 of the picture height, one texel is about two of the
  loading screen's own 240-line pixels, in step with the backdrop and title.
  `build_logo.py --paint` repaints `logo-atlas.png` (numpy, Pillow); the
  stored PNG is the source art, and a plain run builds the header from it, so
  the header test does not depend on library versions. Nearest sampling,
  clamped per region. The first look (a 128x64 seven-color atlas, coarse
  flat ramps) was replaced at the user's review.
- **Drawn by the presenter.** A new framework pass
  (`gl_draw_loading_logo`, `ttk_loading_logo.h`, in the runtime patch) asks
  the title on every present (`ttk_loading_logo_view(slot)`) and draws the
  mesh into an image of the picture's size at the internal scale with a depth
  buffer, flat shaded per face from one light (ambient 0.30, diffuse 0.95,
  light from the upper left front), then lays it over the picture like the
  menu layer: over the picture, under the menu layer, the HUD overlays, the
  held picture (D17U1) and the tint. It turns by host time at the original's
  speed (5 units of 4096 a field at 59.94 fields a second, 26.3 degrees a
  second) and the original's direction, the camera the original's (distance
  3072, screen distance 386 over 240 lines), the 4:3 area's center at any
  aspect.
- **Which presents.** A replay image shows the logo when its frame is a
  loading image (the cache entry's new `loading` mark); the real image when
  the last live flip showed one (the logo draw ran from one of its three
  callers since the flip before). So the logo stays exactly on loading
  pictures, through the guest's gaps in drawing too.
- **The game's logo left out.** A native entry for the model renderer
  `0x80010000` returns at once when called from the logo routine (return
  `0x80025654`) on live frames; a loading redraw starts at the logo routine's
  return instead of running it. The redraw workers are other processes, so
  the choice travels in the job (flag 512), made when the job is submitted.
  The rest of the routine still runs (its angle, the D19 menu frame, the D17U1
  loading-image signal and D17U's capture).
- **Widescreen kept.** The native-wide classifier keeps a screen wide for 45
  fields after the GTE projects (`gte_game_mode`); the logo was the loading
  screen's only projection, so without it the screen fell back to 4:3 after
  about a second (and showed stale VRAM). The skipped draw notes one
  projection (`psx_ws_note_gte_project(3)`), as the original did.
- Being asked tells the title the presenter draws it: nothing asked for 250 ms
  (another renderer), the game draws its own logo. Vanilla, Classic and
  `DNTTK_LOADING_LOGO=original` keep the game's logo; `DNTTK_LOADING_LOGO=hidden`
  (developer) leaves the game's out and draws none (the bare picture).
- Debug: `render_replay` -> `plugin.logo` (`host`, `live_loading`, `draws`,
  `skips`, `declined`, `trace`: host time and angle per present). D17U's
  present trace now carries the logo angle a loading redraw shows
  (`10000 + angle` in the yaw field).

## Evidence

Executable `397326da25d723f4c2e7ca0bf7af737b9d08bf9fe42802bbd1f70df589516b3e`,
offscreen on the desktop GPU, private profile, cards and savestate
(`recomp/analysis/d17u2/`, local: `fe.py`, `judder.py`, `ghost.py`,
`intro.py`, `exit.py`, `loadtime.py`, `gaps.py`).

- Judder: the table above (120 Hz).
- The game's logo is gone from every present (`hidden`: the bare backdrop
  through a whole load, still widescreen); live skips equal loading captures.
- Loading time unchanged (console `level` to the end of the loading screen,
  two loads each): DUKE HILL 7.38 / 7.43 s (original 7.40 / 7.38), TIME TO
  KILL 5.71 / 5.66 s (original 5.66 / 5.71).
- The intro's loading screen (under DUKE NUKEM TIME TO KILL, PRESS ENTER over
  it from the menu layer), level loads, rate 60 (ours at 60) and Vanilla (the
  original, untouched); the D17U1 fade out of the intro's loading screen holds
  our logo and fades it, and nothing is drawn after the cut to the demo.
- Before/after shots: `research/before-after/d17u2/` (local), with the
  steel skin at 64 on the intro (`after-intro-steel64.png`, `after-spin-steel64.png`).
- Unit tests, the CI runtime tests, `check_repo.py`; the runtime patch
  reproduces every changed framework file on a clean pin.

## Limits

- Judged offscreen; the look and the feel are the user's call on the real
  display. The first look was copper, measured against shots under a stale
  red present tint; steel is measured on untinted screens.
- The savestate used for level loads shows a red present tint over the whole
  loading screen in Modernized (the frame's recorded flash, over the
  original's logo and ours alike); not part of this job.
- CONTINUE, NEW GAME and RESTART LEVEL loads use the same draw as the level
  loads measured, but were not each shot offscreen.
