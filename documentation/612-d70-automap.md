# 612 - D70 the level map on Tab (automap)

Status: **Done** (user-accepted 2026-12-04). Modernized only; Vanilla is unchanged.
Job: [D70](../jobs/project.md#d70---level-map-on-tab-automap). Labels:
MEASURED (run here), CODE (read in source), WEB (an outside page).

## Request

A Duke Nukem 3D style level map, as close to EDuke32's as the game allows:

- Tab once: lines over the live view, Duke's own sprite at the center in
  place of the crosshair.
- Tab again: the full map in color, the floors in their own textures, Duke
  still playing (GTA 1 and 2 style); the 3D view is not shown.
- Tab a third time: off.
- Escape at either map closes it, and the next Tab brings back that same map.
- Minus and Equals zoom out and in.
- Explored rooms only; `dnshowmap` shows the whole level.
- Work for any level the game loads in its own room format, including custom
  maps later: nothing per level is stored (user advice, 2026-12-04).

The job asked for a design artifact before code. In this session the user
asked for the map to be built and proven instead, so the design is recorded
here with the results.

## Research

### EDuke32 (CODE: `research/eduke32/source`, local)

| Topic | EDuke32 | Where |
| --- | --- | --- |
| Modes | `ud.overhead_on` 0 off, 1 lines over the 3D view, 2 textured floors, Tab cycles 0, 1, 2, 0 | `duke3d/src/game.cpp:5180-5205` |
| Escape | with a map up it only closes the map and keeps the mode in `ud.last_overhead`; the next Tab restores it; a second Escape opens the menu | `game.cpp:5164-5171`, `screens.cpp:1187` |
| 3D view in mode 2 | not rendered at all | `game.cpp:800` |
| HUD | status bar and messages stay; crosshair hidden in both modes; weapon and kill/secret stats hidden in mode 2; mode 2 prints the level name bottom left | `screens.cpp:1050-1080, 1217, 1317` |
| Turning | the map turns with the player, who points up | `screens.cpp:334-337, 1092-1105` |
| Zoom | `=` in, `-` out, while a map is up (screen size keys no longer resize); `max(zoom,256)/64` per 1/120 s tick, smooth and exponential; range 48-2048, default 768 | `game.cpp:4663, 5149-5161` |
| Lines | thin gray (about RGB 172,164,168 from the palette); outer walls of revealed sectors, two-sided walls only toward an unrevealed sector or with a height change | `screens.cpp:342-377, 539-578` |
| Player | a dedicated top-down tile with a 4-frame walk, at the center | `screens.cpp:585-623` |
| Reveal | each frame, the player's sector and its neighbors through open (not shut-door) walls; cleared at level start; kept in saves; `dnshowmap` shows all | `screens.cpp:1031-1048` |
| Room over room | none in the line map (stacked areas overlap); mode 2 skips floors that open onto a level below | `engine.cpp:10443-10766` |

### Other games (survey; CODE where marked, the rest general knowledge or WEB)

- UZDoom/GZDoom (CODE `research/uzdoom-src/src/am_map.cpp`): the same Tab
  cycle with `am_overlay 1` (`:3605-3633`); overlay mode never fills floors
  and uses bright overlay colors (`:297-319`, `:2136`); for stacked 3D floors
  the textured map paints the **highest floor below the viewer's eye**
  (`:2163-2205`); other portal layers are drawn dimmed (`:2650-2711`); areas
  shown only by the cheat are tinted and desaturated (`:2237-2247`).
- Dark Forces / Outlaws, Resident Evil, Prey (2017), Doom 3 and Metroid Prime:
  maps by floor or layer, the player's layer at full strength.
- Doom 64: rotating map and a textured mode drawn from the floors themselves.
- GTA 1 and 2: the live level seen from straight above.
- Descent and Dead Space: free 3D maps were hard to read; the Dead Space
  remake went back to a 2D map per floor.
- Time to Kill itself has no map to respect (manual scan, The Cutting Room
  Floor's page).

## Design

1. **Map data from the game's own rooms, every level start** (`automap_build.cpp`).
   The room table (`0x800da454`, count `0x800da47c`, 88 bytes a room), each
   room's mesh pieces (the layout the host world walk reads: vertex grid bytes
   of 1024 across and 128 up from the room's minimum corner, an RGBC color per
   vertex, GT3/GT4 records with a texture index into the render context's
   table `0x800d67a8 + 0x58`) and its portals. A quad's corners are in PS1
   2x2 grid order, so its triangles are (0,1,2) and (1,3,2); wound that way a
   face whose normal has y > 0 (y is down) faces up (MEASURED on every level:
   the floor under Duke +1, the ceiling over him -1; no world face is
   double-sided). The earlier atlas reader split quads as (0,1,2)/(1,2,3),
   which flips one half, and so found winding unreliable.
   - Floors: faces within 63 degrees of up, kept with their texture page,
     CLUT, uv, texel limits and vertex colors.
   - Lines: a floor edge no other floor shares is a **wall** where the face
     beyond it rises and a **ledge** where it falls; an upper floor's edge
     over a lower one's is merged into one line (a **step** when the drop is
     under 300). An edge two rooms' floors share is a **frontier**, drawn
     only while one side is explored (Duke 3D's two-sided wall toward an
     unexplored sector). Interior edges are never drawn.
   - Built on a worker thread from a copy of guest RAM: 2.3-11.5 ms a level
     (MEASURED, all 21 selectable levels), so play never waits for it.
   - Nothing is stored per level. A custom map in the game's room format gets
     its map the same way.
2. **Room over room: the story Duke is on.** The floors are drawn from
   straight above with an orthographic projection whose depth is the height.
   The near plane is a cut 1600 above Duke's floor (`+0x1c8`, followed
   smoothly over 0.12 s): a floor higher than that is the next story up and
   is clipped; the depth test then shows the highest floor below the cut
   (UZDoom's rule, done per pixel). Floors below Duke darken with depth (to
   30% at 7000 down), so a pit or a lower floor seen through an opening reads
   as lower. Lines are depth tested against the floors, so a lower story's
   lines never show through the floor above it.
3. **Explored rooms**: EDuke32's rule. Each game frame, Duke's room
   (`player +0x2e`) and every room its open portals lead to (portal flags
   bit 1 is a closed portal, a shut door). Cleared when a level starts (the
   play phase begins without a savestate load). `dnshowmap` (Duke 3D's cheat,
   typed in play) shows the unexplored rooms too, dimmed and desaturated
   (UZDoom's cheat look); typed again it hides them, keeping what was
   explored.
4. **Saves**: a save's slot sidecar (`.ttk`, D24B) gains
   `automap LEVEL ROOMS bits`, the explored rooms at the saved moment; loading
   that slot restores them (savestate, quick save, SAVE GAME). A save without
   the line (older saves) starts from Duke's room. The rooms are not kept in
   mod memory: a new allocation there would shift the layout older savestates
   restore by.
5. **Drawing (framework, `gpu_gl_renderer.c` `gl_draw_automap`)** on every
   present, over the picture, under the menu layer and the HUD overlays, into
   an image of the picture's size with its own depth buffer:
   - floors sample the raw VRAM mirror exactly as the primitive shader does
     (page, CLUT, 4/8/15-bit, texel 0 transparent, the polygon's texel
     limits), times the vertex color (128 = 1.0); zoomed out, four taps per
     pixel keep the textures from shimmering;
   - lines are quads expanded in the vertex shader from a static buffer,
     antialiased; over the live view they get a dark rim;
   - Duke's sprite at the center, always facing up (D70D; EDuke32 draws the
     viewed player at angle 0).
   - Lines over the view: the image is laid over the picture.
   - Full map: the picture is kept only where it is not its clear color (see
     6), so the status bar stays on top of the map.
6. **The full map hides the world** (EDuke32 does not render it). The view
   composition draws the status bar first and links its ordering table at
   `0x8001fc44` (return `0x800265c4`, or `0x800265ac` on the death view's
   path; MEASURED). Polymorph's world sits in bucket 1 and beyond (depth
   buffer order), the HUD in bucket 0. In the full map that link-up keeps
   bucket 0 and empties the rest; the redraw workers get the choice with each
   frame (RenderState `automap_full`). The picture is then the level's clear
   color plus the HUD; the presenter shows the map wherever the picture has
   the color of its top-left corner (black, or a fog color such as PIG
   FACTORY's). Where a frame path does not reach that link-up, the title
   reports it (`hud_kept` 0) and the map covers the picture.
   - Bucket 0 is not only the HUD: anything nearer than 32 units to the eye
     sorts there too (the floor under Duke, a wall brushed past, a muzzle
     flash, smoke, blood; MEASURED by packet dumps). Every HUD piece (status
     boxes and digits, the ammo icon and its texture load, the item box,
     pickup messages) is a textured polygon on texture page 15 (tpage
     `0x0f`). So at that link-up bucket 0 keeps only page-15 textured
     polygons and non-drawing commands (texture loads, draw modes), in
     order; other textured polygons, flat polygons, lines and sprites go.
     Draw order cannot separate them: the ammo icon is drawn before the
     status bar routine `0x8008ba30`, after the world.
   - Time stamps passed between the presenter and the game thread (the full
     map's request, the HUD-kept report) are compared signed: one stamp can
     be a millisecond ahead of the other clock, which an unsigned difference
     read as stale (one frame drawn with its world).
   - Opening (since D70J, below): the full map is shown on the press; the
     redraw jobs carry the request from the present they are submitted for.
     D70 kept the previous map (or none) up until six game frames in a row
     had dropped the world (about 0.2 s at 30 game frames a second), or
     400 ms. The presenter also checks the picture itself on
     every present: an 8x6 grid over its middle (no HUD there) against the
     clear color, in the composite's vertex shader; a picture that still
     shows the world (3 or more grid points) is covered by the map, HUD
     included, for that present.
   - Closing: the game draws its world again at once, so the fading map is
     laid over the whole picture instead of keyed into it.
7. **Motion at the display rate**: Duke's position, floor and heading are
   sampled once a game frame (the view composition `0x80026164`, live only)
   and interpolated between the last two samples at each present; with the
   modern camera the map's turn is the latest mouse direction (`late_view`).
8. **Input** (`pc_input.cpp`): Tab (no Ctrl, Alt or Super) while playing
   cycles; Escape with a map up closes it and returns before the pause; the
   HUD keys (LESS HUD / MORE HUD, Minus / Equals by default) zoom while a map
   is up instead of changing the HUD, at EDuke32's rate, one zoom for both
   maps, from half a picture height of 1500 to 160000 world units (default
   7000). The crosshair and, in the full map, LEVEL STATS are hidden; the full
   map shows the era and level name bottom left in the stats fonts.
9. **Duke's sprite**: since D70B a 90s-style pre-render of Duke's own model
   (his walk with a pistol forward, seen from above), four walk frames by
   distance walked, frame 0 standing, on an 80x80 canvas with a soft halo;
   rendered by `tools/local/render_automap_duke.py` (Blender) into
   `assets/ui/automap/` and `src/ttk/automap_duke_art.inc`, one sheet per
   costume chosen by level (see D70B below and note 614).
   Its square follows the zoom between 8.4% and 27% of the picture's half
   height. D70's first sprite was cartoon art drawn by script, retired.

## Evidence (MEASURED, this session)

Offscreen runs use the player's settings copy and empty private cards
(`atlas.py`'s harness); the player's files were hashed before and after every
run, unchanged.

| Check | Result |
| --- | --- |
| Builder, synthetic level (`ttk-automap-test`) | 8 floors, 6 wall faces, 10 wall lines, 1 ledge at the upper edge, 1 stair step, 1 frontier between the two rooms, texture fields, portals; no map from an empty room table |
| Every selectable level (0-3, 5-12, 21-29) | map built (2.3-11.5 ms) and drawn, full map revealed in each |
| Orientation | TIME TO KILL start facing +Z: the map matches the 3D view (street ahead left, grass ahead) and the offline north-up plan; not mirrored |
| Three-story stack (PIG FACTORY rooms 24, 57, 61, one footprint) | each story shows its own layout in both maps; the others never overlap it |
| Tab, Tab, Escape, Tab, Tab (test input and real X key events) | lines, full, closed without pausing, full again, off; Escape with no map pauses as before |
| Zoom, real keys held 0.5 s | `=` 7000 to 2762 (EDuke32's 6.4x a second), `-` back to 7002 |
| Exploring | 4 rooms at the start, 7 after a 5 s walk; the map shows only them |
| Save and load | the slot's sidecar holds `automap 0 84 0000191e ...`; cleared to 0, the load restored all 7 |
| `dnshowmap` | SHOW MAP: ON shows the level dimmed; typed again OFF |
| Death with the full map up | map and HUD (health 0) stay; the death view's own link-up path is covered |
| Motion | offscreen, 4 s walking: 240 presents, all 240 with a new center, 120 game frames |
| Real display, 180 Hz (AUTO) | 181 map presents a second; GPU 28% map off, 29% lines, 14% full map (the world is not drawn) |
| Vanilla (`--vanilla`) | Tab does nothing, `automap` refuses, the picture unchanged |
| Full map flashes (playtest report), real display 180 Hz, walking with turns, strafes, jumps and fire, four open/close cycles | before: two flashes of near world (a wall, effects) in one run; after: 0 leaks in 4860 full-map presents in each of two runs, no present covered; HUD, ammo icon, item box and pickup message kept |
| Python suites, console table | pass (see the work log) |

## Developer

Backtick console (Modernized): `automap` (state), `automap lines|full|off`,
`automap tab`, `automap escape`, `automap reveal`, `automap clear`,
`automap zoom N` (half the picture's height, world units), `automap ot` (the
last frame's link-ups). Environment: `DNTTK_AUTOMAP="cut step"` (cut above
Duke's floor, stair height), `DNTTK_AUTOMAP_HUD_SLOTS=N` (buckets kept as HUD,
default 1). Test input words `tab`, `minus`, `equals`.
`DNTTK_AUTOMAP_TRACE=1` (D70J) traces the presents after each mode change.
`DNTTK_AUTOMAP_PROBE=dir` (framework): in the full map, reads each picture
back, counts pixels in its middle band that are not the clear color and the
presents the grid check covered, logs `[automap-probe]` every 180 presents
and writes the first 12 leaking pictures to `dir` as PPM (slow: a read-back
every present). `automap state` adds `breaks` (live frames that drew their
world during the full map) and `world cut` (packets taken out of bucket 0).

## Limits and follow-ups

- No gamepad button: every pad button is taken (D19AG). A binding or chord
  is a follow-up if wanted.
- Follow mode (F, EDuke32's scroll mode) is D70A, below. The pre-rendered
  top-down Duke is D70B, below. The story in flight is D70C, below.
- Objects (doors, items, enemies) are not drawn; EDuke32 draws none of its
  monsters either. Doors are objects, so an open doorway shows as a gap.
- Renderers: the user played the map with Polymorph and with Classic
  (2026-12-04); both work.
- The map hides while paused and on screens that are not play.

## D70A: follow mode (F)

EDuke32 (`game.cpp:4744-4755`, `player.cpp:3477-3487`, `screens.cpp:585,
1089-1118`, quotes 83/84 in `USER.CON`): `gamefunc_Map_Follow_Mode` (F)
works only while a map is up. It flips `ud.scrollmode`, starts the free map
at Duke's position and angle (`ud.folx/foly/fola`) and shows quote
`83 + scrollmode`: FOLLOW MODE ON when the map comes loose (scroll mode),
FOLLOW MODE OFF when it follows Duke again. While a map is up in scroll mode,
the player's `fvel`, `svel` and `avel` go to `ud.folfvel/folsvel/folavel` and
are zeroed (also `horz`), so Duke stands still and does not turn; buttons
(fire, jump, use, look keys) still act. Each drawn frame `fola +=
folavel >> 3` and the center moves `fvel` forward and `svel` sideways along
`fola`. The player's own marker is skipped in scroll mode (`screens.cpp:585`).
Escape clears `scrollmode`; Tab leaves it (with the map off, input is not
taken; reopened, the map is where it was); a level change keeps it.

Ours (`pc_input.cpp`, `automap.cpp`; no framework change):

- F (fixed, like Tab; F is outside the bindable keys) with a map up toggles,
  with the game's centered notice (the RUN MODE style). The debug console
  `automap follow` and the test word `f` do the same.
- Scroll mode: `action_down` reports no movement or turn action, so every
  path that reads them (walking, ladders, poles, swimming, the jetpack and
  its Up / Down arrows, the pad bits) sees none; the frame's movement and look
  are zeroed and the mouse total is held, so the camera does not turn
  (`input_live_look` returns the held total). The keyboard and left stick
  movement, the turn keys and the look motion (mouse and right stick) go to
  the map. Fire, jump, use, crouch, weapons and items still act. Map motion
  counts as player activity (the idle timer).
- The free map integrates at each present in real time: Duke's run pace
  (about 2930 units a second, note 286) running and half of it walking
  (EDuke32's 40 and 80 a frame are Duke's own walk and run speed at 60 frames
  a second), turning at an eighth of the camera's key turn (with its
  preamble) and of the mouse's look sensitivity. EDuke32 does this per drawn
  frame, so its speed rises with the frame rate; ours does not.
  `DNTTK_AUTOMAP_SCROLL="run walk"` overrides the speeds.
- Duke's sprite is not drawn in scroll mode (the view's `sprite_frames` is
  0). The story shown still follows Duke's floor.
- Escape ends scroll mode; Tab keeps it; a new level starts the free map on
  Duke (EDuke32 keeps the old level's coordinates, which would open the map
  in empty space).

Evidence (offscreen, private settings copy and empty cards, the player's
files hashed unchanged; level 0 and level 1):

| Check | Result |
| --- | --- |
| F with no map up | nothing (no notice, no mode) |
| Tab, F | FOLLOW MODE ON, the free map starts at Duke (2060, 7208), facing 135.1, as the view |
| W 1.5 s walking | map 2147 units along 135.1 (1465 a second); Duke moved 0; camera 135.1 |
| D 1 s | 1465 units along -134.9 (right of the facing); Duke unchanged |
| Right arrow 1 s | map turns 9.0 degrees (camera's 72.5 / 8); camera unchanged |
| Shift W 1 s (running) | 2932 units |
| Tab to the full map | still scroll mode; W moves the map, Duke unchanged; no Duke sprite (screenshots) |
| F | FOLLOW MODE OFF at the top of the screen; Duke back at the center; W moves Duke (786 units in 0.8 s) |
| F, Escape | map closed without pausing, scroll mode off; Tab reopens following |
| F, Tab to off | Duke walks (409 units); Tab reopens in scroll mode at the same spot |
| `level 1` with scroll mode kept | the reopened free map starts at Duke in the new level |
| `ttk-input-test` | the D70A group (keys, held movement, mouse counts, live look, Escape, Tab) passes |

## D70B - the pre-rendered Duke sprite

Status: Done (user-accepted 2026-12-05). Every costume (modern, Old West, medieval, Roman and
the hidden Commando) is pre-rendered by the same method, which is specified
in [note 614](614-d70b-automap-sprite-method.md), the recipe for any new
character.

- Reference (CODE / MEASURED, local only): EDuke32 draws the player on the
  map with tile `APLAYERTOP` (1400) plus `(totalclock >> 4) & 3` while he
  moves (`screens.cpp`); the four tiles are 31 px wide and 38-48 px tall, a
  render from above with a slight perspective: a round blond head, armored
  shoulders, the gun forward, the legs behind on alternate frames.
- Model: `ttk_anim.py blender-export` of Duke (hierarchy 1) with animations
  10, 72 and 74. The walk is two half-cycle clips, 72 (left leg leads) then
  74 (right leg leads), 150 ticks each (76 / 78 are the run). Legs and chest
  from 72 / 74, the right arm from animation 10 (aim), the left arm in its
  rest pose; a simple original low-poly pistol parented to the right hand.
- Render (`tools/local/automap_duke_blender.py`): Cycles at 512 px, smooth
  shading, linear texels, the Standard view transform, a key and a rim
  light; a perspective camera (70 mm at 1600 units) tilted 15 degrees behind
  vertical, so head and shoulders lead and the torso hides the leading leg.
- Legs (revision after the user's first look in game): the walk's full
  stride showed a long, thin trailing leg. The stride is shrunk about its
  middle: each frame's leg bones (rotation ids 0-8) are blended toward the
  mean of that pose and the pose half a cycle later (the same step on the
  other leg), at 70 percent, so each boot in turn peeks out behind the body,
  as on EDuke32's tile. A first try blended every frame toward one crossing
  pose (72 at tick 145, which has the right foot behind): at 40 percent the
  right foot was the only one ever behind him and the left leg never showed;
  measured with `TTK_DUKE_FEET=1` (foot positions in the figure: the left at
  y 31-44 in every frame, under the torso). Frames are a quarter cycle apart
  at walk ticks 151, 226, 0, 75 (frame 0, standing, the most compact; then
  the left foot back, passing, the right foot back). Studies:
  `recomp/analysis/d70b/sweep.png`, `sweep2.png` (local); a 15-degree tilt
  stays (8 degrees shows the leading leg ahead of him).
- Stance (third pass): the feet sat about 4 texels apart, so the legs read
  oddly close; each hip is turned 7 degrees outward about Duke's forward
  axis (armature +Z), mirrored, through its own joint, after the walk pose:
  feet about 11 texels apart, the trailing boot on its own side (bottom left
  on the left step, bottom right on the right step), as on EDuke32's first
  tile. Studied at 4 / 7 / 10 degrees (`recomp/analysis/d70b/sweep3.png`).
- Sprite (`tools/local/render_automap_duke.py`): the render box-filtered to
  64 texels inside an 80x80 canvas, composited over near-black and keyed at
  alpha 96 (hard edges, a dark fringe), a little contrast and saturation
  (blue-leaning pixels, the jeans, 1.6 times the saturation and 12 percent
  lighter, faded in by how blue they are), one 48-color palette for the four frames, no dither, and a soft dark halo
  (blur 3, 55 percent). Deterministic: a second run writes the same bytes.
- Size (`automap.cpp`): 1519 units for the canvas (the D70 sprite's 900
  units for 64 texels, times 1.35 and 80 / 64), clamped to 8.4-27 percent of
  the picture's half height.
- Texels (framework, `gpu_gl_renderer.c`): the sprite texture samples
  nearest, as the floors and EDuke32's tile do; the first in-game build used
  linear filtering, which blended the pre-rendered pixels into a soft blob at
  map scale (side by side in `recomp/analysis/d70b/nearest_vs_linear.png`).
- Review artifact mock-ups first used animated GIFs, whose 256 colors for
  the whole scene lost the jeans' blues to the grass; full-color animated
  PNGs fixed that (the sprite was never affected).
- In game (offscreen, the real GPU, private profile and cards): the lines
  map and the full map show the standing frame, zoom in, and the four walk
  frames while walking; screenshots in `recomp/analysis/d70b/game/shots`
  (local).


## D70C - the story follows Duke in flight

Report (2026-12-05): with the full map open, Duke flew the jetpack up and
forward into a raised tunnel; its floor stayed off the map until he landed.

Cause (CODE, MEASURED): the cut is taken from Duke's support height
`player +0x1c8`, which the game caches when he lands and keeps through a
jump, a fall or a whole jetpack flight. In the reported scene (level 0, a
private copy of the user's slot) Duke rose from the floor at -6144 to y -9056
and flew 4000 units into the tunnel (floor -8192, room 58); the support
stayed -6144 throughout, so the cut stayed at -7744 and the tunnel floor,
448 above it, was clipped.

Rule (`automap.cpp` `story_ground`, sampled once a game frame):

- While Duke is off his floor (his feet, origin + 505, more than 128 from
  the support), the map's own floor straight under him decides:
  `automap_floor_under` (`automap_build.cpp`) returns the highest floor
  triangle under his x/z that is not more than 128 over his feet (a scan of
  the level's floor triangles with a bounding-box reject: 29 microseconds on
  level 0's 5654, MEASURED, and only on frames he is off the floor).
- That floor becomes the story at once when it is higher than the support by
  more than a stair (300): he is over it, it is the floor he would land on.
  It also becomes the story once his feet are a whole story (1600) under the
  support: a long jetpack descent or fall.
- Crossing a gap, a grate or an edge keeps that story for 350 ms; a new
  support (he landed) ends it at once, as the game's height is right again.
  The floor's room is marked explored, like Duke's own room.
- The cut target is also never under Duke's feet: in a flight higher than a
  story a floor below his feet shows before he is over it (hovering at the
  tunnel mouth shows the tunnel ahead). Jumps rise at most 1068 units
  (MEASURED), so they never reach it.

Evidence (offscreen, the real GPU, private profile, cards and slot copies;
`recomp/analysis/d70c`, local):

| Test | Result |
| --- | --- |
| Builder, synthetic level (`ttk-automap-test`) | floor under a point on each floor, past the ledge and the stair; none under the floor, off the map or outside it |
| Reported scene, jetpack up and forward, full map | before: Duke flies over black, the tunnel appears only on landing; after: the tunnel shows from the mouth (feet above its floor) and stays while he flies in (story -8192, support -6144); `research/before-after/d70c` (local) |
| Fuel out over the tunnel | lands, support -8192, the story carries on unchanged; flying back out over the lower room returns the story to -6144 within the hold |
| Running off the tunnel's 2048 edge | the story drops to the lower floor just before landing (the descent rule), then follows the support |
| Standing, running and backward jumps on a flat floor (78 samples) | 0 flight starts; story equals the support |
| Spiral stairs, level 0 rooms 15-17 (128 steps): walk, run, jump, up and down (138 samples) | 0 flight starts; the support follows each step itself |
| Lines over the view in flight | the tunnel's lines show |
| Vanilla (`--vanilla`) | `automap` refused (Modernized only); no map built |

Lifts were not found in a spawnable spot. The rule cannot fire while Duke's
feet are within 128 of the support, which the game keeps current on stairs
and props; if it went stale on a lift, the static map would only ever give a
floor under his feet, as for a ladder or a dive.

## D70D - Duke always faces up

Duke 3D turns only the map: `G_DrawOverheadMap` draws the viewed player with
`daang = 0` (`screens.cpp:592-597`, CODE). The D70 map drew Duke's sprite at
his body heading minus the view's yaw; with the modern camera the body
follows the view late, so after every turn the sprite swung round a moment
later and, turned, its nearest texels stair-stepped. `automap.cpp` now sends
`duke_angle = 0`: the sprite is always upright and only the map turns.

Evidence (offscreen, the real GPU, private profile and cards;
`recomp/analysis/d70d`, local): full map zoomed in, the right arrow held
0.35 s three times and walking while turning; before, the sprite tilts
mid-turn; after, it is upright in every shot. Matched crops in
`research/before-after/d70d` (local).

## D70E - follow mode mouse turn at display rate

In follow mode the free map turned only by the mouse counts `input_frame`
had collected, and motion reaches them with the event pump, once per guest
field: at 180 Hz two presents of three repeated the turn and the third
jumped. The following map never showed this, because its yaw is
`late_view`, which peeks the queued motion at the present. Now the free
map is drawn with `input_automap_pending_turn_counts` added (the pump's
unconsumed counts and the peeked queue); only taken counts are committed to
the map's turn, so nothing counts twice.

| Test (offscreen, real GPU, 180 Hz, `mousems=3`, 3 s) | Presents | Held | Largest step |
| --- | --- | --- | --- |
| Old path (`DNTTK_LATE_PEEK=0`) | 541 | 361 (66.7%) | 1.13 degrees |
| D70E | 540 | 0 | 0.27 degrees |

The `automap` console line reports these as `mouse N held N max D`.

## D70F - Duke sized by his height

EDuke32 sizes the player on the map by his eye's height over the floor under
him (`screens.cpp` `G_DrawOverheadMap`, CODE):

```
j = max(0, truefz - pos.z) >> 8;
j = mulscale16(czoom * (yrepeat + j), yxaspect);   // yrepeat 36
clamp j to 22000 .. 131072
```

| Duke 3D state (`player.cpp`, `premap.cpp`) | Eye over floor | Size of standing |
| --- | --- | --- |
| Standing (`floorzoffset` 40 << 8) | 10240 | 1.00 |
| Crouched (+2816 a tic against the floor's halving) | 4608 | 0.71 |
| Jump peak (impulse table, gravity 256, simulated) | 25232 | 1.76 |
| Jetpack | climbs | the cap: 2.25 at the default zoom 768 |

TIME TO KILL: Duke's standing eye is 797 units (`earthquake.inc`), so an eye
e over the floor is `40 * e / 797` of Duke 3D's. Crouched (animations 176,
178-184) the eye is 0.45 of standing, eased with a 48 ms constant (Duke 3D
halves the gap a tic). In the air the floor is D70C's story floor. The D70B
standing size is multiplied by `(36 + 40 * e / 797) / 76` and kept within
EDuke32's floor and cap scaled to the default zoom 7000.

| Test (offscreen, real GPU) | Size |
| --- | --- |
| Standing | 1.00 |
| Crouched (eased) | 0.711 |
| Standing jump, level 0 | peak 1.705, 1.00 on landing |
| Jetpack climb to 6777 over the support | 5.14, drawn at the cap 2.25 |

The walk frames play only on the ground, as EDuke32's (`xvel > 16 &&
on_ground`, else `APLAYERTOP`): in a jump or on the jetpack the legs hold the
first frame. On the ground is the feet less than 128 over the floor under
Duke. Measured: walking frames 0-2; a running jump and a 7000-unit jetpack
flight forward frame 0 throughout.

## D70G - Duke lit by the game's light

EDuke32 eases the player sprite's `shade` toward his sector's floor shade (the
ceiling's under a parallax sky) with `logapproach`, half the gap a tic
(`actors.cpp`, `build.h`), and draws the map sprite with it (`screens.cpp`).
TIME TO KILL already has the equivalent: Duke's model draw starts from the
native brightness byte `player+0x1b` (128 his painted colors; notes 247, 413),
which the game sets from the light where he stands, smoothly along his path.
The map sprite's color is multiplied by `min(1, byte / 128)` (darkening only,
no minimum, both map modes), eased with a 48 ms constant. The cost is one byte
read a game frame and one multiply in the sprite shader (`u_light`,
`duke_light`). The relit (D41) lights do not reach it.

| Place (offscreen, real GPU) | Byte | Light |
| --- | --- | --- |
| Level 0 start, outdoors | 165 | 1.0 (capped) |
| Level 6 start | 67 | 0.52 |
| Level 10 start | 39 | 0.31 |
| Level 6, running through a lamp | 67, 111, 149, 180, 57, 50 | 0.52, 0.82, 0.97, 1.0, 0.55, 0.39 |

## D70H - idle Duke holds his size

Duke's idle breathing moves his origin about 18 units (measured y -9731 to
-9713 over support -9216), and D70F counted his feet's height over the floor,
so the idle sprite swelled 1.000-1.007 (about a pixel). The height now counts
past a 64-unit band: idle 1.000 in every sample, crouched 0.711, a standing
jump peak 1.663 (was 1.705), the jetpack still at the cap.

## D70I - level name at the message size

The full map's level name (TTK Medium Italic, 11 lines) was drawn at 0.75 of
the game's screen pixels, 3.375x at 1080, over twice the top message (TTK Big
Italic, 17 lines, drawn at half the overlay scale in whole steps: 1x at 1080).
It is now drawn at 1.5 times the message's whole scale, so the two stand at the
same letter height at any window size (1.5x at 1080). LEVEL STATS stay hidden
on the full map, as EDuke32 hides its stats there (`ud.overhead_on != 2`).

## D70J - the full map appears at once

The second Tab showed the full map late: the line map stayed up for 200 ms
and the full map then faded in from 52% over another 50 ms (MEASURED,
offscreen, `DNTTK_AUTOMAP_TRACE`, three opens, each the same). The game
was not the cause. The picture beneath was already free of the world on the
first full-map present: the delay was D70's own wait for six world-free
game frames (`hud_run_ready`), which allowed for the redraw pipeline, and
the fade that restarts at 35% on a mode change.

Changes (`automap.cpp`, `modern_controls.cpp`, `frame_replay.cpp`):

- A display-rate redraw (the forked workers above 60 presents a second)
  draws from the draw-time state saved with its game frame, so it kept the
  world for up to a game frame after the press, plus the pipeline. Play
  redraw jobs now take the full-map flag as it is when they are submitted
  for their coming present (`render_state_automap_live`, in the main
  process: the workers cannot read live input). The security feed and
  frontend jobs keep the saved value.
- `full_wanted` also holds for 250 ms after the mode turns full, not only
  while the presenter's stamp is fresh: the first job after the press is
  submitted before the presenter has stamped.
- The presenter shows the full map from the press. The line map turning
  into the full map switches at once (fade stays 1), as EDuke32's; opening
  from nothing still fades in over 90 ms, and closing still fades out over
  70 ms over the whole picture.
- The map is keyed from the press (`hud_kept` holds for the first 150 ms,
  then only while live frames drop the world, as before). A picture that
  still shows the world is covered by the composite's 8x6 grid check
  (D70), HUD included, for that present.

Evidence (offscreen, the lab's settings copy, empty private cards):

| Run | Second Tab to full map | Presents still showing the world (covered) |
| --- | --- | --- |
| Before, 60 presents a second | line map 200 ms, then fade 52% to 100% by 250 ms | none (it waited) |
| After, 60 | first present, fade 1 | 0-2 (0 to 33 ms) |
| After, 180 (redraw workers) | first present, fade 1 | 2-3 (11-17 ms) |
| After, 180, walking and turning, four opens, `DNTTK_AUTOMAP_PROBE` | first present | 9 covered in 4 opens; 0 world leaks in 720 full-map presents |

Closing (70 ms fade over the whole picture) and the line map's fade are
unchanged in the trace.

Remaining: the HUD is hidden for the 2-3 covered presents at 180 (the map
covers the picture until the world-free frame reaches it), not noticeable on
the real display. User accepted (2026-12-16). `DNTTK_AUTOMAP_TRACE=1` (developer) logs the
presents after each mode change (`[automap-trace]`: wanted and shown mode,
fade) and, in the full map, whether each picture still shows the world
(`[automap-pic]`, grid points of 48).
