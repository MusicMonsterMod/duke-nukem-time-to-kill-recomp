# D20L - the level-end screen over the level: research, decisions, vista camera

2026-12-12/13. Status: Done (D20L); the challenge stages in D20L1 (Done, user-accepted 2026-12-14). Job:
[D20L](../jobs/menus-ui.md#d20l---level-end-screen-over-the-level-not-black).
Implementation: the vista camera (`recomp/src/ttk/vista_camera.h`,
`frame_replay.cpp`, the `vista` console command in `goto.inc`), the spot list
`recomp/assets/atlas/vistas.txt`, and the level end over a vista
(`game_menu.cpp` `vista_hold` / `vista_draw`, `teleport.inc`,
`screen_flash.cpp`). Research report: a private artifact (mock-up, Quake
captures, the 24 shots).

## Decisions (user, 2026-12-13)

The user accepted the report's recommendations:

1. Backdrop route C, the live level: our statistics page opens at the end of
   the exit countdown while the level still runs; the view cuts to a vista
   camera; Duke hidden and untouchable; CONTINUE releases the countdown and the
   original statistics (mode 2) run unseen. SAVE GAME keeps the D22F handoffs.
2. Camera motion: Quake's idle sway.
3. Shots: chosen spots per level (this note's list), one picked per finish;
   the automatic rule as fallback for a level without spots (custom levels,
   D36R).
4. Title: the level name large and red in the game's own lettering.
5. Enemies keep living behind the screen, as in Quake (taken from Quake's
   behavior; open to change).

## Quake's intermission (reference)

From the GPL source (WinQuake `view.c`, `sbar.c`; QuakeC `client.qc`) and
offscreen Ironwail captures triggered at each map's real exit:

- Camera: `info_intermission` points (origin, `mangle` pitch/yaw/roll) placed
  by the level designer; `FindIntermission` takes a random one among the first
  four; the player start is the fallback. The 30 episode maps carry 94 such
  points (1 to 5 each, read from the rerelease's pak0).
- The server keeps simulating; the player is hidden, frozen and invulnerable.
- `V_CalcIntermissionRefdef` forces the idle sway on: yaw 0.3 degree at
  2 rad/s, pitch 0.3 at 1 rad/s, roll 0.1 at 0.5 rad/s.
- CD track 3 loops; a press exits after 2 s (5 in deathmatch).
- Quake 2 holds its intermission spot still; Duke Nukem 3D shows fixed art
  (BONUSSCREEN) with its bonus tune.

## Our level end (CODE)

- During the exit countdown (exit state 7; 0.83 s or 0.7 s in Modernized,
  `teleport.inc`) the level is fully alive: world, actors, ambience.
- Gameplay's exit then calls `0x80026f90`: actor and scene lists freed, the
  per-level cleanup, the teardown `0x8002b9f4(1)`, and through `0x8006aa6c`
  every SPU voice keyed off; the CD is paused (`0x8003c478`). Mode 2
  (init `0x800271d0`, run `0x80027df8`) draws only text and silences sound
  again each tick. Our statistics page draws at its flip (`game_menu.cpp`
  `stats_flip`).
- So a live, audible backdrop cannot be drawn behind mode 2: route C keeps the
  level in play under our page and hands over afterwards.

## The vista camera (implemented)

`ttk::vista_set(VistaPose)` (eye, compass yaw as `goto`, pitch positive looking
down, room, sway). While on, every gameplay redraw job built by
`frame_replay.cpp` (`apply_vista`, after the late view) carries the vista in
its camera fields, as `apply_late` writes the late view: rotation `+0` (Q12),
view matrix `+0x20` (the rotation with the game's row scales, row 0 x1.6),
eye `+0x14`, view translation `+0x34` (equal to the eye in the game's own
camera, measured), anchor `+0x64` (eye + forward x distance/2, as the game's
camera) and room `+0x90`. No room walk from Duke (flag 2) and no body camera
(flags 8, 16). Flag 256 tells the worker to give Duke's model descriptor no
joints in that job's copy, so the draw loop and the first-person arm and
weapon hooks skip him (Quake hides the player). Only the redraw jobs' own
copies change; the game, its camera and Duke are untouched, and the vista is
off unless set. Sway: Quake's V_AddIdle values on the host clock.

Developer console (Modernized, WORLD LABS):

```
vista here                      start from Duke's own view
vista up|down|forward|back|left|right N
vista turn [+|-]DEG             compass yaw
vista pitch DEG                 absolute, positive looks down
vista at X Y Z YAW PITCH [ROOM] the room defaults to the smallest room box holding the eye
vista sway on|off
vista off | vista               off, or print the pose as a `vista at` line
```

Checked offscreen on DUKE HILL: `vista here` reproduces Duke's view without the
weapon; moves, pitch and sway change the redraws; `vista off` returns to Duke's
camera.

## The 30 shots

`recomp/assets/atlas/vistas.txt`: two spots per campaign level (12 levels), and
since the first full playtest two per boss level (27, 28, 29, framed by hand
with `vista at`). Found
offscreen (private settings copy, empty cards): 129 candidates from the atlas
(the six biggest rooms per level, a standing point far from the room's center,
the eye 800-1700 above the floor, aimed across the room at 6-22 degrees down),
then five variations around the 30 best (higher, further back, turned 14
degrees either way), plus 20 more MINER 69ER rooms. A first pass aimed at the
room centers (38-46 degrees down) showed mostly floor; the angles were brought
to Quake's range.

MINER 69ER is the weak level (its large rooms are dark caves): its two spots are
the best of 20 rooms and deserve a hand-framed look. An eye-level test of the
same rule (Duke standing, `goto`'s longest view, 48 rooms) gave a usable
backdrop about 4 times in 10.

## The level end over a vista (implemented, 2026-12-13)

Modernized, one player, a level with spots, the menu layer drawing (the
OpenGL presenter; `DNTTK_MENU_LAYER=0` or no presenter keeps the black
screen). Vanilla is untouched. The challenge stages have their spots since
D20L1 (below).

1. **Hold.** `teleport.inc` (each game frame of exit state 7, after Duke's
   line) asks `vista_hold`. When 200 ms of the countdown are left (the
   slip's black is near full) the hold starts and the countdown is kept at
   200 ms from then on. The level runs on: enemies, ambience and music.
2. **Open.** A random spot (`vista_spot_pick`; `DNTTK_VISTA_SPOT=N` for
   tests), `vista_set`, the fade `level_end_vista(1)` (300 ms out of black,
   no dim: the present tint covers the menu layer too, so a dim darkened
   the text). Duke untouchable through god mode (`0x800c3cc6`, restored at the
   hand-off); TIME TAKEN frozen (player `+0x398` written back each image);
   BEST TIME recorded now; SAVE GAME's picture taken now; the HUD (the
   settings word's status-bar bit), the D20I level-stats lines and the
   crosshair hidden; no hit, pickup, teleport or night-vision tint over the
   vista (`present_tint`, `present_lut`).
3. **Draw.** `game_menu_frame` (every gameplay composition) calls
   `vista_draw`: the menu keys are polled there (unpaused play reads none),
   then our statistics page is drawn into the menu layer (`LayerCapture`),
   which the presenter draws over every present, redraws included. The
   game's own picture keeps no text. The prompts drawn at once, input after 0.4 s of host time (the
   game's frame delta counts 1/300 s during play, so a field count ran out
   in 0.4 s).
4. **CONTINUE.** The original's Cross sound, `level_end_vista(2)` (black),
   the countdown released; gameplay exits, and at the first flip of the
   original statistics (mode 2) `stats_flip` writes its result -1 unseen and
   the next level loads. **SAVE GAME** releases the same way; in mode 2 our
   page opens directly on SAVE GAME's list, fading up from black, and
   returns to our statistics page (on black) as before (D20B/D20F).
5. **Redraws.** The vista holds through camera cuts (the cut's camera is kept
   for it) and through the game's other cameras (any known camera base);
   Duke's model is left out of every vista job.
6. **Title.** The level name in TTK Big Italic, title red with its shadow
   (TTK font set 13, the D43 level title card's; "Title red (project)" in the
   font picker), at the card's own size (`overlay_title`: one font pixel per
   game screen pixel across the 4:3 picture, 240 lines down; an overlay line
   now takes a font set and a scale across and down), narrowed to fit the
   4:3 menu area if ever longer, on our statistics page in both places. A
   fixed 3x cut long names off at 4:3 (MOLOCH THE GATEKEEPER). Without the
   TTK fonts: the text call's red (flag 0x20, note 159) with its glyphs'
   color multiplier at 255,192,192 (`DNTTK_TITLE_TINT=r,g,b`). The same
   title style now heads the pause and briefing pages (the level name), our
   main menu and our PRESS START page (DUKE NUKEM / TIME TO KILL).
7. **Idle.** While held, Duke's native idle countdown (player `+0x240`) is
   kept full and the D53B idle owner is OFF: no holster, fidgets (the knuckle
   crack) or idle lines behind the screen (found in the first playtest).
8. **The level lives around the shot** (first full playtest: enemies stood
   still in the shot; those at the exit kept shooting at Duke). The enemy
   spawner tick `0x80099530` takes Duke's position in a0, and the D17AQ range
   test, dormant enemies and far tier follow from it. While held, a0 points
   at the vista's eye (`vista_spawner_center`, `enemy_reach.inc`, a guest
   copy in expansion memory that the reach code accepts by address). Enemies
   at the shot spawn and wake and go about their business. An enemy nearer
   Duke than the shot is dormant, hurt or not, so nothing at the exit fights
   on (HOLY TERROR: six pig cops 2,000 units from Duke fired on through the
   screen; with the hold they stop within the first second). Duke is out of
   the picture, far from all of them.
9. **Teleporter pads** keep the look they had before the exit (D36P reads exit
   pads as off once a level end is under way: `teleport_pad_usable` takes
   exit state 7 under the vista as 0, or 1 on the portal levels).
10. **Sound.** The level's sounds carry on 2 s (an elevator still going down),
   then fade over 3 s to silence (D73, `sound_fade_all`); music plays on.
11. **Leaving under the page.** A console `level` or `goto` (or anything
   else that ends the held exit: the level changes or exit state 7 ends)
   closes the page and the vista, restores god mode and clears the fade.
   Before, the page stayed over the next level's play.

Checked offscreen (private settings, empty cards): RESISTANCE IS FEUDAL
(walk-in area exit) to HOLY TERROR with CONTINUE: slip, vista with the page,
prompts at once, black, the loading screen, HOLY TERROR with its HUD and
Duke's own view; HOLY TERROR (teleporter pad) with SAVE GAME: the save list
over black, back to the statistics, god mode restored. Not yet seen on the
real display, at 180 Hz, or with a controller.

## First full playtest (2026-12-13) and what changed

The user played every level end. Fixed: frozen enemies (8), enemy fire and
an elevator's crank going on under the screen (8, 10), dark pads (9), the
console `level` at the screen (11), the title's size and 4:3 fit (6), the
boss levels' black screen (their spots), and spot heights: MINER 69ER both
spots higher, GOLD AND GUNS' cave lower (it broke through to the sky),
FAMILY JEWELS both lower (castle wall tops), RESISTANCE IS FEUDAL's cistern
lower and inside its room, BLOOD BATHS' altar room higher. Also found: the
next level opened with one shot after the player had left the window and
come back during the screen. A capture now takes a fresh mouse button press
(`capture_now`, `pc_input.cpp`), since SDL's device state could still read a
button down.

Checked offscreen: HOLY TERROR (gunfire gone within 1.5 s, sounds faded by
5.5 s, 21 enemies to 12, those at the chapel awake), HOG HEAVEN (18 enemies
spawned and walking around the town spot, about 90,000 units from Duke),
`level e1l1` at the screen (closed; E1L1 plays), RESISTANCE IS FEUDAL to
HOLY TERROR with CONTINUE. Boss level ends were not reached offscreen
(`goto end` has no end point there); their spots were framed with `vista at`.

## Second playtest (2026-12-13) and what changed

- **The live frame from the vista.** The enemies in the shots drifted with
  still legs and the screen looked less smooth than play: the vista moved
  only the redraw jobs' camera, and the game itself drew, and posed
  (`0x800348d8`), only what Duke saw, so the redraws had no new poses for the
  shot's actors. `frame_replay.cpp` `live_vista_begin` now writes the vista
  into the camera each live composition draws through (the same fields a
  redraw job's copy gets) at the composition's entry, after `vista_draw` and
  before the capture; `live_vista_end` puts the camera's 0xb0 bytes back at
  the chain close (`0x8001fba0`, return `0x80026904`), so the game's camera
  update never sees it. HOG HEAVEN: the live frame drew 1 actor before, 41
  now. `DNTTK_VISTA_LIVE=0` (developer) keeps the old behavior. Duke is still
  left out by the redraw jobs' flag (256).
- **Sound.** The fade starts as the page opens and runs 2.5 s (D73).
- **Shots.** FAMILY JEWELS' courtyard lower, below the wall tops, with the
  sheep at the far end; PIG FACTORY's crate store replaced by the atrium (the
  great shaft, rooms 24/57/61) from its top corner; MOLOCH's two raised (no
  dark band at the bottom).
- **goto end** finds a level's exit in its own code when there is no
  landmark (DUKE HILL's lever, FAMILY JEWELS' exit room, the bosses end at
  once): see `goto.inc` `goto_find_exit`.
- **Pause title** leaves with the menu.
- **Open:** the boss health bar shows under the page on boss levels: a
  screen-space bar drawn before the weapon and not gated by STATUS BARS
  (`0x800c3f9c` bit 3); its drawer is not found yet. Skies for THE REAPER and
  MOLOCH: D17CE.

## Third playtest (2026-12-13) and what changed

- **The eye in the world's solid, and a guard for every spot.** PIG FACTORY's
  atrium showed walls cut open at its bottom corners and MOLOCH's hall at its
  top left. Both eyes were outside the level: PIG FACTORY's in the corner
  wall's column (every height at that X/Z), MOLOCH's two above the hall's
  roof (inside at y -3300, outside at -3500; the dark band of the first
  playtest was the same roof seen from above). `frame_replay.cpp`
  `vista_hold_clear` now checks each pose once before its first live frame:
  rays from the eye along the edges and corners of the widest view the game
  offers (21:9, its cap, at the 45 degree 4:3 field, hor+) to 160 units, with
  the game's own segment query (`0x8006d980`, `weapon_aim.cpp`
  `vista_segment_query`, seeded with the vista's room, Duke ignored). A ray
  that meets the world at the eye itself means the eye is in the solid. While
  any ray meets the world, candidates forward along the view and down are
  tried nearest first (64-unit steps, up to 2048 forward and 1024 down; each
  inside and clear, and reachable without passing a wall unless the eye starts
  in the solid); a spot with no clear place is kept and logged. Each
  candidate stops at its first wall: 3 to 15 ms, about 160 ms at worst, once
  per pose. Every shipped spot was checked at 21:9: PIG FACTORY's and MOLOCH's
  were moved in the data (the atrium from inside its corner, the hall under
  its roof), every other spot was clear. `DNTTK_VISTA_CLEAR=0` (developer)
  reports without moving; `=v` logs each ray; `DNTTK_VISTA_CLEARANCE` sets the
  depth.
- **4:3 pillars.** The runtime presents a frame 16:9 only while it counts the
  frame as 3D, by GTE projections (`[widescreen] gte_game_mode`: 3 vertices
  within 45 frames). The world is drawn by the host, so a view with no actor
  projected (a vista over an empty corridor, Duke left out) dropped to 4:3
  until an enemy came into view. One-player gameplay compositions now vouch
  for themselves (`psx_ws_note_gte_project(3)` at the composition entry,
  Modernized). MINER 69ER's corridor shot: 4:3 before, 16:9 now.
  `DNTTK_WS_VOUCH=0` (developer) compares.
- **Input under the page.** A capture taken while the page was up (or in the
  hand-off to the next level, or at MOLOCH's ending) kept the mouse and the
  menu keys: the page lost its cursor and arrows until Escape, a click on the
  loading screen fired a shot as the next level began, and PRESS START after
  the ending answered neither Enter nor the mouse. `pc_input.cpp`: no capture
  offer while the page is up or the level is ending (exit state 6 or more);
  a capture never outlives gameplay (game mode 1); mouse buttons are cleared
  as a level begins.
- **Sound.** DUKE HILL's lift still sounded under the page: its loop is an
  SPU voice keyed outside the game's sound list, which the list fade did not
  reach. `sound_fade.inc` also fades the voices sounding when a whole fade
  starts (their fixed volumes, scaled with the same gain; a voice the game
  reuses for another sound leaves the fade). Lab: voice 8 went from 0x1067 to
  0 over the fade with the lift running (private lever savestate).
- **Enemies.** Duke is invisible to enemies while the page is up (the game's
  timer, player `+0x89c`, as `goto quiet`): every enemy in the shot keeps
  moving (one in HOLY TERROR's library stood still: it was nearer Duke than
  the vista and was held dormant) and none attacks.
- **Boss health bar.** Found: the composition draws it at `0x80026a6c` for
  one player in levels 27-30 while the boss lives (`*(*0x800de720 + 4)`):
  its frame (the G4 at `0x800be518`) and its fill (`0x800be538`, width
  scaled by the boss's health `+0x32`), each through `0x8002bc18`. While the
  page is up each call is handed a copy of its quad with no width
  (`game_menu.cpp` `boss_bar_entry`). MOLOCH after `goto end`: gone.
- **Shots.** MINER 69ER's plank track replaced by a look down into the mine
  workings, OBEY OR DIE's alley by the night streets (both the user's own
  `vista at` lines).

## Fourth playtest (2026-12-13) and what changed

- **THE REAPER's real kill broke the frame.** Lines across the screen and 1 to
  2 game frames a second as the page opened; the log said `dma: GPU list link
  0xC035B4 is outside the allocated mod packet memory`. The third round's
  boss-bar fix handed `0x8002bc18` a copy of the bar's packet in ordinary mod
  memory; that routine links the packet itself into the ordering table
  (`0x800d27a0`, 8-byte entries, AddPrim style), so the GPU list ran into
  memory the DMA walker refuses. It also misread the packets: `0x800be518` is
  7 words (two, then a dark semi-transparent F4, corners `+0x10`..`+0x1c`),
  `0x800be538` the red G4 fill whose tag links to it. Now nothing is copied:
  under the page the bar's packets get no height in place (the bottom
  corners on the top row, whatever the rows are; the bottom kept and put back
  once the page is gone, the executable's height as the fallback after a
  load), flattened the moment the page opens, and the hook stays out of
  redraw replays (they use the captured, flattened rows). Each page logs
  `boss bar ... hidden under the page`, and any rows not the executable's.
  The player still saw the bar on WING'ED DEATH and MOLOCH with the
  intermediate fix; the lab (real kills, 180 Hz presents) never showed it,
  with either rule: the log line tells on the next playtest.
- **Teleporter pads flared as the page opened** (MOLOCH, BLOOD BATHS): the
  countdown dims every pad (`teleport_pad_usable`: exit state 2 or more),
  and the page shows them as in play, so every pad turned usable again at
  once and started the unlock flare. No unlock flare under the page.
- **The prompts wait.** CONTINUE and SAVE GAME are drawn at once; keys and
  clicks count after 0.4 s (was 2 s for both).
- **SAVE GAME over black and 4:3.** It left the vista, let the countdown run
  into the statistics mode (game mode 2, no 3D, so the presenter went 4:3)
  and opened the page there; canceling stayed 4:3. Now SAVE GAME opens over
  the live vista, the exit still held (game mode 1), with Escape back to the
  statistics. The save carries Duke as he was (his own god flag, no
  invisibility: put back until the framework has written it); loading it
  resumes the held countdown, which opens the page again.
- **Shots.** HOG HEAVEN's town spot (wall tops never drawn, as FAMILY
  JEWELS' once) replaced by the user's courtyard line; FAMILY JEWELS' two
  tilted 12 degrees down.
- **The level-end lab** (`recomp/tools/local/level_end_lab.py`): each level
  in its own private offscreen game, ended as a player ends it (`goto end`
  and a walk with use into the exit; the bosses shot dead, WING'ED DEATH
  from the air), then checks the page: open, aspect against play, the vista
  drawn, prompts, god and invisibility, 60 updates a second, no pad flares,
  the boss bar, and with `--save` SAVE GAME over the vista, Escape back, a
  save to slot 1, its load reopening the page with Duke's own god flag, then
  CONTINUE into the next level and its aspect; `dma:` and starvation lines
  in the log fail it. The page's state is in the debug port's
  `render_replay` reply as `vista_lab`.
  First full run (2026-12-13, 21:9, `--save`): 13 of 15 levels pass every
  check; MINER 69ER (its exit's own conditions) and PIG FACTORY (a portal
  barrier the receptacles' code opens) are skipped, not ended by the lab
  yet. TIME TO KILL and OBEY OR DIE open their portal through the exit
  state the receptacles' opening sets.

## Fifth playtest (2026-12-13) and what changed

- **The boss bar** is confirmed gone on all three bosses (real kills).
- **BLOOD BATHS' pads** went dark as the level ended, the one Duke stepped
  into included, and stayed dark behind the page: `teleport_pad_usable`
  treated every exit state from 2 on as "not usable". The pads now keep the
  look they had in play once the level ends (the exit state read as the
  play state: 1 on the portal levels, 0 elsewhere).
- **Vista mode.** The console's `vista` in play is also used to watch and
  record a scene (a jetpack ride to a spot, then `vista here`). While it is
  on nothing is drawn over the picture (the HUD, level stats, the title
  card, inventory and card overlays, the crosshair, flashes, the boss bar,
  toasts and the fps block: `host_osd_set_quiet`, bit 1 toasts and bit 2
  the fps block), the game's sounds fade out in 0.4 s (the music plays
  on) and Duke is unseen (his invisibility timer
  held; not god mode, so a save taken meanwhile carries nothing he did not
  have). `vista off` brings it all back, Duke's own invisibility as it was.
  Toasts are also hidden under the level-end page (a goto toast showed over
  BLOOD BATHS' title); its fps block stays.
- **FAMILY JEWELS' second spot** is the user's line (`13818 1454 16134 61.3
  20.2 16`).
- **The sky over FAMILY JEWELS' mountains.** From that spot, frames shortly
  after the view settles show a faint light band across one peak's slope,
  gone a second later, and a few magenta texels along the ridge; both
  identical with `DNTTK_SKY_WIDE=0` (the original sky geometry), so not the
  widescreen sky. Filed as D17CF.
- **Vista mode's silence, follow-up.** The jetpack was heard after F11
  (a fullscreen switch: focus lost and regained while Duke flew on). The
  D73 list fade reaches the sounds in the game's list and the voices
  sounding as it starts; a sound keyed later outside the list played at
  full volume. Vista mode now sets a framework voice gain instead:
  `spu_set_voice_gain(gain, ms)` in the emulated SPU scales the 24 voices'
  sum and their reverb send, never the CD input bus, gliding linearly per
  output sample (and straight to its target while no voice sounds, so a
  later sound starts silent). Host state, not in snapshots. Vista mode
  sets 0 over 400 ms and 1 over 400 ms at `vista off`; leaving play
  (`game_menu_tick` out of game mode 1) turns vista mode off and so
  restores it. The level-end page keeps the list fade (its sounds carry
  on a moment, then fade). Lab: the voice tap (`audio_wav` tap 3,
  `PSX_TRACE_HISTORY=1`) per phase on TIME TO KILL with the jetpack
  thrusting forward: rms 1645 in play, 0 for the whole of vista mode
  (flying, a capture drop and regain), 2292 after `vista off`.
- **Ending levels by hand** (DUKE HILL's lever, PIG FACTORY's wheel, button
  and portal): in GAME_MANUAL.md under goto end, and in `goto end`'s reply
  on PIG FACTORY.

## Closeout

User accepted 2026-12-14. The challenge stages get their spots in D20L1.

## D20L1: the challenge stages (2026-12-14)

Job: [D20L1](../jobs/menus-ui.md#d20l1---end-screen-vistas-for-the-challenge-stages). Done, user-accepted 2026-12-14 (every stage on the real display).

- **How a stage ends.** CHALLENGE STAGE 1-6 (levels 21-26, E1C1-E3C2) end
  at their exit pad once the enemies-left count `0x800d253c` is 0 (note 620):
  the exit call 3, state 6, then state 7 with its countdown, as HOLY
  TERROR's beam-out. So D20L's hold runs there unchanged; only its
  `challenge()` refusal is gone. At the exit the game sets the stage's bit in
  `0x800d79f7` (bit level - 21) before the hold opens, so the page reads
  COMPLETED (the original challenge screen's line), and the stage timer
  (`0x800d82e0`, decremented by `0x80025d50`.. while play runs) stands
  still through the hold (measured: 42990 for 7 s on stage 1). A stage whose
  time runs out never reaches the exit: Duke is put in class 25 and the
  REPLAY LEVEL / GIVE UP page opens over play (D42, our own page); GIVE UP's
  end code 0xfe runs the original statistics (FAILED) on black, as before.
  BEST TIME stays off for the stages, as it was.
- **Stage messages.** The stage's centered messages (KILL ALL ENEMIES AND
  ESCAPE / BEFORE TIME RUNS OUT at the start, ALL ENEMIES DESTROYED once the
  last enemy is down) are drawn in play by `0x80094cd4` (text call return
  `0x80094db8`, flags 4). The second one was still up as the page opened and
  overlapped COMPLETED. Under the page and in vista mode the call draws its
  string's empty end (`game_menu.cpp` `vista_text_entry`; `messages_hidden`
  in the `vista_lab` reply).
- **Redraw workers.** Vista mode left the stage timer (and the messages)
  over the picture: the high-refresh redraws replay the composition in forked
  workers, whose copy of the host state is from the fork. The live frame's
  `vista_picture_quiet()` (vista mode or the page) now travels in
  `RenderState` (`modern_controls.cpp`), and the timer's hook
  (`challenge_timer.inc`) and the message hook read it there too.
- **Shots.** 12 spots in `vistas.txt`, framed offscreen from 112 candidates
  (the five largest rooms per stage, four corners each), 96 variations of the
  24 best (higher, lower pitch, back, turned) and two hand rounds: the crate
  warehouse from above and among its crates (1), the lamp-lit cave hall and
  the exit pad (2), the blue and red banner courts (3), the stone well room
  and the mossy sewer maze (4), the warm and the cold crate stores (5), the
  sand arena from the west stand and across from the east stand's corner (6).
  The well room's first eye was in the solid (the guard moved it 512 forward;
  the moved pose is the data); the sewer's first spot showed the void under
  its floor and was replaced. Every spot clear at 16:9 and 21:9.
- **Lab.** `level_end_lab.py --levels challenges` ends each stage as a
  player does (`goto end open` clears the count, then the walk with use onto
  the pad) and adds a `completed` check (the bit set, the timer still);
  `every` runs the campaign and the stages. The aspect check now measures
  side bands only (CHALLENGE STAGE 6's black sky read as a letterbox), and
  `--out` takes a relative path. Runs (private offscreen games, `--save`):
  the six stages at 21:9 and at 16:9, 6 of 6 each (page, aspect, vista,
  prompts, god and invisibility, completed, 60 updates a second, pads, SAVE
  GAME over the vista, Escape, save, load reopening the page, CONTINUE to the
  campaign level after the stage); campaign sample DUKE HILL, HOLY TERROR,
  BLOOD BATHS, WING'ED DEATH at 21:9, 4 of 4. Vista mode on CHALLENGE STAGE 5
  at the stage's start: no timer, icon or message.
- **Not checked.** Vanilla offscreen (the developer `goto` is refused there,
  so the lab cannot end a stage; the hold, the hiding and the RenderState
  flag act only in Modernized); the real display; the failed stage's
  black FAILED screen. The lab's first image of the page (the fade's start,
  near black) was composed before the page opened and can still carry the
  HUD and the stage message, as it carries the HUD on every level (D20L);
  0.6 s later the page is clean on every stage.
- **Console `endlevel` (first playtest).** It wrote the level-complete end
  code directly: no exit countdown, so no vista, and on a stage no completion
  bit, so FAILED on black. In Modernized it now queues the exit call
  0x80094a38(3) on the game thread (as `goto end` for a boss level) and, on a
  stage, sets 0x800d79f7 |= 1 << (level - 21) after it, as the stage pad
  routine 0x8009501c does (exit call, then the bit). Vanilla keeps the raw end
  code. Offscreen: stage 1 and DUKE HILL both held over their vistas, the
  stage read COMPLETED, CONTINUE went on.

## Next

- Playtest on the real display: the feel of the hold, the fade, the 0.4 s input wait,
  the red title over bright and dark shots, the boss levels' shots.
- HOG HEAVEN's town spot showed a black band between the far hills and the
  roofs (not reported again).
- The automatic rule for levels without spots (custom levels, D36R).
- Music for the screen (Quake plays track 3); the level's own plays on.
