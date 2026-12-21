# D57X - HOLY TERROR nave light: window shafts, glass on the floor, candlelight

2026-12-18. **Done**, user-accepted 2026-12-19 (window shafts, the altar
chamber's ray, the stability pass and the chandelier flash fix). Job:
[D57X](../jobs/lighting.md#d57x---holy-terror-nave-light-remaster-window-rays-and-chandeliers-room-43).

The user reported that in HOLY TERROR's nave (level 8, room 43) the purple
light rays from the stained-glass windows do not meet the glass (all but one,
from where they stood), sometimes pop in and out and light nothing, and that
the ring chandeliers' light does not read in the bright room. After a design
artifact (today's state, a measured cross-section, in-engine prototypes and a
menu), the user chose the recommended mix (R1 rays from the glass, R2 a soft
fade to the floor, R3 no pop-in, L1 window light on the floor, C1 a ring
light placed by how high it hangs) with the polish of the strip club's
relight (D57J, note 541) as the standard.

Private runs only: lab `recomp/analysis/d57x/` (local; offscreen on the real
GPU with a private settings copy, the atlas `goto` and the developer vista
camera for exact framing; the user's UI slot 10 through a private,
hash-checked card copy). The player's saves, cards and settings are checked
before and after every run (unchanged).

## What was there (MEASURED)

- The rays: three static props of type 476 (model 875: 18 vertices, 14 quads
  and 2 triangles, additive, texture page 42) on the nave's center line at
  y -3832, z -5903 (x -88588, -92684, -96780), yaw 0. Each is a hand-built
  wedge whose top is a single edge at the glass's top (y -7408, z -2074) and
  whose back is a vertical face down the pillar line to y -2706.
- The windows: type 363 (model 741), a 1024-wide strip of additive glass that
  leans out of the clerestory from y -7361 at z -2049 to y -4033 at z -3 (bent
  at its middle row), three on the ray side (yaw 2048, z -1026) and three
  opposite (yaw 0, z -9214). The bay behind the glass is closed stone.
- So from most places the light seemed to leave the stone under the window;
  only from the right angle (the far ray, seen along the nave) did the top
  edge line up with the glass.
- Room 43 had no lamp (`level08.lights` has 51, none there): RELIT took it as
  an unlit room (ambient 80%). The two ring chandeliers (D57G) hang about 7300
  over the floor with their fill 1800 under them: an on/off A/B of their light
  was nearly identical from the floor.

## Change

### The shafts (`window_rays.h`, `prop_lights.cpp`, `near_clip.cpp`)

- `window_rays.h` (new) finds both models by their data (vertex count, list
  header, two vertices each), so every copy in every level takes part, and
  fits each ray: the light's direction is the wedge's own (from its top edge to
  the far edge of its foot: 0, 0.68, -0.73 in the nave); its glass is the
  window whose top edge meets the wedge's (within 600 units); each pane corner
  goes along that direction to the floor under where it lands (the room's
  nearest flat face, D57B's floor search, moved here and shared).
- The prop scan fits every ray (`fit_rays`: the pane's corners and their
  landing points in the ray's own model space) into slots the draw threads
  read; the prop kind `prop_light_window_ray` is given only once a ray is
  fitted, so a ray whose window is not found is drawn as built.
- The wedge's faces are left undrawn (`prop_light_skip_face`), and the
  object path goes on with an empty face list so its glows are drawn
  (`skip_all` in `near_clip.cpp`); the ray's own record is found in the
  draw's registers as for the D57L lamps, so each ray draws its own fit.
- Each shaft: three sheets across its width and three across its depth (it
  has body from any side), each cut in three along its length. They fade from
  the glass to a faint end on the floor in the vertex colors (a new
  `PropGlow.fade`: corners 2 and 3 take `rgb_far`), so there are no texture
  steps; a new 32 x 32 shaft texture (u 192) is soft at its sides, carries two
  faint streaks of the glass's leading and starts softly at the glass. The
  sheets lean a little apart in hue (violet, rose, blue). Every shaft quad
  tests the scene's depth without writing it (a new `PropGlow.depth`, the
  D17BX rule for host glows), so the light passes behind pillars and pews.
- Dust: twelve motes in each shaft drift slowly down the light (60-140 units
  a second, a slight sway), fade in and out at their ends and twinkle.
- The glass on the floor: where each shaft lands, the window's panes are
  projected onto the floor in eight strips (each on the floor under it), from
  a new 64 x 64 texture (x 256-319, y 32-95 of the prop page: three columns
  and six rows of violet, rose and blue glass with one amber pane, soft lead
  lines, a soft border).
- The pane: a soft glow over each window's glass (both halves of the bent
  strip, 24 units into the room, a new soft-rectangle texture at u 224), on
  all six windows.
- All of it breathes together, very slowly (0.90-1.00 on a slow noise: thin
  cloud passing the sun).
- `PropGlow` lists per prop grew from 32 to 48 (a ray draws 18 sheet quads,
  8 floor strips and 12 motes).

### The nave rule (`club_lights.inc`, `relit.inc`, `level_lights.inc`)

A room holding a window ray (by model) is a nave room, beside D57J's club
rooms:

- RELIT ambient 30% there (it was 80%, unlit): the window light and the
  candles carry the room. A level file's `ambient P room N` still wins.
- Added lamps (steady, baked, not written by `lamp save`): a pool of the
  glass's color 500 over the middle of each lit floor (1.00 0.34 0.88,
  strength 0.15, radius 2000) and a faint glow down the light from each ray
  window's pane (0.78 0.40 1.00, strength 0.12, radius 2000, 1500 along).
- Console `lamp nave` (state, the camera room) and `lamp nave off|on`
  (session: the wedges and the lamps as before, for comparisons).

### The ring chandeliers (`prop_lights.cpp`)

A ring's fill hangs 0.55 of its radius above the floor under it (at least 900
above it), and that fill is `ring_fill_tall` (1.00 0.70 0.42, strength 0.5,
radius 6000: a deeper candle color, a little softer nearer the floor), only
when that is at least 512 lower than the standard place (1800 under the
ring). HOLY TERROR's rings (7296 over the floor): fill at model y 3996.
RESISTANCE IS FEUDAL's five rings (2618-5206 over the floor) keep theirs
(trace: all five at 1800).

### Modes

- Modernized, Polymorph, PROP LIGHTS on: LIGHTING RELIT and ENHANCED draw the
  shafts, the floor glass, dust and pane glows and add the lamps.
- LIGHTING ORIGINAL keeps the rays as the game drew them (the prop scan does
  not run there), as D57J keeps the club.
- Vanilla and Classic never run it (a Vanilla run on the slot copy: the
  game's wedges, no nave or window ray lines in the log).

Developer: `DNTTK_NAVE=0`; `DNTTK_NAVE_AMBIENT=<percent>`;
`DNTTK_NAVE_POOL="r g b strength radius up"`; `DNTTK_NAVE_GLOW="r g b
strength radius along"`; `DNTTK_NAVE_SHAFT="r g b level end"`;
`DNTTK_NAVE_SHEETS="width depth"` (0-3 each); `DNTTK_NAVE_DUST="count level
size"`; `DNTTK_NAVE_FLOOR=<level>`; `DNTTK_NAVE_PANE="r g b level"`;
`DNTTK_PROP_RING_FILL_HANG="hang clear"` (hang 0: the fixed height);
`DNTTK_PROP_LIGHT_RING_FILL_TALL`; `DNTTK_PROP_LIGHT_TRACE=1` prints each fit.

## Follow-up: stability pass and the light on Duke (2026-12-18)

After a first look the user reported, from UI slot 9 (the nave, looking up at
the windows), a light texture over a window vanishing and coming back as the
view moved, often near the shafts, and asked for the shafts to show a little
more on Duke and his weapon, as RELIT's lamps do.

### The pop (MEASURED)

- Lab: the private slot 9 copy, the view turned in steps of 4 mouse units,
  180 frames at 180 Hz, the image's violet pixels counted. Frames 74/75 and
  100-107: the window's pane glow went out for up to 25 frames (the count
  2,700 -> 260) while the window's glass stayed.
- Not the depth test (the same with the pane's depth test off). The
  primitive trace (window mesh `0x80132034`) shows the glass faces and both
  pane quads emitted in every redraw image. The glass faces are opaque
  textured quads (command `0x34`); the pane glow lies 24 units in front of
  them, and each takes the painter slot of its own mean depth. As the view
  turned the two traded places: the glass, painted after its glow, covered it
  whole. A shaft has the same exposure to the opaque faces behind it.
- Fix (`near_clip.cpp`, `PropGlow.late`): every nave light that tests the
  scene's depth without writing it (pane, shafts, floor glass) is painted
  after the scene, at slot 2, so no opaque face sorted after it can cover it;
  the depth test still hides it behind pillars and pews. Developer
  `DNTTK_PROP_GLOW_LATE_SLOT` (-1: its own sort depth).
- After: the same sweep twice (180 and 120 frames), no single-frame drop; the
  count moves smoothly through the old failure (5,098-8,652 where it fell to
  260).

### The light on Duke

- A shaft's light on Duke is a real light from the window's side: in each
  light list, while Duke stands in a shaft (his position traced back along
  the light onto the plane of the glass falls on the pane, soft at the
  edges), one unshadowed light of the glass's color (0.86 0.44 1.00) hangs
  800 units up the shaft from him (radius 1800), its strength 1.3 by how far
  in he stands (a little more higher up), breathing with the shafts.
  `prop_lights.cpp` `shaft_light`, `dynamic_lights.inc`.
- It lights only Duke's body and held weapon, never the room (the room has
  the shafts as drawn): a framework change (`gpu_gl_renderer.c`,
  `mod_plugins.h`, in `recomp/patches/time-to-kill-accepted-source.patch`).
  A light with flag 256 (`PSX_MOD_LIGHT_MODELS_ONLY`) leaves every triangle's
  light list except those whose surface word carries bit 30
  (`PSX_MOD_SURF_MODEL_LIGHTS`), which `near_clip.cpp` sets on Duke's faces
  (either view). The shader keeps the low 7 flag bits, and the shadow-slot
  decode already skips anything past its slots, so flag 256 needs no shader
  change. The codegen hash is unchanged (`0xebce51ea`): savestates load.
- Lab (slot 10 copy, Duke in the middle shaft): the held Flamethrower takes a
  clear violet light on its faces toward the window, facing either way; the
  room's pixels are unchanged by it. Third person: Duke's body takes it (a
  strong test light at his position turned his back violet); with his back to
  the window it lights only his shoulders, as light through the glass should.
  The see-through Duke of a camera squeezed between pillars takes no light,
  as the game's fade draws him.
- Developer `DNTTK_NAVE_DUKE="r g b strength along radius"` (strength 0:
  off).
- First attempt, dropped: adding the light to the vertex color of Duke's
  corners; the gun's colors are already near the top of their range, so even
  ten times the strength hardly showed.

## Follow-up: the altar chamber's ray and the chandelier flash (2026-12-19)

The user reported the god rays now steady and Duke lit, and asked for two more
things: the ray in front of Duke in their updated UI slot 9 (the altar chamber,
room 44) was still the old wedge, and in a new video the chandeliers flash for
a moment while walking down the nave toward the altar (at 0:20).

### The fourth ray (MEASURED)

- Room 44 holds a fourth ray (object `0x801d1370`, mesh `0x801347c0`): a
  24-vertex build of the same wedge (list header `0x0012002c`, a longer stepped
  top; vertex 0 (-511, 3578, -4854), vertex 7 (-512, -3578, 2806) on its top
  edge), hanging from the window `0x801d7a30`. The model match took only the
  18-vertex build.
- `window_rays.h`: `window_ray_vertices` matches both builds by their data; the
  fit reads the vertices it has. The log now reads 4 window rays in 2 nave rooms,
  8 lamps added: the altar chamber takes the nave rule as well (RELIT ambient
  30%, the pool and glow of its ray), and the shaft, motes, floor glass and the
  light on Duke follow.

### The chandelier flash (MEASURED)

- Video (60 fps): at 20.80 s the two rings, the vault around them and the altar
  steps lose much of their light for 14 frames (233 ms), then return at once.
- Lab: the slot 9 copy, Duke walking the aisle toward the altar (w held, a shot
  as fast as they come, warm pixels counted): three shots at x -88801..-88884
  fell to 40% and came back. The prop light trace showed room 60 (under the nave
  floor) read as shown for one tick: its two lamps came on at once and faded out
  over 0.25 s (D41E). Prop lights were capped at 6 (the nearest by distance less
  reach), and the three rings are exactly six: the pair took two places, the far
  ring's and the altar chamber ring's fills dropped out, and the edge fade (by
  the seventh light's distance) dimmed the rest (the near ring's fill 0.85 ->
  0.45). When the pair faded out, all came back.
- Fix: prop lights publish up to `prop_light_cap` 12 (`prop_lights.cpp`,
  developer `DNTTK_PROP_LIGHT_CAP`), staged in the list's 64 places
  (`dynamic_lights.inc`); the baked lamps leave the list in RELIT and the
  importance cut (D41T) keeps the total at 32, or the ENHANCED budget. The same
  walk after: no dip (the same spot keeps 922 warm pixels where it fell to 363).
- Cost at this spot: 12 prop lights listed instead of 6 (the extras are other
  rooms' lamps, out of reach of the nave's faces); presents held 180/s in the
  lab. The one-tick room visibility that lit room 60 is the game's portal pass,
  left as it is: a light it brings in no longer displaces another.

## Follow-up: the stained glass breaking in front of the light (D57Y, 2026-12-21)

Breaking the stained-glass window on the way into the nave (the user's UI
slot 10), the shards flew under the nave's light instead of in front of it.
The shards are the game's own effect packets (the D23AT shatter, already off
the emulated clock): no host depth, only an ordering slot, and the fixed late
slot 2 painted the light after them. A late light is now painted in the slot
just nearer than its own nearest corner (never nearer than 2): what is nearer
than the light sorts after it, while opaque faces behind it still sort
farther, so the D57X pop fix holds (the 180 Hz sweep and the 108-frame vista
check match the slot 2 rule). `DNTTK_PROP_GLOW_LATE_SLOT` now defaults to -2
(the nearest corner); 2 gives the D57X rule. Job:
[D57Y](../jobs/lighting.md#d57y---holy-terror-stained-glass-shards-in-front-of-the-nave-light).

## Tuning (lab, RELIT, vista frames)

| Pass | Ambient | Pools (strength, radius) | Window glows | Floor glass | Ring fill | Look |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 45% | 0.75, 2600 | 0.40, 2600 | none | 0.6 at y 3096 | pink wash over the nave, brighter than before |
| 2 | 40% | 0.40, 2000 | 0.20, 2000 | 48 | as 1 | the glass reads; still evenly lit |
| 3 | 32% | 0.30 | 0.12 | 36 | 0.6 / 1.0 at hang 0.55 | the warm aisle against violet light; floor too yellow at 1.0 |
| kept | 30% | 0.15, 2000 | 0.12, 2000 | 30 | tall fill 0.5 at hang 0.55 | dark stone, violet shafts from the glass, the glass on the floor, a candlelit aisle |

## Evidence

- Fit (trace): each ray's window found (`801d7af0`, `801d7b50`,
  `801d7a90`), glass top y -7361 z -2049, bottom y -4033 z -3, light 0, 0.68,
  -0.73, landing z -9937..-4325, pool at z -7131 on the floor (y 0): the
  measured cross-section's fitted beam.
- Nave rule (log): `level 8: 3 window rays in 1 nave rooms, 6 lamps added`;
  RELIT trace `room 43 target 0.30 (nave)` (before: `0.80 (unlit)`).
- Matched shots (`research/before-after/d57x/`, local): the user's slot view
  in first and third person, along the nave from both ends, from high in the
  nave, under the windows; ENHANCED and ORIGINAL each beside their before.
- Pop-in: the vista camera turned in 30-degree steps round three spots (the
  user's, the aisle under the windows, mid-nave) at three pitches (108
  frames): every visible window's shaft is drawn in every frame. Not
  reproduced before either; the user's display is the check.
- Cost at 180 Hz (offscreen on the real GPU, the user's spot, `lamp nave`
  off and on alternated, both orders): frame pacing unchanged (p50 6 ms, p95
  6-7 ms, max 8-9 ms). GPU (clock-weighted) about 4.5 points higher with the
  nave on (for example 71.4 / 76.5). With every drawn part off it is the
  same, and with the nave's ambient at the room's old 80% the difference is
  gone (58.5 / 58.3): the cost is RELIT's darker room (its lamps' stronger,
  farther light over the whole nave, as in any dim RELIT room), not the
  shafts.
- Python suite and repository checks: see the job log.

## Limits

- Offscreen captures on the real GPU, not the user's display; the user's
  look and the pop-in check at 180 Hz decide.
- Only HOLY TERROR holds these two models (the atlas RAM dumps of all 32
  levels: level 8 only). Only the two models are fitted; a ray whose window is not found
  keeps its wedge. The six stained windows glow; only the three with rays
  have shafts and lamps.
- The floor glass lies on the floor under each strip's middle; where a strip
  crosses a step it hangs over the lower side by up to the step's height.
