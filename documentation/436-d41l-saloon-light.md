# D41L - Saloon light: woodburners and chandeliers

Status: **Done** (user-accepted 2026-11-10). Modernized Polymorph only; Vanilla
and Classic unchanged. Builds on the D41D lamps
([note 428](428-d41d-level-lights.md)) and the D41K light curve
([note 434](434-d41k-props-in-light.md)).

## Report

User, UI slot 7 (runtime slot 6, level 1, the saloon): the saloon bar was
dingy; the woodburner did not emit, and the chandelier at the top should be
the light source, lighting the stage a little. The light should be elegant,
not a uniform block of color, and not very different overall; the point was
the two obvious light sources. The user then noted there is more than one
woodburner and asked whether that model would emit. Yes: both props are recognized by model, not by placement.

## The models (CONFIRMED, level 1)

- **Woodburner** (prop type 261): object mesh, 28 vertices, 32 faces. Body
  540 x 460 at model y 835..1435 (y down), a pipe to y -1535. The door face
  is the +z quad (vertices 6 4 7 5, tpage 1066), its grate texels at
  x -150..150, y 1165..1300. Signature: first corner (-270, 1435, -230),
  vertex 24 (109, -1535, -18).
- **Chandelier** (prop type 263): 28 vertices, twelve FT4 arm planes from the
  center column (0, -212..235) out to radius 896, all one 32 x 24 4-bit
  texture (tpage 569, u 96..127, v 64..87, double-sided) with a candle at the
  outer top of each arm (u about 99.5: radius 795, y -212), and a chain
  triangle. Signature: list header `0x000c002c`, first corner (-896, 235, 0),
  vertex 26 (0, -235, -25).
- Level 1 has 6 woodburners (rooms 5, 6, 19, 36, 38, 45) and 1 chandelier
  (room 6, over the saloon floor, the stage's dancers at z about 536).

## What is in

`recomp/src/ttk/prop_lights.cpp` / `prop_lights.h` (title code):

- **Scan** at the composition entry (0x80026164, live frames, Modernized
  only), on level change and every 300 frames: static props whose mesh
  matches a model become light emitters, placed by the prop's yaw.
- **Lights** (DYNAMIC LIGHTS on): after the level lamps and D53 screens, up
  to 6 nearest Duke, each faded by the room gate (the light's room shown by
  Polymorph, 0.25 s) and by reach (as lamps).
  - Woodburner fire: model (0, 1180, 560), (1.0, 0.46, 0.15), strength 1.5,
    radius 2800, `prop_fire_level`: a slow breath, smooth flutter and the odd
    lick of flame, 0.55..1.0, from smooth value noise (no per-tick jitter).
  - Chandelier candles: model (0, -120, 0), (1.0, 0.80, 0.52), 0.9, 1600 (the
    ceiling and arms).
  - Chandelier fill: model (0, 700, 0), (1.0, 0.74, 0.46), 0.5, 5000.
  - Candle shimmer `prop_candle_level`: about 0.92..1.0.
- **Drawn extras** (`near_clip.cpp` `prop_glows`, after the prop's own
  faces): additive (blend mode 1), self-lit, painter-ordered quads textured
  from the second bank (tpage 0x124 = x 256, 15-bit, semi-transparent
  texels), per-poly `foreign` mark. Billboards are built in view space from
  the projected anchor (`project_view`), so they face the camera.
  - 12 candle flames (40 x 84, each stretching 0.88..1.12 and leaning on its
    own clock) and 12 halos (240 across, faint).
  - The woodburner's ember quad over the grate, 3 units in front of the door,
    following the fire level, and a faint 560 x 420 bloom before it.
  - Animated from SDL ticks, the same clock as the lights, so redraw
    workers draw them in step.
- **Textures** (procedural, painted into the second bank once, at x 256..335,
  rows 0..31): flame (16 x 32 teardrop, gold core, orange edge, faint blue
  foot), halo (32 x 32 soft warm disc), embers (32 x 16, hottest low, in
  clumps). Original art; no retail texels.
- **Level 1 stage pool**: `level01.lights` gains one steady warm lamp
  (22050, -1500, -1200), radius 4000, strength 1.8, in front of the stage,
  as the chandelier's light falling on it.
- Console: `lamp props off|on` (session); `lamp off` hides these too.
  Developer env: `DNTTK_PROP_LIGHT_FIRE`, `DNTTK_PROP_LIGHT_CANDLES`,
  `DNTTK_PROP_LIGHT_FILL` ("r g b strength radius"), `DNTTK_PROP_FLAMES`
  ("w h level halo_size halo_level"), `DNTTK_PROP_LIGHT_TRACE=1`.

## Tuning in the lab

Matched third-person shots from the slot (`analysis/d41l/variants.py`,
local), red-channel means:

| Region | Props off | Fill 1.0/6500 | Fill 0.8/6000 + stage 0.95 | Chosen: fill 0.5/5000 + stage 1.8/4000 |
| --- | --- | --- | --- | --- |
| Dancers | 36 | 57 | 56 | 61 |
| Stage front | 30 | 48 | 47 | 51 |
| Back wall above | 34 | 57 | 53 | 55 |

Stronger fills (1.5, 2.0) washed the whole room toward one color again and
burned the painting near the chandelier; the chosen balance lifts the stage
most and leaves the upper walls and corners darker. A stage lamp placed high
and close to the stage front plane (z -150) added nothing there: the light
must come from in front and lower. Added light is soft-limited (D41K), so the
stage pool shows best with a modest fill.

## Evidence

Private copies of the player's cards and savestates
(`recomp/analysis/d41l/cards`), offscreen, debug port; player saves, cards
and profile hash-checked unchanged after every run.

- Scan: `level 1: 6 stoves, 1 chandeliers, 8 lights`.
- Matched shots, `research/before-after/D41L/` (local): `saloon-before.png`
  / `saloon-after.png`, `stove-before-after.png` (fire light on the floor
  and wall, grate glowing), `chandelier-flames.png` (a flame on each candle),
  `saloon-first-person-180hz.png` (180 Hz, first person).
- Vanilla (`--vanilla`): no scan, no flames, the original stove.
- Build OK; `ttk-input-test` and `ttk-near-test` pass. No framework change.

## Limits

- The room-5 woodburner (round the corner) and the others are the same model
  and are found by the scan; only the saloon's was seen in a shot.
- Light still passes through walls between shown rooms (D41F shadows).
- Flames and glows are drawn whatever DYNAMIC LIGHTS is set to; their cast
  light needs it on. Not shown in Classic.
- Other chandelier or stove models in later levels are not recognized until
  added.
- Not measured on the player's GPU: 26 extra quads per chandelier in view,
  up to 3 more lights per image in the saloon.

## D41Q - flames on their candles (2026-11-17)

User report (2026-11-12): the flames were not central to the candles.

- **Cause (CONFIRMED in game and from the model)**: each arm plane maps
  texture u 96 at its outer corner (radius 896) to u 127 at the column. The
  candle is texel column u 100 (center 100.5), its tip the top row (v 64,
  y -212): radius 896 x 26.5 / 31 = 766. The flames were at 795 (u 99.5),
  one texel outward. Seen from below, a second error: billboards stood
  along the screen's up, not the candle's, so tips drifted off the line.
- **Fix**: `candle_at_u` = 26.5/31 of each arm's outer corner (follows the
  model's own corners); flames are `upright` billboards: `prop_glows` takes
  the prop's up axis (model -y, transformed: turn and sway included) in view
  space, removes its part along the view ray, stands the flame along it and
  turns it to face the camera; the height shortens when looked at along the
  axis, not below 40%. Plain billboards are unchanged.
- **Evidence**: matched before/after from one savestate under the saloon
  chandelier (lab slot 10, third person: below, steep, side),
  `research/before-after/D41Q/` (local). Each flame sits on its candle top.
- **Limits**: candles are texel strips on flat arm planes; edge-on, the
  candle vanishes (original model) and its flame burns alone. Cost: one
  extra vertex transform per flame, not measured on the player's GPU.

## D57G - the iron-ring chandeliers (2026-11-17)

User (2026-11-15, UI slot 1, RESISTANCE IS FEUDAL): the two chandeliers
should emit light. Status: **Done** (user-accepted 2026-11-17).

- **Model (CONFIRMED from the savestate's RAM)**: prop type 372, 51
  vertices, 20 FT4 + 20 FT3. A pentagonal ring (model y 570..950, y down) on
  five chains to an apex (0, -955, -67); a candle block at each corner
  (vertices 14+8c..17+8c, top at y 566) with the flame as part of the model
  (a small diamond, y 334..562). Signature `ring_mesh`: list header
  `0x0014002c`, first vertex (-4, 948, 828), the apex. Level 7 has 5 (rooms
  1, 3, 3, 20, 31), static, yaw 0.
- **Lights** (kind `prop_light_ring`, two per prop, as the saloon
  chandelier's pair): candles, model (0, 450, 0), (1.0, 0.80, 0.52), 0.9,
  radius 2400; fill, model (0, 1800, 0), (1.0, 0.74, 0.46), 0.6, radius
  6000. Candle shimmer, room gate and D54 as D41L.
- **Halos**: the model's flames are not visible from the floor, so a soft
  warm halo (420 across, level 70, the D41L halo texture) is drawn over each
  candle block at y 500. No added flames (the model has its own).
- **Evidence**: scan `5 rings, 10 lights`; matched before/after from UI
  slot 1, `research/before-after/D57G/` (local); RGB means vault 45 to 84 red,
  ring 40 to 65, floor below 26 to 50, back wall 44 to 51. Room 1's ring seen
  lit. GPU at 180 Hz headless: props off mean 14.4 %, on 15.0 % (spread
  11.6..16.1), 180 presents/s held. Vanilla: no scan.
- **Limits**: rooms 20 and 31 copies found by the scan, not seen. Whether a
  ring can be shot down (D54) not tried. Not measured on the real display.

## D57P - the wider woodburner (2026-12-07)

DUKE HILL room 20 has a second woodburner model, prop type 442: the same 28
vertices, list header and pipe as type 261, with a wider body (x -470..370,
z -330..330). The match is now by shape (`stove_shape`: the body's back
corners at y 1435, the door face opposite, the floor at 1535, the pipe top
(109, -1535, -18)); the fire light, the ember quad and its bloom follow the
body's center, width and door face. DUKE HILL counts 7 woodburners (was 6).
