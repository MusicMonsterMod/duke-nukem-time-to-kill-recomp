# D19AM - Vistas behind the title in place of the attract demo

Job: [D19AM](../jobs/menus-ui.md#d19am---title-screen-vista-shots).
Status: Done (2026-12-16). User accepted. Builds on
[D20L](645-d20l-level-end-vistas.md) (the vista camera, the spots, the level
around the shot), [D19L](../jobs/menus-ui.md#d19l---menus-stay-up-while-demo-scenes-load)
(the menu kept up through scene loads), [D17U1](654-d17u1-loading-screen-fades.md)
(fades through black) and [D19J](150-d19j-title-menu.md) (the title pages).

## Why

The attract demos are recorded pad input for the original's third-person
controls. Played back under the Modernized movement and camera code, Duke
came out visibly wrong behind PRESS START and the title menu. The demos are
gone from Modernized; the title shows composed vistas of the game's own
levels, live, as Half-Life's menu background maps and Quake's intermission.
Recorded action footage in an exportable demo format is a possible later
step (a V2 candidate, not scheduled).

## The attract demo (owned SLUS-00583, read for this job)

- Mode 0 (`0x800bcbb0`): init `0x80022290`, tick `0x80022324`, exit
  `0x80023574` (mode table `0x800bcbb4`).
- After the state dispatch the tick runs the demo branch for every state from
  4 on (PRESS START, the main menu, our pages on state 12). Sub-state
  `0x800d24e2`:
  - **0** (`0x8002334c`): first a wait `0x800d24d6` (600 fields at boot)
    counted down by the frame step; then the row `0x800bde80 + 8 *
    [0x800bdea0]` (signed halfwords: level, demo input file, enemy and
    object file, 28-byte record file): the level variable `0x800be570`,
    `0x800253d0`, the gameplay loader `0x80024fdc(level, things, records)`
    (gameplay itself passes -1, -1: the level's own files), the input file
    into a buffer `[0x800d24dc]` (0x95c bytes, 599 frames). Sub-state 1.
  - **1** (`0x8002341c`): the spinner while the CD is busy, then the level's
    init (`0x800c5500[level]`), `0x8001dde0`, the demo start
    `0x8001e6d4(buffer)` (pointer `0x800d1424`, flag `0x800bda76` = 1, clock
    `0x800d1420` = 0), sub-state 2, Duke invulnerable (player `|= 0x10000`),
    all weapons.
  - **2** (`0x800234bc`): `0x8001e6f4` (`++clock`; at 599 the flag is
    cleared), the world tick `0x80025ac8`, the view composition (return
    `0x800234d4`); with the flag clear: level 0, the next row (`& 3`),
    sub-state 0, the teardown `0x80026f90`.
- While the flag is set the main loop's pad read `0x8001d150` takes
  `0x8001ce04` instead of the pads: the recorded word
  `~[buffer + 4 * clock]` into the gameplay pad history, which Duke's own
  update plays.
- The four rows: `{0, 4, 5, 6}`, `{2, 7, 8, 9}`, `{6, 10, 11, 12}`,
  `{10, 13, 14, 15}` (TIME TO KILL, MINER 69ER, FAMILY JEWELS, HOG HEAVEN).
  The rotation is never reset. A scene ends only by its clock (about 60 s
  at the frontend's 10 ticks a second).

## What Modernized does (`recomp/src/ttk/title_vista.inc`)

All of it in host code on the guest's own data; the frontend's code and its
pace are untouched.

1. **The level.** At the tick entry (`title_entry`) where sub-state 0 is
   about to load, the current row is written `{level, its input file, -1,
   -1}`: the level's own enemies, objects and start, as gameplay loads it.
   The rows are put back once the load has read them (any later sub-state).
   Levels: only the original demo's own four (TIME TO KILL, MINER 69ER,
   FAMILY JEWELS, HOG HEAVEN, read from the original rows), so the title shows
   no more of the game than the original did; each once a round in shuffled
   order, never the same level twice running.
2. **No input.** At the demo start (entry `0x8001e6d4`, a0 the buffer) the
   whole buffer is set to "no button" before the main loop's pad read takes
   its first word (and again when a scene is first seen after a savestate).
3. **The clock is ours.** Each tick of a scene the clock is written 0, so the
   scene never ends by itself. Each of the level's title shots
   (`recomp/assets/atlas/title_vistas.txt`, below) shows for 20 s
   (`DNTTK_TITLE_VISTA_SECONDS`, developer), starting from a random one; the
   change fades through black (D17U1's fade, under the menu: see
   Transitions). After the last spot the picture and the level's sounds fade
   out together (voice gain to 0 over 250 ms), the clock is set to 598 and
   runs out in that tick, and the next level's loading screen fades up as
   soon as the blocking load draws it (see Transitions).
4. **The picture.** The vista camera (D20L, `vista_set`) is on while a scene
   runs. The live frame draws from it for the title's composition too
   (`live_vista_begin` at return `0x800234d4`; the camera put back at the
   title flip's chain close, return `0x8001fce0`); the redraws already took
   it. Duke is left out of the picture (flag 256), invisible to enemies
   (+0x89c, as the level end), never idle (+0x240: no fidgets or lines) and
   invulnerable (the frontend's own flag). The enemy spawner works around the
   vista's eye (`vista_spawner_center`), so the level's enemies near the shot
   spawn and go about their business. The title vouches for a 3D frame, as
   one-player gameplay does, so an empty hall stays 16:9. The world is drawn
   through the player's own lens (the eye view's FOV setting, at the render's
   projection load `0x800b4d9c` from `0x8002e4c8`), not the frontend's
   narrow third-person one (`camera+0x42`, 45 degrees), so the shots read as
   wide as they were framed.
5. **Lit as in play.** The level's lamps, the lamp bake and the dynamic
   lights (Polymorph's lighting, D41) were kept to play (`gameplay_context()`,
   mode 1), so the title showed its levels with the original light only. They
   now also run while a title vista shows a level (`world_lit_context()` in
   `modern_controls.cpp`, used by `level_lights.inc` and
   `dynamic_lights.inc`): FAMILY JEWELS' courtyard photographed in the title
   and in play at the same pose now match.
6. **The pace of play.** The frontend's flip `0x8001fcbc` reads the fields
   since the last flip (`VSync(-1)` minus `0x800bdbd8`) and, below its
   minimum (6 in mode 0, 2 in play), waits with `VSync(minimum)`, which
   libetc times from its stamp of the last blocking call (`0x800c68ac`, the
   field counter `0x800c79d8`'s units). So a title scene ran its world 10
   times a second, and the sky's clouds and the actors stepped three times
   coarser than in play. The world is timed by the flip's step (`0x800d21fc`
   = 5 per field, at most 8; `0x800d2200` in 4096ths of a second; the history
   `0x800d2218[0x800bdbc0]`). While a scene of ours runs, the flip's entry
   moves libetc's stamp 4 fields back, so the wait ends 2 fields after the
   last flip as in play; the next tick's entry, before anything reads the
   step, writes it for the true elapsed fields with the flip's own arithmetic.
   The game mode word is never touched. Measured: a tick every 2 fields, the
   cloud phase `0x800c0c64` advancing 300 a second at both paces (real
   speed), the game process at 93% of a core against 90% in play at the same
   view (52% at the old 10 Hz). A flip every field (the `VSync(0)` branch)
   cost 121% and was dropped. `DNTTK_TITLE_VISTA_PACE=10` (developer) keeps
   the old pace.
7. **The intro.** The original's first wait (600 fields of its tiled backdrop
   before the first scene starts loading) is cut: after the intro movie the
   spinner comes up at once and the first vista follows (7.4 s measured).
8. **Leaving.** Any composition outside mode 0 (NEW GAME, LOAD GAME) turns
   the title vista off and restores the rows; a savestate load restarts the
   bookkeeping; a loaded demo scene of a level without spots ends at once.

Vanilla (and `DNTTK_TITLE_VISTA=0`, developer) keep the original demos.
Developer: `DNTTK_TITLE_VISTA_LEVEL=N` (or `N,M,...` in turn) picks the
levels; `DNTTK_VISTA_SPOT=N` starts at spot N; `DNTTK_FADE_UNDER=0` puts the
fades back over the menu (A/B). Log lines `[TTK title vista]`, with
`DNTTK_FADE_TRACE=1` also `[TTK fade]`.

## The title shots (`recomp/assets/atlas/title_vistas.txt`)

The level-end spots (D20L, `vistas.txt`) look down at a level from close by;
behind a title they read as shots of the ground. The title has its own list in
the same format (`level x y z yaw pitch room`), three shots a level (two for
FAMILY JEWELS): raised eyes looking along streets, courtyards and caverns at
6 to 16 degrees down, the sky or the far end of the room in the frame, none
with an open level edge or a wall filling the view. They were found
offscreen: candidates from the atlas (the large rooms' standing points,
raised 900 to 3000 units, looking through portals and across to far corners),
photographed with the console's `vista at`, then refined (raised, pulled
back, turned) around the best and checked in the title itself. MINER 69ER is
a mine: its shots are the lit workings, the torch-lit cave and the timbered
tunnel with a torch either side (it replaced the green gas tunnel, where a
flying tentacle creature passed straight through the camera).
In play, `vista title N` previews the level's title shot N (`vista title`
lists them), as `vista spot N` does the level-end spots.

## Transitions

Every cut from the title card on fades through black under the menu: the
title text and PRESS ENTER (our menu layer) stay steady over it.

- **Under the menu.** A framework hook (`psx_mod_set_present_under`) lets the
  fade keep a copy of each title picture, show that copy during a cut's
  fade-out, and tint the picture without the menu. The presenter asks it
  twice a present: before the loading logo (the copy kept and the kept
  picture shown, so the logo is never baked into a copy) and after it (the
  tint), both before the menu layer. Over a kept picture the logo is drawn
  when that picture was a loading image's (`screen_fade_showing_kept`), so
  the coin keeps turning on a held loading screen. `screen_flash.cpp`
  (`screen_fade_under`) uses it whenever the frontend is in its title states.
- **The title text.** Our title overlay outlived the frontend's slow ticks
  only by 250 ms, so it dropped out for a frame at a scene change; in the
  frontend it now lasts 2.5 s, and it is hidden as soon as the game mode
  changes.
- **The loading screen, not black.** The blocking load (sub-state 0, about
  2 s) draws the loading screen every 6 fields (logo caller `0x8001c49c`).
  Redrawn, those images replayed the torn-down scene's composition (the last
  shot frozen, no backdrop), and D19O's menu hold kept the last redraw over
  them, so the second pass held black through the load and the spinner's
  first ticks: about 3.5 s of black at each level change. With the title
  vistas (Modernized, with the presenter's own logo) the title's loading
  images are no longer captured for redraws (`title_loading_live`): they
  show as the game draws them (the backdrop does not move; the coin is our
  mesh turned by host time, D17U2; the title and the menu are the layer and
  its overlay), and the menu hold keeps only a loading picture. The scene's
  fade-out (250 ms) is followed by the loading screen's fade-up (300 ms) at
  the load's first image: about 0.4 s of black in all.
- **The spinner's first images.** The game flips an empty buffer as the
  spinner starts, and its first one to three images draw the backdrop before
  its texture is back in VRAM after the level load (50 to 130 ms of black,
  the original's own; the backdrop's draw, `0x800220f4`, is linked in them
  too). Once the blocking load has shown a loading image, the presenter
  keeps that picture through the spinner (`screen_fade_title_hold`, set at
  each flip by `frame_replay.cpp`), with the turning coin and the menu over
  it; a present with the display off keeps it too.
- **Into a vista.** Out of the spinner the spinner's last picture fades out
  and the shot fades in (its ticks can be 45 fields apart, too far for
  D17U1's own catch).
- **PRESS ENTER blinks on the host clock.** The original's blink timer
  (`0x800d24d4`, 600 counted down by the frontend step) stopped whenever the
  frontend did not tick (the blocking load, slow spinner ticks), and the
  prompt froze shown or hidden. Ours keeps its cycle (120 fields: shown 90,
  hidden 30) in real time from the page's entry. The menu layer carries the
  page with the prompt and a copy without it, and the presenter picks one by
  that clock on every present, so the blink holds through any stall.
- **The menu stays.** The menu layer was dropped 30 fields after the page's
  last draw; in the title (game mode 0) it now stays 150 fields, as the
  title overlay does, never past a change of game mode. The page is drawn
  over each loading image, and a key during the load is taken at once (one
  Down moved the cursor within 0.16 s of the press, mid-load).

## Evidence (offscreen, the desktop GPU, private profile copy, blank cards)

- Rotation with 8 s spots: FAMILY JEWELS (courtyard, then roofs), GOLD AND
  GUNS (cave, then the lava run), PIG FACTORY (atrium): each scene held by
  our clock (it read 1 throughout), ended after its two spots, the next
  level loaded through sub-states 0 and 1 (about 9 s of spinner, the
  original's own CD time), rows restored.
- PRESS ENTER and the title over the vista; the main menu over HOLY TERROR's
  library; NEW GAME from there: TIME TO KILL in play with the HUD and Duke's
  own view, `[TTK title vista] off (the title left)`.
- First vista 7.4 s after the title states begin (no 10 s backdrop).
- No HUD, Duke or demo over the vistas; GOLD AND GUNS' cave shows its
  cowboy pig cops walking through the shot, near the camera at times.
- Vanilla: the original demo with Duke and the original title, untouched.
- `python3 -m unittest discover -s recomp/tests/local`: 352 tests OK.
- Second pass (the title-card and load transitions, the shots): a 30 s
  burst at 4 s spots, 384 screenshots: the title text drawn in every one
  (the same 614 title pixels), every cut a dip to black and back (first load,
  spinner to vista, two spot changes, the level end held black into the next
  spinner), no frozen shot. All eleven title shots photographed in the title
  itself as the rotation reached them (TIME TO KILL, HOG HEAVEN, MINER 69ER,
  FAMILY JEWELS).
- Third pass (lighting and pace): 46 lamps and the cached bake load behind
  the title for FAMILY JEWELS (97 for MINER 69ER); the title and play at the
  same pose show the same lighting. A 30 s burst at the 30 Hz pace: 341
  screenshots, the title in every one, every cut a dip through black.
  PRESS ENTER, one Down a row, NEW GAME into normal play. One earlier run
  with the desktop busy (a browser at about 200% CPU, load average 7) showed
  starvation stalls and a 23 s spinner; back-to-back runs under the same
  load at both paces did not, so it is recorded as host contention.
- Fourth pass (blink, loads, MINER 69ER shot): a 30 s burst at 4 s spots,
  408 screenshots: the title in every one; black at a level change 0.4 s
  (was about 3.5 s), at a spot change 0.1 to 0.3 s; PRESS ENTER on 1.5 s and
  off 0.5 s throughout, through the load. Four load captures at about 16
  frames a second: no black frame after the fade-up, the coin turning over
  the held picture. The main menu stayed up through a level change. The new
  MINER 69ER shot watched for 25 s: no creature near the camera. Vanilla:
  the original demo, logo and PRESS START. 352 local tests and the 9 runtime
  tests OK; the framework patch applies to the pinned commit.

## Limits and follow-ups

- Not yet seen on the real display, at 180 Hz, or heard: the level's
  ambience and enemies sound as in the demos (nothing was changed there).
- The spinner between levels takes about 9 s (CD time).
- Only the demo's four levels are shown, as in the original.
- Enemies still walk through some shots (the green tunnel's flying
  creature is gone with its shot); dormant enemies near the eye are an
  option if wanted.
- MINER 69ER's shots stay dim: the mine is lit that way.
