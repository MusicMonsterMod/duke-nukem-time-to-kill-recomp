# Time to Kill jobs - Lighting

Job descriptions and work logs for D41 and its children, D54-D57. Status and
dependencies are on [the job board](../MODERNIZATION_JOBS.md); the dated
session log is in the `log-YYYY-MM.md` files beside this one. Moved verbatim
from the board on 2026-11-10 (D58), one section per job in ID order.

## Jobs

### D41 - Foundational lighting system (pre-job)

**Status: Done (user-accepted; closeout authorized 2026-11-08; case study published: https://claude.ai/artifact/M1MNyrZqtgzEFc7s72jSXh, [note 413](documentation/413-d41-lighting-case-study.md); child jobs D41A-D41H added; the user approved work on the child jobs, and D41A is implemented). Dependencies: none. Lighting itself is implemented under the child jobs, not under this ID.**
User request, 2026-11-03: a foundational lighting system for this game, in
line with source ports such as GZDoom, UZDoom, EDuke32 and Ironwail (real
lighting). The job spawns child jobs when started, and stands up an artifact
with screenshots and case studies of how lighting was achieved elsewhere and
what the options are for implementing real lighting the way those retro
engines did.

When selected:
1. **Case-study artifact** (published page, updated as the study grows):
   screenshots and how each port lights its world. GZDoom / UZDoom and
   EDuke32 still light from the maps' baked sector light, but with dynamic
   lights, light falloff and modern renderers on top (EDuke32: Polymost
   shading and visibility, Polymer per-pixel lights, the explosion world
   light-up measured in D39F); Ironwail / Quake: lightmaps, dynamic lights and
   lightstyles, a polygon engine closer to TTK's n-space engine (the user's
   name for it). Other relevant ports as found. Captures from the user's own
   installs on private copies where possible.
2. **TTK today:** survey the engine's own lighting tricks (vertex colors,
   light-style effects, explosion and muzzle effects, fog/depth cue) and what
   Polymorph already knows of each draw (geometry, normals, world positions).
3. **Options:** baked-from-original versus dynamic, per-vertex versus
   per-pixel, lightmaps, shadowing, cost at 180 Hz with render replay, and
   how Vanilla and Classic stay untouched.
4. **Child jobs:** a proposed breakdown (foundation, dynamic lights,
   explosion and weapon lights replacing D39F's removed flashes, level
   lighting) added to the board as Todo for the user to select.

Inputs: [note 370](documentation/370-d39-screen-flash-framework.md) D39F
"Blast research" (EDuke32 explosion light-up measurements, TTK explosion code
map); the D39 present tint. **Acceptance:** the artifact is published and
reviewed with the user, and the child jobs are on the board; no lighting code
under D41 itself.

### D41A - Light foundation

**Status: Done (user-accepted after playtest; closeout authorized 2026-11-08; [note 413](documentation/413-d41-lighting-case-study.md) section 5). Dependencies: D41.**
Polymorph gives every world, prop and actor corner its world position and the
OpenGL textured shader adds the frame's lights per pixel to the original vertex
color (falloff, facing, soft shoulder). Sources: blasts (the D39F blast sound
calls, the TNT barrel's shake request) and Duke's muzzle flash; console
`light`. Per-image light lists travel to redraw workers in RenderState and to
the GPU in the replay stream. OPTIONS > DISPLAY > DYNAMIC LIGHTS (schema 71,
`--dynamic-lights`). Vanilla and Classic unchanged. Acceptance: the user
playtests blasts and gunfire in several levels at the player's frame rate,
judges look and strength, and confirms no slowdown and the option's off state.

### D41B - Weapon and projectile lights

**Status: Done (user-accepted after playtest; closeout authorized 2026-11-08; [note 413](documentation/413-d41-lighting-case-study.md) sections 7 and 10). Dependencies: D41A.**
Rounds carry light in flight (RPG 8, freezer 13, energy 15); every round's
launch (`0x800718ac`, Duke and enemies) lights a muzzle flash at its launch
point in its type's color; wall hits (`0x8006f1b8`) light a short spark; the
energy weapon and flamethrower (no rounds) light from Duke's hand flash;
throws and bolts make no flash; blasts sized per source (barrel, dynamite,
pipe bomb or grenade, rocket, gib). Burning enemies, fire and enemy weapon
types other than the pig cop's moved to D41I.

### D41C - Duke and first person in the light

**Status: Done (user-accepted after playtest; closeout authorized 2026-11-08; [note 413](documentation/413-d41-lighting-case-study.md) section 8). Dependencies: D41A.** Duke's own model is drawn by the original
renderer (D12) and the first-person layer is painter-only, so neither takes
dynamic light or ambient dimming (in the D41A dimmed preview Duke stays
bright). Give Duke's model, legs, arms, weapon and held items world positions
(or a lighting path of their own) in both views. Read the D36 audit (note 257)
and D36H5 notes first; preserve their ownership boundaries. Acceptance:
matched shots of Duke beside a blast and under a test light, first and third
person, no presentation regressions.

### D41D - Level light sources

**Status: Done (user-accepted 2026-11-09; per-level lamp files, `lamp` editor, painted-light scan, level 0 first set, signs keep their look under light; [note 428](documentation/428-d41d-level-lights.md)). The remaining parts are D41D1. Dependencies: D41A.** Lights the levels themselves own: survey
emitters per level (neon, lamps, braziers, fires, monitors) by texture page and
CLUT and by peaks in the painted vertex light; decode the color-index and
animated light tables (`0x800c37e4`, `ctx+0x68`) into light styles that drive
real lights; a data file of lights per level (like Duke-RT `LIGHTOVR` or
`.rtlights`) written by us, and a console light editor to place, color and
save lights. Acceptance: a first set of levels with their lamps and signs
casting real light, user review per level.

### D41D1 - Level light sources, second part

**Status: Done (user-accepted 2026-11-09; `lamp signs`, `wave` style, room gate, neon signs take no light on their letters, first sets for all 21 selectable levels; [note 429](documentation/429-d41d1-signs-waves-levels.md)). Dependencies: D41D.** User (2026-11-09): approved the idea of
signs emitting real light. Find emitters by texture page and CLUT (EXIT signs,
neon, monitors, lit panels) and give each a lamp in its own color, the sign
itself kept crisp by the D41D shader rule; decode the animated light tables
(`ctx+0x68`) into lamp styles that follow the original flicker; first lamp
sets for more levels with the `lamp` editor. Acceptance: signs visibly light
their surroundings in level 0, then each new level reviewed by the user.

### D41E - Relit levels

**Status: Done (2026-11-10; [note 441](documentation/441-d41e-relit-levels.md)). Dependencies: D41C, D41D, D41F (all Done).** A LIGHTING option: Original
(no dynamic lights), Enhanced (D41A-D41D on the painted light) and Relit (the
painted light dimmed per level and room so placed lights, shadows and blasts
carry the scene). Readability checks level by level (remasters that relit
vertex-lit games were criticized for areas too dark to read). Acceptance: the
user plays relit levels and approves each one.

### D41F - Shadows

**Status: Done (2026-11-10; [note 439](documentation/439-d41f-shadows.md)). Selected as the D41E prerequisite. Dependencies: D41A.** Research spike, then shadow maps for
chosen lights (blasts, placed lamps) rendered from the host's world-space room
meshes, so light stops at walls; PCF filtering; cost limits at 180 Hz. GZDoom's
1D shadow maps do not fit TTK's 3D rooms. Acceptance: matched shots of a light
behind a wall and a lamp throwing shadows, measured frame cost.

### D41F1 - Hard shadow edges

**Status: Done (user-accepted 2026-11-11; [note 439 section 5](documentation/439-d41f-shadows.md)). Dependencies: D41F (Done).**
User, 2026-11-10: the shadows showed clear blurring; the user asked for hard
shadow lines without the blur at the edges, then for those edges to be
anti-aliased so they are not jagged. Acceptance: shadow edges are hard lines with no soft
gradient and no stair steps; nothing else about the lights or shadows
changes.

Work log, 2026-11-10: the blur came from the D41F filtering, linear
(hardware 2 x 2) depth comparison on the shadow atlas plus 4 averaged taps
0.3 texel apart. The atlas is now nearest-filtered and the shader takes one
tap, so a receiver is either lit or shadowed. Normal offset, bias, tile size
and shadow rules are unchanged. Matched shots (UI slot 9 subway, a test light
beside the pillar, old and new builds): the pillar's floor shadow went from a
soft gradient to a crisp line,
`research/before-after/d41f1-hard-shadows/`. Placed-lamp views show no new
artifacts. Build OK; `ttk-near-test`, `ttk-flash-test`, `ttk-live-env-test`
PASS; framework patch exported and checked against a clean `08ec704a`.
Limits: far from the light a 512 texel tile can show stair steps along an
edge (shadow-map texels); offscreen shots use llvmpipe, so the player's GPU
is the real check. Needs the user's playtest.

Work log, 2026-11-10 (anti-aliasing, the user's follow-up): the one-tap hard
edge showed the shadow map's texel stairs. The atlas is linear-filtered again
and the single filtered tap is sharpened by (shadow texel size / screen pixel
size), the pixel size taken from screen derivatives at the top of the shader,
so the edge is about one screen pixel wide: hard, anti-aliased, and following
the filtered contour instead of the stairs. The third `PSX_SHADOW_TUNE` value
is now the edge width in pixels (default 1). Evidence: the same pillar shot
(`pillar-floor-antialiased.png`, and old / hard / anti-aliased crops in
`pillar-floor-edge-compare.png`); with 128-texel tiles (4 times coarser than
the default) the edge stays a straight line without stairs
(`coarse-128-tile-antialiased.png`). Lamp views unchanged; tests PASS; patch
checked against a clean `08ec704a`. Limit: where a shadow texel is smaller
than a screen pixel (far from the camera) the edge is the plain filtered
value, at most one pixel soft.

Work log, 2026-11-10 (second pass): the user still saw jaggies (the
edges should match the smooth lines of the geometry; if not possible, take
them off). One filtered tap leaves small kinks at
shadow-texel spacing wherever a texel covers several screen pixels (close
up, high resolution, light grazing a surface). Now 3 x 3 filtered taps one
texel apart (developer `PSX_SHADOW_TAPS`, 1-4) smooth the kinks out of the
contour before the sharpening, and the sharpening allows for the light's
angle to the surface (a texel stretches by 1 / cos), so grazing edges stay
one pixel wide instead of going soft. Developer view (shadowed / lit
colors) with 128-texel tiles to stand in for a close-up: 1 tap shows kinks,
3 x 3 a straight line (`edge-1tap-vs-3x3-coarse.png`). Ruled out: larger
1024 tiles and perspective-correct world positions changed nothing measured
(arcs seen in a low-light test were the light's own round pool, not the
shadow). Tests PASS; patch checked against a clean `08ec704a`. Cost: 9 taps
per shadowed light per pixel (was 4 in D41F), not yet measured on the
player's GPU. Needs the user's look; if edges still read jaggy, the user
asked for the anti-aliasing to come off.

Work log, 2026-11-10 (exact edges): the user reported, in slot 8, remaining
stepping and rounded corners, and asked for the edges to match the shape of
the game geometry.
Any filtered texel grid gives stairs or rounded corners, so edges now come
from the geometry itself: the shadow pass also writes the occluding
triangle's id per texel (R32UI beside the depth atlas, 100 MB); near an
edge (the offset lookup and a plain one at the ray's own texel are mixed or
disagree) the shader tests the segments from 4 rotated-grid points of the
pixel to the light against the triangles of the 4 x 4 texels around the ray
(the shadow mesh VBO read as a buffer texture). The edge has the shape of
the occluder, with true corners and 4x anti-aliasing; away from edges the
depth map still decides, and where a shadow texel is smaller than a pixel the
filtered edge is used. Developer: `PSX_SHADOW_EXACT=0` turns it off,
`PSX_SHADOW_TUNE` view 3 shows exact-test pixels yellow. Evidence at the
player's settings (Relit, internal scale 3, 1467 window, linear output; UI
slot 8, private copies): with 128-texel maps the exact edge matches the 512
one except 64 pixels, all on the spinning pickup and the HUD timer (filtered
at 128: 1087 pixels off); a test light in the alcove: the filtered jamb
shadows wobble and round off at the corner, the exact ones are straight lines
from the jamb corners (`slot8-*-jamb-filtered-vs-exact.png`). Vanilla boots
and draws. Tests PASS; patch checked against a clean `08ec704a`. Limits: a
triangle smaller than a shadow texel can be missed by the test (as by the
map); cost on the player's GPU not measured (exact test runs only in the
edge band, about 16 id fetches and a few triangle tests per edge pixel).

Work log, 2026-11-10 (fast exact edges, SHADOW EDGES): the user found the
performance choppy, compared against `PSX_SHADOW_EXACT=0`; after a talk about
options the user chose option A's smooth edges, option C's menu settings, and
simple jagged shadows as the fallback (also in the menu). Measured first on the player's GPU (GTX 1080 Ti, real
display, Relit, internal scale 3, 1401 window, UI slot 8 fence view with a test
light, 30 fps so the main renderer presents; new developer timer
`PSX_SHADOW_PROF=1`, GPU time of each frame's scene draws): the previous exact
edges took 16.5 ms a frame against 4.0 ms with `PSX_SHADOW_EXACT=0` or with
shadows off, far over a 180 Hz frame. Rebuilt for cost, same look:
- `shadow_vis` takes one filtered tap instead of 3 x 3 (developer
  `PSX_SHADOW_TAPS` removed). The edge band is a 2 x 2 plain lookup at the ray's
  own texel: fully lit returns lit at once, fully shadowed with the offset tap
  shadowed returns shadowed, anything else runs the exact test.
- `sh_exact` reads the ids of the 3 x 3 texels around the ray (was 4 x 4) and
  tests each triangle in the light's frame: the three planes through the light
  and an edge, and the triangle's own plane for the distance. The edge planes
  are linear in the point, so the 4 rotated-grid points of a pixel cost a few
  multiply-adds each instead of 4 full segment tests; it stops once all 4 are
  shadowed. The mesh is read as 3 RGBA32F texels a triangle (a buffer of its
  own, was 9 R32F reads).
- At most 2 exact tests per pixel (the first lights that need one; developer
  `PSX_SHADOW_XMAX`, 0-16), and a faint light (falloff x brightness 0.03 or
  less) keeps the filtered edge.
- OPTIONS > DISPLAY > SHADOW EDGES: SMOOTH (default, the exact edges) or SIMPLE
  (one shadow-map texel, stepped; no id pass, and the 100 MB id texture is only
  made the first time SMOOTH draws). Live; changing it redraws every map.
  Profile schema 73 `shadow_edges`, `run.py --shadow-edges smooth|simple`,
  `DNTTK_SHADOW_EDGES` (Vanilla: simple), console `light shadows smooth|simple`
  (session). The setting lives in the framework's shadow store
  (`psx_mod_gpu_set_shadow_edges`, not copied per render thread).
- Developer view 3 now shows yellow where any light's exact test decided and
  magenta where tests ran without anything to test.
Results, same machine and view: SMOOTH 4.1 ms, SIMPLE and shadows off 3.8 to
4.1 ms (within run noise); in the UI slot 9 pillar view (Relit) SMOOTH, SIMPLE
and off all 2.6 to 3.6 ms, and allowing 16 exact tests a pixel instead of 2
adds about 0.3 ms. Shape (offscreen): in the pillar view with 128-texel maps the
exact band runs along a straight edge (`fast-devview-exact-band-128.png`);
matched smooth and simple shots in one run (`fast-smooth-vs-simple-*.png`).
Tests: profile suite (136, new ShadowEdgesOptionTest), `ttk-near-test`,
`ttk-flash-test`, `ttk-live-env-test` PASS; patch checked against a clean
`08ec704a`; Vanilla boots and draws. Limits: GPU cost was measured at 30 fps
in two views, not in a long play session at 180 Hz; a pixel past its 2 exact
tests (several overlapping shadow edges) keeps the filtered edge for the
other lights; sub-texel triangles can still be missed.

Work log, 2026-11-11 (the 180 Hz stutter): the user's playtest stayed at 90
presents (once 60) on a 180 Hz display, the same with SHADOW EDGES SIMPLE; the user
asked for the cause to be found. Found, on the player's GPU (lab at the
player's settings, `nvidia-smi` utilization, per-thread CPU, `eu-stack`
samples of the emulation thread):
- Mechanism: at 180 Hz the emulation thread presents each redraw itself
  (`gl_renderer_rp_tick` -> `SDL_GL_SwapWindow`, called from guest memory
  accesses and device service). When the GPU is saturated the NVIDIA driver
  sleeps inside the swap, the emulation stops for 0.2-1.2 s (frame-trace
  walls 439-1214 ms with under 3 ms of hooks), the audio ring runs dry and the
  D23H governor sheds to 90 or 60; every probe back to 180 stalls again and
  fails. Reproduced by walking, turning and firing in UI slot 8 (level 6).
- Cause: the shader. GPU at 180 Hz, standing in the same view: the pre-D41F1
  renderer 30% with lighting off, 38% with Relit and shadows; the D41F1
  renderer 66% with lighting off and 72% with shadows, in every mode
  including SIMPLE. Compiling the exact test out (developer
  `PSX_SHADOW_NOX=1`) gave 30% back: the cost was the code's presence, not
  its use. The textured shader's register allocation (and so occupancy for
  every pixel) is set by its heaviest path; `sh_exact` kept a local id list
  indexed in a loop.
- Fix: `sh_exact` without the list (repeated ids skipped against the last
  one, the four sample points as a bit mask): 30% lighting off, 41% Relit
  with smooth shadows. Walking slot 8 for 60 s at 180 Hz: 180 presents every
  second, no stall, no shed (before: 90, then 60, within seconds).
- Also found: the fast pass's shortcut "plain lookup fully lit means lit" put
  a bright line along the foot of walls facing away from the light (the
  plain lookup's slope bias reaches past the wall); the exact test again
  runs unless both lookups agree, as in the first exact pass. Smooth and
  simple shots now differ only along edges (1217 pixels).
- Cost now, player's level 6 view at 180 Hz: lighting off 38%, Relit 42%,
  SIMPLE 57%, SMOOTH 76% (the exact test decides about 1% of the screen
  there, mostly a floor where the two lookups disagree); the walk held 180.
- Developer: `PSX_SHADOW_NOX=1` (exact test compiled out),
  `PSX_SHADOW_XMARGIN="units fraction"` (self-hit margin, default `2 0.002`;
  tighter margins did not change the wall-foot line), `PSX_ALLOW_PTRACE=1`
  (lets `eu-stack`/`gdb -p` attach under Yama ptrace_scope 1).
Tests PASS (`ttk-near-test`, `ttk-flash-test`, `ttk-live-env-test`); patch
checked against a clean `08ec704a`; Vanilla boots and draws. Limits: SMOOTH
leaves about a quarter of the GPU free at 180 Hz in that view; busier scenes
are not measured.

Work log, 2026-11-11 (GPU breakdown, measurement only): the user found 76%
GPU use too high. Developer `PSX_SHADER_STRIP=exact|shadows|lights`. Level 6 view at
180 Hz: lighting code out 35%; lighting off 39%, Relit 43%, SIMPLE 57%, SMOOTH
76%; exact test out 56%; shadow lookups out 44% (maps on). Scale 2: 33% / 52%
(off / SMOOTH); widescreen off: 32% / 48%. Unused code now costs 2-4 points;
the base is redraw volume, not pixels; shadow lookups (14) and the exact test
(19) follow the pixels. Note 439 section 5.

Work log, 2026-11-11 (optimization pass): the user asked for work through the whole stack, with techniques
other games use, to bring the GPU cost down considerably. A research report (decoupled shading, baked shadowmasks,
silhouette maps, irregular z-buffer and frustum-traced shadows, clustered
shading, shadow caching, register pressure on Pascal) ranked a precomputed
edge bit first. Measured on the player's GPU (level 6 view, 180 Hz, player's
settings; clock-weighted `nvidia-smi` utilization, developer GPU timestamps
`PSX_GPU_PHASES=1`, NVIDIA's assembly dump `__GL_WriteProgramObjectAssembly=1`):
- The cube-face tables `SH_F/SH_R/SH_U` (const arrays indexed at run time) were
  compiled into local memory: 18 stores at the start of every fragment, in
  every mode. Now swizzles (`sh_fru`): SMOOTH 72% -> 57%, SIMPLE 53% -> 48%.
- The exact test inline again (deferring it after the light loop kept more
  state live and cost every mode 3 points): SMOOTH 54%, SIMPLE 45%.
- Widescreen: the native-wide mirror pass scissored the full wide width, so
  every lit pixel of the center was shaded a second time, then overwritten by
  the canonical center copy (`wide_blit_center`). With the fast path the
  mirror now draws once per side margin, scissored to it (developer
  `PSX_WIDE_MARGINS=0` restores the full width): SMOOTH 53.5% -> 41%, SIMPLE
  45% -> 36%. Images match the full-width mirror (50 pixels in the unturned
  view offscreen; on the GPU only the animated fire differs).
- Edge texture (R8 beside the atlas, drawn with each map): pass 1 marks a
  texel whose nearest surface jumps against a neighbor (neither plane,
  followed along the other's ray, meets the other's surface; the tolerance
  grows at grazing rays), pass 2 grows the marks by 4 texels. Creases and the
  inside of many-faced occluders are no edge. SMOOTH runs the exact test only
  on marked texels, for a light bright enough there and meeting the surface
  above ~11 degrees; elsewhere one filtered tap. The shadow mesh buffer holds
  4 RGBA32F texels a triangle (the corners, the unit plane).
- Exact test: one edge plane at a time into a 4-bit mask; a hit counts only
  off the point's own plane (`sh_eps`, developer `PSX_SHADOW_XMARGIN`, default
  1.5 units + 0.05 percent of the distance), which removed a bright line at
  the foot of walls. Checked with original geometry precision too.
- Developer reference: console `light shadows reference` with
  `PSX_SHADER_REFERENCE=1` runs the exact test at every pixel. Pillar view:
  SMOOTH differs from it in 101 pixels of 921,600 (SIMPLE 883).
Result, same view, full clock: lighting off 39% -> 28%, Relit 43% -> 31%,
SIMPLE 57% -> 37%, SMOOTH 76% -> 42%. Shadows over Relit: SMOOTH 33 -> 10
points, SIMPLE 14 -> 6. A 60 s walk in slot 8 at 180 Hz held 180 presents
every second. Per redraw (GPU timestamps): scene about 0.75-1 ms with
lighting off, of it 0.45-0.7 ms in the textured draws; at 1x the scene still
takes about 0.55 ms: the remaining base is the textured PS1 draw itself.
Tests PASS (`ttk-near-test`, `ttk-flash-test`, `ttk-live-env-test`, profile
suite); patch checked against a clean `08ec704a`; Vanilla boots and draws.
Not done (larger designs the research ranked): a world-space shadow cache for
static lamps baked per level; reusing shadow results across the 180 Hz
redraws of one 30 Hz world frame; a cheaper textured PS1 shader.

Closeout, 2026-11-11. User playtest after the optimization pass: the game played
better, with no stutter, including looking out over the whole castle from
high up on the jetpack; GPU use stayed at about 45% or less everywhere, slot 8 included,
with SMOOTH edges. Accepted. Follow-ups on the board: D23J (base cost) and
D41F2 (shadow reuse and cache).

### D41F2 - Lighter shadows: cached and reused

**Status: Done (user-accepted 2026-11-12 with the jobs already closed out; the fixed-lamp cache became the D41M bake). Dependencies: D41F1.** After the
D41F1 optimization pass, SMOOTH shadows add about 10 points of GPU use over
Relit in the level 6 view at 180 Hz (42% against 31%), SIMPLE about 6. The
two larger designs from the D41F1 research (ranks #2 and #4) were left out
of that pass:

- **Reuse across redraws.** The game runs at 30 Hz and Polymorph redraws each
  game frame about six times with a late camera. Shadowed lights only change
  with the game, so the shadow result per surface could be worked out once
  per game frame and reused (or reprojected) by the other redraws.
- **World-space cache for fixed lamps.** For each lamp that does not move,
  work out once which parts of the world it shadows and keep the answer, so
  the shader looks it up instead of testing the shadow map on every pixel.
  Built while the game runs from the loaded level's own geometry (at level
  load, or a lamp at a time as lamps first come into view, with no visible
  pause), so custom maps get it with no authoring step; no per-level files
  ship. Moving things (Duke, enemies, doors, lifts, breakables) keep the live
  shadows; a door or breakable that moves invalidates the lamps it touches.

Measure first (per-program GPU use and the D41F1 timers at 180 Hz), then
build whichever buys more. Acceptance: SMOOTH shadows add clearly less than
today's ~10 points in slot 8 and the level 6 view at 180 Hz, shadows match the
current output (exact reference comparison as in D41F1), no pause at level
load, and Vanilla unchanged. Related: D41G (light lists), D23J (base cost).

Work log, 2026-11-11 (Needs playtest). Measured first (offscreen, UI slot 8,
RELIT, test light, 180 Hz, clock-weighted whole-GPU work): SMOOTH 32%, SIMPLE
23%, shadows off 18%; with the exact edge test compiled out SMOOTH 24%; with
every shadow lookup compiled out 19%. SMOOTH's ~14 points are the lookups
that run (exact test about 8-9, filtered tap and edge fetch about 5), not the
code's presence. Built: **shadow classes per triangle** (framework,
`gpu_gl_renderer.c`, `sh_classify_tri`). Only the static room mesh casts
shadows, so whether a world triangle is in a light's shadow does not depend
on the camera. For each lit world triangle (models excluded) and each
shadowed light in its D41G list, a conservative test on the CPU against the
mesh (the renderer instance's own copy, chunks culled by box and by the
pyramid's faces): **wholly lit** when no mesh triangle enters the pyramid from
the light to the triangle (lifted 3 units off the receiver's plane, edge
contact within 0.25 units outside, triangles inside the map's 4-unit near
plane ignored): the shader skips that light's shadow lookup (a second 32-bit
mask, `a_ln`/`v_lnosh`); **wholly shadowed** when the three rays to the corners
all cross one mesh triangle at least 4 shadow texels inside its edges, within
the map's reach: the light leaves the triangle's list; otherwise the
per-pixel path as before. Results cached per instance (64k entries) by the
quantized world corners, slot, map stamp, mesh generation and reach; new
pairs cost at most 400 us of CPU per light update (developer
`PSX_SHADOW_CLASSIFY_US`). Developer `PSX_SHADOW_CLASSIFY=0` off, `=2`/`=3`
verify (nothing skipped; magenta where the lookup disagrees with the lit /
shadowed class).
- Classes in the slot 8 view: 27% of pairs wholly lit, 20% wholly shadowed,
  53% per pixel; a still view converges in about 10 s, then every pair is a
  cache hit and classification costs no CPU. Walking: about 75% hits, about
  7% of a core per renderer instance for new pairs.
- Correctness (verify modes, 3 frames each): UI slot 2 0 pixels disagree;
  UI slot 8 2 pixels (lit class) and 20 pixels (shadowed class) of 589,824,
  the shadowed ones one pixel wide along the contact edge of the block on the
  boards, where the per-pixel anti-aliased edge let a sliver of light in.
  Matched stills on and off look the same (only fire and water animate).
- Cost, two alternating rounds: whole-GPU SMOOTH UI slot 8 30.9 / 31.0% ->
  27.6 / 28.5%, UI slot 2 27.9 / 29.8% -> 23.5 / 23.8%; GPU timestamps of the
  textured draws per redraw (`PSX_GPU_PHASES=2`, ms x MHz, slot 8) 3038 / 3022
  -> 2685 / 2575, against about 1050 with shadows off: the shadows' own cost
  down 20-25%. SIMPLE mixed (lower in 2 of 4 pairs). 180 presents a second
  in every run, CPU unchanged once converged.
Not met yet: "clearly less than ~10 points" is only partly reached (SMOOTH
over off about 14 -> 11 points in slot 8 offscreen); the per-pixel half holds
large triangles that really straddle a shadow edge. Not built: reuse across
the redraws of one game frame and a world-space shadow cache per lamp (the
next steps if more is needed). Real-display figures wait for the user. Needs
the user's playtest.

### D41G - Light scale and cost

**Status: Done (user-accepted 2026-11-12 with the jobs already closed out). Dependencies: D41A.** Clustered light lists (Ironwail) when
lights exceed a few dozen; lighting for untextured polygons (G3/F3), a policy
for sprites and translucent faces (emissive or lit); measured cost per frame
at 120/180/240 Hz on busy levels. Acceptance: measured budgets and no
regressions on the D17 performance routes.

Work log, 2026-11-11 (first part, stopped by the driver hang). Light lists per triangle
(framework, `gpu_gl_renderer.c`): each lit triangle carries a 32-bit mask of
the lights whose sphere of reach meets its bounding box (worked out when the
triangle is queued; margin 0.2% + 2 units), and the textured shader's light
loop visits only those, in the same order (GLSL 3.30 shift loop; `findLSB`
needs 4.00 and broke the first build). Developer `PSX_LIGHT_MASK=0` lists
every light (the D41A loop); `PSX_LIGHT_STATS=1` logs lit triangles and
lights listed/kept. Evidence so far: image A/B at UI slot 2 with a test
light, mask on against off, identical (0 pixels; only the FPS overlay
differs between any two runs); in UI slot 8 a lit triangle keeps 1.6 of 10
listed lights, in UI slot 2 almost none of 5. First 180 Hz A/B (headless,
one round): RELIT + SMOOTH 20.8% -> 18.3% and ENHANCED + SMOOTH 25.9% ->
23.3% in UI slot 2; the second round was contaminated by an orphaned test
game and stopped when the NVIDIA modeset driver hung (D23K log). Not done:
clean repeated A/B, 60 s walk at 180 Hz, the other D41G items (untextured
polygons, sprites, translucent faces, budgets).

Work log, 2026-11-11 (continued; Needs playtest). All runs offscreen on the
player's GPU (SDL offscreen, `RATE=180`, the player's profile copied
read-only, a test light ahead of Duke; monitor off, and no real-display runs
after the morning's driver hang), one launch at a time with the driver log
checked before and after each. Lab `recomp/analysis/d41f2/lab.py` (local).
- Clean A/B, light lists on against `PSX_LIGHT_MASK=0`, two alternating
  rounds, whole-GPU work weighted by clock: UI slot 2 RELIT + SMOOTH 30.6 /
  32.9% -> 27.0 / 27.0%, ENHANCED + SMOOTH 29.1 / 30.6% -> 23.4 / 27.5%, RELIT
  with shadows off 25.7 / 22.6% -> 21.9 / 21.3% (a lit triangle keeps 0.07 of
  3-6 lights); UI slot 8 RELIT + SMOOTH 33.5 / 33.9% -> 32.1 / 31.8%, ENHANCED
  + SMOOTH 30.0 / 30.2% -> 28.7 / 28.4% (2.4 of 6 lights kept). Lower in 10
  of 12 pairs; the two exceptions (slot 8, shadows off) ran at 1350-1800 MHz,
  where the clock weighting is least reliable. 180 presents a second in every
  run.
- Census (`PSX_LIGHT_STATS=1`, new counters), slot 8 at 180 Hz: 154,000
  untextured (G3/F3) triangles in 5 s, none with world positions: they are
  the HUD, fades and effects, not world geometry, so there is nothing to
  light. Translucent world faces already take the light (15,000 lit in 5 s:
  the lit flag never excluded them). Sprites (rectangles) carry no world
  position and stay as drawn (emissive), which is the policy.
- Budget, UI slot 8, RELIT + SMOOTH, light lists and D41F2 classes on: a 60 s
  walk, turn and fire at 180 Hz held 177-181 presents and 58-60 game fields
  every second; redraw validation clean (0 bad). Whole-GPU 28-34% (clock
  weighted, offscreen: no window present or compositor).
- Clustered lists (Ironwail) are not needed at this scale: at most 32 lights,
  culled per triangle on the CPU, as note 444 section 4 found.
- Vanilla boots, loads a savestate and draws (no light code runs).
Not done: the D17 performance routes and real-display figures (need the
user present; see the driver hang); 120 and 240 Hz budgets. Needs the user's
playtest.

### D41M - Baked lighting for fixed lamps

**Status: Done (user-accepted 2026-11-12, closeout authorized; full build 2026-11-11; acceptance pass 2026-11-12, [note 446](../documentation/446-d41m-baked-lamps.md) sections 6-8). Dependencies: D41F2, D41G.**
User, during the 2026-11-11 playtest of D41G and D41F2 in the level 3
corridor of UI slot 9: the area had become unplayable, and the lights turned
on and off along the corridor; the user asked for the lamps to be
reimplemented in a much more lightweight way, optimized to the highest
standard possible.
Build new rather than tune the live path further.

Evidence (session log 2026-11-11 16:20, real display, 180 Hz): the game held
60 frames/s, about 180 presents/s and full audio, but with 12-13 lights in
view the redraw workers fell behind again and again and redraw-only turned
off for 45-50 presents (about a quarter of a second) at a time while
walking, so motion kept switching between 180 Hz and repeated frames. With
`light mode original` the long gaps stopped; with the lights back they
returned at once. `light shadows off` helped only a little (user). Each
redraw worker used 75-83% of a core there (about 40-50% on level 2) and the
GPU about 52% at full clock. The popping is the 16-lamp shadow cut and the
nearest-lights selection changing as Duke walks.
Offscreen A/B at that spot (private copy of the save, 180 Hz, slow turn,
shadows on): GPU work 26.2% with D41G light lists and D41F2 shadow classes
both off, 22.7% with light lists only, 21.8% with both; ORIGINAL 17.8%.
Worker CPU about 45% each in every case, so D41G/D41F2 did not cause the
corridor problem. The offscreen turn did not reproduce the fallbacks; they
come with walking, where the lamp set keeps changing.

Why it is expensive now: every fixed lamp is a live light with live shadow
maps, evaluated per pixel in every redraw, three redraws per game frame at
180 Hz. The level's lamps come from fixed per-level light files and only
the static room meshes cast shadows, which is the case baked lighting exists
for (Quake lightmaps and light styles; modern engines bake static lights and
keep few dynamic ones).

Plan:
1. Research and design note: lightmaps over the room meshes against a light
   volume against per-lamp stored shadow maps; how each drawn PS1 triangle
   is matched to its room-mesh surface (the host world corners and the
   static shadow mesh of D41F); texel density; memory; bake at level load
   or offline next to `recomp/assets/lights/levelNN.lights`, cached and
   invalidated when a light file changes; how Quake-style light styles keep
   TTK's animated lamp tables, signs (D41D1), broken lights (D54) and
   traffic lights (D55) working (one baked channel per animated lamp,
   scaled live).
2. Prototype on level 3 (UI slot 9 corridor), compared against the current
   live path in images and in cost.
3. Full implementation: fixed lamps baked with their wall shadows; the live
   path only for shots, blasts, muzzle flashes, Necro blasts, fire and moving
   lights, few at once; Duke, enemies and props still lit by the baked lamps
   (sampled from the bake or a light volume).

Acceptance: the UI slot 9 corridor and the D17 routes hold 180 Hz while
walking with no redraw-only fallbacks caused by lighting, at 120 and 240 Hz
as well; dynamic lighting costs at most a few GPU points over ORIGINAL in
every lit level; no lamp popping anywhere; the look matches the current
lighting in matched before/after shots (user review per level); level loads
not noticeably slower; ORIGINAL, Classic and Vanilla unchanged; measured
headless, then confirmed by the user on the real display.

Work log, 2026-11-11 (design note and level 3 prototype; needs review).
Note 446. Prototype, off by default (`DNTTK_LAMP_BAKE=1`, console `light
bake on|off`): lightmaps over the static room mesh with the live shader's
own lamp term and ray-cast walls, two-sided charts, steady lamps summed
and the four strongest varying lamps of each face as live channels, cached
per level; surfaces reach the redraw workers through a map shared before
they fork; a shared, reference-counted store and a spread-out upload for
the three renderer instances. Level 3: 12,457 faces, atlas 90 MB a
renderer at 32 units, 3.3 s first bake, 55 ms from the cache. Pictures: near
Duke baked and live match closely; down the corridor the bake is brighter
(lamps the live path cuts now light their stretch). Cost: textured draws a
redraw at 180 Hz, still corridor view, live 4.7-5.2 ms, baked 4.7-4.9 ms,
ORIGINAL 3.3 ms: no GPU win, the lighting cost is the shader's lighting
layer, not the lamps (D41G leaves 0.46 lamps a lit triangle). Walking the
corridor the redraw workers sit at 94-100% of a core in every lighting
mode, ORIGINAL included: the stutter is D23N's. Fixed on the way: the
redraws' draw-time state outgrew its 8 KB slot (16 KB, and a log line);
the bake's uniform locations. Recommendation and the design choices for
the user in note 446 section 2 and "Recommendation".

User decisions, 2026-11-11: after the playtest the user preferred the
baked look (the lamps looked brighter) and, once told the bake keeps
every lamp on and stops the popping (no performance gain), chose to finish
the bake. Design choices: lamp reach fixed per lamp (its own room's
Relit reach); shadow edges at 32 units; walls always stop baked lamps,
also with SHADOWS off. Full build: every lit level, models lit from the
bake (no shadow slots for fixed lamps), default in RELIT and ENHANCED,
matched before/after shots per level for the user, ORIGINAL/Classic/
Vanilla unchanged.

Work log, 2026-11-11 (full build, Needs playtest). With the user's choices
(lamp reach fixed per lamp, 32-unit shadow edges, walls always stop baked
lamps): the bake is on by default in Enhanced and Relit on every level
(`light bake off` / `DNTTK_LAMP_BAKE=0` keep the live lamps); with SHADOWS
off the room mesh is still built for it; the live lamps that light models
carry the reach the bake used; the emulation thread's renderer uploads the
lightmap once and the render threads adopt its textures (level 3 peak GPU
memory 1980 -> 1840 MiB); a same-level savestate load keeps the bake (it
was switched off for half a second and re-taken from the cache at every
load). Levels 0, 1, 2, 3, 6 (every level the saves reach): first bake
1.7-8.2 s in the background, then 8-67 ms from the cache; matched baked and
live shots per slot in `research/before-after/D41M/` (local) look alike.
Not built: models from a light probe (they keep the live, shadowed lamps;
an unshadowed probe would light through walls), the baked-only shader
variant. GAME_MANUAL: Baked lamps paragraph. Note 446 section 6.

User decision, 2026-11-11 (after the playtest): the leanest option: keep the
bake and fix the leaks. Fixed lamps stay baked (soft
32-unit edges, no live shadow maps for them); next step is to find and fix
the light slivers reported in the user's UI slot 10 and 7 saves (first
confirm the bake is the cause, `light bake off` against on, against the
D23O shadow classes).

Work log, 2026-11-11 (light slivers fixed, Needs playtest). Confirmed on
private copies of UI slot 10 (level 6: a lit strip up a wall corner) and UI
slot 7 (level 3: one lit floor triangle): both show with the bake on, also
with SHADOWS off (so not the D23O shadow classes, which only run with
shadows on), and vanish with `light bake off`. Two bake leaks, both fixed in
the bake itself (no new pass, no runtime cost beyond one clamp a pixel):
1. A chart covers only the part of its face a lamp reaches, but the shader
   sampled the whole face, so the rest of the face read (and filtered into)
   whichever chart lay next to it in the atlas: whole triangles and strips
   lit by unrelated lamps. Each chart's size now goes in its record's spare
   slot and the shader clamps the lookup inside the chart (its unlit
   border). Fixed both reported spots.
2. Texel samples were clamped exactly onto the face's edges, so where a
   face meets a wall or floor the visibility ray started on that surface's
   plane, whose hit was ignored: a thin lit seam along wall feet (seen in
   the sweep, UI slot 8). Samples are now pulled 2 units into the face.
Bake cache version 5 (every level rebakes once; stale caches removed).
Evidence: sweep of all 12 slots, four directions each, baked against live,
before and after; `research/before-after/D41M/slivers/` (local).
`ttk-near-test`, `ttk-flash-test`, `ttk-live-env-test` PASS. Note 446
section 7. Remaining: the user's check of the two saves and play in general.

User playtest, 2026-11-11 (after the fix): the patch of light was gone
(UI slot 7), the light sliver was gone (UI slot 10), and the light slivers
were gone on UI slot 2's level. Other
findings of that playtest went to D41N, D41O, D50D and D23S.

Work log, 2026-11-12 (acceptance pass, Needs playtest; note 446 section 8).
The leaks are fixed and confirmed, so this pass checked the remaining
acceptance points offscreen and removed what still showed when a level's
bake appears. Lighting cost: ORIGINAL against RELIT (baked) at 180 Hz on
levels 0, 1, 2, 3 (corridor included) and 6, alternated twice: within run
noise both ways, 180 presents/s throughout. Corridor walk (UI slot 9):
119-120, 179-180 and 238-240 presents every second at 120, 180 and 240 Hz,
no redraw-only switch-offs. First visit: the bake now uses half the logical
CPUs (at most 8, lowest priority) with the largest charts first, so the
live-to-baked switch comes sooner (level 0 8.3 -> 5.1 s, level 3 6.3 -> 3.6
s; byte-identical bake files; game pace unchanged during the bake); and the
switch no longer hitches: the first draws sampling the new atlas blocked the
emulation thread about 65 ms, gone with immutable texture storage
(`glTexStorage2D`). Also fixed: the lamp count had dropped out of the bake
key into a comment. New developer switches: `PSX_GL_DEBUG=1` (driver
messages), `PSX_BAKE_TEXSTORAGE=0`, `DNTTK_LAMP_BAKE_CACHE`,
`DNTTK_LAMP_BAKE_THREADS`. Remaining: the user's look and feel check per
level, including whether the first-visit switch is visible; real-display
figures. Not built (no measured need): model light probe, baked-only shader
variant.

Accepted 2026-11-12 on the real display. Look and smoothness in UI slots 2,
7, 9 and 10: btop peaked at 40% on slot 2. First-visit switch: the level 3
bake file deleted, UI slot 9 loaded; the file was rebuilt (same size) and the
switch showed no hitch; the user reported it and the gameplay working perfectly.
Done; closeout authorized.

### D41N - Moving live lights without shadow-map churn

**Status: Done (user-accepted 2026-11-12, closeout authorized; fixed 2026-11-12; [note 450](../documentation/450-d41n-moving-lights-d23s-console.md)). Dependencies: D41M.**
User (playtest 2026-11-11, UI slot 6, Necros underwater on the level of
UI slot 2): GPU up to 70% while the Necros fire many projectiles, dropping
into the 20s as soon as the Necros are killed; gameplay stayed smooth. The biomask Necros of UI slot 12 also fire but the GPU stays
at 25-30%.

Measured (offscreen, 180 Hz, private card copies, 10 s each): UI slot 6
62% mean (74% peak) with 12-15 live lights; the "other" GPU phase (shadow
work) 3.7-4.0 ms a redraw; SHADOWS off 27% ("other" 0.02 ms); light mode
ORIGINAL 23%. UI slot 12: 24.5% with no live lights at all (its Necros'
projectiles carry no light), "other" 0.27 ms. So the cost is the shadow maps
of moving projectile lights (each a new cube map as it flies), not the bake.

Options for the user (look choice): projectile lights unshadowed (leanest;
Duke3D/Polymer-style glow, may light through a thin wall near the bolt);
or shadowed only for the few strongest/nearest, at a lower map size;
or a cap on shadowed moving lights per frame. Acceptance: UI slot 6 holds
within a few points of the same view without projectiles; ORIGINAL,
Classic and Vanilla unchanged.

User decision, 2026-11-12: pick the leanest option, starting with
unshadowed projectile lights, shadows only if the look clearly needs them;
then sweep other heavy fights and effects for the same churn and fix it at
the source; measure at 120, 180 and 240 Hz.

Work log, 2026-11-12 (Needs playtest). Cause confirmed: a moving light got a
new shadow slot every tick (slots are keyed by position), so each bolt in
flight needed a fresh cube map 60 times a second, drawn again in every
renderer process; out of maps, the rest went dark for the tick. Research
(note 450 section 4): Doom 3's effect-light materials are `noshadows`,
EDuke32 Polymer never shadows its point (effect) lights, Unreal does not
cache moving lights' shadows. Change: only lights that hold still cast
shadows (lamps, screens, prop lamps, blasts, test lights); rounds, bolts and
flames in flight and burning objects glow unshadowed, as muzzle flashes and
sparks always did. Session toggle `light shadows moving on|off` for
comparisons; `light shadows` reports new slots. Results, UI slot 6 with the
Necros firing: 120 Hz 48.6% -> 17.1%, 180 Hz 61.4% -> 22-24% (no bolt
lights 19-22.5%), 240 Hz 72.6% -> 30.1%, real display (180 Hz, windowed)
64.3% -> 25.6-28.3%, steady with no peaks; presents held at the rate. Sweep:
freezer 43% -> 35%, energy weapon 46% -> 42%, flamethrower on a burning
Necro 38-47% -> 24-27%, RPG 36% -> 35%; no moving maps are made any more;
blasts keep one map each (unchanged). Look: matched UI slot 6 replays and
flamethrower shots look the same (fire slightly fuller, as no flame light
goes dark), `research/before-after/D41N/` (local). ORIGINAL, Classic and
Vanilla unchanged (no lights published there). GAME_MANUAL Shadows
paragraph updated. Remaining: the user's look check; an unshadowed moving
light can light the far side of a thin wall it passes (not seen in shots).

Accepted, 2026-11-12. After playing, the user reported a large improvement in resource use, with a significant drop in GPU use in regular gameplay. Closeout authorized.

### D41O - Shadow setting names after the bake

**Status: Done (user-accepted 2026-11-12, closeout authorized; [note 451](../documentation/451-d50b-d50c-saves-and-the-pit.md)). Dependencies: D41M.**
User (UI slot 8): the shadows were still blurred at the edges, not like the
sharp ones made before, GPU 20-24% there; if they stay, the Shadows setting
should probably be renamed. Fixed lamps are
baked (soft 32-unit edges) whatever the setting; SHADOWS SMOOTH / SIMPLE now
only change live lights (shots, blasts, projectiles). Rename or regroup the
options so they say what they do (and GAME_MANUAL), user to choose wording.

Work log, 2026-11-12 (Needs playtest). OPTIONS > DISPLAY > SHADOW EDGES is
now **LIVE SHADOWS**, choices **SHARP** (was SMOOTH, default) and SIMPLE,
help line "BLASTS AND FLICKERING LAMPS. STEADY LAMPS ARE BAKED". The stored
profile values stay `smooth`/`simple` (no schema change, saved settings and
`--shadow-edges` keep working); the launcher help and the settings summary
say LIVE SHADOWS / sharp. Console: `light shadows sharp` (alias of smooth),
and `light shadows` reports `sharp edges`. GAME_MANUAL section rewritten:
what the setting covers (blasts and lamps that change: flickering, pulsing,
traffic lights, breakable), that baked lamps keep their soft edges.
Verified: build, `test_player_profiles` (136 tests) pass; the in-game
OPTIONS > DISPLAY page shows LIVE SHADOWS: SHARP with the new help line
(offscreen shot, local). Wording is the agent's proposal; the user may pick
other words. [Note 451](../documentation/451-d50b-d50c-saves-and-the-pit.md).

Accepted with D50B and D50C, 2026-11-12; the wording stands.

### D41P - Models lit from the bake

**Status: Done (accepted and closed 2026-11-14, [note 470](../documentation/470-d41r-d41p-d23y8-field-laptop.md) section 2; rescoped 2026-11-12). Dependencies: D41M, D41O.**
User, 2026-11-12: shadows on game geometry were blurred at the edges while
those on the character were still sharp, and in the playtest the smooth
shadow on Duke's gun still showed. Since D41M, fixed
lamps are baked for walls and floors (soft 32-unit edges, one lookup a
pixel), while models (Duke, his first-person weapon, actors, props) are
still shaded by those lamps live, with LIVE SHADOWS edges.

Rescoped with the user the same day: the mismatch itself is fine; the
cheapest shading possible is preferred, and the user agreed to try it.
Reference: Duke Nukem 3D's Build engine, where mappers authored a shade per
floor, ceiling and wall and sprites took the shade of the sector they stood
in, with no lighting work at draw time.

Work:
1. Measure (lab, 180 Hz, UI slots 2, 8 and 9, the player's profile) what
   live fixed-lamp shading of models costs: GPU per frame with it as now
   and with fixed lamps removed from model shading.
2. If the cost matters: models take fixed-lamp light from the bake where
   they stand (sampled at the model or per vertex), like Build sprites;
   live lights (shots, blasts, flickering and moving lamps) keep shading
   models as now. If it does not: record the measurement and close.

Acceptance: the measurement recorded; if built, GPU at 180 Hz lower by the
measured amount, models brighten and darken smoothly through baked pools of
light (matched before/after shots), live lights unchanged, Vanilla and
Classic unchanged.

Work log, 2026-11-14 (Needs playtest), [note 470](../documentation/470-d41r-d41p-d23y8-field-laptop.md) section 2. Measured first (GPU per
redraw, `PSX_GPU_PHASES=2`, scene ms x GPU clock, offscreen at 180,
developer `DNTTK_D41P`): baked lamps without shadow maps -5.4% / -7.4% /
-7.8% (UI slots 2, 8, 9), baked lamps left off models +2.7% (noise) / -12.1%
/ -11.6%, all live shadows off -2.2% / -11.7% / -8.8%. It matters, so built
after Quake's `R_LightPoint` (user 2026-11-14 pointed at the Quake and
Hexen II ports on the laptop): when a bake goes live its job rasterizes the
level's floor faces into a 128-unit grid shared with the redraw workers
(`lamp_bake_map.cpp`); each model mesh draw (`near_clip.cpp`, the GTE
translation as origin) takes the baked surface of the nearest floor at or
below it for its corners (framework `psx_mod_gpu_host_vertex_world_normal_surface`,
a 9-word kind 6 stream record); the renderer then leaves the baked lamps out
of that triangle's light loop and adds the floor's bake (the shader reads the
floor chart from the fragment's side of the plane). Live lights still light
models directly. Developer `DNTTK_MODEL_BAKE=0` restores the live lamps.
Result, 3 interleaved runs each: UI 8 -9.9% (raw 9.94 -> 9.58 ms), UI 2
-2.7%, UI 9 within the noise; in UI 8 the lit triangles with a bake surface
198,544 -> 238,036 a 5 s window. Matched still pictures: 0.00-0.87% of
pixels changed, the weapon and arms barely by eye. The baked lamps keep
their shadow maps for the unbaked surfaces (water, fills): giving those the
bake too would drop the maps (measured -5% to -8%), a follow-up. Playtest:
models walking through lamp pools (the town, UI slot 8).

Work log, 2026-11-14 (Done). User-accepted as the next incremental performance step; closeout authorized. Closed with the build as measured
above. The follow-up (the unbaked surfaces, water and fills, from the bake
too, so baked lamps need no shadow maps at all, measured -5% to -8% of the
GPU scene work) is not part of this job; propose it as its own job when
selected.


### D41P2 - Fixed lamps only through the bake

**Status: Done (user-accepted 2026-11-14; closeout authorized; [note 471](../documentation/471-d41p2-d41s-d23n2b-field-laptop.md) section 1). Dependencies: D41P.**
User request, 2026-11-14 (a D41P follow-up, added to the board as its own job
first): unbaked surfaces (water, fills) take the fixed lamps from the bake
too; then baked lamps draw no shadow maps at all. Measure first (note 470
measured -5% to -8% GPU scene work), then matched before/after pictures in UI
slots 2, 8, 9 and DUKE HILL from the slot 5 copy. Baked lamp shadows on walls
must look the same; SHARP, SIMPLE, OFF, Classic, ORIGINAL and Vanilla
otherwise unchanged.

Acceptance: what still shades the fixed lamps live gets them from the bake;
the fixed lamps then leave the live light list (no shadow map, no shader
loop); the GPU cost measured before and after on the field laptop; matched
pictures in UI slots 2, 8, 9 and DUKE HILL's town; the bake on walls
unchanged; the other modes unchanged.

Work log 2026-11-14 ([note 471](../documentation/471-d41p2-d41s-d23n2b-field-laptop.md)
section 1): measured first. A census of lit polygons (developer
`DNTTK_BAKE_CENSUS=1`) showed water is not lit at all and every world face
has its bake; what still took the fixed lamps live was flat prop faces (1-3%
of lit polygons) and meshes whose origin found no floor (UI 2: about 8% of
model polygons; room-attached meshes at their room's corner). Built:
`near_clip.cpp` gives those the floor under the polygon's own center (a
flat face sent with its face normal so the shader reads the floor's lit
side), `lamp_bake_floor` searches the 8 cells around a cell with no floor
(UI 2 no-floor share 8% -> 3%, UI 8, 9, DH5 0); `lamp_bake.inc` then leaves
the fixed lamps out of the live list whenever the bake shows (no shadow
candidacy, no shader loop; note 470's `nolamps` mode is now the default;
developer `DNTTK_D41P=live|noshadow`, `DNTTK_POLY_FLOOR=0`). Counts
(`DNTTK_SHADOW_COUNT=1`, SIMPLE): fixed lamps in the list with a map before
10 / 5 / 12 / 10 (UI 8, 2, 9, DH5; DH5's 18 lights overflowed the 16 slots),
after 0. GPU per redraw, offscreen at 180, 3 interleaved runs: at the
player's OFF within the noise (scene ms 12.96/12.97, 9.57/9.47,
13.37/13.46, 9.24/9.35); at SIMPLE UI 2 -7.7%, UI 8 -6.5% (ms x clock), UI 9
and DH5 within the noise; CPU unchanged. Pictures (matched stills): UI 2 and
DH5 identical in OFF and SIMPLE, UI 9 identical in OFF; UI 8 the blood pools
on the floor now take the floor's bake (0.8% of pixels darker), UI 9 SIMPLE
1.3% of pixels slightly brighter; the baked shadows on walls unchanged.
Vanilla, Classic and ORIGINAL: no bake, unchanged by construction. Needs
playtest.

- 2026-11-14 closeout: user playtest; user-accepted. Done.

### D41Q - Chandelier flames sit on their candles

**Status: Done (user-accepted 2026-11-17; [note 436](../documentation/436-d41l-saloon-light.md) section D41Q). Dependencies: D41L.**
User, 2026-11-12 playtest: the flames on the chandelier were not centered on
the candles. The chandelier's flame glows (D41L,
`prop_lights.cpp` prop glows) are drawn offset from the candle tips. Work:
measure each candle tip on the chandelier model in game space, place each
flame quad on its tip (including the chandelier's turn and sway), and check
from several angles and distances, first and third person. Acceptance: in a
matched before/after pair from the same spot, each flame sits on its candle;
no cost at 180 Hz; Vanilla and Classic unchanged.

Work log, 2026-11-17 (Needs playtest), [note 436](../documentation/436-d41l-saloon-light.md)
section D41Q. Measured: each arm plane maps texture u 96 (outer corner) to
u 127 (column); the candle is texel column u 100 (center 100.5) with its tip
on the top row (y -212), so it stands 26.5/31 of the arm out, radius 766.
D41L placed the flames at radius 795 (u 99.5), one texel (29 units) outward.
In game (offscreen, level 1 saloon, private card copy) the flames stood on
the outer edge of each candle top or past it, worst from below. A second
cause showed from below: the flames were screen-aligned, so looking up they
stood along the screen's up instead of the candle's and their tips drifted
off the candle line. Built: the candle point is the measured fraction of
each arm (`candle_at_u`, so it follows the model), and flames are upright
billboards (`PropGlow::upright`, `near_clip.cpp` `prop_glows`): they stand
along the prop's own up axis as transformed (turn and sway included), face
the camera about it, and shorten when seen along it (not below 40%). Plain
billboards (halos, stove bloom, pickups) compute the same corners as
before. Matched before/after from one savestate spot (third person, below,
steep and side views), `research/before-after/D41Q/` (local): each flame
now sits on its candle top. Cost: one extra vertex transform per flame (12
per chandelier in view), not measured on the player's GPU. Vanilla and
Classic: the glows are gated by `visuals()` as before. Limit: a candle is a
texel strip on a flat arm plane; seen edge-on it disappears in the original
model and its flame then burns alone (both builds). Unit tests 260 OK,
`ttk-near-test` and `ttk-input-test` pass. Playtest: the saloon in level 1,
first and third person, look up at the chandelier from below and from the
side.

Work log, 2026-11-17 (Done). User accepted. Closed
with the build as described above; the edge-on lone flame stays a known limit.

### D41R - Live shadows off

**Status: Done (accepted and closed 2026-11-14, [note 470](../documentation/470-d41r-d41p-d23y8-field-laptop.md) section 1). Dependencies: D41F1, D41O.**
User request, 2026-11-14: a quick frame-rate win for low-end systems, the
ability to turn shadows off in Polymorph. Today OPTIONS > DISPLAY > LIVE SHADOWS has
SHARP and SIMPLE only; turning shadows off exists only as the session
console command `light shadows off`. Steady lamps are baked (D41M) and keep
their wall shadows either way, so OFF only removes the shadow maps of live
lights (blasts, flickering, pulsing and breakable lamps) and the live
shadow work for models (see D41P).

Work:
1. Measure before building (no code): on the field laptop, D23Y6 lab, the
   player's settings at FRAME RATE 120, DUKE HILL from the UI slot 5 card
   copy and UI slots 2, 8 and 9, interleaved A/B of `light shadows off`
   against SIMPLE (game median and lowest tenth, presents, screen fresh,
   CPU clock, GPU busy). Note 469 section 2 has the baseline: lowest tenth
   51-54 at a steady 60 there, 57.1 with LIGHTING ORIGINAL.
2. If it helps: add OFF to LIVE SHADOWS (saved, `--shadow-edges off`,
   terminal settings), the console and menu kept in step; decide with the
   user whether the SIMPLE graphics grade uses it. Manual entry.
3. Acceptance: OFF draws no live shadow map; matched pictures show only
   the live-light shadows gone (baked lamp shadows unchanged); SHARP and
   SIMPLE unchanged; Classic, ORIGINAL and Vanilla unchanged.

Work log, 2026-11-14 (Needs playtest), [note 470](../documentation/470-d41r-d41p-d23y8-field-laptop.md) section 1. Session on
the field laptop (first of D41R, D41P, D23Y8, D23Y5, D23Y7, D23N2B). Host
quiet. Measured first, `DNTTK_SHADOWS=off` (as the console `light shadows
off`) against SIMPLE, interleaved on the real display at the player's
settings at 120, 3 runs each: DUKE HILL's town (UI slot 5 copy) game lowest
tenth 55.3 -> 57.0, presents median 43 -> 59, screen fresh 74.1% -> 80.7%;
UI slots 2, 8 and 9 already near 60, within the noise. Held at a steady 60
in the town: game lowest tenth 51.7 -> 56.5, CPU clock 2.05 -> 2.20 GHz,
emulation thread 91% -> 87%. Built: LIVE SHADOWS SHARP / SIMPLE / OFF (saved
`off`, `run.py --shadow-edges off`, the terminal settings line), OFF draws no
live shadow map (`shadow_edges_off()` in `light_shadows.inc`); the console
`light shadows off` now sets OFF for the session (not saved), `light shadows
on` forces them on as before. SHARP, SIMPLE and the GRAPHICS grades
unchanged; the player's saved settings untouched. Pictures: with a test live
light its shadows go (1.0% of pixels), without it the town matches SIMPLE
(0.04%); baked lamp shadows on walls unchanged. Unit test extended
(`--shadow-edges off`, Vanilla still gets `simple`). Manual: OPTIONS >
DISPLAY > LIVE SHADOWS. Not checked by eye: the menu row (scripted keys do
not reach the pause menu offscreen). Playtest: OPTIONS > DISPLAY > LIVE
SHADOWS OFF in DUKE HILL's town.

Work log, 2026-11-14 (Done). User-accepted as the next incremental performance step; closeout authorized. Closed with the build as measured
above; the user accepted it without a further report. Remaining ideas move
to D41S (planar model shadows and glows for LIVE SHADOWS OFF).


### D41S - Quake-style model shadows and glows

**Status: Done (user-accepted 2026-11-14; [note 471](../documentation/471-d41p2-d41s-d23n2b-field-laptop.md) sections 2 and 2a). Dependencies: D41R, D41P.**
User, 2026-11-14: Quake Alkaline manages lighting and shadows on this
computer, so the user asked for basic lighting and shadow effects if they
fit. The Quake and Hexen II ports the user plays on the field
laptop light with baked lightmaps, unshadowed dynamic lights and, for
characters, planar shadows: the model flattened onto the floor under it and
drawn dark and translucent (`r_shadows`, Alkaline at 0.6 with a ground
check); Hexen II adds glows (additive halos at flames and missiles,
`gl_glows`). With LIVE SHADOWS OFF and D41P we have the first two.

Work: (1) planar shadows for Duke (third person), enemies and props, from
the floor D41P finds, dark and translucent, no shadow maps; (2) glows at
flames and missiles if the first-person view benefits; (3) measure on the
field laptop (DUKE HILL's town, UI slots 2, 8, 9) at FRAME RATE 120 and 2x.
Acceptance: the user can choose it with LIVE SHADOWS OFF, measured within
the D23Y7 budget, Vanilla and Classic unchanged.

Work log 2026-11-14 ([note 471](../documentation/471-d41p2-d41s-d23n2b-field-laptop.md)
section 2; user brief: learn from Ironwail/QSS-M and Hammer of Thyrion on this
laptop; measure the cost at the player's settings at 120; each effect gets its
own setting if it costs anything; matched pictures; manual entry). Built for
LIVE SHADOWS OFF (Polymorph, ENHANCED or RELIT): MODEL SHADOWS
(`near_clip.cpp` `model_shade`): each enemy mesh flattened along a fixed
direction onto the plane of the floor under its lowest point (the D41P grid
now keeps each floor's slope), drawn half dark from a black semi-transparent
texel, depth-tested above the floor; a ground check per corner (the floor
under it on that plane within 24 units, own cell only) stops the shadow at
ledges and pits; a mesh's faces ranked a tenth of a unit apart in depth so
overlaps darken once (the PS1 mask bracket drew nothing: the GL renderer's
stencil keeps stale mask bits). GLOWS (`scene_glows`): an additive halo at
each flame and glowing shot in flight, tinted by its light. Settings:
OPTIONS > DISPLAY > MODEL SHADOWS, GLOWS (ON default), `--model-shadows`,
`--glows`, schema 75, manual. Cost at the player's settings at 120 (real
display, 3 interleaved runs): game frames unchanged (lowest tenth e.g.
three enemies 56.9 -> 57.4, DH5 56.7 -> 57.8); presents vary both ways with
the governor; GPU per redraw offscreen within the noise (three enemies
11.09 -> 11.14 ms). Pictures: the enemy's shadow on DUKE HILL's street
(0.57% of pixels darker, nothing else). Not covered: Duke (third person),
pickups and props cast none; RPG rockets have no glow; the menu rows not
driven by eye. Needs playtest.

- 2026-11-14 playtest (user): model shadows show under enemies; the flamethrower glow works; GLOWS OFF and MODEL SHADOWS OFF are kept after a relaunch; baked lamps (D41P2) confirmed. Bug: MODEL SHADOWS OFF did not remove the shadows until a relaunch, because the effects are drawn by the forked replay workers, which keep their own copy of the settings. Fixed: leaving a screen with MODEL SHADOWS, GLOWS or LIVE SHADOWS changed restarts the workers (`game_menu.cpp` leave_screen, as the control scheme already did). Built; not yet retested in the menu. Also reported: no model shadows in the pause menu's frozen frame (not investigated).

- 2026-11-14 D41S2 ([note 471](../documentation/471-d41p2-d41s-d23n2b-field-laptop.md) section 2a). The user proposed a cheaper model shadow, like the cheap sprite circle already under Duke, and approved it. MODEL SHADOWS is now SHAPE / ROUND / OFF (`--model-shadows on|round|off`, no schema change, manual updated). Duke's shadow is drawn by the game, not by a host mesh; measured in a picture as a hard-edged oval at about 55% (PS1 mode 0 over black). ROUND draws the same under each enemy: a 12-sided fan of the planar shadow's black patch on the floor's plane. The enemy is the object in s3 at the actor draw (callers 0x80033778 and 0x80034448). Its size comes from the limbs' reach in the image before, and the ground check works per wedge. A subtractive soft version was tried and dropped (black center, red rim on sand). Pictures: a neutral oval matching Duke's. **Correction:** the first D41S cost runs (offscreen and real display) were void: the launcher overrode the lab's `LAB_DNTTK_MODEL_SHADOWS`/`LAB_DNTTK_GLOWS`, and every "off" run logged both on. Redone offscreen at 180 with the modes in the lab's profile copy (each run's settings line checked, 3 interleaved runs per mode). Raw scene ms, none / SHAPE / ROUND / glows only: DH5 + 3 enemies 11.55 / 11.58 / 11.64 / 11.43, DH5 9.50 / 9.49 / 9.62 / 9.53, UI 8 9.22 / 9.25 / 9.25 / 9.27. That is within the noise (spread 5-7%); ROUND is not measurably cheaper than SHAPE. Still to do: the real-display check at 120 (needs the player away), the menu rows by eye, the pause menu frame. Needs playtest.

- 2026-11-14 closeout: user-accepted. Done. The pause menu frame and the real-display cost at 120 move to D41S3.


### D41S3 - D41S follow-ups

**Status: Canceled (user 2026-11-23 optimization triage, which closed the whole remaining set; a cosmetic pause-frame shadow and a cost check already within the noise offscreen). Dependencies: D41S.**

Two items left open when D41S closed ([note 471](../documentation/471-d41p2-d41s-d23n2b-field-laptop.md) section 2a):

- The pause menu's frozen picture shows no model shadows (user, 2026-11-14). Find which path draws that frame and give it the shadows SHAPE or ROUND would draw in play.
- The D41S cost at the player's settings at 120 on the real display: none against SHAPE, ROUND and glows, interleaved, while the player is away. Set the modes in the lab's profile copy (`CTRL`), not with `LAB_` switches, which the launcher overrides, and check each run's settings line. Offscreen at 180, all were within the noise.

#### Work log

- 2026-11-14: added at D41S's closeout.

- 2026-11-23: canceled in the optimization triage (the user closed the whole remaining set): a cosmetic pause-frame shadow and a cost check already within the noise offscreen.

### D41H - Smooth light on models

**Status: Done (user-accepted after playtest; closeout authorized 2026-11-08; [note 413](documentation/413-d41-lighting-case-study.md) section 9). Dependencies: D41C.** Per-vertex normals for actor and prop
meshes (averaged per mesh, cached by mesh) so light rounds over bodies instead
of showing flat facets; optional later: normal or specular detail. Acceptance:
matched shots of an enemy under a test light, faceted and smooth.

Work log 2026-11-08: `near_clip.cpp` `smooth_model_normals` gives every lit
actor and prop corner (Duke too) the area-weighted mean of the mesh's face
normals at that corner, within a 65 degree crease, welded across texture
seams, outward (front faces face the eye), recomputed per draw rather than
cached so animated meshes stay correct (about 4.6 us per mesh). The GL
shader interpolates them; model light is one-sided with a slight wrap,
double-sided faces and the world keep D41A's two-sided facing. Console
`light smooth on|off|default`. Matched offscreen shots (private savestate
reloaded faceted and smooth): a figure, a pig cop, Duke, the street pole and
the pistol, `research/before-after/d41h-smooth-light/`. 180 Hz 0 missed
redraws. Remaining: user playtest of the look in both views; normal or
specular detail stays optional later work.

### D41I - Fire and enemy weapon lights

**Status: Done (user-accepted after playtest; burned-away tree fix verified in the lab; closeout authorized 2026-11-08; [note 413](documentation/413-d41-lighting-case-study.md) section 11). Dependencies: D41B.**
The D41B scope not done: burning enemies and fire (find the burn and flame
effect sources and give them flickering fire light), and per-type values for
enemy weapons other than the pig cop's rounds (type 2): turrets, flyers and
bosses currently take the default warm flash and spark (note 413 section 10
table). Probe their projectile types on the levels that place them (D22I
census, note 412) and set colors and sizes. Acceptance: user playtest.

Work log 2026-11-08: burning objects light while their flag word has bit
`0x800` (the bit the actor draw checks before adding flame sprites to the
joints; scanned each tick over the placement rows and Duke, nearest five);
the flamethrowers' flame records (pool types 14 and 26, flag bit 0) light
along the stream; enemy weapon types from a lab census get their own
values (warm guns for types 3, 5, 29, 32, 34 and 35, violet for the level 3
gunship's bolts 31, RPG-like rockets 24, 28 and 33). Console `light fire
on|off`. Matched stills: a burning pig cop lights the street around it;
180 Hz 0 missed redraws. Flyers and types 847, 848 and 901 did not fire in
the census and take the default warm flash. Needs the user's playtest.

Playtest round 1 (user, 2026-11-08): the burning-enemy lighting and the
gunship's projectile lights were accepted. Bug: in UI slot 8, burning the tree in front of Duke left its
light on after the tree had burned away. Cause (private slot 8 copy): the
tree's flag word goes 0x802 while it burns and 0x804 when it is gone,
keeping 0x800 (two other props read 0x804 from the start); a burning pig
cop reads 0x803, then 0x804 when its burn ends. Fix: an object burns while
bit 0x800 is set and bit 0x4 is clear. Retest on the copy: the tree lights
only while it burns and the wall stays dark after; a burning pig cop still
lights for its whole burn (about 6 s). The user's separate report of the
mission item text overlap is D08A39.

### D41J - Upgraded weapon light colors (HiTemp Flamethrower, Laser Gatling)

**Status: Done (user-accepted 2026-11-09; closeout authorized; [note 413](documentation/413-d41-lighting-case-study.md) section 12; user report 2026-11-09, D10H9 acceptance: the upgraded flamethrower glows blue, but its lighting did not differ from the regular flamethrower). Dependencies: D41I.**
The upgraded (hi-temp) flamethrower's flames are drawn blue, but the D41
dynamic lights from its stream, hand flash and flames in flight use the
regular flamethrower's warm, flickering fire color. Lead:
`recomp/src/ttk/dynamic_lights.inc` already names the hi-temp flame records
(pool type 26, besides 14) and the weapon's hand flash; find where the
upgraded weapon (slot 27) and its type 26 records take the warm values, and
give them a blue that matches the drawn flame (sample it from captures), with
the same flicker, size and cost. Burning enemies set alight by the upgraded
flamethrower are included if their drawn flames are blue too. Regular
flamethrower, other lights and Vanilla unchanged. Test: matched stills of
both flamethrowers firing at a wall and burning an enemy, first and third
person, 180 Hz (spawn the upgrade with the console). Acceptance: user
playtest.

Scope added (user, 2026-11-09): check the upgraded laser gatling gun too, so
the colors of its laser lights are right. The Laser
Gatling (slot 28, the Gatling's upgrade) gets the same check: its muzzle
flash, rounds in flight and impact lights match the color of its drawn
laser shots; the regular Gatling is unchanged.

**Work log (2026-11-09, Needs playtest).** `dynamic_lights.inc`. Owners:
the held byte stays 7/9 and `0x8003df40` resolves the upgrade bit to records
28/27; the hand and flame record draws pick blue sprites for record 27 and
pool type 26; the Laser Gatling launches type 27, which took the default warm
flash. Now the HiTemp hand flash and flames in flight light blue-violet
(sampled from the drawn flame), and type 27 has a red-pink muzzle, spark and
glow in flight (sampled from the bolts), same sizes, flicker and cost. Burns
lit by the HiTemp stay warm: same flag word (`0x803`) and orange flame
sprites as the regular flamethrower. Lab stills (60 Hz third person, 180 Hz
first person, before/after): the HiTemp lights the street blue-violet and the
Laser Gatling lights pink; regular weapons and burns unchanged.
`ttk-input-test`, `ttk-aim-test` pass. [Note 413](documentation/413-d41-lighting-case-study.md)
section 12. Needs the user's playtest (`dnupgrade` upgrades both).

### D41J1 - Laser Gatling light reads red

**Status: Done (user-accepted 2026-11-09; user, 2026-11-09: the laser gatling gun's projectile lighting read more white; as the energy weapon got green and the freeze thrower blue light, it should get a redder tone). Dependencies: D41J.**
D41J gave the Laser Gatling's projectile type 27 a red-pink muzzle flash,
wall spark and glow in flight (`recomp/src/ttk/dynamic_lights.inc`
`shot_lights`), sampled from the drawn bolts. In play the light reads
whitish: the pink keeps a strong blue part, the street's blue-gray base
adds to it, and the fast fire stacks lights into the shader's soft shoulder,
where red tops out first and green and blue catch up. Give type 27 a clear
red light that reads as red the way the freezer reads blue and the energy
weapon green, same sizes, lives and cost. Regular Gatling, other weapons and
Vanilla unchanged. Test: matched before/after stills of the Laser Gatling
firing at a wall, third person 60 Hz and first person 180 Hz (`dnupgrade`).
Acceptance: user playtest.

**Work log (2026-11-09, Needs playtest).** Cause, measured: a single
D41J light was red-pink as intended (console test light on the street: a
pure red light adds only red), but the Laser Gatling fires fast, so two or
three muzzle flashes and several bolt glows overlap near the gun. The
Polymorph light sum's soft shoulder tops red out near 1.1 while green and
blue keep climbing, so the D41J color (blue 0.52, green 0.26) stacked toward
pale pink-white on the floor in front of Duke; the blue-gray street pushed
it toward lavender. Fix: `recomp/src/ttk/dynamic_lights.inc` `shot_lights`
type 27 is near-pure red: muzzle 1.25 0.05 0.02, spark 1.30 0.07 0.03, in
flight 1.05 0.04 0.02; sizes, lives and cost unchanged. A first try that kept
some green and blue (1.30 0.12-0.14 0.05-0.08) still stacked to salmon. Lab
`recomp/analysis/d41j/lab.py shots` (`UP=1 WANT=7`, `NSHOT` burst frames,
`LIGHTSOFF=1` baseline) and `probe` (test-light colors), first person
180 Hz and third person 60 Hz: the floor, pole and wall in front of the gun
now light deep red; the game's own drawn muzzle sprite is unchanged.
Before/after in `research/before-after/d41j1/` (local). Regular Gatling
(type 7), other weapons and Vanilla untouched. `ttk-input-test` passes;
`ttk-aim-test` fails its line 100 assertion on the committed source as well
(not from this job). Executable
`1c6addcdf5ba8f47b84704d7d6ce59f9bd6cd39e88c3968eb0d1e582c031b153`.
[Note 413](documentation/413-d41-lighting-case-study.md) section 13. Needs
the user's playtest (`dnupgrade`).

### D41K - Props respond to dynamic light like walls do

**Status: Done (user-accepted 2026-11-09; [note 434](documentation/434-d41k-props-in-light.md)). Dependencies: D41A, D41H (Done).**
Seen in D53 (note 432, revisions 2 and 3): in Polymorph a dynamic light
barely brightens props. A light over the LEVEL00 control console at
strength 25, radius 600 only grayed the desk top, while the same light
setting lights walls clearly (the TV screen light, the power sign halo).
Hypothesis to confirm, not a finding: props are already bright from their
own vertex color, and the shader's soft shoulder (D41A) leaves little room
to add light; or the prop path weighs the light differently.

Plan: measure one light at fixed distances on a wall and on several props
(console, crates, signs) and characters, logging the shader inputs; find
where the response is lost; fix it renderer-wide (Polymorph only), so blasts,
muzzle flashes, lamps, signs and the D53 lights all light props as they light
walls. Check characters and Duke (D41C), which share the model path, and
Classic/Vanilla unchanged. Acceptance: matched before/after shots of props
under a blast and a lamp, user playtest.

**Work log (2026-11-09, Needs playtest).** Props were lit (the subway
train's polygons all carry the lit flag, positions and normals; white light
brightens it steadily), but three things held them back. (1) The D41A soft
shoulder worked per channel on painted color plus light, so a strong
colored light washed to gray (green strength 25 on the train: (96, 122, 98);
the D53 "grayed desk top"). (2) It started at the neutral 0.5 where prop
corners sit (128), so prop light was compressed from its first unit while
dark walls (about 0.28) took it linearly, and painted colors above 0.5
dimmed whenever any light was in the image. Club, lamps only, over lights
off: table +9, floor +36. (3) The D41D1 neon rule listed whole meshes, so a
control panel with a small screen (type 478), the bar's shelves (2, 4),
light boxes (79) and red lamps (170) took no light at all. Fix: the shader
(`lit_col`, framework patch) keeps the painted color and soft-limits only
the added light, linear to 0.35 then toward +1.0, on its brightest channel
(hue kept); the neon scan lists face records (`near_clip_set_glow_faces`,
`Poly::glow`) so only neon faces stay unlit (level 0: 234 -> 68 faces).
After: green strength 25 on the train (47, 103, 48); club lamps on props
table +24, lamp shade +26, floor +42; a real RPG blast looks the same on
walls (frame means equal from the frame after the peak). 180 Hz: 1833
redraws, 0 misses. `ttk-near-test`, `ttk-flash-test`, `ttk-live-env-test`
PASS; framework patch exported and verified against the pin. Developer:
`DNTTK_LIGHT_PROBE=1`, console `light at x y z r g b [radius]`. Stills
`research/before-after/D41K/`. Not measured in place: the D53 console (no
save near it). Needs the user's playtest (lamps, blasts, colored lights on
props).

### D54 - Broken lights go out

**Status: Done (accepted 2026-11-10; [note 437](documentation/437-d54-broken-lights.md)).**

User, UI slot 6 (level 5 street): in front of Duke are a barrel and two
traffic lights; destroying them leaves their lighting effects behind. Breaking
an object that emits light should also destroy the light, game-wide. Scope:

- Find how TTK breaks a prop (object freed, mesh or kind swapped, a broken
  model) and every source of our light tied to a prop: D41D1 sign lamps
  (level files, `sign type N` notes), hand-placed lamps on a prop, D41L
  prop lights by model, D53 screen lights, and any other glow drawn for a
  prop.
- Bind each such light to its prop at run time; when the prop breaks, the
  light goes out (a short dying flicker, not a pop) and stays out, also
  after a savestate load in the broken state.
- Game-wide rule, not a list per level. Painted vertex light (the original's
  baked light) is reported, not changed, unless the investigation shows a
  safe way.
- Modernized Polymorph only; Vanilla and Classic unchanged.

Acceptance: in UI slot 6 the barrel and both traffic lights lose their light
when destroyed; other light-emitting props checked on other levels; user
playtest.

**Work log (2026-11-10, Needs playtest).** Investigation in a private copy of
UI slot 6 (file slot 5): the traffic lights (type 217) and the fire barrel
(type 220) broken by gunfire. At the breaking hit the prop's health (`+0x32`)
reaches 0 and bit 2 of `+0x00` is set; shortly after, the object is unlinked
from its room lists; type, place and mesh stay in memory. Our lights tied to
props: D41D1 sign lamps (fixed places in the level files, lit for good), D41L
woodburner and chandelier lights and D53 screen and power-sign lights (rescan
every 300 frames). Built: `recomp/src/ttk/prop_state.h`, a shared snapshot of
standing props (linked, kind 1, bit 2 clear, same type and place) with a room
table fingerprint so a level change does not read as every prop breaking.
Lamps take `prop TYPE x y z` entries in their notes; `lamp signs` writes them
and `lamp bind all` added them to every existing file (922 sign lamps, 21
levels, none unbound, lamp values unchanged). A light whose props all break
sputters out over 0.4 s and stays dark; loads take the state as found (no
sputter). D41L and D53 emitters check their prop each image and skip broken
props when scanning, and rescan on a savestate load; the D53 bounds writer
skips broken or unlinked monitors. Console: `lamp bind`, `unbind`, `bind
all`, `breaks off|on`. Evidence: the three lamps go out at their breaks
(log and matched shots `research/before-after/D54/`, local); a lab save made
after the breaks loads dark and the slot loads lit; flag set by hand on a
level 1 woodburner and a level 0 monitor puts out the fire light, the screen
light and the monitor's sign lamp; no false outs at level changes; build OK,
`ttk-input-test` and `ttk-near-test` pass. Remaining: user playtest in UI slot
6; the original baked (painted) light around a broken emitter stays (the
orange on the wall over the barrel), a possible follow-up.

### D55 - Traffic lights light the street in their own color and flash

**Status: Done (accepted 2026-11-10; [note 438](documentation/438-d55-traffic-lights.md)).** Dependencies: D41D1, D54.

User, UI slot 6 (level 5 street), after D54: every traffic light should be an
emitter, synced to its color and flash (it had a flicker like the fire
flicker), so that a custom traffic light placed anywhere later would also get
the right colors. Scope:

- Find how TTK shows a traffic light's state (animated texture frames or
  another mechanism) and read it live.
- Every traffic light (each type, every level) gives a light whose color and
  on/off follow the light the game is showing, frame for frame, instead of a
  fixed amber with a candle flicker.
- Driven by the prop, not by a list of places: a traffic light placed or
  spawned anywhere gets the right colors. Lights still go out when the prop
  breaks (D54).
- Modernized Polymorph with DYNAMIC LIGHTS only; Vanilla and Classic
  unchanged.

Acceptance: in UI slot 6 the street lights change color and flash with the
traffic lights; matched shots of each state; user playtest.

**Work log (2026-11-10, Needs playtest).** TTK flashes its traffic lights by
texture animation: each model (217 on the curb, 216 over the road) has one
animated face; its mesh's animation table (`+0x0c`) points at a running
animation record that the game copies each frame into. The script (record
`+28`) gives 2 frames of 600 ms: 217 lit amber / dark, 216 dark / lit red,
in step, so amber and red blink in turn. New lamp style `signal`
(`level_lights.inc`): each game tick the lamp reads its standing prop's
current frame and takes that frame's lit color and its brightness against
the animation's brightest frame. The sign scan gives `signal` by itself to
any animated sign whose animation runs 100 ms frames or slower and has a
frame at most a tenth as bright as its brightest (flames run 40-66 ms frames
and keep `candle`), scores animated faces on their brightest frame (it used
the frame showing and, wrongly, the animation table of the last object
drawn, which made the red lights amber), takes flashing signs at half the
glow, and gives signal lamps a radius of at least 3000 so the over-road
lights reach the street. Level files: level 5's eight traffic light lamps
restyled (216 now red); levels 0 and 9 gain their eight (none before);
level 29's 16 pulsing neon lamps (1014, 1015, 142 ms frames) go from
`flicker` to `signal` at their old places. Evidence: signal trace (amber on
for 18 ticks, red on for the next 18), matched before/after shots
`research/before-after/D55/` (local), the traffic light's flag set by hand
puts its signal lamp out (D54), build OK, `ttk-input-test` and
`ttk-near-test` pass. Remaining: user playtest in UI slot 6; level 0, 9 and
29 lamps checked by scan and trace, not looked at in play.

### D56 - Necro blast and atomic health give light

**Status: Done (user-accepted 2026-11-10; [note 442](documentation/442-d56-necro-atomic-lights.md)).** Dependencies: D41B, D41L, D54.

User request, 2026-11-10 (from the user's new slot 8): a couple more in-game
objects could emit light: the Necro's blast and the atomic health. Investigate
both, file a job and work on them. Scope:

- The Necro's blast lights the world in its own color while it flies, at
  the Necro when fired and where it hits, every Necro, every level.
- The atomic health pickup gives light, every copy in every level, and stops
  when it is picked up.
- Modernized Polymorph with LIGHTING on; Vanilla and Classic unchanged.

Acceptance: in UI slot 8 the blasts light the mine corridor as they come;
an atomic health glows; user playtest.

**Work log (2026-11-10, Needs playtest).** Lab `recomp/analysis/d56/`
(local), private copies of UI slots 8 and 6 (file slots 7 and 5). Necro
blast: Necros (type 50) launch projectile type 20 through the launcher
`0x800718ac` (traced: `launch enemy ... type 20`); in flight the pool record
reads flag `1` (bit 0), not the `3` of rounds, so the D41B flight lights
skipped it, and type 20 had no entry (default warm flash and spark). New
`ShotLight` field `bolt`: lit in flight on flag bit 0, with a small throb,
and a burst where the record vanishes unless a wall hit sparked there (hits
on characters skip `0x8006f1b8`; per tick, reset on level change and
savestate load). Type 20: violet launch flash (0.80 0.36 1.25, 2800, scaled
0.8 for enemies), violet flight light (0.75 0.34 1.20, 2600) and burst (0.95
0.45 1.35, 3000, 5 ticks); D39E's purple screen flash is the color
reference. Atomic health: a pickup object (kind `+0x14` = 4) of type 581 in
the room lists. `prop_lights.cpp` scans them every 10 frames into the D41L
emitter list (room gate, budget, shadows) with a cool cyan-blue light (0.42
0.82 1.30, strength 0.85, radius 1700, 260 above its foot), a slow 1.4 s
throb, following the object's live position; a pickup no longer linked
(taken) gives no light at once. Console: `light bolts off|on`, `lamp pickups
off|on`; tuning `DNTTK_PROP_LIGHT_ATOMIC`. Evidence: slot 8 timed shots, the
left wall's mean color from 24/21/18 (no blast near) to 53/33/53 as a blast
reaches Duke, bursts logged at the hits on Duke; matched off/on shots of
the corridor and of three spawned atoms on the level 5 street (cyan-blue pool
below them); the spawned atom picked up went dark; build OK, `ttk-input-test`
and `ttk-near-test` pass. Not checked: the player's GPU at 180 Hz, a single
atom's strength in play (the shot had three stacked), Vanilla launched (the
code is gated on Modernized and LIGHTING).

### D57 - Light emitter review: objects and items that should give light

**Status: Done (user-accepted 2026-12-12).** Dependencies: D56.

User, 2026-11-10, after asking for D56: there are many more candidates, so a
backlog job reviews the objects and game items that should be light emitters;
its first step is an artifact listing the items that should be emitters,
ideally with images. Scope:

- First step: survey every level's pickups (items, weapons, ammo, keys,
  power-ups), props, enemy projectiles and effects for things that look like
  they glow but give no light (glowing sprites, lit faces, energy effects),
  skipping what already gives light (D41B/D41I/D41J shots and fire, D41D/
  D41D1 lamps and signs, D41L woodburners and chandeliers, D53 screens, D55
  traffic lights, D56 Necro blast and atomic health).
- Publish the list as an artifact: per candidate an in-game image (offscreen
  lab shot, spawned where possible), object type or projectile type, levels
  seen, a proposed light color and behavior (steady, throb, flicker), and a
  priority. The user picks from it.
- Then: implementation in child jobs on the D56 framework (pickup lights by
  type in `prop_lights.cpp`, bolt lights in `dynamic_lights.inc`), Modernized
  Polymorph only; Vanilla and Classic unchanged.

Acceptance (first step): the published artifact, reviewed by the user.

Work log, 2026-12-12 (first step done; Needs playtest = the user's review).
Lab `recomp/analysis/d57/` (local; offscreen, private settings copy, empty
cards; player files hash-checked by `atlas.Guard`).

- Capture (`capture.py`): every atlas level (0-31) loaded offscreen, its RAM
  and video memory dumped (`vram_peek`).
- Score (`score.py`): for every object type with a loaded model (type table
  `0x800d2660`, model table `0x800ddb18`), the model's textured faces read
  through their CLUTs as `lamp_colour` (D57C) reads them: the share of
  vivid bright texels (brightest channel 0.7+, saturation 0.45+) plus 0.8 x
  the share of near-white ones. A type's score comes from a level that
  places it: levels 13 and 30 hold a magenta fill where textures they never
  show would be, which first made 23 models score as neon.
- Check: the score ranks the emitters already built at the top (crystals in
  holders, atomic health, power-ups, subway globe, caged lamps).
- Shots (`shots.py`): 60 types (placed and 0.2+, named pickups 0.15+,
  unplaced 0.3+) spawned in front of Duke on a level that loads them and
  photographed (RELIT); in-situ warps for the uncertain ones. Placements
  matched against the D41D lamp lists (a lamp within 700 units).
- Findings: most high scorers already give light. Props such as the EXIT
  sign 171, the LA vending machine 16, DUKE HILL's lanterns 243/643/644, the
  blue beam 1004 and HOG HEAVEN's vials 949/950 carry D41D1 "sign type"
  lamps on the levels that place them. Painted props (hydrant, fountain,
  medkit, steroids, holy hand grenade, biohazard signs, LEVEL 5 room 19
  restroom stalls) are not lights. Remaining candidates: the FAMILY JEWELS
  gems 854-856, the keycards 153-157, the loose energy crystal 761, the
  energy weapon ammo 125, and projectile types 22/23/25/30 (flame family,
  never seen launched; enemies 847, 848, 901 did not fire in D41I). Levels
  4 and 13 (hidden) and 14-20 (multiplayer) have no lamp list at all.
- Published: private artifact "Time to Kill light emitter review" (images
  open full size; colors measured from the items' texels; priorities).
- Proposed child jobs (not filed, not built; the user picks): D57R mission
  pickups glow (gems, keycards, loose crystal; D56 `pickup_lights`), D57S
  energy weapon ammo (faint green, optional), D57T find and light the
  unseen flame rounds, D57U (V2) lamp scans for the hidden and multiplayer
  levels.

**2026-12-12 - Done.** User accepted. Follow-ups filed: D57V (wrongly lit props) and D57U (V2, multiplayer lamps); D57R-D57T remain proposals.

### D55A - Traffic lights no longer light the street

**Status: Done (accepted 2026-11-17; [note 502](../documentation/502-d55a-traffic-lights-in-the-bake.md)). Dependencies: D55.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14, OBEY OR DIE: traffic lights used to flash and light the
level geometry around them (D55); that seems gone. Bullet holes nearby
still respond to the flashing light, so the light itself still exists.
Suspects to check: changes since D55 (D41M baked lamps, D41O, D41P models
lit from the bake, D41R LIVE SHADOWS OFF), the user's LIGHTING / LIVE
SHADOWS / ULTRA settings, and whether D55's lights are now treated as fixed
(baked) lamps. Work: compare on ULTRA and the user's settings; restore
geometry light if it was lost; if it was turned off for performance,
measure its cost and write down the trade-off. Acceptance: walls and props
near a traffic light take its color and flash again, matching the bullet
holes.

Lead (read 2026-11-14 in `lamp_bake.inc` and [note 446](../documentation/446-d41m-baked-lamps.md)
section 2 point 4; not tested): since D41M, flashing and flickering lamps are
baked too, as live channels. Their light shape and wall shadows are baked once
and only their brightness changes each tick (`b.channel` for any lamp that is
not steady; D55's traffic lights are `lamp_signal`, mean 0.5). A face holds at
most four such channels. Any more are baked at their average brightness and
stop flashing on that face: note 446 counts 314 such faces on level 0, "its
traffic lights and neon". Check this first. The bullet holes still flash
because they are lit live, not from the bake.

Direction by profile (user, 2026-11-14: in the more expensive profiles lights
such as the traffic lights are respected by the live lighting; in the budget
ones, the plain view, toned down to save resources, but if their flashing can
be faked cheaply there, do that):

- Expensive profiles (PRETTY, ULTRA): traffic lights and other animated lamps
  are fully respected: flashing light on walls, props, models and sprites,
  as D55 built it.
- Budget profiles (SIMPLE, BALANCED, LIVE SHADOWS OFF, the field laptop): no
  live light work for them. Fake the flash as cheaply as possible, in order
  of preference: (1) the bake's channel (already a fake: a stored shape with
  a live brightness, one multiply a texel) with the four-channel limit
  handled so signals keep flashing; (2) if even that is too much, the
  game's own flashing texture plus a cheap additive glow at the lamp (Hexen
  II `gl_glows` style, see D41S), with no light on the walls.
- Since D41P2 (merged 2026-11-14) the fixed lamps, traffic lights among
  them, light only through the bake when it is shown, so the bake's
  four-channel limit now decides whether they flash at all. The D41S glows
  (additive halos at flames and rounds) are the framework for fallback (2).
- The same rule applies to every animated lamp class (neon, candles,
  strobes), not only traffic lights. Measure each step on the field laptop.

**Work log (2026-11-17, Needs playtest).** Two faults in the bake, which
lights the level's lamps since D41M (and alone since D41P2):

1. The bake's per-tick lamp levels gave a traffic light its lit color at
   full strength and never its brightness (D55 applies the frame's
   brightness only in the live lamp loop): on walls and floors every signal
   was on all the time, amber and red together. Now every signal lamp's
   frame (color and brightness) is read once a tick for all of them
   (`signal_state`, `level_lights.inc`) and both paths apply it.
2. The four-channel limit: the street under a set of traffic lights is
   reached by up to six varying lamps (level 0: 68 faces, 101 traffic lights
   baked steady at half; level 9: 71 faces; level 5: 11; level 3: 8). A
   chart that may need more than four now takes twice its width in the
   atlas, channels 4-5 in the copy beside it; three lamp ids a float in the
   record; the shader makes the second fetch only there. Channel lamps are
   ranked by light x swing, so beyond six the gentle ones go first. Overflows
   0 on levels 0, 3, 5, 9 (7 and 29 had none); atlases 6-28 rows taller.
   Cache key version 6 (each level bakes again once).

Evidence (offscreen, private copies; pre-fix build kept for A/B): level 5
street, building corner warmth in 16 shots, ENHANCED 19.2 every shot before,
18.2 / 5.5 in step with the amber light after; RELIT 30.7 before, 28.3 / 5.5
after; red over-road lights 2.19-2.20 before, 1.80 / 1.52 after. GPU work at
180 Hz, same view, alternated: 20.5, 21.8% before, 19.5, 21.8% after. Matched
shots `research/before-after/D55A/` (local). Tests: unit tests, ttk near,
input, flash, live-env, audio, CI runtime tests, check_repo; patch exported
and checked on a clean pin; savestates load.

Profiles: PRETTY/ULTRA (RELIT) and BALANCED (ENHANCED) flash through the
bake's channels (the cheap fake the job prefers, option 1). SIMPLE uses
LIGHTING ORIGINAL: no lamp light, the game's own flashing lenses; the D41S
style glow (option 2) is not built. Remaining: user playtest in OBEY OR DIE;
not measured on the field laptop.

**Work log (2026-11-17, later, Needs playtest).** The user reported random
bright patches in save slot 7, and on OBEY OR DIE. My shader
decode rounded the empty lamp-id marker (2^24 - 1, + 0.5) up to 2^24, so most
faces looked "wide" and added a neighboring chart's weights in lamp 0's
color (pink slabs in UI slot 7, blue-ish patches on the level 5 street).
Fixed: the ids convert without + 0.5. Reproduced and checked in UI slot 7
(four views, faulty against fixed build) and on the level 5 street; the
traffic lights still flash. Patch re-exported, tests pass. Note 502.

**Accepted (2026-11-17).** User accepted. Done.

### D55B - Traffic-light glow: hard edges at the start of level 1

**Status: Todo (after the first alpha). Dependencies: D55, D55A.**

A lighter patch with hard edges changes between red and yellow. On Linux, Windows and in the Classic renderer; not in Vanilla. Probably D55's glow on whole
  faces, not proven. D55 and D55A are Done and about the light's color, flash and absence.

### D56A - GOLD AND GUNS flying enemies' shots give light

**Status: Done (user-accepted 2026-12-05; [note 618](../documentation/618-d56a-flyer-fireball-lights.md)). Dependencies: D56.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: the flying enemies in GOLD AND GUNS fire projectiles
that should light their surroundings the way D56 did for the Necro blasts.
Work: identify the projectile type, give it a bolt light on the D56 framework
(`dynamic_lights.inc`) in a color that matches it; the light follows the
shot and goes when it does. Acceptance: shots light the walls in flight, no
light left behind; measured cost at 180 Hz.

**Work log (2026-12-05, Needs playtest).** Lab `recomp/analysis/d56a/`
(local, offscreen, private apartment card copies). The red flyers (enemy
type 44) launch projectile type 19 (`launch enemy ... type 19`), a small
yellow-white fireball with an orange rim, flag `1` in the pool like the
Necro's blast; GOLD AND GUNS cavern (rooms 16, 17) and the flyer rooms of
levels 7 and 11 logged only type 19. Before: the default warm flash, nothing
in flight. Now one `shot_lights[]` entry on the D56 bolt path: launch flash
1.05 0.58 0.22 (2600, x0.8 for enemies), flight 1.10 0.62 0.24 (3000, the
bolt throb), burst 1.20 0.68 0.26 (3000, 4 ticks) where it vanishes without a
wall spark. The flight light is read from the pool each tick, so nothing is
left behind. `light bolts off|on` covers it. Evidence (RELIT, room 16 under
fire, 6 alternating runs): frames with a fireball within 1500 of Duke +17.2
red / +6.0 green over frames without one with the light on, +0.5 / -1.1 off;
matched shots `research/before-after/D56A/` (local). 180 Hz: 178.9 presents a
second, no waits over 1 ms, GPU 22.4% on against 21.4% off (mean of three 10 s
windows each, within the spread). Unit tests, ttk near, input, flash and
live-env tests pass. Not done: the real display, the field laptop, Vanilla
not launched (gated). A flyer from `spawn enemy 44` stays inert, so tests use
the placed ones. Note 618.

**Accepted (2026-12-05).** User accepted. Done.

### D56B - Invulnerability, invisibility and Double Duke give light

**Status: Done (user-accepted 2026-12-05; [note 619](../documentation/619-d56b-powerup-coin-glow.md)). Dependencies: D56.**
Source: the user's playtest notes on 2026-12-04, during D70.

User, 2026-12-04: the three power-ups (invulnerability, invisibility,
Double Duke) should emit light the way the atomic health does since D56, each
in its own color. They carry a built-in halo, but the item spins and the
halo spins with it, which looks odd. Making them emitters alone may be
enough; a slicker halo of our own plus the emitter may be better.
Work: find the three pickup types and their halo pieces; present an
artifact with 3-5 options (emitter only; emitter with the halo kept; the
halo turned to face the camera; our own glow sprite or halo plus emitter),
mocked up first in Photon Studio from screenshots to save time; build the
chosen one on the D56 light path. Acceptance: each power-up lights its
surroundings in its color; the halo no longer reads as spinning (if
changed); cost measured at 180 Hz.

**Work log (2026-12-05, options presented).** Lab `recomp/analysis/d56b/`
(local, offscreen, private card copies; player card hashes unchanged). The
three coins spawned on LEVEL 5 (`spawn invulnerability|invisibility|double
duke`): type 1047 invulnerability, 1045 invisibility, 1046 Double Duke. Unlike
the atomic health (kind `+0x14` = 4) they are kind 1 objects, so the D56
pickup scan needs to accept kind 1 for these types. Each has its own model
record of 34 vertices: an octagonal disc (radius 152, 36 thick: 8 rim quads,
16 face triangles) and the halo, 8 flat textured quads in the coin's own
plane (vertices 18-33, z 2, radius 159 to about 350; quads 9-16 of the
16-quad group). The halo therefore turns with the coin's spin (`+0x1c`) and
collapses to a sliver every half-turn. Mockups: lab frames of the three
coins face-on and mid-spin, with the ring and with it collapsed in lab RAM,
over an empty plate of the same view; composed in Photon (layered documents
in `recomp/analysis/d56b/mock/out/`, local): today, option 1 light only (halo
hidden), option 2 light with the halo kept, option 3 light with the game's
halo turned to face the camera, option 4 light with our own soft glow (the
D57N atomic halo, tinted). Presented in a private artifact; option 4
recommended (never flattens, one look for all four glowing pickups). Colors
from the D36M power-up tints. Waits for the user's choice before any code.

**Work log (2026-12-05, Needs playtest).** The user chose option 4 (light
with our own soft glow). `prop_lights.cpp`: the coins are found by their shape
and the level's model table (`*0x800d2660` type +16 into `*0x800ddb18`, guest
memory, so redraw workers agree) as a new kind `prop_light_powerup` (a light
fixture for D41AC); the D56 pickup scan takes the three types as kind 1
objects, a light at the coin's center (strength 1.2, radius 1700, the D36M
colors, the D56 throb), gone at once when taken; the prop scan skips them (it
had given them a second, candle light). The glow is the D57N billboard (760
across, level 110) tinted to the coin. `near_clip.cpp` leaves the halo ring
(faces on vertices 18-33) undrawn where the glow is drawn (Polymorph,
Modernized, PROP LIGHTS on). Console `lamp coins off|on` brings back the
spinning halo; it rides in `RenderState` so the 180 Hz redraw workers follow
it (a plain atomic did not reach them). Evidence (offscreen, desktop GPU, 180
Hz): 179-180 presents a second; GPU clock-weighted with the three coins in
view 23.7 off / 24.4 on (ENHANCED), 26.3 / 26.7 (RELIT), inside the window
spread; one coin on the dark LEVEL 5 street lights the asphalt +41 blue
(invisibility); taking the coins removes coin, glow and light at once;
matched shots `research/before-after/D56B/` (local). Unit tests (329, 2
skipped) pass. Limits: prop lights share a budget of 6 and fade by distance
to the 7th, so a crowd of pickups by lamps lights weakly; the glow's lower
half is under the floor (as the atomic's). Not checked: the real display,
the field laptop, Vanilla launched (gated). Note 619.

**Follow-up (2026-12-05).** The user reported a part of the coin blinking
at its top left while stepping toward and away from it (videos at LEVEL 6
room 1 and LEVEL 9 room 48). It is one rim face showing unglowed: the glow
quad was painted at the coin's center slot, and coin faces in nearer slots
were painted after it. The glow now takes the slot just nearer than the
coin's nearest face (as D53's TV ring), painted after the whole coin. The
offscreen lab reproduces it only with FRAME RATE AUTO and the user's slow
step at the landmark (fixed 180 or 60 never did); there, the patches came on
nearly every edge-on pass before and on none after, at both spots. A
primitive trace showed the coin's outline sent whole in every draw. Wrong
guesses on the way were reverted. Unit tests and `ttk-near-test` pass.

**Accepted (2026-12-05).** User accepted. Done.

### D57A - Lava gives light (GOLD AND GUNS)

**Status: Done (user-accepted 2026-11-23; closed out; [note 549](../documentation/549-d57a-lava-light.md)). Dependencies: D57.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: lava in GOLD AND GUNS looks bright but contributes no
light. Work: lava faces as warm emitters through the existing level-light
path (D41D texture emitters, baked with D41M where fixed), cheap; maybe a slow
throb. Acceptance: nearby walls and Duke take the lava's light, within the
performance budget.

Work log, 2026-11-23 overnight ([note 549](../documentation/549-d57a-lava-light.md)):
the lava is world geometry: the channel at the bottom of the long hall's pit
(level 3 rooms 49-53, a plane at y 6784), a dark orange flowing texture
under vertex colors painted full red; nothing lit the pit. New rule in
`prop_lights.cpp`, game-wide, once a level and after each load: flat faces,
every corner painted red 200+, a fiery texture (read from the level's VRAM
snapshot that the neon scan already takes: reading VRAM directly stalled 24
ms on the GL readback; now 0.33 ms). Faces gather into pools (4000 across);
each gives a warm light (1.00 0.42 0.10, 1.0, radius 9000) 900 over the
surface with a slow 3.6 s throb; only the nearest two light at once, the
second handing over smoothly. Survey, all 21 levels: level 3 only (54
faces, 15 pools); red flat faces on levels 0, 5, 7, 9 and 23 fail the
texture test. Relit `lamp lava off|on`: south walkway (the test save) 45.8
-> 48.1, hall over the channel 41.3 -> 44.3, in the pit 27.0 -> 37.0;
Original identical at still views; Vanilla: no lava activity. 180 Hz
pacing unchanged; GPU +16 points with six pools, +4.6 with two (kept). New
console `lamp lava off|on`. Before/after: `research/before-after/D57A/`
(local). Test save left in the user's UI slot 5 (the south walkway).

User review, 2026-11-23: accepted, with little visual gain; if it turns out
to cost performance it may be dropped later, but it stays for now. The one
refinement noted: when Duke jumps over the lava pit, the orange glow shows
clearly on his weapon and arms as he grabs the next surface. Read as the one visible gain (the glow on Duke), not a request: a
first-person dimming of lava light was built and tested, then removed again
(it would take away the gain the user named). Unchanged; awaiting the
closeout instruction.

Revision 2, 2026-11-23 ([note 549](../documentation/549-d57a-lava-light.md)):
the user wanted the lava's boldness raised slightly, so more of it shows when
Duke jumps over the cavern (the earlier note was a wish for more, not less). The pool light goes from strength 1.0 /
radius 9000 to 1.4 / 10000 (the same two pools, no new light). Relit: over
the channel at the hall's level 42.2 -> 50.5, in the pit 35.0 -> 40.4
(lava on; off 24 and 33); Enhanced 37.9 -> 40.5 and 31.5 -> 36.5. 180 Hz
Relit at the walkway save: pacing p50/p95 6 ms, max 7-8, none over 10; GPU
off about 17.0%, on 23.5% (+6.5 points; rev 1 +4.6). Needs the user's look.

Closed out 2026-11-23: user-accepted. Done.

### D57B - Light for the secret DeLorean (GOLD AND GUNS)

**Status: Done (user-accepted 2026-11-23; closed out; [note 548](../documentation/548-d57b-delorean-lights.md)). Dependencies: D57.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: the secret DeLorean in GOLD AND GUNS is in an almost
entirely dark area, which makes the discovery underwhelming. Work: a subtle
added lamp (per-level light file) that shows the car and keeps the mood.
Acceptance: the car reads clearly in the user's playtest, still atmospheric.

Saves and the car (2026-11-23): the user's UI slot 9 (runtime slot08, level
3, 02:18; Duke in the DeLorean's cave looking at the car) and UI slot 12
(runtime slot11, 02:10; outside the room, at its double doors, prop type 712)
are copied read only, hash-checked, to `research/savestates/d57b/`. Lab
(`recomp/analysis/d57b/`, local): the car is prop type 238, model
`0x80128108` (67 vertices, 756 x 463 x 2112), in room 37 at (-6053, 619,
-50050), yaw 1507. Prefer a rule by model (a prop light, as D57D/K/M) over
a per-level lamp file entry (the original plan above), per the
fix-the-system rule.

Work log, 2026-11-23 overnight ([note 548](../documentation/548-d57b-delorean-lights.md)):
by model, not a lamp file entry (the note above). New prop-light kind
`prop_light_delorean` (model `0x80128108`, 67 vertices; survey of all 21
levels: level 3 room 37 only): the car's headlights are on (a warm-white
halogen light, 0.6 / 2200, just before the nose at hood height: the bonnet,
the front wings and the rock ahead) and its rear vents glow (orange, 0.55 /
2000, behind the tail), both steady and not switched with the room, with
small halos on the headlamps and the vents. Three tunings at the user's UI
slot 9: a headlight 1800 out ahead lit only the rock (body dim); strength
1.0 at the nose took the cave's gloom (Relit 31 -> 57); 0.6 kept it (31 ->
45). Slot view Relit 29.8 -> 45.7, Enhanced 32.0 -> 38.5, Original identical
but for the weapon's bob; UI slot 12 (outside the doors) unchanged in every
mode. 180 Hz pacing unchanged; GPU about +2.5 points. Before/after:
`research/before-after/D57B/` (local). Needs the user's look (UI slot 9).

Revision 2, 2026-11-23 ([note 548](../documentation/548-d57b-delorean-lights.md)):
user: the car's lighting accepted; the room should be moodier so the car is
the focal point, and the crates it rests on float: make them taller to the
ground, the car at its height (the user left the call to the agent). The cave was Relit's
unlit-room default (80%) with two baked wall torches. A room holding the
DeLorean is now a showcase room: Relit ambient 35% (follows `lamp props`),
its file lamps at 45% of their color before the bake. The four crates
(model `0x80128048`; bottoms 97 and 130 over the floor) are drawn from a copy
whose bottom reaches the floor (0 -> 138), found by geometry (props under
the car whose tops meet its underside), in mod memory for the redraw
workers. Relit 25.5 -> 35.1 (rev 1 45.7), Enhanced 31.1 -> 38.3, Original
30.4 / 30.4; crates on the floor in 40 consecutive 180 Hz presents; pacing
unchanged, GPU as rev 1; Vanilla untouched. Needs the user's look (UI slot 9).

User review of revision 2, 2026-11-23: accepted in full.
Awaiting the closeout instruction.

Closed out 2026-11-23: user-accepted. Done.

### D57C - LA subway entrance globe lights give light

**Status: Done ([note 539](../documentation/539-d57c-subway-entrance-globes.md)), user-accepted 2026-11-22. Dependencies: D57.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: the round globe lights outside the subway entrances
should give light. Work: find every such fixture in the LA levels and make
them consistent lamps (per-level light files or by texture), baked where
fixed. Acceptance: each globe lights its surroundings; cost measured.

Work log, 2026-11-22 (Needs playtest):

- Found by a level 0 prop survey (136 models, textures read from VRAM): the
  globes are prop type 315, a 25-vertex sphere with a bright yellow glass
  texture, two on the posts at the top of the "Subway" stairs (room 5). All
  21 levels surveyed: they exist only on levels 0, 5 and 9, the same street
  block each time. Ruled out type 170 (red domes, already lit by D41D1 sign
  lamps) and type 195 (velvet-rope stanchions).
- `prop_lights.cpp`: `prop_light_globe`, found by model and a lit texture; a
  steady warm light at each globe (color from its glass, strength 1.0,
  radius 3600) and a soft halo, ENHANCED and RELIT; no per-level data.
  Developer `DNTTK_PROP_LIGHT_GLOBE`, `DNTTK_PROP_GLOBE_HALO`; lab `warp x y
  z [degrees]`.
- Evidence: posts, railings and the building beside the entrance brighten
  (Relit 26.8 -> 33.8 on the building); 180 Hz pacing unchanged (p95 6 ms);
  270 local tests OK.
- Limit: the lab sees the entrance only from the stair foot (warp cannot
  stand Duke on that street); the light on the pavement waits on the user's
  look on the real display.

Closed out, 2026-11-22: user-accepted. Done; lab trimmed to its scripts and
results. Follow-up backlog: [D57I](#d57i---street-lamp-posts-give-sodium-vapor-light-la-levels)
(the street lamp posts give sodium-vapor light).

### D57D - SOMEONE'S GONNA PAY strip club secret-room lamp gives light

**Status: Done ([note 542](../documentation/542-d57d-club-back-room-lamp.md)), user-accepted 2026-11-22. Dependencies: D57.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: in the strip club of SOMEONE'S GONNA PAY, the lamp inside
the secret room should be a real light. Acceptance: the room and objects in
it take the lamp's light.

Work log, 2026-11-22 (Needs playtest):

- No level is named SOMEONE'S GONNA PAY (the club levels are 0 TIME TO KILL,
  5 OBEY OR DIE, 9 PIG FACTORY); the room was found by data, following the
  room portals out of D57J's club rooms on level 0: stage room 76 -> an
  empty passage (room 10) -> room 13, a dressing room behind the stage
  (vanity and mirror, benches, chairs, posters, a box table with the lamp on
  it). Its drawn floor is 512 above the club's.
- The lamp: prop type 228, a shaded table lamp (20 vertices, cream shade,
  never made a lamp by the D41D1 sign scan). All 21 levels surveyed: level 0
  (room 13 and room 8, a furnished upper room off the street), level 5 (room
  13) and level 9 (room 8, two in room 13).
- `prop_lights.cpp`/`.h`: `prop_light_table_lamp`, by model, game-wide: a
  steady warm tungsten light at the bulb (1.00 0.78 0.50, strength 1.2,
  radius 2600) and a soft glow on the shade; ENHANCED and RELIT; Original,
  Vanilla and Classic unchanged. Developer `DNTTK_PROP_LIGHT_TABLE_LAMP`,
  `DNTTK_PROP_TABLE_LAMP_AT`, `DNTTK_PROP_TABLE_LAMP_HALO`.
- Evidence (lab `recomp/analysis/d57d/`): facing the lamp, Relit 17.9 ->
  32.8 mean (the wall behind, the table and the ceiling take a warm pool),
  Enhanced 20.2 -> 30.7; Original unchanged; Vanilla makes no prop scan;
  180 Hz pacing unchanged (p95 6 ms), GPU about +2 to +3 points with the
  lamp filling the view; tests 270 OK. Shots `research/before-after/D57D/`
  (local).
- Limit: warp cannot stand Duke in room 13 (he drops to a floor near the
  club's height, the camera under the room's floor line), so the lab sees
  the room from just under its floor. The user's look in the room decides;
  a save state there would help. Room 8 may be D57E's apartment lamp (lit by
  the same rule; not confirmed).

Closed out, 2026-11-22: user-accepted. Done; lab
`recomp/analysis/d57d/` trimmed to its scripts and results (shots kept in
`research/before-after/D57D/`). Follow-up backlog:
[D57K](#d57k---hanging-ceiling-lamp-gives-light-la-apartment) (the hanging
ceiling lamp of the user's UI slot 12, in the same room 8 as the second table
lamp).

### D57E - LA apartment lamp gives light

**Status: Done (closed with D57K, 2026-11-22). Dependencies: D57, D57K.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: a lamp in a Los Angeles apartment-building area should
light its surroundings, following the same conventions as the other lamps.
First step: confirm which level and room with the user (or their savestate).
Acceptance: the lamp lights the room around it.

Note, 2026-11-22: level 0 room 8 is a furnished upper apartment off the LA
street. Its shaded table lamp (type 228) has given light since D57D; its
hanging ceiling lamp (type 229) is [D57K](#d57k---hanging-ceiling-lamp-gives-light-la-apartment).
Ask the user whether either is this lamp; if so, D57E closes with them.

Work log, 2026-11-22 (Needs playtest; the user asked for them in order,
D57K first): D57K lights the room 8 hanging lamp. With D57D, every lamp of
the LA apartment set now gives light: the table lamp (type 228) and the
hanging lamp (type 229), in room 8 of levels 0 and 9 (the 21-level surveys
of D57D and D57K found no other copies of either outside the club rooms).
The level and room of the 2026-11-14 commentary are not on record (no video
from that day in the screencaps folder), so the user confirms on the D57K
playtest whether this is the lamp they meant; if so D57E closes with D57K,
otherwise a save state at the lamp starts it.

Closed out, 2026-11-22, with D57K: user-accepted. The
user went straight on to the same room's mood lighting (D57L), so the
apartment lamps of room 8 are taken as this lamp. Done.

### D57F - Time-portal machine crystal slots glow when filled (OBEY OR DIE)

**Status: Done (user-accepted 2026-11-20). Dependencies: D57, D08A43.** [Note 523](../documentation/523-d57f-crystal-slot-glow.md).
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: when the crystals are put into the final time-portal
machine, the slots should glow, in the visual language of the original
crystal holders. Work: a glow and light per filled slot, in the crystal's
color; correct after loads. Acceptance: an elegant glow per inserted
crystal, nothing on empty slots.

Work log, 2026-11-20 (Needs playtest; [note 523](../documentation/523-d57f-crystal-slot-glow.md)):
- Found: the start holders' colored light is ours, the D41D1 sign lamp at
  each crystal (`level00/05/09.lights`), bound to the crystal by type and
  place (D54). A crystal set into the time machine (level 5 holders 7, 10,
  11, the same generic holder as its first) sits at a new place, so it had
  no lamp: dark gray holders.
- Fix (`prop_lights.cpp`, Modernized Polymorph, game-wide): a crystal seated
  in a crystal holder where no level lamp is bound to it gets a steady live
  light with the color, reach, strength and offset of its type's level lamp
  (`level_lamp_bound`, new in `level_lights.inc`); it goes when taken.
  Start holders unchanged. Devices left alone: the first build also lit the
  D08A43 conveyor slot's crystal, which turned the red brick wall behind it
  muddy orange; rejected. Console `lamp crystals off|on` for A/B.
- Lab (fresh `level 5`, private cards, offscreen): blue and green set into
  holders 10 and 11, then red into 7 (another run): each lit in its color,
  empty holders dark; kept through a savestate save and load; green taken
  back out with E: its light goes (trace 1 -> 0). Conveyor slot: crystal
  in, no light. Shots `research/before-after/D57F/` (local). Unit tests OK.
- Not done: no extra halo (the light on the holder is the start holders'
  look; a D41S-style halo is the next step if wanted); levels 0 and 9 not
  exercised; the user's play through OBEY OR DIE is the playtest.

Work log, 2026-11-20, revision 2 (user: the top part of the machine should
not look like an emitter; only the floor panel and filled slots; if
anything, its dead center): the hanging top (type 192, levels 0 and 5) has
no lamp; the game lights its Gouraud faces nearly white. In Modernized
Polymorph its vertex colors are now scaled to 0.45 (dark metal under the
room's and the pad's light) and a soft cool halo breathes at its center disc
over the pad; it gives no light. Checked at the user's UI slot 9 save (level
0's machine, green and blue in): region mean (72, 90, 126) -> (51, 70, 106);
the green and blue crystals lit there too. Note 523 revision 2.

Work log, 2026-11-20, revision 3 (the user asked for the top not to be an
emitter, with light only from the center part between its claws; the
blood looked self-lit): the top still glowed because since D41P a model
takes the bake of the floor under it, here the pad under its blue lamp. The
top now takes no floor bake (live lamps at their real distance), keeps 0.6
of the game's light, and a live blue light with the halo sits at its center
between the claws. UI slot 9: top bright pixels (101, 126, 184) -> (70, 84,
113); level 5 the same. The blood is that bright with all our lamps off (its
own look). A general "hanging props skip the floor bake" rule touched 33
props in a level tour, so it is not in this job. Note 523 revision 3.

Work log, 2026-11-20, revision 4 (user accepted the top; the blood in UI
slot 9 still glowed): revision 3's blood
reading was wrong. The game draws a blood pool (flat, additive semi mode 1)
onto black before the floor (solid crimson, Vanilla (72, 6, 4)); our D17AT
host draw came after the floor and added it: (125, 28, 27), with or without
any light. Such faces are now drawn opaque: (62, 5, 2), the game's (74, 7,
3). Game-wide, `model_depth.inc`; `DNTTK_BLOOD_OPAQUE=0` restores. A shader
emitter-rule change was tried, made no difference and was reverted
(framework byte-identical). Note 523 revision 4.

Work log, 2026-11-20, revision 5 (user, UI slot 6: with `dnstuff` crystals
the machine did not open and red did not show): D08A43's slot rule took red
from machine holder 7 to an LA switch (type 477, +0x35 1 = on, red's
number) and emptied the holder. Fixed in `crystal_slots.inc` (devices need
the slot's and holders' type flags 0x01008000; a holder-seated crystal never
moves; crystals already moved return to Duke). UI slot 6: red returned,
inserted, the portal opens; level 5 conveyor cases pass. Note 523 revision
5, note 519.

Work log, 2026-11-20, revision 6 (user: the open portal looks black):
revision 4's opaque rule also caught the portal's sparkle, an additive
glow whose palettes are mostly near black. Only palettes with no near-black
blended entries (stains such as blood) are drawn opaque now, read from the
neon scan's async VRAM snapshot (or one of our own with LIGHTING ORIGINAL)
into a table shared with the redraw workers. UI slots 6 and 9, RELIT and
ORIGINAL: portal as Vanilla, blood solid. Note 523 revision 6.

Work log, 2026-11-20, revision 7 (user: the pad under the portal sprite
flickers; test on the real display): reproduced on the real display. The pad
stands exactly on a corner of the bake's 128-unit floor grid, and the floor
lookup (D41P, from the view with sub-unit rounding) jumped between four
floors and none as the eye moved. Lookup points snapped to 8 units: one
floor every frame, the pad steady on the real display. Note 523 revision 7.

Accepted 2026-11-20. User accepted. Done.

### D57G - Iron-ring chandeliers give light (RESISTANCE IS FEUDAL)

**Status: Done (user-accepted 2026-11-17; [note 436](../documentation/436-d41l-saloon-light.md) section D57G). Dependencies: D41L, D54.**
User, 2026-11-15, from their UI slot 1 save (runtime slot 0, level 7,
RESISTANCE IS FEUDAL): make the two chandeliers emit light. Backlog only;
no code yet.

Investigation (CONFIRMED from the savestate's RAM, not yet seen in game):

- A private copy of UI slot 1 was taken at the request (saved 2026-11-15
  01:33 UTC), with the player's two cards, in `recomp/analysis/d57g/cards`
  (local, ignored; hash-checked identical to the player's file). Duke stands
  in room 3 at (336, 520, 13737).
- The two chandeliers are static props of **type 372** (mesh `0x8013695c`
  in this save; 51 vertices, 20 FT4 + 20 FT3; tpages 41 and 0), both in
  room 3, hung high above the hall at (3081, -2619, 15821) and
  (3081, -2619, 10767). Model: a pentagonal iron ring about 2070 across
  (model y 570..950, y down) on five chains to an apex at y about -950, with
  a candle flame at each of the five corners (the tpage-0 FT3 diamonds, model
  y about 340..560, radius about 1000). The flames are part of the model, so
  unlike D41L's chandelier no flame quads need drawing (and D41Q's offset
  problem does not arise). Render: `recomp/analysis/d57g/m372.png`; prop
  census of the level: `props.txt` (`props.py`, `mesh.py`).
- Level 7 has **5** of them: rooms 1, 3 (two), 20 and 31. The fix is by
  model, so all five light, and any other level using the mesh.
- They are not lit today: D41L's `prop_lights.cpp` scan only knows the
  saloon chandelier (type 263, 28 vertices, signature `0x000c002c`), and
  `recomp/assets/lights/level07.lights` has no lamp at them. Room 3's only
  lights are the wall torches (type 484, `candle` style, about 2500 units
  away at x about 5500).

Work: add the type-372 mesh to the prop-light scan by a vertex signature
(as `chandelier_mesh`, not per-level data), with a warm candle light at the
ring (five candle points or one light at the ring center, whichever reads
best for the cost) and a broad fill below, tuned with the user against the
D41L chandelier; check whether these props turn or sway (place lights by
yaw, follow movement if any) and that D54 puts the light out if one is shot
down. Measure the GPU at 180 Hz in UI slot 1's hall (live prop lights, not
baked). Acceptance: from UI slot 1, both chandeliers visibly light the hall
below them and their own ring, in a matched before/after pair
(`research/before-after/D57G/`); the other three level-7 copies light too;
cost within the noise at 180 Hz; Vanilla and Classic unchanged.

Work log, 2026-11-17 (Needs playtest):

- **In** (title only, `prop_lights.cpp` / `prop_lights.h`): a new prop
  kind `prop_light_ring`, found by `ring_mesh` (51 vertices, list header
  `0x0014002c`, first vertex (-4, 948, 828), the apex (0, -955, -67)), so
  every copy on every level. Two lights each, placed by the prop's yaw: the
  candles, model (0, 450, 0) among the flames, (1.0, 0.80, 0.52), 0.9,
  radius 2400; the fill, model (0, 1800, 0), (1.0, 0.74, 0.46), 0.6, radius
  6000. Both shimmer as candles and join the D41L list (6 nearest Duke, room
  gate, D54 sputter-out). The model's own flames are a small tongue on each
  candle block, unseen from the hall floor, so a soft warm halo (D41L halo
  texture, 420 across, level 70) is drawn at each of the five candles, placed
  from the candle block's own vertices (14+8c..17+8c). Developer:
  `DNTTK_PROP_LIGHT_RING`, `DNTTK_PROP_LIGHT_RING_FILL`, `DNTTK_PROP_RING_AT`
  ("candle_y fill_y"), `DNTTK_PROP_RING_HALO` ("size level y").
- **Scan** (offscreen, private copy of UI slot 1): `level 7: 0 stoves, 0
  chandeliers, 5 rings, 10 lights`. The props do not turn or move (yaw 0,
  positions unchanged across reads).
- **Matched before/after** (same savestate, same camera steps, the HEAD
  build kept as `build-local/...d57g-before`), `research/before-after/D57G/`
  (local): `ring-near`, `ring-far`, `hall-below` (`-before`, `-after`,
  `-cmp`). RGB means: vault by the ring 45,46,46 to 84,75,62; the ring
  40,36,29 to 65,53,38; the floor below 26,18,16 to 50,37,27; the hall's back
  wall 44,37,27 to 51,43,32. Room 1's ring (a round tower; Duke moved there
  with `write_ram`, lab only) lights too: `room1-ring-off-on.png`. Rooms 20
  and 31: found by the scan (the same mesh) but not seen; moving Duke there
  put him out of the level.
- **GPU at 180 Hz** (headless, SDL offscreen on the real GPU, the player's
  controls and presentation copied, graphics custom so 180 holds; 15 s each,
  alternating; clock-weighted work): props off 16.1 / 11.6 / 15.4 % (mean
  14.4), on 15.6 / 15.9 / 13.6 % (mean 15.0). 180 presents/s held. The
  difference is inside the run-to-run spread. Excludes the compositor; not
  measured on the real display.
- **Vanilla**: no prop-light scan (no trace lines). Classic: unchanged code
  path (`visuals()` and the publish need Modernized Polymorph); not run.
- Build OK; `ttk-near-test` and `ttk-input-test` pass. No framework change.
- **Not checked**: D54 on these props (whether a ring chandelier can be shot
  down was not tried; the shared path puts out a broken prop's light).
  Tuning is the lab's first pass, to set with the user against the D41L
  saloon chandelier.

Closed out 2026-11-17: the user accepted the first-pass tuning.

### D57H - Red candles on iron stands give light (UI slot 9)

**Status: Done (user-accepted 2026-11-23; closed out; [note 547](../documentation/547-d57h-red-candle-stands.md)). Dependencies: D57G.**

User, 2026-11-18 (desktop), from their UI slot 9 save: this kind of candle
seemed not to emit light, so it should. Backlog only; no
code yet. Evidence: the user's UI slot 9 savestate (runtime file slot08,
level 8, saved 2026-11-18 00:44), copied (read only, the original
untouched; SHA-256 `a4c05503de06f520cd562f865df232765b10dd607d4b7368628e9fca0fa5f96c`,
identical to the player's file) to `research/savestates/d57h/` with its
`.ttk` and `.thumb` (local, never committed). Test on a copy of that file,
never the player's slot. The thumbnail shows a squat red candle with a small
flame on a tall iron stand, beside a log wall.

Work: first confirm the user's impression: check whether the candle
already gives light (any `.lights` lamp or prop light near it). If not,
identify the prop (type and mesh signature, as D57G did for the ring
chandelier), and light it by model in `prop_lights.cpp` so every copy on
every level gives a small warm candle light at the flame, breaking with the
prop (D54) and correct after loads (D41W). Acceptance: the candle in the
slot 9 view lights the wall and floor around it in a matched before/after
pair, other copies on the level light too, Vanilla unchanged.

Work log, 2026-11-23 overnight ([note 547](../documentation/547-d57h-red-candle-stands.md)):
the user's impression was right: no lamp, prop light or scan lamp sat at
the candle (the nearest, the level file's candle lamps on the type-498
props, 2900 and 4500 away). The candle is prop type 361, model `0x80131bd8`
(59 vertices, 190 x 730 x 190: iron foot, pole, drip tray, a hexagonal red
candle and the game's animated flame at y -336..-365, about 700 over the
floor). New prop-light kind `prop_light_candle_stand`, by model, game-wide:
one small warm candle light just over the flame (1.00 0.70 0.30, strength
0.7, radius 1400; 0.9/1500 went hot on the wall beside it in Relit), the
chandeliers' gentle candle flicker, and a soft warm halo round the flame; a
light fixture for D41AC and `lit_mesh`; breaks with its prop (D54). Survey,
all 21 levels: level 8 only, 22 copies (rooms 22, 23, 36, 39, 40, 41, 60).
Slot view (`lamp props off|on`): Relit 45.9 -> 70.3, Enhanced 41.5 -> 54.9,
Original 37.9 / 37.8 (identical but for the weapon's bob and the flame's
frame); rooms 39 and 23 Relit 26 -> 33 and 59 -> 73. Vanilla: no prop-light
activity. 180 Hz Relit: pacing p50/p95 6 ms, max 7-8, none over 10 ms
before and after; GPU (clock-weighted) about 16% -> 21% with the two candles
in view (two more shadowed prop lights; a cap to the nearest two changed
nothing and was not kept). Before/after: `research/before-after/D57H/`
(local). Needs the user's look on the real display (UI slot 9).

User review, 2026-11-23: accepted. Awaiting the closeout
instruction (status kept until then).

Closed out 2026-11-23: user-accepted. Done.

### D57I - Street lamp posts give sodium-vapor light (LA levels)

**Status: Done (2026-11-22). Dependencies: D57C.**

User, 2026-11-22, accepting D57C: the next backlog job adds lighting to these
lamp post models, as sodium-vapor lamps with a 1990s street-at-night feel.

- The lamps: the street lamp posts of the LA streets (one stands beside the
  "Subway" entrance in D57C's shots, `research/before-after/D57C/`, local; the
  tall pole with a lamp head at the left). First step: find the lamp post
  model(s) by a prop survey (the D57C lab `recomp/analysis/d57c/`, `props`
  and `faces` cases), every copy and every level that has them (D57C found
  levels 0, 5 and 9 share the LA street block); confirm with the user if a
  candidate is unclear.
- Look: high-pressure sodium street lighting, as on a 90s city street at
  night: a warm orange-amber light (low-pressure sodium is near
  monochromatic orange-yellow, about 589 nm; high-pressure a broader
  orange-pink-amber) thrown down from the lamp head in a pool on the
  pavement and road, a soft glow on the lamp head; research the color and
  falloff with sources before tuning. Optionally the slow warm-up or an
  occasional failing-lamp cycle on one or two posts, only if it reads as
  atmosphere, not a fault (D41AA's lesson).
- Scope: by model, game-wide, no per-level data (D41Z/D57C pattern in
  `prop_lights.cpp`); LIGHTING ENHANCED and RELIT; Original, Vanilla and
  Classic unchanged; cost measured at 180 Hz. Test on the real street: warp
  cannot stand Duke on some LA streets (D57C), so use a save state if needed
  (ask the user).

Work log, 2026-11-22 ([note 540](../documentation/540-d57i-sodium-street-lamps.md)):

- Found by prop survey: the post is prop type 160, a 26-vertex pole with an
  arm reaching out over the road to a cobra head whose lens (two faces
  painted with one white-hot bulb) is 2820 above the street. All 21 levels:
  posts only on levels 0 (6), 5 (5) and 9 (6), the shared LA street block.
- Researched HPS with sources (Philips SON datasheets: 1900-2000 K, x 0.540
  y 0.420, Ra about 20; out of sRGB, it clips to pure orange; the usual
  rendering 255 183 76; cobra heads aim down and out, IES type II/III). The
  light is 1.00 0.60 0.20, between the two.
- `prop_lights.cpp`: `street_lamp_mesh`, kind `prop_light_street`: one
  steady light per post out over the road (810 above it, 480 beyond the
  lens; strength 1.7, radius 2400) and a soft sodium halo on the lens.
  LIGHTING ENHANCED and RELIT; Vanilla and Classic unchanged (a `--vanilla`
  run makes no prop scan). Tuned on the level 0 street from a lab save (warp
  stood Duke on the street there): an orange wash at first, then separate
  pools, then the light moved out over the road so the post's own pole takes
  about half as much.
- Relit, road under a post's arm 41.4 -> 62.6, a facade out of reach
  unchanged; 180 Hz pacing unchanged (p95 6 ms both); GPU about +1.5 points
  for all prop lights in view. Tests 270 OK (2 skipped). Waits on the
  user's look on the real display (`research/before-after/D57I/`, local).
- Closed out 2026-11-22: user-accepted. Done. Lab
  `recomp/analysis/d57i/` trimmed to its scripts and results. Next up: D57J.

### D57J - Strip club lighting: a dark, hazy nightclub in Relit

**Status: Done (accepted 2026-11-22). Dependencies: D57I.**

User, 2026-11-22, closing D57I: review the lighting inside the strip club. In
Relit it is too bright all at once, like a room with every light on; it should
have colored lights that give the dark, seductive atmosphere of a hazy
nightclub. Research other club lighting too, as the aesthetic matters here,
and the club appears more than once in the game.

- Test spot: the user's UI slot 12 of 2026-11-22 17:15, copied to
  `research/savestates/d57j/` (local, never committed; the lab loads it as
  slot 11 from its own card copy, `recomp/analysis/d57j/`). Level 0, Duke at
  (6829, -9720, -3461) in the club: patterned green walls, the pink neon
  ceiling tubes, the "Bootylicious" sign, the pole stages with their red
  canopy lamps, tables and the bar. Lab shots `c0-*.png` (Original,
  Enhanced, Relit).
- What lights it now (MEASURED, lab `lamp list`, level 0): four D41D1 scan
  lamps in the club rooms 75 and 76, each at strength 0.6 and radius 4886 to
  6000 (red 1.00 0.26 0.31, pink 1.00 0.48 0.51, mint 0.60 1.00 0.72,
  magenta 1.00 0.27 0.67, all at y -10547), and the Bootylicious sign lamp
  (1.00 0.35 0.85, r 3500, flicker). Broad overlapping radii plus Relit's
  lamp gain (1.7x, reach 1.35x) give an even fill over the whole room: the
  likely cause of the all-lights-on look (not yet proven; first step a
  per-lamp off/on study, and whether Relit's dimmed base light is dimmed
  enough here).
- Look to aim for (research 2026-11-22, see below): a low ambient base;
  light in layers, brighter at the bar and entrance and darkest in the
  seating; saturated colored pools (magenta, red, violet, a cool blue
  accent) from the real fixtures, the pink neon tubes, the stage canopy
  lamps and the signs, so pools and dark gaps, not a fill; the dancers on the
  pole stages as the brightest, warm-keyed point of the room; a haze feel
  (light visible in the air round the lamps: halos or a light fog tint
  within the club only, if cheap). Optionally a slow color drift or chase on
  a stage, only if it reads as atmosphere (the D41AA lesson).
- Scope: the club in every level it appears in (find them: levels 5 and 9
  reuse level 0's street block; survey all 21 levels for the club's rooms,
  lamps or props, by data, not by level number). Game-wide rules, no
  per-level data where it can be avoided (fix the system, keep custom
  levels possible); where the lamps come from the level lamp files, a change
  to how scan lamps are made or tuned for such rooms is preferred over
  hand-placed lamps. RELIT first, ENHANCED reviewed too; Original, Vanilla
  and Classic unchanged; cost measured at 180 Hz (GPU clock-weighted).
  Before/after shots to `research/before-after/D57J/`; the user's look on
  the real display decides.
- Research so far (a start; widen it in the job): nightclub lighting keeps
  the ambient low because ambient light flattens the effect lighting
  ([Night meet light, lighting techniques for nightlife](https://www.slideshare.net/JackKelly25/night-meet-light-discussion-of-lighting-techniques-for-nightlife));
  layered zones, brighter near the entrance, accent-led lounges
  ([nightclub lighting guide 2026](https://betopperdj.com/blogs/news/stage-lighting-for-nightclubs-2026));
  fewer ambient fixtures, more highlights on architecture, narrow pin spots
  with gels making saturated pools over the bar (OHM Lounge,
  [Live Design](https://www.livedesignonline.com/mag/meditative-space-focus-lighting-adds-energy-and-color-manhattans-ohm-lounge));
  low moody light from under banquette seating
  ([Live Design, The Heat](https://www.livedesignonline.com/architainment/heat));
  haze makes beams and color visible in the air
  ([Showtec, nightclub lighting](https://showtec.co.uk/?p=167));
  table-dance clubs as "mood ... an aura of tension and drama"
  ([Robe case study](https://www.robe.cz/api/robe/pdfs/en/news/352));
  in game scenes the neon signs act as key lights, with fog for depth
  ([80.lv, neon alley in UE4](https://80.lv/articles/lighting-exercise-in-ue4-night-time-alleyway-with-neon-signs),
  [80.lv, cyberpunk lights and color](https://80.lv/articles/lights-and-color-in-cyberpunk-environments)).
  Still to study: reference clubs in games and film (Duke Nukem 3D's own
  strip club in Red Light District under EDuke32/Polymer, Hitman's Berlin
  club, Cyberpunk 2077's Lizzie's Bar, film neon interiors), with sources.

Work log, 2026-11-22 ([note 541](../documentation/541-d57j-club-lighting.md)):

- Cause (MEASURED, level 0, the user's view, Relit): all lamps mean 37.1,
  level lamps off (Relit's dimmed painted light alone) 14.6, Original 20.6;
  any one of the 13 club lamps off moves it by 3.3 at most. Relit's base is
  dark enough; the wash is four broad scan lamps plus sign lamps of
  3500-4224 at every table and tube, at Relit's 1.7x strength and 1.35x
  reach.
- The club by data: its fixtures by model in `prop_lights.cpp` (neon bar
  type 193, pole canopy 117, back bar 4). Survey of all 21 levels: levels 0
  (rooms 75, 76), 5 (17, 41; the burning club) and 9 (12) only.
- Research widened (real venues, games, film; note 541): low ambient, light
  only from visible fixtures, pools with dark gaps, magenta/red with a cool
  blue accent against one warm near-skin key on each dancer, thin haze.
- Change (`recomp/src/ttk/club_lights.inc`, new; `prop_lights.cpp`/`.h`,
  `level_lights.inc`, `relit.inc`): a room holding a club fixture is a
  nightclub room: Relit ambient 30%; scan lamps out; the other lamps
  saturated at 55% reach; added (not saved) a warm amber-pink key under each
  canopy (strength 4.0, radius 2000) and a magenta or blue gel pool down each
  spot can's aim; haze glows on the tubes, can lenses (with soft shafts) and
  canopies in Enhanced and Relit. `lamp club off|on` compares; `lamp save`
  keeps the file's values.
- Evidence: Relit mean / dark share before -> after: level 0 slot 40.6 / 17%
  -> 22.7 / 64%, level 0 stages 47.0 -> 28.8, level 5 50.1 -> 31.1, level 9
  48.5 -> 29.9; Enhanced reviewed (34.2 -> 26.7 on the slot view); Original
  and Vanilla unchanged. 180 Hz pacing unchanged, GPU no measurable change;
  tests 270 OK. Shots in `research/before-after/D57J/` (local).
- Needs playtest: the user's look on the real display.

Closed out, 2026-11-22: user-accepted. Done; lab trimmed to its scripts and
results (shots kept in `research/before-after/D57J/`).

### D57K - Hanging ceiling lamp gives light (LA apartment)

**Status: Done (user-accepted 2026-11-22). Dependencies: D57D.** [Note 543](../documentation/543-d57k-hanging-ceiling-lamp.md).

User, 2026-11-22, closing D57D: the next one is the light the user had just
saved in slot 12: check that light, then add it to the backlog.

Checked 2026-11-22 (lab `recomp/analysis/d57k/`, local; the user's UI slot
12 of 2026-11-22 19:49 copied to `research/savestates/d57k/`, local, never
committed; the lab loads it as slot 11 from its own card copy):

- The spot: level 0, room 8, the furnished upper apartment off the LA street
  (sofas, vanity with mirror, a TV, the D57D table lamp at (7781, -12060,
  7442)). Duke at (11136, -11769, 9863), looking up at the lamp.
- The lamp: prop type 229, a pendant hanging from the ceiling at (11969,
  -12842, 9424), 1430 from Duke: 16 vertices, 272 x 940 x 274; a cord from
  the ceiling (model y -470) down to a shallow four-sided cream shade (apex
  y 379, rim y 451, 272 across) with a white bulb hanging under it (y
  448..470, painted 248 248 248). Model first vertex (13, 470, -13) per the
  face dump; read the exact words for the matcher.
- Today it gives no light: room 8 has no lamps in `level00.lights`; ENHANCED
  is identical to ORIGINAL there (mean 118.1), RELIT only dims the painted
  light (98.8). The room's painted light is already bright, so Relit's base
  dimming and the lamp's pool decide how it reads.

Work: by model, game-wide, no per-level data (the D57C/D57D pattern in
`prop_lights.cpp`): a steady warm tungsten light at the bulb under the shade
(a pendant throws its light down and out: the floor and furniture under it
brighter, the ceiling above the shade darker), a soft glow on the bulb and
shade; LIGHTING ENHANCED and RELIT; Original, Vanilla and Classic unchanged.
First step: survey all 21 levels for the model (D57D's `lampsurvey` case);
D57D found room 8 on levels 0 and 9. Check whether Relit should dim this
room's painted light further so the lamp reads as the source. Cost measured
at 180 Hz; before/after shots to `research/before-after/D57K/`. The lab can
load the slot (warp could not stand Duke in this upper room in D57D).
Acceptance: the room under the lamp takes its light, judged by the user on
the real display.

Work log, 2026-11-22 (Needs playtest):

- Model words read from the slot (lab `verts`): first vertex (13, 470, 13)
  (the face dump's -13 above was a face corner), the last (136, 451, 137).
- Survey of all 21 levels: the model is in room 8 of level 0 and room 8 of
  level 9 (the same apartment set, at another load address); none elsewhere.
- `prop_lights.cpp`/`.h`: `pendant_mesh`, kind `prop_light_pendant`, by
  model, game-wide: one steady warm tungsten light just under the bulb
  (1.00 0.78 0.50, strength 0.5, radius 2200) and a soft glow on the bulb
  (300 across, level 40); ENHANCED and RELIT; Original, Vanilla and Classic
  unchanged. Developer `DNTTK_PROP_LIGHT_PENDANT`, `DNTTK_PROP_PENDANT_AT`,
  `DNTTK_PROP_PENDANT_HALO`. The table lamp's 1.2 bleached this brightly
  painted room (Relit 90th percentile 251); 0.7 still washed the wall; 0.5
  reads as a warm pool with the shade visible.
- Evidence from the user's slot: Relit 100.0 -> 131.4 mean (90th percentile
  119 -> 196), Enhanced 118.3 -> 139.8, Original identical; 180 Hz pacing
  p50/p95 6 ms off and on, GPU 17.4-17.6 % off vs 17.0-17.8 % on (no
  measurable cost); Vanilla no prop-light activity; tests 270 OK. Shots
  `research/before-after/D57K/` (local).
- Limits: one lab view (the slot looks up at the lamp); Relit does not dim
  the room's painted light further (a follow-up if the lamp should read as
  the only source); level 9's copy not looked at.

Closed out, 2026-11-22: user-accepted. Done; lab
`recomp/analysis/d57k/` trimmed to its scripts and results (shots kept in
`research/before-after/D57K/`). Follow-up backlog:
[D57L](#d57l---la-apartment-mood-lighting-hazy-and-mysterious-with-a-lights-out-glow)
(the same room's mood lighting and its light switch; user's resaved UI slot
12, next up).

### D57L - LA apartment mood lighting: hazy and mysterious, with a lights-out glow

**Status: Done (2026-11-22, user-accepted; [note 544](../documentation/544-d57l-apartment-mood-lighting.md)). Dependencies: D57K.**

On closing D57K (2026-11-22) the user filed the next job: what happens when the lights
go out in that room (slot 12 resaved, to be copied over). When the lights go
off with the switch in front of Duke, the room dims but the lamps stay
bright, a look the user liked. The room as a whole should become more
seductive (not like the nightclub): its big bright downward lighting is too
much for the apartment it is; it should be more hazy and mysterious, and some
recoloring of the light is fine if it suits. With the lights switched off,
some small light source should remain (perhaps the desk lamp, dimmed). Plan
it first and research the room's lighting, as was done for the strip club.

The spot: level 0 room 8, the furnished upper apartment off the LA street
(D57K; the same set is room 8 of level 9). The user's resaved UI slot 12 of
2026-11-22 21:05 is copied to `research/savestates/d57l/` (local, never
committed); Duke stands at the room's light switch.

Work, planned before it is built (as D57J):

1. Research (sourced, as D57J's nightclub study): how film, games and
   lighting design light a dim, intimate 90s apartment of this kind - low
   warm practicals (shaded lamps, a red or amber gel or bulb), haze, light
   kept low and off the ceiling, pools rather than a wash; and how a room
   reads after the main light is switched off (one practical left on, light
   from the window or the street, the TV).
2. Measure the room as the game draws it: its painted light in each mode,
   the lamps (D57D table lamp, D57K hanging lamp), the switch (what the game
   changes when it is flicked: the room's shade, a sector light, a flag),
   and why the prop lights stay bright after it (they do not follow the
   switch today).
3. A written plan with mock-ups or lab shots for the user to choose from
   before the build: the lit look (hazier, warmer or recolored, less of a
   bright downward pool from the hanging lamp) and the lights-out look
   (the hanging lamp goes out with the switch; a small light stays, e.g.
   the table lamp dimmed low, the window or the TV).
4. Build by rule, not by level data (fix the system, not the level): a
   room rule as D57J's club rooms (found by its fixtures, so level 9's copy
   follows), the switch read from the game's own state; ENHANCED and RELIT;
   Original, Vanilla and Classic unchanged; cost measured at 180 Hz;
   before/after shots to `research/before-after/D57L/`.

Acceptance: the room reads hazy and mysterious when lit, and when the switch
is flicked a small light remains, judged by the user on the real display.

Work log:

- 2026-11-22 (research, measurement and plan; nothing built).
  [Note 544](../documentation/544-d57l-apartment-mood-lighting.md). Lab
  `recomp/analysis/d57l/` (local), from the user's slot 12 of 21:05 (copied
  to `research/savestates/d57l/`); player saves and settings unchanged after
  every run. Measured: the switch sets level flag `0x400` and changes room
  8's light color (room record +0x54) `60 60 60` -> `10 10 10`; the two prop
  lamps (D57D table lamp, D57K hanging lamp) never read it, hence the dark
  room with both lamps at full. Survey of all 21 levels: only level 0 room 8
  and level 9 room 25 (dark from the load) are not `80 80 80`. Room 8's
  street window is a portal into an outdoor room (room 3). Relit counts the
  room as unlit (80%). Sourced research (Body Heat, Eyes Wide Shut, Lost
  Highway, Drive, Blade Runner in American Cinematographer; the DOE tungsten
  dimming curve; Level Design Book, Robert Yang, The Dark Mod). Mock-ups
  with developer tunes and session lamps (`research/before-after/D57L/plan/`,
  local): lit L3 (warm) and L4 (rose), lights-out D3 (table lamp low and
  amber plus a faint street glow) and D4 (the table lamp alone). Plan: lamps
  follow their room's light color game-wide (ceiling fixtures go out,
  plug-in lamps turn low and warmer), an apartment rule found by the hanging
  lamp (Relit ambient 45%, the chosen looks, window glow at portals to
  outdoor rooms, a thin glow round the shades). Waits for the user's choice.
- 2026-11-22 (build). The user chose the L4 rose and D3.
  Game-wide: prop lamps read their room's light color each image; under
  0x40 (switched off) electric fixtures go out and a table lamp turns low
  and amber (D3). Apartment rooms (holding the hanging lamp): the rose
  hanging lamp and warmer table lamp (L4), Relit ambient 45%, a sodium glow
  inside each portal into an outdoor room (level 0's window; strength 0.35,
  radius 1400 to match D3 once centered in the opening). Lamp halos follow
  their own prop (the draw's registers give the record; none missed).
  `lamp apartment off|on`. Relit room views lit 82/78/89 -> 56/59/64,
  switched off 28/39/37 -> 15/31/28; Original identical; the club's pass
  unchanged; 180 Hz pacing p95 6 ms, GPU within noise; Vanilla no activity;
  tests 270 OK. Shots `research/before-after/D57L/` (local). Level 9's copy
  takes the rule without a window glow and was not seen in the lab. Needs
  the user's look on the real display.
- 2026-11-22 (playtest 1). The user accepted the look apart from a little
  haze around the hanging lamp when it is switched off. Lab, the resaved slot: no halo of ours round the
  switched-off lamp (pixel-identical with prop lights on/off); the save
  thumbnail's glow also appears with the fix, so it is not the shown image.
  Fixed a real gap: the halo's look was reset by each prop rescan and only
  restored by the light pass, so the old warm halo could show (pause/save
  screens, the image after a rescan); the halo now reads its room's light
  color itself. Waits for the user's look with this build.
- 2026-11-22 (playtest 2). The user asked for the halo back while the light
  is on, and gone while it is off. The lit rose halo (level 28) sank into the rose wall; now a
  warm-white bulb glow, 300 across at level 60 (lab A/B/C: the D57K halo
  faint, pale rose washed out). Off: none (checked 3x bright, live flick).

Closed out, 2026-11-22: user-accepted. Done. The user's follow-up report (saturated reds glowy in dim light,
Duke's shirt and the medkit, the strip club too) is the Relit emitter test,
not this job: new job D41AC. Lab trimmed to its scripts and results.

### D57M - Obey or Die apartment: dangling bulb

**Status: Done (user-accepted 2026-11-23). Dependencies: D57L.**

User, 2026-11-23 (new slot 12, to be copied first): the same apartment in
level 5, OBEY OR DIE, has a dangling light bulb; make it emit light properly
with a moody treatment like the apartment room's. Only one light, so a quick
job. Save copy (UI slot 12, internal slot 11,
2026-11-23 01:07) in `research/savestates/d57m/`.

Work: find the bulb by its model (D57K's survey found the hanging lamp,
prop type 229, only in levels 0 and 9; level 5's bulb is likely another
model) and its room; give it a light by rule, game-wide like D57D/D57K
(prop_lights.cpp), and the D57L apartment mood (club_lights.inc apartment
rooms: low Relit ambient, warm pools, a soft bulb glow; the switch, if the
room has one). ENHANCED and RELIT; Original, Vanilla and Classic unchanged;
cost at 180 Hz; a before/after shot.

Acceptance: the bulb lights the room with the apartment's mood, judged by
the user on the real display.

Work log, 2026-11-23 ([note 546](../documentation/546-d57m-dangling-bulb.md)):
the bulb is prop type 929 (model `0x80141e40`, a cord and two crossed bulb
quads, 84 x 604 x 84) in level 5 room 8, the apartment set; it gave no light
and the D57L rule found no apartment room in level 5. New prop-light kind
`prop_light_bulb`, by model and game-wide (survey: level 5 only), a hanging
lamp in every rule: it follows its room's switch, marks its room as an
apartment room (Relit ambient 45%, the street's sodium glow at the window,
which level 5's apartment has) and gets a low warm dimmed-tungsten pool
(1.00 0.58 0.34, 0.45, 2000) just under the glass with a hot glow on the bulb
(the Relit ambient grays its texture otherwise). ENHANCED and RELIT; Original
identical (slot view 64.7 before and after), Vanilla and Classic not touched.
Slot view Relit 55 -> 72, Enhanced 65 -> 77; 180 Hz pacing unchanged, no
measurable GPU cost. Lab only: the user's look on the real display decides.

Closed out 2026-11-23: user-accepted. Done.

### D57N - GOLD AND GUNS lava-glow texture upside down (UI slots 10 and 12)

**Status: Done (user-accepted 2026-11-23; closed out; [note 552](../documentation/552-d57n-lava-glow-upright.md)). Dependencies: D57A.**

User, 2026-11-23: in save slots 12 and 10 a texture appears upside down (a
baked-in light for an extreme lava glow, which the user did not think looks
very good). First experiment: flip vertically the two faces under the
crosshair in those saves, which do not line up with the texture's other use.
File a job first, then do the work. Saves: the user's UI slot 10 (runtime slot09, 12:14) and UI slot
12 (runtime slot11, 12:13), level 3, copied read only (hash-checked) to
`research/savestates/d57n/`.

Work: find the faces under the crosshair in both saves and the texture (and
its other uses); flip the two faces' texture vertically so they line up,
preferably by a rule that finds every face of this texture laid the other
way (no per-level data); Modernized only, Vanilla unchanged. Acceptance: the
two faces line up with the texture's other uses in the user's look; a
possible follow-up is a better-looking glow.

Work log, 2026-11-23 ([note 552](../documentation/552-d57n-lava-glow-upright.md)):
a ray through the crosshair finds, in both saves, a sloped wall face of the
lava pit's lower band (room 49, record `0x801af438`; room 53, `0x801b5ed4`)
with texture entry 1725 (page `0x18`, palette `0x278`), a warm painted glow.
Of its 98 wall faces 80 run with the glow at the lava and 18 the other way
(entries 1725, 1726, 1784, 1918, 1919, 1921, 1928; rooms 49, 52, 53). Rule,
game-wide: a baked-glow wall texture (strong gradient along v, its bright
end fiery) mostly laid one way up has its other faces' v mirrored at draw
time (the list in mod memory for the redraw workers, built with the lava
scan from its VRAM snapshot). GOLD AND GUNS: those 18 faces; brown stone
gradients are not glows (a first version without the hue test caught one).
Both saves: the band now glows at the lava like its neighbors; stable over
40 presents at 180 Hz. Vanilla and Classic unchanged. Needs the user's look
(UI slots 10 and 12).

Follow-up, 2026-11-23 ([note 552](../documentation/552-d57n-lava-glow-upright.md)):
the user accepted the look, then reported that the pit ledge's shadow (new UI slot 12) shifts
as Duke walks, and the atomic health's glow is swallowed by the lava's. The
shadow: the nearest two of 15 lava pools changed every few thousand units as
Duke walked; the pools are now one per room (5 on GOLD AND GUNS) with a 4000
hand-off, so along the ledge the same two lights cast it. The atomic health
(found by both its models) is a glowing item: its own cyan and red keep
their glow in Relit and a soft cyan halo breathes round it. 180 Hz pacing
unchanged, lava about +4 GPU points at that view. Needs the user's look.

Closed out 2026-11-23: user-accepted. Done.

### D57O - GOLD AND GUNS corner wall texture slanted (UI slot 10)

**Status: Done (user-accepted 2026-11-24; closed out; [note 556](../documentation/556-d57o-slanted-corner-texture.md)). Dependencies: D57N.**

User, 2026-11-24: in the user's slot 10 one surface's lines do not line up
(an area of earlier texture work); rotate this texture so it lines up with
the adjacent textures. Save: the user's UI slot 10 (runtime slot09, 2026-11-24
16:57), level 3, copied read only (hash-checked) to
`research/savestates/d57o/`.

Work log, 2026-11-24 ([note 556](../documentation/556-d57o-slanted-corner-texture.md)):
the crosshair ray hits room 49's record `0x801af4ec` (texture entry 1782,
page `0x18`, palette `0x238`, the striped rock of the pit's upper band), a
sloped corner-filler triangle between the diagonal wall above it and the two
bands either side. Its top edge carries u 63 -> 0 at v 128 like the wall
above, but its bottom corner copies the top-left corner's u (63) instead of
the u straight above it (31.5), so the vertical stripes run along the
diagonal. Fix (`near_clip.cpp`, `upright_slanted_triangle`, Polymorph world
path, Modernized), for this face only (level 3, texture entry 1782, which
no other face uses; the user confirmed it is just the one texture in that spot).
A first version did it as a game-wide rule, which would have changed dozens
of faces on other levels. First try: the bottom corner took the u of the
top edge's middle (stripes straight down). The user asked for it turned
further counter-clockwise, like the sloped triangle to its right. Final: like that triangle (`0x801af4fc`), the bottom corner takes
the u of the top corner above it in x (u 0). The stripes now carry on
seamlessly from the wall above and the sloped band beside it
(`research/before-after/D57O/`, local); 20 presents in a row at 180 Hz are
identical. Vanilla and Classic unchanged.
Developer: `DNTTK_SLANT_FIX=0`.

Closed out 2026-11-24: user-accepted. Done.

### D41T - Explosions light cheaply: one light per chain, no blast shadows

**Status: Done (2026-11-14). Dependencies: D50E.**
User, 2026-11-14, after the D50E barrel crash: merge every barrel chain in
the game (MINER 69ER has a barrel section too) in a full optimization; the
cheapest option overall is preferred, keeping the effect simple and cheap,
and the work should look out for similar issues elsewhere in the game.

How it works today (read 2026-11-14 from `src/ttk/dynamic_lights.inc` and
`light_shadows.inc`; nothing changed). Every explosion goes through
`light_blast_at`: TNT barrels through the shake hook (`lights_shake`, ra
`0x800973e0`); dynamite, pipe bombs and grenades, rounds and gibs through the
blast sound hooks (`lights_sound`, `lights_sound_water`). The vest pig is
probably lit as a gib blast (same routine as `0x8006413c`; not verified).
Each blast:

- adds its own light (`light_srcs[24]`; a barrel 9000 reach, 20 tics);
- is a shadow caster, so it claims a new cube map (up to
  `shadow_new_per_tick` = 8 a tick, 16 slots). Gib bursts claim one too;
- calls `lights_publish()` at once, so the whole light view is rebuilt per
  event: lamp search and sort, props, TVs, `shadows_assign`, the bake marks.
  A 20-barrel chain rebuilds it 20 times in one tick.

What goes wrong in a chain:

- casters past the maps go black (`l.r=l.g=l.b=0`, lines 211 and 235) but
  keep their slot and full reach. A faded caster in the top 16 can reach
  color 0 and still gets a map drawn. The D50E core showed about 20 barrel
  lights in the room, most at color 0;
- the table fills first come: lamps up to 32 - 8, then up to 8 fire lights
  (burning objects, flames) take the 8 slots kept for blasts and flashes, so
  a chain that sets things burning can leave explosions with no light at all;
- `light_add` replaces the oldest entry when full, so in a firefight the
  long-lived blasts are pushed out first by muzzle flashes and sparks;
- `lights_flight` takes the first 8 rounds in flight by pool index, not the
  nearest.

How other engines do it (looked at 2026-11-14):

- EDuke32 Polymer (source on this machine): each EXPLOSION2 gets a point light
  for about 2 tics (`lightcount = 2`). Point lights get no shadow maps (only
  spotlights do, `polymer.cpp` 6213). Low-priority lights are skipped, and a
  surface draws at most `pr_maxlightpasses` lights (5 by default).
- Quake (the engine under Alkaline, id's released source): one dlight per
  explosion (radius 350, gone in 0.5 s, decaying). No shadows. 32 slots; when
  full, a new light overwrites an old one.
- Hexen II: `gl_glows` / `gl_missile_glows`, cheap additive halos, no lights.

Work, cheapest first (Modernized Polymorph only; Vanilla and Classic
unchanged):

1. One light per chain: a blast near a live, still-bright blast (a reach and
   tic window, to be measured) feeds that light instead of adding one. It
   moves toward the newer blast, brightens a little (capped) and lives a
   little longer. Every explosive type shares it.
2. Blasts cast no shadows: a short flash, as in Polymer and Quake. No cube
   maps for blasts or gibs.
3. A light that is dark this tick (color 0, envelope near 0) is not published
   and sets no mask bits.
4. When over 32, keep lights by importance (the existing `shadows_assign`
   score: brightness, reach, distance), not table order. Blasts and fire
   share the reserved slots by score.
5. Rebuild the light view once a tick, not on every event.

Since D41P2 (field laptop, merged 2026-11-14): with a bake shown, the fixed
lamps leave the live light list (light only through the bake), so the table
has more room for blasts. A chain can still fill it, because blasts
(`light_srcs[24]`), fire and rounds in flight add up to more than 32.
Re-measure the table during a chain before step 4.

Acceptance: before/after matched shots of one barrel and of a chain (the
user's RESISTANCE IS FEUDAL room; MINER 69ER's barrel section); measured at
180 Hz and on the field laptop during a chain (no frame spike, fewer
lights); the user's playtest.

Work log:

- 2026-11-14 ([note 472](../documentation/472-d50e-d41t-barrel-chains.md) sections 2-4). Barrels spawn in the lab: types with flag bit `0x10000` go to the barrel blast (level 7 type 944, level 2 type 299). Measured before: 11 bunched barrels gave 11 lights, 11 casters, 10 maps and 11 rebuilds in one tick; the blast reserve was counted before D41P2 took the baked lamps out; casters past the maps stayed listed dark. Built: one light per chain for every explosive (within 4500 units and 12 tics; moves 65% toward the newer blast, +12% brightness per blast up to 1.6x, +5% reach up to 1.35x, life +2 tics up to 32); no blast shadows; dark lights leave the list; candidates staged in 64 entries and cut to the 32 most important (the D41F score); nearest 8 rounds in flight; the full source list replaces its dimmest; one rebuild a tick (dirty flag, rebuilt at the image's capture when needed). After: 1 chain light, 0 blast maps, 1-2 rebuilds a tick. 180 Hz offscreen, 12 bunched barrels, 3 interleaved runs (user watching YouTube meanwhile): GPU rise over the chain +1.7 to +3.4 points against +8.6 to +10.6, peak 62-77% against 88-93%, 0 misses either way. Look tuned on ULTRA (one fireball traveling with the chain instead of the corridor flattened white), checked on BALANCED; SIMPLE has no dynamic lights. Pictures: `research/before-after/D41T/` (local). Remaining: the user's playtest (RESISTANCE IS FEUDAL room, MINER 69ER) and the field laptop measurement. Needs playtest.
- 2026-11-14: accepted and closed. The field laptop measurement was not made; the user accepted on play. Follow-up: D41U (explosion chain audio).

### D41U - Explosion chains sound as one blast

**Status: Done (2026-11-14). Dependencies: D41T.**
User, 2026-11-14, closing D41T: consolidate the audio too, the same way the
explosions were consolidated.

How D41T works (so the audio can follow it): nothing is worked out ahead of
time. The game decides which barrels chain while it runs (a blast damages what
is near it, and a barrel that dies goes off a few tics later). D41T only
watches: when a blast happens within 4500 units of a blast light still in its
first 12 tics, it feeds that light instead of adding one. So a row of barrels
that all go off becomes one light, and a barrel too far away to be set off
simply never joins (its own light starts if it is shot later).

Known (notes 370 and 396): the barrel blast routine `0x80097090` plays no
blast sound of its own; dynamite, pipe bombs, grenades, rockets and gib bursts
call the sound routine `0x8006b73c` (`0x8006b270` under water) with the
blast's position. Where the barrel's bang comes from is not known yet.

Work (Modernized only; Vanilla unchanged):

1. Find every explosion's sound call, the barrel's included (a sound trace
   while spawned barrels go off, `spawn 944` in level 7, `spawn 299` in
   level 2), and count the voices a chain starts today and what they cost
   (SPU voices taken, other sounds cut off).
2. The same rule as the light: a blast sound within the chain's reach and
   window while one is still loud is not started again; the playing voice
   carries the chain (perhaps louder, capped), so the chain is one big bang
   and a rumble, not a stack.
3. Keep what makes a chain read: the first bang at once (no delay), and a
   barrel far enough away to be its own blast keeps its own sound.

Acceptance: a measured voice count before and after on a barrel chain (level
7 and MINER 69ER), no other sound cut off during a chain, and the user's
playtest.

Work log:

- 2026-11-14 ([note 473](../documentation/473-d41u-blast-chain-audio.md)). Found the barrel's bang: the object death-sound dispatcher `0x80098a88` (a switch on type) plays the type's sound, `0x8006b270(0x6002, barrel+4, 0x800)` for type 944 and `0x6001` for TNT 299; a barrel is a type with flag bit `0x10000`, so no per-level data. Measured before: one voice per barrel (8 barrels 8 voices, 5 started in one tick; 20 bunched took all 24 SPU voices, which the game never steals, so other sounds could not start; the mix clipped, -0.5 dBFS). Built (`blast_audio.inc`, Modernized, not Classic): the first blast plays at once; barrels within 4500 units of a chain whose bang began under 15 tics ago are refused and swell and move its voice; the chain's next stage adds one deeper rumble (pitch -2, about 3 semitones down); a chain still going after 15 tics bangs again with the old voices ducked to a tail; rockets, grenades, pipe bombs and dynamite join only when they go off together (RPG blasts 13-14 tics apart each bang). After: 1 barrel unchanged; 8 barrels 3 voices over the chain, 20 bunched 2, MINER 69ER 2; peak 6-8 SPU voices in use; no clipping; held RPG fire identical to before; `chainsound off` reproduces the original. Native group D41U passes (the suite now links; it stops later at older stale groups). Recordings and waveforms in `research/before-after/D41U/` (local). Trade-off for the playtest: the chain's peak is about one close barrel's (one voice is at the SPU ceiling), longer and with a second boom; knobs in note 473 section 5. Not exercised in game: dynamite, pipe bombs, under water. Needs playtest.
- 2026-11-14: accepted and closed.

### D41V - Lighting with DRAW DISTANCE ORIGINAL

**Status: Done (user-accepted 2026-12-12). Dependencies: D41A, D17AR4.**
With DRAW DISTANCE ORIGINAL none of the lighting effects show: LIGHTING
ENHANCED and RELIT, the baked lamp light, LIVE SHADOWS, MODEL SHADOWS and
GLOWS. Measured 2026-11-14 (UI slot 2, FRAME RATE 120, matched shots): Relit
and Enhanced at ORIGINAL are pixel-identical to LIGHTING OFF. Cause (CODE):
the lights are attached to each image in the host world pass
(`host_visibility.inc` `host_vis_walk` -> `lights_upload`), which
`draw_distance.inc` `draw_distance_apply` reaches only with EXTENDED; at
ORIGINAL the pass never runs, so the lights are never uploaded and Relit's
camera room stays unknown. Interim (built 2026-11-14): OPTIONS grays out
LIGHTING, LIVE SHADOWS, MODEL SHADOWS and GLOWS while DRAW DISTANCE is
ORIGINAL ("NEEDS DRAW DISTANCE EXTENDED, IN ADVANCED"). Fix: run the host
world pass (or at least the light upload and Relit's room) with the original
view limits, so ORIGINAL keeps the game's own range and gets every lighting
effect; then remove the gray-out. Acceptance: at ORIGINAL, Enhanced and
Relit draw as at EXTENDED within the original range (matched pictures),
the original draw distance unchanged, Vanilla unchanged, the user's check.


Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/d41v/` (local;
private card copy, UI slot 2 on LEVEL 6, offscreen, first person; player
files hash-checked by every run).

- Fix: with DRAW DISTANCE ORIGINAL the game's own walk keeps drawing the
  world (its range and rooms unchanged; in Polymorph every face still goes
  through the near clip, which attaches lit corners and the bake). What was
  missing is what the lighting reads from the host pass. New
  `host_vis_lights_only` (host_visibility.inc), called from
  `draw_distance_apply` at the room walk when the draw distance is not
  EXTENDED: the camera from the walk's a0 goes to `lights_upload` (lights,
  live shadows, glows, the bake's lamp levels), and the rooms shown are the
  game's own portal list (`0x800d68a8`/`0x800d68b0`) with the eye's room
  first (`eye_room_for`), for Relit's room and the lamps' room gate. Object
  widening and sleeping enemies keep their own EXTENDED gates; no view limit
  is written. Modernized only (Vanilla returns at once). Counter
  `host_visibility.lights_only` in the debug JSON.
- The OPTIONS gray-out ("NEEDS DRAW DISTANCE EXTENDED") is removed
  (`game_menu.cpp` `needs`); the manual's LIGHTING paragraph updated.
- Measuring: a shot 30 frames after a load catches the bake's lamp levels
  arriving at a different image in each run (the D41W arrival), so an early
  comparison showed ENHANCED lighting 10,000 pixels at ORIGINAL against
  95,000 at EXTENDED, and a rerun 10,000 at both. Settled shots (400 frames)
  repeat pixel for pixel and are what the numbers below use.
- Evidence (settled; lighting's contribution = the setting minus LIGHTING
  OFF at the same draw distance): RELIT in the save's view, mean brightness
  -2.38 at ORIGINAL and -2.37 at EXTENDED, 277,584 and 290,317 pixels
  changed, correlation 0.77 (EXTENDED also draws farther). Lamps ungated
  (`lamp gate off`), near wall drawn at both: 41,865 and 45,811 pixels
  changed, correlation 0.97. A lamp-lit wall at a warp spot: ENHANCED 13,662
  and 13,675 pixels, correlation 0.99. Before the fix ORIGINAL was
  pixel-identical to LIGHTING OFF (2026-11-14). Shots:
  `research/before-after/d41v/` (local).
- Limits: the room gate at ORIGINAL uses the game's own room list, so a lamp
  in a room the game does not draw stays out (as intended by the gate);
  Vanilla untouched by code (returns before any work), not reshot; real
  display, 180 Hz and Classic not checked.

**2026-12-12 - Done.** User accepted.

### D41W - Lights arrive late after a load

**Status: Done (2026-11-17, user-accepted). Dependencies: none.**

User, 2026-11-16 (field laptop): when the game loads, the lights take a
while to appear, and loading felt slower. At the time the player's
LIGHTING was RELIT, whose bake atlas is about 60% larger (DUKE HILL level 3:
4096x2746, 90 MB against 4096x1729, 56.7 MB with LIGHTING ON), loaded from
the cache in 40-137 ms (slower when it was not already in memory), then
uploaded and the lamp scan run off the game thread. Work: time each stage
from a load to the first lit frame (cache read, upload, lamp snapshot and
scan) at RELIT and ON on the field laptop, and cut or hide the gap (keep
the previous level's lighting off until the new bake is ready, prefetch
the cache, upload in parts). Acceptance: lights present from the first
gameplay frame after a load, pictures unchanged afterwards.

Work log, 2026-11-16 (measured, field laptop's real screen): after a
savestate load with Duke idle, shots at frames 5-360 compared with the
settled picture (frame 360), two runs each at 2x: DUKE HILL's town settles
around frame 30 with LIGHTING RELIT (difference 10.4, 7.4, 5.5-7.9, then
3.0 at frames 5, 10, 20, 30) and around frames 10-20 with ON (5.5, 3.2-5.0,
3.0-4.1); UI slot 2 shows the same at both (its frame 5 is D17BK's 4:3
picture). So RELIT's lights arrive about a quarter of a second later.

Work log, 2026-11-17 ([note 505](../documentation/505-d41w-lights-after-a-load.md); lab `recomp/analysis/d41w/`, local).
Stage times after a load (new trace line `[TTK bake] level N after the load`,
`[gl bake]` with a monotonic stamp): the game thread published the bake as
soon as it was read, so (D41P2) the fixed lamps left the live list, while the
renderer uploaded the atlas 4 MB an image and only then drew with it: 9-15
images with neither the live lamps nor the bake (CODE, MEASURED: DUKE HILL's
porch unlit in matched shots, 2.2 mean difference against 0.3 for the live
lamps). Before that the bake waited for the prop lamps' wall checks, 8 a
tick (110-400 ms). Built: the renderer uploads a new bake into separate
textures while the shown ones stay (framework, so a LIGHTING change never
drops the bake either) and, while none is shown, uploads for up to 6 ms an
image; the game publishes the bake (face map, floor grid, live lamps off)
only when `psx_mod_lightmap_shown()` says the renderer draws with it (2 s
fallback); the renderers' copy is made before the floor grid; the wall
checks run as many as fit in 8 ms a tick while no bake is shown. Developer
`DNTTK_BAKE_WAIT=0` and `PSX_BAKE_UPLOAD_MS=0` give the old timing. Measured
(RELIT, load to bake on screen): desktop 496/433 ms -> 312-317/192-200 ms
(level 6 / DUKE HILL); field laptop offscreen 703/592 -> 464/263 ms, cold
cache 671/733 -> 391/177 ms, its real 60 Hz screen 770/752 -> 411/394 ms;
ON on the laptop 589/456 -> 375/165 ms. Matched frames against a same-level
reload (the bake from its first frame): no lampless frame in the new build
(DUKE HILL desktop 0.31 then 0.00 from 360 ms; laptop real screen at most
0.81). LIGHTING switched in play: no dip. Vanilla smoke run: no bake code
runs. Local tests: 262 pass (2 skipped), the five CI runtime tests pass, the
exported patch applies to the pinned source and matches the tree. Limits:
the bake still arrives 180-460 ms after the load, the live lamps (about 0.3
mean difference from it) light the level until then; the first picture comes
about 75 ms after the load. Not measured on the TV PC. Needs the user's check
on the field laptop (rebuilt with this change).

- 2026-11-17: accepted and closed.

### D41X - Does the barrel in UI slot 12 really emit light?

**Status: Done ([note 533](../documentation/533-d41x-fire-barrel-light.md)), accepted 2026-11-22. Dependencies: D41.**

User, 2026-11-22 (while playtesting D53G): the user questioned whether the
barrel in slot 12 really emits light. Work: on a private copy of UI slot 12, identify the barrel
(object type and level) and what lights it: the original's own vertex
colors or light, a D41 dynamic or prop light (`prop_lights`), a glow (D41
glows) or the lamp bake. Compare with the original (Vanilla, `--dynamic-lights
off`, glows off) and decide with the user whether the light fits the object.
Fix the rule for the whole object type, not this one level (no per-level data).
Acceptance: the user agrees the barrel's lighting matches what it is.

Work log, 2026-11-22: the warm patch round the slot 12 barrel (fire barrel,
prop type 220, LEVEL00 room 22) is the original's painted vertex light
(Vanilla, Original and Enhanced alike); none of our lights lit it on level 0
(the steady `scan room 22` lamp adds about 0.3 levels there and in Relit only
dims the room to 60%), while level 5's barrel alone had a sign lamp from its
level file. User chose a real fire light for every fire barrel. Now
`prop_lights.cpp` finds the barrel by its model data in the prop scan (7 on
level 0, 1 on level 5) and gives it a warm flickering fire light in its
flames (1.0 0.52 0.18, strength 1.3, radius 3000, model y -300) that sputters
out when it blows up (D54); the sign scan skips it (`prop_light_lit_mesh`)
and level 5's barrel lamp line is removed. Original, Vanilla (pixel-identical)
and Classic unchanged; 180 Hz redraws clean. Waits on the user's look on the
real display ([note 533](../documentation/533-d41x-fire-barrel-light.md)).

Closed 2026-11-22, user-accepted. Follow-up
backlog: D41Y (construction barricade warning lamps).

### D41Y - Construction barricade warning lamps flash

**Status: Done (user-accepted 2026-11-22, [note 534](../documentation/534-d41y-barricade-warning-lamps.md)). Dependencies: D41, D41X.**

User, 2026-11-22 (accepting D41X, in a new UI slot 12 save): add flashing
lights to this construction barrier object too. Save
copy: `research/savestates/d41y/` (local).

What is there (MEASURED, offscreen on a private copy): the save is LEVEL00
room 20, Duke at (-12530, -6015, 41418) facing two orange-and-white
construction barricades. Each is a static prop (kind 1) of type 128, model
9 vertices (first (-205, 255, -119), last (-205, -255, 2); at `0x80125fc4`
on level 0), with a small amber warning lamp drawn on its top rail. The lamp
is steady in the original (the D41D1 sign scan rates it a non-animated
glow, color 1.00 0.77 0.00, about 2237) and casts no light: no lamp file
binds type 128, and our lights give it none. Level 0 places four (rooms 20
and 23, two in each); other levels not surveyed.

Work, the D41X way (one rule, no per-level data):
1. Survey every level for type 128 (and any other barricade or warning-lamp
   models) with the level select.
2. Find the lamp's faces in the model (the bright amber texels) and their
   model position.
3. Modernized Polymorph: the lamp blinks like a real barricade light (about
   1 Hz, on/off with a soft edge, a per-barricade phase so a row does not
   blink in lock step), drawn as a glow over the lamp face (D41L drawn
   extras) and casting a small amber blinking light (`prop_lights.cpp`, found
   by model data like the fire barrel; lit by LIGHTING ENHANCED and RELIT; out
   when the barricade breaks, D54). Exclude the model from `lamp signs`
   (`prop_light_lit_mesh`).
4. LIGHTING ORIGINAL keeps the lamp steady with no light? Decide with the
   user whether the blink itself (a drawn change) belongs to every LIGHTING
   setting or only ENHANCED and RELIT. Vanilla and Classic unchanged.

Acceptance: in UI slot 12 the barricade lamps blink and light their rails and
the ground around them at 180 Hz on the real display; every barricade in
every level does the same; breaking one puts its light out; Vanilla
pixel-identical; the user agrees it looks like a real barricade light.

#### Work log

2026-11-22 (Needs playtest). Found: **the lamp already blinks in the
original.** Its face (face 0, a 16 x 16 quad on top of the A-frame) is an
animated texture, 2 frames of 600 ms, lit amber and dark, all barricades in
step (one shared animation record); the frame words alternate every 0.6 s in
RAM and on screen. The card's "steady" was a misreading of the sign scan's
static rating. What was missing was light. `prop_lights.cpp` now recognizes
the barricade by its model data (9 vertices; kind `prop_light_barricade`)
and gives each standing one an amber light at its lamp (1.0 0.66 0.10,
strength 0.7, radius 1100) that follows the game's own frame through the
D55 signal reading (`signal_now`, exported as `prop_signal_now`), read once a
game frame: on with the lit frame, a 90 ms bulb fade after it; plus a soft
amber halo over the lamp while it is lit. Out when it breaks (D54); `lamp
signs` skips the model; `lamp props off|on` includes it. The blink, ORIGINAL,
Vanilla and Classic are untouched (step 4 needs no decision: the blink is the
original's). Evidence: level 0 scan 4 barricades; RELIT floor beside one 53
lit against 32 dark, rails 103 against 86 (props off: no change); Vanilla 0
of 786432 pixels changed against the old build; 180 Hz p95 6 ms with props on
and off, 600 presents each; break by hand logs `barricade lamp light goes
out` for both. Survey of 16 levels (0-2, 5, 7, 9, 11, 12, 22-29): barricades
on level 0 only; levels 3, 6, 8, 10 and 21 not reached by the lab's level
jump. First tune (1.0, 1500) lit the whole floor and was cut. Limits: lights
in step (the original's), halo per model, no lamp shadows; not yet seen on
the real display. Executable `4f4f20a5...`. Before/after:
`research/before-after/D41Y/` (local).

Closed 2026-11-22. User accepted. Follow-up backlog: D17BO (the
subway train flickers as Duke walks, new UI slot 12).

### D41Z - Caged wall lamps give light (UI slot 12)

**Status: Done (user-accepted 2026-11-22; [note 536](../documentation/536-d41z-caged-wall-lamps.md)). Dependencies: D41, D41X, D41Y.**

User, 2026-11-22, closing D17BO: these lamps are not emitters; treat them as
the other objects were treated.

Test save: UI slot 12 (saved 2026-11-22 12:08, LEVEL00, the subway tunnel:
Duke at (26354, -6016, 41758) looking at a small caged lamp, pale yellow
behind bars, on the tunnel wall at the crosshair), copied to
`research/savestates/d41z/` (local, never committed). Load private copies,
never the player's card.

Work, as D41X (fire barrels) and D41Y (barricade lamps): find what the lamp
is (a prop with its own type and model, or part of the wall's texture), how
many there are and on which levels, and whether the original animates it.
Then make every such lamp a light source game-wide, found by its model or
texture, never by placed positions (no per-level data): a small warm light
at the lamp in LIGHTING ENHANCED and RELIT, in its color, steady or in step
with the original's own animation, with a soft glow on the lamp if it reads
better; out if the lamp can be broken. Check it against the level lamps
already placed there (`lamp list`, D41D sign scan, D41M bake) so the light
is not doubled. LIGHTING ORIGINAL and Vanilla unchanged.

Acceptance: the caged lamps in UI slot 12 light the wall and floor around
them in ENHANCED and RELIT, and the same lamps elsewhere do too; no
doubling with existing lamps; no cost at 180 Hz worth noting; ORIGINAL and
Vanilla unchanged; the user agrees.

Work log, 2026-11-22 ([note 536](../documentation/536-d41z-caged-wall-lamps.md)):

- Measured: the lamp is a static prop, not texture: types 665 and 667 (pale)
  and 851 (red, level 5) share one 26-vertex cage model, one record per type
  and level, steady (no animated face), unbreakable by gunfire. Level 0 has
  24, level 5 32 (8 red), level 9 7; none on the 13 other levels reached.
- Implemented in `prop_lights.cpp`: every caged lamp, found by its model,
  gets a steady light 90 units before its bulb in the color read from its
  own texture (pale 1.00 0.99 0.60, red 1.00 0.06 0.06), strength 0.8,
  radius 1600, and a soft halo in that color, in LIGHTING ENHANCED and
  RELIT. A lamp the level file already binds to that prop (level 5's red sign
  lamps) keeps that lamp alone; `lamp signs` skips the model; out when marked
  broken (D54).
- Evidence: slot 12 wall 34 -> 71 (Relit), 50 -> 71 (Enhanced), Original
  unchanged; light points in their own rooms for all 24 level 0 lamps; Vanilla
  pixel-identical; 180 Hz pacing unchanged; local tests OK.
- Remaining: the user's look in UI slot 12 on the real display; levels 5 and
  9 checked by trace only.

Closeout, 2026-11-22: user-accepted. Done. Lab `recomp/analysis/d41z/` trimmed
to its scripts, results and the D41AA train inspection.

### D41AA - Subway train lights (UI slot 12)

**Status: Done ([note 537](../documentation/537-d41aa-subway-train-lights.md)), user-accepted 2026-11-22. Dependencies: D41, D41X, D41Y, D41Z.**

User, 2026-11-22, accepting D41Z: inspect the train model shown here
thoroughly; some spots on it look like lights and could be lit to add drama.

Test save: UI slot 12 (saved 2026-11-22 12:47, LEVEL00: Duke at (18763,
-6015, 40290) facing the front of the parked subway train on the tracks),
copied to `research/savestates/d41aa/` (local, never committed). Load
private copies, never the player's card.

First inspection (D41Z lab, `tm-results.json`, `tm-mosaic.png`, local;
MEASURED):

- The train is a static prop (kind 1) of type 77, model `0x8011c41c` (69
  vertices, 65 faces, 9470 long: x -9361..110, y -1794 (roof)..46, z +-898),
  record `0x801d5d64` in room 82 at (7399, -5784, 39932), yaw 1958 (D17BO's
  train). No face is animated (no animation table), so any light is steady
  unless we choose otherwise.
- Faces that look like lights, from their textures:
  - Faces 0 and 2: the bumper strip low on both ends (y -357..46): a lamp
    cluster of amber, red, amber squares (hot texels 210 106 0).
  - Face 3: a bright cyan panel on top of the front end (x -9361..-8846,
    y -1523), 231 of 238 texels bright (mean 75 196 242): the blue window
    seen over the cab in the save.
  - Faces 1, 17, 18, 19 and 61-63: the end panels' lower corners carry two
    red marker lamps each (200 0 0); faces 17 and 19 also hold the amber
    hazard stripes (not lamps).
  - The side windows (faces 4-6, 21, 23, 26, 33, 36, 40-42, 52) are dark
    gray glass: lighting them (a lit car interior) would be an addition, not
    something the texture shows; ask the user.
- Existing lamps: level 0's file has one D41D1 sign lamp bound to a type 77
  prop (`sign type 77 room 23 prop 77 32741 -5784 41976`, cyan 0.14 0.76
  1.00, radius 3992) - the cyan panel of a second train at a place where the
  room-list scan now finds none (only the room 82 train). Find what that
  second train is (a moving object, another state, another list) before
  adding lights, so no train is lit twice and none is missed.

Work, as D41X-D41Z: make the train's lamps light sources game-wide, found by
its model (and by its face textures for where on the model), never by placed
positions: the bumper clusters cast low amber/red light on the rails and
tunnel floor, the red markers small red glows, the cyan panel a cool light,
each with a soft halo on the lamp where it reads better; LIGHTING ENHANCED
and RELIT, ORIGINAL and Vanilla unchanged. Keep the D17BO fix (no flicker
while walking past). Check every level the train model appears on.

Acceptance: in UI slot 12 the train's lamps visibly light the rails, floor
and tunnel around its ends in ENHANCED and RELIT and add drama; no doubling
with the existing type 77 sign lamp; no flicker; no cost at 180 Hz worth
noting; ORIGINAL and Vanilla unchanged; the user agrees.

Work log 2026-11-22 (Needs playtest; [note 537](../documentation/537-d41aa-subway-train-lights.md)):
the user asked to make it look more exciting; UI
slot 10 (parked) and slot 9 (at the controls, E starts it) copied to
`research/savestates/d41aa/`.

- MEASURED: one train (record `0x801d5d64`, type 77). E: parked (state 0)
  at (32741, -5784, 41976), pulling away at 0.78 s, 256 a tick west, the
  crash (state 3) at x 7910 after 4.25 s (it slews and skids 2044 sideways),
  stopped (4) at the slot 12 pose. The level file's cyan sign lamp was bound
  to the start pose, so it sputtered out (D54) as the train left: the moving
  and wrecked train had no light.
- Change (`prop_lights.cpp`, by model, no level data): lights ride with the
  train every image and follow its state: both bumper clusters and the cyan
  roof beacon; the headlight strikes up as it pulls away and lights the
  tunnel ahead; at the impact an orange flash and skid sparks on the side it
  skids toward, the beacon dips, the headlight blows; the wreck's nose
  cluster buzzes and drops out. Halos on the six bumper lamps, beacon,
  headlight, flash and sparks. Level 0's train sign lamp removed;
  `lamp signs` skips the model; `lamp props` covers it.
- Evidence: state trace and light levels as designed; crash region 32-41 ->
  79-82 for 0.7 s after impact; slot 12 tail end lit cyan and amber;
  Original unchanged; Vanilla pixel-identical; 180 Hz pacing unchanged
  (slot 12 and during the ride); local tests OK. Before/after pairs in
  `research/before-after/D41AA/` (local).
- Remaining: the user's look on the real display (slot 9: press E; slot
  12), especially the crash strength and the beacon.
- Same day, the user reported the lights in this shot flickering when Duke
  walks a step forward and back (new UI slot 12 at the wreck's nose). Found: the wreck's
  intended buzz (dropouts strobing at about 34 Hz; still burst 9 jumps,
  none without it). Room gate, budget and halos ruled out. Fix: the wreck's
  nose cluster holds steady after its impact sputter (0 jumps over 1080
  images); `DNTTK_PROP_TRAIN_BUZZ=1` keeps the old look for developers.

### D41AB - Train beacon flickers like Duke 3D lights (UI slot 12)

**Status: Done ([note 538](../documentation/538-d41ab-duke3d-random-lights.md)), user-accepted 2026-11-22. Dependencies: D41AA.**

User, 2026-11-22, accepting D41AA: make the overhead light under the
crosshair blink the way Duke Nukem 3D's lights blink, reimplementing that
look: a random flicker that reads as a deliberate effect, not a glitch.

- The light: the subway train's cyan roof beacon over its tail end (model
  face 3; D41AA `train_beacon`, a light that rides with the train, and its
  halo). Test save: UI slot 12 (saved 2026-11-22 14:03, LEVEL00, the wreck
  at rest, Duke at (18190, -6017, 41162) looking up at the beacon), copied to
  `research/savestates/d41ab/` (local, never committed). D41AA's UI slot 9
  (at the controls, press E) shows it on the moving train.
- Reference, to study before building: the EDuke32 wiki's lighting effects
  category (https://wiki.eduke32.com/wiki/Category:Editing_Lighting_Effects,
  with its tutorial) and the tutorial map the user placed at
  `research/Tutorial.map` (local). Reimplement the Duke 3D random-light
  flicker closely from how the engine does it (its sector effector and the
  game code's timing and shade steps), not an approximation: random, but
  never reading as a glitch.
- Scope: the flicker drives the beacon's light and its halo together (and,
  if the original affects the lit surfaces' shade, the equivalent here), at
  any frame rate (verify at 180 Hz). Build it as a reusable lamp style (a
  level-lamp `style` and a prop light option) so other lamps can use it
  later; game-wide, no per-level data. Avoid D41AA's lesson: a fast hard
  strobe read as a flicker fault, so match the reference's rhythm.
- Modernized only (LIGHTING ENHANCED and RELIT); Original and Vanilla
  unchanged.

Work log, 2026-11-22 (Needs playtest):

- Reference read: EDuke32 `actors.cpp` SE 4 (`SE_4_RANDOM_LIGHTS`) and its
  spawn in `game.cpp`, `g_globalRandom` drawn once a 30 Hz tick;
  `research/Tutorial.map` parsed (its SE 4 rooms: SE shade 0, sector shade
  20). A Duke random light sits dim and on one tick in eight, at random,
  flashes for one 33 ms tick to a random shade 0-15.
- `recomp/src/ttk/duke_flicker.h` implements that rule; level lamps get the
  style `duke[:H[:ON[:OFF]]]` (live and baked; console `lamp style duke`),
  prop lights a style option, and the train's cyan roof beacon (light and
  halo, read from one tick per game frame) uses it: hitag 0, lit 0, unlit
  20, strength 1.2 at shade 0. Developer
  `DNTTK_PROP_TRAIN_BEACON_STYLE="duke H ON OFF"|"steady"`.
- Evidence (UI slot 12, 180 Hz, Relit): flashes of 6 images (one tick) or
  11-12 (two), door, halo and ceiling on the same images; a `duke` level
  lamp flashes the same way; Original constant; pacing unchanged (p95 6
  ms); unit test of the rule; 270 local tests OK.
- Waits on the user's look on the real display (UI slot 12; UI slot 9,
  press E, for the moving train). Limits in the note: the painted beacon
  face stays bright, no palette swap, the pause menu not measured.

Closed out, 2026-11-22: user-accepted. Done; lab trimmed to its scripts and
results (raw bursts removed).

### D41AC - Relit emitter test catches saturated model colors

**Status: Done (user-accepted 2026-11-23; [note 545](../documentation/545-d41ac-model-emitters.md)). Dependencies: D41D, D41E.**

User, 2026-11-22 (D57L, UI slot 12 resaved 22:55, copy in
`research/savestates/d57l/red/`): the red of Duke's shirt and the medkit
looked glowy in this dim light, as in the strip club; filed as a new job.

Found (D57L lab, the apartment's vanity mirror view, room lit): the world
shader (`recomp/psxrecomp/runtime/src/gpu_gl_renderer.c`, the D41D emitter
term in the lit path) treats any texel that is bright and strongly colored
as a light source: `em = smoothstep(0.3, 0.55, max) * smoothstep(0.6, 0.85,
saturation)`, and an emitter texel keeps its unlit look (`rgb * v_col * 2`),
skipping Relit's dimmed ambient and the lamps. Meant for sign letters and
neon; it also catches cloth and paint. Mean pixel values, Original -> Relit:
walls 126 -> 69 (55%), Duke's red shirt and the medkit's red cross 189 -> 177
(94%), Duke's skin 144 -> 136 (94%; not an emitter by the test: also check
whether models are dimmed less than the world). Prop lamps and the D57L rule
made no difference. The strip club (saturated reds and pinks) is very
likely the same; not measured there.

Work:

1. Survey what the test catches: a developer view that tints emitter texels,
   across the levels (signs, neon, screens, cloth, pickups, blood, enemies).
2. Choose with the user, by rule (no per-level data): a tighter threshold;
   models (characters, pickups) never emitters, with lit props such as the
   club's neon bar kept; or explicit emitters (the known sign, neon and
   screen faces). Also settle the model ambient question above.
3. Relit and Enhanced; Original, Vanilla and Classic unchanged; export the
   runtime patch; cost at 180 Hz; before/after shots (the apartment mirror,
   the strip club).

Acceptance: saturated model colors dim with the room in Relit while real
signs and neon keep their glow, judged by the user on the real display.

Work log:

- 2026-11-23. Developer view `PSX_EMITTER_VIEW=1` (emitter texels magenta on
  the world, green on models) and `=2` (raw texel), compiled in only when
  set. Texel values do not separate paint from light (shirt max 0.82 and
  saturation 0.83, medkit cross 0.81/1.00, club neon 0.91/1.00), so the rule
  is by surface: a model is an emitter only if its mesh is a light fixture
  the prop-light system knows (`prop_light_kind`, game-wide); Duke, weapons,
  pickups, enemies, doors, plants and furniture dim with the room; world
  signs keep the texel test. The mark rides the host vertex surface word
  (`PSX_MOD_SURF_NO_EMITTER`, bit 31) to `v_lit` 2 in the shader. Console
  `lamp emitters all|fixtures` (session) for comparison, carried to the
  redraw workers through `RenderState`. Relit, percent of Original: shirt
  90% -> 53% (walls 55%), arm 58-60% (models dim like the world: the 94% skin
  figure was a region artifact), medkit cross 101% both ways (a baked lamp
  pool; 55% with the bake off). Club: neon tubes and canopies keep their
  glow, tables and dancers dim. Survey of all 21 levels: no model emitter
  left off the fixture list (lost: level 0 STOP sign, level 9 bushes, level
  12 urn plants). Original pixel-identical between the rules, Vanilla no
  activity, 180 Hz pacing p95 6 ms both ways, GPU within noise. Tests 270
  OK, runtime tests pass, patch checked against a clean `08ec704a`. Shots
  `research/before-after/D41AC/` (local). Open: whole saturated world
  floors and walls (levels 3, 12, 27, the club's gold panels) also skip
  Relit's dimming through the world side of the test; not changed, for the
  user to choose. Needs the user's look on the real display.
- 2026-11-23 (playtest 1). The user accepted the apartment, but the EXIT
  sign had become illegible (UI slot 10) and the Bootylicious sign did not
  look illuminated at all (UI slot 9).
  EXIT (caused here): a sign model off the fixture list was lit like paint
  and its sign lamp washed it to a red blob (130% of Original). The neon
  scan now also returns glowing static props (the sign-lamp weights and
  `sign_min_glow`; 34 on level 0), which keep the emitter rule: EXIT back to
  102%, letters legible. Bootylicious (older gap, the same under both
  rules): D41K's neon faces arrive about 45 ticks after a load, but the
  redraw workers were forked at the load and never had them, so every 180 Hz
  redraw lit the letters and the club's 30% ambient dimmed them (55%). The
  workers are now refreshed when the scan lands (once per load, 6 ms fork):
  88%, drawn as its own neon. The club's table tops (also D41K neon faces)
  now draw unlit in every image too. Shirt still 53%. Survey of 21 levels
  repeated: no model emitter left on Duke, pickups or plants. Pacing p95
  6 ms; GPU pairs not readable (a Flatpak update and a browser loading the
  host). Tests 270 OK, runtime tests pass. Shots added to
  `research/before-after/D41AC/`. Waits for the user's look.
- 2026-11-23. User on the world side of the test: no problem on levels 3,
  12 and 27, and the club is accepted, including how the light picks up the
  gold. Left as it is
  (noted: held texels take no flashes, blasts or shadows; room switches
  still dim them through the painted light).

Closed out, 2026-11-23: user-accepted. Done. Lab trimmed to its scripts and results.

### D41AD - LIGHTING ENHANCED becomes the budget lighting mode

**Status: Done (note 553; user-accepted 2026-11-23). Dependencies: D41M, D41P2.**

User, 2026-11-23, after the field-laptop check of D57A/B/H/N: the user asked
whether ENHANCED lighting is easier on the system than RELIT (it is not), then
asked for a backlog job to reframe ENHANCED as a budget-friendly lighting
mode, since as it stands its purpose is unclear: research the options, add it
to the backlog, and work on it next, replacing the existing ENHANCED.

**Why (what ENHANCED is today, from the notes).** ENHANCED and RELIT run the
same pipeline: the game's painted vertex light underneath; per-pixel dynamic
lights in the textured shader (falloff `(1-d/r)^2`, a light mask per triangle,
24 sources and 32 per image; level lamps capped at 12, prop lights at 6);
flat world normals from `dFdx/dFdy` and smoothed model normals on the CPU
(D41H); cube-map shadows for up to 16 still lights (D41F/D41N; SIMPLE or
SHARP edges); the D41M lamp bake (a lightmap at 32 units a texel, 34-90 MB a
level) through which fixed lamps light since D41P2, models taking the
floor's bake (D41P); model shadows and glows (D41S); the emitter rule (D41D,
D41AC). RELIT only adds a per-room dimming of the painted light, a
readability curve and lamps 1.7x as strong reaching 1.35x as far (note 441).
So ENHANCED costs about what RELIT does (notes 413, 439, 441, 446, 470, 471,
509).

**Where the cost goes (MEASURED, earlier notes).**
- Field laptop (i7-5600U / HD 5500, 15 W, BALANCED 2x, 60), levels 6 / 8
  (note 509 section 3): BALANCED GPU 54% (clock-weighted), redraw worker 92 /
  78%; LIGHTING ORIGINAL 37-41%, 80 / 54%: ENHANCED costs about 15 GPU points
  and 10-25 worker points, and on this 15 W package the GPU's share of power is
  taken from the CPU (the D57 laptop check of 2026-11-23 saw the clock drop
  from 2.3-2.4 to 1.6-2.1 GHz with the lava and candles lit, still 60 game
  frames a second).
- LIVE SHADOWS OFF saves little at SIMPLE (49-53%; only the heaviest view
  gained, note 470 section 1); SHARP edges cost more (desktop: off 28%, RELIT
  31%, SIMPLE 37%, SHARP 42%, note 439 section 5).
- The shader's lighting layer itself is about 1.4 ms a redraw on the desktop
  (ORIGINAL 3.3 ms, lit 4.7-5.2 ms; note 446 section 3); unexecuted shader code
  still costs registers (2-4 points, note 439 section 5). The bake alone is not a
  GPU win while the full shader runs.

**What a budget mode could be (PROPOSED; to research and measure first).**
1. *Bake-led lean shader* (note 446 rec. 3, never built): a second shader
   variant with no live-light loop and no shadow code for every batch no live
   light reaches; fixed lamps, fixtures and the D57 prop lights only through
   the bake (and halos); live lights kept only for the short, moving ones
   (muzzle flashes, blasts, burning things, rounds in flight), unshadowed.
   Likely the largest saving (most of the 1.4 ms on most batches).
2. *Quake-style dynamic light into the lightmap*: short lights added into the
   bake's lightmap texels near them (Quake adds its dlights to surface
   lightmaps at lightmap resolution, not per pixel; general knowledge, to be
   checked against id's released source as D41T did), so even flashes cost
   per lightmap texel instead of per pixel per light.
3. *Smaller budgets*: a low light cap (e.g. 4 live lights, 2 prop lights), no
   live shadow maps at all, flat model normals (no D41H smoothing), the lava
   one pool, the Relit-only moods left as they are (Relit only).
4. *Not again*: per-vertex world lighting (TTK's 1024-unit polygons are too
   coarse, notes 413 section 4, 446 section 2 D) and a world light volume (leaks
   through single-panel walls, note 446 section 2 B).
Known limits to keep in mind: without shadow maps live lights pass through
walls (the bake keeps its walls); every lighting effect needs DRAW DISTANCE
EXTENDED (D41V).

**Work.** Research: measure, on the field laptop (build on the desktop, copy
the binary; real screen, BALANCED 60), the parts of today's ENHANCED one at a
time (`PSX_SHADER_STRIP`, `DNTTK_SHADOWS=off`, `DNTTK_SMOOTH_LIGHT=0`,
`DNTTK_D41P`, the caps), on the census route and the D57 saves; check
Quake's and GZDoom's budget light paths. Then present two or three concrete
budget designs with their measured or estimated cost and a look comparison
(the user chooses), and build the chosen one as the new ENHANCED (RELIT and
ORIGINAL unchanged; Vanilla and Classic unchanged). Decide with the user
whether the name stays ENHANCED (or e.g. LITE / FAST), and update the
GRAPHICS grades (BALANCED uses ENHANCED; SIMPLE uses ORIGINAL) and the
manual.

**Acceptance.** The new ENHANCED keeps lamps, fixtures and blasts visibly
lit, costs close to LIGHTING ORIGINAL on the field laptop (target: within
about a third of today's ENHANCED cost over ORIGINAL, GPU and worker), holds
BALANCED 60 where ORIGINAL does, and the user prefers it to today's
ENHANCED on the laptop.

Work log:

2026-11-23, research ([note 553](../documentation/553-d41ad-budget-lighting-research.md)).
MEASURED on the field laptop (real screen, BALANCED 60, third person, census
route on levels 6, 8, 22, 27, two repetitions, four rounds; desktop-built
binary copied, the laptop's own restored afterwards): LIGHTING ORIGINAL 36.7%
GPU (clock-weighted), today's ENHANCED 48.6% (+11.9). With every CPU part of
ENHANCED running but the shader's lit path compiled out: +2.4. LIVE SHADOWS
OFF, model shadows and glows off, smooth normals off, the shadow code
compiled out: no measurable saving. The bake alone with the live-light loop
compiled out (`loop`): +9.5; the lit path with a constant instead of the bake
(`bake0`): +3.5. So the cost is the per-pixel bake lookup (four RGBA32F chart
fetches and up to eight more texture reads) on every textured batch, the
lean program never running once the bake is on; ENHANCED's extra worker CPU
follows the GPU's share of the 15 W package. Mesa compiles every textured
program SIMD8 (ORIGINAL's too): not the difference. Look: the bake alone
matches today's ENHANCED at a lamp-lit platform (0.3% of pixels differ),
keeps about 60% of it where live prop lights shine (the train). Quake's two
paths checked in id's released source (one lightmap texel a pixel, CPU
rebuild of touched surfaces and dirty-row uploads; `gl_flashblend` additive
glow discs). Three designs for the user: A Quake-style one-fetch lightmap
(recommended, estimated +3 to +5), B glows only (+0.5 to +1, no lit
surfaces), C today's pipeline trimmed (measured +9.5, misses the target).
New developer cost switches `PSX_SHADER_STRIP=loop|bake1|bake0` (wrong
pictures except `loop`; runtime patch exported). Remaining: the user's
choice of design and name, then the build, laptop and 180 Hz validation.

2026-11-23, design A built (the user approved the recommendation; [note 553](../documentation/553-d41ad-budget-lighting-research.md)
section 7). LIGHTING ENHANCED is now the budget mode: the bake's chart read
per vertex (one lightmap read a pixel; the channel and lamp reads only where
flickering or breakable lamps are), the cheapest of the lean, bake-only and
bake-with-live-lights programs chosen per batch, surfaces no lamp lights
dropped from the bake in that mode (a dark table published with the
lightmap), no live shadows (MODEL SHADOWS and GLOWS take their place, as with
LIVE SHADOWS OFF). RELIT, ORIGINAL, Vanilla and Classic unchanged (they never
set the flag; their shaders' source is unchanged). Console `light budget
off|on` shows the old ENHANCED. Menu: LIVE SHADOWS gray under ENHANCED
("NEEDS LIGHTING RELIT: ENHANCED HAS NONE"); help texts, launcher summary and
manual updated. MEASURED: the replay validator exact but for one edge pixel
and a bake rebuild mid-check; the vertex-stage bake matches the old per-pixel
one (0.06-0.07% of the still pixels over 8 levels). Field laptop (BALANCED
60, levels 6/8/22/27, three rounds): +5.6 GPU points over ORIGINAL against
the old +11.9 (about half), worker 59.6% against 63.1%; the budget mode's CPU
work costs nothing measurable, the rest is the shader's lit path (neither the
lightmap read nor the live-light loop: `nofetch` / `noloop` bounds within the
spread). Desktop at 180: every mode 179.9 pictures a second, GPU 11.5-12.9%.
Remaining: the acceptance target (about +4) is close but not clearly met; the
low-tenth dips on levels 6, 22, 27 stay as with the old ENHANCED; the user's
laptop playtest (the laptop runs this build, its own binary kept as
`.pre-d41ad`); the name (ENHANCED, or LITE / FAST). Next levers in note 553
section 7.

2026-11-23, trimmed (the user asked for its work cut by 25%, serious budget cuts;
note 553 section 8): batches split by the triangle's light class (exact:
7360 redraws, 0 failures; 95% of textured vertices lean at the subway save),
8 live lights (the D41T importance ranking), lighting only within 8000 units
of the eye. Field laptop round 8: ORIGINAL 37.6% GPU, previous budget 40.1
(+2.5), trimmed 37.8 (+0.2): the GPU cost of ORIGINAL; worker 58.2% against
54.5 (previous 61.7). The laptop runs this build. Remaining: the user's look
check of the cap and the distance; level 22's worker-bound dips (CPU, not
these cuts).

2026-11-23, the light distance faded (note 553 section 9). Round 9: without a
distance limit the trimmed mode costs +6.9 over ORIGINAL (THE REAPER +12), with
the 8000 cut +4.0, so the limit stays. User: the cut's edge looked like a huge
hard shadow creeping around the surface; reference EDuke32's smooth
distance darkening. Now the added light fades per vertex from 5000 to 8000
units (smoothstep), emitters untouched, the CPU dropping only triangles wholly
past 8000. Round 10: ORIGINAL 37.3%, ENHANCED 39.8 (+2.5); THE REAPER +2.5.
The laptop runs this build. Remaining: the user's look at the fade; level 22's
worker-bound dips.

Closed out, 2026-11-23: user-accepted. Done: LIGHTING ENHANCED is the budget mode (the bake read per vertex,
the cheapest program per batch and batches split by light class, dark
surfaces off the bake, 8 live lights, the light fading from 5000 to 8000
units, no live shadows with model shadows and glows in their place); on the
field laptop +2.5 GPU points over ORIGINAL against +11.9. RELIT, ORIGINAL,
Vanilla and Classic unchanged. The name stays ENHANCED. The laptop runs the
accepted build (its earlier binary kept as `.pre-d41ad`). Labs trimmed to
their scripts and results. Not covered: level 22's worker-bound dips (CPU,
note 553 section 9).

### D41AE - Software renderer crashes as play begins (gl_set_lights)

**Status: Done (user-accepted 2026-12-03, [note 606](../documentation/606-d41ae-software-renderer-lights.md); found in D19Z6, [note 605](../documentation/605-d19z6-cursor-everywhere.md)). Dependencies: none.**
With the software renderer (`presentation.renderer` = software), the game
crashed with SIGSEGV as level 0 play began after a new game from the title
(offscreen, private profile and cards, `recomp/analysis/d19z-mouse/t16.py`
with `REND=software`, local). Core stack, main thread: `0x0` (a null function
pointer) called from `bk_take` (`gpu_gl_renderer.c:811`) from `gl_set_lights
(lights=NULL, n=0, ambient=1)` (`gpu_gl_renderer.c:940`) from
`ttk::lights_upload(valid=false)` (`dynamic_lights.inc:736`) from
`ttk::host_vis_walk` (`host_visibility.inc:338`) from
`ttk::draw_distance_apply` (`draw_distance.inc:365`). So the dynamic lights
hook uploads to the OpenGL renderer while no GL context or loaded GL
functions exist. Not caused by D19Z6 (no cursor code on the stack); not yet
established when it started or whether every level and lighting mode crash.
Work: reproduce with the software renderer, find every host path that calls
into the GL renderer without checking that it is the active renderer (lights,
and any other `gl_*` uploads from TTK hooks), guard them at the right owner
so the software renderer runs without GL, and add a regression check that
boots the software renderer into play.

**Acceptance:** the software renderer boots into play and plays level 0 and
a lit level without a crash in Modernized and Vanilla; OpenGL unchanged; a
regression test or lab check that would have caught it.

Work log, 2026-12-03 (Needs playtest): reproduced on the unchanged build
(software, Modernized: SIGSEGV, exit 245, as level 0 began, right after the
lamp bake was published). Cause: `gpu.c` sent the live light, lamp level and
shadow uploads to the `gl_set_*` functions whatever the backend, and
`bk_take` (the D41M lightmap upload, which `gl_set_lights` and
`gl_set_lamp_levels` call first) was the one GL path without the renderer's
`s_raster_ok` guard. Framework patch: `host_light_backend()` in `gpu.c` skips
the three uploads unless OpenGL is the effective backend (recording for a
redraw is unchanged), and both `bk_take` definitions return without a context.
The other `gl_*` calls from `gpu.c` and TTK code make no GL calls (note 606).
Offscreen lab `recomp/analysis/d41ae/boot.py`, new game, then `endlevel` into
level 1: software and OpenGL, Modernized and Vanilla, all 4 reach level 0 and
level 1 play and stay alive (level 1: 50 lamps, bake published). New CI test
`test_host_light_backend.py` compiles the real entry points against aborting
GL stubs; it fails with the guards removed. Unit tests 318 OK, CI runtime
tests pass, the patch applies to the pinned framework. Remaining: the user's
check on the real display; other levels not played; with software the bake
still loads and holds its atlas (wasted work, not a crash).

Work log, 2026-12-03 (playtest): the user played the fix on the real display
with the Polymorph and software renderers and reported both working. Decision:
the lamp bake stays loaded under the software renderer (about 60 MB per level)
so switching renderers keeps the lighting ready without a reload; not a
follow-up (note 606).

Work log, 2026-12-03 (Done, user-accepted): the user played level 0, switched
to the software renderer mid-level, played a minute and switched back to
Polymorph with no issue. User accepted.


### D41AF - Duke drawn in the light where he is

**Status: Done (user-accepted 2026-12-24, [note 687](../documentation/687-d41af-duke-shade.md)). Dependencies: D41C.**
Report: DUKE HILL, UI slot 1, third person: Duke is solid black on a ladder in
a lit shaft, with no gradual change from the dark area to the light one.

Acceptance: Duke takes the light of the place he is in and changes gradually
between dark and light areas; the level's own look, what notices him and
Vanilla unchanged.

Work log, 2026-12-24: the original lights Duke with one byte of the collision
floor under him, at any distance; here the cellar's black floor, for the whole
climb. Modernized now blends the floors around him, lets a distant floor give
way to the painted walls and eases the result (`duke_shade.h`,
`duke_shade.inc`). At the save's spot 0 became 47 of 128 and the hall stays at
54. The game's own byte is not changed. Checked offscreen in third and first
person, old against new, and in Vanilla.
Second pass, 2026-12-24, on the user's request: the ladder itself is lit at its
top and fades to its own floor's light within 768 units, so the dark cellar
stays dark. D41AF1: E TO CLIMB DOWN now shows at this ladder's top; the ladder
belongs to a room two openings away and was never looked at. Checked offscreen
down and back up. User accepted.

### D41AG - HOG HEAVEN bath skylights: god rays (room 18)

**Status: Done (user-accepted 2026-12-24, [note 688](../documentation/688-d17ck-wall-art.md)). Dependencies: D41C, D57X (the nave light).**

Request (UI slot 9): the bath hall's two skylights are bright panes with no
light under them; add god rays.

Acceptance: shafts of sun under both skylights, steady while looking around,
hidden behind what stands in front; LIGHTING ORIGINAL and Vanilla unchanged.

- 2026-12-24, Needs playtest: slanting shafts, a pale patch on the rim, pool and grate,
  and drifting dust, in the manner of the HOLY TERROR nave
  (`skylight_rays.inc`, `DNTTK_SKY_RAYS=0` off). Drawn with LIGHTING ENHANCED and RELIT
  while PROP LIGHTS is on; checked offscreen in all three LIGHTING modes and Vanilla. No
  measurable cost in the drawing hook.
- 2026-12-24, D41AG1 (Needs playtest): the user reported level artifacts coming and going in
  third person inside the shafts, less so in HOLY TERROR's nave. Sheets now fade as the lens
  nears their plane (both levels), a dark sliver from a packet limit is gone, and the bath
  shafts fade out at the floor (note 688). Checked offscreen on private copies of both saves.
- 2026-12-24, Done, with D41AG1. User accepted.

### D41AH - Lamp halos show through the floor

**Status: Done (user-accepted 2026-12-30, [note 725](../documentation/725-d41ah-lamp-halo-depth.md)). Dependencies: D41L, D41Z.**

Request (saved view, LEVEL 0 room 31): walking to the edge of the upper grate, the halo of the
lamp on the level below shows through the solid floor. Part of v0.1.0-alpha.4 (D24Z).

Acceptance: no lamp's halo shows through what stands in front of it; every lamp in view glows as
before; Vanilla unchanged.

- 2026-12-30, Needs playtest: lamp glows test the scene's depth, taken half their size nearer so
  the lamp itself does not cut them. The dot showed in 6 of the 16 steps with the lamp hidden,
  now in none. Halos at shots in flight (LIVE SHADOWS OFF) are unchanged.
- 2026-12-30, Done. User accepted.


### D41AI - Third person with WIDESCREEN OFF had no lamp light

**Status: Done (user-accepted 2026-12-31). Dependencies: D14, D41H.**

Found while taking pictures of the drill pit (MINER 69ER): in third person with WIDESCREEN OFF no
lamp, sign or blast lit anything, at any LIGHTING setting. First person and every wide shape were
right. The 2026-12-26 build did the same.

Cause: our renderer drew third person only while the picture was wider than 4:3, a condition from
the first widescreen work (D14). At 4:3 the whole view went to the original drawing, so its other
corrections (near walls, model depth, water clip) were missing too, not only the lights.

2026-12-31: every one-player Modernized view is now drawn by our renderer, whatever its shape
(`one_player_near_clip_live`, before `widescreen_near_clip_live`). Split screen and Vanilla keep
their own path; the Classic renderer still selects the original look.

Checked: MINER 69ER start and drill pit, third person, 4:3 beside 16:9 at RELIT, ORIGINAL,
ENHANCED and the Classic renderer: the same light in both shapes. DUKE HILL, LEVEL 0, HOLY TERROR
and index 12 at 4:3 (the last three at 120 fps). Vanilla starts and loads a game. 695 tests pass
(3 skipped); the native test now expects the 4:3 view too.

### D57P - DUKE HILL woodburner that is not lit (room 20)

**Status: Done (user-accepted 2026-12-07). Dependencies: D41L (woodburners burn, by model).**

A woodburner on DUKE HILL (level 1) is not burning like the others: no
glowing grate, no fire light. Location: room 20 at 18108 -625 -16873,
facing 311 (landmark line `NAME 1 18108 -625 -16873 311`). D41L lights
woodburners by model, so this one is probably a different model or variant
that its match does not cover.

Scope: identify the model there, find why D41L's match misses it, and give
it the same treatment (glowing grate, flickering fire light, bloom) as the
other woodburners, in every level where that model appears.

**2026-12-07 - built (Needs playtest).**

- The woodburner in room 20 is prop type 442: the same 28-vertex model as
  D41L's woodburner (type 261, list header 0x0010002c, the same pipe up to
  (109, -1535, -18)), with a wider body: x -470..370 and z -330..330 instead
  of -270..270 and -230..230. D41L matched the 540 x 460 body's first vertex
  exactly, so this one stayed dark.
- `prop_lights.cpp` `stove_shape`: a woodburner is now any body on that pipe
  (vertex 0 and 1 the back corners at y 1435, vertex 4 the door face at the
  opposite z, vertex 16 the floor at 1535, vertex 24 the pipe top), in every
  level. The fire light, the ember quad behind the grate and its bloom follow
  the body's own center, width and door face (the grate's width scales with
  the door, whose texture stretches across it).
- Lab (offscreen, first person from four sides, `lamp props off|on`): DUKE
  HILL now counts 7 woodburners (was 6); the room 20 one glows behind its
  grate and lights the floor and walls before it. Before/after kept locally in
  `research/before-after/D57P/`.
- Left for the playtest: the look at the player's frame rate.

**2026-12-07 - accepted.** User accepted. Done.


### D57Q - RESISTANCE IS FEUDAL lava gives no light (room 33)

**Status: Done (user-accepted 2026-12-07). Dependencies: D57A (lava gives light, GOLD AND GUNS).**

The lava on RESISTANCE IS FEUDAL (level 7) does not seem to light anything
around it. Location: room 33 at 34678 23684 35697, facing 139 (landmark line
`NAME 7 34678 23684 35697 139`). Every lava surface should give light the way
D57A made GOLD AND GUNS' lava do.

Scope: find why D57A's lava light does not reach this level (a different
texture or surface, or a per-level match), then extend it game-wide so every
lava surface emits, by the lava itself rather than one level at a time
(fix the system, not the level). Check the other lava levels (HOG HEAVEN and
any others) in the same pass. Before/after shots at the landmark.

**2026-12-07 - built (Needs playtest).** Game-wide by the lava itself, as
the user asked: lava (its texture) gives light wherever it is.

- Cause: D57A's scan takes a flat world face as lava only when every corner
  is painted red 200 or more and its texture is fiery. GOLD AND GUNS paints
  its lava that way; RESISTANCE IS FEUDAL paints its lava a dull red (about
  104), so none of its lava counted (0 pools).
- `prop_lights.cpp`: a flat face whose texture is molten (fiery and bright:
  red mean 0.65 or more) is lava whatever its paint; a painted face keeps
  D57A's rule. Texture means sample every fourth texel now (every flat
  texture is rated): the once-per-load scan takes 1.4-7 ms across the levels.
- Survey of every level (`recomp/analysis/d57q/survey.py`, `DNTTK_LAVA_TRACE`):
  RESISTANCE IS FEUDAL 607 lava faces in 13 pools (was 0; textures red mean
  0.74 and 0.92); GOLD AND GUNS unchanged (54 faces); no other level has lava
  (HOG HEAVEN included). Two lone faces on HOLY TERROR and BLOOD BATHS rated
  0.56-0.57 and stay out (the threshold sits above them).
- Lab before/after at the landmark (`lamp lava off|on`): the stone walls over
  room 33's lava take its warm light. Kept locally in
  `research/before-after/D57Q/`.
- Left for the playtest: the strength in RESISTANCE IS FEUDAL at the player's
  frame rate (D57A's tuning: only the nearest two pools light at once).

**2026-12-07 - the popping fixed (Needs playtest).** The user reported the
lava light switching on as Duke walked in from room 13 (68463 22016 25569)
and switching on and off within a step of strafing in room 33 (37317 22029
31570), on a recorded video. Cause (pick trace, `DNTTK_LAVA_PICK_TRACE=1`):
the nearest-two choice reordered among pools nearly as near (five in room
33) and faded the second nearly out, so the light jumped from pool to pool;
the budget's edge fade counted the unlit pools, so the lit pool's strength
jumped 1.38 to 0.35; and a pool came on at once with its room. Now a lit
pool holds its place until another in view is 2000 nearer, and every change
fades over 0.7 s, in and out; the edge fade counts only published lights.
Game-wide (every lava level). Lab: both spots stepped 128 at a time over
2048 on both axes, there and back, keep the same two pools at full strength.
Note 549, "D57Q - the choice holds and fades".

**2026-12-07 - accepted.** User accepted. Done.
### D57V - Sign lamps on props that do not glow: HOG HEAVEN fabric and the propane canisters

**Status: Done (user-accepted 2026-12-12; no light for 213, 399, 406, 881, 949, 950: 11 lamps removed, never relit by a rescan).** Dependencies: D57, D41D1.


In the review of the D57 artifact the user identified two props the artifact
had named wrongly:

- Types 949 and 950 on HOG HEAVEN (level 10, room 41, at 64 -871 -9153 and
  545 -898 -9155) are colored fabric draped over a wooden beam, not vials.
  Each carries a D41D1 sign lamp (949 blue 0.15 0.43 1.00, radius 2127; 950
  orange 1.00 0.67 0.08, radius 2172; `recomp/assets/lights/level10.lights`).
  The user leans toward no light for them.
- Type 213 on TIME TO KILL (level 0, rooms 23 and 79, seven placed) is a
  propane canister, not a fire hydrant. The artifact listed it as "not a
  light", but it already gives light: four sign lamps (orange 1.00 0.74
  0.01, radius 2282; `level00.lights`) were made for it by the D41D1 sign
  scan, which takes bright, strongly colored paint for a glow. Gas canisters
  do not glow.

Scope (review first, with the user): look at these props in game (`goto 10
room 41`, `goto 10 at 64 -871 -9153`; `goto 0 room 23`, `goto 0 room 79`)
and decide each. Then list every lamp whose note reads "sign type N" by its
prop type, with an image of each prop, so the user can mark the other
painted props the scan lit by mistake. Remove the rejected lamps, and keep
the sign scan from bringing them back on a rescan (a list of types that
never get a sign lamp). Correct the names in the D57 artifact. Before/after
shots at each spot.

Work log, 2026-12-12 (review step; In progress, waits on the user's list).
Lab `recomp/analysis/d57v/` (local; offscreen, private settings copy, empty
cards; player files hash-checked by `atlas.Guard`).

- Inventory (`inventory.py`): 935 lamps whose note reads "sign type N", 73
  prop types on 20 levels (`inventory.json`).
- Shots (`shots.py insitu`): Duke placed by `goto x y z quiet` beside one
  placement of each type on its lamp's side (arrival within 400 units of
  the asked point, else a `goto ... air` hover), turned to face it and the
  view pitched at it (test-input mouse dy). Types 213, 949 and 950 at every
  placement; the room 23 canisters sit in a narrow duct seen only from a
  hover (`probe.py`). Close-ups (`shots.py spawn`) for 19 unclear types.
- Reading of the shots: 50 types are real lights (torches, lanterns,
  braziers, crystals in holders, traffic lights, screens, switch panels,
  neon), 9 look painted (213 propane canisters, 949 and 950 fabric, 406
  rubber duck, 713 Duke portrait, 777 gas cylinder, 792 biohazard sign, 881
  table or crate, 890 machine), 14 are unclear from the shots.
- Published: private artifact "Sign lamp review" (a card per type with its
  shots, lamp color, levels and reading; the user ticks the types that get
  no light and copies the list). The D57 artifact's names are corrected
  (949 and 950 fabric, not vials; 213 propane canisters, not a hydrant).
- Scan guard: `sign_never_types` in `level_lights.inc` (213, 949, 950 so
  far) is skipped by the sign scan after the neon list, so neon faces are
  unchanged and a `lamp signs` rescan never brings those lamps back.
  Verified: rescans of levels 0 and 10 (in memory, not saved) gave 79 sign
  candidates, none of type 213, 949 or 950. Build OK.
- Not yet done: no lamp removed from the lamp files. Waiting for the
  user's list; then the ticked types' lamps go from every lamp file and
  into the guard, with before/after shots at each spot.

Work log, 2026-12-12 (the user's list; Needs playtest). The user chose no
light for 213 (propane canisters), 399 (gray box with a yellow panel, LET
THE GAMES BEGIN room 12), 406 (rubber duck, HOG HEAVEN room 18), 881
(wooden table, HOLY TERROR room 61), 949 and 950 (fabric); every other
type keeps its lamps, including the ones read as painted (713, 777, 792,
890).

- Lamp files: the 11 lamps of those types removed (level00 4, level08 1,
  level10 4, level11 2); no other lamp names their props.
- Guard: `sign_never_types` = 213, 399, 406, 881, 949, 950. `lamp signs`
  rescans of levels 0, 8, 10 and 11 (in memory, not saved): 212
  candidates, none of those types.
- Before/after (`shots.py before|after`, the same spots; before reads
  HEAD's lamp lists through `DNTTK_LIGHTS_DIR`): the orange wash is gone
  from the canisters in rooms 23 and 79, the yellow from around the box
  (399), the green-yellow pool by the duck (406) and the warm cast on the
  table (881); the fabric's lamps were faint in daylight, so that change is
  small. `research/before-after/d57v/` (local).
- Both artifacts updated (the review page records the decision; the D57
  page says the lamps are removed). Build OK.
- Limits: offscreen shots use llvmpipe; the player's display is the real
  check. Levels without lamp lists (4, 13, 14-20) are untouched (D57U).

**2026-12-12 - Done.** User accepted.

### D57W - GOLD AND GUNS skylight beam fits its opening (room 1)

**Status: Done (user-accepted 2026-12-12).** Dependencies: D57, D17AO1 (the borrowed sky through the same opening).

The user reported that in GOLD AND GUNS (level 3) room 1, at 10727 -565 -342
facing 109 (landmark line `NAME 3 10727 -565 -342 109`), the pale light
square under the skylight does not line up with the opening. Review its size
and placement and fit it to the opening accurately.

Acceptance: the beam's outline meets the skylight's rim on every side, seen
from the reported spot and from around the room, in first and third person;
nothing else in the level changes; Vanilla unchanged.

Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/skyhalo/`
(local; offscreen fresh boot with empty private cards and the atlas `goto`;
the player's files are hash-checked by every run).

- What the square is: not a lamp or a halo of ours but the level's own
  light beam, prop type 574 (model 1075, its only placement in the campaign:
  GOLD AND GUNS room 1 at 14314 -1926 -1489, yaw 0). The model is a
  translucent truncated pyramid: top 2048 x 1062 at model y -1486, foot
  4136 x 3466 at +1486.
- The misfit, measured: the skylight shaft is x 13312..15360, z -2048..-1024
  (on the 1024 grid), its walls ending at the rim at y -3328 (-3200 along part
  of the z -2048 side) and rising to the borrowed sky (D17AO1) at -5120. The
  beam's top sits at x 13290..15338, z -2020..-958, y -3412: 22 units off in
  x, 47 in z, 38 too wide in z, and 84 above the lowest rim. Since D17BX the
  beam is depth-tested, so its sloping sides leave the rock outside the rim:
  up to about 95 units outside on the +z and -x sides and on the rim on the
  others, a lopsided band of light round the hole.
- Fix (`recomp/src/ttk/beam_fit.inc`, included by `prop_lights.cpp`): at
  each prop scan, every type 574 prop's shaft is found from the room's own
  walls (the nearest vertical wall in +x, -x, +z and -z from the beam's axis
  at its top's height, or up to 1024 above), accepted only within a quarter
  of the top's size. Each top corner goes into its corner of the shaft, 4
  units in, at that corner's rim height; the foot moves with the top's center
  and keeps its size. The result is a model copy in the D57B stand block,
  drawn instead of the model by the existing `prop_mesh_swap` (host path,
  Polymorph). Guest RAM, logic and savestates see the level as built; Vanilla
  never runs it. The D57B block now takes stands and beams together (the
  block header is reset once per scan). Developer: `DNTTK_BEAM_FIT=0` keeps
  the beam as built; `DNTTK_PROP_LIGHT_TRACE=1` prints the fit.
- Evidence: the trace reports shaft x 13312..15360 z -2048..-1024, top was
  x 13290..15338 z -2020..-958 y -3412, rims -3200 -3328 -3328 -3328. Matched
  first-person shots with and without the fit from the reported spot and
  from x 8600, x 19600, z 3600 and z -6000: before, the shaft shows as a
  smaller rectangle inside the beam with a band of beam over the rock; after,
  the beam's top edges meet the shaft's walls on every side. Third person
  (x 8600, z 3600): the beam draws as before, nothing else in the frame
  changes. `research/before-after/d57w/` (local). Python suite 348 OK (2
  skipped); `check_repo.py`, `check_jobs.py` OK.
- Limits: offscreen captures (llvmpipe); the user's display is the check.
  Only yaw 0 and 2048 beams are fitted (the only one is yaw 0); a beam whose
  shaft is not found keeps its shape. Vanilla is unchanged by code path
  (the scan and the swap are Modernized only), not by a separate run.

**2026-12-12 - Done.** User accepted. Follow-up filed: D17CD (banding in the
sky seen through the same skylight).

### D57X - HOLY TERROR nave light remaster: window rays and chandeliers (room 43)

**Status: Done, user-accepted 2026-12-19 ([note 660](../documentation/660-d57x-nave-light.md)). Dependencies: D57G (ring chandeliers lit by model), D57W (beam fitted to its opening).**
Source: the user's playtest report on 2026-12-18 (private UI slot 10, HOLY TERROR).

The user reported that in HOLY TERROR's nave the purple light rays from the
stained-glass windows do not meet the glass (all but one, from where they
stood), sometimes pop in and out, and do not take part in the lighting; the
ring chandeliers show candles and halos but their light does not read in the
bright room. Jetpacking up behind a ray found the window bay closed behind
it. Work: review the room's light and propose a remaster (rays, real light
from the windows, chandeliers), with a design artifact of the current state
and the options before implementation. Modernized only, Vanilla unchanged;
geometry fixes stay on the D17BR grid and piece rules.
Acceptance: the user's chosen treatment in room 43, seen from the reported
spot and around the nave in first and third person, at 180 Hz on the real
display; no pop-in of the rays; cost within the noise.

#### Work log

2026-12-18 - examination and design artifact.

- Private copy of UI slot 10 (file slot 9) in `recomp/analysis/d57x/`
  (local, hash-checked); Duke at (-87312, -384, -5989), level 8 room 43
  (x -98304..-86016, z -11264..1024). Lab: `look.py`, `views.py` (fresh
  boot and `goto`; `HIDE` moves the ray props away for a clean plate),
  `sweep.py`, `section.py` (cross-section from the atlas RAM), `mesh.py`.
- The rays are three static props of type 476 (model 875, 18 vertices,
  14 quads and 2 triangles, all additive `abr 1` on tpage 42) on the
  nave's center line at y -3832, z -5903, x -88588, -92684 and -96780,
  yaw 0, bounding radius 5268. Each is a hand-built wedge from the +z
  windows down to the -z side of the floor. They carry no collision box.
- The windows are type 363 (model 741: two quads, 1024 wide, a strip leaning
  out from y -7361 at z -2049 to y -4033 at z -3), six of them: three at
  z -1026 (yaw 2048, the ray side) and three at z -9214. The glass sits in a
  clerestory bay behind the pillar line (z -2048), between 1024-wide pillars.
- The misfit, measured: each ray's top is a single edge at y -7408, z -2074
  (the glass's top edge only) and its back is a vertical face at z -2068 down
  the pillar line to y -2706. The glass slopes away behind that face, so the
  beam appears to come out of the pillar plane under the window, not from the
  glass. From the right angle (the far ray seen along the nave) the top edge
  lines up and it looks connected.
- The solid back: the window bay is closed stone behind the glass (the glass
  is a texture on the bay's sloped face), so a jetpack stops there.
- Pop-in: not reproduced offscreen in pitch and walk sweeps (the rays fade
  correctly as Duke leaves them). Suspected: the wedge's long additive quads
  (up to about 4700 units) dropped whole when a corner nears or crosses the
  camera, as PS1-era geometry is; to confirm on the real display.
- The rays give no light: type 476 is not a lamp and `level08.lights` has no
  lamp in room 43 (its 51 lamps are signs and candle stands elsewhere).
- Chandeliers: room 43 has two D57G rings (type 372, at y -7168, x -94720 and
  -90624, z -5120), lit by model (candles radius 2400, fill radius 6000 at
  model y 1800). They hang about 7000 above the floor, so the fill barely
  reaches the pews: an on/off A/B (`DNTTK_PROP_LIGHT_RING*` zeroed) is
  nearly identical from the floor.
- Prototypes (offscreen, developer settings only, nothing changed in the
  build): a private lamp list (`DNTTK_LIGHTS_DIR`) with a rose-purple pool
  where each ray lands and a faint glow under each ray window, and the ring
  fill lowered and widened (`DNTTK_PROP_RING_AT`, `DNTTK_PROP_LIGHT_RING_FILL`).
  The first pass flooded the nave; a tamer second pass is in the artifact.
  The fitted beam was previewed in the engine by rewriting model 875's
  vertices and faces in the running game's memory (lab only, `views.py
  FITBEAM=1`): a prism whose top is the pane, pushed along the original
  ray's direction to the floor. It draws from the glass to the floor at
  every angle tried. A paint-over shows a soft fade and dust motes (`paint.py`).
- Design artifact (private): today's state, the measured cross-section with
  the fitted beam, the prototypes and the options. Waiting for the user's
  choice.

2026-12-18 - implementation (Needs playtest;
[note 660](../documentation/660-d57x-nave-light.md)). The user chose the
recommended mix (R1 rays from the glass, R2 a soft fade, R3 no pop-in, L1
window light on the floor, C1 the ring light by hang height), polished to the
standard of the D57J club relight.

- Shafts (`window_rays.h` new, `prop_lights.cpp`, `near_clip.cpp`): both
  models found by their data; each ray fitted at the prop scan (its own
  direction, its window's pane, each corner to the floor under it). The
  wedge's faces are left undrawn and the object path goes on with an empty
  list; each ray draws three width and three depth sheets cut in three along
  the length, fading in the vertex colors (`PropGlow.fade`), depth-tested
  without writing (`PropGlow.depth`), leaning apart in hue; twelve drifting
  dust motes; the window's panes projected on the floor in eight strips (a
  new 64 x 64 texture at x 256-319, y 32-95); a soft glow over all six panes;
  a slow shared breath (cloud passing the sun). Prop glow lists 32 -> 48.
- Nave rule (`club_lights.inc`, `relit.inc`, `level_lights.inc`): a room
  holding a ray is a nave room: RELIT ambient 30% (was 80%, unlit), a baked
  pool of the glass's color over each lit floor and a faint glow down the
  light from each ray window (not saved by `lamp save`). Console `lamp nave`
  and `lamp nave off|on` (session).
- Rings: the fill hangs 0.55 of its radius above the floor under the ring
  (at least 900 over it) in a warmer, softer tune, only when that is 512 or
  more lower than the standard 1800: HOLY TERROR's rings (7296 up) fill at
  3996; level 7's five rings (2618-5206 up) keep 1800 (trace).
- Modes: RELIT and ENHANCED; LIGHTING ORIGINAL keeps the rays as drawn;
  Vanilla never runs it (Vanilla run on the slot copy: the game's wedges, no
  nave lines).
- Evidence: fit trace (the three windows found; glass to floor z
  -9937..-4325, the measured section); `level 8: 3 window rays in 1 nave
  rooms, 6 lamps added`; RELIT `room 43 target 0.30 (nave)`; matched vista and
  slot shots (first and third person) in `research/before-after/d57x/`
  (local); pop-in: 108 vista frames round three spots at three pitches, every
  visible window's shaft drawn. 180 Hz: pacing unchanged (p50 6 ms, p95 6-7);
  GPU about 4.5 points higher with the nave on, the same with every drawn part
  off and gone at the room's old 80% ambient: RELIT's darker room, not the
  shafts.
- Remaining: the user's look and pop-in check on the real display at 180 Hz.

2026-12-18 - stability pass and the light on Duke (Needs playtest). The user
reported a window's light texture vanishing and returning as the view moved
(UI slot 9, under the windows), and asked for the shafts to show a little more
on Duke and his weapon.

- Pop: reproduced on the slot 9 copy (view turned in small steps at 180 Hz:
  the pane glow out for up to 25 frames). The trace showed the glow emitted in
  every image; the opaque glass 24 units behind it took a painter slot after
  it as the view turned and covered it. Every nave light that tests depth
  without writing it is now painted after the scene (slot 2,
  `PropGlow.late`), still depth-tested. Two repeat sweeps: no drop.
- Duke: one unshadowed light of the glass's color hangs 800 up the shaft from
  Duke while he stands in a shaft (strength 1.3 by his coverage, radius
  1800). It lights only Duke's body and weapon: framework flag 256
  (`PSX_MOD_LIGHT_MODELS_ONLY`) and surface bit 30 (`PSX_MOD_SURF_MODEL_LIGHTS`,
  set on Duke's faces), in the runtime patch (exported; applies to the pinned
  framework and reproduces both files). Codegen hash unchanged. Lab: the held
  weapon takes a clear violet light from the window's side; the room is
  unchanged. `DNTTK_NAVE_DUKE`.
- Python suite 353 OK (2 skipped), the CI runtime tests pass; Vanilla on the
  slot copy: no nave or window ray lines.

2026-12-19 - the altar chamber's ray and the chandelier flash (Needs
playtest). The user reported the stability pass and the light on Duke good, and
asked for the ray still drawn as the old wedge in the altar chamber (UI slot 9)
and for a chandelier flash seen walking toward the altar (video, 0:20).

- Room 44's ray is a 24-vertex build of the wedge; `window_ray_vertices` now
  matches both builds and the fit reads either. 4 window rays in 2 nave rooms.
- The flash: room 60 (under the nave) read as shown for one tick, its two lamps
  came on and faded out over 0.25 s, and with prop lights capped at 6 (the three
  rings exactly) they pushed two ring fills out and the edge fade dimmed the
  rest. Prop lights now publish up to 12, staged; the list's importance cut
  keeps the total. Reproduced in the lab walk (three shots at 40%) and gone
  after it.
- Python suite 353 OK (2 skipped), CI runtime tests pass. Note 660.

Work log, 2026-12-19 (Done, user-accepted): the user played the nave and the
altar chamber on the real display and accepted the window shafts, the altar
chamber's ray, the stability pass and the flash fix. User accepted.

### D57Y - HOLY TERROR stained-glass shards in front of the nave light

**Status: Done, user-accepted 2026-12-21. Dependencies: D57X (the nave light).**
Source: the user's playtest report on 2026-12-21 (private UI slot 10, HOLY TERROR).

The user reported that breaking the stained-glass window straight ahead of
Duke, on the way into the nave, shows the violet light rays in front of the
shattered glass instead of behind it, and asked whether glass breaking is
already on the list of effects taken off the emulated path (as the burning
baskets and other effects were).
Acceptance: the shards fly in front of the nave light from the reported spot;
the D57X light keeps its steadiness (no pop of the pane glows or shafts);
Modernized only, Vanilla and LIGHTING ORIGINAL unchanged.

#### Work log

2026-12-21 - cause, fix and lab checks.

- Private copy of UI slot 10 (file slot 9, hash-checked) in
  `recomp/analysis/d57y/` (local); `look.py` loads it offscreen and fires
  the held weapon (`play mouse1`).
- Reproduced: the window breaks into flying pieces and the violet shaft and
  pane light of the nave beyond are drawn over them.
- The glass: its static prop (mesh `0x801322d4`, drawn by the static prop
  loop) dies through the same shatter `0x800a072c` as the D23AT baskets;
  the pieces live in the burning-piece table and are ticked by `0x8009db98`
  (developer census: shatter 235k cycles taken back at the break, the tick
  100k-133k an update while the pieces fly). Both already run off the
  emulated clock since D23AT, game-wide: glass breaking was covered by that
  job, though not named in it.
- The pieces are drawn by the game's effect list (`0x800390b0`) as its own
  packets: no host depth, only their ordering slot (a primitive trace shows
  no host mesh for them).
- The cause: D57X paints every nave light (shafts, pane glows, floor glass)
  at a fixed slot by the eye (slot 2), after the whole scene, so no opaque
  face could paint over it; the depth test hides it behind walls. The
  game's own depthless packets nearer than the light (the shards, also
  particles and sprites) were then painted before it and covered.
- Fix (`near_clip.cpp`): such a light is painted in the slot just nearer
  than its own nearest corner instead. Anything nearer than the light sorts
  after it again; an opaque face behind it still sorts farther (the world
  sorts by a face's farthest corner; the window's glass lies behind its pane
  glow). Developer `DNTTK_PROP_GLOW_LATE_SLOT` (-2 the nearest corner, the
  default; 0-2047 a fixed slot, D57X's 2; -1 the light's own sort depth).
  The D45 drill pit's glows use the same rule and take the same change.
- Lab (the slot copy, the shot fired, frames at 6-60 ticks): old rule, the
  shaft over the shards in every frame they cross it; new rule, the shards
  in front of it.
- D57X regression (its lab, the user's earlier UI slot 9 copy, 180 Hz turn
  sweep of 180 frames, violet pixels counted): new rule and old rule give
  the same smooth curve, no single-frame drop; the light's own sort depth
  reproduces the pop (down to 34 pixels). The vista check (three spots, three
  pitches, 108 frames): violet pixel counts equal to the old rule in every
  frame.
- D45 drill pit (MINER 69ER room 38, same rule): one fresh boot, the same
  view under slot 2, the new rule, the light's own depth and a fixed slot
  150 gives four identical images. A large orange wall-lamp halo on the pit's
  left wall shows in some runs and not others under every rule (it follows
  the pit's event timing, not this change); noted, not changed here.
- Before/after: `research/before-after/d57y/` (local).
- Offscreen captures on the real GPU; the user's display decides.

2026-12-21 - closed out. User accepted.

### D57U - Lamps for the multiplayer levels

**Status: V2 (post-release; user request 2026-12-12; not now).** Dependencies: D57, D57V.


The D57 review found that the multiplayer levels 14-20 (and the hidden
levels 4 and 13) have no lamp file (`recomp/assets/lights/levelNN.lights`),
so their EXIT signs, vending machines and other glowing props give no light
there.

Why lamps are per level today (D41D, note 428): the game has no light
entities. Its lamps, neon and signs are painted into the vertex colors of
each level's rooms, so world lights can only be found by scanning each
level's geometry; the scan's results are written to a per-level file that
the `lamp` console edits by hand, that D41M bakes, and that D54 binds to the
props that carry them. The D41D1 sign lamps were written the same way: the
scan found each glowing prop where it was placed and wrote a lamp for it.

Proposed approach: split the two. Prop lights become a game-wide rule by
type, as the D56 pickups already are (`pickup_lights`: a type that glows
gets its light, in its color, wherever it is placed or spawned, on any
level, including the multiplayer arenas and custom levels). The per-level
files keep only the lights painted into the rooms, which the scan still
finds level by level. Weigh the cost: a rule by type cannot be tuned per
copy or baked by D41M without extra work. Then scan the arenas' rooms for
their painted lights. Needs the D57V review first, so no wrong type joins
the game-wide list.
