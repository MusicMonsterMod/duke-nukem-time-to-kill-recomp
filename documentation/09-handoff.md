## 2026-12-18 - D22L: scripted sequences per level (Done, user-accepted 2026-12-18)

- [D22L](../jobs/campaign-performance.md#d22l---movies-and-scripted-sequences-per-level):
  the black box over the ending's first second (the level end's fade held to
  its 1.5 s timeout over VICTRY, in the 4:3 picture under the 8:3 movie) is
  fixed: a movie's first picture ends any fade under it. From
  code, the only scenes that take Duke's camera or controls are the security
  cameras (levels 0, 5, 9), the teleport beam, the portal exit, the level
  ends and the ending movies; no level has its own movie. Level-end lab 13
  of 15 (2 and 9 lab skips with recorded exits), ending route once each with
  sound. Fixed (Modernized): E steps back from a security camera (only Space
  did); 9 of 9 cameras watch, step back and return control. User accepted. [Note 659](659-d22l-scripted-sequences.md).

## 2026-12-17 - D19AI1: SOUND TEST's other sources (Done, user-accepted 2026-12-18)

- [D19AI1](../jobs/menus-ui.md#d19ai1---sound-test-music-voice-lines-and-our-own-audio):
  OPTIONS > SOUND > SOUND TEST has six sections: LEVEL (D19AI), MUSIC (5
  tracks, loop), MOVIES (the 8 clips' sound), VOICE (396 lines by DISM file,
  the one level that plays each or NO CALLER FOUND), RECOMP (night vision,
  bio mask, piano) and OTHERS (every other level's bank, 199 sounds at TIME
  TO KILL). Tab / Shift+Tab, pad R1 / L1, a click. The level's bank plays
  through the game's call; the rest through a host voice
  (`sound_test_audio.cpp`: disc XA through the runtime's decoder at MUSIC,
  SPEECH or the movie player's level; bank ADPCM through the framework SPU
  math at the game's volume). Modernized only. Offscreen lab
  `recomp/analysis/d19ai1/`; native suite 17 of 17. 2026-12-18 playtest
  fix: the voice has its own SDL 3 stream decoded 8 s ahead, so the title's
  vista loads no longer glitch or stop a track; the list follows a bank
  change. Opened from the main menu, the page fades the title's sound out
  and back in on leaving (framework page gain in the SPU mix, its own LEVEL
  sound kept). User accepted.
  [Note 658](658-d19ai1-sound-test-sources.md).

## 2026-12-17 - D08O7: swim sound after a jetpack takeoff (Done)

- [D08O7](../jobs/traversal.md#d08o7---swim-sound-keeps-playing-after-a-jetpack-takeoff-from-the-water):
  a jetpack takeoff from the water surface (D08Q10 water start) left the
  surface swim loop (`+0x264`, sound `0x3006`) playing over land until a
  pause; the takeoff now stops it with the game's own `8006af44`, as the
  original's climb-out, wade-out, dive and ledge catch do. Modernized only.
  Lab `recomp/analysis/d08o7/` 27/27 in first and third person; native
  suites pass. User accepted.

## 2026-12-17 - D18F: the recomp's own movies and cards (Done)

- [D18F](../jobs/campaign-performance.md#d18f---recomp-owned-fmv-playback-and-replacementmod-foundation):
  Modernized plays every movie and full-screen picture on the host: the
  startup clips and the copyright card, the game over / quit-to-menu cards,
  the ending (VICTRY, KILT, CREDIT) and the movie cheat replays, the only
  four routes (a sweep of the executable and every disc sector). Own MDEC
  bitstream decoder and STR demux (`movie_codec.cpp`, `movie_str.cpp`;
  272 of 272 movie and card grabs of the original player bit-exact), native
  entries for the player, the copyright card and the card decode
  (`movie_player.cpp`), XA sound through the host mix, a presenter layer
  under the menu layer (framework `gl_draw_movie`, `cdrom_host_raw_read`,
  debug `ttk_media`; patch exported). 0 emulated MDEC decodes. Skip with
  Enter, Escape, Space, a click or the pad, one clip a press; Escape on
  PRESS START opens the main menu (12.6-14.4 s from launch with Escape pressed
  repeatedly); the card leaves after half a second. INTRO, VICTRY and KILT
  as 8:3 cinema frames fitted to the window (measured), the rest 4:3; all
  clips 24-bit, fades; one fade through black into the loading screen after
  the copyright card and every movie. Console `movies`, `movie NAME
  [shape]`, `pictures`, `picture NAME`. Replacements `media/NAME.mpg|png`
  (pl_mpeg, MIT); `DNTTK_MOVIES=original`; Vanilla unchanged. Lab
  `movie_lab.py`. Note 657. User accepted.
- Open observation (not D18F): in two sessions RSS jumped about 1.2 GB
  (malloc) at the tenth minute of the memory log while paused, and the
  first second after resuming ran at 14-17 game updates a second with one
  audio underrun. Seen once on 2026-12-16 before the movie work; short
  pauses and movie previews in the lab resumed cleanly. Owner not found;
  filed as D23BD, then canceled the same day (not reproduced; no action
  needed). `run.py --trace-allocations` catches the owner if it recurs.

## 2026-12-16 - D19AM: vistas behind the title (Done)

- [D19AM](../jobs/menus-ui.md#d19am---title-screen-vista-shots): Modernized
  replaces the attract demos with live vistas of the original demo's four
  levels (`recomp/src/ttk/title_vista.inc`): the frontend's own scene load
  reads a row of ours (the level's own files), the demo buffer is neutral,
  the scene clock is held, and the vista camera shows the level's title
  shots (`recomp/assets/atlas/title_vistas.txt`, eleven wide raised views,
  drawn through the player's FOV; console `vista title N`) 20 s each; the
  next level loads behind the spinner with the menu up. Every cut fades
  through black under the menu (framework `psx_mod_set_present_under`,
  patch exported), the title overlay holds through slow frontend ticks, the
  blocking load shows its own loading screen after a quick dip (about 0.4 s
  of black at a level change), PRESS ENTER blinks on the host clock through
  every load, and the level's sounds fade with the picture. The vistas are lit as in play (lamps, the bake,
  dynamic lights) and the title's world ticks at play's 30 a second (the
  flip's VSync stamp moved, the step kept true; same CPU as play).
  Offscreen: 384-shot burst with the title in every
  frame, all shots seen in the title, NEW GAME into normal play; Vanilla
  still plays the demos. User accepted. Note 656.

## 2026-12-16 - Closed out: D17U2, the loading logo as our own mesh

- [D17U2](../jobs/graphics.md#d17u2---the-loading-screens-logo-as-a-proper-mesh-of-our-own):
  Modernized (Polymorph) draws the loading screen's radiation logo as our own
  closed coin (888 triangles, a machined-steel skin at 64 texels across,
  192x80 64-color atlas,
  `recomp/assets/models/loading_logo/build_logo.py`) in a new presenter pass
  (`ttk_loading_logo.h`, runtime patch) at every present, turned by host
  time; the game's model draw is left out (native entry `0x80010000` on live
  frames, flag 512 for loading redraws) and notes one GTE projection to keep
  the widescreen classification. Measured: 0 stalls and even steps (before:
  58-333 ms stalls and 2/3-unit steps), loading time unchanged; Vanilla and
  Classic keep the original. Note 655. User
  accepted.

## 2026-12-16 - Closed out: D17U1, fades into and out of the loading screens

- [D17U1](../jobs/graphics.md#d17u1---fades-into-and-out-of-the-loading-screens):
  Modernized cuts into a loading screen (the intro, NEW GAME, CONTINUE,
  RESTART LEVEL) and out of one into the intro demo fade through black: the
  last picture held and faded out over 250 ms, the next screen up over 300 ms;
  the cut into a level stays; Vanilla and Classic unchanged. Framework present
  hook `psx_mod_set_present_hold` (runtime patch), a picture kept only off
  play. Measured offscreen; death RESTART LEVEL and the challenge REPLAY /
  GIVE UP not reached there. Note 654. User
  accepted.

## 2026-12-16 - Closed out: D70J, the full automap appears at once

- [D70J](../jobs/project.md#d70j---full-automap-appears-at-once): the second
  Tab's full map came 200 ms late and faded in by 250 ms (D70's wait for six
  world-free game frames). Play redraws now carry the full-map request from
  their own present and the map shows from the press: first present at 60
  and 180, the world gone under it in 2-3 presents at 180 (covered
  meanwhile, HUD included), 0 leaks walking. Note 612 (D70J). User
  accepted.

## 2026-12-16 - Closed out: D36N1 and D59B, steady jetpack arms and the native test suite

- [D36N1](../jobs/first-person.md#d36n1---jetpack-weapon-motion-and-wrist-shake):
  in jetpack flight the first-person arms take D08A53's exact pose (the wrist
  shake was the rounded live skeleton: 1.45-2.1 px rms, now 0.00) and the
  D36N weapon motion runs (look sway, inertia, climb and descent offset,
  strafe bank, a slow hover drift). Note 572 section 11. User accepted.
- [D59B](../jobs/project.md#d59b---native-test-suite-links-and-passes-again-third-round):
  all 17 native test programs link and pass (`ttk-controls-test` 181 groups),
  stubs added and expectations moved to accepted behavior; CI builds and runs
  the portable four (`recomp/tests/native/`).

## 2026-12-16 - Closed out: D18E and D17CE2, challenge stage eras and the Los Angeles skyline

- [D18E](../jobs/campaign-performance.md#d18e---challenge-stages-have-no-music):
  challenge stages 21-26 play their era's music from the start, E1C1, E1C2
  and E3C2 take the lent Los Angeles night sky, E2C1's hall and E2C2's
  towers close with the stage's own wooden ceiling, and Duke wears the era's
  costume (cowboy, knight, Roman; second bank, first person too). Roof caps
  no longer take the floor bake (the E2C2 portal-room line). `challenge_era.cpp`,
  `sky_borrow.cpp`, `near_clip.cpp`. [Note 652](652-d18e-challenge-stage-eras.md).
- [D17CE2](../jobs/graphics.md#d17ce2---a-los-angeles-city-skyline-for-the-la-stages-horizon):
  the Los Angeles levels (E1L1, E2L1, E3L1, E1C1, MOLOCH) end their night
  sky in an original city skyline band after Duke Nukem 3D's LA sky,
  quantized-photo look, with the HOLLYWOOD sign once round the horizon
  (sixteen tiles, `draw_ttk_skyline.py`, `assets/sky/la-skyline.png`); E1C2,
  E3C2 and THE REAPER keep night mountains. OPTIONS > ADVANCED > GRAPHICS >
  LA HORIZON (profile schema 89). The full map hides the horizon ring on
  every level. [Note 653](653-d17ce2-city-skyline.md).
- Python unit tests 349 OK. User accepted.

## 2026-12-15 - Closed out: D17CF, FAMILY JEWELS' mountain ridge

- [D17CF](../jobs/graphics.md#d17cf---cloud-band-and-magenta-texels-on-family-jewels-mountain-ridge):
  the fixed horizon ring (the sky's mountains) takes 4 more slots of lead
  and is painted after the cloud bands on every level with one, so the
  squashed slow band's clouds no longer show on the peaks
  (`DNTTK_SKY_RING_LEAD=0` for the game's one slot). FAMILY JEWELS' ridge
  texture reads its pure purple edge ramp with the sky's green from the
  second bank at (256, 483) (`DNTTK_SKY_RIDGE_EDGE=0` for the original).
  `near_clip.cpp`, `sky_borrow.h`. [Note 651](651-d17cf-family-jewels-ridge.md).
  Python unit tests 348 OK.
- User accepted.

## 2026-12-15 - Closed out: D17CE1, a mountain horizon for the boss skies

- [D17CE1](../jobs/graphics.md#d17ce1---a-mountain-horizon-for-the-boss-skies):
  the lent Los Angeles sky of THE REAPER and MOLOCH takes DUKE HILL's
  mountain ring (`0x612`) in the sky routine's empty fixed-ring slot, tinted
  for night by moonlit CLUTs in the second bank (x 448, y 413).
  `sky_borrow.cpp`; developer `DNTTK_BOSS_HORIZON=night|day|off`.
  [Note 398](398-d17ao1-borrowed-sky.md). Python unit tests 348 OK.
- User accepted.

## 2026-12-15 - Closed out: D26P, D63A2, D17CG

- [D26P](../jobs/menus-ui.md#d26p---dnmonsters-leaves-obey-or-dies-tanks):
  `dnmonsters` hides every enemy by the D10H3 auto-aim rule (hostile flag, not
  class 8): OBEY OR DIE's robotic turrets (622), flyers and bosses too. It no
  longer refuses levels with types past 1023 (vest pig 1044, flyer 1057).
  `cheats.inc`. Lab on 12 levels: all hidden, all back with their health.
- [D63A2](../jobs/weapons-combat.md#d63a2---rpg-flickers-in-challenge-stage-6):
  challenge stages 1-3, 5 and 6 load seven weapon meshes with untextured faces
  (CLUT `0xffff`), which drew the frame buffer (the RPG's flickering tube
  ends, the Crossbow's stripes). The D61B look pack copies the three campaign
  blocks into free VRAM on those stages. [Note 649](649-d63a2-challenge-stage-weapon-textures.md).
- [D17CG](../jobs/graphics.md#d17cg---texture-on-the-top-of-the-la-street-lamp-posts):
  the street lamp post's model has no top faces; three are added on its own
  vertices with its own textures (D66A's capped-list way). [Note 650](650-d17cg-street-lamp-top.md).
- Native test programs no longer link or pass on the committed tree (not
  built by CI); Python unit tests 348 OK.
- User accepted all three.

## 2026-12-15 - Closed out: D17CB, atlas hazard sweep finds no new case

[D17CB](../jobs/graphics.md#d17cb---atlas-sweep-for-enemies-created-early-into-a-hazard): every
scripted set piece of the 21 selectable levels (101 found by a static scan of
the overlays: `0x80091c88` starts, key panels, wake-ups) was started in an
offscreen lab at EXTENDED, D17CA keep list off, Duke past the original
radius; every room was visited too. Only the TIME TO KILL train hurt an enemy,
and D17CA already lists those spawners. Four movers pass 2700-3100 units from
dormant enemies and left them untouched. No list entry added; the user
accepted that, and the D17CA detector stays to name any case in play. Developer `goto setpiece N CLASS`
(`goto.inc`). [Note 648](648-d17cb-atlas-hazard-sweep.md).

## 2026-12-14 - Closed out: D20L1, the challenge stages end over a vista

[D20L1](../jobs/menus-ui.md#d20l1---end-screen-vistas-for-the-challenge-stages): CHALLENGE STAGE 1-6
end on D20L's level-end page over two chosen spots each (Modernized), the page
reading COMPLETED and the stage timer still. The stage's own messages and timer
are hidden under the page and in vista mode, redraw workers included (the quiet
flag travels in RenderState). A stage lost on time keeps the black FAILED
screen. Offscreen: `level_end_lab.py --levels challenges --save` 6 of 6 at 21:9
and 16:9; campaign sample 4 of 4. The console `endlevel` takes the game's own
exit in Modernized (the vista and a stage's COMPLETED follow). User accepted
after testing every stage on the real display.
[Note 645](../documentation/645-d20l-level-end-vistas.md).

## 2026-12-12 - Closed out: D71B

User accepted [D71B](../jobs/controls.md#d71b---wall-humping-smooth-slide-along-walls-eduke32-feel): Duke slides along
walls at the share of his speed that runs along them, as in Duke 3D. Done.

## 2026-12-12 - D71B: Duke slides along walls (Done, user-accepted 2026-12-12)

[D71B](../jobs/controls.md#d71b---wall-humping-smooth-slide-along-walls-eduke32-feel): moving into a wall at an angle
now slides Duke along it at the share of his speed that runs along the wall,
as Duke 3D's clipmove (Modernized). The original walk stopped dead at any
wall and the run slid on a linear ramp (25% at 45 degrees, 75% at most).
Objects, head-on presses and E-held ledge mantles keep the original answer.
[Note 644](../documentation/644-d71b-wall-slide.md).

## 2026-12-12 - Closed out: D71A; filed D71B

User accepted [D71A](../jobs/controls.md#d71a---wall-humping-grunt-louder-eduke32-level): the wall-humping grunt at
EDuke32's level. Done. Filed and researched
[D71B](../jobs/controls.md#d71b---wall-humping-smooth-slide-along-walls-eduke32-feel): moving along a wall stutters
(a refused full step once per run loop, about half speed at 20 degrees, about
30% strafing into a wall, a dead stop on one side); the target is Duke 3D's
slide at the tangent share of speed.

## 2026-12-12 - D71A: the wall-humping grunt at EDuke32's level (Done, user-accepted 2026-12-12)

[D71A](../jobs/controls.md#d71a---wall-humping-grunt-louder-eduke32-level): the grunt on a plain-wall E press
plays 6 dB louder (Modernized), the gap measured against the pistol between
ours and EDuke32's `DUKE_SEARCH`. Only that call is louder; the sound's other
uses are unchanged. [Note 643](../documentation/643-d71a-wall-grunt-level.md).

## 2026-12-12 - D49I refinement: the heard voice a moment after the shot (Done, user-accepted 2026-12-12)

[D49I](../jobs/weapons-combat.md#d49i---desert-eagle-shots-sometimes-play-a-drak-sound): an enemy's "heard you" voice now
follows the shot by 280-520 ms (Modernized), so a Drak's screech no longer
sounds like the gun. Filed [D71A](../jobs/controls.md#d71a---wall-humping-grunt-louder-eduke32-level): the wall-humping grunt louder,
about EDuke32's level.

## 2026-12-12 - Closed out: D49I

User accepted [D49I](../jobs/weapons-combat.md#d49i---desert-eagle-shots-sometimes-play-a-drak-sound): dormant enemies no longer hear
Duke's shots or call out; enemies the original has still do. Done.

## 2026-12-12 - D49I: dormant enemies do not hear Duke's shots (Done, user-accepted 2026-12-12)

[D49I](../jobs/weapons-combat.md#d49i---desert-eagle-shots-sometimes-play-a-drak-sound): the Drak sound
on some Desert Eagle shots is the enemies' "heard you" voice (`0x800a5668`,
`0x5001`), original code: a round's impact asks every enemy on the active
list whether it heard. Dormant enemies (past the original radius or over
the fighting count, D17AQ / D17BF3) heard it too, from up to 33,000 units.
The noise loop's step now passes over them (existing hooks `0x8001ca4c`,
`0x8006b270`; Modernized extended only). Enemies the original has still
call out (user choice). [Note 642](642-d49i-dormant-enemies-do-not-hear.md).

## 2026-12-12 - Closed out: D17CD

User accepted [D17CD](../jobs/graphics.md#d17cd---gold-and-guns-skylight-sky-shows-banding-room-1): GOLD AND GUNS' borrowed sky
has a cloud dome overhead (a seamless cloud texture of our own, fading into
the bands, no seam from the jetpack), and its clouds turn again. Other
machines need the rebuilt `ttk-sky.pack` with the binary.

## 2026-12-12 - D17CD: GOLD AND GUNS skylight sky without banding

[D17CD](../jobs/graphics.md#d17cd---gold-and-guns-skylight-sky-shows-banding-room-1): the
banding through the room 1 skylight was D17AO1's cloud deck (a tile mirrored
cell by cell on a flat plane). The deck is now a low cloud dome sampling a
seamless cloud texture of our own, fading in from the bands so no seam shows
from the jetpack, and the clouds turn again: the live sky
phase counter had never advanced in GOLD AND GUNS (the routine ran only in
the render workers); it now advances as the routine does.
Offscreen before/after in `research/before-after/D17CD/` (local).

## 2026-12-12 - Closed out: D57W; D17CD filed

User accepted [D57W](../jobs/lighting.md#d57w---gold-and-guns-skylight-beam-fits-its-opening-room-1) (the GOLD AND GUNS room 1 light beam fits the
skylight's opening). Filed [D17CD](../jobs/graphics.md#d17cd---gold-and-guns-skylight-sky-shows-banding-room-1): banding in the borrowed sky seen
through the same skylight; the expected fix is D61B's (the cloud deck left
out, as for the restored old west sky). Not started.

## 2026-12-12 - D57W: GOLD AND GUNS skylight beam fits its opening (Needs playtest)

[D57W](../jobs/lighting.md#d57w---gold-and-guns-skylight-beam-fits-its-opening-room-1): the pale light beam under
the room 1 skylight (the level's own prop type 574) was offset from the
shaft and too wide in z, so its light came out of the rock beside the rim on
two sides. Its top corners now sit on the shaft's rim, measured from the
room's walls at load; a model copy is drawn instead (Modernized, Polymorph).
Developer `DNTTK_BEAM_FIT=0` compares. Offscreen before/after in
`research/before-after/d57w/` (local).

## 2026-12-12 - Closed out: D44D, D49J; D17CC moved to V2

User accepted
[D44D](../jobs/weapons-combat.md#d44d---miner-69er-tremor-ends-partway-along-the-tunnel-shakes-the-secret-room)
(the MINER 69ER tremor spans the drop shaft, the tunnel to the z 2048 line
and the secret room) and
[D49J](../jobs/weapons-combat.md#d49j---flamethrower-stops-on-a-settled-landing)
(Flamethrower and Energy Weapon streams and sounds run through a settled
landing).
[D17CC](../jobs/graphics.md#d17cc---floor-blood-pops-in-and-out-while-moving) (floor
blood popping during the earthquake) stays on the board in V2; its fix is
reverted and the blood code is as before.

## 2026-12-12 - Closed out: D17BZ, D17P1, D19AN; D17CA filed

User accepted D17BZ, D17P1 and D19AN (entry below). Filed
[D17CA](../jobs/graphics.md#d17ca---extended-draw-distance-enemies-killed-before-their-scene):
at EXTENDED, enemies the original creates only near Duke exist early
(dormant, D17AQ); on TIME TO KILL two of the three pig cops behind the
subway cart are run over before Duke arrives (level 0 spawners 62-64,
room 23, from the atlas). The user's slots 6 and 7 are copied to
`research/savestates/d17ca/`. Options: a per-level spot-fix list plus a
detector that names new cases.

## 2026-12-12 - D17BZ, D17P1, D19AN: DRAW DISTANCE ORIGINAL without tears, switched in game, on DISPLAY

[D17BZ](../jobs/graphics.md#d17bz---draw-distance-original-robustness-pass-no-tears):
the sky line across the subway ceiling in the user's slot 5 save at
ORIGINAL came from the portal rectangles of distant openings falling a
pixel or two short (D17P's case); D17P's 2-pixel margin now runs at
ORIGINAL too. 88 of 120 walking frames showed it before, 0 after; the
original range is unchanged, about 3 microseconds a render.
[D17P1](../jobs/graphics.md#d17p1---draw-distance-changed-in-game-at-once): DRAW
DISTANCE is latched per camera render from the confirmed value, so it
switches in game both ways (tested at 180 Hz with `option draw_distance`).
[D19AN](../jobs/menus-ui.md#d19an---draw-distance-on-the-display-page): the row
moved to OPTIONS > DISPLAY after RENDERER, live; manual updated.

## 2026-12-12 - Closed out: D17BT1, D17BU, D41V, D57; nine jobs filed

User accepted D17BT1 (collision view), D17BU (Challenge 1 passage lintels),
D41V (lighting at DRAW DISTANCE ORIGINAL) and D57 (light emitter review).
Filed from the user's requests: D57V (sign lamps on props that do not
glow: HOG HEAVEN fabric 949/950, propane canisters 213), D49I (Desert Eagle
shots sometimes play a Drak sound), D19AI1 (sound test: music, voice lines
and our own audio), D26O (`dnunlock`), D19AN (DRAW DISTANCE on the DISPLAY
page), D17P1 (DRAW DISTANCE changed in game at once); V2: D57U (lamps for
the multiplayer levels, best as a game-wide rule by prop type) and D34D
(two-player plays as Modernized). D57R-D57T stay proposals in D57's log.

## 2026-12-12 - D57: light emitter review (Done, user-accepted 2026-12-12)

[D57](../jobs/lighting.md#d57---light-emitter-review-objects-and-items-that-should-give-light).
Survey of every level's models for things that look lit but give no light
(lab `recomp/analysis/d57/`, local), published as a private artifact with
images. Candidates: FAMILY JEWELS gems, keycards, the loose energy crystal,
energy weapon ammo, flame rounds 22/23/25/30; hidden and multiplayer levels
lack lamp lists. Proposed D57R (mission pickups glow), D57S (ammo), D57T
(flame rounds), D57U (V2 lamp scans); none filed or built.

## 2026-12-12 - D41V: lighting at DRAW DISTANCE ORIGINAL (Done, user-accepted 2026-12-12)

[D41V](../jobs/lighting.md#d41v---lighting-with-draw-distance-original).
Every lighting effect now works at DRAW DISTANCE ORIGINAL: the game's own
walk draws the world as before (range and rooms unchanged), and the lights
get their camera and rooms from it (`host_visibility.inc`
`host_vis_lights_only`; Modernized only). Settled matched shots agree with
EXTENDED (RELIT mean -2.38 against -2.37; lamp light correlation 0.97-0.99).
The OPTIONS gray-out is removed. Needs the real-display check.

## 2026-12-12 - D17BU: Challenge 1 passage lintels (Done, user-accepted 2026-12-12)

[D17BU](../jobs/graphics.md#d17bu---challenge-1-see-through-strip-over-an-area).
Room 0's two passages (x +-10240) lacked the 256 lintel between the wall's
lower edge (-2048) and their sloped ceilings (-1792): a black strip seen
looking up in first person. Closed by drawing the ceilings' front corners two
grid steps up (`stray_faces.h`, D17BV's method; moves carry their level;
developer `DNTTK_VAULT_JOIN=0`). Picture only; collision and guest RAM
unchanged; Modernized, Polymorph. Needs the real-display check.

## 2026-12-12 - D17BT1: collision view and conveyor bits (Done, user-accepted 2026-12-12)

[D17BT1](../jobs/graphics.md#d17bt1---collision-view-command-and-level-5-floor-bits).
Developer console `collision` (Modernized, Polymorph; not saved, no binding)
draws the level collision over the picture: fences where the walking rule
stops Duke, floor outlines by height, floor-flag crosses and the movement
probe's last hit (`src/ttk/collision_view.h`, `.inc`; the room walk's camera
handed to the near clip at both draw distances). Its decode equals the D17BT
reader on every level and its rule matches 89 of 90 measured walks. LEVEL 5's
floor bits `0x10`/`0x20` are a conveyor's direction (`0x08` the belt, Duke's
update `0x80041ce8`, switched by bit 31 of `0x800dd878`), measured in a lab
run. Note [617](617-d17br-level-geometry-guide.md) 1.9. Needs the
real-display check of the view.

## 2026-12-12 - Closed out: D23BA (the second search)

User accepted. Done: D23BA (note 641): the D23AW check's drawing difference
traced to the check stepping the earthquake (check fixed), fast pool rounds
blended by allocator generation (kind 27 streaks 0 -> 98% in between), and
the sweep of bosses, challenge stages and two hidden levels clean.

## 2026-12-12 - D23BA: the second search (Needs playtest)

[D23BA](../jobs/campaign-performance.md#d23ba---search-and-destroy-the-remaining-struggle-points)
(note [641](641-d23ba-second-search.md)). The D23AW check's drawing difference was the check itself: its
second run stepped the D44A earthquake (PIG FACTORY's robot turrets); the
check now holds the earthquake state and only packet placement remains.
Sprite and streak rounds counted in the redraws: kinds 20 and 35 blend; kind
27 streaks (2000 units an update) never did, refused by the 1536-unit step
gate. Pool rounds known by record and allocator generation now blend up to
8192 units (kind 27: 0 -> 98% of redraws in between). Sweep of the bosses,
challenge stages and two hidden levels: at most 57% of the budget, no slow
update, nothing cosmetic billed. Field laptop and TV PC not measured (desktop
pass by the user's choice). Needs the user's playtest at 180 Hz.

## 2026-12-11 - Closed out: D23AV-D23AZ; filed D23BA-D23BC

User accepted. Done: D23AV (casings and rocket smoke off the clock), D23AW
(view composition off the clock), D23AX (sprite rounds at 180 Hz), D23AY
(level code report) and D23AZ (review). Filed D23BA (release: the second
search and destroy pass, with the open items: the D23AW check's drawing
difference, unfilmed sprite and streak rounds, the field laptop and TV PC)
and the V2 proposals D23BB (flame sweep on the host) and D23BC (flamethrower
damage apart from its draw).

## 2026-12-11 - D23AV-D23AZ: struggle points fixed and reviewed

Casings and enemy rocket smoke run off the emulated clock (D23AV, note
[636](636-d23av-casings-and-rocket-smoke.md)); the game's view composition
runs off the clock after a write audit, with Duke's draw, the flamethrower
draw, the pool free, aim centers and the eye position still billed, and the
camera billed (D23AW, note [637](637-d23aw-view-composition-off-the-clock.md);
developer `DNTTK_VIEW_CLOCK=0`, `DNTTK_VIEW_CHECK=N`, `DNTTK_VIEW_AUDIT=N`);
sprite, streak and flame rounds blend at 180 Hz (D23AX, note
[638](638-d23ax-sprite-rounds-at-180hz.md), `DNTTK_ROUND_BLEND=0`). D23AY
(note [639](639-d23ay-miner-69er-and-obey-or-die-level-code.md)): both
levels' code is gameplay. D23AZ (note
[640](640-d23az-struggle-points-review.md)): the busiest campaign scene fell
from 875k to 523k billed cycles an update (budget 1.118M); the flamethrower
at HOG HEAVEN's wall jets is the only spot with slow updates (gameplay; V2
proposals). Framework: memory audit hook, native entry table 32 (exported
patch). Desktop only; playtest at 180 Hz open.

## 2026-12-11 - Closed out: D23AU (visual struggle points); filed D23AV-D23AZ

User accepted. Done. Follow-ups: D23AV (spent casings and rocket smoke off
the emulated clock), D23AW (view composition and camera off the clock, after
a write audit), D23AX (sprite projectiles blended at 180 Hz), D23AY (level
code in MINER 69ER and OBEY OR DIE, report) and D23AZ (closing review; further
improvements move to V2).

## 2026-12-11 - D23AU visual struggle points: survey report

[D23AU](../jobs/campaign-performance.md#d23au---search-and-destroy-visual-performance-struggle-points):
a guest-cycle call profiler (`PSX_FNTRACE_S3_CYCLE=1`) and a sweep of every
campaign level. The largest billed cosmetic cost left is the game's own view
composition (75k-530k cycles an update, 7-47% of the frame); then spent
casings, the camera update and enemy rocket smoke. Sprite projectiles step at
30 Hz in the redraws. HOG HEAVEN's wall jets are gameplay flames. A private
artifact holds the findings; follow-up jobs wait for selection. Note
[635](635-d23au-visual-struggle-points.md).

## 2026-12-11 - Closed out: D23AT (burning baskets)

User accepted. Done. D23AU carries the next leads: HOG HEAVEN's wall fire
blasts at the same spot, and other effect tables and their ticks.

## 2026-12-11 - D23AT burning baskets: the shatter and burning pieces off the emulated clock

Modernized: when an object breaks apart (HOG HEAVEN's wicker baskets,
gibbed enemies), the shatter `0x800a072c` and the burning-piece table's
tick `0x8009db98` (table `0x800df0f0`, read only by the effect list draw)
run inside `psx_cycles_free` spans. Lab (180 Hz, pipe bomb at the near
baskets): one 6-field and two 3-field updates -> none. Developer A/B
`DNTTK_SHATTER_CLOCK=0`. Needs the user's playtest at the spot. Note 634.

## 2026-12-11 - Closed out: D23AS (explosion frame drops)

User accepted. Done. Follow-ups filed: D23AT (burning barrels slow the game)
and D23AU (game-wide search for visual performance struggle points).

## 2026-12-11 - D23AS explosion frame drops: cosmetic debris off the emulated clock

Modernized: the explosion debris, gib and body-part particles (creator call
sites `0x8006d678`, `0x8006d814`, `0x8009be24`, `0x8009d8c4`, `0x8009e880`,
`0x8009ed74`) run their original physics outside the emulated clock: an
exact port of the walk `0x8008ee34` with `psx_cycles_free` spans. The
particle, decal, bullet-hole and effect-list draws do the same. Redraws blend
particle positions and angles at 180 Hz. Gameplay particles stay billed.
Lab (HOG HEAVEN case, 180 Hz): slow updates 45-60 -> 4 of 1030; an exactness
check of 564 walks found no game state difference. One 5-6 field update
remains at the blast instant (kills and damage line of sight, gameplay). The
framework's native entry table holds 16. Note 633.

## 2026-12-11 - Closed out: D31 (README concept 11)

User accepted. Done. The README is rewritten on GitHub's standard light page:
"The story so far", new captures from the current build (RELIT lava pit,
first and third person, the four outfits as headshots), an animated strip of
the project's original ammo and item art, the Vanilla/Modernized table and an
optional LTO+PGO build section. Banner D: Duke firing in the LA street at
night, lettered in the level-title style (TTK Big Italic, Gold, Console steel,
Stats beige). README images may show the game's lettering as composed
images; extracted asset files and the official logo stay out, and
`scripts/ci/check_repo.py` limits `.github/readme/` to small web images.

## 2026-12-10 - Closed out: D08A59 (thrown rounds tumble)

User accepted. Done. Modernized pipe bombs, Dynamite and the Holy Hand Grenade tumble end over end along the throw; pipe bombs and Dynamite come to rest lying at their own heading on the floor's slope, the grenade rights itself and rocks to rest upright. Presentation only (the draw's matrix copy), floor guard, blended at high refresh. Vanilla unchanged. [Note 632](632-d08a59-thrown-tumble.md).

## 2026-12-10 - D08A59 thrown pipe bombs and Dynamite tumble; grenade wobble proposal (Needs playtest)

Modernized: thrown rounds keep angles 0,0,0 from the first tick (measured), so pipe bombs and Dynamite flew and lay along the world z axis whatever the throw's direction. At the projectile draw's transform load (`0x800292a0` from `0x80031900`), before the frame replay records it, `thrown_tumble.inc` poses the draw's matrix copy: turned to the throw's heading, tumbling end over end (9-32 degrees a frame from the throw speed), slower with a heading turn and a little roll on each bounce, laid level onto the nearest face and the floor's slope at rest. The grenade tumbles end over end too (revision after playtest: the first version only wobbled), keeps spinning through big hops, rights itself once the hops are small and rocks to rest upright (`DNTTK_THROWN_WOBBLE=0` drops the rock). A floor guard (D41S floor grid) keeps every corner no deeper than the native pose. Redraws blend the posed matrices; the newest frame's ship in the render state. Developer `DNTTK_THROWN_TUMBLE=0`, trace `DNTTK_TUMBLE_TRACE`. Vanilla unchanged. Lab `recomp/analysis/d08a59/`; [note 632](632-d08a59-thrown-tumble.md). Not run: a sloped floor, gamepad, the player's frame rate.

## 2026-12-10 - Closed out: D08A58 (quick throws); D08A59 filed

User accepted. Done. Modernized throws start their native clip at the late wind-up, taps play the overarm clip 41 (release 269-318 ms, about 375 units up instead of the underhand clip's knee height), a tap's charge is lifted to 280, 6 from the detonator draws a new pipe bomb, one press sets off every bomb, and thrown objects are interpolated at high refresh. Vanilla unchanged. [Note 631](631-d08a58-quick-throws.md). Backlog: D08A59, thrown pipe bombs and Dynamite tumble and land at natural angles.

## 2026-12-10 - D08A58 quick throws, a pipe bomb from the detonator, smooth thrown objects (Needs playtest)

Modernized: pipe bomb, grenade and Dynamite throws start their native throw clips (41/42/43) at the late wind-up frame (`throw_feel.inc`, from the upper-track runner hook), so a tap releases in about 0.34 s (Original 1.2 s; Duke 3D 0.41 s, measured live in the EDuke32 lab); a tap's charge is lifted to 280 so it lands about three Duke heights out, holds still reach full distance. 6 from the detonator with bombs left draws a new pipe bomb (`shortcuts.inc`, the original's `+0x228` 0x10 draw-a-bomb bit); one detonator press sets off every live bomb (the original's staggered chain). Thrown objects are interpolated at high refresh: rounds drawn by the projectile loop are keyed by their pool record (`frame_replay.cpp`), before they fell under Duke's key and stepped at 30 Hz. Developer: `DNTTK_THROW_FEEL=original`, `DNTTK_THROW_LEAD`, `DNTTK_THROW_TAP`, traces `DNTTK_THROW_TRACE`, `DNTTK_XF_TRACE`. Vanilla unchanged. Lab `recomp/analysis/d08a58/`; [note 631](631-d08a58-quick-throws.md). Not run: gamepad, jetpack throw.

## 2026-12-10 - Closed out: D36T (legs in a pipe bomb throw)

User accepted. Done. Ground first-person legs take the computed hip clearance (85-unit margin, the standing framing at the look limit), so the pipe bomb throw no longer shows open thigh tops looking down. `first_person_legs_matrix`; developer tuning `DNTTK_FP_GROUND_LEG_MARGIN`.

## 2026-12-10 - D19AK / D19AL: NEW GAME, SELECT AN EPISODE, MULTIPLAYER (Done, user-accepted)

Modernized title list: NEW GAME opens SELECT AN EPISODE (THE OLD WEST, MEDIEVAL, ANCIENT ROME, all open; each starts at its present-day level 0, 5 or 9), then CHOOSE DIFFICULTY LEVEL, whose Escape returns to the episode list. MULTIPLAYER opens a MULTIPLAYER page with one mode, TWO PLAYER, which opens TWO PLAYER OPTIONS (Escape comes back). Both new pages are ours (`game_menu.cpp`, `Page::Episode`, `Page::Multi`); the design came from a private mock-up drawn with the game's own glyphs. Vanilla unchanged. Offscreen labs `recomp/analysis/d19ak/lab.py` and `mouse.py`: levels 0, 5 and 9 started, keys and mouse paths, Vanilla title; [note 150](150-d19j-title-menu.md) section D19AK / D19AL.

## 2026-12-10 - Closed out: D19AI (SOUND TEST)

User accepted. Done. The SOUND TEST page (OPTIONS > SOUND) lists the loaded bank's sounds and plays them through the game's own sound call; [note 630](630-d19ai-sound-test.md).

## 2026-12-10 - D19AI SOUND TEST built (Needs playtest)

OPTIONS > SOUND > SOUND TEST (Modernized, the approved design): every sound of the loaded bank, read from the live table `0x800c39c4` and the bank load's SPU sample addresses `0x800da730` (length and loop from the samples), played through the game's own `0x8006bbd8` and stopped by handle with `0x8006af44` only while the handle's object still holds that id. Space / Enter / click play, V stop, S or a column click sort, Left / Right a group, Page Up / Down, Home / End; the pad's Circle sorts. Offscreen labs pass on the pause and title menus (keys, mouse, a loop stopped by V and by leaving); listening is the playtest. [Note 630](630-d19ai-sound-test.md).

## 2026-12-10 - Closed out: D17BT (level collision walls)

User accepted. Done. Report job, no gameplay change: walls are cell edges the segment trace `0x80060980` cannot enter; `recomp/tools/local/level_trace.py` equals the game's code on 42,000 of 42,000 segments and every predicted wall stopped Duke in game (note 617 1.9). Floor bits `0x10`/`0x20` (LEVEL 5) moved to the new backlog job D17BT1.

## 2026-12-10 - D17BT level collision walls decoded

Report job, no gameplay change. Walls in `LEVELxx.COL` are not stored: the segment trace `0x80060980` makes a wall of any cell edge the line cannot enter at its height (no cell, a floor above it, a ceiling below it). `recomp/tools/local/level_trace.py` decodes it and agrees with the game's own code on 42,000 of 42,000 random segments on 14 levels; in game every edge the rule calls a wall stopped Duke (56 of 56; the walking probe needs 880 headroom and steps at most 256). Floor bit `0x02` is a trigger floor read by level overlays; `0x10`/`0x20` remain unknown. Original defect documented: on levels 0, 7, 8 and 11 the last ceiling slope's Z is overwritten in play. Note 617 (1.9, 2.8, Part 5).

## 2026-12-10 - Closed out: D19Z12 (the game over screen is our page)

User accepted. Done. Modernized: the game over screen that MAIN MENU and QUIT TO MENU pass through is our own page (`Page::GameOver`, opened at the mode 3 handler's flip, the original's wait, prompt and pad read held off): the dart shows, CONTINUE lights blue under it, and Enter or a click on it continues at once. The screen draws into one never-cleared buffer, so the art under the prompt is kept and loaded back before the prompt each image. No dart over movies in mode 3 (a click skips). Vanilla unchanged. New `AGENTS.md` rule: menu changes make the screen one of our pages, never patches of the original's drawing or pad read.

## 2026-12-10 - D19Z12 the cursor on the game over screen (Needs playtest)

Revision 3: the screen draws into one never-cleared buffer, so the art under the prompt is kept when the page opens and loaded back before the prompt each image (the Cross no longer lands on the Enter key after a device switch). Revision 2: the game over screen is our own page (`Page::GameOver` in `game_menu.cpp`, opened at the mode 3 handler's flip like the statistics page): CONTINUE is drawn by us, blue under the dart, and Enter or a click on it continues; the original's prompt and pad read are held off. New `AGENTS.md` rule: menu changes make the screen one of our pages. Revision 1 (kept for the mode 3 movie replay): the game over screen (mode 3, the artwork with CONTINUE) that the pause list's MAIN MENU and the death list's QUIT TO MENU pass through shows the dart, and a left click is Enter, as on PRESS START (`input_pad()` in `pc_input.cpp`). While an MDEC movie decodes in mode 3 no dart shows and a click still skips, as over the intro. The campaign ending (VICTRY, KILT, CREDIT) plays from the statistics exit in mode 2 and returns to the title; it never enters mode 3, and shows no dart. Offscreen `recomp/analysis/d19z-mouse/t18.py` / `t19.py`: dart exact on the game over art, a click reached PRESS START; no dart over the ending; D19Z5 `t13.py` and Vanilla `t12.py` pass. `ttk-input-test` links again (stubs for D71 / D61). The death list route was not reached offscreen (no way to kill Duke in that lab); by code it ends on the same mode 3 screen. Vanilla unchanged.

## 2026-12-10 - Closed out: D08Z12 (steroid bunny hop keeps its pace)

User accepted. Done. Modernized, modern landing. With steroids running, the held last frame of each running jump dropped Duke's time step to the plain global step (`0x8005a3e8` ignores the rate `+0xb0`), so the end of every flight ran at 98 units an update instead of 147. `landing.inc` `steroid_air_time` scales the held step in flight by the rate at the existing `0x8003ebf4` entry hook. Steroid hop chain 63.7 -> 71.4 units a field (steroid run 72.4); no steroids, jetpack, `landing original` and Vanilla unchanged.

# Next-session handoff


## 2026-12-09 - Closed out: D08Z15 (bunny hop in shallow water)

User accepted. Done. Modernized, MANUAL jump, SWIMMING MODERN. The D08Z11 held-Space re-jump returned in any grounded water, so each landing in shallow water waited out the run continuation 78 (0.3 s). `landing.inc` `landing_rejump` now bails only when SWIMMING MODERN does not own the water, as the D08Z3 landing recovery does. LEVEL00 room 22 water: 18-19 fields from touch-down to takeoff -> 2-3, as on dry ground; taps and SWIMMING ORIGINAL unchanged.

## 2026-12-09 - Closed out: D53I (security monitors flicker)

User accepted. Done. Modernized, Polymorph. The Duke 3D TVs' bezels flickered between live frames and redraws: D17BX's prop translucent depth took the TV's glow ring (a second-bank host copy) and its test-only mode dropped the second-bank flag, so the ring sampled retail VRAM. `near_clip.cpp`: D17BX skips borrowed (second-bank) meshes, and depth mode and bank are independent. Offscreen at AUTO/60/ORIGINAL steady (13,000 changing TV pixels per present before, 47 after). `ttk-near-test` updated.

## 2026-12-09 - Closed out: D71 (wall humping)

User accepted. Done. Modernized: E where nothing can be used keeps the weapon up and Duke moving, as in Duke 3D; against a plain wall in front, the grunt `0x200c` once per press. A fresh E on the ground asks the game's finder, every placed object near Duke (all collision boxes, ladder panels included, from the complete room lists; fail safe) and rays along his heading first (`recomp/src/ttk/wall_press.inc`); objects, ledges, ladders, poles, wall tops and doors keep the old E path, and held E rechecks so a run-up grab or a ledge still climbs. On/off sweep of levels 0 and 1: 458 armed trials with identical grabs, uses and mantles once repeated; levels 2-13 not swept. `atlas.Game` now ends the game's process group on close. D53I (security monitors flicker) filed.

## 2026-12-09 - Closed out: D08Z14 (Duke stays put on the spot; the wedged flight freed)

Jumping on the spot stepped Duke about 60 units back per jump (takeoff crouch 96 and landing pose 105, the clips' own root step, also in Vanilla), and each crouch about 13 (176, 110 going down). Modernized clears their horizontal step at the ground dispatcher `0x80048410` before the handlers' root-step routine `0x80052fb8` applies it (`landing.inc`; LANDING MODERN for 96/105/106, CROUCH MODERN for 176 on dry ground; `DNTTK_JUMP_STEADY=off` for A/B). Lab `recomp/analysis/d08z14/` (drift.py, still.py): 0 drift for every on-the-spot case; directional and running jumps, D08Z11 held re-jumps and Vanilla unchanged. Wedged under the street car (UI slot 12, private copy `research/savestates/d08z14/`): the flight sweep finds the car as a ceiling every update and never the floor, so the airborne state never ends (Vanilla too); `flight_unwedge.inc` places a still, falling Duke overlapping a solid object beside it (`DNTTK_UNWEDGE=off` for A/B), freed in 8 updates in the lab. How he got in is not reproduced (D08Z13's blocked-takeoff paths never ran that session). User accepted.

## 2026-12-09 - Closed out: D08Z13 (mantles on E only; the jump from contact)

Walking into a climbable object while attacking no longer mantles: held fire is Cross, which the walk obstacle action `0x80051cf0` climbs on, so a Cross that E did not ask for meets a weapon-owned upper pose lent for that call only (`sidearm_mantle.inc`); kicks and shots go on. Jumping while pressed against something used the high standing jump 97 with the standing jump's slow drift; where the walking jump reaches the top (448 or less) the blocked takeoff becomes the original walking jump 98, held off the face until the feet clear (`terrain.inc`), and taller obstacles go on at the walking jump's speed. Lab on the user's slot 12 copy (`research/savestates/d08z13/`), the LEVEL00 bed and a LEVEL 2 rock ledge; open-ground, walking-approach, neutral and running jumps unchanged; Vanilla unchanged. User accepted.

## 2026-12-09 - Closed out: D35I6 (wall climb legs) and D35I7 (arms in the fall off a wall)

User accepted both. D35I6: looking down on a wall climb, only a thin sliver of the knees shows at the bottom edge, and the feet stay planted on the wall: the hips move back by the smallest clearance setback and each knee is re-solved on its own bend plane with the native lengths (two-bone IK in the draw; ankles and toes native; `DNTTK_FP_WALL_LEGS=rigid` for A/B). D35I7: after a drop off a wall the empty arms hung at the bottom of the view and the cowboy's open sleeve tops showed; the empty-arm lowering now keeps both shoulders 160 units below the picture (`DNTTK_FP_ARM_SHOULDER_MARGIN`), 0 extra when already clear. Both walls (MINER 69ER cowboy, RESISTANCE IS FEUDAL medieval); ladders, armed views and Vanilla unchanged.

## 2026-12-09 - Closed out: D08A57 (the Boot's footprint) and D72 (no Ctrl+C disc reinsert)

User accepted both. D08A57: in Modernized the Boot shows an original footprint in the style of the Duke 3D decal (print 2N, light gray with soft mottling, chosen over eight rounds of a private review page) and keeps its count of 1. D72: the framework's Ctrl+C disc reinsert is gone; crouching with Ctrl and C no longer cuts the music (confirmed in play).

## 2026-12-08 - D72 no Ctrl+C disc reinsert; D08A57 the Boot in the ammo box (Needs playtest)

D72: the framework's Ctrl+C debug shortcut forced a disc reinsert; Ctrl and C are both crouch, so holding both cut the music in play. The keyboard branch is removed from `main.cpp` (patch exported and verified against a clean pinned worktree); the F1 runtime menu's disc items and the disc-swap path keep the reinsert routine; D68's console Ctrl+C is unchanged. D08A57: in Modernized the Boot (slot 0) shows its own icon in the ammo box instead of the Gatling belt (an original footprint in the style of the Duke 3D decal, light gray with soft mottling, chosen on a private review page); the count stays 1 as in the original. Vanilla unchanged. Offscreen lab `recomp/analysis/d08a57/lab.py` in BORDERLESS, HIDDEN and FULL. Also filed with research: D19Z12 (no cursor on the game over screen reached from the pause MAIN MENU), D19AK (NEW GAME and SELECT AN EPISODE), D19AL (MULTIPLAYER).

## 2026-12-08 - D26D level codes in campaign order (Done, user-accepted)

Levels follow the campaign's play order from the game's own next-level routine (`0x80027fc0`, ported exactly behind SHA-256 guards), shown as Duke 3D style episodes (the user's choice from a design canvas of five layouts): E1L1 TIME TO KILL to E3L5 MOLOCH, each episode ending on its boss, challenge stages E1C1-E3C2. `level` takes the codes only (`level e1l4`, `level e1c1`); `goto` takes the game's internal index only (`goto 3`, `goto 3 room 12`), with `goto list` the index grid by era; hidden levels open only with `level force #N`. `levels`, the savestate panel and the lamp listing show the codes. New cheat `dnscotty###` (Duke 3D's level warp: `dnscotty103` is E1L3, 06/07 the challenge stages; works on the death scene, silent on a bad number). Offscreen: every code arrived in Modernized, five forms in Vanilla. Earlier reports re-mapped (D22C, D23C, D23D, D08T2). [Note 628](628-d26d-level-numbering.md).

## 2026-12-08 - Accepted: D35I5 (off a climb without the wait)

User accepted. Done. Modernized with LADDER CLIMBING MODERN: the bottom step-offs (poles, chains, ladders, walls) are entered at the drop onto the feet and hand control back as soon as the feet are down, and the ladder and wall top exits pull straight up and over without the long hang: 24-30 fields to control, where the original took 64-100. The skipped root motion is given so Duke ends where the original puts him; a direction held walks straight on. Letting go, CLASSIC and Vanilla unchanged. `climb_exit.inc`, note 627. Not reproduced live: the pole and chain top exit 196 (needs a spot whose top leads onto a floor). Also: the `ttk-controls-test` harness links again (its `input_take_cheat` stub predated D26N).
## 2026-12-08 - Closed out: D26N (a pasted setup runs every line)

The later lines of a multi-line console paste go through the D26M chain queue, so a paste that starts with `level N` runs the rest once the level has loaded instead of dropping them when the travel closes the console. Cheat codes (`dnitems`, `dnkroz` and the rest) work as console commands in Modernized; Vanilla says they are Modernized only. Framework `main.cpp` (patch exported, a pristine pinned checkout plus the patch matched all 106 files) and `pc_input.cpp`. Lab: `recomp/analysis/d26n/repro.py`. User accepted. See [jobs/menus-ui.md](../jobs/menus-ui.md#d26n---a-multi-line-paste-stops-after-level-n).

## 2026-12-08 - Accepted: D08A56 (an opened reader stays done); the use in flight (D08Q12-D08Q15) moves to V2

User accepted. Done. Modernized: an item lock that is already open and whose item is used up refuses a further use with the original's own refusal (Duke stows and redraws), found from the game's state, not a level table; RESISTANCE IS FEUDAL's reader by the wheel (room 17) no longer replays the insert or closes the door and platforms it opened. A use in flight (D08Q12, D08Q13) is back to the original, E does nothing while flying, after quick on-off presses at TIME TO KILL's electricity toggle in flight left the room 82 doors part way; the user chose to revisit it after release, so D08Q12-D08Q15 are V2 (code in commit 9bb9aff). `goto X Y Z air` stays as a test tool. Backlog filed: D26N (a multi-line console paste stops after `level N`).

## 2026-12-07 - Accepted: D35I3 (climb straight from the catch) and D35I4 (pole and chain climb at ladder pace)

User accepted. Done. Modernized, LADDER CLIMBING MODERN: climbing walls, poles and chains climb straight from the catch as ladders do: the catch's thud stays and the first climb step comes 6-20 fields later (was 53-90); wall catches hand over to the wall idle with its placement step spread over 3 updates, pole and chain catches start the hang-climb lifted to where the original climb starts, floor mounts step straight on (`climb_catch.inc`, note 623). Poles and chains climb at ladder pace (about 730 units/s, was 640) with an authored hand-over-hand climb, the feet pinching the pole (style A, `ttk_pole_climb.py`, host clip 73, `pole_climb_pose.inc`, note 624). The native controls suite links and passes again (D36P stubs, two pre-D36S checks updated). Found: the original step-off at a pole's bottom takes about 1.5 s. Classic and Vanilla unchanged.

## 2026-12-06 - Accepted: D35I2 (the new wall climb) and D36S (first person through a wall's corner catch)

User accepted. Done. Modernized: every climbable wall climbs with one new climb: up and down in a wide X at ladder pace (the ladder's rhythm, a wide grip, knees out with the shins pushing in), sideways with the swing shimmy, the pose driven by distance moved so the hands hold the frame at any pace (`ttk_wall_climb.py`, host clips 71/72 in `ttk-anim.pack`, `wall_climb_pose.inc`). First person holds through a corner catch (wall coverage 197-211) and the corner hang hands over to the climb; firing leaves the gun arm to the aim; the native queries run from the rest hold. Note 232. Follow-up: D35I3 (climb straight from the catch). Vanilla unchanged.

## 2026-12-06 - Accepted: D36Q (the time slip on every level end)

User accepted. Done. Modernized: every level end shears a held picture into bands that slide apart, tinted time-travel blue, then black and the statistics (about 0.9 s); teleporter exits flare first; the kind is read from the game's own exit, never per level (note 622, AGENTS.md). If Duke is mid-line the level stays live until he finishes (up to 4 s), Duke able to look and shoot with his feet planted. New framework present shear with hold (exported). The slip is silent until the sound test page (D19AI; leading contender 0x7005). Follow-ups: D36R, D61Y; backlog filed in the session: D57Q, D08Q12, D08Z12, D08A55, D36S, D17BW.

## 2026-12-06 - D36Q the time slip on every level end (Needs playtest)

Modernized: every level end shears the picture into bands that slide apart, tinted time-travel blue, collapsing to black, then the statistics fade up (about 0.9 s). Teleporter exits flare blue-white first; area exits slip at once; the kind comes from the game's own exit, never a level table (note 622, AGENTS.md). New framework present shear (exported, applies to the clean pin). Lab: FAMILY JEWELS, MINER 69ER, BLOOD BATHS' pad, also at AUTO. It replaces the first build's dip to black. Vanilla unchanged.

## 2026-12-06 - D36Q level ends without a teleporter: dip to black (Needs playtest)

Modernized: an area exit (FAMILY JEWELS room 27, MINER 69ER room 50, the other trigger-room and object exits, a boss kill off a pad) dips to black (350 ms), holds a short black beat and fades the statistics up (300 ms); teleporter exits keep D36P's white. The kind comes from the game's own exit (Duke's departure beam), never a level table: the level-end standard, note 622 (also in AGENTS.md). Lab: FAMILY JEWELS and MINER 69ER dip, BLOOD BATHS' pad exit unchanged. Owned exit framework for custom levels filed as D36R (backlog). Vanilla unchanged.

## 2026-12-06 - Accepted: D36P (teleporters and level exits)

User accepted. Done. One short teleport for every trigger, exit option 2 (flash, short white hold, statistics), portal exits in first person; pads owned through their palettes, the chosen look the disc's light spilling onto the frame and floor (a ring lying on the pad, drawn just after the pad's own faces) under a wide halo. Note 620. Follow-ups: D43A, and the backlog filed in the session (D20M, D17BU, D57P, D71).

## 2026-12-05 - Accepted: D22H8 (HOG HEAVEN atomic health moved to the jetpack ledge)

User accepted. Done. The level file rests room 1's atomic health (row 417) on the lava pit floor, inside the lava's damage volume and beyond any live reach (the 600-high pickup box never clears the lava; a jetpack hover dies). Modernized moves it onto the hidden jetpack ledge of the same room, (-31744, 3503, -59200), through `pickup_nudge.inc` (D08A41's placed-item move, now with an optional height offset). Vanilla unchanged.

## 2026-12-05 - Accepted: D56B (power-up coins give light)

User accepted. Done. Note 619.

## 2026-12-05 - D56B power-up coins give light (Needs playtest)

Coins 1047/1045/1046 (kind 1 objects; one 34-vertex model each, halo = faces on vertices 18-33). `prop_light_powerup` in `prop_lights.cpp` (shape + the level model table), the D56 pickup light (`pickup_kind_ok`), the D57N billboard tinted; `near_clip.cpp` skips the ring faces; `lamp coins` rides in RenderState. Lab `recomp/analysis/d56b/` (sess.py + do, scene.py, row.py, cost.py). Note 619. Follow-up: a rim face blinked unglowed (the glow's painter slot was the coin's center); the glow now takes the slot just nearer than the coin. Offscreen repro needs RATE=auto and the slow step (lab `off.sh`, `sheet.py`). Next: the user's look, RELIT and ENHANCED.

## 2026-12-05 - Accepted: D56A (flyer fireballs give light)

User accepted. Done. Note 618.

## 2026-12-05 - D56A flyer fireballs give light (Needs playtest)

The red flyers (type 44) launch projectile type 19 (fireball, pool flag 1, a bolt like the Necro's blast). `shot_lights[]` entry 19 in `dynamic_lights.inc`: orange flight light (3000), launch flash and burst. Test with the level's own flyers (GOLD AND GUNS `goto 3 room 16`); `spawn enemy 44` stays inert. Lab `recomp/analysis/d56a/` (sess.py + do). Note 618. Next: the user's look in GOLD AND GUNS (cavern), RELIT and ENHANCED.

## 2026-12-05 - Accepted: D17BR (level geometry guide)

User accepted. Note 617; read it before any level geometry change. The `.COL` level collision format is still unknown (not kept in RAM as loaded).

## 2026-12-05 - D17BR level geometry guide (Needs review)

Note 617: the reference for level geometry work (format, conventions, a 16-step checklist and per-level statistics), from `recomp/tools/local/level_geometry_survey.py` over the atlas dumps (`research/atlas/raw/`) and the disc's `LEVELxx.BIN`. Output goes to `research/level-geometry/` (local). Open: the `.COL` collision format and the other unknowns in Part 5. Next: the user's review.

## 2026-12-05 - Accepted: D17BS (LEVEL 6 stray fin removed)

User accepted. Note 616.

## 2026-12-05 - D17BS LEVEL 6 stray fin removed (Needs playtest)

The fin in the user's UI slot 9 (LEVEL 6, the channel past the start) is D17AS's stray authored triangle (record `0x8018dd5c`, mesh `0x8018dad0`, texture entry 415), identified again from the user's view by projecting the room meshes with the game's camera matrix. It closes nothing and has no collision. `stray_faces.h` recognizes it by level, texture entry and grid shape; the Polymorph world pass and the live-shadow mesh leave it out; guest RAM untouched. Modernized only; developer `DNTTK_STRAY_FIN=0`. Note 616. Next: the user's look in UI slot 9, from the water and from above it.

## 2026-12-05 - Accepted: D17BQ (LEVEL 10 hall roof on the grid)

User accepted. Note 615. Level geometry work follows the grid rule in AGENTS.md; D17BR (guide) is backlog.

## 2026-12-05 - D17BQ hall roof rebuilt on the grid (Needs playtest)

LEVEL 10's hall (room 7, the user's UI slot 12): the gable roof's ridge sat half a cell off the 9-cell room's center (4 cells one side, 5 the other), and the short side's eave stopped 512 above its wall, leaving a strip open to the sky over void. Rebuilt on the game's grid as a flat crown one cell wide with 4 cells each side at the original pitch, both eaves on the wall tops (40 tiles in the game's world format, copied texture entries and painted colors, Polymorph host path, Modernized, LEVEL 10 only). Sky pixels in the strip 2930 -> 0, 0 in 40 presents at 180 Hz; levels 9 and 3 caps unchanged; Vanilla no scan. New rule: level geometry stays on the game's grid and conventions (AGENTS.md); filed D17BR, the level geometry guide. Developer `DNTTK_ROOF_RESHAPE=0`. Note 615. Next: the user's look in UI slot 12; D17BR (guide) is backlog.

## 2026-12-05 - Accepted: D70I (automap level name at the message size)

User accepted. The full map's level name matches the top message (note 612).

## 2026-12-05 - D70I automap level name at the message size (Needs playtest)

The full map's level name is drawn at the top message's letter height (1.5x at
1080, was 3.4x); runtime patch exported. Note 612.

## 2026-12-05 - Accepted: D70H (idle automap Duke holds his size)

User accepted. The idle breathing no longer swells the map Duke (note 612).

## 2026-12-05 - D70H idle automap Duke holds his size (Needs playtest)

The idle breathing swelled the map Duke by about a pixel (D70F counted it as
height); height now counts past a 64-unit band. Note 612.

## 2026-12-05 - Accepted: D70G (automap Duke lit by the game's light)

User accepted. The map Duke darkens with the game's light on him (note 612).

## 2026-12-05 - D70G automap Duke lit by the game's light (Needs playtest)

The map Duke darkens with the game's own light on him (`player+0x1b`, as his
model), eased like EDuke32's shade; darkening only, both map modes. Framework
shader change exported to the runtime patch. Note 612, D70G section.

## 2026-12-05 - Accepted: D70F (automap Duke sized by height)

User accepted. Crouched, jumping and jetpack sizes follow EDuke32's rule; the
legs hold still off the ground (note 612).

## 2026-12-05 - D70F automap Duke sized by height (Needs playtest)

EDuke32's map sizes the player by his eye over the floor; the automap Duke
now does too: crouched 0.71, a jump up to 1.70, the jetpack up to the cap
(2.25 at the default zoom); off the ground his legs hold still. Note 612,
D70F section.

## 2026-12-05 - Accepted: D70E (follow-mode mouse turn at display rate)

User accepted. The free map turns with the mouse at the display rate (note 612).

## 2026-12-05 - D70E follow-mode mouse turn at display rate (Needs playtest)

The free map (follow mode) now turns with the mouse motion delivered since
the last event pump, as the camera does; no held presents at 180 Hz (was two
of three). New steer word `mousems=N` for real 1 kHz motion. Note 612.

## 2026-12-05 - Accepted: D70D (automap Duke always faces up)

User accepted. Duke's sprite on the automap is drawn unturned, as EDuke32
draws the viewed player; only the map turns with the view (note 612).

## 2026-12-05 - D70D automap Duke always faces up (Needs playtest)

Duke's sprite on the automap is drawn unturned, as EDuke32 draws the viewed
player (`daang = 0`); only the map turns with the view. Before, the sprite
followed his body's late turn after each view turn. Note 612, D70D section.

## 2026-12-05 - Closed out: D70C (automap story follows Duke in flight)

User accepted. In the air the level map's story is the floor of the built
map under Duke (a raised floor at once, a lower one after a whole story's
drop), held over gaps and handed back to the game's support on landing; the
cut never sits under his feet. A jetpack flight into a raised tunnel shows
its floor before landing; jumps and stairs are unchanged (note 612).

## 2026-12-05 - Closed out: D70B (pre-rendered automap Duke, every costume)

User accepted. The automap's Duke is a 90s-style pre-render of his own model
in every costume (modern, Old West, medieval, Roman, the hidden Commando),
chosen by level; note 614 is the locked method and the recipe for new
characters. Filed with it: D70C (the map's story follows Duke in flight).

## 2026-12-05 - D70B every costume on the automap (Needs playtest)

All five Duke costumes (modern, Old West, medieval, Roman, the hidden
Commando) are pre-rendered by the accepted method and chosen by level (table
matched on the disc). Note 614 specifies the method as the recipe for new
characters; `tools/local/render_automap_duke.py --assets` regenerates
everything.

## 2026-12-05 - D70B pre-rendered Duke on the automap (Needs playtest)

The automap's Duke is now a 90s-style pre-render of his own model (concept 1
with the soft halo): four walk frames from `tools/local/render_automap_duke.py`
(Blender), drawn 1.35x the old stand-in's size. Note 612, D70B section.
Waits on the user's look in game; costumes later.

## 2026-12-05 - Closed out: D19AJ (arrow navigation at EDuke32 speed)

User accepted. Menu arrows step at the system key repeat as in EDuke32, the
D-pad at EDuke32's 500 / 60 ms, title steps at once, and every step plays the
original's thud as its own stacked host voice (note 613).

## 2026-12-05 - D19AJ arrow navigation at EDuke32 speed (Needs playtest)

Menu arrows now step as EDuke32's do: a held arrow key steps on every system
key repeat (500 ms, then 33 a second on the desktop) instead of 350 ms then
10 a second; the D-pad uses EDuke32's 500 ms / 60 ms; title steps act at once
instead of on the 10 Hz frontend tick. Each step's move sound is the
original's thud as a host voice started at that moment (learned from a silent
call of the game's own, decoded from SPU RAM with the framework SPU's math,
up to 8 stacked as EDuke32's KICK_HIT). Lab side by side with EDuke32 (same
X key events): 3 s hold 84 steps and voices (was 10), every tap one step and
one voice, title and pause; the voice matches a guest-played thud (0.997+
correlation, same peak). Note 613. Waits on the user's comparison with
EDuke32.

## 2026-12-04 - Closed out: D19Z10 (silent mouse hover in the menus)

User accepted. Mouse hover no longer plays the menu move sound (keys, pad,
clicks, sliders and back keep theirs). The robustness pass also silenced the
attract demo's walk/run click behind the title and LOAD GAME (D27A's presync
now covers the demo) and keeps the press that leaves PRESS START from
confirming 1 PLAYER on the new main menu. `game_menu` json: `menu_sounds`,
`start_exit_drops`; `run_click` json: `demo_syncs`.

## 2026-12-04 - Closed out: D70A (automap follow mode)

User accepted. F with a map up toggles EDuke32's follow mode (FOLLOW MODE ON /
OFF): the free map moves and turns from Duke's input while he stands still.

## 2026-12-04 - D70A automap follow mode (Needs playtest)

F with a map up toggles EDuke32's scroll mode (FOLLOW MODE ON / FOLLOW MODE
OFF): the movement, turn keys, mouse and sticks move and turn the map while
Duke and the camera hold still and his sprite is hidden; Escape ends it, Tab
keeps it. Offscreen checks and a `ttk-input-test` group pass (note 612,
D70A section). Waits on the user's side-by-side play with EDuke32.

## 2026-12-04 - Closed out: D19Z11 (gamepad prompts name the pad)

User accepted. After a pad press the death line reads PRESS START TO OPEN MENU
(every pad type; back to the USE key after a key or mouse input), and Start on
the death scene opens the death list instead of the pause list (the press is
kept from the original until let go). The grab, push/pull and climb-down hints
name the pad's buttons, and the gamepad KEY BINDINGS wait line names Backspace
only after a key press. Keyboard unchanged; Vanilla unaffected. Emulated Xbox
pad offscreen: every step as intended. Details in
[jobs/menus-ui.md](../jobs/menus-ui.md#d19z11---gamepad-prompts-name-the-pad-not-the-keyboard).

## 2026-12-04 - Closed out: D19Z9 (gamepad Start closes the pause menu)

User accepted. Start on the pause list resumes from any row (it was a confirm, and the held
press re-paused the game at the next poll, so the list only blinked). Pad
buttons held when our pages hand the pad back stay released to the game until
let go, as the keyboard's are. Emulated Xbox pad offscreen: old build stayed
paused 3 of 3, fixed build resumed 3 of 3. Details in
[jobs/menus-ui.md](../jobs/menus-ui.md#d19z9---gamepad-start-closes-the-pause-menu).

## 2026-12-04 - Closed out: D70 (level map on Tab)

User accepted: the automap is complete and fully playable, with Polymorph and Classic (note 612). After the first play the full map's brief flashes of the 3D view were fixed: ordering slot 0 keeps only HUD-page packets in the full map (near geometry and effects went there too), cross-thread time stamps are compared signed, the map waits for world-free pictures when it opens (and the presenter covers any that still show the world), and the closing fade covers the picture; 0 leaks in 4860 full-map presents at 180 Hz. Framework patch re-exported (presenter check and the `DNTTK_AUTOMAP_PROBE` diagnostic). Filed with it: D70A (follow mode), D70B (pre-rendered Duke sprite), D17BQ (slot-12 room sky gap and lopsided geometry), D56B (power-ups give light, halo review), D19Z9 (gamepad Start closes the pause menu), D19Z10 (silent mouse hover in menus), D22H8 (HOG HEAVEN atomic health under the lava).

## 2026-12-04 - D70 level map on Tab (Needs playtest)

Tab opens a Duke Nukem 3D style level map (Modernized): lines over the view with Duke's top-down sprite at the center, then the full map with the floors in their own textures while play goes on (the world is not drawn under it; the status bar stays), then off; Escape closes a map and the next Tab reopens it; Minus / Equals zoom. Research, design and evidence in note 612. `automap_build.cpp` builds floors and Duke 3D lines from each level's room meshes at its start (nothing per level stored); `automap.cpp` tracks explored rooms (EDuke32's rule; saves keep them in the slot sidecar), `dnshowmap`, and the full map's frame that keeps only the HUD bucket at the status bar's link-up `0x8001fc44`; framework `gl_draw_automap` draws it at the display rate (180 Hz real display: 181 map presents a second; the full map halves GPU load). No new entry hooks, no codegen change. Next: the user's play on the real display.

## 2026-12-04 - Closed out: D22H7 (crystals in any order)

User accepted after play in TIME TO KILL, OBEY OR DIE and PIG FACTORY (note 611). Any crystal goes into any holder in any order and the portal opens on any full arrangement. `recomp/game.local.toml` gained the entry hook `0x80092DFC`: regenerate on other machines before building (codegen hash unchanged, savestates load).

## 2026-12-04 - D22H7 crystals in any order (Needs playtest)

Every crystal holder and receptacle in TIME TO KILL, OBEY OR DIE and PIG FACTORY is the executable's generic holder (`0x80092e98`), whose type names the one crystal it takes; each overlay's exit test wants one arrangement. `crystal_order.inc` (Modernized) retypes an empty holder at the press to take the crystal Duke uses (hand, else the holder's own, else red, green, blue; mission Enter chooses), runs the game's own `0x80094a38(2)` once every exit holder holds a different crystal (PIG FACTORY: with slot 7 set), and gives TIME TO KILL's lines by the filled count (entry hook `0x80092dfc`, codegen hash unchanged). Lab by play (note 611): every arrangement in all three levels, both views, pads to the next level with overlays equal to the disc, take-out closes and put-back reopens, savestates mid-use, Vanilla refuses; 611 of 613 checks. Next: the user's play on the real display.

## 2026-12-04 - Closed out: D22H6 (Valve Room Key case)

User accepted (note 610). Standing Duke takes the key once the case is open, the closed case blocks it, and the door meets the case.

## 2026-12-04 - D22H6 PIG FACTORY Valve Room Key case (Needs playtest)

Walking into the Valve Room Key missed and a crouch could take it through the closed case door. Cause (note 610): the original standing step stops Duke's center 320 off the key against the case (touch reach 256), the Modernized crouch walk gets 181 off, and the touch test never checks the door. `pickup_nudge.inc` moves the door's hinge 55 onto the case (it floated off it when closed), slides the key 90 toward the case's front once the door opens (kept deep while closed: spinning, it showed through the closed door in UI slot 7), and at the dispatcher entry `0x80081a48` swaps the key for an ignored stand-in while the door's `+0x35` is 0. Lab: standing and crouched pickups in first and third person with the case open, none with it closed; Vanilla unchanged. Next: the user's play on the real display.

## 2026-12-03 - Closed out: D22H5 (atrium grate passage and shaft wall)

User accepted (note 609). The grate's opening is no longer capped; the secret room's shaft wall is drawn.

## 2026-12-03 - D22H5 PIG FACTORY atrium grate and shaft wall (Needs playtest)

The atrium ceiling grate looked intact after it was shot. Cause (note 609): the D66C roof-gap filler had capped the grate's opening (room 24, under the secret room 48) with double-sided copies of the ceiling tile, hiding the original grate before the shot and the opening after it. Gaps whose rim is an edge of another room's face are now passages and are never capped (`sky_borrow.cpp`); room 26's barn roof stays capped. The secret room's shaft lacks its x 52224 wall in the level data (the floor gap); `near_clip.cpp` draws it from the piece's own corners (level 9 only, `DNTTK_PIT_WALL=0`). Next: the user's check on the real display.

## 2026-12-03 - Closed out: D22H4 (ladder grab warp to the top)

User accepted (note 608). A lifted D08X ladder catch keeps the original placement; no top exit from below the bottom rung.

## 2026-12-03 - D22H4 ladder grab warp to the top (Needs playtest)

A ladder grab could put Duke straight at the top (PIG FACTORY UI slot 6, OBEY OR DIE). Cause (note 608): the D08X reach retry (`ledge_reach.inc`) caught a low ladder with Duke lifted and wrote him back to his takeoff height, discarding the original catch placement (`0x80055040`); with his hands below the bottom rung the original up test (`0x8007d65c`) reads "no ladder above" as the top and plays 190. A lifted catch in mode 3 now keeps the original placement measured from the real height; ledge catches unchanged. Lab: 24 grabs MODERN and CLASSIC, no warp; native controls suite and unit tests pass. Next: the user's check on the real display.

## 2026-12-03 - Closed out: D19Z8 (the menus at the display rate)

User accepted after playing every menu page on the desktop's real display (note 607). With OpenGL and replay presentation the menu pages are a layer laid over every present, with cached per-row variants; hover and key moves reach the screen on the next present.

## 2026-12-03 - D19Z8 the menus at the display rate (Needs playtest)

Our menu pages now leave the guest picture with OpenGL and replay presentation. Their packets are captured out of ordering-table slot 0 (`0x800d27a0`) into an RGBA atlas, and the renderer lays them over every present as the primitive shader would draw them (`gl_draw_menu_layer`, framework patch; note 607). Cached per-row variants put a hovered row or a key move on screen on the next present. Same-frame look matches the baked pages (pause 40 pixels differ by more than 8). Title hover reaches the screen in 4-8 ms against the game's own 125-227 ms draw, at 6-7 us a present and no measurable GPU cost. The software renderer, FRAME RATE 60 and Vanilla keep the pages in the picture. After the user's first check, extended to DIFFICULTY, TWO PLAYER and LOAD / SAVE (their thumbnail overlay follows the variant on screen; slot pictures cached per save): about 5-8 ms there too. Next: the user's check on the desktop at 180 Hz.

## 2026-12-03 - Closed out: D41AE (the software renderer no longer crashes as play begins)

User accepted (note 606): level 0 switched from Polymorph to software and back during play on the real display, no issue. The lamp bake stays loaded under software (about 60 MB per level) so renderer switches need no reload.

## 2026-12-03 - D41AE the software renderer no longer crashes as play begins (Needs playtest)

The software renderer crashed as play began because `gpu.c` sent the host light uploads to the OpenGL renderer whatever the backend, and `bk_take` (the D41M lightmap upload) called unloaded GL functions. Framework patch: `host_light_backend()` in `gpu.c` gates the live lights, lamp levels and shadow uploads, and both `bk_take` definitions return without a context (`s_raster_ok`). Offscreen: software and OpenGL, Modernized and Vanilla reach level 0 and level 1 play (note 606). CI test `test_host_light_backend.py`. Next: the user's check on the real display with `presentation.renderer` = software.

## 2026-12-03 - Closed out: D19Z6 (the Time to Kill cursor wherever a cursor shows)

User accepted (note 605). Filed D41AE, urgent: with the software renderer the game crashes (SIGSEGV) as play begins, a null GL function in `bk_take` from `gl_set_lights` (`ttk::lights_upload` from the host visibility walk). Next session: D41AE.

## 2026-12-03 - D19Z6 the Time to Kill cursor wherever a cursor shows (Needs playtest)

In Modernized with the window focused, the system cursor never shows (note 605's table): the dart on our pages, PRESS ENTER, the backtick console (drawn over it) and uncaptured play; nothing on level loading screens (mode 1, play phase `0x800ce1b0` not 2), in captured play, over the intro or on the F7 / settings / rewind pages. `pc_input.cpp` `cursor_show`; framework patch: the dart after the console in both present paths. Offscreen OpenGL 18/18; Xvfb with real capture passes. Found, not changed: the software renderer crashes as play begins (`gl_set_lights`). Next: the user's check on the real display.

## 2026-12-03 - Closed out: D19Z7 (the menu cursor at the display rate)

User accepted after playing it on the desktop's real display (note 604). The dart draws the newest queued mouse motion on every present; hover and clicks keep their event sample.

## 2026-12-03 - D19Z7 the menu cursor at the display rate (Needs playtest)

The dart now draws the newest queued mouse motion on every present instead of the per-field event sample (`pc_input.cpp`, note 604): under real pointer motion it moves on every present (title 110-120/s, pause 147/s under Xvfb; before, 24-26/s). Hover, clicks and drags keep their event sample. No guest, framework or GPU change. D19Z3's checks pass; Vanilla unchanged. Next: the user's check on the desktop at 180 Hz.

## 2026-12-03 - Closed out: D22H2 (PIG FACTORY and OBEY OR DIE gates)

User accepted (note 603). `recomp/game.local.toml` gained the entry hook `0x8005B85C`: regenerate on other machines before building (codegen hash unchanged, savestates load). Filed: D22H3-D22H7, D19Z6, D19Z7.

## 2026-12-03 - Closed out: D22H1 (DUKE HILL vault papers)

User accepted after the real-display playtest (note 602). Open from D22H: D22H2.

## 2026-12-03 - D22H1 DUKE HILL vault papers (Needs playtest)

The vault takes the papers and opens; the mission list now ticks all three as USED (an item cleared during a use counts, not only the held one; `mission_used_rules.h`, `shortcuts.inc`; note 602). Native 172 PASS; private copy of UI slot 10 first and third person; D22H chain levels 1 and 6 (key and jewel wheel unchanged). Next: the user plays the vault on the real display.

## 2026-12-03 - Closed out: D22H (progression items and objectives)

User accepted (note 601, matrix note 330 row note 14). Open follow-ups: D22H1 (DUKE HILL paper device), D22H2 (PIG FACTORY Valve Room Key path and portal, OBEY OR DIE warehouse lock).

## 2026-12-03 - D22H progression items and objectives (Needs playtest)

Offscreen lab, no game change (note 601; matrix note 330 row note 14). No key or item cheat: every named mission item obtained by play mechanics except PIG FACTORY's Valve Room Key (the TIME TO KILL and RESISTANCE IS FEUDAL keys are dropped by enemies that flee); every lock took its item and fired its targets; exits fired by play after the progression and handed off correctly in 11 non-boss levels, first and third person (portal levels via the type 179 pad; GOLD AND GUNS' three switches; DUKE HILL's lift). Follow-ups: D22H1 (DUKE HILL paper device), D22H2 (PIG FACTORY Valve Room Key path and portal, OBEY OR DIE warehouse lock). Host: NVIDIA user driver 580.196.07 installed 2026-12-03 01:03, kernel module still 580.178.04, reboot pending. Next: the user reviews note 601.

## 2026-12-02 - Filed D70 (level map on Tab, backlog)

Research first (D61 atlas data, room-over-room layers, reveal state, `dnshowmap`), then a design artifact for approval. Not started.

## 2026-12-02 - Closed out: D22F (level load and handoff sweep)

User accepted (note 600, matrix note 330). Backlog filed from the review: D20L (level-end screen over the level), D19AI (sound test page, design artifact first), D36P (first-person time-machine exit).

## 2026-12-02 - D22F level load and handoff sweep (Needs playtest)

Offscreen, no game change (note 600; matrix note 330 row note 13). All 15 campaign levels load from a new game and from level select, first and third person, overlays equal to the disc, Modernized movement working; `endlevel` hands off to the game's own next level 14 of 14 (decoded from `0x80027fc0`), level 29 to the title; challenge detours 6 of 6; real exits fired and correct in levels 2, 6, 7, 8, 10, 11 and 12, the other five gated on objectives (D22H/D22O). Next: the user reviews the report.

## 2026-12-02 - Closed out: D19Z5 (no cursor over the intro)

User accepted. Modernized shows no system cursor and no dart over the boot screen, the intro movies and the title's loading splash; a click still skips as Enter; PRESS ENTER and the menus keep the dart (note 599).

## 2026-12-02 - D19Z5 no cursor over the intro and splash screens (Needs playtest)

Modernized hides both cursors over the boot screen, the intro movies and the title's loading splash; a left click still skips as Enter, and PRESS ENTER and the menus keep the dart (`pc_input.cpp`, note 599). Offscreen: 15 shots with the pointer moving show no cursor, six clicks reach PRESS ENTER, the dart there is exact; D19Z3's checks 11/11; Vanilla unchanged. Next: the real-display playtest.

## 2026-12-02 - Closed out: D19Z3 (the menu cursor installed)

User accepted after playing it on the TV PC (KDE Wayland at 145 %, borderless fullscreen). The Modernized menus draw the font dart over the picture (OpenGL and software renderers) and hide the system cursor meanwhile (note 598). Follow-up D19Z5 (backlog): no cursor over the intro and splash screens; PRESS START keeps it. A build copied to another machine needs its changed `build-local` packs too: with only the binary, the TV PC's older font pack was rejected and the OSD fell back to the framework font.

## 2026-12-02 - D19Z3 the menu cursor installed (Needs playtest)

The Modernized menus draw the approved font dart (note 597) over the picture through the host overlay, in menu texels (presented picture height / 240, nearest), hotspot texel centered on the pointer, in both the OpenGL and software present paths (note 598). Hover over any D19Z hotspot of our pages, press while the left button is held; it appears with D19Z's arming rule, hides after a key or pad press, while KEY BINDINGS waits and in play. `pc_input.cpp` hides the system cursor exactly while a pointer menu is up and restores it on capture, focus loss, the console and uncaptured gameplay. Vanilla unchanged. Offscreen screenshots match the art texel for texel at 16:9 and 21:9 and on the software renderer. Next: the user's real-display playtest (feel at 180 Hz, fullscreen, resizing) and the TV PC's scaled Wayland session.

## 2026-12-02 - Closed out: D19Z2 (the menu cursor: the font dart in Stats red)

User accepted the font dart in Stats red (note 597): an upright notched pointer drawn in TTK Big Italic's style (the font's outline, shading and texture by index, the picker's navy drop shadow), 11x15 texels on the menu grid (picture height / 240), hotspot (0, 0), normal / hover / press. Tracked in `recomp/assets/ui/cursor/` (PNGs and `cursor.json` with the spec and index grids), drawn by `recomp/tools/local/draw_menu_cursors.py --assets`, kept equal by `test_ui_art.py`. Design only: the game still shows the system cursor; D19Z3 installs it, likely through the host overlay that draws the crosshair.

## 2026-12-02 - D19Z2 menu cursor candidates (In progress)

Design only, no runtime change (note 597). Cursors are drawn on the 320x240 menu grid (texel = picture height / 240) by `recomp/tools/local/draw_menu_cursors.py` in the D19F prompt icons' style, using existing ramps only. Candidates: gold arrow (recommended, 9x13, hotspot at the tip, lit-gold hover, darker press), compact gold arrow, steel arrow, notched dart, and a pointing glove with a drag fist. The crosshair-as-pointer (EDuke32's CROSSHAIR tile, centered, 1.75 s fade) is documented as a study and not taken. A private review page lets each be used live over real captures and D19Z hotspots, with 1:1 sizes. Next: the user's pick, then export to `recomp/assets/ui/cursor/` and D19Z3.

## 2026-12-02 - Closed out: D19AG (gamepad bindings in KEY BINDINGS)

User accepted: KEY BINDINGS shows the keyboard and one gamepad icon in the connected pad's look (original PlayStation pad, Xbox pad, Switch Pro variant); the device used last is picked, CHANGE or the mouse switches, CONFIRM or a click opens the list. The gamepad list rebinds every button action with the connected pad's own glyphs (the disc's symbols, A / B / X / Y, or the Switch Pro's printed letters by position), sticks shown but fixed, swap on conflict, Start cancels, DEFAULT restores the D09 map; one map for every pad (profile schema 88 `pad_bindings`, `DNTTK_PAD_BINDINGS`), and Switch Pro pads get their letters in the menu prompts too. The icons answer the mouse as the other values do (note 596).

## 2026-12-02 - D19AG gamepad bindings in KEY BINDINGS (Needs playtest)

KEY BINDINGS covers the gamepad (note 596): the row shows the keyboard and one gamepad icon in the connected pad's look (original PlayStation pad, Xbox pad, or the Switch Pro variant), the device used last is picked, CHANGE switches, CONFIRM or a click opens the list. The gamepad list has every action with the connected pad's own glyphs (the disc's symbols on PlayStation, A / B / X / Y on Xbox, the Switch Pro's printed letters by position), sticks shown but fixed, swap on conflict, Start cancels, DEFAULT restores the D09 map; one map for every pad, profile schema 88 `pad_bindings`, `DNTTK_PAD_BINDINGS`. `controller_frame()` now reads the map, presses acting as their keys do. Switch Pro pads also get their letters in the menu prompts. Offscreen with emulated Xbox, DualSense and Switch Pro pads: binding, swap, cancel, fixed rows, DEFAULT and the side file checked; text audit clean for the new strings; 312 unit tests and the native input test pass. Needs the real display and real pads.

## 2026-12-02 - Closed out: D19AF (wider inline menu sliders)

User accepted: on SOUND, CONTROLS and DISPLAY an inline slider's value comes first, right-aligned in a slot sized per page to the widest value its sliders show, and the bar runs from just after it to the rows' right edge: about 190 px at 1024 wide, from about 100. Every slider takes one row like the other rows (the original's tall disc took two), so SOUND and CONTROLS fit without a scroll bar; FIELD OF VIEW and CAMERA DISTANCE keep their wide bar on the line under the label, in two rows. Art, thickness, keys and wheel unchanged; Vanilla untouched. Putting those two inline as well was tried and reverted (CAMERA DISTANCE's ORIGINAL left both bars about 120 px).

## 2026-12-02 - Closed out: D69 (US English everywhere)

User accepted: the project's text is in US English (note 595), 3133 words in 444 files and 83 framework patch lines, with kept names (`DNTTK_JEWEL_COLOURS` and others, the `lamp colour` alias, file names) listed as rename candidates. `scripts/ci/check_spelling.py`, run by `check_repo.py` and CI, now rejects British spellings in prose, comments and strings (exceptions in `scripts/ci/spelling-allow.txt`); AGENTS.md and the skills state the rule.

## 2026-12-02 - D69 US English spelling sweep (Needs playtest)

All project text in US English (note 595): 3133 British spellings in 444 tracked files and 83 lines of the framework patch (`colour`, `centre`, `behaviour`, `cancelled`, `armour`, `grey` and the `-ise` forms, among others) now read color, center, behavior, canceled, armor, gray, -ize. Wording only: identifiers, environment variables (`DNTTK_JEWEL_COLOURS` and others), file names, data keys and the `lamp colour` alias are unchanged and listed as rename candidates. No menu row changed (D19AE had already fixed `COLOURED`); console replies now say Traveling to, unrecognized and color, checked live offscreen. Unit tests, all native tests with the owned EXE, check_jobs and check_repo pass; the exported framework patch reproduces the working tree on a clean pinned checkout.

## 2026-12-02 - Closed out: D19AE (menu text that fits and reads whole)

User accepted: 59 Modernized menu entries reworded (note 594) so every label, value, description and KEY BINDINGS hint draws whole and reads plainly; cut RESOLUTION / DRAW DISTANCE descriptions and the off-screen FREE LOOK hint fixed; FPS is PERFORMANCE STATS, FIRST-PERSON FOV FIELD OF VIEW, VSYNC VERTICAL SYNC. No behavior change. A test-only text audit (`DNTTK_MENU_TEXT_AUDIT`) measures menu strings in the game font.

## 2026-12-02 - D19AE menu text that fits and reads whole (Needs playtest)

Every Modernized settings and KEY BINDINGS string was measured in the menu font on the 512 x 240 guest screen (a test-only audit, `DNTTK_MENU_TEXT_AUDIT`; note 594) and 59 entries reworded: RESOLUTION and DRAW DISTANCE (NEXT LAUNCH) descriptions had lost their last line, FREE LOOK's hint was wider than the screen (cut at 4:3), and abbreviations went (FPS is PERFORMANCE STATS, FIRST-PERSON FOV FIELD OF VIEW, VSYNC VERTICAL SYNC, TTK ORIGINAL, P1 / P2). Keys, saved values and console names unchanged; manual updated. Final audit and before/after offscreen shots show all text whole at 16:9 and 4:3. Needs the user's wording review; PREVIOUS MISSION ITEM / ORIGINAL STRAFE RIGHT labels are tight but whole (kept).

## 2026-12-02 - Closed out: D19Z (the mouse in the Modernized menus)

User accepted: every Modernized menu page works with the mouse alone (hover after real travel, click on release, slider and scroll drags, clickable prompts, right click Back, DELETE on used slots, KEY BINDINGS cancel by click, click through the intro and PRESS START). The wheel only scrolls lists that have a scroll bar. Settings sliders line up with the rows; FOV and CAMERA DISTANCE have wide bars on their own line; the settings scroll bar reaches the list's end; slider caps are joined to the bar. Also: GAMEPLAY > EARTHQUAKES reworded; D69 (US English sweep) and D19AE (menu text that fits) filed as backlog. D19Z1 / D19Z3 (Back icon, custom cursor) remain.

## 2026-12-01 - D19Z mouse in the Modernized menus (Needs playtest)

Every Modernized menu page works with the mouse alone (note 593): pages record their rows, values, sliders, scroll bars and prompts as they draw; the pointer maps through the presented picture's 4:3 menu area. Hover selects after real travel (keys and pads take it back), a click acts on release over the same target (settings rows take their next value, prompts do their key), sliders and scroll thumbs drag, right click is Back, DELETE on used LOAD / SAVE slots, a CANCEL click during KEY BINDINGS capture, a click is Enter on the intro and PRESS START. Offscreen mouse-only routes passed through every title, pause, death, load / save and statistics page at 16:9 and 21:9; Vanilla unchanged. Needs a real-display playtest (feel, fullscreen, the TV PC's scaled Wayland).

## 2026-12-01 - Closed out: D19AD (GAME SPEED out of Modernized)

User accepted: no GAME SPEED row in the Modernized menus, Modernized held at 50 through the original's apply call, Vanilla's slider and the card's value unchanged.

## 2026-12-01 - D19AD GAME SPEED out of Modernized (Needs playtest)

GAME SPEED (original GAME SETTINGS) only scales animation rates: Duke 3900 / 4600 / 5300 at 0 / 50 / 100, enemies 5350 + 14 (speed - 50), doubled on difficulty 3. Vanilla measured: Duke runs about a third further at 100, barely less at 0. Modernized movement has its own pace, so the row did nothing visible there. Now: no row in the Modernized ADVANCED page; Modernized holds 50 through the original's `0x80089920(50)` whenever the setting or Duke's base differs; the memory card keeps its own value for Vanilla. Checked offscreen.

## 2026-12-01 - Closed out: D19B (menu response); filed D19AD

User accepted: menus highly responsive; settings section headings in Stats beige, descriptions in Menu silver, page titles kept gold. Filed D19AD: GAME SPEED only scales animation rates (about 13-15%) and does not suit Modernized; to be taken out of the Modernized menus and held at 50 there.

## 2026-12-01 - D19B menu response (Needs playtest)

Our menu pages measured per route (note 592): title taps about 100-110 ms press to screen at 120-180, pause about 80-90 ms, set by the guest's own image pace (10 Hz title tick, 30 Hz paused tick). Fixed: held repeat now 100 ms per step and one row per picture (was 67-100 ms, and some title pictures skipped a row), the controller D-pad repeats (it gave one step), and a title tap is no longer lost while the frontend reopens its main menu at an attract-demo scene change. Diagnostics `render_replay` -> `plugin.frontend.latency`, `DNTTK_MENU_TRACE`. Not seen on the real display. Proposed follow-ups: paused loop ticking every field while our pages are up, and a title menu layer redrawn at the present rate.

## 2026-12-01 - Closed out: D26M (console chains, straight exit)

User accepted after a playtest: a pasted `goto 9 room 25; spawn enemy 57 x3; spawn enemy 95 x2` chain ran through the level travel, and `exit` ended the game at once.

## 2026-12-01 - Closed out: D19F1 and D19F2

User accepted after a real-display playtest: the prompts switched live between the keyboard and a PlayStation 5 pad; silver headings, scroll bar and the new sliders with the radiation-disc knob approved. The Xbox set was tested only with an emulated pad: D19F3 (backlog) checks it on a real Xbox controller before release.

## 2026-12-01 - D19F1 and D19F2 (Needs playtest)

D19F1: Modernized menu prompts follow the device used last, the PC keys, a PlayStation pad's disc buttons or a new original Xbox set, switching at once; PRESS ENTER on the keyboard; OPTIONS > CONTROLS > PROMPT ICONS AUTOMATIC (default), KEYBOARD, PLAYSTATION, XBOX (schema 87). Tested with emulated Xbox 360 and DualSense pads (`recomp/tools/local/virtual_pad.py`). D19F2: silver section headings, KEY BINDINGS second on CONTROLS, WALL BACKFLIP worded for slopes and objects, new sliders at the lettering's density and a scroll bar with the arrow keys. [Note 591](591-d19f1-d19f2-device-prompts-and-menu-polish.md). 300 tests OK. Remaining: the user's look on the real display and a real Xbox pad.

## 2026-12-01 - Closed out: D19F (PC prompt icons)

User accepted after a real-display playtest of the title, LOAD GAME, OPTIONS, DISPLAY and in-game menus. Follow-ups: D19F1 (live keyboard / PlayStation / Xbox prompts) and D19F2 (menu polish from the same playtest).

## 2026-12-01 - D19F PC prompt icons in the menus (Needs playtest)

Modernized menu prompts show the PC keys: Up/Down SELECT, Left/Right CHANGE, Enter CONFIRM, Escape CANCEL/RETURN/RESUME, V DEFAULT, C for Circle, on the original pages (the helper `0x8008411c`, through the existing text hook) and ours alike. The art is the user-approved original set (variant A, 24 icons including F11) in `recomp/assets/ui/prompts/`, compiled into `src/ttk/prompt_icons.inc`; each button's packet is retargeted to a cell in an empty HUD-sheet block (rows 54-69, x 995-1019; palette 1008,213), loaded in front of it every frame. OPTIONS > CONTROLS > PROMPT ICONS (KEYBOARD / PLAYSTATION; schema 86, `run.py --prompt-icons`). No regeneration; savestates unaffected. Offscreen lab: title, OPTIONS, SOUND, CONTROLS, difficulty, pause and briefing show the keys; PLAYSTATION and Vanilla show the PS1 buttons; the block reads zero in play without the icons. 298 tests OK. [Note 590](590-d19f-pc-prompt-icons.md). Remaining: real-display check at 180 Hz and the user's look.

## 2026-12-01 - Board: Post-release (V2) table

The horde jobs (D17BF8, D17BF8D2-J) and the hidden-level jobs (D61C-X) are now **V2**, held for the version after the first release in the board's [Post-release (V2)](../MODERNIZATION_JOBS.md#post-release-v2) table; kept, not canceled. They are not release prerequisites. See [jobs/log-2026-12.md](../jobs/log-2026-12.md).

## 2026-12-01 - Closed out: D49H (Laser Gatling auto aim, revive draw, head shots)

User accepted. Three Modernized fixes from the level 9 horde room playtest. AUTO AIM aimed sleeping stand-ins (present at every empty spawn point, not only in horde mode) about 900 units over their bodies, so near ones drew bolts into the ceiling: a stand-in is now aimed at its own aim center, its wall rule uses the body size, and an auto aimed round wakes it at the shot. After a death and a dnkroz revive Duke could be left in no list the object pass draws, so his muzzle (where every round starts) and his gun stayed at the death point: he is now linked back into his room's actor list when that happens (cause of the detached entry not reproduced; developer `DNTTK_DUKE_LINK_TRACE=1`). An enemy already under the crosshair keeps the crosshair's point instead of its body center, so head shots land (measured about four times a body hit's damage). Holy Terror's final room was not separately tested. [Work log](../jobs/weapons-combat.md#d49h---laser-gatling-auto-aim-sends-bolts-off-target).

## 2026-12-01 - Closed out: D17BF8A, D17BF8B, D17BF8C, D17BF8D1 (horde foundations)

User accepted: a horde of 100 played in level 9 with 6 fighting, and the 4:3 picture is gone after the redraw stream fix (`RW_OUT_WORDS` 1M -> 4M words). Foundational work for the version after the first release: near clip topology cache, exact native actor renderer, Doom sight, the far tier and second cast list, the fight's cost measured (about 140,000 emulated cycles per fighting enemy per update at CPU SPEED 150%) and the exact class 6 controller shell. CPU SPEED stays 150% with exact cycle billing (user decision). Continues in D17BF8H (`horde on` without a reload), D17BF8I (a cheaper crowd on the host) and D17BF8J (6-8 fighting at 30). Horde commands (by index): `horde on`, `goto 1`, `goto 9 room 25`, `spawn enemy 57 100`, `fighters 6`. Notes [586](586-d17bf8a-crowd-draw-design.md), [588](588-d17bf8b-far-tier.md), [589](589-d17bf8c-horde-brain.md).

## 2026-12-01 - D17BF8A horde 4:3 picture: redraw stream overflow fixed (Done)

A horde in view made the 180 Hz redraws overflow their 1,048,576-word GP0 stream (532 overflows in the user's session) and the picture fell back to 4:3. `RW_OUT_WORDS` is now 4M words (framework `render_worker.c`; peaks 1.39M words with 100 spawned, 1.59M with 200; pages touched only as needed). Lab: 0 overflows. The 4:3 image itself did not reproduce offscreen; the user's retest decides. Horde commands (by index): `horde on`, `goto 1`, `goto 9 room 25`, `spawn enemy 57 100`, `fighters 6` (horde mode must be on when the level loads). See [note 586](586-d17bf8a-crowd-draw-design.md) section 8.

## 2026-12-01 - D17BF8C fight budget measured (Done)

At CPU SPEED 150% with about 45 live, a fight is limited by the emulated CPU: about 140,000 cycles per fighting enemy per update (4 fighting 29.9 updates a second, 6 26.3, 8 21.6). A real crowd of 100 needs horde mode on before the level loads (`horde on`, then `goto`); it runs at about 11-12 real updates a second, host-limited, and its 180 Hz redraws overflow the 1,048,576-word GP0 stream (`RW_OUT_WORDS`), which turned the user's picture 4:3. Next: that overflow and the crowd's host draw cost (D17BF8A). New developer exact class 6 controller shell with a per-part cycle profile (`DNTTK_NATIVE_CTL=1`, `_CHECK`, `_PROFILE`). Decision: CPU SPEED stays 150% and native code keeps billing the original's cycles; target 6-8 fighting at 30 by distant fighters doing less work. Foundational for the version after the first release. See [note 589](589-d17bf8c-horde-brain.md) section 5.

## 2026-12-01 - D17BF8A near clip topology cache (Done)

Object meshes keep their smooth-normal weld, face lists and coplanar candidates between draws (exact: 0 of 37,625 meshes and 37,640 rankings differ). On a real crowd of 100 (horde mode on before the level loads) about 4%: 11.4-11.7 -> 11.8-12.3 real updates a second; the crowd is host-limited (slow motion). An earlier claim that 100 hold 30 came from runs where only about 19 were created; withdrawn. See [note 586](586-d17bf8a-crowd-draw-design.md) section 7.

## 2026-12-01 - D17BF8 horde mode opt-in; D17BF8C step 1 Doom sight (In progress)

The horde machinery now waits behind developer horde mode (`DNTTK_HORDE=1`, console `horde on`); the default plays as before the tier work. In horde mode, enemies see Duke through other enemies (Doom sight): 60 spawned with 12 fighting run at about 19.5 updates a second (was 8.5), and more of the horde attacks. See [note 588](588-d17bf8b-far-tier.md) section 8 and [note 589](589-d17bf8c-horde-brain.md).

## 2026-11-30 - D17BF8B arrival glitch fixed (Needs playtest)

The 4:3 picture and the aim marker when a horde arrived: a busy render thread counted as a failed redraw (framework fix, patch verified). Large spawns are made 8 a frame. A 60-strong horde with the default 12 fighters near Duke runs at about 8.5 updates a second; `fighters 4` keeps it at 20-30. Next: D17BF8C's native horde brain. See [note 588](588-d17bf8b-far-tier.md) section 7.

## 2026-11-30 - D17BF8B playtest fixes (Needs playtest)

Shooting into a crowd no longer wakes it: one wake per round, a hold, hurt enemies counted in the fighting number (health kept). Level 9, 60 spawned: first person about 29 updates a second while firing, 100 spawned 22-25; third person is limited by the 12 fighters' original AI (next: D17BF8C's native horde brain). See [note 588](588-d17bf8b-far-tier.md) section 6.

## 2026-11-30 - D17BF8B far tier, first version (Needs playtest)

Far, standing ground shooters become records drawn as stand-ins and come back near Duke (600 units), into a free fighting place, or when hit. Level 9: 60 spawned 19 updates a second (was 10.8), 100 spawned about 10.5; the rest is drawing (next: near clip topology caching, the host-only stand-in draw, the GPU stage). Expansion 1 8 MB. See [note 588](588-d17bf8b-far-tier.md).

## 2026-11-30 - D17BF8D1 the second cast list (Needs playtest)

`spawn enemy TYPE COUNT` (up to 256 at once) creates new enemies beside the level's own spawner list, up to 1,024 live; `fighters N` sets how many fight at once. Framework: Expansion 1 4 MB with a high region and the PIN2 savestate tail; the D17BF6 pool address and older savestates are unchanged. A crowd in view plays in slow motion until D17BF8A's crowd draw and the tiers. See [note 587](587-d17bf8d1-second-cast-list.md).

## 2026-11-30 - D26M console chains (Needs playtest)

The backtick console runs `A; B; C` in turn and repeats `cmd x5`, waiting for level travel and goto placement; `chain stop` cancels. `quit` and `exit` end the game at once. Framework `main.cpp` (patch exported, a pristine pinned checkout plus the patch matched all 105 files). See [jobs/menus-ui.md](../jobs/menus-ui.md#d26m---console-chains-and-a-straight-exit).

## 2026-11-30 - D17BF8A step 1: exact native actor renderer (Needs playtest)

Modernized runs the actor renderer `0x80032e78` and its per-joint transform natively (exact: 8,320 checked calls, 7.3 million GPU packet words identical; [note 586](586-d17bf8a-crowd-draw-design.md) section 6). Fights at CPU SPEED 150% gain about 1.3-2 updates a second (5 and 13 spawned). A/B `DNTTK_NATIVE_DRAW=0`. Next after the playtest: step 2, crowd records without the guest object renderer.

## 2026-11-30 - D17BF8 rundown chosen; D17BF8A in progress

The user chose the horde rundown (note 585 section 11); child jobs D17BF8A-E filed. D17BF8A: engineering design and a measured cost bound in [note 586](586-d17bf8a-crowd-draw-design.md) (developer `DNTTK_CROWD_DRAW_BOUND=1`; a standing enemy in view 1.11 ms of work per update drawn, 0.66 ms not drawn). Next: stage A1b, the native crowd body at `0x80032e78`.

## 2026-11-30 - D17BF8 design report (In progress)

Horde tier design report, [note 585](585-d17bf8-horde-tier-design.md). Measured: a fighting enemy about 3.6 ms per game update, a standing one in view about 1.4 ms (the guest draw), out of view almost nothing. Proposed child jobs D17BF8A-E, crowd draw path first. Waits for the user's choices in section 9. No code changed.

## 2026-11-30 - D66 and D68 closed out (Done)

User accepted. D66A wheel hub textured and closed, D66C roof tile gaps filled, D66D tall pushables, D66E seamless sidearm mantle swap (SIDEARM RETURN AUTO default), D66F first-person Duke lit at his real place; D68 Ctrl+C clears the console line. Details in [jobs/project.md](../jobs/project.md#d66---level-9-playtest-bug-batch).

## 2026-11-30 - D66 second round (D66E, D66F accepted; D66A, D66C, D68 Needs playtest)

D66F: first-person Duke lit at his real place (accepted). D66E: sidearm takes over for mantles, the weapon back the moment fire is let go, SIDEARM RETURN AUTO the default (accepted). D66A: the level 9 wheel textured from level 0 (look pack). D66C: roof caps fill whole-tile gaps (level 9 rooms 26, 24). D68: Ctrl+C clears the console line. Details in [jobs/project.md](../jobs/project.md#d66---level-9-playtest-bug-batch).

## 2026-11-29 - D66 level 9 playtest batch (Needs playtest)

D66D fixed (pushable blocks taller than their ceiling move; level 9 room 21 cabinet wall) and D66E fixed (an E-stowed weapon returns at the mantle's end, about a third of a second). D66F not reproduced (blocked on a spot or screenshot); D66A diagnosed, not a regression, parked; D66C an authored roof gap, waits on a decision. Details in [jobs/project.md](../jobs/project.md#d66---level-9-playtest-bug-batch).

## 2026-11-29 - D17BF12 closed out (Done)

User playtest found nothing off and enemies responding normally; user accepted. The native actor hit test stays on ([note 584](584-d17bf12-native-actor-hit-test.md)); the cycle charge stays the original's. Small exact ports of game routines (native_pose.cpp, native_hit.inc) are tracked title code; the rule is in AGENTS.md. Filed D66 (level 9 playtest bug batch, D66B canceled).

### Earlier: D17BF12 implemented

Modernized now runs the actor hit test `0x80076330` natively: the bounding-box pre-test, all three actor tests (model box, box list, plain box), the box clipper with its face and plane tests and the GTE leaves are ported instruction by instruction on the D17BF10 native table, and the skeleton pose is called directly on the native pose ([note 584](584-d17bf12-native-actor-hit-test.md)). Title only; no framework edit. Exact: the check mode (`DNTTK_NATIVE_HIT_CHECK`) compared 80,000+ calls on level 9 (13 spawned) and level 8 (native pose off), all main RAM, scratchpad, enemy pool, registers and GTE: 0 divergences; the negative control was caught. Cycles: the fitted charge is +0.5% of the original on level 9, -8.5% on level 8. Cost: host time a call 65.0 -> 29.4 us; the gunfire hit-test group 0.476 -> 0.125 ms per enemy per update plus 0.161 for the native itself (net about 0.19). Updates a second with enemies stay inside the fight noise. Damage A/B: the first centered shot matched (same check, 3750 -> 1876). Vanilla: 0 native calls. Waiting for the user's playtest.

## 2026-11-29 - D17BF11 closed out (Done)

User accepted. The cached blend decompositions and the direct entry-hook table stay on ([note 583](583-d17bf11-joint-blend-cache.md)).

### Earlier: D17BF11 implemented

Modernized redraws reuse each captured joint matrix's and object transform's blend decomposition (column scales, quaternion, residual) instead of recomputing it at every present. The framework's `psx_mod_function_entry` probes a direct table instead of scanning all 83 hook addresses ([note 583](583-d17bf11-joint-blend-cache.md)). Exact: `DNTTK_BLEND_CHECK=1` compared 3,052,483 blends at 180 Hz and 1,227,071 at 120 Hz (level 9, up to 13 spawned) against the old path: 0 differing; the negative control (`DNTTK_BLEND_FAULT=1`) was caught. Cost: the blend per game update is down by 23-37% (13 spawned: 653-1,719 -> 415-1,135 us); the hook lookup is 1.50% -> 0.30% of samples; with no enemies the emulation thread is 0.58 -> 0.51-0.55 of a core. Updates a second with enemies stay inside the fight noise. A/B `DNTTK_BLEND_CACHE=0`. Framework patch exported and verified (105 files). New CI runtime test `test_function_entry_table.py`. Vanilla normal. Waiting for the user's playtest.

## 2026-11-29 - D65 closed out (Done)

User accepted. Round 2 after the user's report that round 1 was worse: the Crossbow's left glove is now seated on the stock from the held costume's own glove mesh (each costume's glove box differs; the native top hung 11-19 units below the stock, and round 1's fixed offset had moved it further down). Lifts in full up to 30 units, fading by 60, so draws and switches keep their native path. A/B `DNTTK_FP_CROSSBOW_GRIP=0`; `fpgrip` tunes the held Shotgun or Crossbow. Other weapons, third person and Vanilla unchanged. Tests OK. Waiting for the user's playtest (key 9 twice for the Crossbow).

### Earlier: D17BF10 closed out (Done)

The user saw no problem with the enemy animations, in combat or death poses; user accepted. The native skeleton pose stays on in Modernized with the original's cycle charge ([note 582](582-d17bf10-native-skeleton-pose.md)). The actor hit test moved to D17BF12. Charging the pose no emulated cycles (`DNTTK_NATIVE_POSE_CYC=0,0,0`) is still open for the user. Filed during the playtest: D65 (left hand meets the crossbow grip).

### Earlier: D17BF10 part 1 implemented

Modernized runs a native port of the skeleton pose `0x80098204` (drawing and hit tests) and 14 routines it calls, through a new framework native-function table in the game dispatcher ([note 582](582-d17bf10-native-skeleton-pose.md)). Exact: the check mode (`DNTTK_NATIVE_POSE_CHECK=N`) compared 9,114 calls against the original from the same state (all main RAM, scratchpad, enemy pool, registers, GTE) with 0 divergences, and the negative control was caught. Host time a pose 107.8 -> 33.4 us; level 9, 13 spawned: 13.05 -> 14.0 updates a second (desktop dev build, 180 Hz, CPU SPEED 150%). The default cycle charge is the original's fit; charging nothing (`DNTTK_NATIVE_POSE_CYC=0,0,0`, 15.4 updates a second) is the user's undecided choice. Vanilla is unchanged. Developer A/B: `DNTTK_NATIVE_POSE=0`. Remaining in D17BF10: part 2, the actor hit test.

## 2026-11-29 - D17BF9 closed out (Done)

User accepted: no gameplay issue in these two character-heavy areas. Watched playtest: level 8 and the level 5 corridor, up to 57 live, 30 game updates a second throughout apart from one sample at 20, host quiet ([note 581](581-d17bf9-normalise-compiled-body.md)). Next in order: D17BF10 (native skeleton pose and actor hit test), D17BF11 (joint blending). Vanilla keeps the overlay path: enabling the equivalence there is open for the user.

### Earlier: D17BF9 implemented

Modernized runs the EXE's compiled vector normalize `0x800B3D9C` instead of the overlay loader's cached variant ([note 581](581-d17bf9-normalise-compiled-body.md)). Two recorded word pairs (the game's ADD -> ADDU patch) let it pass the static-text check, and any other word still blocks it. Exact: the emitted C differs only in the PGXP words, PGXP treats both alike, and the same-state comparator matched 930,049 calls with 0 divergences. Emulation thread 56% -> 53% with no enemies; 10.9 -> 11.5 updates a second with 13 spawned (level 9, 180 Hz, CPU SPEED 150%). Vanilla unchanged (it keeps the overlay path). Developer A/B: `DNTTK_NORMALISE_EQUIV=0`. Comparator fixes: `observers_quiet`, an `entry` filter, the dispatching CPUState, host mod reads suppressed.

## 2026-11-29 - D17BF7 closed out (Done)

Report accepted ([note 580](580-d17bf7-fighting-enemy-cost.md)). Next in order: D17BF9 (patched normalize, framework, small), then D17BF10 (native pose and hit test), D17BF11 (joint blending) independently. Developer-only `PSX_PROF_GUEST=1` is in the framework patch.

### Earlier: D17BF7 report ready

[Note 580](580-d17bf7-fighting-enemy-cost.md), waiting for the user's choice
among proposals 1-8 (section 6).

- Recommended order:
  1. accept the EXE's compiled `0x800b3d9c` for the game's own `add` -> `addu`
     patch (framework, small, game-wide);
  2. a native exact skeleton pose `0x80098204`;
  3. a native exact actor hit test;
  4. a cheaper 180 Hz joint blend.
- Developer-only `PSX_PROF_GUEST=1` in `host_profiler.c` (exported into the
  framework patch).
- Lab: `recomp/analysis/d17bf7/` (local): `prof.py` then `ana.py`, `gstack.py`,
  `groups.py`, `tree.py`.

## 2026-11-29 - D17BF6 closed out (Done)

User accepted. New hooks `0x8002B8BC` and `0x8002B834` in `game.local.toml`: other machines regenerate (`psxrecomp_cli.py generate`) before building. Open observations, not reproduced (D17BF6 work log): a one-off 548 MB growth with two short freezes in level 0, a 1.4 s doorway hold in the sewers. Next candidate: D17BF7 (what makes a fighting enemy expensive). D64 closed Done: the user confirmed carriers drop the key card where it can be picked up (after the D63 fix).

### Earlier: D17BF6 enemy pool in mod memory (Accepted)

User played the whole game and quickloaded, and judged it a success. Open observations (D17BF6 work log): at video 10:33 Duke stood 1.4 s in a sewer doorway with the game running normally (input not logged); two short freezes (0.30 s, 0.23 s) earlier with a one-off 548 MB process growth, cause unknown.

### Earlier (Needs playtest)

[Note 579](579-d17bf6-enemy-pool-in-mod-memory.md). Waiting for the rest of the user's playtest: fight through a level (level 9 has 45 enemy slots, level 1 64), quicksave and reload, load an older slot (death and continue user-confirmed). Round 1 findings (note 579 section 7): the key card missing from Duke's hand was D63's switch layer (fixed and user-confirmed, `DNTTK_FP_SWITCH_ITEMS=0` A/B); the dropped card under the floor is filed as D64. New hooks `0x8002B8BC` and `0x8002B834` in `game.local.toml`: other machines regenerate (`psxrecomp_cli.py generate`) before building. Framework change (pinned Expansion 1, `PIN1` savestate tail) is exported into the accepted patch; CI runs the new `test_mod_memory_pinned.py`. Developer A/B: `DNTTK_ENEMY_POOL=0` (D17BF3 heap pool), `DNTTK_ENEMY_SLOTS=N`. Not exercised: continue after death (the death menu takes no test or debug-pad input), cutscenes. Lab: `recomp/analysis/d17bf6/` (local).

## 2026-11-29 - D17BF5 closed out (Done)

Research only ([note 578](578-d17bf5-enemy-pool-report.md)): the enemy pool can move to Expansion 1 through entry hooks; fighting enemies are CPU-bound (level 9, CPU SPEED 150%, 180 Hz: 30 -> 7.5 updates a second from 0 to 15 near Duke). Filed D17BF6 (pool in mod memory), D17BF7 (guest-PC profile of fighting enemies, report first) and D17BF8 (horde tier, design report first). Lab: `recomp/analysis/d17bf5/` (local; `cost.py`, `heap.py`).

## 2026-11-29 - D17BF4 closed out (Done)

User-accepted. Blasts, flames, the kick, AUTO AIM and the Energy Weapon's beam lock wake sleeping far enemies in Modernized extended. See [note 577](577-d17bf4-far-wakes.md).

## 2026-11-29 - D17BF4 far wakes (Needs playtest)

Modernized extended: blasts and flames that reach a sleeping copy (new entry hooks `0x800A9BF8`, `0x800A9EE0`, codegen hash unchanged), the kick, AUTO AIM and the Energy Weapon's beam lock wake it as the real enemy, which takes the hit, as D17BF1's rounds and rockets do. Lab tests for every path in UI slot 1 (level 9) with the new developer `farhits hold N`. See [note 577](577-d17bf4-far-wakes.md). Next: user playtest (a rocket at a wall beside a far enemy; the beam and AUTO AIM only reach copies when the enemy pool is full).

## 2026-11-29 - D63A closed out (Done)

User-accepted. The Modernized first-person RPG deploys its twin tubes smoothly as it rises (armed 383-550 ms from the press, was 517-651) instead of its 30 Hz fold flipbook, with the direct-swap fold, the stale fold and the stray glove fixed. Backlog job D63B (a purpose-built launcher with hands) was opened and then canceled by the user (no action necessary). See [note 576](576-d63a-rpg-deploy.md).

## 2026-11-29 - D63A RPG deploy (Needs playtest)

Stage 2, option B (the user chose E: B now, a purpose-built launcher later). In the Modernized eye view the RPG no longer plays its 30 Hz fold flipbook after the draw: it draws its armed mesh with the twin tubes posed per frame (collars slid in and dipped while it rises, then swung up and slid out to seat with a small lock as the rise ends; retracted during the drop), blended at 180 Hz. Armed 383-550 ms from the press (was 517-651); rocket timing unchanged. Also fixed: direct swaps (shotgun or Gatling to RPG) showing the native fold, the stale fold that closed and reopened the launcher, and a glove swinging across the view on direct swaps. Third person, Vanilla and WEAPON SWITCH CLASSIC unchanged. See [note 576](576-d63a-rpg-deploy.md).

## 2026-11-28 - D63 closed out (Done)

User accepted. First-person weapon switching in Modernized: the old weapon drops away and the new one rises in from low right at full size, the new gun in hand at 267-367 ms (was 434-751) and ready at 434-501 ms (was 634-901); OPTIONS > GAMEPLAY > WEAPON SWITCH (MODERN / CLASSIC). New backlog job D63A: the RPG's own transition animation. See [note 575](575-d63-weapon-switch.md).

## 2026-11-28 - D63 weapon switching (Needs playtest)

In first person (Modernized, OPTIONS > GAMEPLAY > WEAPON SWITCH MODERN) the old weapon drops out of view in 170 ms and the new one rises in from low right with a subtle settle, always at full size (no more swell). The switch is about twice as quick: the new gun is in hand at 267-367 ms (was 434-751) and ready at 434-501 ms (was 634-901); first shots are 180-420 ms sooner. Fire during the rise brings the gun straight up. Third person and Vanilla unchanged; CLASSIC keeps the original. Playtest: switch between every weapon, standing, running and in the air, with and without fire held; draw from holstered; climb a ladder and use E with a gun out. See [note 575](575-d63-weapon-switch.md).

## 2026-11-28 - D49G closed out (Done)

User accepted: the energy weapons and the Freezethrower now look solid. The Energy Weapon's and Freezer's muzzle flashes are drawn behind the gun, and the flash and beam leave the gun's drawn tip (Modernized first person). See [note 574](574-d49g-muzzle-at-drawn-tip.md).

## 2026-11-28 - D49G round 2 (Needs playtest)

Round 2: the Energy Weapon's muzzle flash was painted over the whole gun (since D36N the gun is drawn in a finer camera space than the flash, and D36O's depth slice took the flash for the nearest part); the flash and held items now share the gun's view lock, so the gun is in front and the flash and beam leave its front end. Round 1 (muzzle point scaled with the 1.4 gun, also the Freezer) is kept. Playtest: fire the Energy Weapon still, turning, strafing and running, then the other weapons. See [note 574](574-d49g-muzzle-at-drawn-tip.md).

## 2026-11-28 - D36O closed out (Done)

User-accepted. First-person weapons hold up at any angle: no faces vanish when turned and the weapon's own parts no longer blink over each other; the Energy Weapon moves as freely as the rest (Modernized). Left as is: the Crossbow's opening beside the trigger. See [note 573](573-d36o-weapon-model-survey.md).

## 2026-11-28 - D36O round 2 (Needs playtest)

The blinking corner of the Energy Weapon above Duke's right hand (walking and turning) came from the weapon's faces being painted in an order that changed between frames; the held weapon and arms are now depth-tested among themselves (Modernized). Playtest: walk and turn with the Energy Weapon, and check the other weapons look right. See [note 573](573-d36o-weapon-model-survey.md).

## 2026-11-28 - D36O weapon faces (Needs playtest)

The Energy Weapon's housing beside the green panel no longer disappears when it turns (running, turning, the end of the idle gestures): the renderer drew a folded face by half of it only; it now draws every weapon's folded faces properly (Modernized), and D36N's limit on the Energy Weapon's motion is gone. Every weapon was surveyed in poses to 15 degrees and its idle gestures. Playtest: hold the Energy Weapon through its idle gestures, run, jump and turn. Open: the Crossbow's opening beside the trigger (keep or close). See [note 573](573-d36o-weapon-model-survey.md).

## 2026-11-28 - D36N closed out (Done)

User-accepted. First-person weapons and arms move as one with weight (OPTIONS > GAMEPLAY > WEAPON MOTION), the Shotgun is held by its pump, and slow viewmodel motion is smooth (quarter units). Next in this line: D36O (survey and repair of the weapon models so they hold up at any angle). See [note 572](572-d36n-viewmodel-motion.md).

## 2026-11-28 - D36N round 3: Energy Weapon side (Needs playtest)

The Energy Weapon's outer right side no longer disappears while running and turning (its motion turns slightly less toward the angle where the model has a hole). Playtest: run, jump and turn with the Energy Weapon. See [note 572](572-d36n-viewmodel-motion.md).

## 2026-11-28 - D36N round 2: wrists and Energy Weapon (Needs playtest)

After the user's playtest approved the new weapon motion: the Gatling and Buffalo wrists hold from the moment they are drawn on the run, and the Energy Weapon shows Duke's hand at its rear without flicker. Playtest: switch weapons with the wheel while running non-stop, then the Energy Weapon running and turning. See [note 572](572-d36n-viewmodel-motion.md).

## 2026-11-28 - D36N first-person weapon motion and Shotgun grip (Needs playtest)

In first person the weapon and both arms now move together with weight: they trail turns, sway with the steps in Duke 3D's arc, lag on take-off, float in the air and dip on landing, settle a little lower running and hold still while firing (OPTIONS > GAMEPLAY > WEAPON MOTION). The Shotgun is held by its fore-end and racks along the wood. The viewmodel is placed in quarter units. Playtest on the real display at 180 Hz: walk, run, turn, bunny-hop and fire with every weapon. See [note 572](572-d36n-viewmodel-motion.md).

## 2026-11-28 - D08A53 closed out (Done)

User-accepted. First-person arms, wrists and weapons are steady walking, running, jumping and turning; the quick kick passes behind the guns and hands. Next in this line: D36N (first-person viewmodel motion and grips, research first). See [note 571](571-d08a53-steady-weapons.md).

## 2026-11-28 - D08A53 round 3: support hands, upper arms, kick behind the guns (Needs playtest)

After the user's playtest of round 2 (no vibration left): the upper arms hold their roll (Buffalo left, Freezer right), the Shotgun's support hand no longer slides along the gun when running, and the quick kick's leg is drawn behind the weapon and hands, holstered hands included. Playtest: run, hop and kick with the Shotgun, Buffalo and Freezer, and kick holstered while hopping. See [note 571](571-d08a53-steady-weapons.md).

## 2026-11-28 - D08A53 round 2: wrists steady when jumping and turning (Needs playtest)

After the user's playtest of round 1 (weapons smoother, wrists still odd, worst when bunny-hopping and turning): jumping is covered by the steady arms, the arm rig is exact while turning, and each forearm holds its rest roll against the hand, so the Gatling, Freezer and Buffalo wrists no longer twist. Tier 3 (a purpose-built viewmodel with deliberate motion and camera-designed grips) is [D36N](../jobs/first-person.md#d36n---first-person-viewmodel-motion-and-grips). Playtest: run, turn and bunny-hop with each weapon. See [note 571](571-d08a53-steady-weapons.md).

## 2026-11-27 - D08A53 steady weapons walking, running and turning (Needs playtest)

First person, Modernized: the arms no longer vibrate walking or running (they come from the joint records, with the accepted rest look kept by a per-slot bias); a run start no longer swings the support hand out and back; the Knife, Axe and Crossbow hold the channel hand; the gun and arms no longer hop up to a unit when the view turns (view-locked transform). Playtest: walk, run and look around with each weapon on the real display. See [note 571](571-d08a53-steady-weapons.md).

## 2026-11-27 - D08A52 closed out (Done)

User-accepted. The Holy Hand Grenade is drawn once on `6 6` and held steady. Next in this line: D08A53 (weapon steadiness review). See [note 570](570-d08a52-steady-grenade-hand.md).

## 2026-11-27 - D08A52 steady Holy Hand Grenade hand (Needs playtest)

`6 6` no longer draws the grenade twice (the D08A37 queue's second request after the original had taken the first; quick taps now retarget the pending draw, both views), and the held throwables no longer flicker in first person (arm-channel hand standing, as when crouching). Modernized only. Playtest: `6 6` and holding the grenade on the real display. See [note 570](570-d08a52-steady-grenade-hand.md).

## 2026-11-27 - D08A51 closed out (Done)

User-accepted. The Holy Hand Grenade look setting is Done; ACCURATE is gold in every level. Next in this line: D08A52 (the hand shake when the grenade is selected).

## 2026-11-27 - D08A51 Holy Hand Grenade look setting (Needs playtest)

OPTIONS > ADVANCED > ITEMS > HOLY HAND GRENADE: ACCURATE (gold pickup model, default) or ORIGINAL (the game's own), switching live both ways and saved (schema 83, `--hhg-look`); Vanilla always ORIGINAL. Game-wide: Pig Factory, Modern 4, the animation test and the empty room load the pickup untextured; the D61B look pack now gives them level 6's art, and TIME TO KILL, which never loads the pickup, gets level 6's mesh and art from the new `ttk-hhg.pack`; so ACCURATE is gold in every level. Playtest: switch it in the menu with the grenade in hand on the real display. See [note 520](520-d08a47-holy-hand-grenade-look.md) section D08A51.

## 2026-11-27 - D23R and D23AM canceled (board tidy)

User decisions: D23R (EDuke32 parity benchmark) canceled, parity will not be chased; leanness work continues (D23AQ, the D62 optimized build). D23AM (console-open stall, Monitoring) canceled after no recurrence; a future stall is a new job.

## 2026-11-27 - D26L closed out (Done)

User-accepted. Tab completion is Done and with it the whole D26L console review.

## 2026-11-27 - D26L tab completion (Needs playtest)

Tab in the backtick console completes the word at the caret: commands, their words, `goto` landmarks, `option` keys and values, and `spawn` names (with spaces, filtered to the level in play). One match adds a space. A Tab that cannot extend lists the matches in aligned columns. Lines run with outer spaces trimmed (framework `main.cpp`, patch exported). Tested natively and offscreen; next, the user's try on the real display. See [note 569](569-d26l-tab-completion.md).

## 2026-11-27 - D26L5 closed out (Done)

User accepted. D26L continues with tab completion.

## 2026-11-27 - D26L5 bolder ^ and ~, a redrawn ] (Needs playtest)

Follow-up to D26L3. `^` and `~` in TTK Medium and Big Italic keep their widths but get heavier strokes (the `^` arms 4 lit texels a row in Medium, the `~` the hyphen's thickness); Medium `]` is drawn clean instead of the L-based `[` mirrored. See [note 566 section 6](566-d26l3-full-ascii-glyphs.md). Next: the user's look on the real display.

## 2026-11-27 - D26L4 closed out (Done)

User accepted. D26L continues with tab completion (the D26L2 table). Open decision: whether the arenas 15-20 should keep the original controls (they play Modernized through `BASEOVR.OVR`; note 568 section 6).

## 2026-11-27 - D26L4 console lists that read at a glance (Needs playtest)

Selected from D26L (the user found the levels list read as a wall of text). The console lines up tabbed reply columns (elastic tab stops in `host_osd.c`, tab-aware console layout in `ttk_font.cpp`), keeps indents, hangs wrapped rows under their cell and holds 191-byte rows; headings and labels are near white, list numbers green and names violet. `levels` is an era grid with the hidden levels grouped below; `help`, `items`, `enemies`, `goto help` / `landmarks` and `lamp help` are tabulated; known commands without arguments give their usage and typos a nearest-command suggestion. Finding: the arenas 15-20 (reachable by `goto N` / `level force N` since D61) load `BASEOVR.OVR` and so play Modernized; left for the user to decide. Tested offscreen in Modernized and Vanilla; the real display is the playtest. See [note 568](568-d26l4-console-lists.md).

## 2026-11-27 - D26L2 closed out (Done)

User-accepted. D26L continues with the command review and tab completion (which can read the D26L2 table).

## 2026-11-27 - D26L2 console syntax highlighting (Needs playtest)

The backtick console colors its text as you type and in replies: gold commands, cyan keywords, green numbers, violet game names (spawn items, landmarks, option keys / values), red typos (not the word still being typed), soft red errors, amber usage hints. One command table (`src/ttk/console_syntax.cpp`) feeds the colors and `help` / `help all`; `test_console_syntax.py` keeps it in step with every handler. Vanilla's console now uses the TTK font with scrollback like Modernized's. No GPU change (tints in the CPU rasterize). See [note 567](567-d26l2-console-syntax-highlighting.md). Next: the user's look on the real display; then the rest of D26L (command review, tab completion from the same table).

## 2026-11-27 - D26L3 closed out (Done)

User-accepted, after the thicker `^ ~` and redrawn `{ }`. D26L continues with the command review and tab completion.

## 2026-11-27 - D26L3 every printable character in the TTK fonts (Needs playtest)

Every printable ASCII character now draws in the TTK italic style in the console, messages, headings and title cards (no 8x8 fallback, no `?`); the 8x8 and 3x5 sets are completed too; pack TTKFONT3. The console types every Shift character and pastes keep `|` and the backtick. The local D24A fonts page shows the new set (section 17). See [note 566](566-d26l3-full-ascii-glyphs.md). Next: the user's look on the real display; then the rest of D26L (command review, tab completion).

## 2026-11-27 - D26L1 closed out (Done)

User accepted. Drag auto-scroll, wider typing and the pipe glyph stay with D26L.

## 2026-11-27 - D26L1 console caret, copy and paste (Needs playtest)

The backtick console has a blinking caret with desktop editing (Ctrl+W, Ctrl+U), mouse selection over scrollback and the line (drag, double-click word, triple-click line) that copies at once, Ctrl+C, and paste with Shift+Insert, Ctrl+V or a right-click; multi-line pastes run each line. New debug-port `console_ui`. See [note 565](565-d26l1-console-copy-paste.md). Next: user playtest on the real display.

## 2026-11-27 - D17BF1, D17BF2, D17BF3 closed out (Done)

User accepted: the test passed playing their slot 2 from far away. Follow-ups D17BF4 (blasts, flames, kick, beam lock, auto-aim on copies) and D17BF5 (enemy pool outside the game heap) filed.

## 2026-11-27 - D17BF1, D17BF2, D17BF3 far hits (implemented)

Modernized extended: Duke's rounds reach the view limit (D17BF2), each level's enemy pool grows by 8 at load with the original's count of active enemies near Duke (D17BF3, new hook `0x8009934C`, codegen hash unchanged), and a round or rocket that meets a sleeping copy wakes it as the real enemy (D17BF1). See [note 564](564-d17bf1-far-hits.md). Next: user playtest in UI slot 2 (the far Necro) and any level freshly loaded; then blasts and flames near copies, frame cost at 180 Hz.

## 2026-11-27 - D08J11 closed out (Done)

- D08J11 ([note 563](563-d08j11-armed-ladder-hang.md)): user-accepted. Done: the side-on one-arm hang while armed below the rungs is the default; `hangpose 1|2|3|off` remains a tuning command.

## 2026-11-27 - D08J11 candidate 2 chosen (Accepted, closeout pending)

- D08J11 ([note 563](563-d08j11-armed-ladder-hang.md)): the user chose 2, side; it is the default (`armed_hang_shape` in `ladder_armed_hang.inc`). `hangpose` kept as a tuning command. Waiting for the closeout instruction.

## 2026-11-27 - D08J11 three candidates (Needs playtest)

- D08J11 ([note 563](563-d08j11-armed-ladder-hang.md)): waiting for the user to pick 1 hang, 2 side or 3 pull (console `hangpose N`, live) at the second alley ladder (`goto 4346 -9726 13754 face 271`, jump with E held, then left-click to draw). Code: `ladder_armed_hang.inc`, plus the root offset, grip freeze and full-reach fit in `climb_aim.inc` (`climb_swing_root`, `climb_offhand_shoulder`). Once chosen: make it the default (`armed_hang_shape`) and decide whether `hangpose` stays as a developer command.

## 2026-11-27 - D08J10 closed out (Done); D08J11 filed

- D08J10 ([note 562](562-d08j10-ladder-grab.md)): user-accepted. Done: Modern LADDER CLIMBING enters ladders through the hand-over-hand climb, with step-in legs from the floor and the ledge hang below the rungs. D08J11 filed (backlog, not started): a one-armed full hang while the sidearm is drawn, three candidate poses.

## 2026-11-27 - D08J10 sixth candidate (Needs playtest)

- D08J10 ([note 562](562-d08j10-ladder-grab.md)), sixth candidate: waiting for the user (catch under the second alley ladder, `goto 4346 -9726 13754 face 271`, rest on the rungs, then climb). Hang: `ladder_dangle_pose` in `ladder_grab.inc` (149's pelvis and legs, chest compensated, `ladder_sway_share` 0.35).

## 2026-11-27 - D08J10 fifth candidate (Needs playtest)

- D08J10 ([note 562](562-d08j10-ladder-grab.md)), fifth candidate: waiting for the user (catch under the second alley ladder, `goto 4346 -9726 13754 face 271`; stop on the rungs to see the straight hang). Straight pose: `ttk_ladder_entry.py straight_pose` (clip 62, `--render DIR` writes straight-side/front sheets).

## 2026-11-27 - D08J10 fourth candidate (Needs playtest)

- D08J10 ([note 562](562-d08j10-ladder-grab.md)), fourth candidate: waiting for the user at their spot (level 0 room 7, `goto 4346 -9726 13754 face 271`, a standing jump with E under the second alley ladder, then W) and from the floor. Hanging legs: `ladder_dangle_*` in `ladder_grab.inc` (toe table from `recomp/analysis/d08j10/feet.py table`).

## 2026-11-27 - D08J10 third candidate (Needs playtest)

- D08J10 ([note 562](562-d08j10-ladder-grab.md)), third candidate: waiting for the user to try ladder grabs from the floor (straight and at an angle) and jump catches, in both views. The step-in legs are host clip 61 (`ttk_ladder_entry.py --render DIR` for side/quarter sheets with the rungs); tune there, not with speed. The alley ladder has an enemy on top (D08U2); use the room 68 sewer ladder (`goto -4636 510 75928 face 51` for an angled approach) for full climbs and camera room. Probes in `recomp/analysis/d08j10/`.

## 2026-11-26 - D08J10 second candidate (Needs playtest)

- D08J10 ([note 562](562-d08j10-ladder-grab.md)), second candidate: waiting for the user to try ladder grabs (W + E from the floor; a running or standing jump with E) in first and third person. If the start from the floor still reads as a pop, the next step is a short authored lead-in clip (note 188 recipe), not a speed change. The alley ladder has an enemy on top that stops Duke below it in both modes (D08U2); use the room 68 sewer ladder (`goto -4536 510 76328 face 90`) for full climbs. Probes in `recomp/analysis/d08j10/`.

## 2026-11-26 - D61B closed out (Done)

- D61B ([note 561](561-d61b-hidden-levels.md)): user-accepted. Done after playtest fixes (pause-menu beep: samples rewritten after the VB upload; totems drawn again, rebuilt four-box collision; borrowed skies without the cloud deck; Drak head on the totems; TRUE GRIT, MODERN 4, BOSS 4 titles). Backlog filed: D08A51-D08A53 (grenade look setting, grenade shake, weapon steadiness), D61C-D61X (scuba breath, True Grit stone circles and review, Modern 4 fixes). New hook `0x8006A3AC` in `game.local.toml`: other machines regenerate before building.

## 2026-11-26 - D61B (Needs playtest)

- D61B ([note 561](561-d61b-hidden-levels.md)) is waiting for the user's ear and eye in the hidden levels (`goto 4`, `goto 13`, `goto 14`, `goto 31`). Phase 4 (creatures 121 and 621, exits) not started. Modern 4's room 44 water not located. `ttk-sky-test` segfaults before main (pre-existing). New hook `0x8006A3AC` in `game.local.toml`: other machines must regenerate (`psxrecomp_cli.py generate`) before building.

## 2026-11-26 - D62 closed out (Done)

- D62: user-accepted (gameplay felt solid). Done.

## 2026-11-26 - D62 dev builds first (Needs playtest)

- D62 ([04-build-and-run](04-build-and-run.md#dev-builds-and-optimized-builds-d62)): the desktop now runs the normal build (`run.py` prints `build: normal (dev build, -O3)`); LTO+PGO is built only when the user asks (end of day, laptop and the TV PC copies, releases, measurements) and offered in one line at closeouts. `optimized_build.py install` stamps what it installed; `install --restore` relinks. The field laptop and the TV PC still run LTO+PGO.

## 2026-11-26 - D61A closed out (Done)

- D61A ([note 560](560-d61a-cut-content-hunt.md)): user-accepted after reviewing the gallery. Done. D61B (stabilize the hidden levels) is next in that line.

## 2026-11-26 - D61A cut-content hunt (Needs playtest)

- D61A ([note 560](560-d61a-cut-content-hunt.md)): research only, no game code changed. 132 of Duke's 396 voice lines have no code reference (about 324 s; DISM08, 17 and 30 wholly unused); Modern 4's Duke is the two-player COMMANDO DUKE (models 489-506, confirmed on the original over GDB); Modern 4, the animation test, the empty room and the sound test have no gadget sound group `0x1c` (the silent jetpack and pickups; original: 0 entries), True Grit plays one placeholder for all 11; index 30 is the cut Boss 4 (string 235 in its name slot, the boss overlay holding the never-loaded quadruped brain `qped.c`); six orphan samples; the Holy Hand Grenade's three meshes are the same in every level. Known online (Mortimer's prototype thread, TCRF) separated from new. D61B filed: stabilize the hidden levels. Waiting for the user's review (private artifact gallery, local listening pages).

## 2026-11-25 - D08Z11 closed out (Done)

- D08Z11 ([note 136](136-d08z3-modern-landing.md#d08z11-follow-up-held-space-re-jumps-at-once-2026-11-25)): user-accepted. Done. With Space and a direction held, a landing's run continuation 78 hands over to the run at once and the original running jump launches 2-3 fields after the touch-down (was 18, 0.3 s); MANUAL jump with modern landing only, Vanilla unchanged. `ttk-controls-test` links again; its run stops at an earlier fixture assertion. LTO+PGO installed on the desktop.

## 2026-11-25 - D61 closed out (Done)

- D61 ([note 559](559-d61-level-atlas.md)): user-accepted. Done.
  `goto` (room, object, point, landmark, level start; face/quiet/safe anywhere; here, rooms, fix) stands Duke on the floor in any level, relinks him into the room (body and gun sound), leaves water cleanly, and ends with the game's own respawn events (room ambience, music reset).
  `atlas.py` maps every level from RAM on empty cards: plans, standing points, tours, the 53 campaign secret areas (room flag 0x4), unused models. The hidden levels (True Grit, Modern 4, animation test, empty room, sound test) load and play with Modernized controls. D61A (the rest of the hunt) and D26L (console review) on the board. LTO+PGO installed on the desktop.

## 2026-11-25 - D61 level atlas and goto (Needs playtest)

- D61 ([note 559](559-d61-level-atlas.md)): the backtick console's `goto` puts Duke anywhere in any level, standing on the floor and facing into the room (`goto 3 room 41`, `goto object 17`, `goto X Y Z`, `goto 3 at X Y Z`, `goto <landmark>`, `quiet`, `here`, `face`; Modernized only, Vanilla unchanged). Floors come from the game's own segment query, steps through solid above a room's real ceiling, and stands on solid props (the D53D LEVEL09 platform case cannot recur); another level is entered with level select's travel, so a normal pistol start (200 ammo, health 100 from a new game and after a savestate load; the D53D weaponless arrival did not reproduce). Landmarks in `recomp/assets/atlas/landmarks.txt` (10 checked in game). `recomp/tools/local/atlas.py` boots offscreen on empty cards (no player saves used), surveys every level from RAM (rooms, floors, portals, objects, spawners, lamps, plans, standing points, cut-content leads; local under research/atlas/), tours every room on camera (GOLD AND GUNS 69/72 rooms in 327 s) and photographs unused models. Hidden indices load with the developer `level force N` (4 True Grit, 13 Modern 4, 14 animation test, 15-20 arenas, 30, 31 sound test), toured 114/118 rooms; their unique object and enemy types are listed in the note. Needs playtest: try `goto` in your own play.

## 2026-11-24 - D08A50 closed out (Done)

- D08A50: user-accepted (fixed). In the Duke 3D night vision, MODEL SHADOWS (LIGHTING ENHANCED, or RELIT with LIVE SHADOWS OFF) copied the enemy's night-vision flag and glowed lime; they now draw as with the goggles off (Modernized, title only). UI slot 10 before/after on a private card copy. LTO+PGO installed on the desktop; the field laptop and the TV PC not updated.

## 2026-11-24 - D53H closed out (Done)

- D53H ([note 558](558-d53h-security-monitors-tv-pc.md)): user-accepted. TV screen lights cast no live shadows (Modernized); the TV PC 58-60 presents and 60 game frames at the TVs (was 35 and 50-55); the TV PC's checkout synced to main. LTO+PGO installed on the desktop, the TV PC and the field laptop. D08A50 (night vision shadows) waits in the backlog.

## 2026-11-24 - D53H security monitors on the TV PC; D08A50 filed

- D53H ([note 558](558-d53h-security-monitors-tv-pc.md)): at the LEVEL00 cell-block TVs the TV PC fell to 36-42 game frames and the feed stopped. Causes: the TV PC's checkout was a week behind its executable (no D23AO no-fallback defaults; synced to main), and the TV screens' light cast live shadows sampled by every pixel of the TV wall (now unshadowed, Modernized; `DNTTK_SECURITY_LIGHT_SHADOWS=1` developer). The TV PC real screen after the camera at the TV: 58-60 presents, 60 game frames, GPU 66-78 % (was 35, 50-55, 86-96 %). Pictures unchanged on the desktop. Field laptop: new build and a "TV PC monitor scene" desktop icon (separate save folder). Waits on the user's test at the spot.
- D08A50 filed (backlog only): shadows should not glow in the Duke 3D-style night vision.

## 2026-11-24 - D19Z4 closed out (Done)

- D19Z4 ([note 557](557-d19z4-cursor-square-wayland-scale.md)): on scaled Wayland screens (the TV PC, KDE 145 %) the game window now draws at the screen's real pixels (`SDL_WINDOW_HIGH_PIXEL_DENSITY`, framework `main.cpp`); before, a 1324x745 buffer scaled by the display hardware put a light 256x256 square behind the pointer. User A/B on the TV PC's TV confirmed the cause and the fix. The TV PC cost: GPU +3.5 points, 60 fps unchanged. X11 and Windows unchanged. Installed on the TV PC (old build kept as `.old-1118`) with a desktop icon; desktop LTO+PGO rebuilt and installed. User accepted. Done.

## 2026-11-24 - D57O closed out (Done)

- D57O ([note 556](556-d57o-slanted-corner-texture.md)): GOLD AND GUNS, UI slot 10: the sloped corner triangle in the lava pit's upper band (room 49, record `0x801af4ec`) drew its stripes diagonally; only that face (level 3, texture entry 1782) now has its bottom corner's u set to that of the top corner above it (like the triangle to its right, entry 1784) (`near_clip.cpp`, `upright_slanted_triangle`, Modernized; `DNTTK_SLANT_FIX=0` developer). The user wanted only that face, not a game-wide rule. Before/after in `research/before-after/D57O/`. The player build is LTO+PGO again (`optimized_build.py use`, `install --from pgo`). User-accepted.

## 2026-11-24 - D23AH closed out (Done)

- D23AH ([note 554](554-d23ah-lto-pgo-build.md)): opt-in link-time and profile-guided optimized builds, `recomp/tools/local/optimized_build.py` (`lto`, `instrument`, `train`, `use`, `pgo`, `install --from lto|pgo`, `install --restore`), with the training route `pgo_train.py` and the exactness comparer `build_compare.py`. Exact: Vanilla RAM, VRAM and pictures identical to the normal build on fresh savestate loads (LTO and LTO+PGO); Modernized VRAM identical (its RAM does not repeat within any build). Fixed on the way, for every build: the title's hook registrations run in an explicit, fixed order (`src/ttk/ttk_register.h`); an LTO build had laid the GPU DMA arenas out differently, so savestates came back only in part. Field laptop, real screen, the player's settings, three rounds: LTO+PGO takes 13-32% off the emulation thread (level 22 81 -> 56%, pictures median 42 -> 58; GOLD AND GUNS lava pit 62 -> 47%, lowest tenth 31 -> 56; TIME TO KILL 53 -> 45%). User accepted: the D23AH performance increase was significant. Done. The desktop and the field laptop run LTO+PGO (`optimized_build.py install --from pgo`; the normal executable kept as `.normal` on the desktop, `.pre-d23ah` on the laptop). A normal rebuild of build-local replaces it: after code changes run `optimized_build.py pgo` then `install --from pgo` (retrain after large changes). The TV PC untested. Finding: Vanilla after a second, partly restored savestate load in one launch depends on host timing.
- The player's field-laptop slowdowns of 2026-11-23 (21:18 and 21:50, GOLD AND GUNS): no lab run, update or backup overlapped them; the game's own cost on the laptop (half speed for about 30 s at one spot after the redraw worker fell behind). D23N5 and D23Y10 are on by default since the D23AK closeout (board rows corrected).

## 2026-11-23 - D41AD closed out (Done)

- D41AD ([note 553](553-d41ad-budget-lighting-research.md)): user-accepted. Done. LIGHTING ENHANCED is the budget mode: the bake's chart read per vertex (one lightmap read a pixel), the cheapest shader program per batch with batches split by light class, surfaces no lamp lights off the bake, the 8 most important live lights, the added light fading from 5000 to 8000 units (Build-style distance shade; emitters keep their glow), no live shadows (MODEL SHADOWS and GLOWS instead; LIVE SHADOWS gray under ENHANCED). Field laptop (BALANCED 60): +2.5 GPU points over ORIGINAL, from +11.9; desktop 180 Hz holds in every mode. RELIT, ORIGINAL, Vanilla, Classic unchanged; `light budget off` shows the old ENHANCED. Open for the laptop: level 22's worker-bound dips (CPU).

## 2026-11-23 - closed out: D57H, D57B, D57A, D17BP, D08A49, D57N (Done)

- User accepted. All six Done (notes 547-552): the red candle stands (level 8), the DeLorean's lights with its showcase cave and floor-standing crates, the lava light (strength 1.4, radius 10000, one pool per room, two at once), the GOLD AND GUNS cavern roof gap capped with rock (shaft tops keep the borrowed sky), the key cheats giving only a level's own mission items, and the pit's lava-glow walls upright with a steady ledge shadow and the atomic health's cyan glow. Modernized only; Vanilla unchanged.

## 2026-11-23 - D57N follow-up (Needs playtest)

- D57N ([note 552](552-d57n-lava-glow-upright.md)): user-accepted. Follow-up: the lava pools are one per room (5 on GOLD AND GUNS, a 4000 hand-off), so the pit ledge's shadow no longer slides as Duke walks; the atomic health (by model, game-wide) keeps its own cyan and red glow in Relit and gets a soft cyan halo, so it reads over the lava. 180 Hz pacing unchanged.

## 2026-11-23 - D57N lava-glow walls turned upright (Needs playtest)

- D57N ([note 552](552-d57n-lava-glow-upright.md)): GOLD AND GUNS's lava pit glow texture (page `0x18`, palette `0x278`) is laid upside down on 18 of its 98 wall faces (the two under the user's crosshair in UI slots 10 and 12 among them). By rule, game-wide: a baked-glow wall texture (strong gradient, fiery bright end) mostly laid one way up has its other faces drawn flipped vertically (list in mod memory for the redraw workers). The band now glows at the lava like its neighbors. Modernized; Vanilla and Classic unchanged.

## 2026-11-23 - second review: D57B, D17BP, D08A49 accepted; D57A bolder (Needs playtest)

- D57B rev 2, D17BP rev 2, D08A49: user-accepted; closeouts wait for the user's instruction (D57H too, accepted earlier).
- D57A rev 2 ([note 549](549-d57a-lava-light.md)): lava bolder at the user's request (strength 1.4, radius 10000): Relit over the channel 42.2 -> 50.5, in the pit 35.0 -> 40.4; 180 Hz pacing unchanged, GPU about +6.5 points with the lava in view.

## 2026-11-23 - review: D57H, D57A, D08A49 accepted; D57B and D17BP revision 2 (Needs playtest)

- D57H, D57A, D08A49: user-accepted; closeouts wait for the user's instruction.
- D57B rev 2 ([note 548](548-d57b-delorean-lights.md)): the DeLorean's cave is a showcase room (Relit ambient 35%, its two baked torches at 45%), so the car's own lights lead (Relit 45.7 -> 35.1 with the car lit); the four crates under it are drawn from a taller copy of their model that reaches the floor (by geometry, the car at its height). Original unchanged in light; Vanilla untouched; 180 Hz unchanged.
- D17BP rev 2 ([note 550](550-d17bp-cavern-roof-gap.md)): the cavern's roof gap is closed with rock: a cap piece (the gap's corners round one missing grid point, tile triangles with the neighboring roof's textures and colors) found and built from the level's mesh; cabin and start shaft keep their sky; Classic keeps the black gap.

## 2026-11-23 - D08A49 key cheats and phantom mission items (Needs playtest)

- D08A49 ([note 551](551-d08a49-key-cheats-givable.md)): in Modernized the key-granting cheats (`dnstuff`, `dnkeys`, `dnitems`) give only the mission items the level can give (the D08A48 scan): GOLD AND GUNS gets no phantom Skeleton Key (the panel stays MISSION / NONE); every level's fresh start gets exactly its own items; D60's used items stay used; Vanilla unchanged. Items already held from an earlier cheat are kept (a load's scan cannot tell them from legitimate ones).

## 2026-11-23 - D17BP cavern roof gap (Needs playtest)

- D17BP ([note 550](550-d17bp-cavern-roof-gap.md)): the GOLD AND GUNS cavern's patch of sky is a gap in the original roof mesh (room 16, about 2000 across, nothing covers it) that D17BJ's always-on borrowed sky showed through. The borrowed sky is now drawn while a painted sky face is left out (D17AO1) or while a room with an open shaft top is shown (found from the level's mesh: level rims of wall edges at a room's top; GOLD AND GUNS: the cabin, room 45, only). Cavern: black, as the original; cabin and start shaft: sky as before; Classic the same. Test save: the user's UI slot 10.

## 2026-11-23 - D57A lava gives light (Needs playtest)

- D57A ([note 549](549-d57a-lava-light.md)): lava found by rule, game-wide (flat world faces, painted full red, fiery texture; survey: level 3 only, the long hall's pit) gives a warm light that throbs slowly, the two nearest pools at once, in ENHANCED and RELIT (`lamp lava off|on`). Relit walkway 45.8 -> 48.1, pit 27.0 -> 37.0; Original identical; Vanilla untouched; 180 Hz pacing unchanged (GPU about +4.6 points). Test save: the user's UI slot 5 (the south walkway beside the pit). Waits for the user's look.

## 2026-11-23 - D57B the DeLorean's lights (Needs playtest)

- D57B ([note 548](548-d57b-delorean-lights.md)): the secret DeLorean in GOLD AND GUNS (prop type 238, model `0x80128108`, by model; level 3 room 37 only) has its headlights on (a warm-white light just before the nose) and its rear vents aglow (orange, behind the tail), steady, with small halos, in ENHANCED and RELIT. User's UI slot 9: Relit 29.8 -> 45.7, Enhanced 32.0 -> 38.5, Original identical; Vanilla untouched; 180 Hz pacing unchanged (GPU about +2.5 points). Waits for the user's look (UI slot 9).

## 2026-11-23 - D57H red candle stands (Needs playtest)

- D57H ([note 547](547-d57h-red-candle-stands.md)): the red candle on an iron stand (prop type 361, model `0x80131bd8`, by model; level 8 only, 22 copies) gives a small warm candle light just over its flame with the chandeliers' gentle flicker, and a soft warm halo, in ENHANCED and RELIT. Slot view Relit 45.9 -> 70.3, Enhanced 41.5 -> 54.9, Original identical; Vanilla untouched; 180 Hz pacing unchanged (GPU about 16% -> 21% with two candles in view). Waits for the user's look on the real display (UI slot 9).

## 2026-11-23 - D57M closed out (Done)

- D57M ([note 546](546-d57m-dangling-bulb.md)): user-accepted. Done. The bare bulb in level 5's apartment (prop type 929, by model; level 5 only) lights the room in ENHANCED and RELIT with the D57L apartment mood (warm low pool, hot glow on the bulb, Relit ambient 45%, sodium glow at the window) and follows its room's switch. Original and Vanilla unchanged, 180 Hz unchanged.

## 2026-11-23 - D57M level 5 apartment dangling bulb (Needs playtest)

- D57M ([note 546](546-d57m-dangling-bulb.md)): the bare bulb in level 5's apartment (prop type 929, room 8, by model; level 5 only) lights the room in ENHANCED and RELIT with the D57L apartment mood: a low warm pool, a hot glow on the bulb, Relit ambient 45%, the street's sodium glow at the window; it follows its room's switch. Original identical, 180 Hz unchanged. Waits for the user's look on the real display (UI slot 12).

## 2026-11-23 - D41AC closed out (Done); new D57M

- D41AC ([note 545](545-d41ac-model-emitters.md)): user-accepted. Done. Only light fixtures, glowing sign props and world signs keep the Relit emitter glow; Duke's shirt and the medkit dim with the room; EXIT and Bootylicious signs right in every 180 Hz image (neon faces and glowing props reach the redraw workers). World floors and walls left as they are (user: the gold catching the light is good). New job D57M: level 5's apartment dangling bulb with the D57L mood (save copy in `research/savestates/d57m/`).

## 2026-11-23 - D41AC playtest 1: signs fixed (Needs playtest)

- D41AC ([note 545](545-d41ac-model-emitters.md)): apartment accepted by eye. EXIT sign (UI slot 10) legible again: glowing sign props found by the neon scan keep the emitter glow. Bootylicious (UI slot 9) lit again: D41K's neon faces now reach the 180 Hz redraw workers (refreshed once the scan lands at each load). The club's table tops now draw unlit in every image too. Waits for the user's look.

## 2026-11-23 - D41AC only light fixtures glow as emitters (Needs playtest)

- D41AC ([note 545](545-d41ac-model-emitters.md)): in ENHANCED and RELIT only light-fixture models (by model, game-wide) and world signs keep the emitter glow; Duke's red shirt, the medkit, the club's tables and dancers dim with the room (shirt 90% -> 53% of Original in Relit). `lamp emitters all|fixtures` compares (session). Original and Vanilla unchanged, 180 Hz unchanged. Waits for the user's look on the real display. Open: saturated world floors and walls also skip Relit's dimming (levels 3, 12, 27, the club's gold panels).

## 2026-11-22 - D57L closed out (Done); new D41AC

- D57L ([note 544](544-d57l-apartment-mood-lighting.md)): user-accepted. Done. The LA apartment is hazy and warm in ENHANCED and RELIT (a rose hanging lamp with a warm bulb halo, a warmer table lamp, Relit ambient 45%, a sodium glow at the street window); flick the switch and the hanging lamp and its halo go out while the table lamp stays on, low and amber. Game-wide, prop lamps follow their room's light color (+0x54). New job D41AC: Relit's emitter test keeps saturated model colors (Duke's red shirt, the medkit) glowing in dim rooms.

## 2026-11-22 - D57K and D57E closed out (Done)

- D57K ([note 543](543-d57k-hanging-ceiling-lamp.md)): user-accepted. The hanging ceiling lamp (prop type 229, by model; room 8 of levels 0 and 9) lights its room in ENHANCED and RELIT. D57E closes with it. Next up by user request: D57L, the apartment's mood lighting and its light switch (research and plan first; save copy in `research/savestates/d57l/`).

## 2026-11-22 - D57K hanging ceiling lamp, D57E apartment lamp (Needs playtest)

- D57K ([note 543](543-d57k-hanging-ceiling-lamp.md)): the hanging ceiling lamp (prop type 229, by model; room 8 of levels 0 and 9) gives a steady warm light and a soft bulb glow in ENHANCED and RELIT (strength 0.5; Relit 100.0 -> 131.4 from the user's slot); Original, Vanilla and Classic unchanged; no measurable cost at 180 Hz. Waits on the user's look from UI slot 12.
- D57E: both LA apartment lamps now give light; the user confirms whether the 2026-11-14 lamp is one of them, and if so it closes with D57K.

## 2026-11-22 - D57D closed out (Done)

- D57D ([note 542](542-d57d-club-back-room-lamp.md)): user-accepted. The shaded table lamps (prop type 228, by model; levels 0, 5 and 9) light their rooms in ENHANCED and RELIT. Next up by user request: D57K, the hanging ceiling lamp (prop type 229) in level 0 room 8, the LA apartment (user's UI slot 12 of 2026-11-22 19:49, copy in `research/savestates/d57k/`).

## 2026-11-22 - D57D strip club back-room lamp (Needs playtest)

- D57D ([note 542](542-d57d-club-back-room-lamp.md)): the shaded table lamp (prop type 228, by model; levels 0, 5 and 9) gives a steady warm light and a soft shade glow in ENHANCED and RELIT; the club's secret room is level 0 room 13, the dressing room behind the stage (reached from stage room 76 through passage room 10). Original, Vanilla and Classic unchanged; 180 Hz pacing unchanged; executable `19334bcb...`. Warp cannot stand Duke in the room, so the look waits on the user (a save state in the room would help). Level 0's other copy (room 8, an upper room off the street) may be D57E's apartment lamp.

## 2026-11-22 - D57J closed out (Done)

- D57J ([note 541](541-d57j-club-lighting.md)): user-accepted. The strip club (levels 0, 5 and 9, found by its fixtures' models) is a dark, hazy nightclub in RELIT (nightclub-room rule in `club_lights.inc`; `lamp club off|on` compares). ENHANCED reviewed; Original, Vanilla and Classic unchanged; no measurable cost at 180 Hz.

## 2026-11-22 - D57J strip club lighting (Needs playtest)

- D57J ([note 541](541-d57j-club-lighting.md)): nightclub rooms (`club_lights.inc`; fixtures by model in `prop_lights.cpp`: neon bar 193, pole canopy 117, back bar 4) on levels 0 (rooms 75, 76), 5 (17, 41) and 9 (12). Relit ambient 30% there, the scan lamps out, other lamps saturated at 55% reach, a warm key under each canopy (1.00 0.68 0.55, 4.0, r 2000) and gel pools from the spot cans (magenta outer, blue inner), haze glows and shafts in Enhanced and Relit. Console `lamp club off|on` for A/B. Relit on the user's slot view 40.6 -> 22.7 (dark 17% -> 64%); Original and Vanilla unchanged; 180 Hz pacing unchanged, no measurable GPU cost; executable `1881e8d2...`. Waits on the user's look on the real display (test spot: UI slot 12, copy in `research/savestates/d57j/`).

## 2026-11-22 - D57I closed out (Done)

- D57I ([note 540](540-d57i-sodium-street-lamps.md)): user-accepted. The LA street lamp posts (prop type 160, by model; levels 0, 5 and 9) give high-pressure sodium light in ENHANCED and RELIT: a pool out over the road and a glow on the lens. Next up by user request: D57J (the strip club in Relit read as a room with every light on at full brightness; redo it as a dark, hazy, colored nightclub, every level it appears in; test spot the user's UI slot 12, copied to `research/savestates/d57j/`; lab `recomp/analysis/d57j/`; research started in the job).

## 2026-11-22 - D57I sodium street lamps (Needs playtest)

- D57I ([note 540](540-d57i-sodium-street-lamps.md)): the LA street lamp posts (prop type 160, a 26-vertex pole and cobra head, by model; `prop_light_street`, `prop_lights.cpp`) give high-pressure sodium light (1.00 0.60 0.20) in ENHANCED and RELIT: one steady light out over the road under each head (810 above the street) and a soft halo on the lens. Survey of all 21 levels: posts only on levels 0 (6), 5 (5) and 9 (6). Relit, road under a post's arm 41.4 -> 62.6; 180 Hz pacing unchanged; GPU about +1.5 points; executable `e47a3899...`. Waits on the user's look on the real display (lab view: lab save slot 3 copy, level 0 street).

## 2026-11-22 - D57C closed out (Done)

- D57C ([note 539](539-d57c-subway-entrance-globes.md)): user-accepted. The LA subway entrance globes (prop type 315, by model; levels 0, 5 and 9) cast a steady warm light with a soft halo in ENHANCED and RELIT. Next up by user request: D57I (the LA street lamp posts give sodium-vapor light, a 90s street at night; first step a prop survey for the lamp post models, D57C lab `recomp/analysis/d57c/`).

## 2026-11-22 - D57C subway entrance globe lights (Needs playtest)

- D57C ([note 539](539-d57c-subway-entrance-globes.md)): the LA subway entrance globes (prop type 315, a 25-vertex sphere with a bright yellow glass texture; two on the posts at the top of the "Subway" stairs, room 5) cast a steady warm light and a soft halo in ENHANCED and RELIT, found by model (`prop_light_globe`, `prop_lights.cpp`). Survey of all 21 levels: only levels 0, 5 and 9 have them (the same street block). Relit, building beside the entrance 26.8 -> 33.8; 180 Hz pacing unchanged; executable `073b22fe...`. Lab `warp x y z [degrees]` takes a facing. Waits on the user's look on the real display: the lab could see the entrance only from the stair foot.

## 2026-11-22 - D41AB closed out (Done)

- D41AB ([note 538](538-d41ab-duke3d-random-lights.md)): user-accepted. The subway train's cyan roof beacon flickers with Duke Nukem 3D's random-light look (SE 4 reimplemented from EDuke32), light and halo together, in ENHANCED and RELIT; the style is reusable (`duke[:H[:ON[:OFF]]]` level lamps, prop light option). No new backlog from this job.

## 2026-11-22 - D41AB Duke 3D random lights (Needs playtest)

- D41AB ([note 538](538-d41ab-duke3d-random-lights.md)): Duke Nukem 3D's random light (SE 4, from EDuke32's `actors.cpp`: lit one 30 Hz tick in eight when `((g_globalRandom / (hitag + 1)) & 31) < 4`, shade `SE shade + (g_globalRandom & 15)`, else the dim sector shade) in `recomp/src/ttk/duke_flicker.h`: a level-lamp style `duke[:H[:ON[:OFF]]]` (live and baked; console `lamp style duke`), a prop light option, and the subway train's cyan roof beacon (light and halo from one tick per game frame; hitag 0, lit 0, unlit 20, strength 1.2). UI slot 12, 180 Hz, Relit: 6-image (one tick) and 11-12-image flashes, light and halo in step; Original constant; pacing p95 6 ms either way; 270 local tests OK. Executable `d0182ebc...`. Waits on the user's look on the real display (UI slot 12; UI slot 9, press E).

## 2026-11-22 - D41AA closed out (Done)

- D41AA ([note 537](537-d41aa-subway-train-lights.md)): user-accepted. The LEVEL00 subway train carries its own lights (bumper clusters, cyan roof beacon, a headlight that strikes up as it pulls away, crash flash and skid sparks, a steady wreck) in ENHANCED and RELIT. Next up by user request: D41AB (the train's cyan roof beacon flickers with Duke 3D's random-light look, as a reusable lamp style; UI slot 12 save copy in `research/savestates/d41ab/`; references: the EDuke32 lighting-effects wiki and `research/Tutorial.map`).

## 2026-11-22 - D41AA subway train lights (Needs playtest)

- D41AA ([note 537](537-d41aa-subway-train-lights.md)): the LEVEL00 subway train (type 77, one model, found by model) carries its lights every image, following the type 77 overlay's state (`+0x35`: 0 parked, 1-2 running, 3 crash, 4 stopped): bumper clusters at both ends and the cyan roof beacon; a headlight 3200 ahead of the nose that strikes up as it pulls away; at the impact an orange flash and skid sparks on the side it skids toward, the beacon dips, the headlight blows; the wreck's nose cluster holds steady (a first buzzing version read as a flicker fault in the user's new UI slot 12 and was removed). Level 0's train sign lamp removed (it died with D54 as soon as the train moved). Crash region 32-41 -> 79-82; Original unchanged; Vanilla pixel-identical; 180 Hz pacing unchanged. Executable `e05c136f...`. Test saves: UI slot 9 (at the controls, press E), slot 10 (parked), slot 12 (wreck); copies in `research/savestates/d41aa/`. Waits on the user's look on the real display.

## 2026-11-22 - D41Z closed out (Done)

- D41Z ([note 536](536-d41z-caged-wall-lamps.md)): user-accepted. Every caged wall lamp (types 665, 667, 851; by model) casts a steady light in its texture's color with a soft halo, in ENHANCED and RELIT; levels 0, 5 and 9. Next up by user request: D41AA (subway train lights: bumper lamp clusters, red markers, cyan panel; type 77, UI slot 12 save copy in `research/savestates/d41aa/`).

## 2026-11-22 - D41Z caged wall lamps (Needs playtest)

- D41Z ([note 536](536-d41z-caged-wall-lamps.md)): every caged wall lamp (types 665, 667 and level 5's red 851; one cage model, found by model) casts a steady light in its texture's color (pale 1.00 0.99 0.60, red 1.00 0.06 0.06) with a soft halo on the bulb, in ENHANCED and RELIT. Level 0: 24, level 5: 24 lit plus 8 red ones that keep their existing D41D1 sign lamps (no doubling), level 9: 7. Slot 12 wall 34 -> 71 (Relit); Original unchanged; Vanilla pixel-identical; 180 Hz pacing unchanged. Executable `eb706942...`. Waits on the user's look in UI slot 12 on the real display.

## 2026-11-22 - D17BO closed out (Done)

- D17BO ([note 535](535-d17bo-train-floor-origin.md)): user-accepted. Static props find their D41P floor light from their exact position; the slot 12 train no longer blinks lit/gray as Duke walks. Next up by user request: D41Z (caged wall lamps give light; LEVEL00, UI slot 12 save copy in `research/savestates/d41z/`).

## 2026-11-22 - D17BO subway train flicker (Needs playtest)

- D17BO ([note 535](535-d17bo-train-floor-origin.md)): the UI slot 12 train blinked lit/gray image by image in RELIT and ENHANCED (D41P model bake: its view-rebuilt origin sat on the 8-unit snap boundary, so live images and redraws found different floors). Static props now find their floor from their exact position; bursts of 360 images at 180 Hz show no flashes (was 67/79). Waiting for the user's look at UI slot 12 on the real display.

## 2026-11-22 - D41Y closed out (Done)

- D41Y ([note 534](534-d41y-barricade-warning-lamps.md)): user-accepted. Every construction barricade (type 128, by model) casts a small amber light in step with the original's lamp blink, plus a soft glow on the lamp while lit, in ENHANCED and RELIT; out when it breaks. Next up by user request: D17BO (subway train flickers as Duke walks; LEVEL00, UI slot 12 save copy in `research/savestates/d17bo/`).

## 2026-11-22 - D41Y barricade warning lamps (Needs playtest)

- D41Y ([note 534](534-d41y-barricade-warning-lamps.md)): the construction barricade's lamp already blinked in the original (animated texture, 600 ms lit/dark); now every barricade (type 128, by model) casts a small amber light in step with that blink, plus a soft glow on the lamp while lit, in ENHANCED and RELIT; out when it breaks; `lamp signs` skips it. Level 0 has four (only level among 16 surveyed). Executable `4f4f20a5...`. Waits on the user's look in UI slot 12 on the real display.

## 2026-11-22 - D41X closed out (Done)

- D41X ([note 533](533-d41x-fire-barrel-light.md)): user-accepted. Every fire barrel (type 220, by model) casts a warm flickering fire light in ENHANCED and RELIT, out when it explodes; `lamp signs` skips it; level 5's barrel lamp line removed. Next up by user request: D41Y (construction barricade warning lamps flash; type 128, UI slot 12 save copy in `research/savestates/d41y/`).

## 2026-11-22 - D41X fire barrel light (Needs playtest)

- D41X ([note 533](533-d41x-fire-barrel-light.md)): the slot 12 barrel's glow was the original's painted light; our lights gave level 0's fire barrels none. Now every fire barrel (type 220, found by model) casts a warm flickering fire light from its flames in ENHANCED and RELIT, goes out when it explodes; `lamp signs` skips it; level 5's barrel lamp line removed. Executable `15be35bd...`. Waits on the user's look on the real display (UI slot 12).

## 2026-11-22 - D53G closed out (Done)

- D53G ([note 532](532-d53g-first-person-idle-gestures.md)): user-accepted. First-person idle weapon gestures (inspect, heft, rest; energy weapon kept low), eased out on input, cut on fire. Next up by user note: D41X (slot 12 barrel light).

## 2026-11-22 - D53G first-person idle gestures (Needs playtest)

- D53G ([note 532](532-d53g-first-person-idle-gestures.md)): IDLE ANIMATIONS ON in first person plays inspect / heft / rest gestures on the weapon display pose on each idle beat (VOICE ONLY cadence and lines kept), eased out in 0.1 s on input, cut at once on fire or upper actions; `RenderState.fp_idle` for redraws; developer console `fpidle`. Executable `b453300b...`. Waits on the user's look at 180 on the real display.

## 2026-11-21 - D53B closed out (Done)

- D53B ([note 531](531-d53b-no-idle-lines-at-camera.md)): user-accepted (works as intended). Idle in walk mode with instant snap-out, idle holster always redrawn, no idle at cameras or in the console, IDLE ANIMATIONS on/voice/off (first person ON = lines only) and DUKE TALK (schema 81). Follow-up: D53G first-person idle poses.

## 2026-11-21 - D53B IDLE ANIMATIONS and DUKE TALK (Needs playtest)

- D53B part three ([note 531](531-d53b-no-idle-lines-at-camera.md)): OPTIONS > GAMEPLAY > IDLE ANIMATIONS on/voice/off (third person ON: holster, fidget a second later, weapon back by itself; first person ON and VOICE ONLY: weapon kept, the fidget-66 lines via the original say 0x8006cad8; OFF: none) and OPTIONS > SOUND > DUKE TALK (off: speech at zero CD gain in `concurrent_music.cpp`, guest SPEECH untouched; SPEECH shows MUTED gray, VOICE ONLY gray). Schema 81. The OPTIONS screens were not seen by the agent. Backlog D53G: first-person idle poses.

## 2026-11-21 - D53B Duke's idle behavior (Needs playtest)

- D53B ([note 531](531-d53b-no-idle-lines-at-camera.md)): Modernized walk mode held the original Walk bit, so Duke never idled; it is now let go after 0.5 s idle (`idle_walk_release`, `pc_input.cpp`). The idle owner in `console_idle.inc` resets the idle on any player activity (keys, movement, mouse or stick look of 3+ counts; `input_activity_serial`), ends a fidget 64-69 in the same update, redraws an idle-holstered weapon at 2x on the next activity, and holds the countdown during camera views (+0x224 bit 0x20000000) and the console. Vanilla unchanged. Offscreen evidence and native groups; waits for the user's playtest (judge the snap-out pose change in third person).

## 2026-11-21 - D53E and D53F closed out (Done)

- D53E ([note 529](529-d53e-live-options-reach-redraws.md)): every published frame carries the confirmed OPTIONS values to the redraw worker that draws it, so live rows switch at once in play (SECURITY MONITORS was the report). User accepted.
- D53F ([note 530](530-d53f-ttk-monitor-lamps.md)): the TTK look's monitor sign lamps at 60% (15% was too dim), live and baked, found by the monitor model; DUKE 3D look unchanged. User accepted.

## 2026-11-21 - D53F TTK-look monitor lamps turned down (Needs playtest)

- D53F ([note 530](530-d53f-ttk-monitor-lamps.md)): with SECURITY MONITORS TTK, the monitors' D41D1 red sign lamps (found by the monitor model) shine at 60% of their strength (15% was too dim), live and baked, following a live switch; developer `DNTTK_TTK_MONITOR_LAMP`. DUKE 3D look unchanged (the user judged the existing ones right).

## 2026-11-21 - D53E security monitors option switches live (Needs playtest)

- D53E ([note 529](529-d53e-live-options-reach-redraws.md)): live OPTIONS values now reach the redraw workers with every frame (`RenderState` carries the `live_env` table), so SECURITY MONITORS (and any other live row read at draw time) switches at once in play, not only on the pause screen. Developer `DNTTK_REPLAY_LIVE_ENV=0` and console `option KEY VALUE`. Offscreen 180 Hz in LEVEL00/05/09 both ways; needs the user's check in the real menu. TTK red lamps unchanged (user: leave for now).

## 2026-11-21 - D53D security monitors in LEVEL05 and LEVEL09 closed out (Done)

- User-accepted. New backlog: D53E (option does not switch live; lead: redraw workers keep the forked value) and D61 (level atlas and teleport; the D53D savestates show no weapons).

- D53D ([note 528](528-d53d-level05-09-monitors.md)): LEVEL05 (type 818) and LEVEL09 (type 1000) monitors are LEVEL00's monitor model, so the Duke 3D TV, REC frame, D53A feed and D53C no-reach use apply there unchanged; verified offscreen, no code change. UI slot 9 is now LEVEL05 and UI slot 10 LEVEL09, Duke in front of the middle monitors (old states in `research/savestate-backups/2026-11-21-d53d-before/`, local). Open findings: the TTK look floods LEVEL05's monitor room red (the monitors' baked red sign lamps), and a click held 150 ms or more to leave a camera starts a new use.

## 2026-11-21 - D53A security monitors keep a live picture closed out (Done)

- D53A ([note 527](527-d53a-security-feed.md)): in Modernized Polymorph with the DUKE 3D monitors, the TV the player used keeps a low-res (96x96) live picture of its camera after the view, until Duke is 8192 units away, a load or a new level; the other TVs keep SECURITY. A redraw-worker job through the saved camera (at most 15 a second, only while the TV is on screen), shrunk into the second texture bank (framework `gl_replay_cache_to_bank`). Cost at 180 Hz facing the TV: GPU clock-weighted about +0.75 points, presents unchanged. Not at FRAME RATE ORIGINAL; TTK look, Classic and Vanilla unchanged. User accepted.

## 2026-11-21 - D53C no reach into the security TV closed out (Done)

- D53C ([note 526](526-d53c-no-reach-at-tv.md)): in UI slot 10 Duke's use gesture put his hand through the Duke 3D TV's glass; the native line-up and reach land on the original wall panel 125 units behind it. At a TV he now makes no reach: while the use 277 plays, the chest, neck and arms hold the unarmed idle (`monitor_use.inc`, pose build `0x800411b8`); timing, camera switch and weapon return are the original's. TTK look, other uses and Vanilla keep the reach. Developer `DNTTK_MONITOR_USE=native`. User accepted.

## 2026-11-21 - D17BN floor blood flicker closed out (Done)

- D17BN ([note 525](525-d17bn-blood-lit-side.md)): the floor blood in UI slot 12 flickered between bright red and near black in straight-edged patches while the view moved. Cause: the shader lights a decal from its floor's bake on the side of the floor plane each fragment lies on (D41P), and blood lies on that plane. A D17AT decal's lighting position is now lifted 16 units toward the eye (`near_clip.cpp`, `model_depth.inc`); nothing moves. Developer `DNTTK_DECAL_LIGHT_LIFT=0`. Not D57F (this pool is opaque in the game's packets). Offscreen 180/120 Hz and one real-display run steady; color as Vanilla; Vanilla loads. User accepted (fixed).

## 2026-11-20 - D17BM power switch panel closed out (Done)

- D17BM ([note 524](524-d17bm-power-panel-stays-lit.md)): LEVEL00's wall power switch (a lightning sign over a type 477 keypad) is always drawn self-lit in Modernized Polymorph, steady at full glow, before and after it is used. Cause: D53's glowing-model slots were host state that every second rescan emptied, and redraw workers keep the state they were forked with, so the panel showed unlit (bolt dark olive in the blue power light) for long stretches. Now recognized by the models when drawn (`security_monitor.cpp`); the sign's pulse and its light's pulse are gone; the glow block is allocated on the first live frame. Vanilla pixel-identical. User accepted (confirmed fixed). Test save: UI slot 12 (copy in `research/savestates/d17bm/`). Backlog: D17BN, the floor blood in the user's newer UI slot 12 save (`research/savestates/d17bn/`) flickers again.

## 2026-11-20 - D17BI flat props closed out (Done)

- D17BI ([note 522](522-d17bi-flat-props.md)): the two magazines on the desk in OBEY OR DIE's upstairs apartment (room 8) no longer flicker. They lie exactly on the desk top, and as separate props both had the same contact lift; a flat prop (every vertex on one plane) now takes 4 units instead of 2 (`near_clip.cpp`, developer `DNTTK_FLAT_PROP_CONTACT=2` for the old rule). Verified offscreen at 180 Hz; user-accepted. Test save: UI slot 12, facing the desk from the far corner (the ladder save it replaced: `research/savestates/d17bl-2/`).

## 2026-11-20 - D17BL, D08A43, D08A47, D08O6 closed out (Done)

- D17BL ([note 518](518-d17bl-eye-room.md)): the sky no longer replaces the world while climbing the UI slot 12 ladder through a ceiling hatch. The portal walk starts in the room the first-person eye is in (`eye_room.inc`, through the camera room's portal planes, then room boxes); the game's room word is untouched. The user's ladder save is back in UI slot 12 (the save it replaced is in `research/savestates/slot11-before-d17bl-restore-20261119/`).
- D08A43 ([note 519](519-d08a43-crystal-slots.md)): a crystal put into OBEY OR DIE's conveyor power slot stays visible in it until taken back (`crystal_slots.inc`, the game's own room lists). New developer console command `warp`.
- D08A47 ([note 520](520-d08a47-holy-hand-grenade-look.md)): the held and thrown Holy Hand Grenade use the gold pickup mesh at the game's own sizes (`hhg_look.inc`).
- D08O6 ([note 521](521-d08o6-breath-restore.md)): OPTIONS > ADVANCED BREATH RESTORE, INSTANT (default) or CLASSIC; profile schema 80.
- Follow-ups accepted the same day: the crystal lies horizontally in the hole, cheated crystals show, Enter on a browsed crystal picks it; the room under the ladder hatch is drawn while the eye is over or beside the opening (caught on the real display with `DNTTK_HOST_VIS_TRACE=1`). All four user-accepted and closed out.

## 2026-11-20 - D20K closed out (Done): grayed options no longer blink

Grayed OPTIONS rows (LIGHTING, LIVE SHADOWS and the others a setting disables) blinked for one frame whenever the shared packet ring (`0x800d67a8`) wrapped inside their text: the dim gave up on such a string. `game_menu.cpp` now dims (and recolors amber headings) across the wrap, with the original glyph routine's own rule. Offscreen 60/120 and a matched 300-frame burst showed the lit frames gone; the user confirmed the fix on the real display and accepted. Modernized only; Vanilla menus unchanged. [D20K](../jobs/menus-ui.md#d20k---grayed-out-options-flicker-while-navigating-the-menu).

## 2026-11-20 - D22P and D08A48 closed out (Done): mission inventory lists only what the level can give

Modernized: a mission item is listed only when the level can give it (a scan of its placed objects, their contents and its enemy records) or Duke has or used it. GOLD AND GUNS's phantom key and the second keys of MINER 69ER and FAMILY JEWELS are gone, also from the statistics screen. Levels without items (HOLY TERROR, GOLD AND GUNS) answer , / . with an empty slot, MISSION NONE and the card NO MISSION ITEMS, heading only (user request). User-accepted and closed out with D22P. [Note 517](517-d22p-gold-and-guns-skeleton-key.md).

## 2026-11-20 - D22P: GOLD AND GUNS skeleton key answered (Needs review)

The mission inventory's SKELETON KEY in GOLD AND GUNS has no pickup and no lock: the game's own name table names it, but nothing in the level gives or takes item 6 and LEVEL03.OVR has no lock code (a leftover). The retail Select screen never shows it; our D08A5 mission inventory does (MISSION 0/1 for good). Fix job D08A48 (game-wide rule: list only items the level can give). Research only, no code changed. [Note 517](517-d22p-gold-and-guns-skeleton-key.md).

## 2026-11-20 - D60 closed out (Done): Family Jewels in any order

[Note 516](516-d60-family-jewels-any-order.md). User accepted. In Modernized the wheel takes the jewels in any order (a held jewel's flag is lent to the item the wheel wants and traded back once in hand; places drive the sockets and the hand). The playtest found that `dnstuff` handed back a jewel already in the wheel (its socket turned blue): the inventory cheats now keep used mission items used, a standing rule (`AGENTS.md`, manual). Vanilla unchanged.

## 2026-11-19 - D60: Family Jewels in any order (Needs playtest)

[Note 516](516-d60-family-jewels-any-order.md). The wheel's order rule is the game's own (LEVEL06 handler `0x800cc338`: item 14 + count). The user's desktop save held only green; the field-laptop save never picked up red. In Modernized a held jewel's flag is lent to the item the wheel wants and traded back once Duke takes it in hand (`jewel_device_rules.h`, `jewel_device.inc`), so the original use runs unchanged; places drive D08A45's sockets and hand. Verified in private offscreen runs (all six orders, Enter's choice, savestates mid-lend and between jewels, Vanilla unchanged); waits for the user's playtest at UI slot 12.

## 2026-11-19 - D23Z closed out (Done); D60 added

[Note 465](465-d23z-emulation-thread-spikes.md) section 7: on the field laptop with main after D23AO and the player's BALANCED 60 settings, no one-off spike is left on the emulation thread; the slow seconds left in the acceptance walks (UI slot 8: 2/2/1, UI slot 9: 0/2/0, UI slot 2: 0/1/0) are sustained heavy views, now D23AQ's. No code changed. User accepted. New backlog job D60 (FAMILY JEWELS device takes the jewels in any order; the user's UI slot 12 save copied to `research/savestates/d60/`, local). The laptop's checkout is on main e95c5fa with a matching build; its older tree is in `git stash` there ("d23z-pre-update-2026-11-19").

## 2026-11-19 - D11E1 closed out (Done): first person kept through a water-plane lapse while swimming

The level 6 moat drops were the camera lease refusing native underwater swim when the per-room water query (`0x8005b85c`, room byte `+0x2e`) returned no water ([note 514](514-d11e1-swim-water-plane-lapse.md)). The presentation lease and the first-person swim eye now follow the native swim states (mode 4/5, 122-133) through such a lapse; movement leases are unchanged. Developer test word `nowater` (held, `DNTTK_TEST_INPUT`) gives a deterministic lapse: first person 3/224 samples before, 226/226 after on the desktop, 213/213 on the field laptop's real screen. Not reproduced naturally; the next lapse logs `[TTK swim] water plane lapsed` with its room and position, and `[TTK lease] inactive` lines now name their inputs.

Playtest accepted on the field laptop (it played very cleanly): three natural lapses, all kept, in room 20 near the moat bottom (y 11932-12694). One unrelated refusal: a pole/chain step-off clip (191 at 8/0) in dry room 42.

State: committed (user-accepted). The field laptop's checkout holds the same sources and a matching build.

## 2026-11-19 - D23AO closed out (Done): main back to the 18 November build, the frame rate never changes

D23AL and D23AN were reverted by the user after the field laptop tests (kept on the local branch `shelved/d23al-d23an`). Main is a139fa3's code (D23AK) plus D23AP (the slot 12 ammo box no longer vanishes, `object_room.inc`) and D23AO: Modernized launches keep the frame rate fixed (`DNTTK_REPLAY_FLOOR=0`, `DNTTK_REPLAY_SHED=0`); where the computer cannot keep up the game runs a little slow instead. The laptop playtest held 60.0 presents a second every minute; the game fell behind to 88-95% speed at nine level 3 spots, which are D23AQ ([note 513](513-d23ao-baseline-revert-fixed-frame-rate.md)). Next: D23AQ.

State: committed (user-accepted).

## 2026-11-18 (night) - D23AI closed out (Done): BALANCED's GPU passes measured; D23AL, D23AM, D23AN added

Each pass of a BALANCED redraw is timed on the GPU (developer `PSX_GPU_PHASES=2`, [note 511](511-d23ai-balanced-gpu-passes-hd5500.md)). Field laptop (HD 5500, real 60 Hz screen, FRAME RATE 60, D23AK defaults): a redraw is 6.0-7.6 ms of GPU, 75-80% lit textured batches; the lighting layer is 1.2-2.0 ms, shadows and exact edges within the spread, the present 0.7 ms. Two exact cuts (a SIMPLE-edges program, D23U's prepass) gained nothing and were not kept. The user's laptop tests: the one 21 fps second (console open before `level 6`) did not reproduce in 11 attempts (D23AM, Monitoring); level 6 and GOLD AND GUNS at UI slot 9 (24 new pictures a second standing, first person) are worker-bound heavy views. The slot 9 view is a narrow tunnel: about 30% of the prop draws and 2 of 5 sleeping stand-ins a frame lie behind walls (outside their room's screen rectangle), so D23AL is now a game-wide hidden-draw rule with exact mesh bounds; D23AN would warp the newest picture for a missed present instead of repeating it.

State: committed (user-accepted). Developer-only code: the GPU pass timing (framework, exported patch), `DNTTK_SLEEP_VIEW_TEST` and `DNTTK_OBJ_RECT_STATS` (off by default; play unchanged). The field laptop's desktop launcher is now "Duke Nukem: Time to Kill" (`recomp/analysis/play/play.sh`, local; a log per launch in `recomp/analysis/play/logs/`). Next: D23AL, then D23AN.

## 2026-11-18 (evening) - D23AK closed out (Done): a lighter redraw worker

The redraw worker is about 30% lighter per picture and exact (word-for-word stream checks, `PSX_RT_VALIDATE`, VRAM dumps): batched host packet writes and reads, the host-vertex record without its hash misses, a lean clip shape, an inline exact `lround`, a settings cache, D23F's fast CPU timing in worker jobs with the device deadline lifted, and D23N5's restore and D23Y10's tracked publish. The render thread may run on either core of a 2-core SMT CPU, hidden redraw-only live frames emit no world objects, and the governor's first fallback wait is 15 s. All six are Modernized defaults in `run.py` (`MODERNIZED_REDRAW_DEFAULTS`; Vanilla unchanged). Field laptop, BALANCED at FRAME RATE 60, third person, all 21 levels: every level's median 59.5-60 new pictures (was down to 30), 70 of 749 s without redraws (was 249 of 744); first person on level 29 is still short (lowest tenth 26-35). One drop when THE REAPER hit Duke was reported once and not reproduced. [Note 510](510-d23ak-what-a-redraw-shares.md).

State: committed from the main checkout (user-accepted as it played). The field laptop's checkout holds the same sources and a matching build; its desktop launcher "TTK D23AK bundle" now plays the normal Modernized launch with a log per launch.

## 2026-11-18 (overnight) - D23AG, D23AF6, D23AJ closed out (Done); D23AH, D23AI Blocked

FRAME RATE now counts new pictures a second (D23AG, launcher schema 79): the original look is ORIGINAL 30 (`original`), `60` is 60 new pictures; a saved `60` becomes `original`, so nothing looks different after the update. On a 180 Hz screen FRAME RATE 60 now presents 60 a second (a D17BH vsync placement fix); 120 and 144 there still exceed their label (D23AG1). The render-thread validator is exact at RELIT with three workers (D23AF6): loading-screen redraws used to inherit lamp levels; every replayed image now starts from no light state. LTO and PGO cut the emulation thread 5-25% but not the redraw worker (D23AH, opt-in proposed). On the field laptop BALANCED 60 reaches 47.5 new pictures (median), SIMPLE 60 59.9 (D23AJ); BALANCED is limited by the single redraw worker and the 15 W package (D23AI), next D23AK. [Note 509](509-d23ag-overnight-chain.md).

State: committed from the main checkout (user accepted). The build-lto / build-pgo directories were removed at the closeout. The field laptop and the TV PC run this source (`rsync -c` of tracked files; the TV PC's last sync includes the worker profile flush). Lab `recomp/analysis/d23ag` on all three machines (census with per-travel validator counters, `CTRL`/`PRES` overrides). Separate `recomp/build-lto` and `recomp/build-pgo` on the desktop and the TV PC (ignored; the player build is `build-local`). Pre-existing failures in six framework runtime tests (not run by CI; the same at HEAD): fps_telemetry_opt_in, host_vertex_depth, interpreter_perf_guards, overlay_pair_dedup_runtime, present_skip_cadence_guard, runtime_perf_diag_guards.

## 2026-11-18 - D23Y5: host-world profile, object coplanar prune (Blocked)

The title's host world at the original 60 on the field laptop is 11-24% of the emulation thread, almost all view-dependent emission ([note 508](508-d23y5-host-world-caches.md)). The object coplanar search now runs its rule only on pairs three exact bounds cannot reject (on by default, developer `DNTTK_COPLANAR_PRUNE=0/2`): 173,329 meshes compared with the full search, 0 differing; `PSX_VRAM_DUMP_DIR` dumps identical off against on. UI 9: 57 -> 55% (search 8.6 -> 3.6%); other scenes unchanged; target not met. D17BL (sky while climbing a ladder, UI slot 12) added, not investigated. Closed out on the user's instruction.

## 2026-11-17/18 (night) - performance chain: D23Y8 retired, D23Y5 Blocked, D23AF3 Needs playtest

Baseline ([note 506](506-d23y-chain-baseline.md)): pure AUTO holds 60 / 60 in DUKE HILL town, FAMILY JEWELS start and UI 2 and 9 on the field laptop and the TV PC; ULTRA 120 on the laptop is GPU- and package-bound. The TV PC runs on the HPET clocksource (6-8% of its emulation thread in clock reads; a host setting). Built behind developer switches, all off ([note 507](507-d23y8-gl-server-d23y5-d23af3.md)): the GL server `PSX_GL_SERVER=1` (exact on the desktop and in Vanilla, not exact on the TV PC with LIGHTING on; no net gain on the laptop; retired and removed on the user's decision, the build byte-identical to before), `PSX_STARVATION_COARSE=1` (-1 to -4 points on the TV PC), `PSX_FORK_WIPE=1` (halves the copy-on-write faults, proven exact) and `PSX_FORK_DEV=1` (forks -35-40% on NVIDIA only). Defaults data for D23N5, D23Y10, D23AF4 in note 507 section 5. Nothing committed.

## 2026-11-17 (night) - D41W: lights present after a load (Done)

After a load the baked lamps (D41M) used to leave the live light list as soon as the bake was read, while the renderer was still uploading the atlas over 9-15 images: those frames had no fixed lamp light at all (DUKE HILL's porch unlit). Now the live lamps light the level until the renderer draws with the bake, and the bake gets there sooner: the upload uses up to 6 ms an image while no bake is shown, the prop lamps' wall checks no longer go 8 a tick, and the renderers' copy is made before the floor grid. Field laptop, RELIT, load to bake on screen: 177-464 ms (592-770 ms before), its real screen 394-411 ms (752-770). The renderer keeps a shown bake until the new one is complete, so a LIGHTING change never drops it. Framework change (`gpu_gl_renderer.c`, `lightmap_store.c`, `mod_plugins.h`) exported to the patch. User-accepted and closed out. [Note 505](505-d41w-lights-after-a-load.md).

State: committed from the main checkout. The field laptop runs the same source (the six changed files copied over and rebuilt 2026-11-17; its checkout is otherwise at 87c7fc6). Lab `recomp/analysis/d41w/` (local): `probe.py` (env LIGHTS, GRADE, RATE, SLOTS, REPS, N, COLD=1 evicts the bake cache, SWITCH for in-play LIGHTING changes, DISPLAYMODE=real), `match.py` (first load against a same-level reload at equal frames), `diff.py`. Old timing for A/B: `EXTRA_ENV=DNTTK_BAKE_WAIT=0,PSX_BAKE_UPLOAD_MS=0`.

## 2026-11-17 (night) - D17BK: no 4:3 frame after a load (Done)

The picture no longer shows 4:3 before 16:9 after a load: back-to-back present shots after savestate loads (from gameplay, the pause menu, the quick load menu, LOAD GAME and the title) and level loads were 16:9 from the first shown frame on the desktop and on the field laptop (offscreen and its real screen, pure AUTO). The user's test on the rebuilt field laptop passed. No code change; which earlier change removed it is not established.

## 2026-11-17 (night) - D17BJ: GOLD AND GUNS cabin shaft shows the sky (Done)

The cabin shaft of UI slot 9 is open at the top with no painted sky face, so it showed black. GOLD AND GUNS (the only painted-sky level) now draws the borrowed Duke Hill sky behind every Modernized frame; only uncovered pixels change (24-view same-camera survey: the cabin opening only). 180 Hz cost unchanged. User-accepted and closed out. [Note 504](504-d17bj-cabin-sky.md).

## 2026-11-17 (evening) - D23AF1, D23AF2, D23AF8 closed out (Done)

State: committed from the main checkout (the user asked for the bake yield on by default too, then accepted); the field laptop and the TV PC run the same source (synced with `rsync -c`, rebuilt). D23AF8 changes the launcher schema to 78 (non-CUSTOM profiles get FRAME RATE AUTO once). D23AF2's reap is on by default in the framework patch. D23AF1's bake yield is on by default too (`DNTTK_BAKE_YIELD=0` off). Evidence and tables: [note 503](503-d23af-campaign-census.md) section 6; lab scripts `next.sh` and `nextanalyze.py` (local, `recomp/analysis/d23af/`).

## 2026-11-17 (night) - D57G iron-ring chandeliers give light closed out (Done)

[Note 436](436-d41l-saloon-light.md) section D57G. Title only: `prop_lights.cpp` (`ring_mesh` signature, kind `prop_light_ring` in `prop_lights.h`; `ring_light` / `ring_fill` tunes and positions; five halos from the candle blocks in `glows`; developer `DNTTK_PROP_LIGHT_RING`, `DNTTK_PROP_LIGHT_RING_FILL`, `DNTTK_PROP_RING_AT`, `DNTTK_PROP_RING_HALO`). Lab `recomp/analysis/d57g/` (local): `cards` = a private copy of UI slot 1 (runtime slot 0), `start`/`do` session, `ab.py` matched before/after against `build-local/...d57g-before`, `perf/lab.py` (D41N lab, CASES=perf2, OFFSCREEN=1, RATE=180, CTRL graphics custom: the ultra grade forces AUTO, which sees 0 Hz offscreen). Accepted at the first-pass tuning and committed. Not seen: rooms 20 and 31 copies and D54 on these props not seen.

## 2026-11-17 (night) - D41Q chandelier flames on their candles closed out (Done)

[Note 436](436-d41l-saloon-light.md) section D41Q. Title only: `prop_lights.cpp` (`candle_at_u` = 26.5/31 of each arm, from texel column u 100; flames flagged `upright`; developer `DNTTK_PROP_FLAMES` takes `candle_at_u candle_y` as fields 6 and 7), `prop_lights.h` (`PropGlow::upright`), `near_clip.cpp` `prop_glows` (upright billboards along the prop's transformed up axis; plain billboards unchanged). Lab `recomp/analysis/d41q/` (local): `cards` slot 10 = under the saloon chandelier, `ab.py` matched before/after against `build-local/...d41q-before`. Limit: an edge-on candle card is invisible, its flame burns alone. Accepted and committed.

## 2026-11-17 - D55A traffic lights in the bake closed out (Done)

[Note 502](502-d55a-traffic-lights-in-the-bake.md). Title: `level_lights.inc` (`signal_state`, `signal_lamp_now`: every signal lamp read each tick, used by the live loop and `lamp_bake_levels`), `lamp_bake.cpp/.h/.inc` (wide charts with channels 4-5 beside them, three ids a float, ranking by light x swing via `lamp_style_swing`, cache key version 6, histogram in the bake log). Framework: the `baked_light()` shader in `gpu_gl_renderer.c` (exported patch, verified on a clean pin). Lab `recomp/analysis/d55a/` (local: `street.py TAG AIM TO` teleports Duke and shoots across the phases, `sweep.py LEVELS` logs each level's bake, `perf.py`). Later the same day the user found bright patches (UI slot 7, OBEY OR DIE): the shader's id decode rounded the empty marker up (`int(x + 0.5)` at 2^24); fixed, see note 502. Accepted and committed from the main checkout; the player build already carries it. Open follow-up: a lens glow for the SIMPLE grade (not on the board).

## 2026-11-17 (early morning) - D08A45 Family Jewel colors closed out (Done; wheel and hand-in included)

[Note 501](501-d08a45-family-jewel-colours.md). Title only: `jewel_colours.inc` (12 ramps at bank x 256-447, y 481; `jewel_frame(mesh)` matches the model of types 854-856 and collects its four CLUTs in first-use order), hook in `near_clip.cpp` after the key card one, `mission_jewel_colours()` and `art_for(name,item)` in the inventory HUD, three icons in `assets/ui/items/`. Developer `DNTTK_JEWEL_COLOURS=original`. Lab `recomp/analysis/d08a45/` (local: `probe.py` cases `dump`, `world`, `grab`, `vanilla`; `gen.py` makes the ramps and icons from the measured palettes). Built in the main checkout; `.claude/settings.local.json` turns the background worktree guard off at the user's request. Wheel (reopened): holder meshes (1632-1634) found by the jewel palettes, sockets by shared vertices, fill order from the previous model; held jewel in the hand-in by `+0x3b9` (equipment 1 or pose 266), as the key cards; probe cases `handin`/`handshots` and `wheel` (UI slot 7 = internal 6, `PRESSES`, `GAP=240`, `BACKOFF=40`).

## 2026-11-16 (late night) - D08A46 colored key cards closed out (Done)

[Note 500](500-d08a46-coloured-keycards.md). Framework (in the exported patch, verified on a clean `08ec704a`): `PSX_MOD_HOST_CLUT_BANK` (16) for `psx_mod_gpu_host_vertex_mode` (the entry point's mode mask is now 5 bits), palette-only second-bank reads (`clut_at`, `v_depth + 8`) in both textured programs, `render_copy` names regenerated. Title: `keycard_colours.inc` (palettes at bank x 256-287, y 480; held card from `player+0x3b8` / `+0x3b9` / pose 266), hook in `near_clip.cpp`, `mission_keycard_colours()` in the inventory HUD; developer `DNTTK_KEYCARD_COLOURS=original`. Built and tested in a worktree, merged to `main` and the player build rebuilt. Test spots: level-0 reader route = slot 10 of `recomp/analysis/d08a28-missing/cards` (walk forward 54 frames, E). Spawned key cards land inside walls when Duke faces a building; turn down the street first.

## 2026-11-16 (night) - D08A44 closed out (Done)

Duke 3D-style night vision look, [note 499](499-d08a44-duke3d-night-vision.md). Framework (in the exported patch, verified on a clean `08ec704a`): `psx_mod_gpu_host_vertex_mode` with `PSX_MOD_HOST_REMAP`, four textured programs (the remap variants bound only for batches holding a remap triangle), `psx_mod_set_present_lut`; developer `PSX_NV_RAMP` ("hi,k" or "off"), `PSX_GL_PROGRAM_DUMP=<dir>` (driver binaries: grep the NVIDIA assembly for `lmem`). Title: `night_vision_look.inc`, developer `DNTTK_NV_TRACE=1`. Lab `recomp/analysis/d08a44/` (local; EDuke32 capture in `eduke32/`). Accepted with the overlay tint (DNTTK_NV_TINT, default 0.93,0.90); DUKE 3D is the default look. Pre-existing, not this job: `ttk-controls-test` stops at `hud_intact()`, `ttk-aim-test` lacks a `psx_mod_replay_active` stub, `ttk-live-env-test` cannot find `SDL.h`.

## 2026-11-16 (overnight) - two lanes closed out: D23N4 decided, D23V3 built, OSD upload cache accepted

User accepted after playing on the field laptop: ultra at 120 played well; it does not hold 120 all the time, but the drops are handled smoothly and no mouse or keyboard latency was felt, and far more frames reach 120 than ever before on the field laptop.

Closed out 2026-11-16 evening: D23AD and D23AE accepted by the user on the field laptop (pure AUTO); D23AB Done. Both remote machines are on the pushed build; their labs (`recomp/analysis/d23ab/`) and the TV PC's `~/ttk-ab/session.env` stay for the next session.

D23AD, 2026-11-16 afternoon ([note 498](498-d23ad-60hz-pacing.md)): 60 Hz screens keep 60 pictures (on by default). Real-display labs: `realab.sh`, `realset.sh`, `fixab.sh` with `xmr.sh` in `recomp/analysis/d23ab/` on the field laptop and the TV PC (the TV PC needs `~/ttk-ab/session.env` from plasmashell's environment, `VIDEODRV=wayland`); both machines also hold `~/ttk-ab/` (side-by-side binaries; private, local).

Three-machine session, 2026-11-16: notes [493](493-d23n5-shared-frame-work-desktop.md)-[497](497-d23v3-three-machines.md). The TV PC (the TV PC) has a checkout in `~/CODE`, a private disc copy, a build and the lab `recomp/analysis/d23ab/` (each machine's lab is local). Real-display checks queued for the user: the TV PC's GRAPHICS AUTO on its TV (the probe fails offscreen) and its 45 pictures at 60 offscreen; DUKE HILL's town at ULTRA and PRETTY at 120 on the field laptop; D23N5 and D23Y10 default on (the user's decision). D23V3 is Blocked on D23AC.

Note [495](495-d23y10-tracked-publish.md) (desktop lane, 2026-11-16): D23Y10 built off: `PSX_PUBLISH_TRACK=1` (tracked publish), `PSX_PUBLISH_TRACK_VERIFY=N` (check). Both D23N5 and D23Y10 use userfaultfd write protection with `PAGEMAP_SCAN` (Linux 6.7+); the parent and the workers each register their own.

Note [493](493-d23n5-shared-frame-work-desktop.md) (desktop lane, 2026-11-16): D23N5 D1 and D2. The framework working tree on the desktop had fallen behind the tracked patch (laptop-lane commits); merged. `PSX_RW_RESTORE=1` (off) restores a worker's image from its written pages (userfaultfd write protection, Linux 6.7+); `PSX_RW_RESTORE_VERIFY=N` checks it; `PSX_RW_IMAGE_STATS=1` counts pages a job changes.

Notes [487](487-d23n4-cost-decision.md) and [489](489-d23n4-repeatable-jobs.md) (desktop lane), [488](488-d23v3-needed-tiles-capture.md), [490](490-d23y5-publish-changed-pages.md), [491](491-d23m3b-shifted-viewport-not-exact.md) and [492](492-d23y5-osd-upload-cache.md) (laptop lane). In the player build: the OSD upload cache (on by default, `PSX_OSD_UPLOAD_CACHE=0` off; about 1.6 points of the emulation thread at 120 on the field laptop), accepted with this play. Off by default: D23V3's needed-tiles capture (`PSX_REPLAY_CAPTURE_NEED=1`, capture 1.05 -> 0.47 ms a game frame; Needs playtest and the default-on decision), D23N4b (Blocked: cannot pay). Reverted with notes: D23M3B (a shifted viewport is not exact on the GPU), changed-page publishing (slower on the laptop). Developer tools new this session: `DNTTK_N4_COST`, `DNTTK_N4_EARLY`, `DNTTK_N4_STATEDIFF`. A third machine is available for measurements (a 4-core Ryzen with Vega 8 graphics, no checkout yet). Next: the user's next performance prompt.

## 2026-11-16 (later) - D23N4b fixes; laptop profiles and measurements

Notes [483](483-d23n4b-exactness-desktop.md) (desktop), [484](484-d23n4b-field-laptop-not-run.md), [485](485-d23y5-d23y8-field-laptop.md), [486](486-d23v3-d23m3b-d23r-measurements.md) (field laptop). D23N4b (still `DNTTK_N4_REBUILD=1`, off) now uses the lean mask `DNTTK_N2_CHECK=201326344` with `DNTTK_N2_WHOLE="1 1"` and one worker. New developer switches: `DNTTK_N4_CURSOR=1` (the arena cursor and more at every hook, printed on a verify-first difference), `DNTTK_N4_SELF=1` (a verified job run in full twice), `DNTTK_N4_OLD_WATER=1` (the superseded stored-flag water tests). Open: N4b costs 6-16% more worker CPU than plain (the first job's capture); three unflagged wrong jobs in the fork proof (water box visits in UI 2, run-alone sprite packets in UI 5); a full UI 5 job is not repeatable while sleeping enemies and object reach draw in the object pass (host state, not identified). Laptop lab `recomp/analysis/d23y6/`: `y5n.sh` (profiles), `sub.py` (a function's callees).

## 2026-11-16 - D23N3, D23N4a and D23N4b on the desktop

[Note 482](482-d23n3-d23n4a-d23n4b-desktop.md). Desktop. `DNTTK_N2_CHECK=268435208 DNTTK_N2_WHOLE="1 1"` runs every piece (new bits 33554432 the object renderer in the copy, 67108864 the D23N4a ports' checks, 134217728 the detectors and the proof line "D23N4a proof"); D23N4b `DNTTK_N4_REBUILD=1` (needs `DNTTK_REPLAY_WORKERS=1` to apply), `DNTTK_N4_VERIFY_FIRST=N`, `DNTTK_N4_DUMP=dir`. Lab `recomp/analysis/d23n2b/` (worktree copy has the new cases `newgame`, `wcpu`, `vshots` and the FAMILY JEWELS start in private slot 11). Careful: in place, host statics of our hooks persist between rebuilds (reset `sm` per rebuild); spliced stream items do not move the recorder's channel. Field laptop (part 2, same session): its checkout is at `8b77275` with this session's patch applied, uncommitted; lab `recomp/analysis/d23n4/` (`lap.sh`); N4b showed no saving beyond run order, default-on: no. Part 3 (D23Y8) not started. Next: N4b's 2-6% in-place differences (start from the dumps and the ordering-table diff of note 482 section 8: one packet allocated otherwise before the flip), a lean capture, fewer false alarms (the actor hit test `0x80076330`). Not committed.

## 2026-11-15 - D23N2B and D23N3 on the desktop; D23N4 groundwork

[Note 481](481-d23n2b-d23n3-d23n4-desktop.md). Desktop. `DNTTK_N2_CHECK=33554184 DNTTK_N2_WHOLE="1 1"` runs every piece (new bits 2097152 weapon mesh, 4194304 Duke's joint sprites, 8388608 particles, 16777216 attach point); `recomp/analysis/d23n2b/n2base.sh` (four views at 180), `sum_n2.py`, `n3align.py`/`n3pk.py` on `DNTTK_N2_DUMP` files, `refs.py`, `callers2.py`, `n3links.py` (all local). Careful: a routine run alone must be dispatched with its real return address (our hooks check `ra`), and its skip range must end where the routine's own hooks end, not at the caller's sp. Next: (1) UI 5's last game-packet differences (`0x38` quads from the game's object-renderer path `0x80010680`, 120 s runs); (2) D23N4: exact ports of the prop frustum test `0x80031584` and the transform's GTE data registers, then detectors at each divergence (section 5) proven with the check before any switch. The lab tools were copied to the desktop lab `recomp/analysis/d23n2b/`. Accepted and closed out; committed.

## 2026-11-15 - D23N2B and D23N3 on the field laptop; D23N4 not switched on

[Note 480](480-d23n2b-d23n3-field-laptop.md). Field laptop. `DNTTK_N2_CHECK=2096904 DNTTK_N2_WHOLE="1 1"` runs every piece; `recomp/analysis/d23y6/n2base.sh` (four views at 180), `sum_n2.py`, `DNTTK_N2_DUMP=dir` with `n3align.py`/`n3pk.py` for packets that differ. Careful: `prev` is the job itself at comparison time (use `earlier_gte`/`earlier_list`). Next: (1) D23N4 needs a later job's culling before its rebuild: where lists diverge is in the `D23N4, routines run alone` line (water tiles, the portal walk's recursion, actor/prop draws, models against sprites); (2) the muzzle flash (`0x800341e4` runs alone but its mesh depth differs) and the scaled weapon mesh (ra `0x80033f44`): our weapon matrix is copied onto the game's stack; (3) watch for the UI 5 worker incident (six jobs, host arena packets against the game's) and a run that draws the line effect (bit 1048576 unverified). The lab scripts are local: copy them from the field laptop's `recomp/analysis/d23y6/` to the desktop lab by hand. Closed out at the user's request; committed.

## 2026-11-15 - D23V2 closed; D23V3 listed

[Note 479](479-d23v2-field-laptop.md). Field laptop. The incremental capture is exact and a third lighter (245 of 512 tiles; the frame bands are rewritten every frame); about 0.55 ms (INFERRED) is the raw mirror and D23V's wide margins. Next (D23V3, Todo, low priority): leave a band's tiles out of the capture where no redraw reads their old contents (check `rp_band_direct` and the band copy's sources first), or cut the mirror and margins; then the same A/B (`recomp/analysis/d23y6/d23v2.sh`, `v2sum.py`). Framework fix in `gl_rt_capture` (the `glCopyImageSubData` check) exported and verified against the pinned framework. User accepted; committed.

## 2026-11-15 - D23T re-checked; D23N2B pieces 9-13; D23V2 built (Needs measurement on the field laptop)

[Note 478](478-d23t-d23n2b-d23v2-desktop.md). Desktop session. D23N2B: `DNTTK_N2_CHECK=65288 DNTTK_N2_WHOLE="1 1"` runs every piece; `DNTTK_N2_SHOWRA=<ra>` dumps a root hook. Next for D23N2B: the rare caller `0x8003437c` (random-yaw attachment on Duke's draw), a host port of the portal walk (piece 13 runs the game's), then D23N3 (the `0x2e` quad and `0x30`/`0x34` effect triangles) and D23N4. D23V2: on the field laptop, A/B `PSX_REPLAY_CAPTURE_INC=0` against the default at 120 and 180 (capture GPU time from `PSX_GPU_PHASES=2`, busy x clock, CPU clock, cadence); exactness `PSX_REPLAY_CAPTURE_CHECK=10`. Framework patch re-exported and verified against the pinned framework (90 files). User check passed; committed.

## 2026-11-15 - D23N2B pieces 6-8 (In progress); D23N3 listed; D23N4 not switched on

[Note 477](477-d23n2b-whole-later-job.md). Desktop session. Developer code in `recomp/src/ttk/redraw_n2.inc` (`DNTTK_N2_CHECK` bits 256 table rebuild, 512 stack matrices, 1024 whole later job, 2048 transform effects; `DNTTK_N2_WHOLE="S C"`) and `redraw_check.inc` (the earlier job's stream kept, `n2_finish`, the flip CPU passed). No framework change. Next (resumable, in order of jobs blocked): host ports of the small-model projection `0x8002d848` with its face emitters and of the water grid `0x8002ef90`, then the room walk and sky backdrop differences, then D23N3's two packet kinds; D23N4 only after that. Lab (local): `recomp/analysis/d23n2b/` (`lab.py` case `cad`, `sum_n2.py`; `build-local/ab/d23n2b-before|now` for A/B).

## 2026-11-15 - D23V closed

D23V closed after the user's playtest (it played well). Next: D23N2B piece 6 (run `0x80098204` after a later job's pose patches), then D23N3/D23N4; D23V2 is ready.

## 2026-11-15 - D23V built (Needs playtest); D23N2B piece 6; D23Y7 and D23AA Blocked (measured)

[Note 476](476-d23v-d23n2b-d23y7-d23aa-field-laptop.md). Field laptop session. Built (framework, exported, verified against the pinned commit): `rp_band_direct` (a redraw's band: margins from the wide surface, center from the canonical surface) and the margins-only wide capture in `gl_rt_capture`; developer `PSX_REPLAY_BAND_DIRECT=0`, `PSX_REPLAY_CAPTURE_MARGINS=0`, and `PSX_GL_DEV_SKIP` bits 128-1024 (capture copies, fills and wide clears in redraws, flats, the presents' quad). `redraw_n2.inc`: piece 6 counts in `DNTTK_N2_CHECK` bit 64. Needs the user's look: nothing should change in the picture at 120/180; on the laptop UI 8 and 9 should step to 30 less often. Next: D23N2B (run `0x80098204` after a later job's pose patches, note 476 section 3), D23V2; D23Y7 and D23AA wait on D23N4. Lab (local): `recomp/analysis/d23y6/` (`d23vb.sh`, `vsum.py`, cases `seq`, `polys`, `objs`; FAMILY JEWELS start in private slot 11 of the lab card copy).

## 2026-11-15 - D17BH closed; test_primitive_trace fixed

User accepted. D17BH is Done. The local-only `test_primitive_trace` failure is fixed (test fixture and an out-of-date quad assertion; no game code changed): 259 local tests pass.

## 2026-11-15 - D17BH built (Needs playtest)

The translucent stripes were tear lines: redraw presents above 60 always swapped immediately, whatever VSYNC said, and exclusive fullscreen is not composited; a pacer at the panel's rate held the lines almost still. VSYNC (on/off/adaptive) now applies up to the display rate, with presents placed mid-refresh (framework patch). Real display, exclusive 180 Hz: 178 presents/s, game 60, 1-2 % of presents one refresh late; plain vsync had fallen to 96. D50G ruled out. Vanilla unchanged. Needs the user's eyes: no stripes in play and after loads ([note 475](475-d17bh-redraw-vsync.md)).

## 2026-11-15 - D50G closed

User accepted. D50G is Done.

## 2026-11-15 - D50G built (Needs playtest)

The RESISTANCE IS FEUDAL death freeze (GPU at 100 %, a field every few seconds): the D17BF sleeping-enemy draw restored the whole render context, rewinding the packet ring cursor over the stand-ins' linked packets; links landed mid-packet and the DMA walker looped to its node cap. Now the cursor is kept (`recomp/src/ttk/sleeping_enemies.inc`). Lab at the user's UI slot 6 spot: 0 bad lists in 11,400 (was broken by list ~1,800 every run); stand-ins drawn intact. Optional DMA loop guard left for the user. Job: D50G in `jobs/campaign-performance.md`.

## 2026-11-14 - D23Y9 canceled, D23N2B piece 5 exact, D41V added

[Note 474](474-d23y9-d23n2b-field-laptop.md). Session on the field laptop (D23Y9, then D23V, then D23N2B-N4), paused for the user's playtest and closed out at their request.
- D23Y9 (added, then Canceled): at the player's settings at 120 on the real display, 1x holds 60 even pictures in DUKE HILL's town and start and UI slots 2, 8 and 9; 2x steps to 30 in the town, UI 8 and UI 9, power-bound (GPU 69-76% busy, but its share of the 15 W package lowers the CPU clock). DYNAMIC RESOLUTION was built (live rescale between presents, exact pictures) and measured (the town held 60, but it also lowered the resolution in scenes that hold 60 at 2x), then removed. The user did not want the game degraded that way and asked for it to be reverted and removed from the board. Framework patch identical to before; profile schema 76 drops the retired key.
- D23N2B piece 5 exact: the sky's three camera-built matrices and `0x8003133c` (an object's yaw matrix, not the camera's) built in host code, 0 differ in UI 2, 8, 9 and DUKE HILL's town (developer `DNTTK_N2_CHECK=128`). In progress.
- From the user's playtest: a LIGHTING change at FRAME RATE 120 now reaches the redraw workers when OPTIONS is left (it showed only after a relaunch); with DRAW DISTANCE ORIGINAL no lighting effect works (measured), so OPTIONS grays out LIGHTING, LIVE SHADOWS, MODEL SHADOWS and GLOWS there, and the fix is the new backlog job [D41V](../jobs/lighting.md#d41v---lighting-with-draw-distance-original).
- D23V not started; D23N3 and D23N4 not reached.

Next: the user's choice. Resumable: D23N2B (what differs in `0x80033584` and the other transform callers, piece 4c's hook lists, then note 456 section 6; note 474 section 6), D23V (the GPU floor, the offscreen skip-and-measure script `recomp/analysis/d23y6/d23v.sh` is written, not run), D41V. Lab: `recomp/analysis/d23y6/` (`comb3.py`, `d23y9.sh`). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-14 - D41U closed

User accepted. D41U is Done ([note 473](473-d41u-blast-chain-audio.md)).

## 2026-11-14 - D41U built (Needs playtest)

[Note 473](473-d41u-blast-chain-audio.md). An explosion chain sounds as one blast, game-wide and decided live: the first blast plays at once, barrels joining within 0.5 s and 4500 units merge into its voice, the chain's next stage adds one deeper rumble, a longer chain bangs again; rockets in a row each bang. 20 bunched barrels: 2 barrel voices instead of 20, 6 SPU voices in use instead of all 24, no clipping. Needs the user's playtest (RESISTANCE IS FEUDAL, MINER 69ER), especially whether the chain is big enough (knobs in note 473 section 5). Console `chainsound off|on` compares. Lab: `recomp/analysis/d50e/lab.py` case `snd` (`N`, `BT`, `WEAPON=5` for the RPG, `CON` console lines).

## 2026-11-14 - D50E and D41T closed

User accepted. D50E and D41T are Done ([note 472](472-d50e-d41t-barrel-chains.md)). D41U (explosion chain audio, the same consolidation for sound) added as Todo.

Next: the user's choice; D41U was asked for next.

## 2026-11-14 - D50E and D41T built (Needs playtest)

[Note 472](472-d50e-d41t-barrel-chains.md). D50E: the barrel crash (shadow classifier loop past the 32-light table) fixed in the framework and exported; reproduced on the old loop and clean on the fix in a 32-light lab. D41T: one light per explosion chain game-wide, no blast shadows, dark lights leave the list, the 32 most important kept, one rebuild a tick; 180 Hz chain GPU rise +2.4 points against +9.8. Needs the user's playtest in the RESISTANCE IS FEUDAL barrel room (also after a load) and MINER 69ER; the field laptop measurement remains.

Next: the user's playtest of D50E and D41T. The lab (`recomp/analysis/d50e/lab.py`, cases `newgame`, `fill32`, `chain2`, `chainperf`, `barreltypes`) has its own cards; `spawn 944` (level 7) and `spawn 299` (level 2) make barrels.

## 2026-11-14 - D41P2 and D41S closed

User accepted. D41P2 and D41S are Done (note 471 sections 1, 2 and 2a). D41S3 holds the pause menu frame and the real-display cost at 120. D23N2B stays In progress.

Next: the user's choice. Resumable: D41S3 (pause menu frame shadows, the real-display cost at 120), D23N2B (camera matrices rebuilt on the host, then note 456 section 6), D41Q.

## 2026-11-14 - D41S2: playtest fixes, MODEL SHADOWS ROUND, D41S cost redone

[Note 471](471-d41p2-d41s-d23n2b-field-laptop.md) section 2a. User playtest: D41P2's baked lamps confirmed, the flamethrower glow works, settings kept after a relaunch. MODEL SHADOWS and GLOWS now apply on leaving the screen (the replay workers are restarted). New MODEL SHADOWS ROUND: a dark oval under each enemy like Duke's own. The first D41S cost runs were void because the launcher overrode the lab's switches. Redone offscreen at 180: SHAPE, ROUND and glows are each within the noise (at most 1.3%). The real-display check at 120 is still to do. Both jobs Needs playtest.

Next: the user retests MODEL SHADOWS SHAPE / ROUND / OFF switching in the menu and ROUND's look; the D41S real-display A/B at 120 (set the modes with the lab's `CTRL`, not `LAB_` switches) when the user is away; the pause menu frame without model shadows.

## 2026-11-14 - D41P2 and D41S built (Needs playtest), D23N2B pieces 4c and 4d

[Note 471](471-d41p2-d41s-d23n2b-field-laptop.md). Session on the field laptop: the D41P follow-up, then D41S, then D23N2B. D41P2 added to the board and built: measured first (the census found flat prop faces and meshes with no floor, not water, still on the live lamps); they take the floor's bake and the fixed lamps leave the live light list (no shadow maps); GPU at the player's LIVE SHADOWS OFF within the noise, at SIMPLE UI 2 -7.7% and UI 8 -6.5%; pictures 0-1.3% of pixels, wall shadows unchanged. D41S built: OPTIONS > DISPLAY > MODEL SHADOWS and GLOWS for LIVE SHADOWS OFF (planar enemy shadows with a ground check, halos at flames and bolts), `--model-shadows`, `--glows`, profile schema 75, manual; at 120 game frames unchanged, GPU within the noise. D23N2B: piece 4c (from the earlier job's record) exact, piece 4d (the other transform callers) measured; handoff in the note. Local tests 259 OK; nothing committed.

Next: the user's playtest of D41P2 (Duke, enemies and props walking through lamp pools at their settings; LIVE SHADOWS SIMPLE and SHARP for blasts) and D41S (OPTIONS > DISPLAY > MODEL SHADOWS and GLOWS with LIVE SHADOWS OFF: enemies on floors, ledges and slopes; flamethrower and bolts); the menu rows were not driven by eye. Resumable: D23N2B (note 471 section 3: host builds of the sky's and `0x8003133c`'s matrices first); a GL renderer fix for the mask-bit stencil would allow D41S's E6 bracket (developer `DNTTK_SHADE_MASK=1`). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-14 - D41R and D41P closed: the next performance step

User accepted as the next incremental performance step. D41R (LIVE SHADOWS OFF) and D41P (models lit from the floor's bake) Done; [note 470](470-d41r-d41p-d23y8-field-laptop.md). D23Y5, D23Y7 and D23Y8 stay Blocked with their measurements, D23N2B In progress (piece 4b exact), D41S proposed.

Next: the user's choice. Resumable: D41P's follow-up (unbaked surfaces from the bake, then no maps for baked lamps); D41S; D23N2B (note 456 section 6); D23Y8's plan (note 470 section 3). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-14 - D41R and D41P built (Needs playtest), D23Y8/D23Y5/D23Y7 measured (Blocked), D23N2B piece 4b exact

[Note 470](470-d41r-d41p-d23y8-field-laptop.md). Session on the field laptop: D41R, D41P, D23Y8, then re-measure D23Y5 and D23Y7, then D23N2B. D41R Needs playtest: LIVE SHADOWS OFF (menu, `--shadow-edges off`, console, manual); measured first, DUKE HILL's town held at 60 game lowest tenth 51.7 -> 56.5. D41P Needs playtest: fixed-lamp shading of models measured (up to 12% of the GPU scene work), built Quake-style: each model takes the bake of the floor under it (framework: one corner entry, exported); GPU per redraw UI slot 8 -9.9%, pictures 0-0.9% changed. D23Y8 Blocked (measured): only about 9 points of the emulation thread could move to a GPU thread, not enough for D23Y5; not built. D23Y5 Blocked (re-measured 57-64%). D23Y7 Blocked (re-measured): DUKE HILL's start meets the target with SIMPLE and OFF, the town still steps to 30. D23N2B piece 4b: our D36 joint callbacks from a later job's start give every joint matrix word for word (34,584 of 34,584). Research: how the Quake and Hexen II ports on the laptop light it; proposed D41S (planar model shadows and glows). Earlier session's work committed locally as a return point (user request); this session's work not committed.

Next: the user's playtest of D41R (OPTIONS > DISPLAY > LIVE SHADOWS OFF, DUKE HILL's town) and D41P (models through lamp pools); the menu row was not driven in the lab. Resumable: D41P's follow-up (the unbaked surfaces from the bake too, then no maps for baked lamps, measured -5% to -8%); D23N2B (the joint check from the earlier job's record, the other transform callers, note 456 section 6); D23Y8's plan in note 470 section 3; proposed D41S. Lab: `recomp/analysis/d23y6/` (`d41p.sh`, `d41p2.sh`, `d23y8_split.py`, cases `d41r`, `menu2`). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-14 - D23Y7 and D23Y5 Blocked (measured), D23N2B piece 4a; D23Y8 proposed

[Note 469](469-d23y7-d23y5-d23n2b-field-laptop.md). Session on the field laptop: D23Y7, D23Y5 and D23N2B, without changing pictures or behavior; Vanilla unchanged. No player-facing change; the framework is unchanged. D23Y7: DUKE HILL savestates added to the lab's private card copy; at the player's settings the level start holds 60 even pictures (game lowest tenth 58.8, 0 rate changes), the open town from UI slot 5 steps to 30 (4-5 changes a walk) because at 60 redraws the 15 W package takes the CPU to 2.0 GHz (GPU busy 79%; lights off: game lowest tenth 57.1; 1x: 59.1). The D23U prepass, an exact incremental snapshot capture and two present-path cuts showed no measurable gain and were taken out; D23Y6's cap, placement and one worker kept by A/B. Blocked. D23Y5: UI slot 2 at the original 60 57-59% of a core; spread shares (GPU commands 13.7%, host emission 11%, presentation 6.4%, memory access 11%); exact cuts no gain; Blocked, structural step proposed as [D23Y8](../jobs/campaign-performance.md#d23y8---emulated-gpu-commands-on-their-own-thread). D23N2B: new developer check (bit 8): most matrices built in a later job are Duke's joints; all entries as at the job start, every matrix the transform reads comes from our D36 code (UI slots 2, 8, 9); In progress. Local CI run; nothing committed.

Next: the user's choice. Measured options for DUKE HILL at 120 on this laptop: dynamic LIGHTING off (game lowest tenth 57.1 at a steady 60 in the heavy view) or 1x (59.1); otherwise D23N2B (resume: the inputs our D36 joint callbacks read at a later job's start, then those callbacks run from the start and compared word for word) and D23Y8 (GPU command thread). Lab: `recomp/analysis/d23y6/` (DUKE HILL in private slots 10 and 4; `comb2.py` names them DH and DH5; `incl.py`; the reverted experiments as `d23y7-*` patches). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-14 - D23Y6 closed: FRAME RATE 120 plays on the field laptop

User accepted: fully playable with a few short dips (such as on DUKE HILL), the best overall performance on TIME TO KILL; the user wants to revisit it later for more. D23Y6 Done ([note 468](468-d23y6-120-on-the-field-laptop.md)); their session logs: TIME TO KILL about 12 minutes at 60 pictures a second (median), DUKE HILL stepping to 30 and twice to the original presentation. New job [D23Y7](../jobs/campaign-performance.md#d23y7---the-remaining-dips-at-120-duke-hill) for DUKE HILL's dips; D23Y5 and D23N2B-N4 stay the deeper cuts. Committed with the session's earlier uncommitted work (D23Z, Needs playtest; D23Y4, Blocked; the late warp's removal, D23Y2/D23Y3 Canceled), which the accepted build contains.

## 2026-11-14 - D23Y6: FRAME RATE 120 on the field laptop (built; accepted and closed 2026-11-14)

[Note 468](468-d23y6-120-on-the-field-laptop.md). Session: D23Y6. The regression: tonight's sessions were UI slot 2 (level 6), the 13:16 playtest Gold and Guns (level 3); A/B at 120 showed the D23Z pacer sleep and asynchronous snapshot within the run-to-run spread, so they stay; the jerk was the governor swinging between 120, 60 and an uneven 40 on the 60 Hz panel. Built: a FRAME RATE above the display's refresh presents at the display's rate (developer `DNTTK_DISPLAY_CAP=0`); the governor's last step keeps 30 even presents and its slow seconds accumulate to the D23Y1 fallback; D23Y4 placement on by default on 2-core SMT CPUs with one redraw worker; SIMPLE renders at 2x (AUTO still BALANCED here). Measured at 120, real display, interleaved runs: SIMPLE game lowest tenth 59.0-59.2 and presents 59 in Gold and Guns and UI slots 2, 8 and 9 with no rate changes (before 53.9-56.8, spells at 40, 2.5-4.5 changes a walk); BALANCED the same in three scenes, one even-30 spell a walk in UI slot 9; PRETTY GPU-bound (even 30 or the original, game lowest tenth 54-59, before 31-53). Vanilla paused shots identical. Local tests 258 OK; nothing committed.

Next: the user's playtest at FRAME RATE 120 (GRAPHICS SIMPLE, then their own settings): `python3 recomp/tools/local/run.py --graphics simple --frame-rate 120` (saves those preferences). Developer switches to compare: `DNTTK_DISPLAY_CAP=0`, `PSX_PLACEMENT=0`, `DNTTK_REPLAY_WORKERS=3`. Lab: `recomp/analysis/d23y6/` (`abc.sh`, `comb2.py`, `final.sh`).

## 2026-11-13 - Late warp canceled; D23Y6 is next (not closed out)

The user rejected the warp outright and set the goal of playable 120 fps on this laptop, even at simple settings; the simple profile should ideally be 2x (1x looked poor); 120 fps sort of worked but felt jerkier than in the GOLD AND GUNS playtest a few hours earlier; the work stayed open. D23Y2 and D23Y3 canceled; the warp code, `--late-warp` and its manual entry removed (patch re-exported, local tests 258 OK). Also this session: the user's screen recorder (GPU Screen Recorder, Flatpak) aborted a few seconds into recordings inside Intel's iHD VA-API driver on the HD 5500; its CPU encoder avoids it. New job [D23Y6](../jobs/campaign-performance.md#d23y6---120-fps-playable-on-the-field-laptop-simple-at-2x): the 120 regression first (suspect the D23Z pacer sleep under load), SIMPLE at 2x, then 120 playable at SIMPLE. D23Z (Needs playtest) and D23Y4 (Blocked) stay as they are; nothing committed.

## 2026-11-13 - D23Y2: the warp's stutter found and fixed (needs retest)

Steady-turn shots offscreen reproduced the user's stutter: some presents jumped 30-35 pixels back. The game draws a buffer's next frame while that buffer's image is still presented, so the warp's world layer and final image came from different frames and those presents fell back to the unwarped picture. Fixed with three world layers and the final image frozen at its flip; no backward steps afterwards. [Note 467](467-d23y2-late-warp.md) section 9.

## 2026-11-13 - D23Y2 playtest: late warp unplayable; FRAME RATE 120 playable

The user found late warp unplayable (heavy stutter and glitches); FRAME RATE 120 with the normal settings felt like 60 fps should, playable but with room to be smoother. Checked: host quiet; at 3x the warp session's game ran at 44-46 frames a second and 29% of presents were refused (snap back); lab turns show the warp running 5-20 degrees ahead of the image (the game's ~100 ms pipeline), so wide edges are uncovered. [Note 467](467-d23y2-late-warp.md) and the manual corrected. The 120 session's governor held 44-46 redrawn pictures a second.

## 2026-11-13 - D23Y2: late warp research spike (Needs playtest, experimental)

[Note 467](467-d23y2-late-warp.md). Built as an experimental launch option, off by default: `python3 recomp/tools/local/run.py --late-warp 120` (this launch only, Modernized). Each picture re-points the newest game image's world layer at the newest mouse look on the GPU (rotation only), with the weapon and HUD as drawn; no redraw workers. Checked against real turns (3 and 10 degrees: within 2 pixels). On the field laptop at 2x: 120 pictures a second, game frames 60, GPU 73-77%, all threads 67-78%; input to picture from 110-119 ms to about 20 ms (30 ms at the user's 3x, where the GPU is too slow for 120). Artifacts listed (edges on turns, world at 30 images a second, no warp without the weapon on screen, a 1-pixel pitch offset). D23Y3 decides the player build. Manual updated.

## 2026-11-13 - D23Y4: thread placement on 2 cores (Blocked, measured)

[Note 466](466-d23y4-thread-placement.md). Built developer `PSX_PLACEMENT=1`: the emulation thread on one core, redraw workers and render threads on the other (checked: CPUs 0-1 against 2-3). Redraws at 60 on the field laptop, the user's 3x Relit settings, five interleaved runs per configuration in UI slots 2, 8 and 9: lowest tenth of game frames 55.2 (default), 55.3 (placement), 56.2 (placement, one worker); per-run spread 37-59 in each; none reaches 57. With redraws all threads run at 120-126% and the 15 W package drops the clock to 2.3-2.5 GHz, so the emulation thread falls behind wherever the workers run. Not shipped as the default; less redraw work (D23Y2, D23N, D23Y5) is the way.

## 2026-11-13 - D23Z: the emulation thread's one-off spikes (Needs playtest)

Session on the field laptop: D23Z, D23Y4 and D23Y2, for as much performance as possible from this 2-core laptop at the user's current settings. [Note 465](465-d23z-emulation-thread-spikes.md): measured with interleaved 30 s walks of UI slots 2, 8 and 9 (3x Relit, the real display) and new developer tools (`DNTTK_SPIKE_TRACE`, `PSX_PROF_FRAMES`). The neon-sign snapshot now reads VRAM back without waiting for the GPU (13-15 -> 4-5 ms on the game thread); the frame pacer sleeps instead of spinning its last 2 ms (the emulation thread 71% -> 66% in UI slot 8; UI slot 8's slow seconds 1 in 6 runs). Handovers and Relit room changes were not spikes. The overclock pause stays at the first slow second: waiting for a second made the worst seconds deeper (UI slot 9: 39 game frames instead of 52). The one slow second left in UI slots 2 and 9 is their heaviest view after the load, not an event: written into D23Y5's log ([campaign-performance](../jobs/campaign-performance.md#d23y5---a-lighter-emulation-thread)). Pictures: 0 differing pixels against the old paths. Vanilla unchanged.

## 2026-11-13 - D08Z10 closed: MANUAL jump is the Modernized default

The field laptop's legacy-feeling jumps were its fresh profile's JUMP ASSISTED (the old launcher default), not a hardware bug. New and reset Modernized profiles now use MANUAL, and confirming CONTROL SCHEME MODERN / LEGACY sets JUMP MANUAL / ASSISTED; saved choices are kept, Vanilla unchanged. User-accepted. [D08Z10](../jobs/traversal.md#d08z10---manual-jump-is-the-modernized-default).

## 2026-11-13 - D23X, D23P2, D23Y and D23Y1 closed; GEOMETRY and TEXTURES default to CORRECTED

User accepted on the field laptop: fully playable there at the current settings and quality; further efficiency work wanted later. D23X (present at the flip, VSYNC), D23P2 (GRAPHICS grades and AUTO), D23Y (research and plan, [note 463](463-d23y-120-on-two-cores.md)) and D23Y1 (game speed first) are Done; GEOMETRY and TEXTURES now default to CORRECTED for new and reset Modernized profiles (saved choices kept; Vanilla and the software renderer stay Original). Further efficiency on 2 cores continues in D23Y2-D23Y5 (D23Y2, the late warp, first).

## 2026-11-13 - D23X, D23P2 (Needs playtest), D23Y research and plan (Needs review), D23Y1 built

Session on the field laptop (all of these jobs; Quake Alkaline, Hexen 2 and the Brutalist Jam suggested as references).
- D23X ([note 462](462-d23x-input-latency.md)): input to picture measured with a camera-free probe. Ours 129-135 ms at the original 60 whatever the vsync or window mode; EDuke32 22, Brutalist Jam about 35, UZDoom 40, Alkaline about 52. Traced: the game's 30 Hz logic and two frames of its own buffering are most of it (same with Classic); ours added a field by presenting before the game's flip. Built: present at the flip (Modernized; 113-119 ms with vsync off) and OPTIONS > DISPLAY > VSYNC ON / OFF / ADAPTIVE (live). The late camera halves the latency (66 ms at 60), which on 2 cores is D23Y.
- D23Y ([note 463](463-d23y-120-on-two-cores.md)): the 15 W package is the wall: redraws push all threads from about 65% to 120-290% and the clock from 3.1 GHz to 1.2-2.3, so the game slows; a redraw costs 23-30 ms of worker CPU here. EDuke32 holds 120 on one thread; UZDoom with the user's settings is GPU-bound at about 70. Plan: D23Y1 (built: the governor's last step is the original presentation, so a fixed 120 plays at 60 game frames after 10 s instead of 43-56), D23Y2-Y3 a GPU late warp for in-between presents, D23Y4 thread placement, D23Y5 a lighter emulation thread.
- D23P2 ([note 464](464-d23p2-graphics-profiles.md)): OPTIONS > DISPLAY > GRAPHICS SIMPLE / BALANCED / PRETTY / ULTRA, AUTO (from the D23W probe: BALANCED on the laptop) and CUSTOM; schema 74 (old profiles become CUSTOM); measured per grade in UI slots 2, 8 and 9.
Tests: 256 local (4 skipped), profile tests 141. Vanilla unchanged (no flip present, no vsync or graphics settings).

## 2026-11-13 - D23W closed; D23X, D23Y, D23Z on the board; D23P2 gets four graphics profiles

User after playing their settings on the field laptop: it played well with slight latency; 120 looked much smoother but stuttered until play became unplayable; user accepted the work. D23W Done ([note 461](461-d23w-field-laptop.md)): AUTO and DISPLAY keep 2-core machines on the original 60 presentation, AUTO internal resolution from a GPU probe, about 2 ms less GPU a frame around the scene, the walking jump at a step. Backlog, not started: D23X (input latency and a vsync choice), D23Y (120 fps on 2-core hardware: deep research, then child jobs; reference: Ancient Aliens, EDuke32 and Half-Life reach 120 on the laptop), D23Z (one-off CPU spikes on the emulation thread); D23P2 now asks for four graphics profiles with AUTO choosing one.

## 2026-11-13 - D23W second pass: DISPLAY capped too, 2 ms less GPU a frame, walking jump at a step (Needs playtest)

The user's settings (DISPLAY, 3x, Relit, first person) on the field laptop. DISPLAY had brought the replay path back (17-56 game frames a second in their session); it now takes AUTO's CPU cap. Mesa `INTEL_MEASURE` showed about 3.6 ms of GPU a frame around the scene; the hold-last drawable copy now runs only for rewind or netplay, the widescreen center copy covers the band its caller reads, and a pillarboxed present clears only its bars (picture unchanged; opening and bars checked). Lowest tenth 56/55/55 -> 58/59/58 in UI slots 2/8/9, GPU busy 80/78/75% -> 72/73/68%; UZDoom on Ancient Aliens with the user's settings: 62% GPU. Remaining dips are one-off CPU events. A walking jump at a step had become the original running (long) jump; fixed. [Note 461](461-d23w-field-laptop.md) section 6.

## 2026-11-12 - D23W on the field laptop: AUTO no longer slows weak laptops; AUTO resolution (Needs playtest)

First build and measurement on the user's field laptop (i7-5600U: 2 cores, 4 threads; Intel HD Graphics 5500; 1080p 60 Hz), [note 461](461-d23w-field-laptop.md). The user's first play of a fresh install ran very badly. Measured: AUTO counted 4 logical CPUs and kept the replay path on, so the game itself ran at about 33 frames a second (half speed) with 14 audio underruns in 25 s; a fixed 60 held 60. Built: AUTO counts physical cores too (2 or fewer cap it at 60) and an AUTO capped at 60 is the original presentation, as a fixed 60 (framework `render_thread.c`, `replay_rate.h`; `frame_replay.cpp`); `--gpu-probe` (new `gpu_probe.c`) times a synthetic 4x frame and the launcher (`gpu_auto.py`) picks the internal scale from it, cached per GPU and build; internal scale AUTO (0) is the new Modernized default, also in OPTIONS > DISPLAY > RESOLUTION. Here the probe reads 6.3-6.9 ms and picks 2x (4x dipped to 41, 3x to 42 on the real display). Fresh install on the real display afterwards: 60 game frames and 60 pictures a second in UI slots 2, 8 and 9, no underrun, GPU busy 65-71%. The D23U prepass made no measurable difference here and stays off. Vanilla unchanged (1x, fixed 60, no probe). Also: `run.py` no longer warns on Python 3.14. Waits for the user's play of the new defaults on the laptop.

## 2026-11-12 - D23T, D23U and D23M3 closed; CI green again; D23W on the board

User after playing with `PSX_GL_ZPREPASS=1`: smooth, GPU at most 42%, the water fine, 10 minutes in third person played well; user accepted. D23T ([note 458](458-d23t-object-renderer-short-pass.md)), D23U ([note 459](459-d23u-opaque-depth-prepass.md), off by default until D23W) and D23M3 ([note 460](460-d23m3-output-sized-redraws.md), build in D23M3B) Done. The two stale CI unit tests are fixed and the skill now checks GitHub's CI at every invocation and after every push. Next: D23W on the user's field laptop.

## 2026-11-12 - D23T, D23U, D23M3 (Needs review); D23M3B, D23V added

D23T ([note 458](458-d23t-object-renderer-short-pass.md)): the object renderer no longer projects meshes our host code emptied; it gets its last two vertex triples (a bare null mesh is not exact: its leftovers are read), proven exact over 9,824 forked and compared jobs; workers 1-2 points of a core lighter, 0.10-0.19 ms a job. D23U ([note 459](459-d23u-opaque-depth-prepass.md)): exact depth prepass for opaque host-depth runs, about 1.5 points of whole GPU less in UI slot 8 and none in UI slot 2; off by default (`PSX_GL_ZPREPASS=1`); with no textured scene drawn the GPU is still 14.4-19.2% busy at 180 Hz (new D23V). D23M3 ([note 460](460-d23m3-output-sized-redraws.md)): measured below the noise; design written, build is D23M3B after D23V. Pictures exact (`PSX_REPLAY_VALIDATE_ZPRE`, `PSX_RT_VALIDATE` 691 of 691), Vanilla screenshots byte-identical.

## 2026-11-12 - D23M2 and D23N2 closed

User after playing UI slots 9 and 1: performance and gameplay right in both; the GPU still reaches 49% for a very short time in the heaviest part of UI slot 9, with no effect on play; user accepted. D23M2 ([note 457](457-d23m2-shared-snapshot-redraws.md)) and D23N2 ([note 456](456-d23n2-transform-camera-visibility.md)) Done; follow-ups D23M3, D23U, D23N2B and D23T on the board.

## 2026-11-12 - D23N2 pieces 1-3 (Needs review); D23M2 (Needs playtest)

D23N2 ([note 456](456-d23n2-transform-camera-visibility.md)): a later redraw job's transforms (host port of `0x800292a0`, about 1.13 million calls exact), camera and room visibility (the game's portal walk run at the job start, 12,190 of 12,190 jobs exact) are now predicted and checked (`DNTTK_N2_CHECK`); only 5.9% of a job's game code is reusable as it is, so the rest of the rebuild (D23N2B) needs host versions of the camera-dependent routines. D23M2 ([note 457](457-d23m2-shared-snapshot-redraws.md)): render threads load snapshot tiles on first touch instead of copying about 60 MB per frame, repeated uploads (all 7 a redraw) are skipped exactly, the capture is color-only while the stencil is stale; pictures exact, whole GPU 0.8-1.8 points lower at 180 Hz, CPU unchanged; a third less a redraw is not met. New jobs: D23N2B, D23M3 (output-sized target), D23T (object renderer projects emptied meshes, 6-8% of a job), D23U (front-to-back opaque drawing, 2.8-2.9x overdraw measured). Playtest for D23M2: 180 Hz in UI slots 9 and 1, first and third person.

## 2026-11-12 - D23L and D23N1 closed; D23N2 inventory; D41P, D41Q on the board

User playtest on the real display after both: smooth throughout, no gameplay problems; btop 25-30% GPU on average, 50% for about a second in one area of UI slot 9, up to 40% in Family Jewels' larger views. D23L ([note 453](453-d23l-compositor.md)): windowed costs 4.8-5.0 GPU points over fullscreen, EDuke32's window of the same size 3.7-6.3: the desktop compositor's cost, equal for both; GAME_MANUAL says a maximized window is still composited. D23N1 ([note 454](454-d23n1-capture-and-rebuild.md)): a redraw job is recorded and rebuilt without the game's code, word for word identical over about 12,000 jobs (developer check `DNTTK_N1_CHECK`); redraws now hold one draw clock and one lamp bake table each. D23N2 ([note 455](455-d23n2-what-a-later-job-changes.md)): the camera drives the game's whole view pipeline; plan and next step recorded. D41P (soft shadow still seen on Duke's gun) and D41Q (chandelier flames off their candles) are Todo.

## 2026-11-12 - D23Q and D41M closed

User after playing on the real display: save and load fine (D23Q, no abort after early loads); the highest btop reading on slot 2 was 40%; the first-visit bake switch (level 3 bake deleted, UI slot 9) showed no hitch, everything worked and gameplay was clean (D41M). Both Done; closeout authorized. Notes [452](452-d23q-restart-stall.md) and [446](446-d41m-baked-lamps.md) section 8.

## 2026-11-12 - D23Q and D41M acceptance pass

D23Q ([note 452](452-d23q-restart-stall.md)): the D23K aborts after an early load were the starvation watchdog counting a host block as starvation. It is checked on the emulation thread between guest cycles, so the render threads' start (hidden windows and shared GL contexts, over 4 s on the troubled display driver of that hour) aborted the game after it had recovered. The watchdog now counts only time the guest runs (a whole-process 6 s freeze, twice, is logged and survived); the render threads start in the opening instead of after the player's load; the log times the start (about 75 ms headless). The 20 real-display launches of the acceptance need the user present.
D41M ([note 446](446-d41m-baked-lamps.md) section 8): lighting within noise of ORIGINAL on levels 0, 1, 2, 3 and 6 at 180 Hz; corridor walk holds 120/180/240 every second; first bake 1.6x faster (half the CPUs, largest charts first, byte-identical files); the 65 ms hitch when a level's bake appears is gone (immutable texture storage). Remaining: the user's look per level and whether the first-visit switch shows.

## 2026-11-12 - D50D closed

User after playing: F6 quick save showed "saved to slot 07" every time (confirmed working); the false THE GAME COULD NOT BE SAVED notice is gone. Done; closeout authorized. Fix (2026-11-11): the save notices wait for `savestate_busy()` until the writer thread reports.

## 2026-11-12 - D50B, D50C and D41O closed

User after playing: the game no longer crashed at that point and testing was solid. All three Done; closeout authorized. [Note 451](451-d50b-d50c-saves-and-the-pit.md).

## 2026-11-12 - D50B, D50C, D41O (Needs playtest)

D50B ([note 451](451-d50b-d50c-saves-and-the-pit.md)): a save loaded back in the same session could end or stop the game (Modernized only). 13 of our host-to-guest calls ran the game on a copied CPU state without declaring it; a load admitted inside one put the loaded registers into the copy and resumed with stale ones. They now bracket with `psx_mod_host_call_begin/end`; 175 save-and-load-back rounds clean (F6/F9 and port, 60/180 Hz, first and third person), Vanilla clean. D50C: the level 3 pit is a death pit; the halts were GP0 words the console ignores (broken packets with Duke dead outside the level). Framework: unknown GP0 commands are NOPs, GP0(1Fh) requests IRQ1, the DMA walker ends a list at a foreign bit-23 link; the pit ends in the death prompt, and a third-person load of UI slot 9 that halted now works. D41O: OPTIONS > DISPLAY > LIVE SHADOWS, SHARP / SIMPLE. Playtest checklist: F6/F9 and SAVE GAME / LOAD GAME at 180 Hz; walk into the level 3 pit (UI slot 9); the new menu wording.

## 2026-11-12 - D41N and D23S closed

User-accepted after play: a large improvement in resource use, with a significant drop in GPU usage in regular gameplay. Both Done; [note 450](450-d41n-moving-lights-d23s-console.md).

## 2026-11-12 - D41N moving lights unshadowed; D23S console follow-up (Needs playtest)

D41N: lights that move (rounds and bolts in flight, flames in flight, burning objects) no longer cast shadows; each made a new cube map every tick in every renderer process. Lamps, screens, prop lamps and blasts keep their cached shadows. This matches shipped practice (Doom 3's `noshadows` effect-light materials, EDuke32 Polymer's unshadowed point lights). UI slot 6 with the Necros firing: 61% -> 22% GPU (180 Hz offscreen; 19-22.5% with no bolt lights), 64% -> 27% on the real display, 49% -> 17% at 120 Hz and 73% -> 30% at 240 Hz. Freezer, energy weapon and flamethrower fights are 4-20 points lower. Matched shots look the same. Session toggle `light shadows moving on|off`. D23S follow-up: the console adds no GPU work open or closed (also on the real display), +4 MiB while open, freed when closed; the "60" the user saw with the console open was the Necro fight. Both Needs playtest; [note 450](450-d41n-moving-lights-d23s-console.md).

## 2026-11-11 - Sliver fix playtested; D50D, D23S fixed (Needs playtest); D41N, D41O on the board

The user confirmed the D41M light slivers gone (UI slots 7, 10 and the level of slot 2). Fixed from the same playtest: D50D, the quick save said THE GAME COULD NOT BE SAVED while the file was written (since D50A the write finishes on a thread about 90 ms after capture; the menu now waits for `savestate_busy()`; 12 of 12 lab saves reported GAME SAVED); D23S, the open console re-uploaded its 1280 x 440 image every present (GPU 34% -> 82% at 180 Hz; now its own texture, uploaded on change: 35%). New: D41N, Necro projectile lights' shadow maps cost about 4 ms a redraw in UI slot 6 (62% GPU, 27% with SHADOWS off; the biomask Necros of UI slot 12 carry no light), needs the user's look choice; D41O, shadow setting names now that fixed lamps are baked.

## 2026-11-11 - D41M light slivers fixed (Needs playtest)

The light slivers the user saved in UI slots 10 and 7 were the bake's (they show with SHADOWS off and vanish with `light bake off`; the D23O shadow classes are not involved). Fixed in the bake: lookups clamp to each face's chart (they read the neighboring chart in the atlas past a lamp's reach), and texel samples sit 2 units inside the face (lit seams at wall feet). Cache version 5, one rebake per level. All 12 slots swept in four directions before and after. [Note 446](446-d41m-baked-lamps.md) section 7.

## 2026-11-11 - Performance stack session: D23O part 2, D41M, D23M, D23L, D23P (Needs playtest); D23N research; D50B in progress

All offscreen with private card copies, before/after at 120/180/240 Hz. D23O part 2 ([note 447](447-d23o-render-threads.md)): shadow classes shared by all renderers and classified off-thread, with corners snapped to the level geometry's lattice (the D41F2 cache key jittered with the camera and rarely hit; now 96% of pairs known, verify modes 0 pixels), light lists four at a time, a mapped staging ring plus GPU copy for the vertices (the driver's copy under its shared lock gone), fewer copies; corridor game-process CPU 162/223/236% -> 144/194/215%, light views' render threads 15-22% lighter, GPU flat or lower. D41M full build ([note 446](446-d41m-baked-lamps.md) section 6): baked lamps on by default in Enhanced and Relit on every level, walls stop them with SHADOWS off, fixed reach per lamp (models too), one shared upload (level 3 peak GPU memory 1980 -> 1840 MiB), loads keep the bake. D23M ([note 448](448-d23m-direct-redraws.md)): render threads restore from their snapshot (no save copies, deferred restores): 18-19% less GPU a redraw, end of redraw 0.11 -> 0.04 ms (D23L's output pass). D23L: manual on borderless and the compositor; the compositor measurement needs the user at the display. D23P: AUTO stays within the CPUs (at most 120 with 4-7, 60 below 4). D23N ([note 449](449-d23n-captured-redraws-research.md)): worker profile and design for captured redraws, not built. D50B: IRQ-return saves no longer abandon nested frames; the stall after a load that follows a save is reproduced and narrowed, not fixed. D23R: interim headless reading only.

For the next session: the user's playtest checklist (UI slots 9 and 1 at 180 Hz, the baked look per level, loads, saves). Lab: `recomp/analysis/perf/lab.py` (cases `corr`, `bakes`, `reloads`, `saveloop`, `d50b`, `loadloop`; local), `corr.sh`; before/after binaries were built from the exported patch into `recomp/build-local/ab/` and removed afterwards. Real-display measurements (D23L, D23R, AUTO's CPU cap) wait for a session with the user present. Next jobs on the stack: D23N N1 (scene capture), D50B's post-load stall (trace the first interrupt after a load that follows an unwinding save), D50C.

## 2026-11-11 - D23O part 1 (Needs playtest): two render threads for the level 3 corridor

After the D50A playtest (UI slot 9 still stuttering), the corridor's misses were traced to the single render thread (about 90% busy): both render-thread instances now run on machines with 8 or more CPUs, the second only while the first is busy. Corridor walk offscreen: 0 redraw-only switch-offs at 120/180/240 Hz (9-10 before), GPU 40% -> 53% there. [Note 447](447-d23o-render-threads.md). D50A's playtest: loads, saves and level starts without crackle (user); the user prefers the baked lamp look (D41M).

## 2026-11-11 - D23K accepted; D50A (Needs playtest); D41M prototype (Needs review)

The user accepted the D23K report and approved its jobs, and asked for the performance stack in order: D50A, D41M, D23M, D23N, D23O, D23L, D23P, D23R. D50A ([note 445](445-d50a-loads-keep-the-audio-ring.md)): the audio bridge now re-buffers after running low (savestate loads, turbo mutes), saves are written off the emulation thread (byte-identical files), and the neon pass left the game thread; offscreen the ring stays at 119-146 ms or more after loads at 120/180/240 Hz (79-105 ms before). D41M ([note 446](446-d41m-baked-lamps.md)): baked lamps prototyped on level 3, off by default; no GPU win in the corridor (the lighting cost is the shader layer, not the lamps) and the corridor's stutter is the redraw workers (D23N); the full build waits on the user's design choices. New: D50B (a save can end the game; pre-existing), D50C (walking into the level 3 pit halts the emulation; pre-existing). All runs offscreen.

## 2026-11-11 - D41G and D41F2 (Needs playtest); D23K report awaits review

After the morning's display freeze (NVIDIA modeset hang during unattended real-display lab runs; see the session log), work continued offscreen only. D41G: light lists per triangle measured cleanly at 180 Hz (1.5-2 points less GPU in UI slot 8, 3-6 in UI slot 2); untextured polygons carry no world position (nothing to light), translucent world faces were already lit; 60 s walk at 180 Hz held 180 presents. D41F2: shadow classes per triangle (wholly lit: no lookup; wholly shadowed: light dropped; cached by world position), the shadows' own GPU cost down 20-25% in UI slot 8; disagreement with the per-pixel path 0-22 pixels a frame. D23K: [note 444](documentation/444-d23k-eduke32-parity.md) and jobs D23L-D23R wait for the user's review. Real-display figures need the user present.

## 2026-11-11 - D23J accepted and closed; D23K next

User playtest: no problems (medieval level; about 50% GPU at most over the whole castle, about 40% in UI slot 2, whole GPU, windowed). D23J is Done: lighter 180 Hz redraws, [note 443](documentation/443-d23j-lighter-polymorph.md). Next, selected by the user: D23K, deep research and a full set of jobs for performance comparable to or better than EDuke32 (real display and compositor, CPU budget, low-end hardware, the lit path).

## 2026-11-11 - D23J: lighter 180 Hz redraws (Needs playtest)

Framework-only optimization of the Polymorph redraws: raw `glCopyImageSubData` copies for the redraw copy-on-write and band capture, color-only copy-on-write on the render thread while stencil is stale, reuse of a redraw identical to the thread's last one, and a lean textured program (no lighting layer) for batches with no light in effect. Headless on the player's GPU at 180 Hz, slot 8: still view ORIGINAL 16% -> 10-13%, ENHANCED + SMOOTH 21% -> 15-16%; turning ORIGINAL 19% -> 14%, ENHANCED + SMOOTH 25% -> 21%. Images exact against full redraws (5016 render-thread and 2112 lean comparisons). Next: measure on the real display (windowed against F11 borderless, per program, Cinnamon's compositing at 180 Hz) and playtest the feel. Developer switches and checks: [note 443](documentation/443-d23j-lighter-polymorph.md).

## 2026-11-11 - D41F1 accepted and closed

User playtest: the game played better, with no stutter. D41F1 is Done: hard shadow edges from the occluding triangles, anti-aliased (OPTIONS > DISPLAY > SHADOW EDGES SMOOTH / SIMPLE), plus the optimization pass at 180 Hz on the player's GPU (SMOOTH 76% -> 42%, lighting off 39% -> 28%: cube-face tables out of local memory, widescreen margins no longer reshade the center, an edge texture so the exact test runs only near outlines). Comparisons the same day: EDuke32 (Polymost and Polymer) does about a third of our base work at full clock. Backlog follow-ups: D23J (Polymorph base cost of the 180 Hz redraws) and D41F2 (shadow reuse and a run-time cache for fixed lamps). [Note 439](documentation/439-d41f-shadows.md) section 5.

## 2026-11-10 - D58 accepted and closed

User accepted. D58 is Done:
the board holds the vision, job table and rules; descriptions are in
`jobs/<category>.md`, the session log in `jobs/log-YYYY-MM.md`.

## 2026-11-10 - D58: job board split (Needs review)

`MODERNIZATION_JOBS.md` now holds the vision, the job table (every ID linked
to its description) and the rules. Descriptions and work logs: `jobs/<category>.md`.
Session log: `jobs/log-YYYY-MM.md`, newest first; new entries go at the top of
the current month. Check: `python3 scripts/ci/check_jobs.py`. D19W (separate
keyboard and gamepad bindings pages, Todo) had no table row and now has one.

## 2026-11-10 - D56 accepted and closed

User accepted. D56 is Done: Necro blast and atomic
health give light. Open from this session: D57 (light emitter review, first a
list with images), D58 (split the job board into category files).
[Note 442](documentation/442-d56-necro-atomic-lights.md).

## 2026-11-10 - D07H accepted and closed

User accepted. D07H is Done (red dot on the
180 Hz redraws: workers forked mid-aim kept `busy` set; cleared at fork). D56
still waits for the user's playtest.

## 2026-11-10 - D07H: red dot cause found and fixed (Needs playtest)

The dot came back live (saved to UI slot 6). The diagnostic named all three
redraw workers, reason `state`; gdb on the live worker read `ttk::busy` 1
(game 0). A worker forked while the aim code ran kept `busy` set and skipped
every dot. Fix: a fork child handler clears it (`weapon_aim.cpp`). Verified
by forcing the fork mid-aim on a private slot 6 copy at 180 Hz. Needs the
user's play on a relaunched build.

## 2026-11-10 - Session closed: D56 committed for playtest, D57 and D58 on the board

D56 (Necro blast and atomic health lights) committed as Needs playtest. New
Todo jobs: D57 (light emitter review, first a list with images), D58 (split
the job board into category files; the board is at the 2 MiB file limit, the
2026-10-01 log entries were moved to `documentation/jobs-history-2026-10-01.md`,
now folded into `jobs/log-2026-10.md` by D58).

## 2026-11-10 - D56: Necro blast and atomic health give light (Needs playtest)

Selected with the user's request (UI slot 8). The Necro's blast (projectile
type 20, pool flag 1) now lights violet in flight, at launch and where it hits
(Duke and enemies too); atomic health (pickup type 581, every level) glows
cyan-blue with a slow breath and goes dark when taken. Console `light bolts
off|on`, `lamp pickups off|on`. New backlog job D57 (light emitter review,
first a published list with images; not started).
[Note 442](documentation/442-d56-necro-atomic-lights.md).

## 2026-11-10 - D41E accepted and closed

User accepted. D41E is Done: LIGHTING ORIGINAL / ENHANCED / RELIT, lamps lit from afar and kept on when turning. [Note 441](documentation/441-d41e-relit-levels.md).

## 2026-11-10 - D41E: lamps stay on when turning (Needs playtest)

User's second Relit review (new UI slot 8): a quick 90 degree turn faded
the light in. Cause: lamps lit only while their room was in view, and the
rooms in view follow the camera, so turning swapped them, each fading in.
With shadows on, rooms within 3 portals of the camera's room now count
whichever way it faces, and a lamp comes on at once. More lights than the
16 shadow maps: the weakest go dark instead of lighting through walls.
Checked with a traced quick turn (same 12 lights throughout; shots),
levels 0 and 7, native tests pass.
[Note 441](documentation/441-d41e-relit-levels.md).

## 2026-11-10 - D41E: lamps lit from afar (Needs playtest)

User's first Relit review (UI slot 8, level 2 mine corridor): the light
ahead faded in only as Duke walked up. Cause: lamps (and D41L prop lamps)
were only used within 6000 of Duke's reach, faded over the last 2000; the
end-wall torches were outside it. Now every lamp in a shown room counts,
nearest first, same budget; a lamp fades only when nearer ones push it
out. Both modes. Checked by walking the corridor (before/after shots),
level 0 and 7 (every light keeps a shadow slot), native tests pass.
[Note 441](documentation/441-d41e-relit-levels.md).

## 2026-11-10 - D41E: Relit levels (Needs playtest)

Selected by the user. OPTIONS > DISPLAY > LIGHTING replaces DYNAMIC
LIGHTS: ENHANCED (default, unchanged), RELIT, ORIGINAL (same profile key,
`relit` added; `run.py --lighting`; console `light mode`). Relit turns down
the painted light for the camera's room (lamp rooms 60%, rooms without a
lamp 80%, open air 85%, per-level and per-room lines in the lamp files,
console `lamp ambient`), eased over about half a second, through a curve
that spares dark corners, and makes the level's lamps 1.7x as strong with
1.35x the reach. Fix for both modes: some sign lamps sat behind their
prop's wall (level 3's lanterns), and D41F shadows had blacked them out.
They are now moved to the open side at load. Level 29 is set milder. Sweep
of all 21 levels, Enhanced vs Relit; tests and framework patch verified.
Not measured on the player's GPU at 180 Hz. Needs the user to play the
relit levels and approve each one.
[Note 441](documentation/441-d41e-relit-levels.md).

## 2026-11-10 - D17BG closed: not a player fault, software OpenGL notice

User accepted the software notice and closed it as not a player fault. D17BG is Done: the sandstone ceiling dropout is a Mesa llvmpipe fault (offscreen test runs), not seen on the player's GPU. New: when OpenGL is a software rasterizer the launch log says so and Modernized shows a one-time notice at the main menu (install the graphics driver); nothing else changes. Checked: notice under llvmpipe, none on the real NVIDIA display, Vanilla launches (log line only); `ttk-near-test`, `ttk-flash-test`, `ttk-live-env-test` pass; framework patch exported and verified against the pinned checkout. [Note 440](documentation/440-d17bg-ceiling-dropout.md).

## 2026-11-10 - D41F accepted and closed

User accepted. D41F is Done: walls stop the dynamic lights (cube shadow maps for the 16 strongest lights near Duke, from the host's world-space room meshes; single-panel walls lit only on the side facing the light). D41E is now unblocked on D41F. [Note 439](documentation/439-d41f-shadows.md).

## 2026-11-10 - D41F: shadows (Needs playtest)

Selected before D41E at the user's request. Walls now stop the dynamic
lights: the level's room meshes form a world shadow mesh, the 16 strongest
lights near Duke (lamps, signs, screens, prop lamps, fire, rounds, blasts,
test lights; not muzzle flashes or sparks) get cube shadow maps in a depth
atlas per renderer instance, and the textured shader stops their light
where a wall stands between. Single-panel walls take a shadowed light only
on the side facing it. Console `light shadows [on|off|default]`.
Evidence: matched shots (light behind a wall, a pillar's shadow, subway
lamps with the room gate off) in `research/before-after/d41f-shadows/`;
real display, 180 Hz: 0 missed redraws with shadows on and off, about 0.12
ms host time per map, static lamps drawn once. Native tests pass; framework
patch verified against the pinned checkout. Limits: props and actors cast
no shadows, see-through faces cast solid ones, faint lines can remain at
some wall corners. Not this job: a sandstone-room ceiling face drops out to
black on some frames with shadows off too. Needs the user's playtest of the
look and feel. [Note 439](documentation/439-d41f-shadows.md).

## 2026-11-10 - D55 accepted and closed

User accepted. D55 is Done: traffic lights light the street in the color they show and flash with it (lamp style `signal`, read live from the game's texture animation; levels 0, 5 and 9), level 29's pulsing neon pulses its light. [Note 438](documentation/438-d55-traffic-lights.md).

## 2026-11-10 - D55: traffic lights flash their light (Needs playtest)

Traffic lights now light the street in the color they
show and flash with it, read live from the game's texture animation (new
lamp style `signal`); the sign scan finds any such light by its animation,
whatever its type. Levels 0, 5 and 9 (24 traffic light lamps) and level 29's
pulsing neon. [Note 438](documentation/438-d55-traffic-lights.md).

## 2026-11-10 - D54 accepted and closed

User accepted this step and asked for a commit here. D54 is Done: a light-emitting prop that breaks takes its light with it, game-wide (sign lamps in every level file, D41L and D53 lights), across savestates. The original painted light stays (a possible follow-up). [Note 437](documentation/437-d54-broken-lights.md).

## 2026-11-10 - D54: broken lights go out (Needs playtest)

Shooting a prop that gives light now puts its light out: the light sputters
for 0.4 s and stays dark, also after loading a save made after the break.
Covered: D41D1 sign lamps (all 922 on 21 levels now carry their props in the
level files), D41L woodburner and chandelier lights, D53 screen and power-sign
lights. UI slot 6: both traffic lights and the fire barrel go out in play.
The original painted (baked) light on the walls stays; see
[note 437](437-d54-broken-lights.md) for the limits.

## 2026-11-10 - D07H: red dot leak diagnostic (Monitoring)

Live report: with RED DOT off the original dot showed on the 180 Hz redraws
(weapon 8, level-1 rooftop) while the game hid it every frame. The cause is not
reproduced offscreen; a frozen worker identity verdict is refuted. The build now
logs `[TTK red dot] off but drawn in game|redraw PID ...` with the reason when a
dot gets through (silent otherwise). Next: when the dot reappears, read that line
in `recomp/build-local/logs/session-*.log` and fix by its reason. Monitoring:
not to be worked on until the user reports the dot again. See the D07H
work log in MODERNIZATION_JOBS.md.

## 2026-11-10 - D41L accepted and closed

User accepted: the haze on the wood burner in front, its position and its style were right. D41L is Done. [Note 436](436-d41l-saloon-light.md).

## 2026-11-10 - D41L: saloon light (Needs playtest)

Woodburners burn (ember glow behind the grate, a flickering fire light) and
the candle chandelier is lit (12 flames with halos, a warm ceiling pool, a
soft fill, a stage pool on level 1), by model in every level. Modernized
Polymorph; Vanilla unchanged. [Note 436](436-d41l-saloon-light.md).

Tuning is in
`prop_lights.cpp` (Tune values; developer env `DNTTK_PROP_LIGHT_FIRE`,
`_CANDLES`, `_FILL`, `DNTTK_PROP_FLAMES`) and the stage lamp in
`recomp/assets/lights/level01.lights`.

## 2026-11-10 - D08J6G accepted and closed

User accepted. D08J6G is Done: a left click on a climb
with no usable Desert Eagle shows DESERT EAGLE: EMPTY (or NOT FOUND) in the
centered cheat-notice style, and every host toast (save, load, slot empty,
fullscreen and the rest) is centered the same way. The slot 7 case was an
empty sidearm, not a fault. [Note 435](435-d08j6g-empty-sidearm-notice.md).

## 2026-11-09 - D08J6G: empty sidearm on a climb now says so (Needs playtest)

User, UI slot 7: cannot shoot on a ladder. Cause: the Desert Eagle was empty
(0 rounds; the shotgun selected) and climb fire, sidearm only, refused
silently. Now a left click on a climb with no usable sidearm shows DESERT
EAGLE: EMPTY in the centered cheat-notice style, and on the user's request
every toast (save, load, slot empty, fullscreen...) is centered the same way
(framework `host_osd_push`). Needs the user's playtest. [Note 435](435-d08j6g-empty-sidearm-notice.md).

## 2026-11-09 - D41K accepted and closed

User accepted. D41K is Done: in Modernized (Polymorph,
DYNAMIC LIGHTS), props brighten under lamps, blasts and colored lights like
the walls beside them; the shader soft-limits only the added light on its
brightest channel (hue kept, painted color untouched), and the neon rule
leaves only neon faces unlit. Curve constants (knee 0.35, ceiling +1.0)
stay open to tuning. [Note 434](434-d41k-props-in-light.md).

## 2026-11-09 - D41K: props take light like walls (Needs playtest)

In Modernized (Polymorph, DYNAMIC LIGHTS), props brighten under lamps,
blasts and colored lights as much as walls: the shader keeps the painted
color and soft-limits only the added light on its brightest channel (a
strong green light no longer grays a prop), and the neon rule leaves only
the neon face unlit instead of the whole prop. Club lamps on a table: +9 ->
+24 levels over lights off; floor +36 -> +42. Needs the user's playtest.
[Note 434](434-d41k-props-in-light.md).

## 2026-11-09 - D23I accepted and closed

User accepted: the agent's testing covered it and the game
played fine. D23I is Done: the runtime's SIO, SPU and audio history rings (about
180 MiB) are recorded only for developer diagnostics (`PSX_TRACE_HISTORY=1`,
`--diagnostics`), so a 20-minute route peaks at 482 MB instead of 589 and is
nearly flat after 10 minutes. Session logs report memory by owner each minute
(`[TTK memory]`) and 20 logs are kept. The unreproduced 893 MB session is
left to those lines. [Note 433](433-d23i-memory-growth.md).

## 2026-11-09 - D23I: audio and SIO history no longer recorded (Needs playtest)

The runtime's SIO, SPU and audio history rings (about 180 MiB, filling over
a session) are now recorded only for developer diagnostics. Same 20-minute
route: 589 -> 482 MB after 20 minutes, and nearly flat after 10. Each
session-log minute now also reports where memory sits, and 20 logs are kept.
[Note 433](433-d23i-memory-growth.md).

## 2026-11-09 - D53 accepted and closed

User accepted. D53 is Done: in Modernized (Polymorph),
SECURITY MONITORS: DUKE 3D draws the monitors as larger Duke 3D-style TVs
(original art in Photon: bezel, glass screen reading SECURITY / FEED LIVE /
LINK SECURE / TAPE REC, glow ring), lights the wall in front of them, frames
camera views with Duke 3D's corners, REC and record light, lights usable
keypads, and makes power-switch signs pulse with electric light. TTK keeps
the originals; Classic and Vanilla unchanged. The lingering low-res picture
continues as D53A; props in dynamic light as D41K; memory growth as D23I.

## 2026-11-09 - D53 revision 7: a glow ring around the screens

A soft olive haze now surrounds each TV screen, drawn additively and self-lit
so the bezel no longer goes dark with the room. [Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D53 revision 6: brighter TV screens

The TV screens themselves glow brighter (self-lit level 140 to 230); the
bezel, the box and the wall light are unchanged. [Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D53 revision 5: the power switch glows

Slot 10's power switch: its keypad is lit, and the lightning sign above it
pulses with an electric breath and crackle, throwing a blue halo on the
wall. Any usable keypad now glows. [Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D53 revision 4: generic screen text

The TV screens now read FEED LIVE / LINK SECURE / TAPE REC (user's choice B)
instead of CAM 1-3, so the same screen suits any security monitor.
[Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D53 revision 3: only the keypad glows, TV light stays on

Only the console's keypad (the part you use) glows now, drawn self-lit; the
broad console light is gone. The TV screen light no longer switches off far
from the control room. [Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D53 revision 2: no edge pop, real TV sides, console light

User feedback on the first playtest. The TVs no longer vanish at the edge of
view (the game culled them by TTK's smaller panel bounds; monitor props now
carry the TV's bounds in the Duke 3D look), the box sides have their own
textures instead of a stretched one, the record light lost its glow, and
the control console by the first level's door glows green over its controls.
[Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D53 Duke 3D security monitors (Needs playtest)

Design approved (TV face B, 4:3 frame, screen light), then reworked with the
user to match Duke 3D's security screen and bezel closely, with generic
screen text. In Modernized (Polymorph), SECURITY MONITORS: DUKE 3D (default)
draws each TTK monitor as a larger 620x620 TV in Duke 3D's style and colors
(warm gray bezel, glass screen, olive SECURITY, blinking cursor) from the
second texture bank, lights the wall in the screen's olive, and frames camera
views with Duke 3D's corners, REC and blinking record light. TTK keeps the
originals; Classic and Vanilla unchanged. OPTIONS > GAMEPLAY > SECURITY
MONITORS, schema 72, `--security-monitors`. Art: original, Photon Studio.
[Note 432](432-d53-security-monitors.md).

## 2026-11-09 - D17BF accepted and closed

User accepted: the security cams show everything
wanted. D17BF is Done: spawn points past
the live-enemy cap show their enemy asleep on monitors and in distant views,
and the real enemy takes the copy's place when the game spawns it. The kill
test in slot 2 exposed far enemies trading the last slot every 19 frames
(hovering Necro); fixed and confirmed on the user's repeat. Hits waking
copies continue as D17BF1.

## 2026-11-09 - D17BF step 1: sleeping enemies drawn (Needs playtest)

Plan approved by the user. Spawn points past the live-enemy cap now show
their enemy asleep (Modernized, Extended): a stand-in actor in mod memory,
built by the game's own type setup and drawn by its actor renderer in the
rooms the object pass draws, also in 120/180 Hz redraws. Slot 9: enemies on
both monitor views where the original shows empty rooms; the real enemy
takes the copy's place at its spot and facing when the game spawns it.
Shots do not wake copies yet (step 2). [Note 431](documentation/431-d17bf-sleeping-enemies-report.md).

## 2026-11-09 - D52 accepted and closed

User confirmed the cams stable, with no enemies missing from cams 2
and 3, and accepted. D52 is Done: monitor
views redraw smoothly at 120/180 Hz from the camera they are drawn from,
the camera housing slab is gone, and far spawners no longer swap one enemy
between them every tick, so the feeds are steady. Those far rooms show no
enemy, as in the original; sleeping enemies on the feeds and in distant
views are the new job D17BF.

## 2026-11-09 - D52 security camera screens (Needs playtest)

User, slot 9: the security cameras appeared to run at a low frame rate,
with graphical glitches over them. Cause 1: the 120/180 Hz redraws
interpolated only the player's camera, but a monitor view is drawn from the
alternate camera `0x800d7010`, so its picture moved at the game's 30 fps
and stepped back and forth between the newer and older frame. Cause 2: the
object near clip drew the camera's own housing faces (all nearer than H,
which the original drops) as a dark slab across the middle camera's picture.
Fix, game-wide for game-owned views: redraws follow the camera the
composition draws from (no mouse late view on it), and the near clip leaves
those faces to the original. 180 Hz after: smooth in-between steps, no
repeated images; slab gone in matched shots. Ordinary play unchanged.
[Note 430](430-d52-security-cameras.md).

Revision 2 (the user reported enemies on the security feed glitching in
and out, monitors 2 and 3). Cause 3, not the renderer: the game itself drew
the enemy one tick in six (also at 60 Hz, in Classic and in the build from
before D52). D17AQ's dormant enemies spawn far spawners with the live cap
full; the original replacement `0x80099048` compares saturated distances
(`0x7fffffff` past 32768 units on an axis), so far spawners tied and each
replaced the last, and one actor hopped between them every tick. Fix
(`enemy_reach.inc`, Modernized Extended only): with the cap full a spawner
counts as in reach only if the enemy the replacement would remove is
farther by exact distance. After: the actor stays put, both monitors show
a steady picture (no enemy there now, as in the original, whose range never
reaches those rooms).

## 2026-11-09 - D41J1 accepted and closed

User accepted. D41J1 is Done: the Laser Gatling's
muzzle, spark and bolt lights are near-pure red and stay red when its fast
fire stacks them.

## 2026-11-09 - D41J1 Laser Gatling light reads red (Needs playtest)

User: the Laser Gatling's projectile lighting read too white; give it a
red tone like the freezer's blue and the energy weapon's green. Cause: its
fast fire stacks lights near the gun; red tops out in the shader's soft
shoulder while the pink's green and blue kept climbing, so the floor went
pale pink-white. Type 27 muzzle, spark and bolt glow are now near-pure red
(same sizes and lives); floor, pole and walls in front of the gun light deep
red at 180 Hz first person and in third person. `ttk-aim-test` fails on the
committed source too (not this job). [Note 413](413-d41-lighting-case-study.md)
section 13.

## 2026-11-09 - D41D1 accepted and closed

User accepted. D41D1 is Done: glowing props give real
light (`lamp signs`), the `wave` style follows TTK's animated light table, a
lamp lights only while its room is shown, neon signs take no light on their
letters, and every selectable level has a first lamp set.

## 2026-11-09 - D41D1 club sign smudge fixed, neon signs only (Needs playtest)

User, UI slot 7: the BOOTYLICIOUS sign had the same issue as the earlier
exit sign. A first fix (every glowing prop unlit, `lamp glow`
switch) was shelved at the user's request; after the explanation, the user
chose neon signs only, without the lamp glow toggle. Now a prop with
a face of neon on a dark ground (not animated, not flame-colored) takes no
dynamic light: its lamp still lights the room around it, its letters stay as
drawn. Slot 7 sign pixels match lamps off (0.1, was 24.5). Per level: 0: 18
meshes, 5: 12, 2: 14 (a blue lamp lens), 3: 1, 1 and 6: 0; lanterns and
torches still take light. No toggle.
[Note 429](429-d41d1-signs-waves-levels.md).

## 2026-11-09 - D41D1 signs, waves and every level (Needs playtest)

`lamp signs` gives glowing props (signs, neon, tubes, lanterns, torches,
braziers) real light in their own color; the `wave` lamp style follows TTK's
animated light table live (decoded: `ctx+0x68` pointer over a 64-entry sine
table, vertex color byte = phase); a lamp lights only while its room is
shown. First lamp sets for all 21 selectable levels in
`recomp/assets/lights/`, each for the user's review. Light still passes
between rooms that are both in view (D41F). Not measured at 180 Hz on the
player's GPU. [Note 429](429-d41d1-signs-waves-levels.md).

## 2026-11-09 - D41D accepted and closed; D41D1 added

User accepted. D41D is Done: per-level lamp
files, the `lamp` editor and scan, level 0's first set, and signs and neon
keeping their look under any light. The remaining parts (signs found by
texture giving real light, the animated light tables as styles, more levels)
are the new D41D1 (Todo).

## 2026-11-09 - D41D level lights, first part (Done)

Levels can have placed real lights ("lamps") in `recomp/assets/lights/levelNN.lights`,
edited in game with the backtick `lamp` commands; `lamp scan` drafts them from
the painted light. Level 0 has a first set (51 scan lamps, a flickering pink
lamp at the club sign). Light still passes through walls (D41F). Not measured
at 180 Hz on the player's GPU. Next: texture emitters, animated light tables,
more levels. User report fixed: the subway EXIT sign was smudged by a scan lamp
beside it; bright, strongly colored texels (signs, neon) now keep their
original look under any light (shader rule, framework patch re-exported).
[Note 428](428-d41d-level-lights.md).

## 2026-11-09 - D08A41 accepted and closed

User accepted (much smoother). D08A41 is
Done: the level 0 atomic health sits out of its corner in Modernized and is
picked up by walking into it; Vanilla keeps the original spot.

## 2026-11-09 - D08A41 atomic health out of its corner (Done)

The level 0 atomic health in the stone room corner (user's UI slot 8) was hard
to pick up: the walls keep Duke's center about 100 and 170-220 units off it,
inside a 256 reach, leaving a 150 x 85 unit pocket. Modernized moves it +128 X,
-160 Z (`pickup_nudge.inc`, also in existing saves); Vanilla keeps it.
Private slot 8 copy: walk-ins 5 of 5 and faster, corner slides 3 of 3 (was 2
of 3). [Note 427](427-d08a41-atomic-health-corner.md).

## 2026-11-09 - D49F accepted and closed

User accepted. D49F is Done: first-person Laser
Gatling bolts fly straight from the drawn barrel to the crosshair, and both
Gatlings are held turned in so the barrel points where the bolts go.

## 2026-11-09 - D49F Laser Gatling bolts fly from the barrel (Done)

In first person the Laser Gatling's bolts launch from the drawn barrel tip
toward the crosshair point (`weapon_aim.cpp`; guards for walls, floors and
close targets step the start toward the eye), and the Gatlings get a toe-in
(tilt -12, -8.8, 16) so the barrel lines up with the bolts on screen; the
regular Gatling is held in the same new position (user request). Bend at
180 Hz: taps 14.5 to 0.03 deg, held 4.3 to 0.27, turning 3.1 to 0.91; barrel
to bolt on screen 30.4 to 0 deg. Console `boltlaunch` (launch and pose
together). Regular Gatling, third person and Vanilla unchanged. Stills in
`research/before-after/D49F/`; [note 426](426-d49f-laser-bolts-from-barrel.md).

## 2026-11-09 - D49E and D08A40 closed

User accepted. D49E (Laser Gatling bolts drawn from
the barrel) and D08A40 (Laser Gatling ammo icon, the laser charge canister)
are Done.

## 2026-11-09 - D49E Laser Gatling bolts from the barrel (Done); D08A40 candidates

D49E: the Laser Gatling's streak (type 27, model 0x76a) ran back to the
skeleton muzzle, beside the first-person gun; `bolt_barrel.inc` roots its
first drawn tick at the drawn barrel (first person) or that draw's muzzle
(third person), draw-side only, Modernized. Console `boltbarrel`. Stills in
`research/before-after/D49E/`. D08A40: the user picked B (the
laser charge canister); in game for the upgraded Gatling with the energy
weapon's shot cycle, regular Gatling keeps its belt (Needs playtest).

## 2026-11-09 - D41J closed; D49E and D08A40 added

User accepted. D41J is Done. New jobs:
D49E (Laser Gatling bolts from the true muzzle, in step with the gun) and
D08A40 (Laser Gatling ammo icon instead of the ammunition belt).

## 2026-11-09 - D41J upgraded weapon light colors (Done)

The HiTemp Flamethrower's hand flash and flames in flight (pool type 26)
now light blue-violet (0.72 0.34 1.18 x flicker, sampled 0.67 0.24 1.00 from
the drawn flame), and the Laser Gatling's type 27 bolts light red-pink
(muzzle, spark and a glow in flight; sampled 1.00 0.18 0.41), with the same
sizes, flicker and cost as before. Burns lit by the HiTemp stay warm: the
burning enemy has the same flag word and orange flame sprites. Regular
weapons, other lights and Vanilla unchanged.
[Note 413 section 12](413-d41-lighting-case-study.md).

## 2026-11-09 - D10H9 press to fire on the energy weapon and flamethrower (Done)

User chose proposals 1-3. WEAPON FEEL RETRO now latches the click, runs the
raise out on the next update, keeps the gun up 1 s after a release (the
original's own `+0x23a` timer) and cuts the Flamethrower's ignition to one
update. Lab, first person, 180 Hz: Energy Weapon about 82 ms from rest (was
289-350) and about 48 after a release (was about 460); Flamethrower 83-130
(was 430-457) and 48-84 (was about 595). Every 60 ms click fires (was none).
MODERN and Vanilla are unchanged. [Note 425](425-d10h9-stream-weapon-press.md).
User-accepted. New job D41J: the
upgraded flamethrower glows blue but its dynamic light stays the regular warm
fire color.

## 2026-11-08 - D10H9 press to fire on the energy weapon and flamethrower (In progress, measured)

Measured, no gameplay change yet. Press to the first round, first person,
180 Hz: flamethrower 430-457 ms from rest and about 595 ms just after a
release; energy weapon 289-350 and about 460 (EDuke32 freezer 81, pistol 58).
Where the time goes: the shotgun's raise (about 265 ms) after two updates, a
3-update invisible ignition ramp on the flamethrower, and a lowering that
starts at release and must finish before a new raise. Clicks of 60 and 150 ms
fire nothing. Four proposals await the user's choice
([note 425](425-d10h9-stream-weapon-press.md)). Diagnostic trace
`DNTTK_FEEL_TRACE=1` added.

## 2026-11-08 - D49B launched rounds leave the gun (Done, no code change)

D49B was scoped to draw new fireballs, rockets and other launched rounds
from the drawn barrel, because at 120/180 Hz the world was drawn about 90 ms
behind the view. D10H8 since cut that: new things appear about 18 ms after
their game frame. Lab (180 Hz, first person, flamethrower, A/B against the old
draw): the newest fireball sits on or near the crosshair; the stream bends with
turns as in EDuke32. User playtest: it felt good, the
RPG especially. No barrel blend built (it would risk the
D49D sliding look). The click-to-fire lag the user noticed on the energy weapon
and flamethrower is the new job D10H9. [Note 424](424-d49b-rounds-covered-by-d10h8.md).

## 2026-11-08 - D48 steady left hand on the Gatling gun (Done)

Firing the Gatling in first person threw the left glove from under the barrel
to over it and shook it every frame. The original firing clip (34) holds the
support hand still against the body while the gun kicks through it. First person
showed that recoil as hand movement because it draws the gun steady and hangs
the left arm on the native hand-to-gun offset. Modernized first person now
holds the Gatling and Laser Gatling left hand on the ready grip, riding the gun's own kick
(like the Freezer, D36H11). Third person is the original animation,
unchanged. Lab: glove under the barrel through held fire at 60 and 180 Hz.
`ttk-controls-test` has a pre-existing D14 HUD-layout failure, unrelated.
Accepted 2026-11-08. [Note 423](423-d48-gatling-steady-hand.md).

## 2026-11-08 - D47 first shotgun shot smokes at the barrel (Done)

A shotgun shot fired from rest put its puff and muzzle light at Duke's left
shoulder. Duke's draw writes the muzzle point from the pose it draws; the
shot, earlier in the frame, read the rest pose's point. This is the original
order, not a regression. Modernized now moves that shot's puff and light onto
the aimed muzzle when Duke's draw writes it, in the live game and in the
120/180 Hz redraw copies. Rounds, hits, other guns and Vanilla are unchanged.
Lab: puff at the aimed muzzle on every press, first and third person, 60 and
180 Hz. Accepted 2026-11-08
[Note 422](422-d47-first-shot-smoke.md).

## 2026-11-08 - D08A39 mission item label and count (Done)

Accepted 2026-11-08. The mission panel now widens to fit "MISSION", a gap and its count, so the
one-item levels (3 and 11) no longer overlap them; other levels unchanged.
Native test and matched level 3 shots.
[Note 114](114-d08a5-mission-tracking.md#d08a39-label-and-count-never-overlap).

## 2026-11-08 - D41I fire and enemy weapon lights (Done)

Accepted 2026-11-08 (the lighting and the burning enemies were
approved). The playtest's burned-away tree bug is fixed: burning is
flag bit 0x800 with bit 0x4 clear. New backlog: D08A39 (mission item label
and count overlap in level 3).

## 2026-11-08 - D41I fire and enemy weapon lights (first round)

Burning objects (flag word bit `0x800`, the bit the actor draw checks for
flames on the joints) carry a flickering fire light while they burn; the
flamethrowers' flame records (pool types 14 and 26, flag bit 0) light
along the stream; enemy weapon types from a lab census have their own
values (warm guns, violet gunship bolts, rocket flight light). Console
`light fire on|off`. Matched stills and 180 Hz check offscreen; the user's
playtest is next (a burning enemy in a dark spot, the level 3 gunship,
Moloch, robotic turrets). [Note 413](413-d41-lighting-case-study.md)
section 11.

## 2026-11-08 - D50 frame rate and energy-weapon stalls (Done)

Closed 2026-11-08 after the user's slot 8 retest confirmed it
fixed. Audio-shed rule only sheds on a draining ring or underrun
and recovers after 5 clean seconds; the energy beam's widescreen mirror
passes replay with one framebuffer switch (images exact); `[TTK hitch]`
logs bad gameplay seconds. Code is in the D41B commit `7a7a10f`. Limit: the
beam's batch splits remain (renderer follow-up, not on the board).
[Note 415](415-d50-load-audio-shed.md).

## 2026-11-08 - D08A38 clean-edge energy weapon ammo icon (Done)

The user liked the D08A32 energy atom but not its fuzzy edges. The same eight
frames were edited at the edges only: the smudgy dark halo cleared, gray
flecks on the outline turned to the green around them (inner flecks kept),
no stray pixels; dither, poses, flare and timing unchanged. In game
(Modernized) through `energy-clean-N` cells in `recomp/assets/ui/ammo/`;
offscreen held fire drew all eight cells. Vanilla unchanged.
[Note 407](407-d08a32-ammo-icons.md#d08a38-clean-edge-energy-atom).

Accepted 2026-11-08.
Executable `5e6d2d9204e8a28c9dfc0609bc023d8a5378b77ac0724d9853fe096a03d717cb`.

## 2026-11-08 - D49C energy beam animates at the display rate (Done)

The user saw the energy beam look lower frame rate than the game. Real: the
beam draw advances the beam's wave and stripe colors itself, once per game
frame (about 30 Hz), and every redraw reloads that frame's memory, so the
wave stood still for six presents at 180 Hz. Redraws now advance each beam's
wave phase to their own time between game frames (worker copy only); the
stripe swap stays at the game rate, as on the console. Gameplay, hits, D49/D49A
placement, 60 Hz and Vanilla unchanged; third person smoothed too. A/B:
console `beamanim off`, `DNTTK_BEAM_ANIM=0`.
[Note 421](421-d49c-beam-animated-per-redraw.md).

Accepted 2026-11-08.
Executable `2bff2c5ca40aeb384cb738fa3605c9b3a866853454be6e3bbd087a7f6f868160`.

## 2026-11-08 - D08K15 view snaps level when a crate under Duke breaks (Done)

Kicking apart the crate a crouched Duke stands on (UI slot 9, all type 303
crates) jerked the first-person view level. The fall's first update (108
before mode 9) was missing from the camera lease. First person dropped for
that update and the orbit re-seeded from the native camera, so the pitch
snapped from looking down to level. `unowned_fall_early()` now covers that
update for every unowned fall start. Lab on a private slot 9 copy (180/60 Hz):
pitch and first person hold through the break, fall and crouch landing.
Input and aim suites pass. `ttk-controls-test` has a pre-existing D14
`hud_intact()` failure. [Note 420](420-d08k15-fall-start-camera.md). Needs the
user's playtest of slot 9 and another crate of the type.

Round 1: the left leg popped in and out while turning crouched after the
landing (the eye was left 128 units high by the camera pivot's drop
transient, at the edge of the crouched-legs test; any jump landed with Ctrl
held too). The eye's height now follows the root on the fall's first update
and during the crouch landing's ease; the leg is steady.

Accepted 2026-11-08. Executable
`d63d61048b3a4aaf298a54ce46aba88cc000ed069f20856d0f504ed68c291957`.

## 2026-11-08 - D10H8 first-person world drawn nearer the present (Done)

At 120/180 Hz the redraw replayed the older game frame's display list, so a
new bullet hole, smoke, flash or HUD change showed a whole world delay (about
65-75 ms) after the game made it: about 25 degrees of trail at a 360 deg/s
turn. First person now replays the newer frame's list with the same blended
positions (EDuke32 draws its newest sprites at interpolated positions), plus
at most 16 ms of extrapolation (user's choice after A/B against 8: much
better, no wobble seen), limited per axis so stairs, stops and
reversals hold instead of overshooting. Lab (180 Hz, first person): new hits 17-28 ms
after their game frame instead of 57-71, trail about 10 degrees, world 6-9 ms
fresher, smoothness, starved presents and pacing unchanged. Third person,
Vanilla, 60 Hz and gameplay unchanged. A/B: `DNTTK_WORLD_DRAW=pair`,
`DNTTK_WORLD_EXTRAP_MS=0|8`. [Note 419](419-d10h8-newest-world-draw.md).

Accepted 2026-11-08 (much better).

## 2026-11-08 - D49D bullet hits stay at the real hit, like EDuke32 (Done)

User report after D49A: pistol and shotgun wall smoke looked as if it moved
towards its bullet hole. D49A drew new puffs under the crosshair and eased
them back while the hole (sprite list `0x800e1ef8`) stayed at the real hit. A
first pass moved the holes with their puffs; the user judged it worse. The
cause is the high-refresh world delay (50-90 ms), not hitscan; EDuke32 draws
0-33 ms behind and never moves a hit. Chosen fix: bullet wall hits are not
moved at all (D49D hole tagging, D49A puff following and its round impact
queue removed); smoke and hole appear together at the real hit. The energy
beam's glow and sparks still follow. Lab: smoke and hole one world-fixed hit
in every 180 Hz present; energy glows 64/64 tagged. `ttk-aim-test` and
`ttk-input-test` pass. New job D10H8: shrink the world delay towards
EDuke32's. [Note 418](418-d49d-holes-with-smoke.md).

Accepted 2026-11-08: it still trails behind, but much less.

## 2026-11-08 - D49A impact glow and wall puffs at the crosshair while turning (Done)

After D49 the energy beam left the gun toward the crosshair, but its wall glow
and sparks stayed at the real hit, about 90 ms of turning behind. They are the
effects system's type 7 glow (`0x8009cd74(0x307, ...)` at the beam's end,
about four game frames) and ten bounce-engine sparks; bullet wall puffs are
effects `0x12` (and `0x20`/`0x21`/`0x1c`) spawned at the hit by `0x8006f1b8`.
Fix (`impact_follow.inc` in `frame_replay.cpp`, `weapon_aim.cpp`): before each
gameplay frame goes to the redraw workers, new glows, sparks and puffs from
Duke's view-aimed shots are tagged with their shot's view; late first-person
redraws move them by the same view change as the beam (glows always; sparks
and puffs for 3 frames, then easing back to their real place). Drawing only.
Lab: every glow tagged at 180/120 Hz, the glow on the drawn beam's end in fast
turns; Gatling, pistol and shotgun wall hits all tagged, newest puff on the
crosshair. `ttk-aim-test` and `ttk-input-test` pass. Open: whether D41B's
impact lights follow too. [Note 417](417-d49a-impacts-follow-beam.md).

Accepted 2026-11-08 (solid). D41B's impact lights stay
at the real hit. New job D49C: the user thinks the beam itself may look
animated at a lower rate than the game at the AUTO refresh; to be measured
first.

## 2026-11-08 - D49 energy beam drawn from the gun while turning (Done)

User: when moving, the projectile beam lagged behind where Duke was
pointing. Cause: at 120/180 Hz the first-person gun is drawn with the newest
mouse look, but the world, and the beam in it, is drawn about 90 ms back; each
beam is a world segment fixed at its shot and lives about three ticks, so it
showed where the crosshair had been (up to 29 degrees behind in a fast lab
turn). Fix (`weapon_aim.cpp`, `frame_replay.cpp`): each beam records the view
it was aimed from, and late first-person redraws move Duke's own beams by
the view change since, drawing only. Hits, locks, 60 Hz, third person and
Vanilla unchanged; console `beamfollow off` compares. Lab: streak from the
muzzle to the crosshair in fast and slow turns at 180 and 120 Hz. Remaining:
the wall-impact glow (game particles) and other guns' rounds still trail by
the world delay. [Note 416](416-d49-beam-follows-gun.md).
Part 2 (same day): the beam's root now starts on the barrel as drawn. The
first-person gun is shown in its presentation pose about 330 units from the
game muzzle; each Duke draw records the drawn barrel tip (as the muzzle
flash places it) and the redraw starts Duke's beams there.
User accepted 2026-11-08 (working).
The lagging impact glow is the new job D49A; rounds in flight are D49B.

## 2026-11-08 - D51 held fire no longer stops at a wall (Done)

Cause: running into a wall plays the original wall-bump stumble (body 94/95),
whose upper pose drops the gun. D10H6 revision 4 already replaced the stumble
with the original's plain stop, but only for the four paced guns (Desert
Eagle, Combat Shotgun, Gatling/Freezer, RPG); the Energy Weapon and
Flamethrower kept it. Private copy of UI slot 8, before: one 633 ms gap in the
energy beam at the wall. Fix (`weapon_feel.inc`, `weapon_feel_bump`): the stop
now applies with any drawn weapon, Modernized RETRO weapon feel only; Vanilla
unchanged. After, offscreen in first and third person: Energy Weapon and
Flamethrower running back, right and forward into walls keep 33-37 ms between
beam rounds, no 94/95; Gatling unchanged at 100 ms; walking never bumped.
Input and aim suites pass; controls stops at the known D14 HUD check. User
accepted 2026-11-08 (fixed). [Note 391](391-d10h6-held-fire-clock.md).

## 2026-11-08 - D41B accepted and closed; D41I split off

User accepted after playtesting the shot lights: bright but not
intrusive, with the light following the projectiles, the Freezethrower's
especially. D41B is Done. Its remaining scope (burning enemies, fire, enemy
weapon types other than the pig cop's) is the new job D41I. The commit also
carries the D50 fixes (closed 2026-11-08), which share
the same source files.

## 2026-11-08 - D50 energy-weapon stalls found and fixed (Needs playtest)

The user gave the job top priority. A profiled player session
showed the stalls are the emulation thread drawing live frames after
redraw-only switched off: with the energy beam the render thread fell up to
a quarter of a second behind. Cause: the beam interleaves untextured and
textured primitives, so batches split thousands of times a second, and in
native widescreen each split batch was mirrored into the wide surface with
two framebuffer switches, which cost the NVIDIA driver a third of the
render thread's time. Fix (framework, exported and verified): the mirror
passes of those splits are logged and replayed in order with one switch
before anything else uses the wide surface; images verified exact on 11456
redraws. Also 32 worker job slots, a 250 ms tolerance before live drawing
returns, and diagnostics (`[TTK redraw-only] off` reasons, `PSX_PROF_RT`,
`PSX_GL_FLUSH_DIAG`). Lab, slot 8 copy: 0 switch-offs and 5 repeated
presents in 20 s of firing (before 4 and 370). Needs the user's playtest in
slot 8. [Note 415](415-d50-load-audio-shed.md).

## 2026-11-08 - D50 follow-up: hitch log (In progress)

The user still feels a slowdown firing the energy weapon at the slot 8
corner; the 12:00 session showed no shed (the load fix held). Not reproduced
offscreen on a private slot 8 copy (stationary and human-speed sweeps while
firing: the game 60-62 frames/s, 182-186 presents/s). Added a `[TTK hitch]`
session-log line for each bad gameplay second (game rate, late presents,
missed redraws, audio ring and underruns, weapon, lights, view, position),
silent in healthy play; the next reproduction in the player's game will show
what goes wrong. [Note 415](415-d50-load-audio-shed.md).

## 2026-11-08 - D50 frame rate halves after loading (Needs playtest)

User, during the D41B playtest: a slowdown while firing the energy weapon in
UI slot 8, possibly with slight audio crackle; the user asked for the job to
be stood up at once, as it blocked testing. The logs showed the governor shed
to 90 presents at 180 Hz a few seconds after loading (audio ring 38-59 of
180 ms) in four of five sessions that day, with no second behind real time,
and a pause menu held it for minutes. Fix (no framework change): the audio
check sheds only when the ring is draining (30 ms lower within 0.4-1.5 s,
or an underrun), not when it is low and steady; an audio shed steps back up
after 5 clean seconds instead of 30; menus and pauses no longer reset the
clean run. Lab on a private slot 8 copy with real audio into a silent null
sink: a cold start sheds nothing; a CPU squeeze still sheds correctly and
recovers in about 9 s (was about 27 s). Tests as before (controls test at
the known D14 HUD check). The low ring at the player's starts was not
reproduced here. [Note 415](415-d50-load-audio-shed.md).

## 2026-11-08 - D41B weapon and projectile lights (Needs playtest)

Selected by the user. Every round's launch now lights a muzzle flash
at its real launch point in its weapon's color, for Duke and for enemies
(the projectile launcher `0x800718ac`); a round that hits a wall lights a
short spark there (`0x8006f1b8`); the energy weapon and flamethrower, which
fire no rounds, light from Duke's hand flash (green; a flickering fire light
along the jet); freezer rounds join rockets and energy rounds in carrying
light; throws and crossbow bolts make no flash; blasts are sized per source
(TNT barrel and dynamite biggest, gib bursts small). Projectile types from a
probe of all 14 weapons on level 0: pistol 0, shotgun 1, pig cop rounds 2,
pipe bomb 4, Buffalo Rifle 6, Gatling 7, RPG 8, Holy Hand Grenade 11,
dynamite 12, freezer 13, energy round 15, knife 16, axe 17, crossbow bolt
18. No framework change, no new setting. Build OK; `ttk-near-test`,
`ttk-flash-test`, `ttk-live-env-test` PASS, profiles OK;
`ttk-controls-test` stops at the known D14 HUD check. Offscreen (private
apartment cards, lab `recomp/analysis/d41b/`, local): each gun's flash lights
Duke and the ground in its color; a pig cop's shot lights the wall around
it; 180 Hz with Gatling and enemies firing: 0 missed redraws. Not done:
burning enemies and fire, other enemy weapon types (default warm values).
Needs playtest per weapon in first and third person
([note 413](413-d41-lighting-case-study.md) section 10).
Executable `847865e78e50c7db50a3932f2b4343ed8c7ed56d05ea578a47fdd02e0b97bea7`.

## 2026-11-08 - D46 accepted and closed

User accepted.
D46 is Done: the first-person eye view keeps `camera+0xa0` at H, so the
portal walk no longer lists rooms behind walls and the slot 8 mirror keeps
its reflection. Other mirrors and doorways elsewhere were not surveyed.

## 2026-11-08 - D46 apartment mirror (Needs playtest)

Selected by the user. The slot 8 mirror showed the outdoor wall behind
the bathroom when Duke turned left in first person. Cause: the original
portal walk treats portals nearer than Duke (`camera+0xa0`) as full screen;
in the eye view Duke's own draw returns early, so that depth stayed at the
last third-person value (about 5400 units) and the walk listed outdoor rooms
behind the wall, drawn over the reflection. Fix: `camera_target_near` writes
H there, the original formula's own result for a camera at Duke (Modernized
only; developer `DNTTK_TARGET_DEPTH=0`). Verified offscreen on a private
slot copy at 60/180 Hz and in Classic; third person and Vanilla unchanged.
See [note 414](414-d46-mirror-portal-depth.md). Needs the user's playtest.

## 2026-11-08 - D41H accepted and closed; D46 mirror report on the backlog

User accepted after playtesting D41H: a subtler change that still looks
right.
D41H is Done. The user also reported that in their slot 8 apartment the
mirror pops into the outside view when Duke turns left; whether it is a
regression is unknown. Added as D46 (Todo, next job; not investigated yet).

## 2026-11-08 - D41H smooth light on models (Needs playtest)

Selected by the user. Actors and props (Duke included, both views)
now take dynamic light through smoothed per-corner normals instead of each
face's flat plane, so light rounds over bodies, poles and limbs instead of
showing facets (Modernized, Polymorph, DYNAMIC LIGHTS on). Each drawn
corner averages the mesh's face normals at that corner (every face of the
list, culled ones too, texture-seam corners welded), limited to faces within
65 degrees of its own, so hard edges (crates, the pistol's slide) stay hard.
Normals are outward (front faces face the eye), so model light is now
one-sided with a slight wrap: a light behind a body no longer lights the side
the camera sees (D41A's two-sided light still applies to the world, to
double-sided faces and to open-model backs). Recomputed per draw (animated
meshes stay right). Console `light smooth on|off|default` compares for the
session; developer `DNTTK_SMOOTH_LIGHT=0`, `DNTTK_SMOOTH_CREASE=<degrees>`,
`DNTTK_SMOOTH_TRACE=1`. Framework: `psx_mod_gpu_host_vertex_world_normal`,
replay kind 6 with 8 words, `TexVert` +12 bytes, attribute 13; patch
exported and verified against a pristine pinned checkout. Build OK;
`ttk-near-test` PASS (both geometry modes), `ttk-flash-test`,
`ttk-live-env-test` PASS; `ttk-controls-test` fails at line 487
(`movement_ready`) on every stored overlay fixture (stale fixtures, see
earlier entries; D41H does not touch movement). Offscreen (private apartment
cards, level 0, `DNTTK_LIGHT_AMBIENT=55`, lab `recomp/analysis/d41h/`,
local): a spawned figure and a pig cop under a test light, saved to a
private slot and reloaded faceted and smooth for matched poses; thighs,
torso, arms, Duke and the street pole lose their facet breaks, the pistol
keeps its edges. 180 Hz: 5218 redraws, 0 misses; about 4.6 us per lit mesh
(17 faces mean); 97.9% of drawn one-sided faces had outward normals toward
the eye. Before/after: `research/before-after/d41h-smooth-light/` (local).
Executable `333b797f1b77e92e2372e4ca9c65f96085e7900132e920abf83caed27dc5a52a`.
Needs playtest: smooth look on enemies, props and Duke in both views, and
the one-sided change (a light behind a figure).

## 2026-11-08 - D41C accepted and closed: Duke and first person in the light

User accepted after playtesting: the lighting is much smoother than the
game's native lighting; it spreads over the gun so smoothly that the gun
now reads as metal. D41C is Done.

## 2026-11-08 - D41C Duke and first person in the light (Needs playtest)

Selected by the user. Duke's own model and his first-person layers
now take the frame's dynamic lights and the dimmed painted light (Modernized,
Polymorph, DYNAMIC LIGHTS on). Third person: while an image carries lights,
Duke's body is host-drawn like any other actor (the path the screen-door body
already used) instead of being left to the original renderer, so its corners
carry world positions; power-up effects, the eye view and its blend, the
death eye and reflections stay as before. First person: the weapon layer,
held items, display and contact arms and the legs pass their view-space
corners as lit corners too (the muzzle flash's own translucent faces keep
their color). Developer `DNTTK_DUKE_LIGHT=0` restores the old behavior.
No framework change (no patch export), no new setting. Build OK;
`ttk-near-test` PASS (stub added), `ttk-flash-test`, `ttk-live-env-test`
PASS; `ttk-controls-test` stops at the known D14 HUD check (line 1754).
Offscreen (private apartment cards, `DNTTK_LIGHT_AMBIENT=55`, lab
`recomp/analysis/d41c/`, local): before, Duke and the pistol stayed bright
under the dimmed room and ignored warm and blue test lights; after, both dim
with the room and take the lights' color, in third and first person. 180 Hz
rate lab: 0 missed redraws with and without the change; the close-camera
proximity fade looks the same; the muzzle flash now also lights Duke's body.
Needs playtest: look and strength on Duke and the gun in both views.

## 2026-11-08 - D41 and D41A accepted and closed; D41B first part accepted

The user playtested rockets in flight, the muzzle light at the gun and the
console light with dimmed painted light, and accepted them as a first
exploration of this lighting. D41
and D41A are Done; D41B's first part (rockets and energy rounds carry light,
muzzle light at the gun's muzzle point) is accepted and D41B returns to Todo
for its remaining scope. Earlier slowdowns the same morning traced to host
contention (Photon Studio open for 33 hours, two orphaned Xvfb test
displays); after closing them the retests held 179.9-180.0 presents/s with
lights on. Executable `41fd89e136f2538ca7a4fc27a61fa26640913cdc1ee17294b445361c1b8dfe94`.

## 2026-11-08 - D41 case study published; D41A light foundation

D41: the lighting case study is published
(https://claude.ai/artifact/M1MNyrZqtgzEFc7s72jSXh, [note 413](413-d41-lighting-case-study.md)):
captures of EDuke32 Polymost/Polymer, UZDoom and Ironwail from private copies
of the player's installs, research on Duke-RT, Quake tools, RTX Remix and
RT64, TTK's own painted light, and the options for Polymorph. Child jobs
D41A-D41H are on the board. The user selected them for work.

D41A: Polymorph's world, prop and actor corners carry world
positions and the OpenGL textured shader adds per-pixel lights to the
original vertex color. Blasts and Duke's muzzle flash are the first sources;
console `light`; OPTIONS > DISPLAY > DYNAMIC LIGHTS (profile schema 71,
`--dynamic-lights`). Framework edits (`mod_plugins.h`, `gpu.c`,
`render_replay.c`, `gpu_gl_renderer.c`, render-copy name headers) exported
into the accepted patch and verified against the pinned checkout. Tests:
profiles 133 OK, `ttk-near-test` PASS (its pre-existing link failure fixed),
`ttk-flash-test`, `ttk-live-env-test` PASS; `ttk-controls-test` stops at the
known D14 HUD check (same with lights off). In game at 60 and 180 Hz (private
apartment fixtures, level 0 street): blasts light walls and street, Gatling
rounds warm the street, 0 missed redraws. Not yet: Duke and the first-person
weapon take no light (D41C), no shadows (D41F). Executable `ccfc1019c8c25b6ed88c3d362fc1b724260541a051798ec06aeadd5236e13226`.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-08 - D22I closed

User accepted. D22I is Done ([note 412](412-d22i-enemies-weapons.md)). Executable `d2d6c09472cbe455b0bb05e1f85d324a216606b9466f6c9b766f25abb0c88570` is the regression baseline. No framework edit; the runtime patch export is unchanged. CI repaired (three stale unit tests).

## 2026-11-08 - D22I accepted

User accepted: these flying enemies are known in this game for being hard to kill, with only the energy weapon really working on them; with the hitscan logic the Desert Eagle now hits them, a welcome change. Type 44 is the flying enemy (killed in play with the Desert Eagle via AUTO AIM HITSCAN; the user's UI slot 8 is saved at them). Turrets 540 and 605 are the original design; D22I2 closed without work. D22I1 (spawn tool for 847, 848 and mounted turrets) stays Todo.

## 2026-11-08 - D22I: enemies and weapons per level (Needs review)

[Note 412](412-d22i-enemies-weapons.md) fills the D22E matrix's Enemies and
Weapons columns (automated, offscreen, first person, view aim, AUTO AIM off;
no user playtest). All 14 weapons damaged an enemy in every non-boss
campaign level; every placed hostile type took damage and was killed in at
least one level, except the gatling turret 540 (explosives only: the original
design per the user, 2026-11-08, kept), the turret 605 (cannot be harmed,
must be deactivated: original per the user; D22I2 closed without work) and the path
creatures 44, 847 and 848 that the spawn tool cannot place (D22I1). The
three bosses take damage (fights are D22J). Every placed weapon and ammo
pickup appears in all 15 levels. Tool fix in `spawn.inc`: `spawn enemy` no
longer picks a dormant script-held row (levels 0-2). CI repaired: three
stale unit tests (D08J9 guard split, profile schema 70, D12E1's 21st
animation clip); local suite and the runtime tests pass. Executable
`d2d6c09472cbe455b0bb05e1f85d324a216606b9466f6c9b766f25abb0c88570`. No
framework edit; the runtime patch export is unchanged.

## 2026-11-07 - D08Z9 closed

User accepted. D08Z9 is
Done ([note 411](411-d08z9-stuck-weapon.md)): the D08Z8
sidearm loan returns the weapon's whole upper block, and the Modernized
stuck-weapon guard redraws a weapon left with the upper on the legs' clip
(UI slot 7 loads armed). Executable
`94bfe4480d9f4a466c848b8fefbb1abb6a6805cb09db49377400a7dc585d75f9` is the
regression baseline. No framework edit; the runtime patch export is
unchanged.

## 2026-11-07 - D08Z9: stuck weapon, cannot shoot or change weapons (Needs playtest)

User (UI slot 7): the bug where Duke cannot shoot or change weapons
had returned, and should be prevented. The save had the Desert
Eagle drawn (equipment 2) with the upper body on the legs' idle clip 63: the
free upper of a holstered Duke, which follows the legs and never fires or
switches. Cause, reproduced on a private copy: the D08Z8 sidearm loan (E
with the Desert Eagle while walking into something) lends Duke as holstered;
when the legs changed clip inside the loan (walking into a wall, 74 -> 63)
the upper copied it and the close restored equipment 2 but not the weapon
pose. Fixed: the loan returns the weapon's whole upper block; a new Modernized
guard redraws the weapon through the original's draw if the state ever
appears on settled ground (about 0.2 s, logged as `[TTK weapon] weapon pose
repaired`), which also repairs saves already stuck (UI slot 7 loads armed).
Wall + E now stays armed, fires and switches; every weapon's fire, crouch,
run and jump, and the D08J9 door cases, give no repair and the same shots.
Input and aim suites pass; controls pass with the known D14 HUD block skipped
for one run. Vanilla unchanged. Executable
`94bfe4480d9f4a466c848b8fefbb1abb6a6805cb09db49377400a7dc585d75f9`.
[Note 411](411-d08z9-stuck-weapon.md).

## 2026-11-07 - D10H2 closed

User accepted. D10H2 is Done: aim queries
use the rounds' own actor test and rounds follow the aimed enemy's step
(note 410). Executable
`0a960573b50f1779f37930d11bf06c07b8c45f2ecea54d39ffc42c621ccf77ae` is the
regression baseline. No framework edit.

## 2026-11-07 - D10H2: rounds that leave on target land (Needs playtest)

Most of D10H1's pistol chase misses were its fixture (debug-port byte writes
racing the round's sweep). Two real causes were fixed for Modernized view
aiming:

- The crosshair and auto aim now ask the round's own actor test (the model
  box) instead of a coarser one that reached past the pig cop's body.
- A round aimed at an enemy follows that enemy's own step before its first
  sweep (`roundfollow`).

On a game-thread slide fixture, 95 of 97 drawn-on rounds landed. Still
targets, D10H3 auto aim, D10G3 and `ttk-aim-test` are unchanged. Executable
`0a960573b50f1779f37930d11bf06c07b8c45f2ecea54d39ffc42c621ccf77ae`.
Details: MODERNIZATION_JOBS.md D10H2, note 410. No framework edit.

## 2026-11-07 - D08J3A closed

User accepted (testing was solid). D08J3A is Done: on climbs, ledge hangs and the monkey bars the third-person clear lens floor is 96 (the ground keeps 450), so the lens stays in front of the climbed surface. Executable `6ecfe38fb8b80476de41f6824381351da066b9dbf452093325c550008b3dd0c3`. Note 400.

## 2026-11-07 - D08J3A: climb camera keeps the lens in front of the wall (Needs playtest)

Climb camera sweeps (ladder, chain, climbing wall, ledge, monkey bars; private
fixtures) found the D10F1 450 floor holding the lens inside the climbed wall
on chains and ledge hangs when viewed from the wall side. Attached to a climb
or hang the floor is now 96 (the ground keeps 450), so the lens stays in front
of the surface. Ladder and climbing wall unchanged; 180 Hz matches 60.
Native controls (153 groups) and aim pass. Executable
`6ecfe38fb8b80476de41f6824381351da066b9dbf452093325c550008b3dd0c3`.
Details: MODERNIZATION_JOBS.md D08J3A, note 400. No framework edit.

## 2026-11-07 - D08J6F closed

User accepted. D08J6F is Done: in third person, armed on a ladder, climbing wall or
ledge hang, Duke swings out on his holding hand or fires across his body and
can shoot in every direction. Executable `b4a6a545ea92e08eadca947e3143e6a61a26f0ccb34e8d24b7ac01adb3436daf` is the regression baseline.
No framework edit; the runtime patch export is unchanged. Still open outside this job: the D14 HUD assertion block (lines 1751-1765) and the `ttk-near-test` link error (`cowboy_hat_mesh`).

## 2026-11-07 - D08J6F: swing out on the grip (Needs playtest)

Third person, sidearm out on a ladder, climbing wall or ledge hang: aims far
to Duke's right or behind him swing him out on the holding hand (up to 100
degrees) so the pistol reaches; to his left he fires across his body. Round
2 after the user's playtest: nothing is refused, he shoots in every
direction. First person and Vanilla unchanged. Executable
`b4a6a545ea92e08eadca947e3143e6a61a26f0ccb34e8d24b7ac01adb3436daf`.
Details: MODERNIZATION_JOBS.md D08J6F, note 377. No framework edit. The
controls suite still needs the D14 HUD block (lines 1751-1765) bypassed to
reach the climb groups; `ttk-near-test` still fails to link
(`cowboy_hat_mesh`). Open question: the D08J6A chain/wall let-go route now
lands with selection 5 (was 4); not from this job.

## 2026-11-07 - D08J6C closed

User accepted. D08J6C is Done: armed on a
ladder, chain/pole, climbing wall or monkey bars, first person keeps the off
hand on the hold beside the pistol viewmodel. Executable
`bfd83ade959a8b3f2bca73ef0bcb408f5ba119644a9c33b2ed20aae83d9c851a` is the
regression baseline. No framework edit; the runtime patch export is
unchanged. Still open outside this job: the D14 HUD assertion (line 1751)
and the `ttk-near-test` link error (`cowboy_hat_mesh`).

## 2026-11-07 - D08J6C: firing while climbing in first person (Needs playtest)

Armed with the sidearm on a ladder, chain/pole, climbing wall or the ceiling
monkey bars, first person now keeps the off hand on the hold (contact rig, as
holstered) beside the pistol viewmodel; before, the off-hand arm was hidden.
Fixture captures, native controls/aim/input pass. Executable
`bfd83ade959a8b3f2bca73ef0bcb408f5ba119644a9c33b2ed20aae83d9c851a`. Details and limits:
MODERNIZATION_JOBS.md D08J6C, note 377. Open outside this job: the D14 HUD
assertion (line 1751) and `ttk-near-test` link error (`cowboy_hat_mesh`),
both failing at HEAD.

## 2026-11-07 - D36H11 closed

User accepted. D36H11 is Done:
in first person the Freezer's left hand holds its ready grip and stays on
the weapon through idle, firing, running and crouching. Executable
`5f5e4eaefdd742983930274ffea1344260b374d2371461dfb5f5054a8d83d83e` is the
regression baseline. No framework edit; the runtime patch export is
unchanged.

## 2026-11-07 - D36H11: Freezer left hand stays on the weapon (Needs playtest)

In first person the Freezer's support glove now holds the ready grip through
firing, running and crouching and sits against the housing's left side
(slot 11 only; hold clip 29 key 0, chain shifted 30 up / 40 toward the eye).
Before, the firing clip threw the left arm off the weapon. Private captures
at FOV 60/90/120 and 180 Hz; `ttk-input-test` passes. Executable
`5f5e4eaefdd742983930274ffea1344260b374d2371461dfb5f5054a8d83d83e`. Details
and limits: MODERNIZATION_JOBS.md D36H11. Awaits the user's playtest.

## 2026-11-07 - D08A37 closed

User accepted. D08A37 is Done
([note 409](documentation/409-d08a37-switch-while-firing.md)). In Modernized
a number key, the wheel, ; / ' or X switch weapons while fire is held, in the
air and while the weapon is busy: the choice waits (1.5 s), the current shot
finishes, the old weapon is put away (the Gatling's loop stopped) and held
fire carries to the new weapon. Vanilla unchanged. Executable
`9adb09035646ff7a2c2745e5ad07cf7f3394cd796b458f4a77f8e853d9c55d79` is the
regression baseline. No framework edit; the runtime patch export is
unchanged. Open outside this job: the `ttk-controls-test` D14 widescreen HUD
assertion (line 1751), failing on the clean baseline too.

## 2026-11-07 - D08A37: weapon switching while firing or jumping (Needs playtest)

User reported problems with weapon switching while firing and while jumping,
and could not switch specifically to the Desert Eagle. Decided first: finish
the shot, then switch; held fire carries to the new weapon. In Modernized a
number key, the wheel, ; / ' or X now queue (up to 1.5 s) instead of being
dropped while fire is held, in a draw, a reload or a landing. While one waits,
the game's fire input is released so the shot finishes through the original
release (the Gatling's loop stops), the post-shot tracks are cut to rest
(Desert Eagle 14, Gatling/Freezer 32, shotgun pump 26/23), the original
holster and draw run, and held fire resumes at the new weapon's ready loop.
Measured (private copies, slot 8): holster 0.12 to 0.38 s after the key for
the Desert Eagle, shotgun, Gatling, RPG, Energy Weapon, Buffalo Rifle and
Freezer, 0.77 s for the crossbow group; the new weapon fired with fire still
held, on the ground and in a jump; the weapon already out keeps its burst;
Vanilla unchanged. `ttk-controls-test` has a new D08A37 group (the suite's
D14 HUD assertion fails on the clean baseline too); input and aim tests pass.
Executable `9adb09035646ff7a2c2745e5ad07cf7f3394cd796b458f4a77f8e853d9c55d79`.
[Note 409](documentation/409-d08a37-switch-while-firing.md).

## 2026-11-07 - D08Z8 closed

User accepted (very close now).
D08Z8 is Done ([note 408](documentation/408-d08z8-mantle-while-firing.md),
revision 7). In Modernized, mantling and jump grabs no longer stop the
shooting: with the Desert Eagle out Duke climbs armed and fires throughout
(walked mantles, run-jump object mantles, jump grabs of ledges); with another
weapon a jump climb swaps to the sidearm at the catch (its loop sound stopped,
SIDEARM RETURN as on climbs); E at ladders and other uses is never held up.
Vanilla unchanged. Executable
`78a37fe292018b8eb293973cc684531dbdabef7c1e8fb20f4f6038c3d04da06b` is the regression baseline. No framework
edit; the runtime patch export is unchanged. New Todo: D08A37 (weapon
switching while firing).

## 2026-11-07 - D08Z8 revision 7: the sidearm question no longer blocks ladders and other E uses (Needs playtest)

User: after a Gatling run-jump mantle while shooting, weapons could not be
changed and mantling stopped working. Reproduced on a private copy of slot 8: after
the climb Duke holds the Desert Eagle (the swap, SIDEARM RETURN never), and
E with it toward the wall in front of the dumpster did nothing for 2 s. That
wall carries a ladder out of reach (D08J1 leap): revision 2's question ("does
the original mantle here?") held the E stow while it waited, but walking into
a ladder never reaches the obstacle action, so it ran to its 2 s limit with E
held and the leap, which needs the weapon away, never came. Now the question
answers "no mantle" at once when a ladder is ahead (D08J1's leap geometry,
split out of `ladder_leap_ready` without its equipment test) or a ladder top
is below (D08U), after two refused obstacle actions in a row (a wall, a
switch), or after 0.67 s held without contact (was 2 s). Revision 1's fire
hold also ends when a ladder (mode 3) or monkey bars (7) climb starts, so
D08J8's sidearm draw and fire there work. Measured: Desert Eagle at that wall,
no fire: "no" in 0.2 s, stow, leap, ladder, top; with fire (full clip) and with
the Gatling: stow, leap, ladder, the sidearm drawn and firing at the top.
Weapon changes after the climb work (3, 4, the wheel). Unchanged and not new:
a number key while fire is held waits for the weapon's idle pose (the same on
the ground with no climb, every weapon). Regression set: dumpster walk-in
(Desert Eagle) and run-jump (Gatling), ledge jump (Desert Eagle, Gatling) all
climb armed. `ttk-input-test` passes. Executable `78a37fe292018b8eb293973cc684531dbdabef7c1e8fb20f4f6038c3d04da06b`.

## 2026-11-07 - D08Z8 revision 6: the Gatling's sound stops at the swap; object jump mantles swap too (Needs playtest)

User: with the Gatling Gun the sound kept playing. The
Gatling's fire starts a loop (`0x1010`, handle `+0x260`, spin flag `+0x224`
0x800); the original stops it at the fire end (`0x80058bd4`: clear 0x800 and
`+0x81c`, stop the handle with `0x8006af44`, spin-down `0x1011`). The host's
instant swap to the sidearm skipped that, so the loop played on (handle still
live after the swap, measured). Now every host swap to the sidearm (D08Z8 jump
grabs and mantles, D08J8 climbs) stops the swapped weapon's loop at the next
player update the same way, the spin-down only for the Gatling. Also: with
revision 5 no weapon stows in a jump with fire held, so the object jump mantle
(`ledge_reach_mantle`, the dumpster) now swaps any other weapon for the
sidearm too (one shared `sidearm_swap_in`). Private copy of slot 8: Gatling
and shotgun run-jump onto the dumpster and to the ledge all climb with the
pistol drawn, the loop handle cleared at the swap; Desert Eagle unchanged;
`ttk-input-test` passes. Executable `74fc48d7664b1019af65e238ea645939b6bfab97e72d52a50c0ea29fa5d563aa`.

## 2026-11-07 - D08Z8 revision 5: any weapon, jump grabs swap to the sidearm (Needs playtest)

User: the same ledge jump while firing the shotgun; Duke should still
mantle it and pull the sidearm out (with any other weapon too).
Before: revision 1 hid fire, the shotgun's pump never settled, so no stow and
no reach; Duke fell short with one shot. Now, in a jump with fire and E held
and a weapon other than the sidearm (sidearm ammo available), fire stays on
and each update the original ledge acquisition `0x80055208` is tried on a
saved Duke (every byte put back); where it would catch, the jump enters the
reach 109 as the reach does, the original's next reach update catches, and at
that grab the sidearm takes the weapon's place as D08J8 does on climbs
(`climb_swap_from`, SIDEARM RETURN) and is drawn in the hand. No ledge: the
weapon stays. Shotgun, private copy of the new slot 8: 148 at 1.19 s, the
pistol drawn at the grab, first shot 0.45 s later, hang, one-handed pull-up,
firing on top; third person and 180 Hz the same (screenshots). Desert Eagle,
shotgun without fire (unarmed grab) and a fire + E jump with no ledge (keeps
the shotgun) unchanged. Executable `240ccc9b776a14210b75c2fc9ac09aa869ee834b2f64d291d94123decb4b9263`.

## 2026-11-07 - D08Z8 revision 4: jump grabs of ledges keep the Desert Eagle (Needs playtest)

User (new UI slot 8, the alley dumpster): run-jump to the ledge ahead while
shooting, Duke could not mantle it. A wall ledge, not a climbable
object: the original reach `0x800557f8` enters reach 109 (then grab 148,
hang 149, pull-up 140) only when the upper pose lacks table bit 8, so with fire
held (no stow) it never reached. Now, right after the reach at the ballistic
hook, the armed sidearm with fire held, E and the D08X reach armed makes that
one transition; the original catches on its own and fires through 109 / 147 /
148 / 140 (no 0x2000 refusal). One flag for every armed sidearm climb
(walked mantle, jump mantle, jump grab) marks the hang as the climb's
sidearm, so W / E pull up one-handed (D08J7C); before, an armed jump mantle
that ended in a hang (the dumpster) stayed there. Private copy of the new slot
8, full clip: ledge jump 109, 148, 149, 140, on top, gaps 0.16-0.24 s with one
0.33 s at the hang to pull-up hand-off; dumpster run-jump (two timings) 139,
149, 140, on top, one 0.27 / 0.44 s gap at the same hand-off; 60 and 180 Hz,
third person the same; no-fire ledge jump unchanged (stow, unarmed grab). The
save's own clip (2 rounds) empties at takeoff: the Desert Eagle's reload then
takes about 0.9 s of the jump. Executable `3849d05174c4d6300e97f5d6b1d072fbb2021d1680c207310c1be0564914597c`.

## 2026-11-07 - D08Z8 revision 3: run-jump mantles keep the Desert Eagle (Needs playtest)

User: walking up and mantling while shooting worked, but a run-jump
mantle still paused and was not smooth. Cause (slot 8 post, private
copy): in a jump, revision 1's held-fire rule took fire off the pad so the
weapon could stow in flight, and the jump object mantle
(`ledge_reach_mantle`, D08X) only started unarmed: about 0.6 s without a shot,
a holster and a redraw. Now, with the climb sidearm out in a jump (takeoff 96
or mode 9), E keeps fire (with fire held the stow never runs), and the jump
mantle takes the armed sidearm through `jump_mantle_start` (D08Z2 hand-off,
D08J8 fire through the climb, one-handed pull-up). A mid-air stow the mantle
interrupts returns the gun ready (5), not the rest of the stow. Run-jump with
fire held: 137 at 0.13 s after takeoff (was 0.79 s), a shot every ~166 ms
throughout, largest gap 0.20 s (60 and 180 Hz, third person the same;
screenshots at 180 Hz). Without fire: armed, gun ready on top, no stow. Walking
mantles unchanged. `ttk-input-test` passes (flight case added). Executable
`db919fa00977881b97e2016df12c5a7527c7504c9875b27a1b737602b4aab5c0`.

## 2026-11-07 - D08Z8 revision 2: the Desert Eagle climbs without a pause (Needs playtest)

User: not smooth enough; the mantle should be unintrusive, and with the
Desert Eagle already out Duke should keep shooting throughout.
New `recomp/src/ttk/sidearm_mantle.inc`: with the climb
sidearm out on the ground, E first asks the game's own obstacle action
(`0x80051cf0`, from the walk / run handlers) whether it mantles here, as D08J9
asks the door finder, and the stow waits for the answer. At the action's
entry Duke is lent to the original as a holstered Duke sees it (equipment 0,
a free upper pose, Cross this tick) until this update's fire request entry,
where the weapon is put back; the original's line-up and mantle choice stay
its own. A mantle answers E: no stow, the shooting never stops (D08J8 drives
the sidearm through 134..139 and the one-handed pull-up), and without fire the
upper body plays the climb and the gun pose returns on top (the D08Z2
hand-off, now one shared `mantle_upper_handoff`). No mantle, a ladder, no
movement input or no contact within 0.4 s of a tap (2 s held) falls back to
revision 1. Slot 8 post, private copy: fire held, W+E: equipment 2 and a shot
every ~165 ms from the walk-in through 139, the hang, 140 and onto the top
(first and third person, 60 and 180 Hz, screenshots); a running tap mantles at
0.57 s (revision 1: 1.14 s); no fire: armed climb, gun pose back on top;
shotgun, a later fire press, E standing still (stow at once) and the slot 10
door (armed kick) unchanged. `ttk-input-test` passes (revision 2 group added).
Executable `5b370e4507a14a935640556e3a389f89e1dff89fd72c098e40a39c7dab5003ae`.

## 2026-11-07 - D08Z8 mantling while firing (Needs playtest)

Cause: E with fire already held did nothing. Held fire canceled the pending
E interaction (`pc_input.cpp`), and the E stow waits for an idle upper body,
which the fire track never reaches; without the stow the original refuses the
mantle (Duke walks into the post, 72 / 74, then stands). Fix (Modernized): an E pressed
while fire is held wins. Fire is kept off the pad until the original stow and
the climb have begun (through E's Cross pulse, so held fire's own draw cannot
take the weapon back out), then D08J8 mantle fire takes over; only in ground
movement (in a hang E stays the D08J8 pull-up). A fire press after E still
cancels the E. Private offscreen runs on a copy of UI slot 8 (the post): fire
held, E standing (first and third person), a running approach with an E tap,
and the shotgun all mantle (139/140) and fire through the climb with the
sidearm; before, none did. On open ground E over held fire now stows and
redraws as a plain E does (firing resumes after about 1.1 s).
`ttk-input-test` passes with a new D08Z8 group. Executable
`e13f554fda1fe6cd2437c38c859075754e9dc9d2ec7342af3fbbf29a7a945779`. [Note 408](documentation/408-d08z8-mantle-while-firing.md).

## 2026-11-07 - D08A32 closed

User confirmed the Desert Eagle reload fixed and accepted.
D08A32 is Done ([note 407](documentation/407-d08a32-ammo-icons.md)). In
Modernized every weapon shows its own ammo icon in the bottom-right box (the
Gatling keeps the game's belt); the crossbow, Desert Eagle, energy weapon and
freezer animate. Vanilla unchanged. Executable
`2a6f59a4426c42f5436b73333332967783cacfab2611372d2bdfd69ac6526322` is the regression baseline. No framework
edit; the runtime patch export is unchanged. New Todo: D36H11 (Freezer
first-person left hand), D08Z8 (held fire stops a mantle, slot 8 post).

## 2026-11-07 - D08A32 in-game integration (Needs playtest)

The approved round 3 icons are in the game (Modernized): each weapon's own
icon in the bottom-right ammo box, the Gatling gun keeps the game's belt.
Drawn like the gadget icons (the original sprite call at the box's icon
cell, its 16x16 cell and palette loaded in front of it), with the belt's four
records at width 0 for that frame. Art tracked in `recomp/assets/ui/ammo/`;
`recomp/tools/local/build_ammo_icons.py` writes `recomp/src/ttk/ammo_icons.h`
(`test_ui_art.py` checks it). Animations on the game clock: crossbow bolts by
count, Desert Eagle magazine following the clip (player `+0x230`, rounds x
256, found by a live probe; refilled about 1.06 s after the clip's last
shot), energy atom and freezer glow per shot; redraws take the live frame's
choice through RenderState. Offscreen (UI slot 12 copy): all 14 weapons at
16:9 framed and borderless and 4:3, firing logs for the four animated icons
match the designs, 180 Hz redraws show the icons, Vanilla draws none.
`ttk-controls-test` stops at the D14 layout check before and after this
change (D20J's air box; pre-existing). Executable
`b5dc76b36597bd3696e35a60aa7a2689f0b89e08274e2eb71ea1bfef4489ab6b`.
[Note 407](documentation/407-d08a32-ammo-icons.md).

## 2026-11-06 - D20J closed

User accepted. D20J is Done
([note 406](documentation/406-d20j-air-box-right.md)). In Modernized the air
box is drawn on the right at the top of the countdown stack above the ammo box
and appears in place without the original's rise; LEVEL STATS keep the
bottom-left band. Vanilla unchanged. Executable
`a76810b8d0cdc1bfa53ce5ea238fa335ecff46a21538189b5567ec070795acba` is the
regression baseline. No framework edit; the runtime patch export is unchanged.

## 2026-11-06 - D20J the air box moves right (accepted)

User design: show the air box on the right with the other countdowns instead of
moving LEVEL STATS. Modernized draws status bar element 3 at the top of the
right-hand stack above the ammo box (`recomp/src/ttk/gadget_hud.inc`, inside the
saved D14/D08A6 layout window) and appears in place without the original's
rise (revision 2); Vanilla keeps it above health, rise included. Seen offscreen
at 16:9 borderless 60 Hz, 4:3 full boxes 180 Hz and Vanilla; a real dive, the
underwater jetpack, Bio Mask / goggles and STATUS BARS HIDDEN wait on the
playtest. Executable
`a76810b8d0cdc1bfa53ce5ea238fa335ecff46a21538189b5567ec070795acba`.

## 2026-11-06 - D08J9 closed

User accepted. D08J9 is Done
([note 405](documentation/405-d08j9-doors-and-shooting.md)). With a weapon
out, E kicks any door open through the game's own finder and Action press,
and the weapon fires through the kick as on open ground (its own rate, pump
and cycle). Left click never opens a door. Holstered doors and Vanilla are
unchanged. Executable
`25253bf04fd558d130ba1b34867002a45c715926b48ac816676337ec5daa8e6f` is the
regression baseline. No framework edit; the runtime patch export is
unchanged.

## 2026-11-06 - D08J9 doors and shooting, rewritten (Needs playtest)

[Note 405](documentation/405-d08j9-doors-and-shooting.md). User (UI slot 10):
the shotgun rapid-fired or went silent at a door, shots glitched, and
sometimes Duke could not fire and open the door at the same time; the user was open
to rewriting the open-door code. The D08J8C probe and host-driven fire
tracks (`door_fire.inc`) are replaced by `door_use.inc`. E with a weapon out
asks the game's own finder and makes the original Action press for that call
only (nothing sent through the pad), so E works at every door, also with fire
held. Through the kick the weapon runs as the original's own, at the ground
rate, with its own pump and reload: only for the animation runner, the kick's
weapon gates (committed bit 0x40, 116's table bit 0x20000) are lent and put
back before the fire request, under a host call (no savestate inside). Left
click never opens a door. Measured on a copy of slot 10 with ten weapons and
eight input patterns at 60/120/180 Hz and in first person. Every armed kick
opens the door, and held-fire gaps match the ground (pistol 167 ms, shotgun
800-834 with the pump, Gatling 100, crossbow 900, Buffalo 1.05 s,
flamethrower/energy 45-90). The first round lands 55-70 ms after fire, or
under 200 ms after E (shotgun before: 1.6 s). `ttk-controls-test` (door group
rewritten), `ttk-input-test`, `ttk-aim-test`, profile tests and the guard
audit pass. No framework edit, no new hook. Executable
`25253bf04fd558d130ba1b34867002a45c715926b48ac816676337ec5daa8e6f`.

## 2026-11-06 - D17BE closed

User accepted. D17BE is Done
([note 404](documentation/404-d17be-street-car-folded-quad.md)). In
Modernized's unified renderer, a static prop quad folded along its diagonal
is drawn as its front-facing half when the original's first-half cull drops
it, so the TIME TO KILL street car's panel under the cabin no longer pops out.
Vanilla and Classic are unchanged. Executable
`bb86f81ba91c4aa25dde2859cab250d6422ef08874c90e6e9ab094b648d453ec` is the
regression baseline. No framework edit; the runtime patch export is
unchanged. Before/after images for the README:
`research/before-after/d17be-street-car/` (local).

## 2026-11-06 - D17BE the car's folded panel draws its front half (Needs playtest)

[Note 404](documentation/404-d17be-street-car-folded-quad.md). The car is one
static prop mesh (`0x80126350`). The panel in the gap under the cabin, face
`0x8012655c`, is a quad folded along its diagonal. The original culls an object
quad by its first half alone, so when that half turned away the whole panel
went, including the half that faces the camera, and the street showed
through. It popped in and out as the view moved. The game's own packets show
the same gap: the original game's cull, not a renderer regression. Now, in
Modernized's unified renderer, a static prop quad whose first half faces away
but whose second half (1 3 2) faces the eye is drawn as that triangle
(`near_clip.cpp`; actors, Duke's body, the first-person layer and the sky
excluded; `DNTTK_FOLDED_QUADS=0` developer switch). Private runs: the panel is
there in every step of fine sweeps right and up (the street before). Other
slots' saved views are unchanged apart from animation, Vanilla is identical,
`ttk-controls-test` PASS. Before/after: `research/before-after/d17be-street-car/`
(local). Executable
`bb86f81ba91c4aa25dde2859cab250d6422ef08874c90e6e9ab094b648d453ec`. No
framework edit, no new hook.

## 2026-11-06 - D10H3 closed

User accepted. D10H3 is Done at revision 3
([note 403](documentation/403-d10h3-eduke32-auto-aim.md)). OPTIONS > ADVANCED >
COMBAT > AUTO AIM: EDUKE32 (every view-aimed weapon but throws) / HITSCAN
(default: Desert Eagle, Combat Shotgun, Gatling, Buffalo Rifle) / OFF /
ORIGINAL; EDuke32's 48/2048 cone, nearest visible and reachable enemy, never
NPCs or props; profile schema 70. Executable
`6ec91c61f9f223cd3d615593da043a1c8d0dd69503b828b8e3ca0dda0da11f4f` is the regression baseline. No framework edit; the
runtime patch export is unchanged.

## 2026-11-06 - D10H3 revision 3: AUTO AIM EDUKE32 / HITSCAN / OFF / ORIGINAL (Needs playtest)

The user asked for four settings: EDuke32 (all auto aim), hitscan only
(the weapons described plus the Buffalo Rifle), off, and original. [Note 403](documentation/403-d10h3-eduke32-auto-aim.md).
**HITSCAN** (default; EDuke32 `cl_autoaim 2`): Desert Eagle, Combat Shotgun,
Gatling and now the Buffalo Rifle. **EDUKE32** (`cl_autoaim 1`): every
view-aimed weapon but throws (Crossbow, RPG, Freezer, Flamethrower, Energy
Weapon too; the beam locks the auto aimed enemy). Never NPCs in either.
Profile schema 70 (`--aim-assist eduke32|hitscan|off|original-lock`): the test
builds' `duke3d` and schema 69 `eduke32` become `hitscan`. Evidence:
`ttk-aim-test` and `test_player_profiles` 131 pass; lab: Buffalo Rifle on
HITSCAN, Freezer and RPG on EDUKE32 auto aimed at a pig cop 4-8 degrees off.
Not run in game: Flamethrower, Energy Weapon, Crossbow on EDUKE32. Executable
`6ec91c61f9f223cd3d615593da043a1c8d0dd69503b828b8e3ca0dda0da11f4f`.

## 2026-11-06 - D10H3 revision 2: never NPCs, named EDUKE32 (Needs playtest)

User: the auto aim targeted the strippers; it must never target NPCs,
and the setting is named "EDuke32" rather than "Duke 3D".
[Note 403](documentation/403-d10h3-eduke32-auto-aim.md). The rooms'
targetable lists also hold dancers and civilians (class 8), props (class 9)
and Duke's type. Auto aim now takes only types with the hostile flag
`0x10000000` and never class 8 (type table or actor `+0x15`); measured: every
civilian and dancer type lacks the flag, every enemy, flyer and turret type
has it (EDuke32 likewise aims only at enemies). An NPC under the crosshair
gets no exact point either. AUTO AIM's choice is now **EDUKE32** (`eduke32`,
`--aim-assist eduke32|off|original-lock`); revision 1's saved `duke3d` is
renamed in place with a notice. Evidence: `ttk-aim-test` (dancer, also under
the crosshair, prop, class 8 actor, old value: never; pig cop: aimed) and
`test_player_profiles` 131 pass; level 1 pig cop still auto aimed at 4 and 8
degrees. Not verified in game at the strippers (no offscreen way to stand
Duke in front of a dancer). Executable
`961205da53784915d53c74ccec5c5f0313a48d2dfa5df80728449831f88d40d9`.

## 2026-11-06 - D10H3 AUTO AIM DUKE 3D (Needs playtest)

[Note 403](documentation/403-d10h3-eduke32-auto-aim.md). OPTIONS > ADVANCED >
COMBAT > **AUTO AIM**: DUKE 3D (default) / OFF / ORIGINAL (moved from ORIGINAL
GAME; profile key `aim_assist`, schema 69, `run.py --aim-assist
duke3d|off|original-lock`; the old default `off` becomes `duke3d` once, a
chosen ORIGINAL is kept; the MODERN scheme preset is now DUKE 3D). DUKE 3D is
EDuke32's `A_FindTargetSprite` with `cl_autoaim 2`: the Desert Eagle, Combat
Shotgun and Gatling (ids 4, 5, 7, 28) aim exactly at the nearest targetable
enemy within 48/2048 of a turn either side of the view (about 8.4 degrees),
slope within 0.625 of the view's, seen from the eye and reached from the
muzzle; RPG, Freezer, throws, Energy Weapon and TTK-only guns never. An enemy
under the crosshair is tried first (the player can pick the farther of two)
and also gets the exact point. Console `autoaim [1..256|default]`. Evidence:
`ttk-aim-test` new D10H3 group passes with all earlier groups;
`test_player_profiles` 131 pass; offscreen lab (`recomp/analysis/d10h3/`,
local): still pig cop 4 and 8 degrees off the crosshair, Desert Eagle 50 of 50
rounds land with DUKE 3D against 0 of 36 with OFF, shotgun and Gatling all
auto aimed, 12 degrees never assisted, RPG never; sliding pig cop at 1900 u/s
43 of 48 land against 33 of 48. Executable
`16cd5f6d8df439478b0308cf28d4c15aca3fb5ac2c8efd53fe1fe96a8b5a63c9`. No
framework edit. Not verified: the real mouse at 180 Hz, the "enemyshoot"
comparison, a game-moved chase, swimming, climbs. Pre-existing, unrelated:
`test_pc_input` asserts schema 65 (already failing at 68), `test_ttk_anim`
needs numpy.

## 2026-11-06 - D08A36 closed

User accepted. D08A36 is Done at
revision 2 ([note 402](documentation/402-d08a36-mid-air-weapon-switch.md)).
In Modernized the number keys, the wheel, ; / ' and X change weapons in jumps
and falls through the native request, and the air switch plays 2x (blend
included) so the new weapon fires before the landing. Vanilla and ground
switches are unchanged. Executable
`c1e6f6239caaac7bdd8421eef3c5d3d404cdaa12457ec1606eee0be8a962772b` is the
regression baseline. No new hook, no framework edit; the runtime patch export
is unchanged.

## 2026-11-06 - D08A36 revision 2: ready to shoot in the air (Needs playtest)

User: switching worked, but shooting could not start until landing. Firing
worked in the air; the switch was too slow (1x in the air, against 1.5x on the
ground), so the new weapon was ready only just before the landing. An air
switch now runs 2x, the generic blend between stow and draw included (the
D08J7B rule). Private standing jumps: every weapon group ready about 0.4 s
after the switch starts and firing before the landing (RPG, Energy Weapon,
Flamethrower, Gatling, Buffalo Rifle, Crossbow, Freezer); running jumps too.
Ground switches unchanged. Controls/input/aim PASS. Executable
`c1e6f6239caaac7bdd8421eef3c5d3d404cdaa12457ec1606eee0be8a962772b`.
[Note 402](documentation/402-d08a36-mid-air-weapon-switch.md).

## 2026-11-06 - D08A36 mid-air weapon switching (Needs playtest)

[Note 402](documentation/402-d08a36-mid-air-weapon-switch.md). The original
accepts a weapon request in a jump (private run: holster, draw and ready play
over jump pose 97 before the landing); our shortcut layer dropped it because
the air has no ground lease. `select_weapon` now takes weapon groups, the
wheel, ; / ' and X in mid air (the D07F air-shot lease, dodge rolls
excluded), through the same native request. Items, the kick, held fire,
draws and Vanilla stay refused. Native controls/input/aim suites PASS (new
D08A36 group); live private runs switched by number key and wheel in standing
and running jumps. Falls are covered natively only. Executable
`83389a8849f2bd98b365fd5bc5c5d4e634ee5b10ca6fad9863d829ba9a1c4c60`. No
framework edit, no new hook.

## 2026-11-06 - D17BD closed

User accepted. D17BD is Done
([note 401](documentation/401-d17bd-pig-factory-water-pocket.md)). In
Modernized, PIG FACTORY's pool room draws its four missing water surfaces:
the two shafts (beside the brick pillar and opposite it) and the two beach
corners, each confirmed in play by the user. Vanilla is
unchanged. Executable
`2ed37ff6b4eebd76c7286200cd3cb87980b6b4c4d6f4684835fdb16f4d6f08c3` is the
regression baseline. One new entry hook (`0x8002EF90`, codegen hash
`0xebce51ea` unchanged); no framework edit. Before/after images for the
README: `research/before-after/d17bd-pig-factory-pocket/` (local).

## 2026-11-06 - D17BD the beach corners, all four patches in (Needs playtest)

User confirmed the second shaft working, then the last two pieces: the corner
in the new UI slot 10 save and its opposite. They are room 62's boxes 5 and 6
(`0x801917d4`, `0x801917ec`): the triangular ends of the pool's sloping beach,
cut by the room's diagonal far wall. Both added to `water_pocket.cpp`'s
table. The surface now runs into both corners. Depth hides the rest of each
square tile (behind the wall or under the dry beach). Flags read as authored,
Modernized and Vanilla. Before/after:
`research/before-after/d17bd-pig-factory-pocket/beach-*`. Executable
`2ed37ff6b4eebd76c7286200cd3cb87980b6b4c4d6f4684835fdb16f4d6f08c3`.

## 2026-11-06 - D17BD the second pocket, opposite the pillar (Needs playtest)

User confirmed the pillar pocket working and asked for the one on the
other side. The new save is in UI slot 10 (UI 7 is still the morning's
MOLOCH save). Room 62's second skipped box `0x80191774` (x 6144-7168, z
2048-4096) is a second shaft, again exactly the box. `water_pocket.cpp` now
takes a table of both pockets. The clear/restore window is closed to saves
and loads (`psx_mod_host_call_begin/end`), and a per-frame hook on
`0x8001fba0` restores anything left over. The new shaft animates (43% of its
pixels, 12% before), the first pocket is unchanged, Vanilla flags read as
authored. Before/after: `research/before-after/d17bd-pig-factory-pocket/opposite-*`.
Executable `62f98ace28d40d3fb9ebaebcae170ee8425353967abcc6aebde307542098d506`.
Two more patches follow, one at a time.

## 2026-11-06 - D17BD the pillar pocket gets its water (Needs playtest)

[Note 401](documentation/401-d17bd-pig-factory-water-pocket.md). The user
confirmed the surface is treated as water, then chose option 2.
The two water passes skip any box whose first halfword has bit 0 set, and
room 62's pocket box (`0x8019178c`) has it set. Room 62's shaft walls are
exactly that box (x 1024-2048, z 2048-4096, rim y 3456, water 3584). The
new `recomp/src/ttk/water_pocket.cpp` (Modernized only) clears the pocket's
bit while the builder `0x8002ef90` starts on the pool's box and sets it again
when the builder starts on the pocket. The game's own builder then draws it.
New entry hook in `game.local.toml` (one generated line, codegen hash
`0xebce51ea` unchanged). Private runs: the pocket animates (99% of its pixels,
47% before), matched first-person and third-person before/after, the flag
reads as authored in 60 RAM samples and after a reload, Vanilla unchanged.
Before/after images for the README are in
`research/before-after/d17bd-pig-factory-pocket/` (local). Executable
`f850e6e356ca7a38434b20d235d6ad1bcab2e6861faf83f31ca05fc1b3b876ac`.

## 2026-11-06 - D17BD report: the pillar pocket is an authored gap (Needs decision)

[Note 401](documentation/401-d17bd-pig-factory-water-pocket.md). User clip
`Video_2026-11-06_10-44-51.mp4` from UI slot 10: from the far ledge, the
square pocket beside the brick pillar has no water surface. Reproduced on a
private copy (Duke moved 2300 units ahead and turned round). The surface is
missing the same way in the default build, with `DNTTK_NEAR_CLIP=0` (the
game's own packets) and with `DNTTK_WATER_CLIP=0`. Every tile the game builds
is drawn. The water grid is x 2048-6144, z 1024-6144 (room-local). In level
RAM it is the box at `0x80191760` (field 62). The pocket is the next box,
`0x80191790` (x 1024-2048, z 2048-4096, the same surface height), with that
field 0: a volume, but not a rendered water surface. Same class as D17AS /
D17AO. Options: leave as authored, a Modernized-only water patch over the
pocket (like D17AO1), or a game-wide rule (not recommended without a
survey). No game code changed.

## 2026-11-06 - D44C closed

User accepted after playing it: all working.
D44C is Done
([note 400](400-d44c-overlay-earthquakes.md)): the MINER 69ER
tremor rooms hold an earthquake while Duke is inside, and the OBEY OR DIE /
PIG FACTORY robot turrets and the WING'ED DEATH and Moloch landings start 16
tics. Executable
`10b1afe336b4dbc725ba499b8805bd1c51dfed61d91603388b6c29ef433bb6b4` is the
regression baseline. No framework edit; the runtime patch export is
unchanged. Backlog from this job: D45 (MINER 69ER drill drama), D17BD (PIG
FACTORY water).

## 2026-11-06 - D44C the OBEY OR DIE turrets quake

User: types 621-623 are a robotic turret that drives around, two at the
start of OBEY OR DIE (UI slot 6, runtime 5). Shooting them on a private copy
destroyed one: the native shake from the overlay return `0x800cbcf0`
(strength 400) became a 16-tic earthquake. So D44C's LEVEL05/09 source is the
robot turrets, not vest bombers as first read (it blows up through a level
copy of the vest's blast); labels renamed (trace `robot turret`, counter
`robots`). Seen in play now: tremor, WING'ED DEATH, the turrets. Not yet:
Moloch's landing and stomp, PIG FACTORY's turrets (the same code). Still
Needs playtest.

## 2026-11-06 - D44C user save states; D45 and D17BD registered

User playtest: the rumble is very effective in the MINER 69ER drill
section. Save states (UI
slots; runtime one lower), run on private copies of the player's cards with
the D44C executable:

- UI 8 (WING'ED DEATH), one axe: the boss lands, native shake request from
  the overlay return `0x800cb704` (strength 450), replaced by a 16-tic
  earthquake. The overlay source path is confirmed in play.
- UI 9 (MINER 69ER bomber): shot, then walked at: an ordinary vest pig (type
  1044, the D44A vest source), 16 tics. Not one of the level copies (types
  621-623 in OBEY OR DIE / PIG FACTORY), which remain unseen in play (the user
  could not find the pig bomber in PIG FACTORY).
- UI 7 (MOLOCH), strafe left: the explosive items behind Duke go up through
  the barrel routine (D44A), 3 or 4 barrel earthquakes a run. The boss's own
  landing and stomp sources (`0x800cb7fc`, `0x800cb964`) and his death were
  not reached in these runs; the user reports an earthquake when he dies.

D44C stays Needs playtest (the user has not accepted it yet). New Todo jobs
(stand-up only, no work):

- **D45** MINER 69ER drill section drama (UI slot 11): tasteful additions
  (explosions on arrival, set-piece moments) that complement the drill and
  its puzzle, inspired by Duke 3D levels like LA Rumble; small level
  editing, not a redesign. The user asked for this to stay on the backlog
  only, not worked on now. Whether the tremor earthquake stays on permanently is still
  being judged by the user.
- **D17BD** PIG FACTORY water does not cover the whole area: the texture is
  missing over part of it (UI slot 10).

## 2026-11-06 - D44C the overlays' own shakes quake (Needs playtest)

[Note 400](400-d44c-overlay-earthquakes.md). User: the train
stays as it is; the MINER 69ER tremor rooms, the OBEY OR DIE / PIG FACTORY
blown-apart types and the WING'ED DEATH and Moloch attacks become
earthquakes. The LEVEL05/09 code is the level's own vest bomber (a fuse on
Duke's distance), so those get the vest's 16 tics; the two bosses' landings
and Moloch's stomp get 16 tics. They are five overlay return addresses into
D44A's hook of `0x80028a2c`, each accepted only under its authenticated
level tag (the interpreter's `jal` passes the overlay return address). In
MINER 69ER, rooms 28, 35, 36 and 38 keep an earthquake running while Duke is
inside (topped up by 16 tics, the pattern unbroken), and the tremor's native
jitter is cleared at the camera update entry (`0x8003ade4`; a stronger shake
still plays). Modernized with EARTHQUAKES on only. No framework edit or new hook.

Private runs: room 36 and 38 held, a sustained earthquake and no native
shake; option off and Vanilla keep the native tremor; the D44B train
regression matches (48 tics at field 413). Not exercised in play: the level
vests (a spawned 622 fled and took no damage) and the boss landings (no
landing in 60 s idle). Native controls 153 PASS, aim passes, overlay guards
match 21 levels. Executable
`10b1afe336b4dbc725ba499b8805bd1c51dfed61d91603388b6c29ef433bb6b4`.
Open: save states for a vest bomber and the two boss fights; whether a
full-strength earthquake suits the mine rooms.

## 2026-11-05 - D44B closed

User accepted. D44B is Done: the TIME TO KILL subway
train crash starts a 48-tic earthquake
([note 399](399-d44b-scripted-earthquakes.md)). The user's
playtest also found the gas canisters, the turret and the flaming barrels
quaking through D44A's barrel source (blast routine `0x80097090`). The other
overlay shakes (MINER 69ER tremor rooms, OBEY OR DIE / PIG FACTORY blown-apart
types, WING'ED DEATH and Moloch boss attacks) keep the native jitter.
Executable `d24f6a94247e680abfd30b3deeb87695f61ad7fd8f695311b4c3623b61398abe`
is the regression baseline. No framework edit; the runtime patch export is
unchanged.

## 2026-11-05 - D44B the subway train crash quakes (Needs playtest)

[Note 399](399-d44b-scripted-earthquakes.md). The user suggested the
TIME TO KILL train for this (save state UI slot 10, E at the
booth). The LEVEL00 train (type 77) is a five-state machine in the overlay
(jump table `0x800caa2c` on `+0x35`); the crash is the step from state 2 to 3
(`0x800cca2c`, X below 8001), with no native shake. Modernized now starts a
48-tic earthquake (1.6 s, Duke 3D's SE 2 length) on that frame
(`earthquake_scripted`, LEVEL00 authenticated by `first_map()`). Private runs:
the start lands on the impact frame in third and first person; option off no
earthquake. Native controls 153 PASS, aim passes, overlay guards match.
Executable `d24f6a94247e680abfd30b3deeb87695f61ad7fd8f695311b4c3623b61398abe`.

Overlay survey: MINER 69ER holds a small native tremor in four rooms; OBEY OR
DIE and PIG FACTORY carry a level copy of the blown-apart death (types
621-623); WING'ED DEATH and Moloch shake on boss attacks. All keep the native
jitter for now (user's choice). The gas canisters near the booth already
quake through D44A's barrel source (the user confirmed the gas canisters
rumble now; the live game counted 2 trains and 6 barrel blasts). Open: the
length, the candidates.

## 2026-11-05 - D17AO1 closed

User accepted. D17AO1 is Done at
revision 2 ([note 398](398-d17ao1-borrowed-sky.md)); executable
`95867765e3c80af34643cefbeeeab565b66dfa15765f39710fc5dd522bb28718` is the
regression baseline.

## 2026-11-05 - D17AO1 revision 2: no stray textures (Needs playtest)

The user saw a texture sheet where distant hills usually are (fine while
paused). Revision 1's CLUT bit 15 marker is also set by level 3's own models;
the second bank is now selected by a host vertex flag only the borrowed sky
carries ([note 398](398-d17ao1-borrowed-sky.md)). Open: the user's retest.

## 2026-11-05 - D17AO1 Duke Hill's sky through painted skylights (Needs playtest)

The slot 11 patch is GOLD AND GUNS's painted sky face (level 3 loads no sky;
the first look had read an older save). In Modernized the face is left out and
the native sky routine draws Duke Hill's sky behind it from a second texture
bank built from the owned disc, with a flat cloud deck overhead
([note 398](398-d17ao1-borrowed-sky.md)). Framework patch exported. Verified on
private runs at 60/120/180 in first and third person; open: the user's look.

## 2026-11-05 - D17AO1 registered (Todo)

The slot 11 tunnel's sky patch looks fake at high FOV; the user would like it
parallaxed, or a real skybox (Duke Hill's). First look: the city sky is loaded
there (layers `0x61b`/`0x619`/`0x61a`), camera-relative with no parallax by
design, seen through a ceiling gap (likely D17AO's authored gap, note 327).
Details and options on the board. No code.

## 2026-11-05 - D44A closed; D08A36 added

User accepted. D44A is Done at revision 2
([note 397](397-d44a-earthquakes.md)); executable
`0badb77b72aca5dc355c0e66f893b650edc971e66e49f5fb156022cbe2d17a72` is the
regression baseline. New Todo D08A36: weapon switching (number keys, wheel,
; and ') does nothing in mid air, from any save.

## 2026-11-05 - D44A revision 2: earthquakes in the air too (Needs playtest)

User: the effect stopped when jumping. The on-ground gate is removed; the
shake now continues through jumps, falls, water, flight and climbs
([note 397](397-d44a-earthquakes.md)).

## 2026-11-05 - D44A earthquakes (Needs playtest)

Modernized gets Duke 3D's earthquake ([note 397](397-d44a-earthquakes.md)):
TNT barrels and explosive-vest bombs start a 16-tic, map-wide shake (eye
+-21 units each tic, 1.41 degree yaw twitch, full strength; revision 2 also in the air), set never added, so barrel chains run as one. Hooked at the native
shake request `0x80028a2c` (one generated line, codegen hash unchanged); the
native jitter is replaced for those two sources; rockets, grenades, pipe
bombs and dynamite keep it. Presentation only: live and redraw cameras, held
per tic, weapon still in first person, aim and camera untouched. Console
`earthquake <seconds>`; OPTIONS > GAMEPLAY > EARTHQUAKES (schema 68). Vanilla
unchanged. Native controls 153 PASS, aim passes. New Todo D44B (scripted
events). Open: the user's playtest. Executable
`023672fbdf83dfe4f364f7e184673be56bed0bdcce368f8149d237d32c262d64`.

## 2026-11-05 - D44 earthquake research (Done); D44A Todo

Research only ([note 396](396-d44-earthquake-research.md)). EDuke32's
earthquake is one map-wide timer (16 tics per detonation, 48 for SE 2 quakes) that
moves the eye +-256 z each tic and twitches yaw 1.41 degrees while Duke is on
the ground: full strength, no fade, the weapon and HUD still. TTK already has a
distance-scaled random-rotation shake with pad rumble; TNT barrels give it for
about 0.1 s and the vest pig 0.78 s. D44A implements the Duke3D earthquake 1:1
(user target) for barrels and the pig; not for dynamite, pipe bombs or
rockets (no earthquake in Duke3D either). Terms: earthquake for the view
effect, `quake` for the command, rumble only for the pad. No code changed.

## 2026-11-05 - D10F2 closed

User accepted. D10F2 is Done (note 395); executable
`a2fa88caa9f6d07815ee4bab2a93327c6fb4c5aea4b11d0c16771fc4f2326dbe` is the
regression baseline.

## 2026-11-05 - D10F2 third-person camera through door kicks (accepted above)

At the user's slot 11 door the third-person camera dropped to the native
camera for the 0.9 s door kick (pose 116), which swung about 900 units out into
the wall behind Duke: the camera-only lease covered use actions only in first
person. It now covers use poses, the mirror and idle fidgets in either view
(camera presentation only). Lens 1518-1569 through the kick at 60/120/180 Hz;
armed door fire unchanged. Native controls 153 PASS, aim passes. Open: the
user's playtest. Executable
`a2fa88caa9f6d07815ee4bab2a93327c6fb4c5aea4b11d0c16771fc4f2326dbe`,
[note 395](documentation/395-d10f2-use-action-camera.md).

## 2026-11-05 - D08J8 closed

User accepted. D08J8 is Done at revision 3 (executable
`ab126a7f258b67539359d708d6d25cb9ce6c585fc6113ec7d1db23c419c715da` is the
regression baseline; [note 394](documentation/394-d08j8-shoot-through-traversal.md)).
D08J8F canceled. No framework edit; the runtime patch export is unchanged.

## 2026-11-05 - D08J8 revision 3: steady mantle pose, wall-top camera, full door kick (Needs playtest)

User playtest of revision 2. Mantle head jerk fixed (driven track 11 wrapped
to its first key instead of dropping to 9 and restarting); climbing-wall
exits 197/206 join the mouse-camera lease (slot 8: the camera could not turn,
so Duke always faced ahead); the door kick plays at its original length and
the host owns the fire through it (167 ms). Water exit functionally accepted;
its one-handed push is new job D08J8F. Native controls 153 PASS, input and
aim pass. Open: the user's playtest; slot 11's third-person camera during the
kick is D10F2. Executable
`ab126a7f258b67539359d708d6d25cb9ce6c585fc6113ec7d1db23c419c715da`,
[note 394](documentation/394-d08j8-shoot-through-traversal.md).

## 2026-11-05 - D08J8 revision 2: third-person aim over a lip, doors on E (Needs playtest)

User playtest of D08J8: mantle fire and climb fire rates confirmed. Fixed:
third person now points the gun at the crosshair while climbing over a lip
(mantles: host-owned fire on track 11 with the D08J6B climb aim; water exit
and ladder/chain/wall tops: the original's aim takes the view). Doors: E
with a weapon out at a door probes with armed Cross and kicks armed (no
holster; first round 73 ms after fire), left click no longer opens doors.
Native controls 153 PASS, input and aim pass. Open: the user's playtest
(slot 8 wall not mountable by script; checked on the D35I1 wall and slot 7
ladder top). Executable
`af4a4d6eeebd4f683f88c80761d44dc0e0688cae403d3fa9a9b9dd43dad2b26d`,
[note 394](documentation/394-d08j8-shoot-through-traversal.md).

## 2026-11-05 - D08J8 batch: shoot through traversal (Needs playtest)

D08J8A-E (user live commentary, UI slots 6-12), built together. Modernized
only. Held fire inside a climb over a lip (mantles 134-139, pull-up 140, water
exit 142, ladder/chain/wall tops 190/196/206) draws the sidearm in the climb
and fires the whole way (the original refuses fire in the 0x2000 mantles, so
the host runs the pistol fire track there); an armed climb up the face that
stops in the hang pulls up one-handed on W or E. Armed door kicks (116) run
6x and end once the strike has opened the door. The climb fire track 11 and
climb states join the D10H6 pacing. 180 Hz: first round 88-120 ms after the
press in climbs (was 1.5-1.7 s holstered), door 307 ms (was 1240), held rate
on climbs 163-171 ms (was 197-237); 60/120 identical. Native controls 153
PASS (new D08J8 group), input and aim suites pass. No framework edit; the
runtime patch export is unchanged. Open: the user's playtest with enemies
(slot 7 pig cops), one-handed poses outside the pull-up. Executable
`1015e6de8daf67030b1895c9bcda5275fff939814fce884c9b59a74675aa70db`,
[note 394](documentation/394-d08j8-shoot-through-traversal.md).

## 2026-11-05 - D10H7 closed

User accepted (much snappier).
D10H7 (world delay margin halved, about 3 ms less at 180 Hz and 4 at
120; [note 393](documentation/393-d10h7-submit-lead-margin.md)) is Done.
No framework edit; the runtime patch export is unchanged.

## 2026-11-05 - D10H7: world delay margin halved, about 3-4 ms less (accepted)

Measured first: redraws are never submitted early. `timeline_provider`
submits a deadline at the first tick inside the lead, and the provider ticks
about once per present, so target - submit is at most the lead (180 Hz: p50
12-15 ms, min 6-11). The one-present term in the D10H5 delay was tail margin
on the p99 pair-age estimate, not submit granularity, and queueing at exactly
t - lead would raise the need. `delay_sim.py` (policies replayed against
traced submits; reproduces the recorded D10H5 delays) gives a smooth trade:
margin 1 / 0.5 / 0 starve 0.008 / 0.038 / 0.107% of 13101 presents. Live,
12 s runs at 180/120 Hz on levels 1 and 8 and the apartment: margin 0.5 is
about 3 ms less at 180 and 4 at 120, with 6 / 13781 starved (0.044%; D10H5's
own lab level was 0.077%). Margin 0 went to 0.12%. Pace divisor 1, no
pace changes, 0-3 repeats. `frame_replay.cpp`: margin 0.5 x period, new
`DNTTK_WORLD_DELAY_MARGIN` (1 = D10H5 build), `ahead_ms` / `need_ms`
timeline counters and a `[submit]` pose-trace line. Modernized only; Vanilla
and 60 Hz unchanged. No framework edit. Open: judge on the real 180 Hz
display. [Note 393](documentation/393-d10h7-submit-lead-margin.md).

## 2026-11-05 - D10H5 closed; D10H7 added

The user chose adaptive after playing all of TIME TO KILL, challenge 1 and
part of DUKE HILL with no issue, and accepted.
D10H5 (adaptive world delay, about 63-72 ms instead of 90 at 180 Hz;
[note 392](392-d10h5-adaptive-world-delay.md)) is Done. A fixed
70 / 90 blind comparison was abandoned after a desktop restart; adaptive was
judged in play. New backlog job D10H7: submit redraws at their exact lead to
drop the one-present margin (about 3-6 ms). No framework edit; the runtime
patch export is unchanged.

## 2026-11-05 - D10H5: adaptive world delay, about 70 ms instead of 90 at 180 Hz (accepted)

The world at 120/180 Hz was drawn a fixed 90 ms behind. A present needs pose
frames n-1 and n complete a lead before it, so the delay must cover "pair
age" (frame n composed - frame n-1 pose time: p99 49-58 ms in 18 traced lab
runs) plus the lead. Fixed delays on the apartment fixture: 70 ms starves
0.07% of presents (world held at alpha 1), 65 0.7%, 60 6.7%, 55 11.7%; the
D10H 55-65 estimate left the composition out. `frame_replay.cpp`: the delay
now follows the p99 pair age (128 frames) + lead + one present, 50-90 ms
(90 is the ceiling, so heavy scenes return to the old value), slewed at most
10% slower / 3% faster world clock; new `render_replay` timeline counters
(`world_delay_ms`, `pair_age_p99_ms`, `starved`). Offscreen 180 Hz: world age
median 70.3 (strafe-turn), 66.3 (run-strafe), 71.6 (level 1), 63.2 (level 8),
75.1 at 120; starved 0-1 per about 1460 presents, pace divisor 1, as at
fixed 90. D10G4 slide fixture still on the screen view (18/19). Modernized
only; Vanilla, 60 Hz and frontend images unchanged. `DNTTK_WORLD_DELAY_MS=90`
is the old build for A/B. No framework edit. Open: judder on the real 180 Hz
display (user), heavier scenes. [Note 392](392-d10h5-adaptive-world-delay.md).

## 2026-11-05 - D36H10 closed

User accepted (fixed). D36H10 (water
exit arms vibrate: the pull-up's four animation channels in step;
[note 306](306-d36h5-interaction-arm-coverage.md) D36H10
section) is Done. No framework edit; the runtime patch export is unchanged.
Open: `ttk-near-test` does not link at HEAD (`cowboy_hat_mesh`, pre-existing).

## 2026-11-05 - D36H10: water exit arms vibrate; the pull-up's four channels in step (accepted)

User: in UI slot 12, climbing out of the water, Duke's arms vibrated.
Cause (traced at 180 Hz on a private copy): not the first-person rig
or redraw timing. D08J7B plays the pull-up 140 1.6x by scaling the runner
time of the legs and right-arm channels only; the left-arm and chest channels
(2, 3) kept the original clock and the game then puts them on channel 1's
frames by offset (0x8005a11c), so whenever channel 1 crossed into a frame
first they kept a stale previous frame and jumped up to two frames ahead
(`1509>1511`, `1509>1512`). The chest and arms rocked about 200 units back and
forth on every frame of 140, in every pull-up (the D35G alley ledge showed it
too); the root-anchored first-person eye makes it read as vibrating arms. Fix
(`climb_fire.inc`): all four channels' time is scaled together. In-draw trace:
body-frame hand reversals 10/10 -> 4/6 (native speed 7/4); recordings show
the arms coming down steadily instead of snapping to the top corners. End
position, yaw and clip length identical. Native controls 152 groups (D08J7B
group extended), input, aim and animation-save checks pass; `ttk-near-test`
does not link at HEAD (pre-existing, `cowboy_hat_mesh`). Developer A/B:
`DNTTK_PULLUP_SYNC=off`. Executable
`5ab597cc778598dc501fd281499ebb77bedfd937dbef0ad153d655643d0b590e`.

## 2026-11-05 - D10H4 and D10H6 closed

User accepted. D10H4 (shot on press, the round on the
next update, no wall stumble with a RETRO gun up;
[note 390](390-d10h4-shot-on-press.md)) and D10H6 (held fire on
EDuke32's clock, running and swimming tracks, fire CPU 200 while held,
`run.py --fire-cpu off`; [note 391](391-d10h6-held-fire-clock.md))
are Done. No framework edit; the runtime patch export is unchanged and applies
to the pinned clean dependency. Open findings: firing in water drops the game
to three-field updates (cause not established); the world is drawn 90 ms
behind (D10H5). Next job: D36H10.

## 2026-11-05 - D10H4 and D10H6 accepted; D36H10 added as the next job

User accepted the fire rate for how it feels in the water and on land,
and the work as solid. CPU
SPEED advice: 150 (the fire boost covers held fire). Closeout (commit and
push) waits for the user's instruction. New D36H10 (water exit arms vibrate,
UI slot 12; not a D10H side effect: the weapon-feel code is idle there) is
the very next job after the closeout.

## 2026-11-05 - D10H4 / D10H6: next-update shot, water rate, no wall stumble, --fire-cpu (Needs playtest)

User: much better; then the fire rate in water differs (add a flag for
it), the stumble has to go, and the first shot is not as rapid as
EDuke32's. Measured with the boost off at CPU SPEED 150:
standing 5 of 14 gaps off by 17-34 ms, running 6 of 8; on, 0. So the running
track was the main wobble and the boost the smaller one; kept.
- First shot: the raise now runs out and on through the fire key in one
  update, so the round leaves on the update after the game saw the press:
  from rest Desert Eagle 58-70 ms (EDuke32 58), Gatling 57-71 (88), RPG
  50-80 (108), Freezer 50-66 (81), Combat Shotgun 84-99 (123); 16 ms taps 20
  of 20 ([note 390](390-d10h4-shot-on-press.md)).
- Water: paced (track 10) and boosted; swimming speed measured unchanged by
  the boost. Moving in water still alternates 145-207 ms: firing there drops
  the game to 50 ms updates even at 400 (cause open).
- Wall bump: with a RETRO gun up, running into a wall stops Duke (the
  original's stop) instead of the stumble that lowered the gun for 500 ms.
- `run.py --fire-cpu off` for one launch.
[Note 391](391-d10h6-held-fire-clock.md). Suites pass.

## 2026-11-05 - D10H6 playtest 3: the Desert Eagle's running fire track (Needs playtest)

User: the weapon rate of fire changed when Duke moved. Running (forward,
back or sideways) the Desert Eagle fires from upper track 10, not 16, and
that track was not paced: 199-235 ms (about 4.6/s) against 167 ms standing or
walking. Track 10 is now paced (and gets the D10H4 first-shot boost): running
165-168 ms in every direction, run/walk switches mid-burst unchanged at
166-168 ms, crouch and running jumps 160-175 ms. Gatling, Freezer and Shotgun
were unaffected. Left original: starting a run against a wall plays a stumble
that keeps the gun down about 500 ms
([note 391](391-d10h6-held-fire-clock.md)). Suites pass.

## 2026-11-05 - D10H6 fire CPU: steady held rate at CPU SPEED 150 (Needs playtest)

The user asked to fix D10H6's uneven rate without changing CPU SPEED, running
the game's updates faster only while a RETRO weapon fires, so swimming and
movement are untouched. While fire is held on a RETRO weapon (and three updates
after), the runtime overclock runs at 200 (`DNTTK_WEAPON_FEEL_CPU`), then
returns to the player's CPU SPEED; never in water. Cause of the swim change:
Modernized swimming moves a fixed distance per player update
(`pace_nominal_dt`), so faster updates swim faster; land scales with the frame
step. At CPU SPEED 150: Desert Eagle 42 of 43 gaps 165-172 ms through a reload
(was 148-199), Gatling 97-103 (83-117), Freezer 132-135 (133-167); land
walk, strafe and run speeds while firing unchanged with the boost on or off
([note 391](391-d10h6-held-fire-clock.md)). No framework edit.
Suites pass. Water verified on a copy of UI save slot 2: firing while
swimming never boosts and swim strafe speed is unchanged. User: still
playable, the difference subtle. Not verified: the real display
for climbs.

## 2026-11-05 - WEAPON FEEL renamed RETRO; CPU budget shelved

User on D10H6: the Desert Eagle's held rate still felt inconsistent,
especially after a reload. Cause: pacing is exact, but at CPU SPEED 150 the
game drops to 50 ms updates under fire (more after the first reload), so gaps
ran 148-199 ms; at 175 3 of 42 gaps were off, at 200 none (165-168 ms), host
CPU unchanged ([note 391](391-d10h6-held-fire-clock.md)). User
after trying 200: it changed how movement feels, swimming for example (strafing
in the water took longer), so it was shelved; the option is not named after
EDuke32 because it is only a close simulation, so it is called RETRO. The option is
now **WEAPON FEEL: RETRO / MODERN** (`--weapon-feel retro|modern`); a profile
saved as `eduke32` is renamed quietly on load. No CPU change. D10H4 and D10H6
stay Needs playtest. Open finding: swimming strafe depends on CPU SPEED.

## 2026-11-05 - D10H6 playtest 1: uneven held rate is CPU SPEED 150

User: the Desert Eagle's held rate still felt inconsistent, especially
after a reload. Measured: pacing exact, but at CPU SPEED 150 the game drops
to 50 ms updates under fire (more after the first reload), so gaps are
150-184 ms; at CPU SPEED 200 all 42 gaps were 165-168 ms
([note 391](391-d10h6-held-fire-clock.md)). No code change; the user chooses
whether to try or default to 200.

## 2026-11-05 - D10H6 held fire on EDuke32's clock (Needs playtest)

User on the D10H4 build: holding fire on the pistol felt inconsistent
compared with EDuke32; the user then chose to do this job at once, aiming
for a 1:1 match.
[Note 391](391-d10h6-held-fire-clock.md). Cause: the held shot is
the original fire loop passing its fire key, at about 11 units per update, so
the Desert Eagle's 70-unit loop fired after 6 or 7 updates (167-237 ms,
4.7/s); EDuke32 fires every 5 tics (167 ms, 6/s). WEAPON FEEL EDUKE32 now
places the held fire loop on the game's own clock (`0x800d21fc`, 10 per
EDuke32 tic) and ends it on the fire key when EDuke32's period is up. Desert
Eagle 5 updates per shot, 166-167 ms, 5.99/s; Gatling 30 clock units, mostly
100 ms, 9.99/s; Freezer 133-134 ms (7.5/s) while the game runs two-field
updates. Shotgun and RPG unchanged (already faster than Duke 3D). MODERN and
Vanilla unchanged. Not verified: the real display, swimming, climbs.

## 2026-11-05 - D10H4 shot on press: WEAPON FEEL EDUKE32 (Needs playtest)

New Modernized option OPTIONS > ADVANCED > COMBAT > WEAPON FEEL: EDUKE32
(default) / MODERN (the original timing); profile schema 67,
`run.py --weapon-feel eduke32|modern`, terminal `--settings` key H
([note 390](390-d10h4-shot-on-press.md)). For the guns with a Duke 3D analog a
press stays on the pad until the game has sampled it, and until its round
leaves the raise runs 4x and the fire track 2x (ground, jumps, jetpack). Press
to shot from rest at 180 Hz: Desert Eagle 72-102 ms (was 171-212; EDuke32 58),
shotgun 112-145 (354-380; 123), Gatling 81-97 (256-301; 88), RPG 87-151
(196-226; 108), Freezer 79-108 (283-297; 81); 16 ms taps 20 of 20 (MODERN 12
of 20); held repeat unchanged. Correction to note 389: the dropped short
presses were mostly a hurt and dying Duke at the lab spot. Code:
`weapon_feel.inc`, `pc_input.cpp`, `weapon_aim.cpp`, `modern_controls.cpp`,
`game_menu.cpp`, `player_profiles.py`, `run.py`; no hook or codegen change.
Suites and profile tests pass. Not verified: the real mouse on the player's
180 Hz display, swimming, climbs, a Vanilla launch.

## 2026-11-05 - D10H1 and D10G4 closed

User accepted. D10H1 (weapon feel lab,
[note 389](389-d10h1-weapon-feel-lab.md)) and D10G4 (shoot what
you see, [note 387](387-d10g4-shoot-what-you-see.md), accepted
earlier) are Done. `ttk-aim-test` passes; the runtime patch applies to the
pinned clean dependency. Next in the D10H series: D10H2 (moving-target misses,
with a game-moved chase fixture), D10H3 (Duke 3D style auto aim), D10H4 (latch
the fire press).

## 2026-11-05 - D10H1 weapon feel lab (closed)

Measured both games at runtime ([note 389](389-d10h1-weapon-feel-lab.md)).
Duke 3D was measured on a private, instrumented build of the local EDuke32
source, on Xvfb, with a copy of the user's "enemyshoot" save (god mode and
weapons through EDuke32's console). At 180 Hz, press to shot is: pistol 58 ms
(TTK Desert Eagle 197 from rest, 82 gun up), shotgun 123 (TTK 425), chaingun
88 (TTK Gatling 286 / 106), RPG 108 (TTK 230), freezer 81 (TTK 294 / 112).
Held repeat: pistol 6/s (TTK 4.6-5), chaingun 10/s (TTK 8.4), freezer 7.5/s
(TTK 5). New: TTK fires only if fire is still held at the weapon's fire frame,
so presses under about 150 ms fire nothing, while every Duke 3D click fired
(D10H4). Hits: Duke 3D landed every round that left on a visible enemy (18 of
18), and autoaim kept that out to 8 degrees off. TTK slide fixture: a still
pig cop 12 of 12; moving, 65-75% of the rounds that left with the crosshair on
it landed (D10H2). The pistol chase tracker is not reliable yet. Diagnostic
code only: the test input knows weapon keys 2-9.

## 2026-11-05 - D10G4 accepted; D10H Duke 3D weapon feel research

D10G4 accepted by the user as it is, closeout pending. The
user set Duke 3D as the benchmark for weapon responsiveness. Research report
[note 388](388-d10h-duke3d-weapon-feel.md) (EDuke32 source): pistol 33-67 ms
press to shot, hitscan, autoaim exactly at the nearest visible enemy within
about 8.4 degrees, world drawn at most one tic behind; TTK 91-228 ms, world
90 ms behind, auto aim off. Jobs D10H1-D10H6 on the board; D10H1 (weapon feel
lab) first, it needs the user's "enemyshoot" save. Also added D20J (LEVEL
STATS make room for the oxygen meter). No code change.

## 2026-11-05 - D10G4 shoot what you see (Needs playtest)

At 120/180 Hz the crosshair now tests enemies where the image on screen drew
them (about 90 ms ago) and the round aims at the same point on the enemy
where it is now, so a running pig cop under the crosshair is hit instead of
the wall behind it. Measured offscreen with a pig cop slid at about 1900 u/s:
the rewound query hits within about 190 u of the drawn position and follows it;
60 Hz and `shootseen off` unchanged. Needs the user's judgment at 180 Hz
against real running enemies; A/B in the backtick console: `shootseen off`.
[Note 387](387-d10g4-shoot-what-you-see.md). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-05 - D10G3 closed: shots aim from the view on screen

User accepted (an improvement).
D10G3 is Done ([note 386](386-d10g3-shot-view.md)). Next for aim: D10G4
"shoot what you see" (crosshair tested against enemies where drawn, for
running enemies). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-05 - D10G3 shots aim from the view on screen (Needs playtest)

At 120/180 Hz shots now take eye and direction from the late view the last
present showed instead of the previous update's camera. Measured offscreen:
turning shot 2.42 to 0.00 degrees off the screen, strafing eye 42 u (walk)
and about 186 u (run) to about 1 u; 60 Hz falls back to the game camera.
A/B in the backtick console: `shotview off`. Moving enemies still trail by the
90 ms world delay (the proposed "shoot what you see" job).
[Note 386](386-d10g3-shot-view.md). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-05 - Shot latency investigation; D10G3 widened

Shots land behind moving targets mainly because at 120/180 Hz the world is
drawn 90 ms in the past while rounds hit current positions; the shot camera is
also one update old (rotation about 34 ms, eye about 64 ms of Duke's motion).
User confirmed FRAME RATE 60 is much better. Next: D10G3 (now eye and
rotation from the view on screen), then a proposed "shoot what you see" job.
Local report `recomp/analysis/d10g-latency/REPORT.md`. No code change.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10G2 canceled

The user canceled it: not wanted in this game. No blocked-shot crosshair hint; D10G3 remains open. No code or
build change.

## 2026-11-04 - D10G1 closed: point-blank aim, lift 0.35

User accepted. D10G1 is Done
([note 385](385-d10g1-point-blank-aim.md)): close third-person rounds at a wall
or prop leave near the view and strike a little below the crosshair (lift
0.35, cap 35 degrees; `pointblank` console tuning). Next ready: D10G2, D10G3.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10G1 revision 2: point-blank lift (Needs playtest)

User felt close shots sat slightly low, then chose `pointblank 0.35 35`
in the console: default lift 0.35, cap 35 degrees; close wall hits 40-132
units below the crosshair (was 112-154 at gun height).
Tune live with the backtick console `pointblank <lift 0..1> [max 5..45]`
([note 385](385-d10g1-point-blank-aim.md)). Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10G1 point-blank aim (Needs playtest)

Third person, view aiming: rounds at a close wall or prop leave along the
view, blended by distance (128-512 units) and capped at 25 degrees off it;
enemies under the crosshair, assisted shots, throws, first person and Vanilla
keep the exact point ([note 385](385-d10g1-point-blank-aim.md)). Wall sweep
max 25.0 degrees (was 70.9), open room max 13.6 (was 45.7); `ttk-aim-test`
and D08J6 climb fire pass. Needs the user's play check, including close
enemies (none can be spawned). Next after acceptance: D10G2, D10G3.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10G closed; D10G1-3 and D10F2 added

The user approved the recommendation for a smooth, professional
feel. D10G is Done ([note 384](384-d10g-aim-mouse-feel.md)).
Next: D10G1 point-blank aim, then D10G2 blocked-shot hint and D10G3 newest-look
shot direction. New report: at UI slot 11 opening the door puts the camera
behind something (D10F2, not yet reproduced). No code or build change.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10G aim and mouse feel report

Research only, no code or build change ([note 384](384-d10g-aim-mouse-feel.md)).
Mouse turn is raw, linear and frame-rate/boom independent. Measured problem:
against walls with the boom compressed, rounds and the gun arm leave up to 71
degrees off the view. Press to shot (100-200 ms) is native weapon timing.
Proposed D10G1 point-blank aim (recommended), D10G2 blocked-shot hint, D10G3
newest-look shot direction; waiting on the user's choice. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E2 canceled; D09C controller rumble added

The user was satisfied with the kicks and left them at this
point. D12E2 (finisher, knockback, enemy shake, magnetism) is Canceled; the
D12E1 kick stays as accepted. Rumble is a standalone backlog job, D09C (Todo).
No code or build change. Launch: `python3 recomp/tools/local/run.py`.

## 2026-11-04 - D08A35 accepted and closed

User accepted. Duke keeps
his cowboy hat under the Bio Mask and goggles in third person (Done,
[note 383](383-d08a35-cowboy-hat-bio-mask.md)). No next job selected. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D08A35 revision 2: no hole at the eyes (Needs playtest)

The front of the masked head is no longer pressed under the back's brim
height, which had folded the mask's face plate into a hole at the eyes
([note 383](383-d08a35-cowboy-hat-bio-mask.md)). Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D08A35: the cowboy hat stays on under the Bio Mask (Needs playtest)

The Bio Mask and goggles swap the whole head mesh for a bare default head,
which took the Old West hat off. Modernized now draws that head with the
costume's own hat on it, its top pressed under the brim; game RAM and saves
are untouched ([note 383](383-d08a35-cowboy-hat-bio-mask.md)). Next: the user
checks slot 3 in third person, into the gas and out. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E1 accepted and closed

User accepted. The
third-person quick kick is Done: a left-leg MMA-style roundhouse on the legs
and hips (arms and weapon on the aim), any weapon, on the move and in jumps,
D12A cadence and damage, hit-only spark, hold and camera punch; ADVANCED >
COMBAT > KICK: QUICK / ORIGINAL ([note 382](382-d12e1-third-person-quick-kick.md)).
Next in the kick line was D12E2 (since canceled). Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E1 revision 3: left-leg roundhouse

The user accepted the revision 2 roundhouse as the kick on the left
leg; the clip is now mirrored onto it. Needs playtest
([note 382](382-d12e1-third-person-quick-kick.md)). Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E1 revision 2: one leg, MMA roundhouse, jump kicks

The third-person quick kick is now always the right leg, a fast MMA-style
roundhouse measured from the user's local reference motion and retargeted onto
Duke (hips turn over, knee across, shin out at pelvis height), and it works in
jumps as in first person. Needs playtest
([note 382](382-d12e1-third-person-quick-kick.md)). Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E1 third-person quick kick ready for playtest

Modernized third person: Q is a legs-only snap kick (authored clips 51/52 from
the front kick 115, `ttk_quick_kick.py`, `tp_kick.inc`) with any weapon,
standing, walking or running; arms, chest and weapon stay on the aim and fire
works throughout. D12A cadence (contact about 0.13 s, 0.45 s a kick, chained
kicks at 0.35 s alternate legs), the D12A sphere and damage, whoosh at the
snap, D12C thud with pitch variation, original spark burst, a 50 ms strike hold
and a camera punch on real hits only, walking pace and a 35 unit step during
the kick. ADVANCED > COMBAT > KICK: QUICK (default) / ORIGINAL (profile schema
66, `--third-person-kick`). ORIGINAL, first person and Vanilla unchanged
(native suites, Vanilla route). Measured offscreen: pig cop down in three
kicks, first contact 135-155 ms. Needs the user's look and feel judgment at
180 Hz ([note 382](382-d12e1-third-person-quick-kick.md)). Executable
`674bf8c7ff7ecf130e5fe6acffd29ded6c45598b0dbdc2123c5527416ca2d02a`. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E closed; spectacular kick locked as D12E1, D12E2 added

The user asked for a spectacular custom kick and approved trying the
recommended approach; inspiration ARPGs, though not exclusively.
[Note 381](381-d12e-third-person-kick-research.md) now holds the
measurements (original kick: holstered Boot at a standstill only, foot out at
about 0.6 s, 1.0-1.1 s locked, a held Q kicks once), sourced research across
ARPGs, character action, fighting games and shooter melee, and the locked
design. Next: D12E1 (legs-channel quick kick, alternating legs, hit-pause,
camera punch, spark, layered sound, KICK: QUICK / ORIGINAL), then D12E2
(finisher, knockback, rumble). No code or build change. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D12E third-person kick research report ready (closed above)

Research only, no code or build change ([note 381](381-d12e-third-person-kick-research.md)).
Measured on the accepted D10F1 build: the third-person kick needs a holstered
Boot and a standstill, the foot lands about 0.6 s in, the whole kick locks Duke
for 1.0-1.1 s, and a held Q kicks once. The first-person kick lands in about
0.15 s and is done in 0.45 s. Proposal D12E1: an authored quick-kick clip on
the legs channel only (the D08K4 crouch-walk path), keyed from the original
front kick 115, arms and weapon kept on the aim, the D12A cadence, hit and
D12C sound, a capped pace while moving, and ADVANCED > COMBAT > KICK:
QUICK / ORIGINAL. Awaiting the user's choice. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10F1 accepted and closed; D12E added

User accepted the gameplay and performance of this iteration; the camera angles made the game solidly playable. D10F1 Done at the candidate defaults
([note 380](380-d10f1-clear-lens.md)), executable `ac463420...`. New job D12E
(Todo, research report first): a toggle for a quick kick in third person
with the first-person kick's cadence, animated professionally. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10F1 clear lens against walls and grills (accepted above)

Implemented in `recomp/src/ttk/clear_lens.inc` (follow-easing hook of the
native camera update; [note 380](380-d10f1-clear-lens.md)). The lens is traced
with the original segment query; the boom shortens in front of walls and
large actors (the wardrobe), crates pass and keep the native fade, inward is
instant and outward eases (0.1 s, 0.35 s), and on the monkey bars the lens
stays under the grate. Verified offscreen on private copies (apartment at
60/120/180, free look, the user's UI 12/11/6 states) and by the native
suites. Open: floor 450, return speed, doorway rule, crate-room play, Duke's
fade starting sooner in corridors, 1.35 ms per camera update beside large
actors, monkey-bar framing (D08J3A). Candidate
`ac4634201d59a1b6133043becb570c55aec461db5631df071c31a9667a5136d4`; `DNTTK_CLEAR_LENS=0` for A/B.
Probe scripts: `recomp/analysis/d10f1/` (local). Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D10F research report (Done; D10F1 next)

Report in [note 379](379-d10f-close-surface-camera.md); D10F is Done (user
closeout). User save states (UI slots, runtime = UI - 1): UI 12 closet
obscuring the camera, UI 11 crate room fine (native box fade), UI 6 monkey
bars with the camera above the grill. D10F1 (Todo) implements the proposal;
the floor (about 450), return speed (0.1 s / 0.35 s) and doorway rule still
need the user's confirmation.
Probe scripts and screenshots: `recomp/analysis/d10f/` (local; `sweep.py`,
`backwall.py`, `camlab.py`, `mipsdis.py`). No code, build or executable
change; executable still `c0402b1a...`. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-11-04 - D08J6E accepted and closed

User accepted (see their recent logs). Armed monkey-bar and chain turn to the aim is Done at the candidate
defaults. [Note 377](377-d08j6-climb-fire-research.md). Executable
`c0402b1ac27410cf60976b39dd4c00bd3fc0eb6dff1dc6b0a93d917cca521b14`. Next on the blast list: D10F,
D08J3A, D10G, D08J6F.

## 2026-11-04 - D08J6E monkey bars and chains turn to the aim (accepted above)

Modernized, third person, view aiming: with the sidearm out on the monkey
bars Duke turns on the spot toward the camera; on a pole or chain he goes
round it (the original's own placement from his yaw), keeping the view 35
degrees to his gun side so the line of fire clears the chain. Rate 192 yaw
units per player update, eased at the end; chain steps into the world are
refused (segment query from his chest). Slot 6 copy and the D35F chain at
60/120/180: Duke follows the view within 3 yaw units, all rounds view-aimed
(0 rejected, 4 of 7 before the wall test); first person, holstered and
Vanilla unchanged; native controls 151 groups, input, aim, near pass.
Option `DNTTK_CLIMB_TURN=arc` turns only past the chest clamp; `0` A/B.
[Note 377](377-d08j6-climb-fire-research.md) D08J6E section. Executable
`c0402b1ac27410cf60976b39dd4c00bd3fc0eb6dff1dc6b0a93d917cca521b14`.

## 2026-11-04 - D08J6D accepted and closed; camera blast list

User accepted.
Firing on the monkey bars and the hang-and-aim pose in ledge hangs and on the
monkey bars are Done. [Note 377](377-d08j6-climb-fire-research.md). Executable
`ae9d9f4f6845ce81a400a7269416bf8eae2b173cfe0eeab8916d5f43c93c010e`. The user's
reservation about the camera (caught behind objects near close surfaces),
aim/mouse tightening and monkey-bar facing became backlog jobs D08J6E (turn
to the aim on the bars), D10F (camera near close surfaces, report first),
D08J3A (climb camera with aiming), D10G (aim and mouse feel, report first)
and D08J6F (shots beyond the gun arc), with online research in the board's
2026-11-04 intake section.

## 2026-11-04 - D08J6D firing on monkey bars and ledge hangs (accepted above)

Modernized: under a climbable ceiling (monkey bars), held left click stops
Duke at the next grip, draws the sidearm (the climb swap) and fires at the
crosshair; WASD holster and travel on; Ctrl or Space let go armed. In third
person the D08J6B hang-and-aim pose now also runs on the ceiling and in the
ledge hang (chest and head to the aim, off hand kept on the bar or lip,
firing arm within 13 degrees of the aim). User slot 6 copy at 60/120/180 and
first person; D08J6A/D08J7A regressions identical; Vanilla unchanged; native
controls 150 groups, input, aim, near pass. First person shows the normal
viewmodel. [Note 377](377-d08j6-climb-fire-research.md) D08J6D section.
A/B `DNTTK_CLIMB_AIM=0`. Executable
`ae9d9f4f6845ce81a400a7269416bf8eae2b173cfe0eeab8916d5f43c93c010e`.

## 2026-11-04 - D08J6B accepted and closed

User accepted the animation. The third-person hang-and-aim pose on ladders, chains/poles and
climbing walls is Done: chest and head turn toward the aim, the off hand stays
on the climb, the firing gun arm points at the crosshair.
[Note 377](377-d08j6-climb-fire-research.md). Executable
`b293c25036ef3124f1666c76c1a21a3fc531e80e11e71e2d7532a937354c9806`.

## 2026-11-04 - D08J6B hang-and-aim pose on climbs, third person (accepted above)

Modernized, third person, sidearm out on a ladder, chain/pole or climbing
wall: the chest turns toward the view (clamp 50 degrees), the off-hand arm is
solved back onto its climb-clip contact (two-bone IK, grip kept), the head
looks toward the view, and while firing the original one-arm aim and head
look-at take the view direction (gun arc 110 right, 60 left). Before, the
firing pistol pointed along Duke's heading at the ladder or wall. Off hand
within about 12 units of its contact and the firing gun arm within 13 degrees
of the aim on all three families at 60/120/180; Vanilla unchanged; native
controls 149 groups. Prototype on the original poses; Blender clips wait for
the user's in-game judgment. [Note 377](377-d08j6-climb-fire-research.md)
D08J6B section. A/B `DNTTK_CLIMB_AIM=0`. Executable
`b293c25036ef3124f1666c76c1a21a3fc531e80e11e71e2d7532a937354c9806`.

## 2026-11-04 - D08J7D accepted and closed

User accepted. The one-handed armed pull-up in first person is Done: the off hand
grips the lip on the contact rig, and the pistol is held up beside the head
while Duke climbs and comes down to aim while firing.
[Note 378](378-d08j7-mantle-fire-research.md). Executable
`396f207794e73cf19a59dfd2c4fe7da89bb7e276f4c3871f4d4d893bd0bec862`.

## 2026-11-04 - D08J7D one-handed pull-up in first person (accepted below)

Modernized, first person, armed sidearm hang and pull-up: Duke's off hand now
grips the lip on the contact rig (shown while it is on the lip and ahead of
the eye, its height pinned to the lip while firing) instead of being hidden
for the viewmodel, and the pistol is held up beside the head while he climbs,
down to aim while firing (the D08J7C rule). Alley 60/120/180 and the slot 9
copy, third person and Vanilla unchanged; native controls 148 groups.
[Note 378](378-d08j7-mantle-fire-research.md) D08J7D section. A/B
`DNTTK_FP_ONEHAND=0`. Executable
`396f207794e73cf19a59dfd2c4fe7da89bb7e276f4c3871f4d4d893bd0bec862`.

## 2026-11-04 - D36H9 accepted and closed

User accepted (the job was much simpler than expected).
First-person ledge hangs: no per-tick arm flicker
(Duke's draw ownership kept through a nested list call; the Mantle eye no
longer moved by the camera solver, hang eye 128 units behind the root), and
the dangling legs sit 88 units further back so only a sliver shows at the
lowest look. The leg fade and body-heading shoulders were rejected and stay
off. [Note 306](306-d36h5-interaction-arm-coverage.md). Executable
`89fe6df1b40ee15028a96d25041714ba39a988eba9c7c01de6d1d3d2e47b2ebe`.

## 2026-11-04 - D36H9 revision 1: legs and shoulders reverted (Needs playtest)

User rejected the leg fade and saw disembodied shoulders after the
body-anchored arm frame. Both reverted (solid dangling legs, camera-anchored
shoulders; developer A/B `DNTTK_FP_HANG_LEGS=fade`, `DNTTK_FP_CONTACT_ARMS=body`).
Kept: the draw-ownership fix and the steady hang eye, which alone remove the
per-tick arm flicker in the slot 9 pans. Leg treatment awaits the user's
decision. Executable
`0434285d96aba58fdb4980f75fd122a3fdb76f5206127a32120f0bb22c5b4ed6`.

## 2026-11-04 - D36H9 ledge hang arms and legs, first person (Needs playtest)

Modernized, first person, ledge hangs (slot 9, D35G alley): no more upper-arm
flicker while looking down and turning. Fixed three causes for the Mantle
owner: Duke's draw ownership was dropped by a list call nested in his own draw;
the contact rig's shoulders followed camera yaw and swept an arm across the
eye; and the native camera solver moved the eye 84 units back and forth per
tick against the lip (the fully blended Mantle eye now takes its requested
position through the existing easing hook, the hang eye sits 128 units behind
the root, keeping both hands on the lip looking ahead). The dangling legs fade
with the third-person tight-spot screen-door coverage from 45 degrees down,
gone at the look limit, solid again standing. No new hook or codegen change.
[Note 306](306-d36h5-interaction-arm-coverage.md) D36H9 section. Executable
`a87d304b36c72636bab815b3367ecc7ec3e974701ce7d22d63f17a9034a78ec4`.

## 2026-11-04 - D08J7C accepted and closed; D08J7B closed with it

User accepted. D08J7C (one-handed armed pull-up with
its own upper-body clip, shooting the whole way up, SIDEARM RETURN with NEVER
as the default) is Done; D08J7B (weapon up on landing, the 1.6x pull-up), the
base it is built on, is closed with it. Next first-person step: D08J7D.
Executable `a040b2c15b2bf7426c7c9752c3e5c2e9f1565214727a401c44dbe87edfbbeaaf`.

## 2026-11-04 - D08J7C revision 3: shooting the whole way up; D08J7D added (Needs playtest)

User: with the one-handed pull-up, Duke never needs to stop
shooting. The armed pull-up fires view-aimed throughout (only the handoff
update masked); while firing the gun arm leaves the high ready and the
original aim look-at takes the view direction, so the pistol points where
the rounds go. New job D08J7D: the one-handed pull-up in first person.
[Note 378](378-d08j7-mantle-fire-research.md). Executable `a040b2c15b2bf7426c7c9752c3e5c2e9f1565214727a401c44dbe87edfbbeaaf`.

## 2026-11-04 - D08J7C revision 2: one-handed pull-up clip, NEVER default (Needs playtest)

User, on revision 1: a proper one-handed look, NEVER as the default,
with the option kept.
SIDEARM RETURN now defaults to NEVER (profile schema 65; a schema 64 `auto`,
the old default, becomes `never` once; AUTO stays selectable). The armed
pull-up has its own one-handed upper body: host extra clip 41 in
`ttk-anim.pack` (`ttk_onehand_pullup.py`, frame for frame with 140: chest
leaned onto the left arm, left hand IK-solved on the lip, head on the ledge,
pistol held muzzle up beside the head until the late phase), written on the
joint records at `0x800411b8` by `onehand_pullup.inc`; legs and root stay on
140. No new hook or codegen change. [Note 378](378-d08j7-mantle-fire-research.md).
Executable `c89d98930383a099dd60fc39fa2652d975e265d5dc5448b1ea68675e88d60b18`.

## 2026-11-04 - D08J7C one-handed armed pull-up, sidearm return (Needs playtest)

Modernized: W in a ledge hang with the sidearm out pulls up one-handed (no
holster, the D08J7B speed); the gun arm keeps the pistol while the body and
off hand pull up (per-channel mixing, no new clip yet). No rounds while the
chest is below the lip; view-aimed from the knee on the lip. The swapped
weapon comes back 0.75 s off the trigger (armed pull-up, armed drop, armed
let-go); a weapon choice cancels it. Revision 1: OPTIONS > ADVANCED > ITEMS >
SIDEARM RETURN (AUTO default / NEVER keeps the sidearm), profile schema 64,
`run.py --sidearm-return`. No new hook or codegen change. The first-person
hang arm flicker and legs-only view predate this job: new job D36H9 (torso).
[Note 378](378-d08j7-mantle-fire-research.md). Executable
`87d8b01d982d8a872c17b0770f749214cfe1a4e5b9e2bdae9f8fa521e042dbaa`.

## 2026-11-04 - D08J7B weapon up on landing, shorter pull-up (Needs playtest)

Modernized: fire during a climb over a lip (139, 140, height mantles, or a
W-held hang between climbs) never stops it; the weapon selected before the E
stow comes up on the first ground frame, drawn 2x. W held in a ledge hang now
climbs on through held fire. The pull-up plays 1.6x (about 1.05 s instead of
1.74 s) with the same end position. No new hook or codegen change.
[Note 378](378-d08j7-mantle-fire-research.md). Executable
`ca7d1a22bf575a6ee4d7a3c010338e6f6d641e698e416a6b1bfa540fb90aa9ab`.

## 2026-11-04 - D08J7A accepted and closed; D08J7B added

User accepted. D08J7A (shooting from
ledge hangs: sidearm draw, view-aimed shots, holster to move, armed drop) is
Done ([note 378](378-d08j7-mantle-fire-research.md)). New job D08J7B: weapon
up on landing after a climb and a shorter Modernized pull-up.

## 2026-11-04 - D08J7A shooting from ledge hangs (Needs playtest)

Modernized: held left click in a ledge hang draws the sidearm (the D08J6A
swap) and fires at the crosshair; W and A/D holster and move; S and Space let
go with the pistol out and the own weapon comes back on the ground. No
shooting during the climb over the lip (user choice 2b, D08J7B with the
landing draw and a shorter pull-up next). No new hook or codegen change.
[Note 378](378-d08j7-mantle-fire-research.md). Executable
`0ccd15e8ba4fd9ff24f43362cd87e0be416b6c19b25837517d177b8074bb025c`.

## 2026-11-04 - D08J7 research report (Needs decision)

Shooting while mantling. In a ledge hang the original already draws (Circle
tap), fires real rounds with one hand on the lip and stows, but refuses
shimmy, pull-up and drop while armed; Modernized has no fire-to-draw there
and hang shots go into the wall. The climb and pull-up (about 2.2 s per
climb) drop Circle and defer the weapon request to landing. Recommended:
hang and fight with the D08J6A sidearm rules, fire during the climb stops in
the hang, a queued draw on landing and a shorter pull-up; staged D08J7A/B.
Decisions and an enemy save state requested.
[Note 378](378-d08j7-mantle-fire-research.md). No code, build or executable
change.

## 2026-11-04 - D08J6A accepted and closed; D08J6B-D and D08J7 added

User accepted.
D08J6A (firing while climbing: sidearm draw, view-aimed shots,
automatic holster and climb on) is Done ([note 377](377-d08j6-climb-fire-research.md)).
New jobs: D08J6B hang-and-aim pose, D08J6C first person, D08J6D monkey bars
and ledge hangs (user test saves: UI slot 12 ladder, 11 chain, 6 monkey bars,
8 climbing wall) and D08J7 shooting while mantling, the next job by user
priority.

## 2026-11-04 - D08J6A firing while climbing (Needs playtest)

Modernized: held left click on a ladder, chain/pole or climbing wall stops
the climb, draws the sidearm (another selection is swapped out and given
back) and fires at the crosshair; W/S/A/D holster and climb on; Space lets go
armed. Uses the original climb draw/fire/stow; no new hook or codegen change.
Pose still original (D08J6B next). [Note 377](377-d08j6-climb-fire-research.md).
Executable `c5c6a30b010df99ad7981cf3452d6105ba02811d2cc2a050e0bff7b6abed9a56`.

## 2026-11-03 - D08J6 research report (Needs decision)

Firing while climbing. The original already stops, draws (Circle tap),
fires real rounds and resumes on ladders, chains and climbing walls; the
Modernized build lacks fire-to-draw and auto-stow on climbs, camera-aimed
shots and a believable pose (both hands leave the rung). Recommended
hang-and-aim with new animation, staged D08J6A-D. Decisions and a slot 7
tower save state requested. [Note 377](377-d08j6-climb-fire-research.md).
No code, build or executable change.

## 2026-11-03 - D17AR2 and D17AR3 closed; D17AO canceled

The user closed the accepted jobs and canceled D17AO with no action
required. D17AR2 (host visibility behind a developer switch, accepted
2026-10-30, [note 337](337-d17ar2-host-visibility.md)) and D17AR3
(regression sweep, performance and default switch, parts 1-4 accepted
2026-10-31, notes 338-341; renderer named Polymorph) are Done; their remaining
speed work was D17AR5, already Done. D17AO (slot-11 ceiling hole showing the
sky, an authored level gap, [note 327](327-d17an-ao-ap-renderer-followups.md))
is Canceled with no action required. Board bookkeeping only; no code,
build or executable change.

## 2026-11-03 - D20I accepted and closed: LEVEL STATS and the FPS row

User accepted. D20I is Done: EDuke32's
level stats replicated clean room (`T:` `K:` `S:` bottom left over the HUD, red
letters and beige values, a complete count red, steady after playtest round
1), the kill total growing with the game's reinforcements and carried by
savestates, and OPTIONS > DISPLAY LEVEL STATS and FPS (schema 63; the console
`fps` command and the row stay in step). [Note 376](376-d20i-level-stats.md).
Executable `01970d99ddfebeba77d9f3209a5790d656c95ca823e4494cb8b5788da867b583`.

## 2026-11-03 - D20I: LEVEL STATS and the FPS row (Needs playtest)

EDuke32's level stats replicated clean room (private run of the user's
EDuke32, observed only): `T:` `K:` `S:` in the bottom-left corner over the
HUD, red letters and beige values from two measured project palettes, a
complete count red; the kill total grows with the game's reinforcements
(`0x80091920`, spare spawner rows; count in mod memory, carried by
savestates; the statistics screen agrees). OPTIONS > DISPLAY gains LEVEL
STATS and FPS (schema 63; the console `fps` command and the row stay in
step through the new framework `psx_mod_fps_display`; patch exported and
verified). Offscreen checks pass; 120/180 Hz and a real playtest remain.
[Note 376](376-d20i-level-stats.md). Executable
`e6a31a2ee6c0d10b925783aa12f11796b8702c1a2e64d9a0b7dab7b2f02d5e8d`.

## 2026-11-03 - D42 and D08G9 accepted and closed

D42 death scene ([note 373](373-d42-death-scene.md)): live scene, PRESS E TO
OPEN MENU, EDuke32's first-person death view (clean room: level, low,
random roll, turn to the killer, no body), unlimited continues, CONTINUE at
once, music plays on. D08G9 ([note 375](375-d08g9-dnkroz-revive.md)): dnkroz
on the death scene revives Duke where he fell with god mode on. New entry
hooks `0x80042BE8`, `0x80042D04` (codegen hash unchanged). Executable
`6f2cb01e753f41ae05c334ba5fba1ae00af9b67654988c0dfe70244f04fff7e7`.

## 2026-11-03 - D43 committed; D42 playtest round 1 (In progress)

D43 committed on its own (D42 shares files; split at the user's choice). D42
round 1: the mouse still moves on the death scene with a jitter, and the
floor view does not match EDuke32's angle. Next: an EDuke32 clean-room study
of the death view (the user's `deathtest` save). D42 code is local only.

## 2026-11-03 - D43 accepted: level title card in the menu font's size

User accepted D43 after a tweak: TTK Big Italic, 1x, spacing -1, shadow, in
the title red, drawn in the game's screen pixels like the pause menu's level
name, its top just under the crosshair as in EDuke32
([note 374](374-d43-level-title.md)). Executable
`044e2d959ff3dfbe8280fb714f0f34bbc2e08da8e7c1869302339fb44379913a`. D42 still
awaits its playtest; the commit waits for it (shared files).

## 2026-11-03 - D42 death scene and D43 level title (Needs playtest)

D42 ([note 373](373-d42-death-scene.md)): a death stays on a live death scene
under "PRESS E TO OPEN MENU"; E opens the death list (no continues line),
Escape there returns to the scene; Escape on the scene is the pause menu;
continues are unlimited; first person drops the view to the floor, third
person keeps the original death camera. D43 ([note 374](374-d43-level-title.md)):
the level's name in red near the middle when a level starts, restarts or a save
loads (not after CONTINUE), about 2.8 s, fading. New hooks `0x80042be8`,
`0x80042d04` (codegen hash unchanged); framework `host_osd_text_is`,
`host_osd_title_image`; patch exported. Executable
`65ec2d1d1e7e103943d302d630e4751e07ed33d8a794638769ed0baa1e887126`. Awaiting
the user's playtest; D08G9 follows D42.

## 2026-11-03 - Backlog intake: death state and menu (D42), level title card (D43); D08G9 waits on D42

User request recorded as backlog only; nothing started. D42 (new): a death
no longer opens the death list; Duke stays on the death scene (first person
at floor level, third person the original animation) under a top line
naming the bound Open key; Open opens the existing D19H death list, Escape
returns to the scene; unlimited continues, no "N CONTINUES REMAINING";
console usable while dead. D08G9 (existing dnkroz revive) updated in place
and now depends on D42. D43 (new, independent): the level's name near the
center at level start, Duke 3D style, fading by itself. Open decisions are
listed under each job on the board, notably that D42's first-person floor
view reverses D35L's accepted third-person death view.

## 2026-11-03 - D26I accepted and closed: the numpad types in the console

User accepted. D26I is Done: the
backtick console takes the keypad (digits and `.` with Num Lock on, `- + * /`
always, navigation with Num Lock off, held keys repeat). Framework `main.cpp`
only, patch exported. Executable
`c3a2951a1819b0d6124abb0e38d0385e1d87cdf199eea19e9c5857b310bfcb82`.

## 2026-11-03 - D26I: the numpad types in the console (Needs playtest)

The backtick console now takes the keypad. Num Lock on: digits and `.`;
keypad `- + * /` always type. Num Lock off: keypad 8 / 2 recall commands,
9 / 3 page, 1 jumps to the newest line, as in a desktop text field. Held keys
repeat. Framework `main.cpp` only, patch exported and verified. Real X keys on
a private run: keypad `spawn 641` was accepted (console closed), symbols and a
held keypad 7 typed and repeated, Num Lock off recalled history and typed no
digits. Nothing reaches gameplay while the console is open (it consumes every
key first). Executable
`c3a2951a1819b0d6124abb0e38d0385e1d87cdf199eea19e9c5857b310bfcb82`.
Needs the user's check.

## 2026-11-03 - D08A34 accepted and closed: the medkit heals in water

User accepted. D08A34 is Done: in Modernized, M
and Enter on the selected medkit heal on the water surface, under water, in
jetpack flight and while firing (never at zero health), as R takes steroids.
The original heal (`800402d0`) had no water check; the ground-only input
lease dropped the request. Ground use unchanged; Vanilla does not run this
code.

## 2026-11-03 - D08A34: the medkit heals in water (Needs playtest)

User: the medkit could not be used under water or on the water surface (slot
11). Cause: Modernized took M (and Enter on the selected medkit) only in the
ground weapon/item lease, which the swim states never satisfy, so the request
was dropped; the original heal (`800402d0`, medkit branch) has no movement
check. In Modernized the medkit is now taken in every live gameplay state, as
R takes steroids: surface, under water, jetpack flight, while firing; never
at zero health. A zero (boot table) capacity, the original equipment request,
keeps the ground lease. Vanilla does not run this code. Evidence on a private
copy of slot 11 (spawned medkit, `hurt=`): before, ground healed, surface and
under water did not; after, M and Enter heal on the ground, under water and on
the surface. `ttk-controls-test` (new D08A34 case), `ttk-input-test`,
`ttk-inventory-test` pass. Executable
`cd9dabb4c8d464b134b30bda33e2fd08648d07a9a53e7c5677f37e291602692f`.

## 2026-11-03 - D36M accepted and closed: power-up tints

User accepted. D36M is Done: while a
power-up runs, Modernized Polymorph gives the view a light tint in the coin's
own color (gold invincibility, violet invisibility, the rose pink of the
Double Duke aura; palfrom 8, mixed when several run). Hits flash over it,
pickups do not flash while it runs, it ends with the power-up and at death,
and the killing hit's flash now fades on the death screen instead of
freezing. Classic and Vanilla unchanged ([note 370](documentation/370-d39-screen-flash-framework.md),
D36M section). Backlog: D08A34 (medkit in water).

## 2026-11-03 - D36M playtest round 1: no pickup flashes over a power-up; tint ends on death

User: pickups flashing over a power-up tint did not look right, and the tint
stayed on the screen after dying. Pickups now draw no flash while a power-up
runs (hits still flash over it). Duke's update stops once he is dead, which
froze the flash record; a game frame without a player update while Duke is
dead now runs the fade and the power-up check from an existing main-loop
hook, so a power-up tint ends at death and the killing red fades out instead
of staying on the death screen. Evidence: armor during Double Duke no flash,
without a power-up the usual green; at 120 Hz the death red fades to 0 within
about a second. Suites pass. [Note 370](documentation/370-d39-screen-flash-framework.md),
D36M round 1. Needs playtest. New backlog job D08A34 (medkit in water, user
report).

## 2026-11-03 - D36M: power-up tints (Needs playtest)

User: a light Quake/Doom-style screen tint for the power-ups, using the D39
tint, instead of recoloring the first-person model. While a coin runs,
Modernized Polymorph holds palfrom 8 in its color each game frame, in the
coins' own colors (user's follow-up): gold for invincibility, the coin's
violet for invisibility, the rose pink of the Double Duke aura; several at
once average. It is the frozen-blue hold: hits and pickups flash
over it and fade back to it, it ends with the timer, it follows SCREEN
FLASHES; Classic and Vanilla draw nothing. Evidence on a private copy with
console spawns: each tint, the mix, the hand-back when one ends, the clear at
the end, a hit over the gray; Classic none. `ttk-flash-test` (new cases),
`ttk-controls-test` 125 groups and `ttk-input-test` pass. Manual updated;
[note 370](documentation/370-d39-screen-flash-framework.md), D36M section.
Needs the user's playtest.

## 2026-11-03 - D36H8 accepted and closed: reaching arms no longer flicker

User accepted. D36H8 is Done: the empty arms of
the airborne ledge reach stay drawn while the eye is over Duke's neck, so the
slot-11 run-jump with E held no longer switches them off and on before the
catch. Body and legs keep the pelvis envelope; armed arms, the contact rig and
Vanilla are unchanged ([note 306](documentation/306-d36h5-interaction-arm-coverage.md),
D36H8 section).

## 2026-11-03 - D36H8: reaching arms no longer flicker (Needs playtest)

User video `research/screencaps/Video_2026-11-03_18-41-03.mp4` (local) and a
new UI slot 11 at the spot. The video shows the raised, empty-handed arms of
the airborne ledge reach (pose 109) switching off and on in a steady rhythm
before the catch, looking down from above the far ledge. Reproduced offscreen
on a private copy (Shift + W for 36 frames, Space, E held, view pitched down):
arms 7 presents on, 13 off, 15 on.

Cause (confirmed at draw time): the reach keeps the first-person action
`ground`, so its empty arms use the D36H4 body path, which hides them
whenever the D14E1 eye-over-pelvis envelope fails. The reach leans Duke
forward: the eye ran 106-117 units ahead of the pelvis (limit 96) while it
stayed 16-24 units over the neck. The envelope flipped from tick to tick. Not
the renderer (Classic the same) and not the room list or the game's actor cull
(Duke's own camera skips it).

Fix (`recomp/src/ttk/first_person.inc`, game-wide): empty arms are also
admitted while the eye sits over the neck joint they hang from (within 128
horizontally, 0-224 above it). Body and legs keep the pelvis envelope; a
displaced eye still hides the arms; armed arms, contact rig and Vanilla are
unchanged. Same draw matrices, no state, identical in replay. Evidence: same
route after the fix at 120 Hz (twice) and 180 Hz, the arms stay drawn through
the whole reach into the catch and mantle; level look unchanged. New
`ttk-controls-test` cases (both costumes, FOVs, armed/unarmed, eye over/away
from the neck); `ttk-controls-test` 125 groups (LEVEL00, LEVEL01, all levels),
`ttk-input-test`, `ttk-near-test`, `ttk-aim-test` and the animation save
checks pass. [Note 306](documentation/306-d36h5-interaction-arm-coverage.md),
D36H8 section. Executable
`21e023029b3487de97d149e736a9b8f964213cbb588c5f0b59e3b4bc9792bd1b`. Needs the
user's playtest on slot 11.

## 2026-11-03 - D17BC accepted and closed: Classic lightweight visibility

User accepted (fixed). D17BC is Done:
Classic's over-the-walls list follows Polymorph's D17BB region rule (slot 10
shows the same over the wall as Polymorph), and a live Polymorph -> Classic
switch no longer shows stale redraw images (the render thread's cache images
are released when it is turned off). The other Classic reductions in
[note 372](372-d17bc-classic-lightweight-visibility.md) stay proposals, not built.

## 2026-11-03 - D17BC: Classic lightweight visibility (Needs playtest)

[Note 372](372-d17bc-classic-lightweight-visibility.md). User:
Classic shows more over the slot-10 castle wall than Polymorph; Classic should
be the lightweight option. Classic's over-the-walls list (D17AQ open sky) now
follows Polymorph's D17BB region rule: only sky rooms in the camera room's own
open-air region are widened or added, so the moat no longer draws courtyard
wall tops over the outer wall, and the slot-12 courtyard loses the moat-side
merlons, as in Polymorph. Same switch for both renderers (`DNTTK_OVER_WALLS`,
console `hostvis walls`). Evidence: same-frame A/B shots at 16 headings
(slot 10) and 8 (slot 12), Classic, private copies; appended rooms per frame
during a turn about 3.9 -> 2.5 (indicative; 60-field cap, no frame-rate gain
measured). `ttk-controls-test` 125 groups (D17AQ group gains a region case),
`ttk-input-test`, `ttk-near-test` and `check_repo.py` pass. Vanilla and
Polymorph unchanged. Further Classic reductions proposed in the note (eye-height
gate recommended next); none built. Needs the user's Classic playtest on slot
10 and slot 12.

Playtest round 2: the user's video shows single presents of old views (another
heading) about twice every 0.53 s after a Polymorph -> Classic switch on slot
10. Cause: the switch turned the D17AW render thread off but left all 16 redraw
cache entries on the thread's textures (and its unfinished redraws still
adoptable), so Classic drew into and presented stale textures; the cleanup
`gl_rt_forget_cache()` was never called. Fix (framework, patch exported and
verified on the pin): turning the thread off drops its queued work and releases
the adopted images; the cache never draws into or deletes a thread texture.
Stress (12 switches, 180 Hz, 4x): 16 images released per switch, 0 misses,
0 failed redraws. The harness never reproduced the flash on the old build, so
it needs the user's playtest. Suites pass. [Note 372](372-d17bc-classic-lightweight-visibility.md).

## 2026-11-03 - D40 accepted and closed: live renderer switch

User accepted. D40 is
Done: OPTIONS > DISPLAY > RENDERER switches Polymorph / Classic on CONFIRM,
mid-level, and saves the choice; the console's `renderer polymorph|classic`
switches for the session. A first report of Classic looking wrong after a
switch did not reproduce with copies of the player's settings and slot 3
(live switch matched a Classic launch); the user then confirmed it working.
[Note 371](371-d40-live-renderer-switch.md).

## 2026-11-03 - D40: live renderer switch (Needs playtest)

[Note 371](371-d40-live-renderer-switch.md). OPTIONS > DISPLAY > RENDERER switches Polymorph / Classic
on CONFIRM, mid-level, and saves the choice; console `renderer
polymorph|classic` for the session. One runtime renderer state replaces the
launch-latched switches (developer values still win); the switch applies at
the next flip; workers get it in RenderState; the render thread follows it
(framework). Offscreen evidence at 60/120/180 Hz, third and first person,
moving, firing, frozen, flashing and across savestates: no failed redraws,
stalls or black frames. Needs the user's playtest on the real display.

## 2026-11-03 - D39F accepted and closed: pickup flashes; D41 lighting pre-job

User accepted. D39F is Done: pickups flash
1:1 with Duke3D (items, ammo, keys and inventory `palfrom 16 0 32`, weapons
`32 0 32`); explosions flash only when they hurt Duke (D39E). The explosion
research stays in [note 370](370-d39-screen-flash-framework.md), D39F section. New pre-job D41,
foundational lighting system: a placeholder that, when started, stands up a
case-study artifact (GZDoom/UZDoom, EDuke32, Ironwail and others) and spawns
the real lighting jobs. D39 is complete.

## 2026-11-03 - D39F: pickup flashes (Needs playtest)

[Note 370](370-d39-screen-flash-framework.md), D39F section.
Selected by the user, with the EDuke32 experiment as the way to get
close. Pickups now flash 1:1 with Duke3D's GAME.CON: items,
ammo, keys and inventory `palfrom 16 0 32`, weapons `32 0 32` (owned or not),
replacing whatever is fading; refused pickups draw nothing.
`pickup_flash.inc` rides the dispatcher's taken-pickup sounds (`0x8006bbd8`
ra `0x80082d3c`, or the powerup cases' `0x8006b73c` ra `0x800828d8`), one
flash per dispatcher call, on hooks that already existed (new entry hooks
change generated code).

The first build also flashed white for explosions (a Duke3D-style kick for
blasts in view and a distance-scaled close white). The EDuke32 experiment
showed Duke3D answers an explosion with a short lift of the world's lighting,
not a palfrom. After playtesting (the user found it working as
specified and the pickups right; the work should stay 1:1 with EDuke32, and
lighting tricks are outside this job's scope, so those flashes were to be
removed for now) the blast flashes
were removed; explosions flash only when they hurt Duke (D39E). The
measurements and the explosion code map stay in note 370 for a future
lighting system.

Evidence (180 Hz, private cards, player files unchanged): eleven pickup types
flashed with their colors, refused ones did not, steroids once; RPG blasts
draw nothing; OFF draws nothing; Classic and Vanilla unchanged. Suites pass
(flash, near, input, aim, controls 125 PASS). Test:
`recomp/analysis/d39f-pickup-blast/probe.py` cases `pickups` (`SLOT=3 GOD=1`),
`fade`, `gate`; the EDuke32 lab is in its `eduke32/` folder (`go.sh`, Xvfb :77,
`CON=blast0.con`).

## 2026-11-03 - D39G accepted and closed: Classic keeps no god-mode flash

User accepted (the Classic renderer looks right). D39G is Done:
Classic shows no god-mode flash (the D08G7 PS1 quads and their slot, tick and
hook are removed); D35J5's frozen quads stay Classic's frozen tint; Polymorph
and Vanilla unchanged. [Note 370](370-d39-screen-flash-framework.md),
D39G section. Next: D39F (pickups and explosions), D40 (live renderer switch).

## 2026-11-03 - D39G: Classic keeps no god-mode flash (Needs playtest)

The user asked for the god-mode flash to be removed and left there: the
freeze one is harmless, the god-mode one was not smooth enough to keep, so
the Classic renderer stays simple. Classic now shows no flash
when god mode is switched off (text and pain grunt unchanged); the D08G7 PS1
add/subtract quads are deleted outright: their draw, level word accessors,
fade tick, the `0x8001fc44` hook, the fixed packet slot at the end of each host
region's base part and the `screen_flash` / `screen_flash_draws` debug JSON
fields. The mod-memory word after the D20C mirror is left unused (old
savestates may carry a stale tagged value; nothing reads it). D35J5's frozen
quads stay Classic's frozen tint. Polymorph and Vanilla unchanged.
[Note 370](370-d39-screen-flash-framework.md), D39G section.

## 2026-11-03 - D39E accepted and closed: damage, Necro and frozen flashes

User accepted. D39E is Done: real hits on
Duke flash Duke3D-style by the original handler's damage families (shots red
`32 32`, heavy blasts `48 52`, falls, gas), Necro bolts EDuke32's Octabrain
purple `48 48 0 48`, and the Freezer EDuke32's frozen blue `16 0 0 24`, held
every frame while frozen and cleared exactly with the thaw frame (D35J5's quads
remain Classic's). Debug `spawn enemy` lists and spawns this level's enemies.
[Note 370](370-d39-screen-flash-framework.md), D39E section. Next: D39F (pickups and
explosions), D39G (Classic).

## 2026-11-03 - D39E follow-up: Necro purple, frozen blue on the framework, enemy spawn (Needs playtest)

User: Necro hits (the analog of the Octabrains) should give the same
purple flash as EDuke32, and the Freezethrower tint should be reimplemented
on this framework too; user rule: tests may spawn whatever they need (now
in the skill and memory). Correction: damage type 7 is the Freezer (note 275), not fire as the
first D39E entry said. Changes ([note 370](370-d39-screen-flash-framework.md), D39E):
Necro bolts (attacker type 50, projectile row 20) flash Duke3D's Octabrain
purple `palfrom 48 48 0 48`; a Freezer hit and every player update while Duke
is frozen give `palfrom 16 0 0 24` (held, fading over 16 tics on thaw),
matched to `research/screencaps/freezethrow.mp4`; D35J5's half-blend quads
now draw only on Classic. New debug `enemies` / `spawn enemy <type>`
(original spawner records and creation). Measured: level 6 spawned Necro, 6
bolts -> 6 purple flashes (weight 0.734 toward 192 0 192); frozen hold 0.25
blue for the whole freeze, 0.55 s fade, both views; first-person frame mean
matches the spec within 0.2; Classic keeps the quads. Suites as before (125
controls PASS; Python 225, old failure only). Limit: the frozen blue now
also shows in third person. Executable
`fbf48386913386d70a7277a5f4a83debd041bf85b23831f2536f8df618f0f45d`.

Thaw timing (the user saw Duke move a few milliseconds before the
blue tint cleared): measured. The thaw happens inside Duke's update
(drain `0x8004157c`: `(13653 x delta) >> 12` from +0x214, double with the
jetpack; thaw when that covers the rest), after the per-frame hook had already
held the blue, so the first thawed frame (no ice, Duke starting to move) still
carried blue on all its presents: one game frame late (6 presents, 33 ms at 30
fps; 50 ms in a 20 fps scene). The hook now predicts that thaw with the game's
own rule and clears the blue in that frame. Per-present trace
(`DNTTK_FLASH_TRACE=1`): last blue present composed from frame 147 (frozen),
first present of frame 148 (thawed) has none, 0 presents apart; the session log
counts "cleared with the thaw frame". Suites pass (the input test hung on the
desktop display and passed on a private Xvfb). Executable
`ca2c7f814dbd44d4364e33de58162f6d6b1345672c6b94c1ad6c41df15b4c2f7`.

Frozen color final: EDuke32's own, `palfrom 16 0 0 24`, held every frame and
cleared at once on the thaw (the user wanted the same coloring, cleared
instantly as in EDuke32). Fitted from `freezethrow.mp4` (each channel x0.75,
blue +23); measured in UI slot 11 first person: frame mean within 0.5 of the
formula, blue gone the first frame after the thaw. Executable
`5e84129288e183f2ac04125c075dfc22694f9af4f352d362d52a734d72e7d89b`.

Fix: the user still saw no blue while frozen. Cause: the flash's per-frame
work (fade, hit resolution, frozen hold) ran from the step-table entry
`0x8005a210`, which the game skips while Duke is frozen, so a real Freezer
hit never started the blue (the earlier `hurt=7` tests resolved the hit at
once and the stalled fade kept that first frame's blue on screen: 1 hold in
a 2.9 s freeze). It now runs at the entry of Duke's update `0x800412a4`, every
game frame: 91 holds in a 2.8 s freeze; fade durations unchanged (32 -> 1065.7
ms, 48 -> 1599.8, 16 -> 533.3), slot-3 hits 9/9. The session log now notes
each freeze and thaw (`[TTK flash] frozen: ...`, `thawed: N blue holds, M
skipped (reason)`). Not yet seen: a freeze from a real reflected Freezer shot
(scripted runs could not get one to come back). Executable
`c80094df6b0272afa0bb31132a970ce13a4dabb5543e19c131a1114358546543`.

Follow-up: the frozen blue was too faint at Duke3D's 16 0 0 24 (the user
could not see the blue tint); it is now D35J5's accepted half blend toward
(8, 8, 64), `palfrom 32 2 2 16`, held while frozen and fading over about 1 s
after the thaw. Measured in UI slot 11, first person: weight 0.5 held, frame
mean within 0.4 of the D35J5 mix. `spawn enemy` alone now lists the enemies
the level can spawn (type, verified name, count, non-hostile).

## 2026-11-03 - D39E: damage flashes from real hits (Needs playtest)

[Note 370](370-d39-screen-flash-framework.md), D39E section.
Survey of Duke's damage handler `0x800a40a8` from the owned executable:
arguments, the 20-type switch and its families, the cancel gate (god mode,
invincibility, scene bit, the original steroid shield, a worn Bio Mask) and
the fact that armor is taken before the god-mode test. The Freezer (type 7)
deals nothing itself. New `damage_flash.inc`: an entry
hook notes Duke's health, armor, gate and frozen bit and judges the hit
after the call returns, so only a hit that took health, armor (gate open),
his life, or froze him flashes. `damage_flash_for` (`screen_flash.h`)
gives Duke3D's catalog values: shots and most hits `32 32` (under 3% `16 32`),
blasts `32 32` / heavy (15%+) `48 52`, freeze (corrected in the follow-up), falls `16 32` / heavy
(25%+) `32 32`, toxic gas `16 24 32 0` (our yellow-green; Duke3D has none). A
hit draws only if at least as strong as the flash still fading; hits in one
game frame add up. No TTK freeze or shrink type was found; the mapping can
take one. Developer: `DNTTK_TEST_INPUT` `hurt=type,amount` (a hit through the
original handler), `DNTTK_DAMAGE_TRACE=1`, debug JSON `damage` fields.

Measured offscreen, 180 Hz, private card copies: slot 3 pig cop 9 hits -> 9
flashes drawn, hit frame red weight 0.504 toward 62.7 (spec 0.5, 64); all
types 1-20 flash as mapped; god mode cancels types 2, 4, 7, 11, 12; a light
hit does not cut a 48 blast; SCREEN FLASHES On 0.749, Reduced 0.25, Off
nothing; Vanilla untouched; Classic no flash. Suites: `ttk-flash-test`,
`ttk-near-test`, `ttk-input-test`, `ttk-aim-test`, `ttk-controls-test` (125
PASS); Python 225 with the old `test_primitive_trace` failure only. No
framework change. Limits: EDuke32 trooper-shot comparison not completed (the
copy stalled under Xvfb), so a plain hit's `32 32` rests on D39A's measured
engine hit; blasts, falls, gas and fire seen only through `hurt=`, not from
real sources. Executable
`858654965a05eb933bbbe2ed4ba4e17e8e499d39783fc1ca9ca0a76d517e700d`.

## 2026-11-03 - D39D accepted and closed: god-mode off flash on the present tint

User accepted. D39D is Done: god mode off is
Duke3D's `palfrom 32 32 0 0` on the Polymorph present tint, as measured in
the entry below and [note 370](370-d39-screen-flash-framework.md). Classic keeps the D08G7 quads until
D39G. Next: D39E (damage), D39F (pickups and explosions), D39G (Classic).

## 2026-11-03 - D39D: god-mode off flash on the D39 present tint (Needs playtest)

[Note 370](370-d39-screen-flash-framework.md), D39D section.
Switching `dnkroz` / `dncornholio` off now calls `screen_flash(32, 32, 0, 0)`,
Duke3D's measured god-off flash (D39A), drawn by the Polymorph present tint:
exact red mix, smooth at the display rate, scaled by SCREEN FLASHES where it is
drawn. The GOD MODE: OFF text and the 50% pain grunt are unchanged; ON shows
no flash. The D08G7 PS1 quads now draw only on the Classic renderer (no
present tint there; D39G decides Classic), so Classic's god-off flash is as
before. `screen_flash_classic()` is the one Classic check (console, tint,
quads).

Measured offscreen on the NVIDIA GPU, third person, slot 4, private card
copies: each OFF starts exactly one flash (seq + 1, color 32 0 0); at 180 Hz
193 presents over 1066.7 ms (32 tics), 193 distinct weights, onset 0.4997,
slope -0.468/s (spec 0.469), max residual 0.007, three repetitions; 120 Hz 130
presents, same line; first person the same fade, and held first-person flashes
fit within 0.003 of the spec weight; whole-frame fit of the god-off frame red
w 0.499 toward 31.8 (spec 0.5 toward 32); D08G7 quad level 0 throughout;
Reduced peak weight 0.25; Off 0 tints drawn; Classic quad peak 340 and 0 tints.
Suites: `ttk-flash-test`, `ttk-near-test`, `ttk-input-test`, `ttk-aim-test`,
`ttk-controls-test` (125 PASS) pass; Python 225 with the old
`test_primitive_trace` failure only. No framework change. Limit: the OFF text
is host-drawn at once, the flash rides the replayed game frame, so the text
can lead the red by about 3 game frames (0.1 s; the D39C world delay).
Code: `cheats.inc` `god_mode_off_feel`; `modern_controls.cpp` gates `near_clip_screen_flash_draw` on Classic. Test: `recomp/analysis/d39d-god-flash/probe.py` (cases `kroz`, `krozopt`, `ktrace`; `VIEW`, `RATE`, `FLASHES`, `RENDERER`). Probe pitfall fixed there: `inp()` wrote `cheat=none` and `cheat=dnkroz` together, so the edge reader fired every read. Executable `22e2c33b9dcfd0407fdbc2d67c81b207d7947df673b94f3448fd03db85022015`.

## 2026-11-03 - D39C accepted and closed: flash API, console palfrom, SCREEN FLASHES

User accepted. D39C
is Done: `screen_flash`, the `palfrom` / `flash` console command, debug JSON
and OPTIONS > GAMEPLAY > SCREEN FLASHES (Reduced: half, capped at a quarter)
ship as measured in the entry below and
[note 370](370-d39-screen-flash-framework.md). Next: D39D (god-mode flash on
`screen_flash`), D39E (damage), D39F (pickups and explosions).

## 2026-11-03 - D39C: flash API, console palfrom, SCREEN FLASHES (Needs review)

API `screen_flash(I, r, g, b)` (`src/ttk/screen_flash.h`; D39B's
`screen_flash_palfrom` renamed), emulation thread only; other threads use
`screen_flash_request`. Console `flash_console_command` (dispatched from
`level_console_command`; help line in the exported framework patch). Option
`DNTTK_SCREEN_FLASHES` read live by `screen_flash_option()`, applied in
`frame_replay.cpp` `present_tint` and in `cheats.inc` `god_mode_off_feel`.
Profile schema 62 (`screen_flashes`). Test:
`recomp/analysis/d39c-flash-api/probe.py` (cases `cfade`, `ccolour`,
`creplace`, `cerrors`, `coption`, `god`; `FLASHES=reduced|off`); console
flashes show about 3 game frames after the call (the replay's world delay),
so capture after `wait(10)`. D39D: replace the D08G7 quads in
`god_mode_off_feel` with `screen_flash(32, 32, 0, 0)` and drop the option
gate there. Open for review: Reduced strength (half, capped at a quarter).

## 2026-11-03 - D39B accepted and closed

User accepted. D39B is Done
([note 370](370-d39-screen-flash-framework.md)): Polymorph's present tint
with the Duke3D palfrom mix and a per-redraw fade; layer and pause behavior
kept as implemented. Next: D39C (flash API, `palfrom` console command, Screen
Flashes option).

## 2026-11-03 - D39B: Polymorph present tint (Needs review)

Framework hook `psx_mod_set_present_tint` (exported patch; regenerate
`render_copy/rc*_names.h` with `gen_names.py` after adding renderer globals,
or the link fails on duplicates). Title: `src/ttk/screen_flash.{h,cpp}`
(record at near-clip mirror + 8, `screen_flash_palfrom`, `flash_mix`),
per-frame capture and per-cache-entry tint in `frame_replay.cpp`. D39C
builds on `screen_flash_palfrom` (rules already replace-always) and adds the
console command, debug JSON command and the option; `DNTTK_FLASH_STEPS` is
the steps switch to expose. Test: `recomp/analysis/d39b-present-tint/probe.py`
(offscreen on the GPU; Xvfb presents no redraws), test input
`flash=I,r,g,b[,hold]`, notes in `render_replay` `plugin.flash`. Open for
review: the layer (console above the tint), pause tint at full strength.

## 2026-11-03 - D39A accepted and closed: palfrom measured

Spec table in [note 370](370-d39-screen-flash-framework.md), measured in a
private offscreen EDuke32 copy with a test CON (appendix) and per-pixel fits.
D39B should implement `w = min(I,63)/64`, color x4, replace-always, minus 1
per game tic, I > 63 hold, then add the sub-tic interpolation on top (the
original steps at 30 Hz with no interpolation). Open for D39B: tint the TTK
pause screen or not (EDuke32 tints and freezes). Console flash: EDuke32 has
none; D39C adds `palfrom <I> <r> <g> <b>` (alias `flash`) per the user.
Reproduce: Xvfb display, `-usecwd -nosetup -ns -mx fltest.con`, load slot,
read `TIC`/`FRM` lines from `eduke32.log`; avoid typing cheats with movement
letters bound (`d` strafes) when fitting against a static frame.

## 2026-11-03 - D08G7 accepted as preliminary; D39 screen flash framework

User: the D08G7 flash is a good start but staggers, and the effect needs to be
fully ours. D08G7 is Done as preliminary (GOD MODE text, PS1-quad red flash,
50% grunt; [note 369](369-d08g7-kroz-feel.md)). New D39 parent with
D39A-D39G ([note 370](370-d39-screen-flash-framework.md)): Duke3D
palfrom-style flashes owned in Polymorph (exact color mix, display-rate
fade), a game flash API and Screen Flashes option, the god-mode flash moved
over (D39D), damage, pickup and explosion flashes, Classic fallback. Next:
D39A, measure palfrom in EDuke32.

## 2026-11-03 - D08G7: dnkroz feel (Needs playtest)

`dnkroz` / `dncornholio` read GOD MODE: ON / OFF; OFF flashes the screen red
(instant rise, about 2 tics held, straight-line fade over about 1.1 s, as
measured from the user's EDuke32 video) and half the time Duke gives one of
the original ordinary-hit grunts; no damage. TTK has no hit tint of its own,
so the flash is a new add/subtract quad pair at the end of the view chain
(world, Duke, status bar), with a fixed packet slot and its level in mod
memory. Executable `1cf2a7008a8533051fe814df22572356f9f9632b0c7cede67d3acfa4807bc225`.
[Note 369](369-d08g7-kroz-feel.md). Next: the user's playtest against the video.

## 2026-11-03 - D08Z7 accepted and closed

User accepted. D08Z7 is Done
([note 368](documentation/368-d08z7-backward-jumps.md)): backward, sideways
and diagonal jumps go the way you hold, also when Space is held through
landings and wall bumps, out of a slope slide (toward the slope: the
climbing slope jump) and, in the manual style, when a Space-alone jump is
steered after takeoff. Executable `d214c47d11cd04abe4d9098c2a76d36ff78ec0120897384ab833f992f3739481`. Remaining limit: the airborne body
pose stays the directional/running jump pose.

## 2026-11-03 - D08Z7 revision 2 (Needs playtest)

User retest at UI slot 11 (file slot 10): backward jumps still went forward,
and jump-then-S moved Duke forward. Causes: the backward hop lands on a steep
slope and the held Space takes the original slide jump along Duke's facing
(+2785 forward); the vertical jump 97 had no air control and drifts forward
(+717). Now a held direction picks the slide jump (toward the face: D08Z5
climb; otherwise the pressed way) and manual steers the vertical jump.
Executable `d214c47d11cd04abe4d9098c2a76d36ff78ec0120897384ab833f992f3739481`. Next: the user's playtest at UI 11.
[Note 368](documentation/368-d08z7-backward-jumps.md).

## 2026-11-02 - D08Z7: backward jumps keep their direction (Needs playtest)

With keys held, a jump taken straight out of a hard landing (106), a light
landing (105), a wall bump (94/95) or on the landing update itself was not
owned by the Modernized takeoff (no recent grounded camera sample), so the
original 98 flew along Duke's facing: a forward jump while S was held. Those
poses now count as ground and the landing update is accepted after a live
jump camera; a clearance-refused directional jump (vertical 97) drifts the
pressed way. Slot 7 and the drop below: every S flight backward in manual
and assisted, first and third person; other jumps match the baseline.
Executable `48d9f484a35d7b8648eb89f2dcc927895ac284680005e82de42a4b30a30c981d`. Next: the user's playtest. Lab
`recomp/analysis/d08z7-backward-jump/`, [note 368](documentation/368-d08z7-backward-jumps.md).

## 2026-11-02 - D08G8 accepted and closed; D08Z7 added

User confirmed it all working. D08G8 is Done: typed cheats work in every
living state, refused only while dead, in a scene, outside captured
Modernized gameplay or when unsafe; the stuck `guest_busy` after a savestate
load is fixed. Executable
`135a186db9834b71faf4dc955e1f779058725c5027ede65b50c078cf6d6e441c`. New job
D08Z7: backward jumps (UI slot 7, Shift+S then Space) should take off like the
modern forward jump instead of a forward-jump technique; initial slot 7
measurements are in its board entry.

## 2026-11-02 - D08G8: cheats work anywhere (Needs playtest)

Typed cheats now work in every living state: air, swimming, under water,
jetpack flight, ladders/climbs, pushes, frozen. Refused only while dead
(D08G9), in a scripted scene, outside captured Modernized gameplay, or when
the guest call is unsafe, each with its own message. Also fixed: a savestate
load could leave the mod's `guest_busy` flag stuck, refusing every later
guest call (cheats, jetpack, crouch hull, kick) until restart. Live: 13 codes
in 6 states, no pose, mode or weapon change; Vanilla unchanged. Executable
`135a186db9834b71faf4dc955e1f779058725c5027ede65b50c078cf6d6e441c`. Next: the
user's playtest. Lab `recomp/analysis/d08g8-cheats-anywhere/`.

## 2026-11-02 - D17BB accepted and closed

User accepted and asked for a push; further work can come back
later. D17BB is Done
([note 367](documentation/367-d17bb-over-wall-leaks-report.md)): Polymorph
offers over-the-walls rooms only from the camera room's own open-air region,
so castle wall skins no longer poke over the battlements from the courtyard
or the moat, and the jetpack moat vista keeps the moat, banks and outer
walls. Option 1 (per-face back-skin hiding) was prototyped offline and set
aside: no automatic rule separated wanted castle views from tips. Known: the
stable-roof notch (south wall into courtyard 22) remains, as in the
original; a per-level visibility file is the route if revisited. Executable
`f52724f03a01672b6b9abf00a2c2668562bf6111db220ae2b2b373801691bcc3`. No framework change. No new backlog.

## 2026-11-02 - D17BB round 2: region rule kept as a milestone; back-skin faces next (In progress)

User compared option A and the region rule again and chose the region rule
as workable: over-the-walls rooms only from the camera
room's own open-air region (from the level's portal graph). Slots 12 (stable
roof) and 11 (moatside) are pixel-identical to the game's own room list; the
jetpack moat vista keeps the moat, banks and outer walls. Executable
`f52724f03a01672b6b9abf00a2c2668562bf6111db220ae2b2b373801691bcc3`. Developer `DNTTK_OVER_WALLS=0|all`, console
`hostvis walls off|region|all|default`. Tests pass. New slot 12 report, a
piece missing: from the stable roof the south wall continuing into courtyard
22 is cut to its portal rectangle, leaving a notch (same in the original).
Next (user's choice): per-face back-skin hiding, so nearby rooms can show
over the walls without the far face of the wall in front
([note 367](documentation/367-d17bb-over-wall-leaks-report.md)).

## 2026-11-02 - D17BB round 1: region rule tried, back to option A (Needs playtest)

User: a strong start, then reported chopped castle walls from a stable
roof (slot 12) and tips over the outer wall moatside (slot 11): with Duke
near wall-top height the option A gate admits courtyard rooms over the walls.
A region rule (over-the-walls rooms only from the camera room's own open-air
region, from the level's portal graph) made both views pixel-identical to
the game's own list and kept the jetpack moat vista, but the user preferred
the grander view and asked to go back one version.
Option A is restored, byte-identical to its build
(`dfd2cd8751ccc0fef29004a704f5dc05c5ebb5dad50e5d49ed54a3ebeec33028`); its
tests and sweeps stand. Known with option A: castle parts over the walls from
near wall-top height can show chopped edges and tips. Details in
[note 367](documentation/367-d17bb-over-wall-leaks-report.md). Awaiting the
user's playtest.

## 2026-11-02 - D17BB: over the walls only near wall-top height (Needs playtest)

User chose option A ([note 367](documentation/367-d17bb-over-wall-leaks-report.md)).
Polymorph's over-the-walls test now also needs the eye to be within 1024
units (about one story) of the camera room's wall top where the sight line
leaves the room; with no piece at that point the nearest one within 1024
counts. From the slot-12 courtyard floor (3300+ below the wall tops) no moat
room is admitted, so the castle walls show what the original shows: no spire,
tilted block or spikes over the battlements, first and third person, FOV 90
and 120, 180 Hz. The slot-10 trench (160 below the rim) and jetpack hover
keep their over-the-walls rooms; slot 2 moat is pixel-identical. Sweep of 21
levels at ground level (168 views) and six outdoor levels on the jetpack (48
views), gate on/off in the same view: no geometry lost. Classic unchanged
(its open-sky caller passes no slack); Vanilla never reaches it. Developer:
`DNTTK_OVER_WALLS_EYE` (`-1` off), console `hostvis eye <n>|default`.
`ttk-controls-test`, `ttk-near-test`, `ttk-input-test` pass. Executable
`dfd2cd8751ccc0fef29004a704f5dc05c5ebb5dad50e5d49ed54a3ebeec33028`. No framework change. Limits: a gated room appears as the eye nears
wall-top height (a possible pop while climbing); outer skins seen from the
ramparts remain (option B). Awaiting the user's playtest.

## 2026-11-02 - Backlog intake: other rooms' wall pieces over the castle walls (D17BB)

User (slot 12, speech to text): over the castle wall elements from
elsewhere in the map are drawn, and other parts of the castle walls
render, so it looks glitched. Asked to stand the job
up, investigate, and set out the options, including a file that says which
rooms can be seen from which. Investigated now (offscreen, private save copy,
nothing changed); report in
[note 367](documentation/367-d17bb-over-wall-leaks-report.md).

Cause confirmed: from the courtyard (level 6, room 8) Polymorph's
over-the-walls test (inherited from D17AQ) admits the moat rooms 2, 3 and 4,
which the original portal walk never lists from there. Their pieces include
the outer, moat-side skin of the castle wall, built only to be seen from the
moat; its spire, merlons and spikes rise above the inner wall and show as
tilted fragments. A room-ID render of the RAM dump attributes every odd
shape to room 2 or 4; the game's own room list (`DNTTK_HOST_VISIBILITY=0`,
`DNTTK_OPEN_SKY=0`) shows a clean wall top. The test is coarse (bounding
boxes compared only at the room edge; no piece there counts as open). Options
A-D in the note; recommended: A (look over walls only when the eye is above
them), then B (shared-wall skins hidden from inside), with C (the user's
visibility rules file) kept as the override layer. Status Todo, waiting for
the user's choice.

## 2026-11-02 - D17BA accepted and closed

User accepted (fixed). D17BA is Done
([note 366](366-d17ba-open-models.md)): Polymorph draws the inner faces of open static models from both sides,
so the slot-12 burning barrel shows its inside up close from every side.
Executable `d8e1cac1c50bb38558ac65b83d8434e8233c06cb5e9ddba888b2a96f3385f107`.
No framework change. No new backlog.

## 2026-11-02 - D17BA: open models show their inside (Needs playtest)

Cause confirmed ([note 366](366-d17ba-open-models.md)): the
slot-12 burning barrel (type 220, mesh `0x8012cb90`) is six one-sided outer
walls with no lid, bottom or inner faces, plus a double-sided flame cross. From
outside, the far walls' inner sides are back faces, culled exactly as the
original NCLIP culls them, so the open top showed the floor and wall behind.
No host culling difference is involved. Fix (Polymorph unified geometry,
static props only): an open model (an edge of a one-sided face has no reversed
twin, other than at its base) draws both sides of its inner faces (back side
facing the model's center, opaque, no back-to-back twin within 8 units), with
the face's own texture, color and host depth. Actors, Duke, the first-person
layer, the sky, Classic and Vanilla keep the original cull.
`DNTTK_OPEN_MODELS=0` (developer) turns it off. Evidence: private slot-12
views up close, walking around it in first and third person at 180 Hz: the
inside is drawn from every side. Sweep of all 21 levels: 413 level meshes
(1946 static objects, 9162 faces) gain inner faces, listed in
`recomp/analysis/d17ba/changed.json`; on/off shots of 12 saves show only
the barrel, a lamp's inner glass and a wagon's wheel boxes changing, with no
see-through or z-fighting. Cost: +13 to +70 us host time per game frame, game
frames and fields unchanged. `ttk-controls-test`, `ttk-near-test` and
`ttk-input-test` pass. Executable
`d8e1cac1c50bb38558ac65b83d8434e8233c06cb5e9ddba888b2a96f3385f107`. No
framework change. Awaiting the user's check.

## 2026-11-02 - D17AZ accepted and closed; D17BA added

User accepted D17AZ.
D17AZ is Done
([note 365](365-d17az-object-reach.md)): static objects that reach out of an unlisted room into a
shown room are drawn by their own renderer, so the slot-12 train stays drawn
until it leaves the screen. Executable
`868256dc4ea4d963a20769d802442750a32fdcdf9139b22a9b8dd9aeb66fabf9`. No
framework change. New backlog (not started): D17BA, the slot-12 burning
barrel's inside is missing up close. Brief look: through the open top the
floor and wall show where the far inside wall should be; the user's
hypothesis (one-sided faces, back-face culled) is the first to confirm.

## 2026-11-02 - D17AZ: objects that reach out of their room stay drawn (Needs playtest)

Cause confirmed ([note 365](365-d17az-object-reach.md)): the slot-12 train is one static object
(type 77, radius 9573) in room 82's object list. Duke stands in room 19, and
the train runs into it. The object pass `0x800374cc` is a draw loop over the
game's portal list, so the whole train vanished the frame room 82's opening
left the view. This is the EDuke32 sector case; no rectangle or far cull was
involved. Fix (Polymorph host visibility only): at the object pass, each kind-1
static object in a room the walk did not list is drawn through its own
renderer `0x80031d10` (whole view rectangle) when its bounding sphere reaches
out of its room into a room the host shows and into the guard-banded view. The
game's lists, membership and the pass itself are unchanged; actors stay on the
game's list. `DNTTK_OBJECT_REACH=0` (developer) turns it off. Executable
`868256dc4ea4d963a20769d802442750a32fdcdf9139b22a9b8dd9aeb66fabf9`. No
framework change. Evidence: private slot-12 turns (first person FOV 90/120,
third person, 60/180 Hz): the train stays drawn and leaves the screen by its
real extent (off: gone from step 11 to step 46). Sweep of all 21 levels: 491
static objects reach into another room and are covered; 50 actor records and
one targetable static object are not (listed in the note). Cost: 30-67 us per
game frame, game frames and fields unchanged in slots 12, 10 and 2.
`ttk-controls-test`, `ttk-near-test` and `ttk-input-test` pass. Awaiting the
user's check.

## 2026-11-02 - D08Q11 accepted and closed; D17AZ added

User accepted.
D08Q11 is Done
([note 364](364-d08q11-crouch-jetpack-start.md)): from a C
crouch or a held Ctrl, J stands Duke up into the normal lift with no Space;
there is no start without room to stand. Executable
`8c9b31d2a33c8e613661625683e098d43be95e7ee4190a0b725ff75ded84612a`. No
framework change. New backlog (not started): D17AZ, the slot-12 train vanishes
at the edge of the view. Brief investigation: the game draws objects from the
room/portal list, much like sectors, and the object pass still uses the
game's own list (hypothesis to confirm).

## 2026-11-02 - D08Q11: jetpack lifts off directly from a crouch (Needs playtest)

From C crouch or held Ctrl, J now stands Duke up into the normal lift
([note 364](364-d08q11-crouch-jetpack-start.md)). Two confirmed causes: the crouch read as Descend on the
first flight update, and the kneeling root (pelvis 282 above the feet, about
515 standing) put the flight envelope into the floor so Duke landed at once.
A ground start from a crouch now needs standing room (else J does nothing),
raises the root to standing height and ends the C stance; a Ctrl held from
the crouch is ignored until released. Executable
`8c9b31d2a33c8e613661625683e098d43be95e7ee4190a0b725ff75ded84612a`. Offscreen
probe (third person 60 Hz, first person 180 Hz) and native suites pass. No
framework change. Awaiting the user's check.

## 2026-11-02 - D26K accepted and closed

User accepted. D26K is Done
([note 363](363-d26k-console-idle-hold.md)): while the console
holds input the original idle countdown (`player+0x240`) keeps its value, so
Duke does not holster or fidget in the console (the run-mode idle holster
took about 14 s); closing resumes the countdown, and the idle holster with
the console closed is unchanged. Executable
`e0714bcbd5b17717dca8c78688ef74e40f0dba42fdb9040bdfeef2c109d625e7`. No framework change.

## 2026-11-02 - D26K: the console does not count as idle time (Needs playtest)

Cause confirmed ([note 363](363-d26k-console-idle-hold.md)): the
holster is the original idle sequence. `0x80053038` counts `player+0x240` down
from 3000 whenever the pad shows no activity and, at zero, holsters an armed
weapon (`0x8004d4a4`), then fidgets. In Modernized walk mode the Walk bit
keeps it at 3000; in run mode (Caps Lock or Shift) the neutral pad lets it
run, about 14 s. With the console holding input (D26J) Caps Lock stays on, so
it ran while the console was open (reproduced: holster after 15.6 s open).
Now `console_idle_hold()` keeps that countdown at its value while the console
holds (resets still apply); closing resumes it, so the idle holster comes after
the same remaining time. Executable
`e0714bcbd5b17717dca8c78688ef74e40f0dba42fdb9040bdfeef2c109d625e7`; no framework change.
Evidence (private slot 10 copy, real console, Caps Lock run mode): 65 s open
with typing, third person (weapon 4) and first person (weapon 5): no holster,
ready pose kept, first click after close fires; fists 40 s: no fidget, first
click punches; closed: holster after 14.1 s as before; 5 s idle + 65 s open:
holster 8.7 s after close. `ttk-controls-test` (123 groups, new D26K group
fails without the change), `ttk-input-test` pass. Awaiting the user's check.

## 2026-11-02 - D26J accepted and closed

User accepted. D26J is Done
([note 362](362-d26j-console-input-hold.md)): the console holds
input over Modernized gameplay (active frame, same epoch, no new input), so a
C crouch stays crouched and the jetpack holds its altitude, including when the
window loses focus while the console is open; mouse motion no longer moves the
view while it is open. Executable
`d28b1a8e8cbc23c2bfc4933d4e48d9d4050d12011c778956a03cd6219d5b34bf`. Framework `main.cpp` change in the runtime patch. Open: focus loss
without the console still releases gameplay (crouch/jetpack may drop), outside
D26J's scope; D26K (holster while the console is open) unchanged.

## 2026-11-02 - D26J round 2: no mouse leak, defocus keeps the hold (Needs playtest)

User playtest of D26J: the view vibrates with mouse movement while
the console is open, and defocusing the window with the console open still
stood a crouched Duke up and landed the jetpack. Causes: the presenter's late
look peeked queued mouse motion that the console then swallowed (camera leaned
and snapped back); and round 1 made focus loss end the console hold. Now the
peek is skipped while the console holds input, and focus loss/minimize during
the hold keeps it (refocus continues it, same epoch). Executable
`d28b1a8e8cbc23c2bfc4933d4e48d9d4050d12011c778956a03cd6219d5b34bf`; no framework change this round.
Evidence: real X focus moved to another window for 5 s with mouse motion, with
the console open: crouch and jetpack altitude unchanged through away, back and
close; native D26J group extended (the new peek check fails without the fix).
See [note 362](362-d26j-console-input-hold.md#round-2-user-playtest-2026-11-02).

## 2026-11-02 - D26J: the console holds input; Duke keeps crouch and jetpack (Needs playtest)

Cause confirmed ([note 362](362-d26j-console-input-hold.md)):
opening the console released capture (and released again every frame), so
gameplay frames went inactive and the Modernized owners stepped back: the C
crouch is only published in an active frame, and the jetpack owner requires
one. Reproduced on the same build by dropping capture while the console is
open: crouched Duke stood up at once, the held jetpack fell to the ground in
about 2 s. Now `ttk::input_console()` makes the console an overlay with its own
keyboard focus: over captured Modernized gameplay the frame stays active in the
same input epoch with no new input (held keys, buttons, look and queued presses
dropped; the C latch kept; mouse freed), and closing recaptures and takes
still-held keys from the device. Uncaptured/Vanilla keep the old release.
Framework `main.cpp` change exported to the runtime patch. Executable
`ddcfbd583309d54e8b5ff9355a3c3c61961152df4bc35249ce9dcd687f5c0284`.
Evidence (private slot 12 copy, real backtick console, third and first
person): crouch held 10 s with W/A/S/D/C/Space/E/1/click typed, nothing moved;
jetpack held its altitude 10 s; first input after close works; held W
released while open and acting again if still held at close; `level 1` from
the console recaptures as without it. `ttk-input-test` (new D26J group),
`ttk-controls-test` (122 groups) pass. Awaiting the user's check. D26K is
not addressed (shares the path).

## 2026-11-02 - D26H accepted and closed; D26J, D26K, D08Q11 added

User accepted. D26H is Done ([note 111](111-d26e-debug-spawn.md)).
Executable `85c3eee19a0a343e54b978e2772bd8f75df2ec3fcd0422171e517de249d45d50`. No framework
change. New backlog (not started): D26J (the console keeps crouch and jetpack
flight), D26K (no holster while the console is open; shares D26J's console
input path: opening the console releases capture and publishes inactive
gameplay frames, a hypothesis to confirm), D08Q11 (jetpack lift-off directly
from toggle-crouch). Details and acceptance tests are on the board.

## 2026-11-02 - D26H: spawned items clear of Duke's pickup reach (Needs playtest)

Cause: the original pickup loop (`0x8007fd04`) touches an item when `|dx|` and
`|dz|` are each below its bounding radius (`+0x5a`, at least 0x100). The
flamethrower's is 579, so 600 units along a diagonal view (424 per axis) was
inside it. Now `spawn` reads the new object's radius and moves it out until
its larger axis offset clears the radius + 128: along the view, else up to 40
degrees to either side. A spot needs no wall in the original segment query,
a floor within 256 below Duke's feet, and no solid placed object (dumpster) on
the way. Then `0x80095cb0` relinks the room. With no usable spot it keeps the
old 600 spot and says "(close: way ahead blocked)". Small items straight ahead
are unchanged. Executable
`85c3eee19a0a343e54b978e2772bd8f75df2ec3fcd0422171e517de249d45d50`
([note 111](111-d26e-debug-spawn.md#d26h-out-of-dukes-pickup-reach-2026-11-02)).
Evidence (private slot 12 copies, level 0 alley): before, the flamethrower and
RPG at 135/225 degrees were owned on the first frame. After, the flamethrower,
RPG and buffalo rifle at seven view angles (21 spawns) were never picked up
standing, and walking onto them picked them up. `ttk-controls-test` (122
groups), input, aim and overlay guard checks pass. No framework change; manual
updated. Awaiting the user's playtest (flamethrower).

## 2026-11-02 - D08A33 accepted and closed

User accepted. D08A33 is Done
([note 361](361-d08a33-equip-pickups.md)): EQUIP PICKUPS IF NEW
(default) / NEVER, profile schema 61, and the named weapons and ammo in the
console `spawn` list. Executable
`2fd0b986485196af4eb17d7f6cd86315579e738f0db1c337198e0a0be426831b`. No framework change. The
reported holster while in the console did not reproduce and stays open in
note 361 (no fix made); D26H and D26I were recorded during testing.

## 2026-11-02 - D08A33: EQUIP PICKUPS (Needs playtest)

OPTIONS > ADVANCED > ITEMS > EQUIP PICKUPS: IF NEW (default) draws a weapon
Duke did not own when he picks it up, through the original weapon request
(native stow/draw, ammo, HUD), and keeps the D08A9 gadget selection; NEVER
does neither. Owned weapons, ammo and `dnstuff` never switch; a pickup while
Duke is not ready waits for the number keys' gate for about two seconds.
Profile schema 61 (`equip_pickups`), `run.py --equip-pickups if-new|never`,
terminal choice E; Vanilla always never. Native controls 122 groups; live
private slot-12 runs (Gatling drawn, fire-held wait, owned ammo, NEVER,
steroids selection both ways, menu row saved). Executable
`2fd0b986485196af4eb17d7f6cd86315579e738f0db1c337198e0a0be426831b`
([note 361](361-d08a33-equip-pickups.md)). No framework change. Next: the
user's playtest.

## 2026-11-02 - D17AY accepted and closed

User accepted (the animations look smooth).
D17AY is Done
([note 360](360-d17ay-full-refresh-presentation.md)). Executable
`972de2e2f0ef2e106d04db074da26fd187a7c311d40b1f902e8ff590adb6be23`. The last two player
session logs show no failures. No framework change.

## 2026-11-02 - D17AY: full-refresh presentation audit (Needs playtest)

Draw-time host code no longer mixes 30 Hz game state with the 120/180 Hz
interpolated view in the cases found: first-person recoil, quick-kick and
door-kick legs, the crouch/swim animated hand, the FOV change entering and
leaving first person, and the push grip's position reads now advance between
game frames. Render replay supplies in-between object poses to draw hooks
(`draw_object_pose`); a new in-draw trace (`DNTTK_PRESENT_TRACE=1`,
`recomp/tools/local/present_trace.py`) measured each fix before/after at 120
and 180 Hz on private copies. Native suites pass; 60 Hz and Vanilla
unchanged. Executable
`972de2e2f0ef2e106d04db074da26fd187a7c311d40b1f902e8ff590adb6be23`.
Awaiting the user's playtest ([note 360](360-d17ay-full-refresh-presentation.md)).
No framework change.

## 2026-11-02 - D35D1 accepted and closed; D17AY recorded

User accepted.
D35D1 is Done at revision 2
([note 359](359-d35d1-first-person-push-grip.md)): in first person the hands
hold the object's face steadily through grab, push, pull and release, with
no vibration at 120/180 Hz. Executable
`6872f692f956bd70fda32c29c9fc099246cdbb3e878f0c5d7ee09489f3946bab`.
New backlog job D17AY (Todo): audit draw-time hooks that read 30 Hz tick
state against interpolated redraws. No framework change.

## 2026-11-02 - D35D1: first-person push/pull grip (Needs playtest)

In first person, grabbing, pushing and pulling an object now keeps both hands
steadily on its near face instead of showing the native turn-and-shove arms;
release lets go smoothly. Third person, push physics and Vanilla unchanged.
Native suites pass (new D35D1 group); slot-12 dumpster at 120/180 Hz and the
archived LEVEL06 symbol blocks verified on private copies. Executable
`84fa6e7fb6966343175c03307c1ef20339b2ceafb32d9a2568cde07a6cc69e77`.
Awaiting the user's playtest ([note 359](359-d35d1-first-person-push-grip.md)).

Revision 2: the arms no longer vibrate at 120/180 Hz. The grip follows the
interpolated eye instead of Duke's last-tick position, and in late redraws it
is placed through the late camera. Executable
`6872f692f956bd70fda32c29c9fc099246cdbb3e878f0c5d7ee09489f3946bab`.

## 2026-11-02 - D14H accepted and closed

User accepted. D14H is Done at
revision 2 ([note 358](358-d14h-jetpack-arm-projection.md)): empty-handed
flight arms on the fixed display projection, and in every first-person state
Duke's whole body turns with the mouse between game frames. Executable
`e20f64960237792afb450a9c0d6db47c797083e131753c226a4b238679458457`.
No framework change; the accepted framework patch is unchanged.

## 2026-11-02 - D14H: jetpack arms on the fixed display projection (Needs playtest)

Empty-handed first-person flight arms now use the fixed H=256 projection like
the flight legs and armed display arms (new `FlightArm` owner; world depth,
clipping and fade unchanged), so world FOV no longer shrinks them or exposes
the upper-arm ends. Native suites pass; slot-8 LEVEL05 flight verified at FOV
60/90/120 (60 Hz) and FOV 120 (120 Hz). Awaiting the user's playtest
([note 358](358-d14h-jetpack-arm-projection.md)).

Revision 2: in every first-person state Duke's whole body now turns with the
mouse between game frames (late redraws draw Duke through his interpolated
yaw at the late pitch; gameplay unchanged; `DNTTK_LATE_BODY=0` compares).
Executable `e20f64960237792afb450a9c0d6db47c797083e131753c226a4b238679458457`.

## 2026-11-02 - D08Q10 accepted and closed; backlog intake D08G7-D08G9, D08A32, D14H, D35D1

User accepted (2026-11-02), with closeout authorized. D08Q10 is Done at revision 10
([note 357](357-d08q10-water-jetpack.md)): J on the surface lifts like a ground
start, underwater it holds then flies freely, the surface is a one-way floor
from above, with native bubbles, held breath and surfacing sounds and no
splash on any under-water switch-off. Executable
`3afecaf4bc648e19563c25c8af30f859a68e2ab2e0474fe6af09e9f75e7bd6f4`.

New Todo jobs from the same session (initial research on the board):
D08G7 (dnkroz GOD MODE text, red flash and occasional pain sound on OFF),
D08G8 (cheats anywhere, not only on solid ground), D08G9 (dnkroz after death:
Duke gets back up, remains stay), D08A32 (a distinct ammo icon per weapon,
review artifact first), D14H (jetpack first-person arms on the FOV-independent
projection) and D35D1 (steady first-person push/pull grab, slot 12). Standing
rule: "dnkroz" always means dnkroz and dncornholio, completely identical.

## 2026-11-02 - D08Q10: jetpack from water; the surface is a floor (Needs playtest)

Modern and EDuke32: J on the water surface or underwater starts the jetpack
and Duke holds exactly where he is until Space (revision 3, matching the
EDuke32 reference video; revisions 1-2 rose automatically; revision 4 adds
swim-style breathing bubbles and a pack bubble trail under water; revision 5
keeps the air meter draining, with native drowning, while his head is under;
revision 6 lets him fly freely under water, Ctrl included, while the surface
stays a one-way floor from above; revision 7 makes a surface start lift like
a ground start and J off under water return straight to swimming; revision 8
plays the native surfacing splash and breath when he flies out of the water;
revisions 9-10 remove the splash when fuel runs out under water, including
while moving);
while flying, the water surface is a floor (Ctrl stops just above it, flight
never sinks back in); J off over water swims as before. Three native rules
blocked it (pack open refuses water, the pre-state step forces swimming, Duke's
update closes a pack under water); host code defers the swim-state start to
Duke's update entry and vetoes the last two only for host-owned flight, in the
existing grounded-water patch framework. Classic and Vanilla unchanged; no
codegen change, savestates load
([note 357](357-d08q10-water-jetpack.md)). Verified on private
copies of slot 12: surface and underwater starts, Ctrl floor, WASD over water,
J off, Modern first person 120/180 and EDuke32 third person 180, frame rate
unchanged during the rise; full native controls suite and EDuke32 suite pass.
Needs the user's playtest for feel. Executable
`3afecaf4bc648e19563c25c8af30f859a68e2ab2e0474fe6af09e9f75e7bd6f4`.

## 2026-11-02 - D23G step 5 accepted; D23G Done; new jobs D08Q10, D36H8, D20I

User accepted: the performance was strong, and the save states loaded with
no issue in Vanilla and Modernized play.
Executable
`20c7e77484093a6e7ddbdc8cdd268d50bcf34cb0b3aeefc49a335910a0c51f6e` is the
regression baseline ([note 356](356-d23g-step5-vanilla-flag-cost.md)). New
Todo jobs from the same playtest: D08Q10 (start the jetpack in water; the
surface is a floor while flying, slot 12), D36H8 (run-jump mantle arm flicker,
slot 11), D20I (live time / kills / secrets in the bottom-left corner).

## 2026-11-02 - D23G step 5: Vanilla flag cost (Needs playtest)

The D23F fast-timing flag tests cost the accurate model (always used by
Vanilla) 7-9% of the emulation thread's throughput, not the 3 points D23F
estimated. Each generated function now keeps a local copy of the flag, read at
its opening and after host calls at branch edges, so the per-instruction tests
use a register ([note 356](356-d23g-step5-vanilla-flag-cost.md)). Accurate
model: slot 9 recovers all of it, slots 1 and 10 about two thirds; fast model
(Modernized) 2-4% faster too. Vanilla 60 fields/s, 0 underruns; images,
savestates and the level sweep unchanged. Only `recomp/src/ttk/fast_timing.h`
and `.c` changed; codegen hash unchanged. Executable
`20c7e77484093a6e7ddbdc8cdd268d50bcf34cb0b3aeefc49a335910a0c51f6e`.

## 2026-11-02 - D23G step 3 closed (measured, no code change)

Step 3 (fast timing for overlay code and the interpreter,
[note 355](355-d23g-step3-overlay-interpreter.md)) has nothing measurable to
win. Level overlays run interpreted, not as compiled libraries; across all 21
selectable levels the interpreter runs at most about 140,000 instructions per
second (under 0.3% of guest work), and the one compiled library in play (the
geometry math routine) spends about 0.1 of a point of the thread in its
timing model. No code changed; executable unchanged. Closed by the user's
decision to approve the recommendation; D23G stays
open for step 5 (Vanilla flag cost).

## 2026-11-01 - D23G part 2 accepted and closed out

User accepted (much more stable).
D23G part 2 (dispatch fast path and per-call observers;
[note 354](354-d23g-dispatch-fast-path.md)) is accepted; executable
`f53b391249e45ce816b56ef1cf0cb76d7e93cccfcad2001b43faa61da53afd6e` (codegen hash `0xebce51ea`,
older savestates accepted) is the regression baseline. D23G stays open for
step 3 (overlay and interpreter timing) and step 5 (Vanilla flag cost).

## 2026-11-01 - D23G part 2: dispatch fast path (Needs playtest)

Steps 1-2 of D23G ([note 354](354-d23g-dispatch-fast-path.md)): every call
between game functions is cheaper, 188-196 -> 147-148 ns (about 23% of the
dispatch path, 2.5-3 points of the emulation thread in the slot 10 vista).
- Cached "code still original" answers (cleared by any code change; verify
  mode over 21 levels: 0 disagreements in 80.4 million hits), one check per
  call, the boundary probe only in diagnostic sessions, indexed mod hooks.
- The generated BIOS dispatcher no longer searches its table for game text.
  Codegen hash now `0xebce51ea`; game code and BIOS function bodies are
  byte-identical, so existing savestates are accepted and still load.
- Same images after loads; Vanilla 60 fields/s, 0 underruns; suites pass.
- Playtest: normal play, LOAD GAME with existing saves, a level change, a new
  save and its load. Steps 3 and 5 remain.

## 2026-11-01 - D17AQ closed

The user closed D17AQ. Its parts (B max limit, A open sky for Classic,
dormant enemies, load crackle check) are in the player build; no crackle
reported on the D17AX and D17AW builds. Done ([note 335](335-d17aq-draw-reach-report.md)).

## 2026-11-01 - D17AW accepted and closed

User accepted.
D17AW (Polymorph render thread; [note 353](353-d17aw-render-thread-report.md))
is Done. Their session log: 180.0 presents/s every minute after one short
step-down at the load, clean exit. Next candidates: cheaper worker jobs for
the slot 10 vista (about 110 fresh images/s standing there), the slow first
second after loading the vista, mist and haze as a new job.

## 2026-11-01 - D17AW: Polymorph render thread (Needs playtest)

Implemented R2 ([note 353](353-d17aw-render-thread-report.md)): Polymorph's
redraws are drawn on a host render thread with its own renderer instance and
a shared GL context; the emulation thread only queues them and presents.
- Same pictures: 1646 of 1646 sampled images exact against the old path.
- Slot 10 vista at 180: game 60 fields/s (was 41-43), 180 presents (was 155),
  but about 110 fresh images/s there: worker jobs (21-23 ms) are the next
  limit.
- 180 Hz route sweep with the governor: 162 of 180 seconds at full rate (was
  130); slot 2 holds 180 (was 99) and loads with 0 audio underruns (was 504).
- The slow first second after loading the vista remains.
- Playtest: slot 10 vista (standing and turning), slot 2 moat, a few loads,
  audio; `DNTTK_RENDER_THREAD=0` for comparison.

## 2026-11-01 - D17AW stage 1 report: render thread (awaiting decision)

Report in [note 353](353-d17aw-render-thread-report.md). In the slot 10
vista at 180 the emulation thread is saturated and half of it is the redraw
feed (5.2 ms and 79,500 GP0 words per redraw since D17AX, was 3.07 ms and
46,000), so the game runs about 42 fields/s and the governor steps to 90.
Without the feed the game needs about 72% of a thread. Recommended R2: redraw
renderer instances on their own threads (shared GL context, per-thread
renderer state, per-frame snapshot, presents on the render thread), in stages
2a/2b/3/4; possibly two instances, since one would need about 94% at 180 in
that view. Waiting for the user's choice. No code changed.

## 2026-11-01 - D17AX accepted and closed

User accepted: no slowdowns, no crackle, stable, no
flicker. D17AX (distant flicker fix: second GPU DMA aperture,
1.35 MB per frame region; [note 352](352-d17ax-jetpack-vista-report.md)) is
Done. The same build carried the uncommitted D17AQ Revision 4b crackle
check; the user reported no crackle, and it is committed with D17AX (D17AQ
status left for the user to close). Next candidates: D17AW (render thread,
the slot 10 vista still steps to 90 presents/s at 180 Hz), mist and haze as a
new, better-integrated job.

## 2026-11-01 - D17AX revised: distant flicker fix only (Needs playtest)

After the playtest the user rejected the mist and haze and did not need the
towers; the goal is no distant flicker. Both are removed from the code; their
design stays in [note 352](352-d17ax-jetpack-vista-report.md) for a later job.
- Cause: the slot 10 vista overflowed the 350 KB host region in about half the
  frames, and the distant pieces that did not fit became black holes that
  came and went while turning (shown in consecutive shots).
- Fix: a second GPU DMA aperture (2 MiB at 0x80D00000) adds 1 MiB to each
  frame region. Replay images and savestates copy only its written part;
  older saves load untouched, and the codegen hash is unchanged. 3 MiB at
  0x80C00000 stopped the BIOS at boot.
- Evidence: nothing left to the original renderer in the vista; save/load
  clean; 21-level sweep unchanged; tests pass.
- Cost: about 1 field/s at 180 Hz (within spread).

## 2026-11-01 - D17AX: towers over the walls, mist and haze outdoors (superseded: removed, see revision above)

Implemented the chosen A, B1 and B2 ([note 352](352-d17ax-jetpack-vista-report.md)):
- Polymorph now draws towers and roofs from indoor rooms seen over the walls,
  each piece with a sight test against the walls in front.
- Below the sky's mountains there is a dim mist in the level's own sky tone
  instead of black, and distant surfaces fade slightly into it (outdoors
  only).
- A second 1 MiB GPU DMA aperture gives each frame 512 KB more packet space.
  It is carried in savestates as an optional tail; the codegen hash and the
  first aperture's layout are unchanged, so existing saves load.
- Slot 10: tower and gatehouse visible, nothing left to the original
  renderer. Slot 2 and a 21-level sweep show no lost geometry. Save/load is
  clean, Vanilla is unchanged, and the native and framework tests pass.
- Cost: about 2 fields/s in the slot 10 vista at 180 Hz, so it runs at
  every second refresh there (D17AW). Playtest: slot 10 full circle at hover,
  slot 2, other outdoor levels from the jetpack.

## 2026-11-01 - D17AX report: jetpack vista (awaiting decision)

Report in [note 352](352-d17ax-jetpack-vista-report.md). Slot 10 at hover:
behind the camera and past both moat banks is authored void, since level 6
has no room beyond them. The band above the castle wall is partly geometry the
host pass never selects: the keep tower and gatehouse are in non-sky rooms
(33, 34, 38, 43-49), and the over-the-walls test only offers sky rooms. The
rest of the band is void below the black mountain silhouette of the sky
model. A new developer switch, `DNTTK_HOST_VIS_ALL` (`1`, `sky` or a room
list), provides the proof. Drawing every room exhausts the near-clip arena
and crashes the GPU stream, so any wider selection needs an arena cap.
Proposed: A (over the walls for every room, capped), then B1 backdrop to the
ground plus B2 haze; B3 skirt or B4 authored terrain optional. Waiting
for the user's choice. Tests pass (controls 119, near, input).

## 2026-11-01 - D17AX opened: whole level from the jetpack

User video `research/screencaps/Video_2026-11-01_18-52-03.mp4` (slot 10):
from jetpack height the castle interior band and everything past the moat
banks are black, so the level reads as a floating island when turning. New
job D17AX (report first): prove per region whether the geometry exists but
is not selected (developer draw-all mode) or was never authored, then fix
game-wide or propose fills. D17AQ retest: crackle slightly better; the
revised check acted in the 18:51 log.

## 2026-11-01 - D17AQ: crackle check revised (Needs playtest)

User: crackle unchanged. Their log showed the check never armed: it waited
for the audio ring to refill after a load, which a start at about 36
frames/s never does. It now arms 0.5 s after a load, sheds under a third of
the target and takes a second step if the ring keeps falling. Offscreen,
slot 10: 0 dry pulls in 3 of 4 loads; other slots clean. New job D17AW (host
render thread) for the slow first second. Note 335 revision 4b.

## 2026-11-01 - D17AQ: slot 10 load crackle (Needs playtest)

User asked to watch the audio crackle when loading slot 10. Cause: in the
jetpack vista at 180 Hz the game fell to 44-50 fields/s in the 3 s after a
load that the frame-rate governor does not judge, and the 180 ms audio ring
ran dry; the host was idle. Now a ring under half its target sheds a present
step at once (`replay_audio_low`), load window included: 0 dry pulls in slot
10, slot 2 avoids continuous crackle, other slots unchanged, Vanilla
unchanged. Playtest: load slots 10 and 2 at 180 Hz and listen; the earlier
D17AQ items (B, A in Classic, dormant enemies) remain. Note 335 revision 4.

## 2026-11-01 - D17AV accepted and closed

User accepted (fixed). D17AV is Done (note 351): in
Polymorph, overlapping coplanar faces keep one order in every view, quads
with an unevenly lit corner shade smoothly instead of breaking on a
diagonal, flat triangle pairs are joined for it, and repeated-corner quads
no longer show from behind. Classic frozen; Vanilla unchanged. No next job
selected.

## 2026-11-01 - D17AV second pass: shading break removed (Needs playtest)

User: still there, less flickery. The remaining triangle was a shading break:
a lit corner on a quad the GPU shades as two triangles (as the original
does). The panels' extra faces are exact duplicates of the quad's texture map, and the left panel showed a back-side
triangle from the front. Polymorph now shades such quads smoothly, joins flat
triangle pairs into them, keeps the whole face over duplicates and culls
repeated-corner quads by their own winding (note 351). Developer switch
`DNTTK_SMOOTH_QUADS=0`, console `smoothquads`. Playtest: slot 8 again.

## 2026-11-01 - D17AV: flickering wall triangles (Needs playtest)

Slot 8's corridor wall panels are several faces in one place (quads and
triangles with different textures). Polymorph ranks such faces with a small
depth step; a triangle stored as a quad with a repeated corner was never
ranked (stripes on the left wall), counted ranks could tie, and ties in the
original's farthest-corner order swapped with the view (the right wall's
triangle came and went). All three fixed in `near_clip.cpp` (note 351); each
panel now keeps one winner in every traced frame. Same pattern found by a
static sweep on levels 1, 2, 3, 5, 6, 7, 8, 9, 11 and 25, covered by the same
rules. Playtest: slot 8, look left and right.

## 2026-11-01 - D19U2 accepted and closed

User accepted after the cross size fix.
D19U2 is Done (note 350): in Borderless the native icons draw without their
black squares, the cross and Bio Mask at exactly the Full size (copies keep
the original's 16:15 texture stretch at column 1020). Full, Hidden and Vanilla
unchanged. No next job selected.

## 2026-11-01 - D19U2: Borderless icons without black squares

The black squares were the icons' own opaque-black backgrounds. In Borderless
the cross, armor, jetpack, Bio Mask, goggles and counter now draw from keyed
copies made each frame from live VRAM (edge black made transparent, black
inside an icon kept), loaded just before the status bar. Full, Hidden and
Vanilla unchanged. Offscreen 60/120 Hz checks and the native controls suite
pass (note 350). Playtest: `-` once from Full, with jetpack/goggles/Bio Mask.

## 2026-11-01 - D17AU reported, then canceled

Report (note 349): the remaining blood shimmer is decal corners drawn at the
game's rounded screen positions (developer switch `DNTTK_DECAL_EXACT=1`
removes a third to a half of it), the canal's authored translucent water
over the slot-12 pool (same in Vanilla), and aliased speckle edges. User,
after playing, shelved it: the game already looks better than ever. D17AU is
Canceled; no stage built; switches stay off by default. New developer
switch `DNTTK_LATE_TEST_YAW_FILE` turns redraws along a fixed path for
repeatable render measurements.

## 2026-11-01 - D17AT accepted and closed; D17AU queued

User accepted; slot 7 clean, a very
slight shimmer left in slots 11 and 12 (the user judged it the best yet and
better than the base game). D17AT is Done (note 348): blood pools are host
decals (exact placement, one slot, depth pass), wide-view culls bypassed,
Polymorph rooms honored, water tested but not written. New job D17AU: no
shimmer at all, reference clip `Video_2026-11-01_14-22-44.mp4`. Not started.

## 2026-11-01 - D17AT12: blood blobs keep one order while panning (Needs playtest)

User clip `Video_2026-11-01_13-27-51.mp4` (slot 11): blobs swap which is on
top while panning. Blobs crossed sort-slot boundaries as the eye moved; all
blood decals now share one slot, so the order among them never changes.
Playtest slots 7, 11, 12 at 180 Hz, slow pans over the pools. Note 348.

## 2026-11-01 - D17AT11: blood planes no longer jitter (Needs playtest)

User clip `Video_2026-11-01_12-57-03.mp4`: much more stable, nothing
disappears, minimal glitching left where splats meet surfaces. The game
truncates each blood model's translation to whole units, so every blob's
plane moved by up to a unit as the camera moved; the host now places blood
models with the exact translation (residual about 0.05 units). Playtest slot 7
at 180 Hz, especially the wall-floor corners. Note 348.

## 2026-11-01 - D17AT10: no more blood dropouts while turning (Needs playtest)

User clip `Video_2026-11-01_12-31-22.mp4`: edges fixed, but harsh flicker
while turning. Wall splats sitting slightly inside their wall vanished for
single images once D17AT9 changed the draw order; the decal depth pass now
writes 4 units up instead of 2, so the order no longer matters. Offscreen: no
dropouts in 15 fast-turn runs at 180 Hz. Playtest slot 7 at 180 Hz, fast and
slow turns. Note 348.

## 2026-11-01 - D17AT7-9: blood at the view edges and the last shimmer (Needs playtest)

From the user's clip (`research/screencaps/bloody.mp4`, slot 7): blood at
the screen edges was dropped by two game culls sized for the 4:3 view (side
cull, and the facing test's oversize limit); both bypassed for live blood
models, with the host clipping and testing facing itself. The remaining
shimmer was overlapping blobs swapping order while turning (the game sorts by
view depth); decals now sort by straight-line distance. Playtest slot 7 at
180 Hz turning to the edges and panning over overlaps; slots 11 and 12.
Note 348.

## 2026-11-01 - D17AT6: blood no longer vanishes at the sides of the view (Needs playtest)

User report on D17AT5: blood disappears in the peripheral view when looking
left and right. Cause: the blood-object draw (`0x800a2690`) only draws objects
whose room is in the game's portal-walk bitset, while Polymorph shows rooms
that walk does not list. A new entry hook sets the room bit for that object's
test only when the host showed the room (cleared right after). Decal depth
offsets made robust (scaled depth). Playtest slot 7 (closer save), 11, 12 at
180 Hz, turning left and right. Note 348.

## 2026-11-01 - D17AT5: no shimmer where blood blobs overlap (Needs playtest)

User report after the first D17AT build: shimmer only where blood blobs
overlap. Cause: blobs of a pool z-fought (each model's rounded transform moves
its plane by fractions of a unit as the camera moves). Flat small models are
now drawn as decals: a depth-only pass 2 units up and a test-only color pass
6 units up, keeping the game's own order among blobs. New framework mode
`psx_mod_gpu_host_vertex_depth_only` (patch exported). Playtest slot 7 (the
closer save), 11 and 12 at 180 Hz. Note 348.

## 2026-11-01 - D17AT: blood pools and shells stable on their surfaces (Needs playtest)

Approved design implemented (note 348). Blood pools are small flat meshes
(renderer `0x8002e02c`, not the sprite queue the report named): the host now
draws every face with true depth and the prop contact allowance, and keeps
faces under Duke's feet. Water tests depth but no longer writes it, so things
the game paints after the water (the slot-12 shell boxes) stay whole. New
framework call `psx_mod_gpu_host_vertex_test_only` (patch exported). Visible
change: the slot-11 pool now ends at the edge of a 128-unit step it used to
paint over intermittently. Playtest: slots 12, 11 and 7 at 180 Hz; walk over
the pools; water views. Compare switches: `DNTTK_MODEL_DEPTH=0`,
`DNTTK_WATER_WRITE=1`.

## 2026-11-01 - D17AT report: decals and shells on surfaces (awaiting decision)

Reproduced all three. Blood is the game's decal queue (`0x8009b1c0`),
never owned by the host: painter-only packets over host floors with depth,
cut by floor polygons the original sorts nearer (same cut with the game's
own packets). Slot-12 shell boxes sit up to 140 units under the canal water,
which writes depth (D17AN) on its animated opaque texels. Proposed: host
decals with plane depth and a contact allowance; water depth-tested but not
written (small framework mode). No code changed.
[Note 348](348-d17at-decal-stability-report.md).

## 2026-11-01 - D17AS closed: moat triangle is original level design

Reproduced the slot-2 moat triangle and underwater wedge from the clip's
route. Both are one lone triangle in the level's room data (face `0x8018dd5c`,
mesh `0x8018dad0`), present in every renderer path including the game's own
packets; it hangs from the water surface across the open channel at a room
boundary and connects to nothing. User's theory confirmed; same class as
D17AO. User decision: option 1, leave as authored; job Done, no fix planned.
No code changed. [Note 347](347-d17as-moat-stray-triangle.md).

## 2026-11-01 - D14G accepted and closed

User accepted. D14G is Done (note 346):
holstered first-person swimming arms use the D36H5 contact rig. No
post-acceptance code change. No next job selected.

## 2026-11-01 - D14G: holstered swimming arms use the contact rig (Needs playtest)

First-person swimming with the weapon holstered now draws connected arms:
the same D36H5 contact-arm rig used for climbing and interactions (native
hands, shoulders anchored to the eye). Before, the surface stroke showed
loose hands/cuffs. A drawn weapon keeps its display arms; Vanilla and third
person unchanged. Playtest: swim holstered on the surface and underwater,
look down, try FOV 120, left click to draw and holster again. Note 346.

## 2026-11-01 - D08O5 accepted and closed; D14G queued

User confirmed it works. D08O5 is Done (note 345).
New backlog job D14G: in first-person swimming with the weapon holstered the
arms look disembodied. Intake research reproduced loose forearms/hands
during surface strokes; lead: the D36H4 unarmed Body rule excludes the
Swimming action. Not started.

## 2026-11-01 - D08O5: left click draws a holstered weapon while swimming (Needs playtest)

Modernized: on the surface and underwater, holstered left click draws the
weapon (the original water weapon request, so strokes keep going) and held
fire then shoots; a quick click only draws; a weapon the water refuses takes
the game's water substitute. Unarmed Cross stays off while stowed, so fire
never climbs out (E does). Vanilla unchanged. Playtest: swim holstered, hold
or click left mouse underwater, on the surface and while swimming, in both
views; at a ledge E still climbs out. Note 345.

## 2026-11-01 - D17AR4 accepted and closed

User tested the slot-8 castle jump in both renderers and accepted it with
closeout. Classic keeps the portal patches; Polymorph
covers them (note 344). D17AR (host-owned visibility) is complete. Their
slot 8 now holds the D17Y castle copy; the push/pull save they had there is
backed up under `recomp/saves/backups/slot08-pushpull-20261101/`.

## 2026-11-01 - D17AR4: portal patches kept for Classic, D17Y in Polymorph (Needs playtest)

User decision: the D17P margin, D17Y open upper edge and D17AQ open-sky list
stay as Classic's rules; Polymorph must not depend on them. Polymorph's
over-the-walls selection no longer reads `DNTTK_OPEN_SKY`, and the host
portal walk now applies the D17Y rule itself (shared `upper_edge_open`):
before, third person in the slot-8 castle jump showed sky in place of the
tower tops in Polymorph. Developer audit `DNTTK_HOST_VIS_AUDIT=1`. Playtest:
slot 8, third person, jump facing the castle towers (both renderers); slot 10
jetpack and the subway as before. Note 344.

## 2026-11-01 - D17AR6 accepted and closed

User accepted. The Polymorph / Classic choice (OPTIONS >
DISPLAY > RENDERER, `--world-renderer`, note 343) is committed. Next renderer
step: D17AR4 (retire superseded portal patches).

## 2026-10-31 - D17AR6: Polymorph / Classic renderer choice (Needs playtest)

OPTIONS > DISPLAY > RENDERER offers POLYMORPH (default) and CLASSIC, applied
on the next launch; launcher `--world-renderer polymorph|classic`. Classic
turns off unified geometry, host world visibility and redraw-only frames and
keeps the near path, which first person and widescreen need (with it off,
first-person arms and close walls broke). Vanilla is unchanged (always
Classic). ADVANCED's OpenGL / software row is now BACKEND. Playtest: switch
to CLASSIC, relaunch, compare first and third person and a heavy 180 Hz view;
switch back. Note 343.

## 2026-10-31 - D17AR5 accepted and closed

User accepted. The cheaper Polymorph
redraw feed (note 342) is committed. Next renderer steps: D17AR6 (Classic /
Polymorph in OPTIONS), D17AR4 (retire superseded portal patches).

## 2026-10-31 - D17AR5: cheaper Polymorph redraw feed

Each redraw now costs the main thread 24% less (4.0 -> 3.07 ms in slot 10's
jetpack vista at 180 Hz): whole-command GP0 feed, per-feed answers for
display info and the widescreen classifiers, 56-byte textured vertices, the
census ring on live frames only, and the CPU VRAM array saved only when a
redraw writes it. All exact. Unshed, the vista went from 43.5 to 59.1 game
frames/s; with the default governor it held 180 in two long holds and in 4 of
5 governed routes (margin about 1-3 frames/s over the 57 line). Route sweep:
120 Hz full everywhere; 180 Hz 111 of 120 (part 4: 92 the same evening).
Playtest: normal launch on the 180 Hz display, stand and turn in slot 10's
vista, slot 2, a savestate load in a heavy view. Note 342.

## 2026-10-31 - D17AR3 part 4 accepted; D17AR3 closed

User accepted. AUTO at the display's full
refresh (up to 240), even step-down in heavy views, unjudged savestate loads
and lighter-view probes are committed. D17AR3 is Accepted. Next renderer
steps: D17AR5 (cheaper Polymorph redraw feed so slot 10's vista holds 180 Hz),
D17AR6 (Classic / Polymorph in OPTIONS), D17AR4 (retire superseded portal
patches).

## 2026-10-31 - D17AR3 part 4: Polymorph, AUTO at the display's full refresh

Part 3 committed and pushed (`49085e8`). The user named our renderer
**Polymorph** and gave AUTO to the agent, asking for the best compatibility
across the widest range of monitors. Their 180 Hz display had AUTO at 90. AUTO now
uses every refresh up to 240 Hz (even fraction above), and the governor steps
evenly to every 2nd/3rd refresh in heavy scenes; savestate loads are not
judged for 3 s; retries of the faster rate wait until redraws are clearly
cheaper or 30 clean seconds. Offscreen: 144/165 full everywhere except slot
10's jetpack vista standing; 180 the same (vista steps to 90); 240 full in 7
of 10 slots. The vista's limit is the main-thread redraw feed (46%, note 341
profile): new D17AR5. New D17AR6: Classic / Polymorph choice in OPTIONS.
Playtest: normal launch on the 180 Hz display (AUTO), slots 2 and 10, turning
toward and away from heavy views, savestate loads. Note 341.

## 2026-10-31 - D17AR3 part 3 accepted; playtest backlog added

User accepted the default switch, level 28, the sweep and revision 2 (club
and muzzle-flash fixes). Committed. New jobs from the playtest: D19U2 (Borderless HUD
black squares), D17AT (ground decals and small props flickering, slots 12,
11, 7), D08J6 (firing while climbing, research first), D36M (first-person
power-up looks); D08O5 (draw while swimming) re-requested. D17AR3 continues
with pushing the renderer further and naming it.

## 2026-10-31 - D17AR3 part 3 revision 2: club crash and stuck flash light fixed (Needs playtest)

From the user's playtest. Slot 4 club (garbled screen, slowdown, GP0 halt):
a D17AR2 regression in the host packet arena, independent of the switches. In
the club three passes a frame each started a new region of two, so the frame
overwrote its own packets. Now one region per displayed frame (chosen at the
first reset after a flip). Club at 120 Hz scale 4: full rate, drawn
correctly. Muzzle-flash light stuck on the ground (slot 12): redraw-only live
frames skipped the renderer's vertex light-mark clear; they now apply it.
Canary, level sweep, 120 Hz routes and the native test are clean. No machine
contention in the playtest window. Note 340.

## 2026-10-30 - D17AR3 part 3: host visibility on by default, level 28 (Needs playtest)

Host world visibility is now on by default in Modernized (no environment
needed; `DNTTK_HOST_VISIBILITY=0` is the developer off switch). Level 28 never
engaged because its own room limit (69511) is past 0xffff and the
draw-distance check refused it; it is now accepted, and level 28 draws through
the host pass. Regression sweep: 525 matched views (21 levels, FOV 60/90/120,
4:3 and 16:9, first and third person) engaged with no refusals or missing
geometry; 10 fixture slots x still/turn/walk at 120 Hz scale 4 at full rate
in every second (as with host off), 60 Hz clean, Vanilla untouched. Needs
the user's playtest at their settings. Note 340.

## 2026-10-30 - D17AR3 part 2 accepted

User playtest of redraw-only live frames: very smooth.
Committed. Next session: D17AR3 continues with the host visibility default
switch, level 28 and the full regression sweep (note 339 "Remaining"), then
pushing the renderer further and naming it.

## 2026-10-30 - D17AR3 part 2: redraw-only live frames (Needs playtest)

At 120 Hz the emulation thread no longer draws the live gameplay frame nobody
sees (host world emission and GPU primitives skipped; the presenter keeps the
screen instead of showing it; thumbnails from the last redraw). Same build
off/on, host visibility on, seconds at full rate of 24: slot 10 standing at the
loaded view 1 to 24, slot 2 turning 11 to 24, all four routes 24. Canary over
all fixture slots, pause, thumbnails and loads clean. Needs the user's
playtest, especially pause/resume, inventory and level changes. Note 339.

## 2026-10-30 - D17AR3 part 1 accepted; part 2 (redraw-only live frames) next

User playtest: it felt good, especially on the very heavy save state
in slot 2, now smooth. Committed. Next session: D17AR3
part 2, redraw-only live frames (note 338), approved by the user. The user is
choosing a name for our renderer: the in-game renderer choice will be Classic
and ours (EDuke32's are classic, Polymost and Polymer).

## 2026-10-30 - D17AR3 part 1: host visibility performance at 120 Hz (Needs decision)

At slot 10 most 120 Hz redraws were silently dropped (record overflow), so the
screen repeated 30 fps images. Fixed, plus a direct precise-vertex table and a
per-mesh coplanar cache. Same-conditions turning runs with host visibility:
full-rate seconds 10 to 21 (slot 10) and 3 to 21 (slot 2) of 24. The heaviest
standing views still drop to every second refresh; an experiment skipping the
live frame's drawing (every 120 Hz present is a redraw) reached full rate
there. Note 338.

## 2026-10-30 - D17AR2 accepted on visuals; performance next (D17AR3)

User playtest of revision 3: visually right, with nothing popping in
and out of existence any more, but performance needed much more work to
be smooth. D17AR2 accepted (not yet committed); D17AR3 next with
smoothness first, level 28, and the launch environment check. Note 337.

## 2026-10-30 - D17AR2 revision 3: switch reaches redraw workers (Needs playtest)

User playtest of revision 2 saw no difference: at 120 Hz the redraw workers
never received `hostvis on`. The switch now travels with each redraw job. See
note 337.

## 2026-10-30 - D17AR2 revision 2: distant pieces drawn, larger frame budget (Needs playtest)

User review: far-end holes in slot 2 and pop-in at slot 10 remained. Cause:
the frame budget sent 24-37% of host-selected pieces back to the original
renderer, which drew them black. Host pieces now draw nearest first with a
measured props/actors reserve, and the host packet arena is two 256 KB regions
(about 350 KB a frame; same allocation, savestates keep loading). Zero pieces
handed back at both fixtures; the moat's far end is filled. See note 337.

## 2026-10-30 - D17AR2 host visibility behind a developer switch (Needs review)

Host world pass implemented behind `DNTTK_HOST_VISIBILITY=1` (default off,
player build unchanged; console `hostvis on|off`). Five proofs and the
21-level matched-view sweep in [note 337](337-d17ar2-host-visibility.md):
host drawing matches the game's walk within noise and fills the slot-10
jetpack pop-in. Costs about 4-5% game frames/s at 120 Hz in the moat views;
level 28 never engages (draw-distance refusal). Next: D17AR3 after review.

## 2026-10-30 - D17AR1 approved; closeout commit

User approved the D17AR design (note 336) and asked to commit and push, then
start D17AR2 in a fresh session. D17AQ remains Needs playtest (B max limit,
A open sky with revision-3 performance fixes, dormant enemies). D17AS (water
triangle) deferred. Next: D17AR2, host world cache and pass behind
`DNTTK_HOST_VISIBILITY=1`, starting with the five proofs in note 336.

## 2026-10-30 - D17AR (host-owned visibility) selected; D17AR1 report Needs review

User chose option C. New jobs D17AR (parent, AR1-AR4) and D17AS (slot-2
water triangle, `research/screencaps/triangle.mp4`, not yet reproduced).
D17AR1 report: [note 336](336-d17ar1-host-visibility-design.md). D17AQ stays
Needs playtest. No code changed for D17AR.

## 2026-10-30 - D17AQ revision 3: slot 10 slowdown (Needs playtest)

The slow slot was 10 (jetpack). Open sky slowed the game there to 23.6 game
frames/s; now 28.1 (30.1 without the feature), slot 2 unchanged at 30.1
([note 335](335-d17aq-draw-reach-report.md)). Launch:
`python3 recomp/tools/local/run.py`.

## 2026-10-30 - D17AQ revision 2: dormant enemies (Needs playtest)

C1 (enemies spawned and active out to the extended range) changed the game's
flow and was withdrawn. Enemies now appear out to the extended range but stay
dormant until Duke is within the original range or hurts them; the cap and
nearby spawning are the original's ([note 335](335-d17aq-draw-reach-report.md)).
Slot 12's slow load did not reproduce (about 21 ms here); awaiting the user's
steps. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-30 - D17AQ B/A/C1 implemented (Needs playtest)

Extended draw distance now reaches the 65535 maximum, draws outdoor areas
seen over the walls from the jetpack, and places enemies out to that range
([note 335](335-d17aq-draw-reach-report.md)). Tests and a 12-slot sweep pass;
slot 10 hover costs 30 to 22 game frames/s (presents 120). New hook
`0x80099164`. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-30 - D17AQ report Needs review

Draw-reach report delivered ([note 335](335-d17aq-draw-reach-report.md)):
slot 10 pop-in is the original portal visibility seen from above the moat
walls (Vanilla same), slot 2's black moat end is past the Extended limit, and
enemies spawn at the original 25552 radius. Proposed fixes A/B/C await the
user's choice. No player code changed. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-30 - Closeout: D23G part 1, D08T11, D08T12, D08T13

User authorized closeout. D08T11 (pushed objects stay grabbable), D08T12
(squeezed crawl-out) and D08T13 (every collision box stops pushes) are Done;
D23G part 1 (renderer feed) is accepted and committed, D23G stays In progress
for the dispatch path, observers, overlay/interpreter timing and Vanilla cost.
Committed and pushed as MusicMonsterMod. No next job selected.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-30 - D08T13 accepted

User confirmed the fix. Accepted and awaiting
closeout authorization: D23G part 1 (notes 331), D08T11 (332), D08T12 (333),
D08T13 (334). D23G stays open for steps 1-3 and 5. Backlog: D17AQ (draw reach,
moat far end, enemy activation distance).

## 2026-10-30 - D08T12 accepted; D08T13 bars collision Needs playtest

User confirmed the slot 9 crawl-out (D08T12 accepted). New D08T13: the slot 8
block and Duke passed through metal bars because the manual push test read
only box 0 of each object; the bars are box 2 of a three-box frame. Every box
is now checked game-wide, with a back-out rule for blocks already inside
([note 334](334-d08t13-multibox-push-collision.md)). Accepted, not yet closed:
D23G part 1, D08T11, D08T12. Commit/push not yet authorized.

## 2026-10-30 - Playtest: D23G part 1 and D08T11 accepted; D08T12 Needs playtest

User: slot 2 very smooth, the best it has been; slot 8 block
pushes and pulls. Both accepted; commit/push not yet authorized. D08T12: the
user's slot-9 soft lock (kneeling on the block top under the recess ceiling)
is fixed game-wide - a crouch walk that starts squeezed below the crouch hull
may crawl through equal or roomier headroom ([note 333](333-d08t12-squeezed-crawl.md)).
D17AQ now also covers the slot 2 moat's black far end and enemies appearing
only up close. D23G steps 1-3 and 5 remain.

## 2026-10-30 - D08T11 game-wide pushed-object mobility (Needs playtest)

Pushed objects stay grabbable wherever they end up: a pushable object away
from its authored placement (level placement rows) may be grabbed along the
moved axis on any floor; fixed scenery never moves and stays fixed
([note 332](332-d08t11-displaced-pushables.md)). Slot 8 block grabs, pulls
out of its recess, pushes back and regrabs on a private copy; controls suite
passes. D08T12 soft lock did not reproduce on three routes; ask the user for a
save made while stuck. D23G part 1 also Needs playtest (entry below).

## 2026-10-30 - D23G part 1 (renderer feed) Needs playtest

User slot 2 lake slowdown traced to textured-batch splitting between
depth-tested ground and translucent water (over 1000 batches a frame); fixed
by depth runs inside one batch plus four smaller renderer savings
([note 331](331-d23g-renderer-feed.md)). 120 Hz busy scenes hold 120 again
(slots 9/10 of the D23F set); slot 2 water hitches are gone, about 110
presents/s overall; the view right after loading slot 2 still drops to every
second refresh for about 5 s. New backlog: D17AQ (slot 10 jetpack pop-in,
report first), D08T11 (slot 8 stuck block, game-wide push/pull rule),
D08T12 (crouch soft lock at that block). Next: user playtest of slot 2 and
general play; D08T11/T12 investigation.

## 2026-10-30 - D23G selected; re-profile done (In progress)

Re-profiled the current build with the D23F harness (local
`recomp/analysis/d23g-20261030/`). At 150% and 120 Hz the busy scenes now drop
presents: slot 9 110/s, slot 10 about 107/s with reduced-present events
(D23F: 120 in both). Slot 10 at FOV 60 holds 120, so the D14F 90 default tips
it over. At 120 Hz the GL feed (driver about 18% plus callers) is the largest
cost; dispatch about 9% (about 15% at 60 Hz). No code change yet. Proposed
order and evidence are in the D23G work log. Next: GL feed/redraw cost first,
then the dispatch fast path.

## 2026-10-30 - D18C closed (crackle no longer occurs)

User confirmed repeated play of the construction-sign scene with no audio
issues for a long time; D18C is Done with no action required and no cause
isolated. Reopen if the crackle returns. Documentation only; no build or game
run. No next job selected.

## 2026-10-30 - D29 canceled (covered by the mission inventory)

User decision: D29 (progression items and objectives legibility) is
Canceled. The D08A5/D08A18/D08A19 mission inventory already shows every
mission item a level needs, found/total, FOUND / NOT FOUND YET / USED and use
at the lock; the Level 2 papers are combo pieces, not codes. D22H no longer
references D29. Documentation only; no build or game run. No next job selected.

## 2026-10-30 - D22E accepted and closed

User accepted note 330 and the D22E-D22O job list; D22E is Done. D22 stays
Todo as the parent. No next job selected.

## 2026-10-30 - D22 split; D22E campaign matrix Needs review

D22 is a parent tracker; its sub-jobs are D22E-D22O. The D22E baseline matrix
is [note 330](330-d22e-campaign-matrix.md). It covers indices 0-3, 5-12 and
27-29 plus the ending, with an evidence label in every cell. Biggest gaps: no
natural exits beyond level 0, no boss evidence, and the campaign order waits
on D26D. Documentation only. Next: the user reviews note 330, then picks a
D22 sub-job (D26D first is recommended for D22F/D22O).

## 2026-10-30 - D35N1/D35N2 accepted and closed

User confirmed both mirrors working and authorized closeout. Mirror
reach (note 329) and the board cleanup committed and pushed as MusicMonsterMod.
No open Needs playtest items. No next job selected.

## 2026-10-30 - D35N1/D35N2 mirror reach Needs playtest; board cleaned up

E at a mirror behind a counter (slot 6) or dresser (Old West) now plays the
native mirror pose and line in Modernized: the use finder's first ray is aimed
through a mirror's center up to 896 units (note 329). Uncommitted:
`recomp/src/ttk/apartment_interaction.inc`, `modern_controls.cpp`,
`recomp/tests/local/modern_controls_native.cpp`, `GAME_MANUAL.md`, docs.
Harness `recomp/analysis/d35n1/` (`verify.py SLOT TAG`, `CARDS=cards-s6`
slot index 5, `cards-s8` index 7). Playtest: E at both mirrors, twice; hear the
line. The 35 Accepted table rows are closed as Done, and D17Z's stale
Needs-playtest detail is corrected (user, 2026-10-30).

## 2026-10-30 - D38A re-recorded saloon piano accepted and closed

The user's MIDI-keyboard re-recording (`research/music/pianobag-final.mp4`)
replaces `piano.wav` after a quality pass: mono, rumble/mud cleanup,
presence lift, gentle compression, short saloon room, trimmed lead, rung-out
tail fade, loudness matched to the accepted D38 level. Build and audio suite
pass; private slot-9 saloon check plays once, no restart, no clipping.
User accepted it in play; committed and pushed as MusicMonsterMod.

## 2026-10-30 - Renderer playtest backlog cleared

D20H, D17AG, D17AI, D17AK Done on the user's playtest. No open Needs
playtest items from the D17AM/D17AN batches; D17AO stays Deferred.

## 2026-10-30 - Batch closed and pushed

D14F, D17AN, D17AP, D19AC Done; D17AO Deferred (authored gap). Next
playtests: D20H (slot 5 repeated loads), D17AG (slot 6 paneling pan),
D17AI (slot 12 cube wall), D17AK (FOV sweep). The `recomp/psxrecomp`
submodule's local edits predate this batch and are already in the exported
patch; no framework edits here.

## 2026-10-30 - D19AC Needs playtest; D17AN batch confirmed by the user

User confirmed D14F, D17AN, D17AP; D17AO accepted as authored geometry and
paused until after D19AC. D19AC: OPTIONS crash fixed in `game_menu.cpp`
(guard on the wheel slider check); repro `recomp/analysis/d19ac/repro.py`.
Uncommitted: the D17AN batch files plus `game_menu.cpp`,
`recomp/tests/local/test_pc_input.py`, notes 327-328. Closeout of D14F,
D17AN, D17AP, D17AO waits for the user's instruction. Note 328.

## 2026-10-30 - D17AN/AP Needs playtest, D17AO blocked on a decision

Uncommitted: `recomp/src/ttk/water_clip.inc`, `recomp/src/ttk/near_clip.cpp`,
`recomp/tests/local/near_clip_native.cpp`, docs. Playtest: slot 12 bridge
(water must stay under the deck), slot 9 grave soil pan, D14F slider, plus
D20H, D17AG, D17AI, D17AK. D17AO: ask the user whether to patch the slot 11
ceiling gap (authored; note 327 has the mesh/vertex evidence). Frozen
executables `build-local/*.an-head`, `*.an-cand2`; harness
`recomp/analysis/d17an/`. Use the clean `d08-camera-final` LEVEL00 fixture
for `ttk-controls-test`. Note 327.

## 2026-10-29 - D17AM closed; next renderer follow-ups

User playtest positive; D17AM3/AM4, D17AF and D17AH Done. New Todo jobs:
D17AN (slot 12 water through bridge deck), D17AO (slot 11 ceiling hole showing
sky), D17AP (slot 9 grave soil flashing, read D17X), D35N2 (slot 8 mirror line,
with D35N1). Private copies of the new saves:
`recomp/analysis/d17am3/playtest-fixture`. D20H, D17AI, D17AK still need a check.

## 2026-10-29 - D17AM3/AM4 (history)

Unified geometry is the Modernized default (`DNTTK_UNIFIED_GEOMETRY=0` is the
developer fallback). Removed: platform/compact/pickup/top/ladder depth, the
D17AA rule, conservative/non-precise modes, `DNTTK_NEAR_TAKEOVER`,
`DNTTK_UNIFIED_OWNERS`. New: far meshes (nearest vertex >= 4096) leave 48 KB
for nearer ones (`DNTTK_UNIFIED_FAR_RESERVE_KB`, `measure.near_fallbacks`);
D20H fix (`region_after_load` at every hook: the rest of a loaded frame goes
to the next host region); D17AF fix (water near-flag clearing at 0x800b4d2c,
skipped tiles depth-tested 32 units back; `near.water` counters). Run
`ttk-near-test` unset and with `=0`, Corrected and Original. Sweep harness:
`recomp/analysis/d17am3/` (frozen executables `build-local/*.am3-head`,
`*.am3-cand2`; `run_exe.py` launches them). Needs the user's playtest of
D17AM3/AM4 and D17AF/AH/AI/AK, D20H. No commit or push. Note 326.

## 2026-10-29 - D17AM2 closed; next D17AM3

D17AM2 (unified geometry behind `DNTTK_UNIFIED_GEOMETRY=1`, note 325) and
D19AA (Tab fast-forward removed) are Done and committed. User playtest: stable;
slot 12 panel fixed by world coplanar ranking. Next: D17AM3 - sweep the private
fixtures (D17AK set, D17AL slots, `recomp/analysis/d17am2-play/fixture`) and
level-select levels with `recomp/analysis/d17am1/measure.py` (MODE base/unified,
SLOT, FOV, RATE, VIEW, WIDE=off for 4:3, MASK, LOOK, WALK, STATIC_ONLY, CARDS),
make unified the Modernized default, then remove superseded special cases.
Then D17AM4 (D17AF water with the new slot 10 save, D17AH, D17AI, D17AK, D20H).
Run `ttk-near-test` with and without the switch after every change.

## 2026-10-29 - D17AM2 unified geometry candidate (Needs playtest)

D17AM1 approved as recommended. D17AM2 implemented in `near_clip.cpp` behind
`DNTTK_UNIFIED_GEOMETRY=1` (note 325). Also for both renderers: wide-FOV guard
band fix (FOV 120 margins). Contracts: run `ttk-near-test` both with and
without the switch. Debug JSON `near.measure` carries demand, downgrades and
fallbacks by owner. Next: user playtest with the switch, then D17AM3.

## 2026-10-29 - D17AM1 report awaiting review

Inventory, unified rule set and full-takeover cost are in note 324. Developer
measurement switch `DNTTK_NEAR_TAKEOVER=all` / `DNTTK_NEAR_MEASURE=1` added to
`near_clip.cpp` (default off). Canal and Western street exceed one 128 KB host
region under full takeover; the GPU DMA aperture is full, so D17AM2's budget
plan (one packet per quad, Bio Mask arena into host regions) needs approval
first, with the four listed decisions. Probe: `recomp/analysis/d17am1/measure.py`.

## 2026-10-29 - D17AL closed; next D17AM1

User accepted D17AL (note 323) and authorized commit/push. Scene-depth prop
packets use the same contact allowance as host prop pieces via
`prop_contact_shift` in `near_clip.cpp`; developer switch
`DNTTK_SCENE_PROP_CONTACT=0`. Next on the renderer plan: D17AM1 (report
first). Known pre-existing test issue: `ttk-near-test` with
`DNTTK_TEXTURE_PRECISION=corrected` fails at the D17Z contract (line 252),
also at the previous commit. Resume with `/continue-duke-recomp D17AM1`.

## 2026-10-29 - Next: D17AL, then the unified geometry path (D17AM)

User confirmed the D17AE slot-11 fix in play and authorized commit/push of
the day's work. The agreed renderer plan is on the job board, in order:

1. D17AL - payphone regression from D17AE scene depth (user slot 12): give
   scene-depth prop packets the same contact rules as host prop pieces.
2. D17AM1 - inventory every handover threshold/special case and design one
   rule set; measure full-takeover cost. Report for approval first.
3. D17AM2 - implement behind a developer switch.
4. D17AM3 - full regression sweep, then make it the Modernized default.
5. D17AM4 - re-triage D17AF/AH/AI/AK and D20H against it.

D17AG is fixed by the same change and awaits a user pan playtest. Other
selected batch jobs (D14F, D17AF, D17AH, D17AI, D17AK, D20H) remain in
progress as recorded; their current code was committed as work in progress.
Resume with `/continue-duke-recomp D17AL`.

## 2026-10-29 - D17AE/D17AG scene depth (D17AE user-confirmed)

User clarified the slot-11 fault: the outdoor sign post shows through the
door header. GP0 and primitive traces show the header (world mesh
`0x8018e1d4`, farthest-corner slot 105) painted before the post (prop mesh
`0x8012fc6c`, average slot ~103): native painter order, independent of near
clipping. Added scene depth in `near_clip.cpp` (`DNTTK_SCENE_DEPTH`) and a
replay-recorder precedence fix in the framework (`render_replay.c`, patch
exported and verified). Reverted the earlier world backface-cull removal
(retail `0x80011020` does NCLIP); kept the FOV-independent guard band.
The same change fixes the D17AG canopy holes. Evidence, routes and limits in
[note 322](322-d17ae-ceiling-investigation.md). No commit/push.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-29 - FOV batch progress: D17AF water clip implemented

D17AF implementation complete; contract tests pass. `water_clip.inc` hooks the
native water FT4 builder at `0x8002bc18` (RA `0x8002fbb4`). Reconstructs tile
corners from register state, cross-checks against grid records, and emits clipped
host packets in the native OT slot using painter depth. Opt-in: `DNTTK_WATER_CLIP=1`.
Gameplay playtest in slot-10 remains. Note: [321-d17af-water-clip.md](321-d17af-water-clip.md).

D14F, D17AE/AG/AH/AI, D20H and D17AK remain in progress per their individual
notes (316-322). D17AH sky candidate tested and passing; D17AG paneling root
cause confirmed (native painter-order). No commit/push or acceptance implied for
any batch job. [note 316](316-fov-renderer-quality.md). Do not infer shared
causes from FOV alone.


## 2026-10-29 - D38 playable piano accepted and closed

User authorized lock-in and closeout of revision 2: MusicMonsterMod's supplied
piano WAV plays on native E use, with smooth distance falloff anchored at the
piano. Native animation, effects/master volume and Vanilla are preserved.
Build, controls/audio suites and private 60/120-setting routes pass within
[note 315](315-d38-playable-piano.md)'s limits. All 40 player files were preserved.

README credits MusicMonsterMod for the piano performance and Bio Mask mesh;
CreatorsHome for the Bio Mask audio source; and MichelleGrobler, distributed
through freesound_community, for the night-vision source. Source/license notes
remain linked. No post-acceptance gameplay edits, rebuild or launch.
Implementation and documentation commit/push authorized as MusicMonsterMod.
No next job selected. Launch: `python3 recomp/tools/local/run.py`.



## 2026-10-29 - D08T10 slot-5 box repeat grab accepted and closed

User accepted. D08T10 is Done, with
implementation, documentation, commit and push closeout authorized. Pulling
the LEVEL01 type-271 box crossed Duke onto a floor that forbids fresh grabs.
Its verified Z lane now uses the existing guarded acquisition extension;
original alignment, support/collision, manual travel and Vanilla are preserved.

Build and controls/input/aim suites passed. Private third-person 60-FPS routes
verified repeated grabs, signed travel and affected-floor reload; their final
limit assertion was invalid because the box had not reached the end. The
first-person 120-FPS route passed repeated grabs, reload, held stop near
Z -20613, release/regrab/retreat and pause/resume. Full evidence and remaining
campaign/opposite-face live/sound limits are in the D08T10 job-board work log.
All 40 intake player files retain hashes/mtimes. No rebuild or launch after
acceptance. Framework export is unchanged and all 55 files match the clean
pinned dependency after patch application. No next job selected.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - HUD levels and camera sliders accepted and closed

User accepted. D19U/D19U1 are Done; D19X/D19Y were already
accepted. The shared implementation, regressions, manual and notes 309/314
are included in the authorized MusicMonsterMod commit/push closeout.
Existing build/native/Python and private runtime evidence stands. No gameplay
changes, rebuild or launch after acceptance. Intermediate reload stalls remain
recorded in note 314 with their exact cause unproven; final routes passed.
Repository/privacy and staged whitespace checks pass. Framework export is
unchanged and matches all 55 changed/new files after applying it to the clean
pinned dependency. No next job selected.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D19U/D19U1 HUD levels (Needs playtest)

D19X and D19Y are complete and user-accepted. Acceptance was requested;
commit/push closeout was not. Existing slider implementation is preserved.

D19U and then D19U1 were selected and implemented. Minus steps Full ->
Borderless -> Hidden; Equals/Plus reverses, clamped at the endpoints. Gameplay
settings, rebindable actions and schema-60 persistence agree. Borderless
retains icons/values and removes frame art, including in high-refresh replay.
Native suites, migration and private menu/load/restart checks pass. Player
files unchanged. See [note 314](314-d19u-hud-levels.md) for scope, rejected
attempts, intermediate reload stalls and final passing coverage. The stalls'
exact cause is not established; preserve their private states and logs.

User visual/gameplay acceptance remains pending. No framework edit, commit
or push. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D35I1 wall-top descent (Done, user-accepted)

User accepted the slot-7 wall-top entry and authorized closeout.
Reachable thin climbing-wall panels now offer E TO CLIMB DOWN.
E stows the weapon and enters the native wall catch; S descends, retaining
lateral contact and existing wall movement, camera and exit rules. Vanilla
and ladder/pole behavior are preserved.

Player build and controls/input/aim/near suites pass. Private 60/120-setting
routes cover descent/panel transfer, reload, release, out-of-reach refusal
and native top exit. Player files remain unchanged. Evidence and bounded
coverage: [note 313](313-d35i1-wall-top-descent.md).
No framework edits or next job. Unrelated D19X/D19Y work remains separate.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D36H7 proportional contact arms (Done, user-accepted)

Contact shoulders now accommodate up to 96 units of excess reach before bone
extension, constrained below the picture. Hands stay at native contacts;
reachable poses, gameplay, combat arms and legs retain their existing policies.
Build, native suites and animation-save checks pass. Private ladder comparisons,
interaction samples and explicit residual-stretch limits are in
[note 312](312-d36h7-proportional-contact-arms.md). User visual acceptance and closeout authorized 2026-10-28.
No framework edit. Launch: `python3 recomp/tools/local/run.py`.



## 2026-10-28 - D36J5 first-person legs (Done, user-accepted)

Revision 5 fixes the current slot-7 ladder-end hang's exposed hip ends. Ladder
poses add bounded backward leg translation only when their projected hip roots
need clearance. Matched downward captures, build/native checks and private
hang/exit/load evidence are in note 311. Other owners retain prior framing.


Revision 4 corrects crouch-running leg loss: low/forward crouch eyes now use
an animated pelvis-to-neck safety footprint. Standing limits, torso hiding,
leg framing and native gait remain unchanged. Build/native checks and private
crouch movement captures are recorded in note 311; user accepted.


Revision 3 extends legs to every supported action eye: climbing/traversal,
interactions, swimming and flight. The torso remains hidden, the Advanced
On/Off choice applies throughout, and the accepted camera guards remain.
Note 311 now contains the complete documented policy inventory and separates
native coverage, current runtime routes and remaining campaign limits.


Revision 2 moves ordinary legs 48 units backward in the draw pose to conceal
open hip ends when running at maximum downward look. Native skeleton, fixed
projection, kicks and saved toggle are preserved; see note 311.

Ordinary locomotion legs return without torso/pelvis, using fixed H=256 display
projection with native poses and world depth. Advanced > First-person Legs
is On by default; Confirm/Cancel/Defaults and schema-59 persistence are wired.
Build, native controls/input/aim/near suites and 109 profile tests pass. Private
menu and FOV/movement samples, failed harness attempts and limits are in
[note 311](311-d36j5-first-person-legs.md). Player files remain unchanged.
User accepted all revisions and authorized documentation/commit/push closeout
on 2026-10-28. No framework edit; D19X/D19Y pending changes preserved. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36J4 accepted and closed

User accepted. D36J4 is Done: the native door-kick right leg
and thigh attachment now share the fixed weapons/Q display projection.
Implementation, regressions, manual and [note 310](310-d36j4-door-kick-fov.md)
are included in the authorized MusicMonsterMod commit/push. Existing native
suite and private slot-10 FOV/replay evidence stands with its explicit limits.
No post-acceptance gameplay change, rebuild or launch. Pending D19X/D19Y
camera-slider work is preserved separately, outside this commit. Existing
framework patch checked against the clean pin; repository/privacy checks pass.
No next job selected.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D36J4 door-kick fixed FOV (Needs playtest)

The current slot-10 hinged-door right leg and thigh attachment now share the
weapons/Q fixed display projection. Native door timing/events and gameplay
matrices stay unchanged. Build and controls/input/aim/near tests pass, including
a baseline-failing emitted-packet FOV regression. Private door entry/opening/
recovery passes at FOV 60/default/80/90, at 60/16:9 and 120/21:9; 2193 replay
worker jobs complete without failures. All 41 player files are preserved.

[Note 310](310-d36j4-door-kick-fov.md) records implementation, failed attempts,
visual evidence and coverage limits. User visual acceptance remains pending.
D19X/D19Y changes are preserved independently. No framework edit, commit or push.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D19X/D19Y camera sliders (Needs playtest)

User selected both jobs together. Gameplay now offers First-person FOV directly
after View Bob (60-90 degrees, default 64) and a Camera Distance slider (Original
or 768-6144). Keyboard/controller and selected-row wheel adjustment, confirmed
live application, Cancel, Defaults, saved custom distances and restart
persistence are implemented. Schema 58 adds the FOV preference safely.

Build, native controls/input suites and profile/launcher tests pass. Private
60/120-setting checks cover real menu input, virtual gamepad input, endpoints,
view changes, Alt-wheel synchronization, Defaults and restart. All 41 player
files are unchanged. [Note 309](309-d19xy-camera-sliders.md) records evidence,
excluded attempts and limits. User review remains pending; neither job is Done.
No framework edits, commit or push. No next job selected.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36J3 accepted and closed

User accepted revision 3. D36J3 is Done.
Q now shares the weapons' fixed display projection across world FOV, with the
entry/recovery easing retained. The rejected adaptive translation is removed.
Native door projection and gameplay remain unchanged.

[Note 308](308-d36j3-quick-kick-transitions.md) retains build/native/runtime
results, rejected experiments and coverage limits. Authored implementation,
tests, manual and documentation are included in the authorized MusicMonsterMod
commit/push. No post-acceptance gameplay change, rebuild or launch. The existing
framework patch is exported and checked against the clean pin; repository
privacy checks pass. No next job selected.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36J3 revision 3: fixed Q presentation (Needs playtest)

User rejected adaptive FOV retraction and requested the weapons' stable view.
Q now uses their existing fixed H=256 projection; the revision-2 translation is
removed. Its pose/size/framing match across world FOV 60/75/80/90. Native door
parts retain world projection. Entry/recovery easing and gameplay stay intact.
Build and controls/input/aim/near suites pass, including exact emitted-packet
invariance and both costume maps. Matched poses, bounded 120 replay/movement,
view/load recovery and ultrawide checks are recorded in
[note 308](308-d36j3-quick-kick-transitions.md). User visual acceptance remains
pending. Player files preserved; no framework edit, commit or push.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36J3 revision 2: wide-FOV kick framing (Needs playtest)

User identified the exposed hip at full Q extension at FOV 90. Matched captures
confirm it. The leg now retracts toward its default hip screen anchor as FOV
widens, using one shared translation with unchanged depth, proportions and hit
behavior. Default/narrow FOV and native door presentation remain unchanged.
Build and controls/input/aim/near suites pass, including the expanded FOV test.
[Note 308](308-d36j3-quick-kick-transitions.md) records current FOV/aspect/cowboy/
replay evidence, earlier lifecycle evidence and excluded synthetic-menu failures.
All player files preserved. User visual acceptance pending; no commit or push.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36J3 quick-kick transition candidate (Needs playtest)

User selected D36J3. The no-body Q rest pose exposed a thigh patch at the screen
edge at wide FOV. A shared draw-only lowering now eases the complete left leg
into/out of view while retaining the accepted strike pose and weapon framing.
Native right-leg door presentation, hit timing/damage/sound and gameplay matrices
are unchanged. The new regression fails on the baseline and passes on the fix;
player build and controls/input/aim/near suites pass.

[Note 308](308-d36j3-quick-kick-transitions.md) records matched frames, motion,
FOV/aspect, 60/120 replay, cowboy, door, real-key pause/view and Vanilla exclusion
checks, bounded timing and remaining visual limits. Synthetic-input menu/door
attempts that failed are excluded; ordinary keyboard reruns pass. All 41 player
save/card/profile files retain hashes and mtimes; diagnostic processes exited.
User visual acceptance is pending. No framework edit, commit or push.

Launch from workspace root: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36H6 accepted and closed

User accepted the significant quality improvement, superb weapons, and brief
costume testing with handheld items and interactions, then explicitly requested
lock-in and closeout. D36H6 is Done for the delivered cold unarmed-load repair
and coverage pass. Authored implementation, native regression and documentation
are included in the authorized MusicMonsterMod commit/push.

Existing build/native/runtime results and the limits in [note 307](307-d36h6-arm-coverage.md)
stand. Brief costume testing is user evidence, not exhaustive all-costume,
effect or scripted-event coverage. The isolated overhead restoration observation
remains unexplained. Future reports use [note 306](306-d36h5-interaction-arm-coverage.md)
and preserve failing private saves. No post-acceptance gameplay edit, rebuild
or launch. D36J3 remains Todo; no next job selected.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36H6 cold unarmed load repair and coverage pass

D36H6 was selected and is Needs playtest for a bounded repair. Fresh 60-Hz
unarmed loads could expose upper-arm ends because the accepted lowering path
waited for scratch allocated by a weapon draw or replay. It now allocates the
same scratch on first use. The cold-hook regression fails against
the unfixed source; both costume maps pass with the repair; player build and controls/input/
aim/near/animation-save suites pass.

Private coverage includes all fourteen base weapon records, six upgrade flags,
direct challenge records 27/28/29, card/crystal equipment handoffs, holstered
ground/flight, and two swimming routes at 60/120 with view/save restoration.
Fresh-load before/after images and evidence limits are in [note 307](307-d36h6-arm-coverage.md).
All 41 player save/card/profile files retain hashes and mtimes. Rare callbacks,
all-costume/effect combinations and the isolated overhead halt remain open;
this repair is not claimed to resolve that halt. User visual acceptance is
pending. No framework edit, commit or push.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36H5 accepted and closed

User accepted traversal and expanded interaction arms, then explicitly requested
lock-in/closeout and a reusable guide for future arm reports. D36H5 is Done for
the accepted contact-arm scope. Implementation/tests and documentation are
included in the authorized MusicMonsterMod commit/push. No post-acceptance
gameplay edits, rebuild or launch. Repository closeout checks pass.

Start future arm reports at [note 306's repair guide](306-d36h5-interaction-arm-coverage.md#how-to-handle-a-future-arm-report),
then the design/experiments in [note 305](305-d36h5-contact-arm-rig.md).
Current slot identities must be rediscovered; preserve failing private saves.
Unrun broad coverage transfers to D36H6 (Todo), including the isolated overhead
restoration observation, which remains unexplained despite successful repeats.
D36J3 remains Todo. No next implementation job selected.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36H5 interaction coverage expansion (Needs playtest)

User accepted the traversal arm rig and explicitly selected full interaction
coverage, highlighting current slots 6/7. All nine authenticated contact owners
now share the accepted rig, adding Push, Use and Mirror. Native hands remain
world targets, with eye-relative shoulders and solved elbows. Equipment and
reflection ownership remain separate. See [note 306](306-d36h5-interaction-arm-coverage.md)
for the route ledger, evidence, isolated overhead save/load halt and unresolved
campaign variants. Native suites, twelve restoration cycles and a full repeat
pass; the isolated halt is not explained. The broader
D36H5 weapon/item/effect review remains open; no commit/push closeout authorized.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36H5 traversal contact-arm candidate (Needs playtest)

User prioritized exposed shoulder interiors during mantle/ladder/chain/pole work
and allowed a substantial first-person rework. The candidate uses a dedicated
two-bone contact rig: native hands remain fixed, with virtual shoulders and an
authored elbow bend. World depth, gameplay matrices and weapon owners remain.
Build and native suites pass; private 60/120 ladder/pole/mantle motion and ladder
FOV/aspect comparisons are recorded in [note 305](305-d36h5-contact-arm-rig.md).
Human review of proportions, contact and transitions remains, alongside the
broader board coverage gaps. All 41 player files preserve hashes/mtimes.
No framework edit, acceptance closeout, commit or push. D36J3 remains unstarted.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D36J2 accepted and closed

User accepted the default no-body integration and explicitly authorized lock-in
and closeout. D36J2 is Done. Ordinary Modernized first person hides the body;
arms/items and temporary Q/door legs remain. The exact `DNTTK_FP_BODY=visible`
override is diagnostic and one-launch only. Prior build/native/runtime results
stand with the limits in [note 304](304-d36j2-no-body-default.md).
D36H5 shoulder polish and D36J3 kick review remain Todo; no next job selected.
Authored implementation/tests/manual/docs are authorized for MusicMonsterMod
commit/push. No rebuild, game launch or player-file write during closeout.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D36J2 default integration (Needs playtest)

Ordinary Modernized first-person launches now use the accepted no-body policy.
Exact `DNTTK_FP_BODY=visible` retains the one-launch diagnostic comparison;
no saved preference. Arms/items/Q/door owners and D14E1 safety remain. Build and
controls/input/aim/near suites pass; private FOV/aspect, action and restoration
runs are recorded with actual states and visual limits in
[note 304](304-d36j2-no-body-default.md). Human acceptance remains. D36H5 shoulder
polish and D36J3 kick review are unstarted. No framework edit, commit/push or
acceptance closeout. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D36J1 accepted; three follow-ups queued

User playtested and accepted the no-body prototype/direction, then explicitly
authorized backlog splitting and commit/push. D36J1 is Done for the bounded
prototype and evidence in [note 303](303-d36j1-quick-kick-research.md).
D36J2 (default integration), D36H5 (arms/weapon polish, exposed shoulders first)
and D36J3 (kick motion/overlap review) are Todo in the canonical job board.
The user's main concern is shots exposing disembodied shoulders/upper-arm ends;
D36H5 must investigate the actual geometry/owner before choosing a remedy.
No follow-up job is started. Broader original research is transferred, not
represented as fully executed. Existing build/native/runtime evidence and
limits stand; no new build or launch needed for closeout. Commit/push authored
implementation, tests and docs as MusicMonsterMod; preserve framework edits.
Current no-body launch: `DNTTK_FP_BODY=hidden python3 recomp/tools/local/run.py`.
Normal baseline: `python3 recomp/tools/local/run.py`. D36J2 removes the flag need.


## 2026-10-28 - D36J1 no-body prototype (Needs playtest)

User selected an opt-in no-body experiment. It hides ordinary first-person body
while retaining arms/equipment and unchanged Q/door presentation. Matched
60/80/90 images support the reported visibility contribution. Build/native
suites and bounded private jump/Q, aspect, equipment, view/load and replay
checks pass; [note 303](303-d36j1-quick-kick-research.md) and the
[artifact](artifacts/quick-kick-realism.html) retain evidence and limits.
No permanent body-policy decision, research closeout, commit or push. All 41
player save/card/settings files preserved. Broader research remains open.
Prototype: `DNTTK_FP_BODY=hidden python3 recomp/tools/local/run.py`.
Accepted body baseline: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D36J1 investigation stood up

User requested quick-kick realism research at FOV 80/90, especially downward and
airborne views. D36J1 is In progress for research setup; experiments are pending.
[Note 303](303-d36j1-quick-kick-research.md) and the
[standalone artifact](artifacts/quick-kick-realism.html) define the evidence ledger,
initial source references and controlled experiment/acceptance matrix.
Camera-relative Q versus world-body attachment is a hypothesis, not a reproduced
cause. Preserve accepted left-leg Q, separate right-leg door kick and D14E/E1.
No gameplay change, build, launch, player-file write, commit or push. Next research
step: establish a private matched baseline before testing offsets/pose blending.


## 2026-10-28 - D14E1 accepted and closed

User accepted the corner body guard and explicitly requested lock-in and
closeout. D14E1 is Done. Implementation, regression tests, manual and documentation
commit/push are authorized as MusicMonsterMod. Prior build/native-suite and
bounded runtime evidence stand with the limits in
[note 302](302-d14e1-corner-body-guard.md). No further gameplay change, rebuild,
game launch or next job during closeout. Player saves/settings remain untouched.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D14E1 corner body guard (Needs playtest)

Slot 7 reproduces an obstruction camera outside Duke exposing his incomplete
first-person body. A draw-time eye/pelvis check now suppresses unsafe world-body
geometry, while preserving weapons, camera-relative kick and normal downward
body recovery. Build/native suites and bounded private FOV/aspect/replay checks
pass. [Note 302](302-d14e1-corner-body-guard.md) records evidence and limits.
Player files unchanged; no framework edits, commit/push or closeout.
Launch: `python3 recomp/tools/local/run.py`; load slot 7 and back out/re-enter.


## 2026-10-28 - D14E accepted and closed

User accepts D14E and explicitly requests lock-in and closeout. D14E is Done:
connected first-person locomotion body, clearance-based torso pose and scoped
pelvis lighting correction. Implementation, tests, manual and documentation
commit/push are authorized as MusicMonsterMod. Prior build/native-suite and
bounded runtime evidence stand with their limits in
[note 301](301-d14e-first-person-body.md). Default FOV and supported range remain
unchanged. No new gameplay change, rebuild, game launch or next job during
closeout. Player saves/settings remain untouched.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D14E connected first-person body candidate

D14E is Needs playtest. Researched studio first-person practices and iterated
native torso admission, waist pose and crouch clearance in game. The candidate
connects vest/belt/legs during ordinary movement without changing weapon framing,
world depth, the gameplay skeleton or Vanilla. Newly admitted pelvis geometry
also receives the guarded late-fade correction.

Build/native suites, FOV/aspect screenshots, movement recording and bounded
120-setting replay checks pass. [Note 301](301-d14e-first-person-body.md) records
iterations, verified routes, failed selection exclusions and remaining limits.
Human visual acceptance, full action/costume coverage and FOV above 90 are not
claimed. Player files unchanged; no framework edits, commit/push or closeout.
Launch: `python3 recomp/tools/local/run.py`; compare `fov 80` and `fov 90` looking
down during movement, crouch, jump and Q.


## 2026-10-28 - D14D accepted and closed

User confirms the adaptive sky FOV fix is all working and explicitly requests
lock-in and closeout. D14D is Done. The backdrop adapts to actual projection
and aspect, preserving default geometry, sky art/motion and Vanilla behavior.
Prior build, sky/near tests and private aspect/replay evidence stand with their
limits in [note 300](300-d14d-adaptive-sky-fov.md). Implementation, tests and
documentation commit/push are authorized as MusicMonsterMod. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D14D adaptive sky FOV candidate (Needs playtest)

The reported side seams are reproduced as insufficient partial-backdrop coverage
at wider world FOV. The backdrop now scales with actual render H and aspect,
including replay and 4:3. Build, sky/near suites and private slots 2/5/6 samples
pass within [note 300](300-d14d-adaptive-sky-fov.md)'s limits. Default geometry,
cloud motion/art and Vanilla retain prior paths. Player files are unchanged.
User visual acceptance remains; no acceptance closeout, commit or push authorized.
Launch: `python3 recomp/tools/local/run.py`; compare `fov 80` and `fov 90`.


## 2026-10-28 - D36I1 accepted and closed

User accepted the slot-5 mirror grooming arm correction and explicitly requested
lock-in and closeout. D36I1 is Done. Mirror arms now reach safe polygon clipping
without whole-joint cutoff popping, retaining native animation, world depth and
reflection ownership. Prior build, controls/input/aim/near suites and private
60/120, FOV, repeat-use and mid-action save/load checks stand with their limits in
[note 299](299-d36i1-mirror-arms.md). Implementation, tests and documentation
commit/push are authorized as MusicMonsterMod. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D14C accepted and closed

User accepted D14C and explicitly requested lock-in and closeout. D14C is Done:
expected world-FOV leg framing is retained, and native per-joint shading no
longer reapplies faded brightness after the limb correction. Prior build,
controls/input/aim/near suites and private visual/replay evidence stand with
the limits in [note 298](298-d14c-leg-fov.md). Implementation, tests, manual and
documentation commit/push are authorized as MusicMonsterMod. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D14C leg FOV lighting candidate (Needs playtest)

Matched geometry traces confirm expected world-FOV leg framing without changing
camera/pose. Wide FOV also exposed a native lighting defect: per-joint shading
reused faded brightness after the existing limb fade correction. The candidate
scopes the native brightness register through that joint, restoring it before
unowned geometry. World projection/depth, Q/door mechanics and D14B framing stay.
Build and controls/input/aim/near suites pass, with private visual, movement,
load/view and 120-setting replay evidence in [note 298](298-d14c-leg-fov.md).
User visual acceptance remains; no commit/push or next job is authorized.
Launch `python3 recomp/tools/local/run.py`; compare `fov 60`, `fov default`
and `fov 90` while looking down and moving. Player files are unchanged.


## 2026-10-28 - D14B accepted and closed; D14C backlog only

User confirms the arms are solid and accepts D14B, authorizing implementation,
tests, manual and documentation commit/push closeout as MusicMonsterMod.
D14B is Done; prior build/native-suite and bounded visual evidence stands with
its limits in [note 297](297-d14b-weapon-projection.md).

D14C is Todo: investigate first-person leg presentation across world FOV, starting
with a controlled 60/default/90 comparison when selected. Brief source and
existing-image review confirms body/kick retain world H, but does not establish
the cause of the user's uncertain leg-view report. No new game run, build or
leg implementation. No next job is selected. Launch:
`python3 recomp/tools/local/run.py`.

## 2026-10-28 - D14B weapon projection candidate (Needs playtest)

World FOV was shrinking and recentering the accepted weapon/arm display. The
object renderer now uses local H=256 for semantic DisplayHand/DisplayArm meshes,
including attached weapons, items and muzzle flashes. Native body, kick and
contact limbs retain world projection. No per-weapon retuning, gameplay-matrix,
asset, framework or save-format change. Build and native controls/input/aim/near
tests pass. Private base/alternate/upgraded weapon, aspect, replay and interaction
samples are documented with their limits in [note 297](297-d14b-weapon-projection.md).
Player files remain unchanged. D14B needs visual acceptance; no commit/push or
closeout is authorized. D19X remains separate. Launch:
`python3 recomp/tools/local/run.py`; compare `fov default` and `fov 90`.

## 2026-10-28 - D14A accepted; commit/push closeout

User confirms the first-person FOV playtest passes and accepts D14A. The board
now marks it Done. Session-only `fov [60..90|default]` is accepted; D14B weapon
presentation and D19X saved slider remain separate follow-ups. No new job is
started here; the user reports a separate background continuation.

Native controls with all-level fixtures, input, aim and near-clip tests pass.
Framework export is unchanged; clean pinned-source application and byte checks
pass for all 55 modified/new files. Repository/privacy checks pass. Historical
candidate evidence and broader coverage limits remain in [note 296](296-d14a-first-person-fov.md).
Commit and push are explicitly authorized. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-28 - D14B backlog intake closed; implementation unselected

Added D14B to the canonical job board: decouple first-person weapon/arms size
and placement from world FOV, using accepted original-FOV presentation as the
baseline. User reproduction: UI slot 4, `dnmonsters`, `dnstuff`, `fov 90`, cycle
weapons. The user praises world FOV and reports undersized/misplaced weapons;
this intake adds no independent gameplay evidence or implementation.

D14B is Todo. Scope includes projection versus placement diagnosis, reliable
geometry ownership, all weapon slots and effects, native body/legs, lighting,
aim/projectile behavior, walls and replay regressions. A future approval artifact
may be useful but is not requested now. The local continuation skill now records
plain locally opened HTML, like ttk-fonts, without a web server when HTML is
requested. Backlog documentation commit/push closeout is authorized; existing
D14A candidate changes remain separate and its evidence/status are unchanged.


## 2026-10-28 - D14A first-person FOV candidate (Needs playtest)

Session-only `fov [60..90|default]` and `DNTTK_FP_FOV` change real first-person
projection in horizontal degrees at 4:3. Default 64 preserves H=256 exactly;
third person retains its original projection. Replay snapshots carry the value.
A scoped correction prevents the native close-camera fade from hiding contact
arms at wider FOVs; native pose/world depth and intentional effects remain.

Build/native controls/input/aim/near suites pass. Private aspect/projection,
view-transition, replay and D36 interaction evidence, plus remaining playtest
limits, are in [note 296](296-d14a-first-person-fov.md). Player saves/settings
remain unchanged. D19X is unselected; no persistence/menu slider, commit/push or
closeout. Launch `python3 recomp/tools/local/run.py`, then use the backtick
console: `fov 75` / `fov 90`; `fov default` restores the exact baseline.


## 2026-10-28 - D19V accepted and closed (Done)

User accepted. The redundant
Use Interaction/Mirror view settings are removed; supported actions follow
global VIEW. Schema 57 migrates old overrides without resetting other valid
preferences. Implementation, tests, manual and documentation commit/push are
authorized as MusicMonsterMod. Prior build and regression results stand;
[note 295](295-d19v-action-view-cleanup.md) preserves automated verification
limits separately from user acceptance. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D19V action-view cleanup (Needs playtest)

USE INTERACTION VIEW and MIRROR VIEW are removed from Advanced. Supported use
and mirror actions follow global VIEW, retaining native action/presentation
ownership. Schema 57 removes old overrides, including stale menu sidecar values,
without resetting other valid settings. Hidden old launcher flags are no-ops.
Build, 105 profile tests and native controls/input/aim/near suites pass.
[note 295](295-d19v-action-view-cleanup.md) records private runtime evidence and
remaining user visual acceptance. No commit/push closeout or next job.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D09B accepted and closed (Done)

The user confirmed everything working and authorized closeout. D09B is
Done: scheme-based aim/marker presets, exclusive native/modern markers and the
live-switch render-worker fix are accepted. Manual overrides remain available;
Vanilla is unchanged. Build, native aiming tests and private slot-4 before/after
captures passed; user playtest acceptance is distinct from injected diagnostics.
See [note 294](294-d09b-classic-aim.md). No further D09B work remains.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D09B live-switch marker fix (Needs playtest)

Reproduced the slot-4 red dot remaining visible after Legacy-to-Modern at
120 Hz. Forked render workers retained the previous live setting. Confirmed
scheme/red-dot changes now refresh workers after applying the complete preset.
Build/native aiming tests pass; composed before/after firing captures confirm
the Modern crosshair remains and the unwanted dot disappears. Private save
copies only. See [note 294](294-d09b-classic-aim.md). No commit/push.


## 2026-10-28 - D09B scheme presets (Needs playtest)

Prior marker behavior is user-confirmed working. Changing and confirming the
control scheme now applies aim/marker defaults: Legacy = auto-aim/red dot on,
crosshair off; Modern = the reverse. Manual adjustments remain available and
survive unchanged confirmation, save loads and restart. Cancel changes nothing.
Build/native aiming tests, private real-menu transitions, persisted overrides
and menu visual inspection pass. [Note 294](294-d09b-classic-aim.md) records
scope and evidence. No commit/push. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D09B slot-4 follow-up (Needs playtest)

User reports auto-aim works; missing red dot is single-player UI slot 4.
The private copy shows the native red dot during firing in composed output.
RED DOT ON now suppresses the modern crosshair and its hotkey; OFF restores
its previous preference. Build and native aiming tests pass, with a live-menu
restoration check. The reported disappearance is not diagnosed; physical-pad
acceptance remains. [Note 294](294-d09b-classic-aim.md). No commit/push.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D09B investigation and menu correction (Needs playtest)

Private single-player Legacy firing confirms native auto-aim and red-dot
operation, independently across all four preference combinations. The menu's
false RED DOT dependency on AUTO AIM was removed and its description clarified.
Player build, 106 profile tests and revised-menu visual inspection pass.
No gameplay or framework changes; physical-controller acceptance and the user's
specific failure remain unresolved. [Note 294](294-d09b-classic-aim.md) retains
fixture injections, evidence and limits. No commit/push or closeout authorized.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D17AD loading background accepted and closed

The native tiled loading backdrop now fills widescreen margins with translated
copies of its original artwork. The center image, texture scale and spinner
remain unchanged. Adaptive 4:3 retains clipped side tiles for window growth
during a held loading frame. Build/native packet and save-recovery checks pass;
private fixed-aspect and resize captures are recorded in
[note 293](293-d17ad-loading-background.md), with verification limits.
User accepted. D17AD is Done.
Implementation, tests, manual and documentation commit/push are authorized as
MusicMonsterMod. Existing verification limits remain; no new gameplay changes,
rebuild, launch or next job during closeout.
Launch from the workspace root: `python3 recomp/tools/local/run.py`.


## 2026-10-28 - D17AC phone visibility accepted and closed

The current slot-11 phone rear panel sits roughly 10-11 units inside its wall.
It remains submitted but loses visibility when the wall enters host depth
testing. A shape-verified 16-unit allowance applies only to the opaque phone
rear panel from its open side; raster geometry and gameplay stay unchanged.

Build, near packet contracts in all precision combinations and trace tests pass.
Private 60/120 approaches, third person and original precision retain the phone;
542 separate replay restoration checks have zero mismatches. Vanilla smoke and
41 player-file hash/mtime checks pass. Diagnostic games are closed.
[Note 292](292-d17ac-phone-wall-depth.md) records evidence and limits.
User accepted. D17AC is Done;
implementation, tests and documentation commit/push are authorized as
MusicMonsterMod. No new gameplay changes or next job started during closeout.
Launch from the workspace root:
`python3 recomp/tools/local/run.py`, then F7 UI slot 11 and approach/retreat.


## 2026-10-28 - Five requests queued only

D19V (remove redundant action-view settings), D09B (classic gamepad auto-aim
and red dot), D19W (keyboard/gamepad bindings pages), D17AC (slot-11 phone)
and D17AD (widescreen loading background) are Todo in MODERNIZATION_JOBS.md.
User explicitly said not to work on them now and limited minor research to
five minutes overall. Source-only intake; no diagnosis, implementation, build,
launch or gameplay verification. Later research-launch permission was unused.
D09B requires a findings report before restoration and actual-gamepad Legacy
verification. No job selected. User subsequently authorized committing and
pushing this backlog intake; implementation remains unstarted.


## 2026-10-28 - Two-player baseline accepted; D34C closed for now

User accepted: two-player now works and fundamentally plays as it does
off the disc. The current original-style two-player baseline
and D34C ownership foundation are accepted for retention. This explicitly
authorizes implementation, tests and documentation commit/push closeout as
MusicMonsterMod.

D34C is Closed for now: foundation accepted, modern gameplay and presentation
deferred. Independent modern per-player movement/camera/aim, action contexts,
viewport replay and 60/120 Hz acceptance remain unfinished. Its existing scope
and acceptance matrix are retained for a future explicit selection; they are
not marked Done by this baseline acceptance. The user's report does not add
agent-observed physical-device, all-arena or performance tests.

Existing build and bounded verification remain in [note 291](291-d34c-local-multiplayer-foundation.md).
No gameplay changes, rebuild or launch for this closeout. Player settings,
saves and cards remain untouched. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D34C selected; initial ownership foundation (In progress)

D34C is selected. Independent two-assignment SDL samples and device generations
are implemented and tested. A separate owned-disc manifest verifies all six
arena BASEOVR overlays; campaign guards stay unchanged. The player build,
native input suite and eight overlay tests pass. [Note 291](291-d34c-local-multiplayer-foundation.md)
records static ownership evidence, the bounded private results-state inspection,
and remaining work. No modern split-screen gameplay candidate is ready yet:
per-player actions, movement, cameras, aiming and presentation remain. No
physical-device or performance acceptance claimed. No commit/push or player
settings/card changes. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D09A accepted and closed; D34C opened

User reported the controller/keyboard arrangement fully working and two-player
works as a foundational first step, then explicitly requests the next
modernization job and lock-in/closeout. D09A is Done by user acceptance.
Implementation, tests, framework patch, manual and documentation commit/push are
authorized as MusicMonsterMod. This does not claim new automated or exhaustive
two-physical-pad tests, or diagnose the historical character-selection report.

D34C is now Todo: independent per-player movement/camera/aim, applicable modern
actions and per-viewport presentation for local split-screen, preserving the
classic option and original match rules. It is the next multiplayer job, not
started. Online/LAN and first-person presentation overhaul remain separate.
Existing bounded evidence is retained in [note 290](290-d09a-keyboard-gamepad-seats.md).
No gameplay edits, rebuild or launch during closeout; player settings/cards
remain untouched. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D09A keyboard/gamepad seats (Needs playtest)

Explicit KEYS AND PAD preference routes keyboard to P1 and the first gamepad
to P2 throughout character selection and original split-screen play. Two-pad
routing remains selectable. Mixed-mode hotplug preserves the unused pad's
assignment instead of promoting it; bound keyboard/mouse actions work without
single-player mouse capture. Schema 56 retains existing preferences.

Build, native input/controls/aim and 106 profile tests pass. Private SDL/X11
selection, separate movement/actions, pause/resume, match save/load, unplug/
reconnect and results/exit routes pass within [note 290](290-d09a-keyboard-gamepad-seats.md)'s
limits. Two-pad and campaign regressions pass. Physical-controller and display
acceptance remain. Framework patch exported and clean-pin verified; player
settings/cards untouched. No acceptance, commit or push performed.


## 2026-10-27 - D09 accepted and closed; D09A queued

User confirmed the controller working solidly and accepted.
D09 is Done by user acceptance. Implementation, regression tests, framework
patch, manual and documentation commit/push are explicitly authorized as
MusicMonsterMod. Existing build and bounded verification evidence remain in
[note 289](289-d09-modern-controller.md); no gameplay change or
new build is needed for closeout. User acceptance is not a newly observed
physical two-pad match or a diagnosis of the earlier character-selection report.

D09A is Todo in the background backlog: keyboard and gamepad as separate local
player controllers, with independent character confirmation and gameplay input.
It is scoped on the board and not started. Player settings/cards remain untouched.

Launch from the workspace root: `python3 recomp/tools/local/run.py`.

## 2026-10-27 - D09 modern controller candidate (Needs playtest)

D09 was selected and implemented as a bounded Modernized campaign candidate.
Left stick moves relative to the camera; right stick looks/aims independently.
Fixed pad actions use the existing gameplay layer alongside keyboard/mouse.
OPTIONS > CONTROLS adds saved look speed, radial deadzone and inversion.
A release gate prevents held menu confirmation from becoming a gameplay jump.
Classic split screen and Vanilla retain their original pad controls.

Build, native SDL input/controls/aim and profile tests pass. Private 60/120
campaign routes and two-seat selection/movement/pause/results routes pass
within [note 289](289-d09-modern-controller.md)'s limits. One PS3
controller is recognized with neutral readings inside the default deadzone;
physical movement, reconnect, two-pad match and display acceptance remain.
The historical Red Duke / Blue Duke blocker is not diagnosed. Character
selection now explains the two-controller confirmation requirement.

No player settings/cards changed. No commit/push or next job started.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-27 - D34B closed for now; controller acceptance deferred

User reports being stuck at Red Duke / Blue Duke character selection and
asked for no code changes and a closeout for now.
D34B is Closed for now, with physical-controller and real-display acceptance
deferred to D09. This is authorization to retain and commit/push the existing
implementation, not a successful physical-controller playtest. The cause of
the reported selection blocker has not been diagnosed.

Prior virtual SDL and native test evidence remains valid within
[Note 288](288-d34b-classic-split-screen.md)'s limits. No code changes, build or
game launch during this closeout. D09 now records the selection blocker and
required two-pad match regression; it remains Todo and has not been started.
Implementation, tests, framework patch and documentation are included in the
authorized MusicMonsterMod closeout. No player settings or cards changed.

Launch from the workspace root: `python3 recomp/tools/local/run.py`.

## 2026-10-27 - D34B classic split screen ready for playtest

D34B Needs playtest. Two independent controller seats and character selection,
native 4:3 split presentation, original match controls, and results Quit to MAIN
MENU are implemented. Old one-seat snapshots remain readable without migration.
Modernized stays the default; Vanilla remains available.

Build and SIO compatibility/input/controls/aim tests pass. Private SDL virtual
pads exercised both orientations, separate movement, kill/respawn, pause from
either pad, match save/load and a natural five-minute match through results.
Private campaign Modernized and Vanilla save-load/movement checks pass, including
Modernized pause/resume mouse capture. Physical-controller and real-display
acceptance remain; native alternating viewport cadence is intentional.
[Note 288](288-d34b-classic-split-screen.md) records evidence and bounded claims.

Framework patch exported and verified against its clean pin. Player settings
and cards untouched. No acceptance, commit or push performed. Connect two
controllers, choose TWO PLAYER, confirm each character on its own pad, then
confirm again to start. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-27 - D18B accepted and closed

User accepted.
D18B is Done. Continuous Modernized music under speech and its listening
presentation are accepted. Implementation, tests, manual and documentation
commit/push are explicitly authorized as MusicMonsterMod.

Accepted executable remains unchanged: music/XA/gadget native tests and
private 60 Hz lifecycle and hardware-backed 120 Hz overlap evidence pass within
[Note 287](287-d18b-concurrent-music.md)'s stated limits. Preserve native-sector
rather than sample-exact music restoration on load, and the distinction between
software-renderer starvation and the clean hardware-backed run. D18C remains
open. Closeout verifies repository/privacy hygiene and the exported framework
patch against its clean pin. No next job started.

Launch from the workspace root: `python3 recomp/tools/local/run.py`.

## 2026-10-27 - D18B concurrent music ready for playtest

Modernized level music now continues underneath native speech. The independent
stream reuses the runtime XA decoder and owned mounted disc, respects existing
SOUND gains/mono mode, pauses with gameplay and resets ownership on loads or
track changes. Native speech timing and Vanilla playback remain in place.
A linked stereo peak guard adds no output buffering.

Build and music/XA/gadget native suites pass. Private 60 Hz lifecycle captures
and the final NVIDIA offscreen 120 Hz voice route have zero output underruns.
Software 120 Hz also underruns with the original audio path; D18C remains open.
Listening, balance and broad campaign/death/Continue acceptance remain pending.
Loads reconstruct from the native saved music sector rather than preserving a
sample-exact independent cursor. [Note 287](287-d18b-concurrent-music.md) records
implementation, comparisons, source/fixture evidence and remaining limits.

D18B Needs playtest. Player settings/cards untouched. No commit/push authorized
or performed; no next job started. Launch from the workspace root:
`python3 recomp/tools/local/run.py`.

## 2026-10-27 - D08K13/D08K14 accepted and closed

User accepted revision 2 and requested lock-in,
closeout, the updated HTML artifact and extensive documentation. Both jobs are
Done. Implementation, tests, manual and documentation commit/push are authorized
as MusicMonsterMod. Preserve this accepted gait and current travel speeds.

D08K13 refreshes the native inactivity timeout while Modern crouch owns movement,
preventing sustained backwards input from escaping through fidget 179 into roll
181. D08K14 supplies distinct 48-pose walk/run clips: lower hands, relaxed wrists,
opposing arms, contact compression, toe-off and full-boot floor clearance. Run
uses longer strides and brief flight; walk/run changes retain phase and blend
from the displayed pose. Stationary kneel, collision/clearance/ledge ownership,
Original and Vanilla behavior remain unchanged.

Build, 16 animation tests and native controls/input/aim suites passed. Real SDL
third-person/default and first-person/rebound routes passed both crouch controls,
at least nine seconds sustained backwards run per control and repeated
forward/backward/run changes. User acceptance closes visual review; natural
vent traversal and broad terrain/armed clipping coverage remain unverified.

Accepted local artifact: `recomp/analysis/d08k14/revision2/preview/index.html`.
Tracked regeneration tool: `recomp/tools/local/preview_crouch_run.py`.
[Note 286](286-d08k13-d08k14-crouch-movement.md) records the root cause, MGS frame
study, rejected first candidate, user speed decision, exact accepted parameters,
implementation map, evidence, limitations and reproduction commands. No next job
started. Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D08K12 and D21A accepted and closed

User confirmed crouch running works, accepted Ctrl takeover and requested
closeout. Both jobs are Done.
Implementation, tests, manual and documentation commit/push are authorized as
MusicMonsterMod. Run while crouched uses configured pace controls; pressing
Ctrl during C-toggle crouch keeps Duke low until Ctrl release, subject to
standing clearance. Space cancellation remains unchanged.

Player build, native input/controls/aim suites and private 60/120 real-SDL
routes passed. User acceptance supplies final gameplay approval while notes
284/285 retain the natural-vent, live-ledge and bounded-test evidence limits.
No next job started.

Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D21A Ctrl takeover ready for playtest

User confirms D08K12 works. D21A adjusts the previous Ctrl cancellation:
pressing Ctrl during C-toggle crouch transfers to momentary crouch, keeping Duke
low until Ctrl release. Standing still requires clearance. Space retains its
stand-without-jumping cancellation. Custom keyboard and mouse bindings work.

Build and native input/controls suites pass. Private real-SDL 60/default and
120/rebound tests pass for takeover/hold/release, crouch running, pause/load and
Space/fresh-jump behavior. [Note 285](285-d21a-crouch-takeover.md) retains limits.
D21A Needs playtest; D08K12 user-verified. No closeout, commit or push authorized.
Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D08K12 crouch running ready for playtest

D08K12 is Needs playtest. Hold the configured speed modifier while using Ctrl
crouch or C toggle to move at shared running pace; release restores walking pace
with RUN MODE off. RUN MODE inversion follows standing controls. The existing
crouch gait advances with distance; no new animation or geometry is introduced.
Original swimming's forced shallow-water run is excluded from crouch selection.

Build and native controls/input/aim suites pass. Private real-SDL 60 third-person
and 120 first-person tests pass for held/toggled crouch, release, custom bindings,
save/load and cancellation. Low clearance, blocked standing and ledge handoff
are native-fixture verified; natural vents and live ledge departures still need
player review, along with faster-gait feel. [Note 284](284-d08k12-crouch-running.md).
Player settings/cards untouched. No closeout, commit or push authorized.

Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D10E accepted and closed

User accepted the final free-look and release-steering behavior and explicitly
authorized lock-in/closeout. D10E is Done. Hold middle mouse in third person to
inspect without changing movement/aim heading; release restores mouse steering
immediately while the visual offset eases back. FREE LOOK is rebindable and
existing custom middle-button bindings are preserved.

Player build, native controls/input/aim suites, 120 Python input/profile tests
and private 60/120 routes passed, including repeated release while continuously
moving the mouse. [Note 283](283-d10e-free-look.md) retains evidence and limits.
Implementation, tests and documentation commit/push authorized as MusicMonsterMod.
D08K12 crouch running remains Todo after D18 follow-ups. No next job started.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D10E release steering correction

User reported intermittent loss of mouse steering after free look. Reproduced:
continuous mouse input replenished the return offset indefinitely while gameplay
yaw stayed fixed. Release now restores steering immediately and decays only the
remaining visual offset. Private 60/120 runs pass three repeated releases with
continuous mouse motion; a native regression checks first-update steering and
return completion. [Note 283](283-d10e-free-look.md) records the cause and evidence.
Rebuilt candidate remains Needs playtest; no commit/push.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D10E free-look candidate; D08K12 queued

D10E is Needs playtest. Hold middle mouse in third person to inspect while
movement, facing and fire retain their pre-orbit direction; release/V eases back.
Crosshair hides during inspection. FREE LOOK is rebindable; schema 54 preserves
custom middle-button bindings. Ground locomotion only; other camera owners clear
inspection. Build, native controls/input/aim suites and 120 Python tests pass;
private 60/120 gameplay evidence and limits are in [note 283](283-d10e-free-look.md).
Human motion/feel acceptance remains open. No framework edits, commit or push.

D08K12 crouch running is Todo after D18's remaining follow-ups. Support both
Ctrl and C via configured run/crouch actions, preserve crouch clearance/animations
and ledge walk-offs, and test vent traversal and blocked standing when selected.
No crouch-run implementation started.

Launch from the workspace root: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D21 accepted and closed

User accepted the completed SOUND menu and HELD CROUCH behavior and explicitly
authorized closeout. D21 is Done. SOUND provides Master, Sound Effects, Music,
Speech and stereo/mono mode with confirm/cancel/defaults and persistence.
C toggles crouch; Ctrl or Space cancels it and stands Duke up where there is
room. The canceling hold is consumed; fresh Ctrl crouches and fresh Space
jumps. Both actions remain configurable. No accessibility panel was added;
VIEW BOB remains in GAMEPLAY and Vanilla keeps its existing play behavior.

Build, native SDL regression, 118 Python input/profile tests and private live
menu/input checks passed. User acceptance supplies the final playtest decision.
Note 282 retains the test evidence and historical iterations. D18 remains Done
as accepted research; its separate implementation jobs are unchanged.
Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D21 Space exits HELD CROUCH

Space now cancels C's crouch toggle and stands Duke up where there is room,
without jumping. The canceling jump hold is consumed until release; a fresh
press jumps normally. This follows the configurable JUMP binding. Ctrl's
previous cancellation remains intact. SOUND is unchanged.

Player build, native SDL regression and fourteen Python input/profile tests
pass. Private real-SDL gameplay verifies standing idle throughout the consumed
Space hold and jumping on the next press, alongside C/Ctrl/pause/load regression.
Ready for user playtest; no closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D21 Ctrl cancels HELD CROUCH

At the user's request, pressing Ctrl while C has crouch latched now clears
that latch and stands Duke up when there is room. The canceling hold stays
consumed until release; the next Ctrl press works as momentary crouch again.
This follows the configurable CROUCH binding, including mouse bindings.
Player build, native SDL input suite, fourteen Python tests and private real-SDL
gameplay checks pass, including remaining upright while Ctrl stays down and
normal crouch on the next press. SOUND remains user-accepted and unchanged.
The new cancellation is ready for user playtest; no closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D21 HELD CROUCH corrected to toggle

User accepted SOUND, then clarified that C should keep crouch after release.
C now toggles the stance; Ctrl remains momentary. HELD CROUCH remains the label,
with explicit toggle help. Pause preserves the toggle; load/death/rebinding and
swim/jetpack/unsupported traversal clear it. Sound code unchanged.

Build, native SDL input regression, fourteen Python input/profile tests and
private real-SDL gameplay checks pass. Note 282 records the corrected candidate
and boundaries. C correction Needs playtest; no closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py` from the workspace root.


## 2026-10-27 - D21 candidate ready for playtest

SOUND is recomp-owned in the accepted menu style: Master, Sound Effects, Music,
Speech and Mode. Confirm applies/saves, Cancel discards, Defaults resets draft.
C is the configurable CROUCH 2 held input alongside Ctrl. No accessibility
panel or other proposed accessibility features were added.

Build, 118 Python tests, native SDL input suite, pause 60/120 and title 120
captures, native gain/persistence/load checks and private real SDL crouch checks
pass. Actual listening and broader audio-transition coverage remain open.
D21 is Needs playtest; note 282 has details and the candidate fingerprint.
No player saves/cards touched, framework changes or commit/push.
Launch from workspace root: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D21 scope correction

D21 now covers only the reworked SOUND menu and configurable C held crouch.
The accessibility panel proposal is withdrawn; VIEW BOB stays in GAMEPLAY.
No crouch toggle, text sizing or subtitle work. Sound-only preview revised
at the same standalone link. Note 282 records source findings, including
C binding restrictions and four-slider replay storage considerations.
Design/source investigation only; no gameplay changes, build, commit or push.


## 2026-10-27 - D18 complete; D21 design kickoff

D18 is Done by explicit user acceptance of its completed research scope.
Note 281 retains unverified listening/sync, desktop/window-close and natural
ending routes as evidence limits; these no longer block D18 completion.
D21 is In progress: initial accessibility/sound research and interactive
preview requested. Note 282 records existing controls, proposed scope and
the D18B dependency loop. No gameplay changes, build or launch. No commit
or push authorized in this session. Existing framework changes preserved.


## 2026-10-27 - D18 reliability session closeout authorized

User requested closeout after the previous session clear.
The delivered D18 investigation, diagnostic runner and D10E/D18F backlog intake
are locked in for commit/push as MusicMonsterMod. D18 remains Needs playtest:
listening/sync, real desktop display/window-close and natural ending routes
remain unverified. D10E and D18F remain Todo; no next implementation started.
Note 281 preserves the measured results and unresolved offscreen starvation.
Closeout verification: four FMV poll/DMA math tests, runner syntax and CLI help
pass. Framework export is unchanged and applies cleanly to the pinned dependency.
No new build or game launch; player saves/cards remain untouched.
Launch from the workspace root: `python3 recomp/tools/local/run.py`.

## 2026-10-27 - D18F recomp-owned FMV playback queued

D18F is Todo, backlog only: preserve original movies while giving the recomp
ownership of timing, presentation and audio, with an optional replacement/mod
asset interface. Scope and acceptance are on the job board, grounded in note
281. No implementation started; D18's outstanding playtest checks remain open.


## 2026-10-27 - D18 reliability findings ready for playtest; D10E queued

D10E is Todo only: optional held middle-mouse third-person free look, inspired
by @vakho10's GitHub issue #1. Input/camera/movement/aiming ownership inspected;
no camera implementation started. D18 is Needs playtest.
[Note 281](281-d18-fmv-reliability.md) records all eight native-table clips,
private playback/skip/quit routes, cadence, seek/read and audio counters.
Listening/sync, real desktop fullscreen/window-close and natural ending routes
remain open. Both profiles reached fresh gameplay and resumed music; Modernized
offscreen gameplay showed output starvation, documented without a desktop
regression/cause claim. No gameplay or decoder changes; diagnostic runner added.
No player saves/cards touched; no commit/push authorized.


## 2026-10-27 - D17AB accepted and closed

D17AB is Done. User accepted. Mirror cloud/HUD/palette
fixes accepted; implementation, tests and documentation commit/push authorized.
[Note 280](280-d17ab-mirror-rendering.md) retains packet-lifetime diagnosis,
old/fixed comparisons, 60/120 evidence and verification limits. Earlier candidate
entries are historical. No new build, game launch, framework edits or next job
during closeout. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D17AB clouds traced; Needs playtest

Pre-fix/sky-off/fixed comparisons identify overhead sky triangles as another
manifestation of premature deferred-packet arena reuse. Fixed trace has zero
rapid weapon-to-sky address reuses (old: 14), with normal sky emission retained.
Mirror 4x 60/120, sky suite and bounded outdoor 120 checks pass. Existing candidate
unchanged; no new sky-source or framework edits. Earlier open-cloud entries are
historical. [Note 280](280-d17ab-mirror-rendering.md) records evidence and limits.
User playtest pending; no acceptance closeout, commit or push.
Launch from workspace root: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D17AB mirror investigation and corruption candidate

In progress. New selected job covers slot-5 indoor sky/clouds, close-range HUD
loss and freezer jump/fire palette corruption. A pending-viewmodel packet arena
reset defect is reproduced and guarded; build, old-fail/new-pass regression and
Original/Corrected near suites pass. Private 60/120 candidate captures and verified
120 freezer stress/reload avoid the reproduced corruption. Cloud cause and full
HUD-transition acceptance remain open. [Note 280](280-d17ab-mirror-rendering.md).
No acceptance closeout, commit or push. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D19Q4 accepted and closed

D19Q4 is Done. User accepted. Implementation, tests,
framework patch, manual and documentation commit/push authorized. Saved overwrite
text and restored-inventory flashes are fixed in the accepted candidate.
[Note 279](279-d19q4-load-ui-flashes.md) retains the 60/120 load-route evidence,
regression results and verification limits. Earlier candidate entries below are
historical. No new build, game launch or next job during closeout.
Launch from the workspace root: `python3 recomp/tools/local/run.py`.


## 2026-10-27 - D19Q4 load UI candidate

D19Q4 is Needs playtest. Reproduced two separate causes: saved overwrite-dialog
VRAM presented during auto-resume, and inventory restoration announced as a new
selection. Candidate waits for a fresh gameplay frame and clears old inventory
feedback across successful loads. Private 60/120 LOAD GAME/F9/F7, paused/repeated
loads, movement and later pause/resume pass; deliberate confirmations and bracket
browsing remain. Native inventory/controls and D37A checks pass; Vanilla pause and
statistics preserved. Framework patch exported and clean-pin verified.
[Note 279](279-d19q4-load-ui-flashes.md) records evidence and limits.
Awaiting user acceptance. No closeout, commit or push. Launch from workspace root:
`python3 recomp/tools/local/run.py`.


## 2026-10-27 - PRIV01 privacy cleanup accepted

PRIV01 is Done. User accepted the cleanup and explicitly authorized closeout,
commit and push. Removed 311 username occurrences from 85 tracked files,
including Markdown, JSON reports and two Blender assets. Updated AGENTS.md,
Claude and Cursor guidance plus the locally installed Codex continue skill.
CI now rejects literal personal home paths in tracked text and binary content.
Tracked byte scan, repository hygiene, JSON validation and Blender loading
passed; no gameplay changes or build required. Existing Git history is retained
by user decision. Existing submodule working changes remain untouched.


## 2026-10-27 - D16 bounded texture foundation accepted

The user accepted the visible club replacement and all D16 work, then explicitly
authorized commit and push. D16 is Done at the demonstrated foundation scope:
capture/export -> editable Photon art -> compile -> original/HD replacement.
Existing fallback, identity and save/load evidence stands; no broader campaign
coverage is claimed. Scripting/modding, new material assignment, animated/cutout
coverage and optional palette-constrained exports are future work, not remaining
acceptance requirements. Replacement RGB is not quantized to the original CLUT;
native cutout/blend classification and lighting remain in charge.
[Note 278](278-d16-texture-foundation.md) records the workflow and limitations.
Retail-derived artwork, captures and private saves remain local.


## 2026-10-27 - D16 real texture specimen ready for review

D16 is Needs playtest for its bounded first candidate. Exact DB00A.RAW source
and palette were captured, edited in Photon and replaced in game at 40x40 and
160x160. Interactive evidence: `recomp/analysis/d16-texture-foundation/texture-proof.html`.
Editable source and all retail-derived evidence stay local. [Note 278](278-d16-texture-foundation.md)
records commands, identity/invalidation rules, tests and coverage limits.
Build, 201 tests (2 skipped), runtime checks and clean-pin patch verification
pass. Private 60/120 checks cover the sample, palette/missing-file fallback and
save/load restoration. One-region RGB-only OpenGL foundation; broader coverage
and user visual acceptance remain. No acceptance closeout, commit or push.
Normal launch: `python3 recomp/tools/local/run.py`; original textures unless
the one-launch `DNTTK_TEXTURE_SAMPLE` variable is supplied (see note 278).


## 2026-10-27 - D16 scope revised; not started

D16 remains Todo, now "Texture manipulation and replacement foundation". User
wants the technical door opened for texture edits/replacements, demonstrated by
a controlled small Photon-authored example. Research texture identity/lifecycle
and preserve native palette, animation, transparency and reuse behavior. A
modding pipeline, full HD pack and user-facing mod tools are outside this job.
See the canonical D16 acceptance criteria in `MODERNIZATION_JOBS.md`. This was
backlog scoping only; no implementation, build, launch, commit or push.


## 2026-10-26 - D36H2 accepted and closed

D36H2 is Done. User accepted. Both Buffalo grip corrections
are accepted; implementation, tests, manual and documentation commit/push
explicitly authorized. [Note 277](277-d36h2-buffalo-grip.md) retains measured
ordering evidence, 60/120 checks and coverage limits. Accepted executable:
`360debe3975119f1f57a121f8173e5fd7ccbf58bf4c11df35d753e80703b987b`.
No new build, launch, framework edits or next job during closeout.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H2 right-wrist running candidate

Left-hand fix accepted. The selected running follow-up is Needs playtest.
The forearm cuff immediately below the right glove rolled against the stock;
record 6 now uses its ready right-chain relationship during native running.
Right-hand/weapon anchor, left grip and reload stay unchanged. Build and
controls/aim/near suites pass, including new cuff/transition/replay tests.
Private 60 trace and 120 running/fire/load/view checks are in
[note 277](277-d36h2-buffalo-grip.md), with coverage limits. Test running,
turning, strafe and fire/reload with weapon 9. All private processes stopped.
No acceptance closeout, commit or push. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H2 left-hand grip candidate

Needs playtest. Left/right turning reproduced a glove/rifle painter-order
reversal. A six-unit support-grip seating adjustment removes the measured
reversal; accepted rifle lift/cock/return and right grip remain unchanged.
Build and controls/aim/near suites pass; private 60/120 turning, reload and
mid-reload save/load checks completed. [Note 277](277-d36h2-buffalo-grip.md)
records bounded visual evidence and remaining coverage limits. Test weapon 9,
turn left/right while watching the left glove, then fire/reload and crouch.
No acceptance closeout, commit or push. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D07G accepted and closed

D07G is Done. User accepted. Windowed crosshair
readability is accepted; implementation, manual and documentation commit/push
explicitly authorized. [Note 276](276-d07g-crosshair-scaling.md) retains build,
aim/UI tests, 36 measured capture checks and remaining platform coverage limits.
No new build, game launch or next job during closeout.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D07G crosshair scaling candidate

Needs playtest. Crosshair scaling now follows fitted game-picture height with
a crisp 18-pixel minimum and fractional growth at larger sizes. OpenGL and
SDL3/software window/aspect checks pass; aiming and visibility behavior retained.
Build, native aim suite and 10 UI art tests pass. Framework patch exported and
checked against the pinned dependency. [Note 276](276-d07g-crosshair-scaling.md).
User should compare small windows, resizing and fullscreen, and I off/on.
No acceptance closeout, commit or push. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D35J5 accepted and closed

D35J5 is Done. User accepted. Frozen first-person
blue vision is accepted; implementation, tests, manual and documentation
commit/push explicitly authorized. [Note 275](275-d35j5-frozen-first-person.md)
retains the tested 60/120 slot-11 route, renderer workaround and coverage limits.
No new build, game launch, framework edits or next job during closeout.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D35J5 frozen first-person candidate

Needs playtest. Slot 11 reflected shots now retain first person with blue vision;
native frozen restrictions and thaw remain authoritative. Final build, native
controls/aim/near suites, 36 profile tests and private 60/120 lifecycle checks pass.
Modernized now uses the existing mixed ordered GL path at native rates too, to
preserve frozen HUD icons. Its isolated-path root cause remains unresolved.
Death/continue, water/gas and broad renderer regression coverage remain limited.
[Note 275](275-d35j5-frozen-first-person.md) records evidence and limitations.
Load UI slot 11, keep aim and shoot. No commit/push or acceptance closeout.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D08A31 closed with no action required

D08A31 is Done by explicit user direction, closed with no action
required. Physical Left Shift+W+1/2 input loses number
presses and delivers unexpected Shift releases; the user reports the same
failure in EDuke. Right Shift and RUN MODE work. Specific keyboard/host cause
remains unconfirmed. [Note 274](274-d08a31-running-number-keys.md).
Temporary tracing/test additions removed; normal player rebuilt. No gameplay,
binding, Vanilla or framework changes. Documentation closeout and commit/push
authorized. Diagnostic session stopped; no next job started.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36K1 accepted and closed

D36K1 is Done. User accepted. Unarmed jetpack arm continuity
is accepted; implementation, tests, manual and documentation commit/push
explicitly authorized. [Note 273](273-d36k1-jetpack-arms.md) retains verification
limits; earlier candidate entries are historical. Accepted executable:
`1af5089a7d377ae6480dadfd496a97724797f743e538259ca29b3cd18c430427`.
No new build/game launch, framework edits or next job during closeout.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36K1 unarmed jetpack arms candidate

Needs playtest. Native flight arms now share safe world clipping, preventing
whole-arm rejection while hands remain drawable. Native flight poses and ground
arm lowering are preserved. Build and controls/aim/near suites pass; private
60/120 movement, switching, view and save/load checks pass. Deep-pitch backward
flight captures show connected forearms. [Note 273](273-d36k1-jetpack-arms.md)
records evidence and limits. Candidate:
`1af5089a7d377ae6480dadfd496a97724797f743e538259ca29b3cd18c430427`.
No acceptance closeout, commit/push or framework change. Launch
`python3 recomp/tools/local/run.py`; select Boot/empty hands and first person,
fly backwards and sweep pitch. User visual acceptance remains.


## 2026-10-26 - D36H4 accepted and closed

D36H4 is Done. User accepted. Connected unarmed arms
and the substantially lowered framing are accepted. Implementation, tests,
manual and documentation commit/push authorized. [Note 272](272-d36h4-unarmed-running-arms.md)
retains bounded verification and coverage limits; earlier candidate entries
are historical. Accepted executable:
`e975163dad5028dc629fae8bf43031c0901086c7d64143f623a8345261ff60e3`.
No new build/game launch, framework edits or next job during closeout.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H4 lowered-arms revision

User requested substantially lower unarmed arms. Both connected chains now
render 120 camera-down units lower, preserving native gameplay matrices and
swing. Build and controls suite pass; private 60/120 framing, Q, switching,
crouch, load and actual view restoration checked. [Note 272](272-d36h4-unarmed-running-arms.md).
Needs playtest for height. Candidate
`e975163dad5028dc629fae8bf43031c0901086c7d64143f623a8345261ff60e3`.
No acceptance closeout, commit or push. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H4 unarmed locomotion arms candidate

Research completed and the selected fix implemented. Empty-handed arms now use
native-body safe clipping, retaining their original swing and world depth.
Build and controls/aim/near suites pass; private 60/120 captures reproduce the
floating glove before and show connected arms after, with switching, Q, crouch,
load and verified first/third restoration. [Note 272](272-d36h4-unarmed-running-arms.md)
records evidence and limits. Needs playtest: key 1/Boot, run and look slightly
down, then strafe/stop/kick/switch. No new setting required.
Candidate `f400701023c3173a1581c213566406ff629b43f800d5ce381b036ed2a96ca937`.
No framework change, acceptance closeout, commit or push.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H3 accepted and closed

D36H3 is Done. User accepted. Final running-arm motion and
support grips are accepted; implementation, tests, manual and documentation
commit/push explicitly authorized. Accepted executable:
`87994034abe221147568f74de42614cbb7221e07323bc88e8260fc3125ff0143`.
[Note 271](271-d36h3-running-arm-motion.md) retains automated/live evidence,
the corrected sparse ready-clip handling and coverage limits. Earlier candidate
entries are history. No new build or game launch for closeout, no framework
changes and no next job started. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H3 revision 3 Energy support grip

Needs playtest. User reports only Energy Weapon 7's left-hand placement remains.
Its support now uses the firing grip during idle/run as well, retaining the
leftward clearance. Other weapons and the right-hand/weapon anchors are unchanged.
Build and the owned-data controls suite pass; [note 271](271-d36h3-running-arm-motion.md)
records private visual evidence and limits.
Candidate `87994034abe221147568f74de42614cbb7221e07323bc88e8260fc3125ff0143`.
Launch `python3 recomp/tools/local/run.py`, select 7, and compare idle/run/fire.
No acceptance closeout, commit/push or next job.


## 2026-10-26 - D36H3 revision 2 support grips

Needs playtest. User accepts shotgun 3's first-pass look. Gatling 4 and
Freezethrower 0 now use walking left-hand grips while running, after fixing the
sparse ready-29 reference that the first pass rejected. Energy Weapon 7's left
chain moves slightly left; Flamethrower 8 keeps its firing support grip at rest
and in motion. Weapon/right-hand anchors and native events remain unchanged.
Player build and controls/aim/near suites pass; private 60/120 visual checks and
4/0 replay sequences pass within the limits in [note 271](271-d36h3-running-arm-motion.md).
Candidate `fe66b625acd263957cd2e24cf27a535ec0c019cc7a85879118bf9f6b5ee64faf`.
Launch `python3 recomp/tools/local/run.py`; review 4/0 running grips, 7 clearance,
and 8 idle/run/fire grip. No commit/push, acceptance closeout or next job.


## 2026-10-26 - D36H3 running-arm candidate

D36H3 is Needs playtest. The five reported two-handed families retain a small
amount of native running motion while their display arms stay close to the ready
grip. Weapon framing, camera bob, native gameplay/events and the accepted Gatling
contact remain intact. Build and controls/aim/near native suites pass; private
60/120 captures cover base/upgrades, replay and bounded lifecycle regressions.
[Note 271](271-d36h3-running-arm-motion.md) preserves evidence and limits.
Candidate `4772a51eb00eab1adf1d40246c4dc4d37f1f2c5114b18cf5dcf64a4e05a2394a`.
User visual acceptance pending; no commit/push or next job started.
Launch `python3 recomp/tools/local/run.py`, use first person, keys 3/4/7/8/0,
and judge running/strafe/start-stop motion, then firing and switching.

## 2026-10-26 - D08A30 accepted and closed

D08A30 is Done. User accepted. Reversed weapon-wheel
direction is accepted: up = next, down = previous. Implementation, input tests,
manual and documentation commit/push explicitly authorized.
Accepted executable: `baab7c72704d40e84557544a2f34abd43153577b0f64670006de7b63c7865b84`.
The board's D08A30 work log preserves automated/live evidence and limits.
Earlier candidate/backlog entries are history. No new build or game launch
for closeout, no framework changes, and no next job started.
Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D08A30 wheel direction candidate

D08A30 is Needs playtest. Captured gameplay wheel up now selects next and down
selects previous. Keyboard actions, Alt-wheel and weapon safety are unchanged.
Player build and native input/controls/aim suites pass; private offscreen
120-setting checks cover both directions idle, running in both views, flying
and swimming (including the underwater availability filter). See the D08A30
work-log entry in MODERNIZATION_JOBS.md for evidence and limits.
Candidate: `baab7c72704d40e84557544a2f34abd43153577b0f64670006de7b63c7865b84`.
Player files preserved; runs stopped. No commit/push or next job started.
Launch `python3 recomp/tools/local/run.py` and check both directions while
standing and running, including RUN MODE. Earlier backlog entries are history.


## 2026-10-26 - D08A29 accepted and closed; D08A30 backlog

D08A29 is Done. User accepted running weapon selection and explicitly authorized
lock-in/closeout, including implementation and documentation commit/push.
Accepted executable:
`01dfa5416a79dc5858c5665786216010b6abc4b2824f15085c88d592636a2233`.
[Note 270](270-d08a29-running-weapon-selection.md) retains the test evidence and
scripted wall-stop/remote coverage limits. Earlier candidate entries are history.
D08A30 is Todo: wheel up selects next, wheel down selects previous. Backlog only;
current wheel mapping remains unchanged, and no next implementation started.
No new build or game launch during closeout. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D08A29 candidate ready for playtest

Two-handed run-ready upper loops 18/19 were missing from shortcut eligibility
and equipped-weapon history. Added them using the original native switch path,
with a guard for the verified handler. Build, controls/input/aim suites and
bounded 60/120 live checks pass; existing unsafe-state gates remain. See
[note 270](270-d08a29-running-weapon-selection.md) for evidence,
wall-stop limitations and inconclusive live remote switch-out coverage.
D08A29 is Needs playtest. No commit/push or next job started.

Launch `python3 recomp/tools/local/run.py`. Candidate binary
`01dfa5416a79dc5858c5665786216010b6abc4b2824f15085c88d592636a2233`.

## 2026-10-26 - D36H1 accepted and closed; new backlog

D36H1 is Done. User accepted the grip and authorized lock-in/closeout, including
implementation and documentation commit/push. Accepted binary:
`8783c0b34f51f73255a0dcf5192dbff00ccd392ad0906009b1b86dd47ffe51a3`.
[Note 268](268-d36h1-gatling-grip.md) preserves test evidence and coverage limits.
New Todo jobs: D08A29 wheel weapon selection while running, D36H3 restrained
running weapon/hand motion (keys 3/4/7/8/0), D35J5 frozen first-person blue vision.
[Note 269](269-running-weapons-and-frozen-view-intake.md) records the authorized
small source investigation; no live reproduction or implementation of these jobs.
Earlier D36H1 candidate entries are historical. No new build or game launch.
Launch `python3 recomp/tools/local/run.py`. No next implementation started.


## 2026-10-26 - D36H1 Gatling underside grip candidate

D36H1 is Needs playtest. A small display-only support-hand displacement closes
the idle gap without moving the weapon/right hand. Build and native controls,
aim and near suites pass; private 60/120 captures cover base/upgrade, crouch,
look, firing/return, switch/load, flight and swimming. Actual view toggle checked
in the swimming harness. See [note 268](268-d36h1-gatling-grip.md) for limits.
Candidate: `8783c0b34f51f73255a0dcf5192dbff00ccd392ad0906009b1b86dd47ffe51a3`.
Player files preserved; diagnostic runs stopped. No commit/push or next job.
Launch `python3 recomp/tools/local/run.py`; first person, key 4, judge idle
underside contact and fire/return. D36H2 remains Todo.


## 2026-10-26 - D17Z and D17AA accepted and closed

D17Z and D17AA are Done. The user accepted both fixes and explicitly requested
lock-in and closeout. D19Q3 is Done per the earlier completion correction.
Accepted executable: `9342a18490c3b9304371f3f2d2d3cabce077f000a13465f326b1392ebfa9eb32`.
Native UV mapping and scenery ordering fixes, regression tests and documentation
are included in the authorized commit/push. See [note 266](266-d17z-medieval-wall-textures.md)
and [note 267](267-d17aa-wall-block-ordering.md) for diagnostics and limitations.
The user accepted the gameplay result; the scripted push/pull attempt itself
remains inconclusive. Earlier candidate/pending-closeout entries are historical.
No next job started. Launch `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D17Z accepted; D17AA wall tear candidate

User accepted D17Z as working perfectly; its closeout remains pending explicit
instruction. D17AA was then created and implemented at the user's request.
The updated slot-12 block side was sorting over a native wall during approach.
Safe, opaque, noncompact scenery now retains native face ordering while keeping
host clipping/depth. Private 60/120 approach, retreat and turn checks pass, as do
native packet regressions, sky and repository checks. Original-texture packet
output is unchanged. D17AA is Needs playtest; actual push/pull remains unverified.
See [note 267](267-d17aa-wall-block-ordering.md). Candidate executable:
`9342a18490c3b9304371f3f2d2d3cabce077f000a13465f326b1392ebfa9eb32`.
Launch `python3 recomp/tools/local/run.py`, load slot 12 and step forward, then
approach/retreat past the block. Player files preserved; no commit/push.
The older candidate entries below are historical. D19Q3 remains Done.


## 2026-10-26 - D17Z candidate ready for corridor review

D17Z is Needs playtest. Corrected-texture world quads retain the native 1-2
triangle split before near clipping, avoiding wall UV remapping at takeover.
Build/native regression and private 60/120 corridor checks pass; Original-texture
packet output and matching Original/Vanilla captures are unchanged. See
[note 266](266-d17z-medieval-wall-textures.md) for evidence and coverage limits.
Candidate: `0d8950aca24488efa223b7238f169762409180564e5c714fbb739d7b691093cd`.
Launch `python3 recomp/tools/local/run.py`, load current slot 12 and walk/back/turn
through the medieval corridor. Compare `research/screencaps/medieval-glitch-wall.mp4`.
Player files preserved. No framework edits, commit/push or next job. D19Q3 is Done
on the user's explicit completion correction below.

## 2026-10-26 - D19Q3 completion correction

D19Q3 is Done. User confirmed it was already completed and requested the board
correction. Earlier Needs playtest entries are historical. No new validation
or build; D17Z remains active. No commit/push requested.

## 2026-10-26 - D08A28 accepted; native mesh style foundation

D08A28 is Done. User accepted revision 5 and explicitly
requested documentation and closeout. [Style guide 265](265-native-mesh-art-style.md)
is the required starting point for future custom mesh art; [note 264](264-d08a28-biomask-ps1-authenticity.md)
records the revision history and bounded validation. Accepted source:
`recomp/assets/models/biomask/ps1/`; 184 triangles / 90 emitted, effective 32x16
art regions, 48 source RGB colors, dark five-sided tubing and Buffalo-barrel
steel gradients. Both exporters need explicit `--asset-dir` for this revision.
Original high-detail source remains restorable. Current executable SHA256:
`93cf0b9bbe3c88cd26ab3ec131ac5dd3923698feacef39a5c477bcf51a526c89`.
Build/native and private Buffalo comparison checks pass; earlier lifecycle,
lighting, save-load, software and Vanilla evidence retains its recorded limits.
No other job started. D36H1/D36H2/D17Z remain Todo. For the eventual D17Z fix,
remind the user of `research/screencaps/medieval-glitch-wall.mp4` for comparison.

## 2026-10-26 - D08A28 dark pump tubing and painted steel

User requested darker Buffalo-pump-style tubing and stronger Flamethrower-style
metallic textures. Current texture pass uses the pump's four near-black grays,
narrow painted groove highlights, stepped steel bands, dark recesses and scuffs.
Exported geometry/UVs/face colors are byte-identical to the preceding five-sided
plain-tube revision. Slot-3 allocation fix retained. Build/near suite, private
120 load/warm/cross-level restoration, 60 weapon comparisons, native lighting
and software smoke pass. [Note 264](264-d08a28-biomask-ps1-authenticity.md) has evidence.
Candidate: `bf1f526dfe23c6feb5847dbab6313ee16b89a5a23eb24d1492195c8c746067cd`.
Needs playtest. Original asset and player files preserved; diagnostic games stopped.
No commit/push. Launch `python3 recomp/tools/local/run.py`; first person, B mask.

## 2026-10-26 - D08A28 plain five-sided tube and texture revision

User rejected the ribbed/flat-grey demake. Current candidate has plain pentagonal
constant-radius tubes with no geometric ridges, Buffalo-grip-inspired painted
bands, and Flamethrower-inspired metal edge/recess detail. 184 source / 90 emitted
triangles; existing 256x128 runtime atlas, original coarse texture art. Slot-3
startup-allocation fix retained. [Note 264](264-d08a28-biomask-ps1-authenticity.md)
records the revised art and tests. Build/native/save recovery, private slot-3
warm/cross-level reloads at 120, reference captures at 60, lighting and software/
Vanilla smokes pass. Original source and player files preserved.
Candidate: `f65e677e517829f5af253c71bc383eff4112e56a4734e1894f10e22cd68f3ad7`.
Needs playtest; no commit/push. Launch `python3 recomp/tools/local/run.py`, P first
person, B to equip a charged mask. D36H1/H2/D17Z remain Todo.

## 2026-10-26 - D08A28 missing mask on slot-3 load fixed

The user saw no mask. Reproduced with a private copy of current UI slot 3:
active mask and valid draw gate, but late DMA allocation failed after the saved
allocation tail had filled the aperture. Mask packets now reserve their existing
buffer at startup before loads. Old animation layouts still use D37A recovery;
GPU clearing and player saves remain unchanged. Native suites and new startup/
snapshot regressions pass; private slot-3 and 120-setting warm/cross-level reloads
show the revised mask with zero replay failures. [Note 264](264-d08a28-biomask-ps1-authenticity.md)
records the missed coverage and correction. Candidate:
`2c86ce64a4ddfa42a6d7fa7d45aedef342c105b9ccb0480ac07e84dc6cbe549e`.
Needs playtest; no commit/push. Launch `python3 recomp/tools/local/run.py`, load
slot 3, first person and B to equip. No save recreation needed.

## 2026-10-26 - D08A28 PS1 biomask revision ready

D08A28 is Needs playtest. The user selected implementation.
Separate Blender revision has 488 triangles (was 2400), five broad
six-sided hose ribs, coarse original texture art and balanced UV density.
Accepted model/atlas/generator remain intact, with rollback commands in the
revision README. [Note 264](264-d08a28-biomask-ps1-authenticity.md) records original
weapon measurements, comparisons and validation limits. Build, native suites,
60/120 private lifecycle, gas lighting, software/Vanilla and save recovery pass.
Candidate: `666587f7aef9cc24ffa9c404352e27dc2e0096dd1d602a4c0595b4cb08db31ce`.
Player files preserved; diagnostic games stopped; existing framework untouched.
Human artistic acceptance remains. No closeout, commit or push. D36H1/H2/D17Z
remain Todo. Launch: `python3 recomp/tools/local/run.py`; P first person, B mask.

## 2026-10-26 - Bio Mask PS1 authenticity job scoped

D08A28 is Todo. [Note 264](264-d08a28-biomask-ps1-authenticity.md) records the
user's full demake direction and initial asset/pipeline inspection: preserve the
accepted model, study Energy/Flamethrower/Buffalo references, then simplify geometry
and match apparent texel density through the existing Blender workflow. In-game
comparisons and lighting/runtime regression evidence are required for acceptance.
Implementation selection pending clarification. No model/texture/runtime edits,
build, Blender run, game launch, commit or push. D36H1/H2/D17Z remain Todo.

## 2026-10-26 - Three visual follow-ups researched, implementation unstarted

D36H1 (Gatling underside support grip), D36H2 (Buffalo grip-area flicker) and
D17Z (current slot-12 medieval corridor wall glitch) are Todo. User requested
research and backlog creation only, explicitly no implementation. [Note 263](263-weapon-grips-and-medieval-wall-intake.md)
records inspected source, accepted baselines, reviewed user-video samples,
uncertainties and separate acceptance/regression plans. No new live reproduction
or root-cause proof. No code changes, build, launch, player-file writes, commit
or push; existing framework modifications preserved. D36L remains unselected.
When D17Z is fixed, remind the user in the playtest handoff and closeout that
`research/screencaps/medieval-glitch-wall.mp4` remains available for comparison.
Reproduction route: private copy of current UI slot 12, walk down the corridor.

## 2026-10-26 - D36K accepted and closed

User confirmed the fix and accepted. D36K is Done. The
traversal/special-action coverage and the slot 12 swimming backpack correction
are accepted. Only the mapped backpack joint is hidden during the effective
first-person swimming draw; native motion and third-person presentation remain.
[Note 262](262-d36k-traversal-presentation-coverage.md) preserves the coverage,
regression evidence and bounded limits. Accepted executable:
`ba5f474f1af044de08ca9e71691d6e32eb766d4b86ae5dfc974814377f7de803`.
Implementation, tests and documentation closeout, commit and push are authorized
as MusicMonsterMod. Existing framework edits remain untouched. No rebuild,
game launch or player-save/settings writes during closeout. D36L remains
unselected; D19Q3 remains Needs playtest. No next job started.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-26 - D36K swimming backpack correction ready

D36K is Needs playtest for the user's slot 12 retest. The sole reported critique
in `backpack.mp4` reproduced during submerged up/down movement with downward
look. The candidate hides only the mapped backpack joint during the effective
first-person swimming draw; third person, reflection, flight, movement and
weapon presentation retain their existing behavior. [Note 262](262-d36k-traversal-presentation-coverage.md)
records source ownership, the baseline/candidate comparison, native regressions,
60/120-setting private runs, view switching and save/load. Build and tests pass;
120 replay recorded zero failures. All 42 intake player-save/card/settings/patch
files retain hashes/mtimes. Diagnostic games stopped; framework edits untouched.
Candidate: `ba5f474f1af044de08ca9e71691d6e32eb766d4b86ae5dfc974814377f7de803`.
No acceptance closeout, commit or push; D36L remains unselected.
Launch: `python3 recomp/tools/local/run.py`; load slot 12, P first person,
dive and move up/down while looking down.

## 2026-10-26 - D36K coverage ready for visual review

D36K is Needs playtest for human motion/appearance acceptance. The selected
traversal/special-action coverage pass found no new demonstrated presentation
defect requiring a gameplay change. Accepted D36J executable remains
`1f4ee0da21ddc0e5659a17dfaad8d80b8ccf0a9b1cf86dd681e1fd061e11b6d2`.
[Note 262](262-d36k-traversal-presentation-coverage.md) records natural 60/120
routes, both action choices/global Third Person, 240-setting stress, Vanilla
smokes, native use, swimming/water exit, flight, gas/gadgets and death/Continue.
Failed short-tap, wrong-save and premature menu attempts are explicitly excluded;
rare selector/script/costume cases remain named. Native controls/input/aim/near
and D37A save-restoration tests pass. All 43 intake files retain hashes/mtimes;
all diagnostic games stopped. Existing framework edits are untouched.
No gameplay/asset/save-format/player-setting changes, player-binary rebuild,
acceptance closeout, commit or push. D36L remains unselected; D19Q3 remains
Needs playtest. No next job started.
Launch: `python3 recomp/tools/local/run.py`; P changes view. Review traversal
and special-action motion using the existing saved preferences.


## 2026-10-26 - D36J accepted and closed

User accepted. D36J is Done. The accepted result uses
Duke's actual plain left leg for Q, without a holster; door 116 retains its
separate right-leg presentation. Native body clipping/fade corrections and
unchanged kick gameplay are included. [Note 261](261-d36j-body-and-kick.md)
preserves the revision history, verification and bounded coverage limits.
Accepted executable: `1f4ee0da21ddc0e5659a17dfaad8d80b8ccf0a9b1cf86dd681e1fd061e11b6d2`.
Implementation, tests and documentation commit/push are authorized as
MusicMonsterMod. D37A is Done by separate full user playtest acceptance;
D19Q3 remains Needs playtest. D36K/L remain unstarted. No next job started.
No build, launch or player-file writes during closeout; existing framework
changes remain untouched. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-26 - D36J revision 2: plain left-leg Q (Needs playtest)

User clarified that Q should use the plain left leg, without the right leg's
holster. The prior candidate's right-leg choice is rejected and superseded.
Q now uses actual costume-specific left-leg parts 1-4, retargeted to the
existing display motion. Right leg/attachment stay native during Q; door 116
keeps its separate right-leg presentation. Body clipping/fade and kick
damage/timing are unchanged. Build and full controls suite pass; reviewed
Boot/pistol/Gatling/RPG captures show the plain leg. Note 261 records revision
evidence. User visual acceptance remains; no commit/push requested.
Candidate: `1f4ee0da21ddc0e5659a17dfaad8d80b8ccf0a9b1cf86dd681e1fd061e11b6d2`.
Launch: `python3 recomp/tools/local/run.py`; P first person, Q kick.

## 2026-10-26 - D36J body/kick candidate (Needs playtest)

Native locomotion legs now reach safe polygon clipping and retain world depth;
the close-camera fade is corrected without removing intentional effects.
The kick thigh retains natural orientation, with part 21 attached to its
moving hip. Q damage/timing, door events, accepted guns, save layout and Vanilla
remain unchanged. Build, controls/input/aim/near suites and D37A recovery pass.
Private 60/120-setting captures, physical P switching, save/load and bounded
cost/replay evidence are in [note 261](261-d36j-body-and-kick.md). User visual
review and the named broader coverage remain. D36K/L are unstarted.
D37A is Done on the user's full playtest acceptance; D19Q3 remains Needs playtest.
Candidate: `9186ed9531217dcedaeb9da3c410290649609565d33650e0a250403602563a61`.
No commit/push or D36J acceptance closeout requested. Player files preserved.
Launch: `python3 recomp/tools/local/run.py`; P first person, Q kick.

## 2026-10-26 - D37A fully accepted; D36J selected

User confirms D37A was playtested and fully accepts it. D37A is Done; note 255
preserves the existing verification and limits. D19Q3 remains Needs playtest.
D36J body/quick-kick presentation is selected and In progress under note 257.
D36K/L remain unstarted. No commit or push requested.

## 2026-10-26 - D36I accepted and closed

User confirms the arms are solid, native animation is unaffected and the result
is complete and foundational, and explicitly requests lock-in/closeout. D36I
is Done. Authored implementation, tests and documentation are authorized for
commit/push as MusicMonsterMod. [Note 260](260-d36i-interaction-arm-continuity.md)
records acceptance and preserves the bounded verification and coverage limits.
Accepted executable: `e6e6922f51217d2383d56458b31dfd2784952a4c192b6d62cf54e6b9641565ea`.
No gameplay changes, rebuild, game launch or player-file writes during closeout.
Existing framework changes remain untouched. D36J-L remain unstarted; D37A/D19Q3
retain their separate Needs playtest statuses. No next job started.
Launch: `python3 recomp/tools/local/run.py` (Modernized default; `--vanilla`
selects original play for one launch).


## 2026-10-26 - D36I interaction arm candidate (Needs playtest)

Push/Use native arms now bypass whole-joint origin rejection through the
existing guarded clipping bridge. Real matrices, native contact motion, world
occlusion and lighting are retained; D36H weapon/held-item ownership remains.
Build, controls/input/aim/near suites and D37A save-recovery checks pass. Private
slot-8 motion/depth evidence plus wheel/vending/item/ladder and save/load routes
are recorded in [note 260](260-d36i-interaction-arm-continuity.md), including
failed diagnostic attempts and bounded 60/120-setting coverage. No framework,
allocation or replay/save format changes. User motion/contact review remains.
D36J-L are unstarted; D37A/D19Q3 retain their separate Needs playtest statuses.
No acceptance closeout, commit or push authorized.
Candidate: `e6e6922f51217d2383d56458b31dfd2784952a4c192b6d62cf54e6b9641565ea`.
Launch: `python3 recomp/tools/local/run.py`. Capture is automatic; P selects
first person. Check slot 8 grab/push/reverse/release, then wheel and vending.


## 2026-10-26 - D36H accepted and closed

User accepted. D36H is Done, including
connected combat/held-item arms and the final Buffalo Rifle cocking motion.
Implementation, tests and documentation closeout are authorized for commit/push
as MusicMonsterMod. [Note 259](259-d36h-connected-arms.md) records acceptance,
passing controls/aim/clipping checks, private motion/save-load evidence and
bounded coverage. Earlier candidate entries below are historical; the first
Buffalo correction remains rejected and superseded.
Accepted executable: `db2e95b17b2faff913f4ba2893bb9d1272c6dfa3fc4d2e8c7d007de286541517`.
No gameplay changes, rebuild, game launch or player-file writes during closeout.
D36I-L remain unstarted; D37A/D19Q3 retain their separate Needs playtest statuses.
Launch: `python3 recomp/tools/local/run.py` (Modernized default; `--vanilla`
selects the original profile for one launch).


## 2026-10-26 - D36H Buffalo motion revision (Needs playtest)

The user's `research/screencaps/buffalo.mp4` rejects the previous rifle follow-up:
the gun rolls down while the support hand rises, with a reported vibrating
settle. That earlier candidate is superseded, not visually accepted.
The new display-only pose lifts the rifle and keeps the support hand beside it
for a short cocking stroke, driven by native upper-27 clip timing. Rifle pose
and recoil are interpolated in replay; the steady support grip no longer follows
independent native wrist motion. Other weapon records and Vanilla retain their
existing paths. Build and controls/aim/near tests pass. Private 60/120-setting
motion recordings show the raised cycle and stable inspected settling frames;
these are visual diagnostics, not a 120 FPS performance certification.
[Note 259](259-d36h-connected-arms.md) records evidence and remaining limits.
User visual review remains; no closeout, commit or push authorized.
Candidate: `db2e95b17b2faff913f4ba2893bb9d1272c6dfa3fc4d2e8c7d007de286541517`.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H Buffalo Rifle reload correction (superseded after video review)

User: arms were right except key 9's Buffalo Rifle stays fixed while
its hand cocks/reloads. The rifle now follows native upper-27 right-arm motion
around the accepted firing grip; idle and other weapons retain their policy.
Build and controls/aim/near checks pass, plus private standing/crouched cycles
and 120 Hz mid-reload save/load. [Note 259](259-d36h-connected-arms.md) records
the source finding, implementation and limits. Retest key 9 firing/cocking.
D36H remains Needs playtest; no closeout, commit or push authorized.
Candidate: `4cd7269e8251f99bcfb2d1ceb8c5f4b2c0d46449d61add7edbc2708b3df5afac`.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D36H connected arms (Needs playtest)

D36H candidate adds connected retail combat/held-item arms around the accepted
weapon grip, with native per-weapon support grips for two-handed weapons. Native
interaction arms remain under their existing owners. Build and controls/input/
aim/near/save-recovery checks pass; private captures verify all base records,
six campaign upgrades, held items, swimming/flight, view toggles and save/load
with the limits in [note 259](259-d36h-connected-arms.md). No replacement asset,
new guest allocation or framework edit. User visual grip/pose and continuous
motion approval remains. D36I-L unstarted; D37A/D19Q3 remain Needs playtest.
No acceptance closeout, commit or push authorized.
Candidate: `9bffb4f704fbf22c02d0b203c6995c067f18f6e237b0fdd66462b9251f1da806`.
Launch: `python3 recomp/tools/local/run.py` (automatic capture; P changes view).


## 2026-10-26 - D36G accepted and closed

User accepted. D36G is Done by user acceptance.
Implementation, regression tests and documentation closeout are authorized for
commit/push as MusicMonsterMod. [Note 258](258-d36g-limb-ownership.md) records the
shared limb ownership contract, passing checks and bounded capture evidence.
Accepted executable: `e2062e66f70eb0bbe20be9c8a7bb8bfbf9e5cf234107779d4e98dcd3c979f1d3`.
No new build, game launch or player-file writes during closeout. Existing framework
modifications remain untouched. D36H-L remain unstarted; D37A/D19Q3 retain their
separate Needs playtest statuses. User chooses the next job.
Launch: `python3 recomp/tools/local/run.py` (automatic capture; P changes view).


## 2026-10-26 - D36G shared limb ownership (Needs playtest)

User selected D36G. A shared draw-local descriptor now names limb owner, semantic
part, transform space, depth, lighting and cleanup around the existing hooks.
Existing weapon/kick/native interaction visuals and traversal-only depth bridge
are preserved. Interrupted actor/reflection boundaries and replay/load token
retirement have native tests. No new guest allocations, save/replay fields,
assets, preferences or framework edits. D36H-L remain unstarted.

Build and controls/input/aim/near suites pass; D37A save recovery checks pass.
Private 60/120 runs preserve sampled push/pull, vending, ladder, weapon and kick
presentation. Native tests cover third-person/action choices, Vanilla and lifecycle;
these are bounded checks, not whole-campaign visual certification. Player files
are unchanged and private processes stopped. See [note 258](258-d36g-limb-ownership.md)
for captures, evidence limits and the playtest checklist. D37A/D19Q3 remain Needs
playtest. No acceptance closeout, commit or push authorized.
Candidate `e2062e66f70eb0bbe20be9c8a7bb8bfbf9e5cf234107779d4e98dcd3c979f1d3`.
Launch: `python3 recomp/tools/local/run.py` (automatic capture; P changes view).


## 2026-10-26 - D36 research accepted and closed

User explicitly requested lock-in and closeout of the research, identifying it
as integral to future jobs. D36 and D36A-F are Done. The accepted
[note 257](257-d36-first-person-presentation-audit.md) is the reference for future
first-person body/arms, interactions, clipping, kick and presentation-restoration
work. Read its source catalog, evidence labels, traceability matrix and
regression contracts before implementing related changes. Existing uncertainty
and coverage limits remain; acceptance does not turn hypotheses into findings.

D36G-L remain report-only implementation proposals, not selected or started.
Suggested order remains shared ownership, slot-8 interaction continuity,
combat/item arms, body/kick and remaining visual coverage. User chooses the next
job. D37A/D19Q3 remain Needs playtest; player build is unchanged at
`736c45ab5046f640a036e119a15d4401d312361d567445ed7e60776717e2fcbf`.
Documentation commit/push closeout is authorized as MusicMonsterMod. No gameplay,
asset or framework edits, build, launch or player-file writes during closeout.
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-26 - D36 presentation audit ready for review

D36 and D36A-F are Needs review. [Note 257](257-d36-first-person-presentation-audit.md)
contains the state/source catalog, geometry and weapon matrices, current private
interaction evidence, body/kick diagnosis, architecture options, traceability and
proposed D36G-L implementation scopes. Those IDs are report-only proposals, not
selected or started jobs. Suggested order: shared ownership contract, slot-8
interaction continuity, combat/item arms, body/kick, remaining visual coverage.

Source confirms hidden combat/item arm parts, traversal-only joint-depth bridging
and an end-for-end kick-thigh workaround. Current captures and per-part depth
samples support the slot-8 and walking-leg culling diagnosis. A literal third leg,
every costume/interaction and all interruption/high-refresh combinations are not
certified. All base weapon identities and six campaign upgrade flags were checked;
Crossbow's new check is idle only. Prior functional acceptance is preserved.

No gameplay/assets/framework changes or build. All private diagnostic processes
stopped; player saves/cards/settings and executable hashes/mtimes match intake.
Current build remains `736c45ab5046f640a036e119a15d4401d312361d567445ed7e60776717e2fcbf`.
D37A/D19Q3 remain Needs playtest. No research acceptance, closeout, commit or push
is implied. Review the audit before selecting implementation work.
Launch: `python3 recomp/tools/local/run.py` (Modernized default, automatic capture).

## 2026-10-26 - D19U/D19U1 HUD shortcut backlog only

Added D19U Todo: live `-` hides status bars (existing OFF), `+` shows them (ON).
Future child D19U1 Todo adds the intermediate borderless presentation: minus steps
Full -> Borderless -> Hidden; plus reverses it. Borderless retains status contents
while removing all borders. Both remain unstarted; no source edits/build/launch.
User authorized commit/push of backlog updates, including pending D07G crosshair
scaling documentation. D19Q4 and other backlog jobs remain unstarted.


## 2026-10-26 - D07G crosshair scaling backlog only

Added D07G Todo for the user's very small crosshair in windowed mode. Completed
D08A22 (switcher/card scale from fitted game picture) is the primary prior-work
reference; its art-specific scale factor is not assumed to fit the crosshair.
See MODERNIZATION_JOBS.md for scope and acceptance. No source changes, build,
launch or investigation of the crosshair. D19Q4 also remains unstarted.
No commit/push requested for this new intake.


## 2026-10-26 - Session closeout; D19Q4 backlog only

User authorized commit/push and session closeout. Added D19Q4 Todo for intermittent
overwrite-confirmation text (wording paraphrased) and [ / ] inventory-selector
flashes on loading. No investigation, implementation, build or launch for D19Q4.
See MODERNIZATION_JOBS.md for the scoped future work. No shared cause established.
D37A and D19Q3 changes/tests/reports are included in closeout; their Needs playtest
statuses remain without asserting additional user acceptance. D37 research is Done.
D36 research remains Todo. No next job started.
Current build: `736c45ab5046f640a036e119a15d4401d312361d567445ed7e60776717e2fcbf`.


## 2026-10-26 - D19Q3 automatic load resume (Needs playtest)

User reports D37A looks good, then requests that loaded games never start paused.
D19Q3 supersedes D19Q2's intentional Modernized pause preservation. Every applied
paused gameplay load now runs the guarded resume path, without relying on sidecars
or which loader was used. [Note 256](256-d19q3-always-resume.md).
Real F9, F3 LOAD GAME, F7, movement and later Escape pause/resume pass in private
Xvfb. Direct/repeated slot 9, metadata-free paused saves and running saves pass;
statistics and Vanilla preservation pass. Manual updated; player files preserved.
Current candidate: `736c45ab5046f640a036e119a15d4401d312361d567445ed7e60776717e2fcbf`.
Includes D37A repair. Neither repair has acceptance closeout/commit/push authorization.
Launch: `python3 recomp/tools/local/run.py`. No extra activation step.


## 2026-10-26 - D37 closed; D37A repair ready for playtest

User authorized research closeout and implementation of the linked repair. D37 is
Done. D37A is Needs playtest: [note 255](255-d37a-animation-save-restore.md).
Partial save restore now recovers verified animation metadata, restores native
tables and rebuilds current overrides without undoing GPU packet clearing.
Private warm/repeat/reverse-order/cross-level loads and first/third-person movement
passed; crouch and first-person kick counters advance. Vanilla new-game movement,
native recovery/GPU clearing regressions and 15 animation pipeline tests passed.
Candidate: `b94b58e4be7cbeda84b60494d3a9e814c08b4160bfcea6feba0c9ea96040a738`.
Framework patch exported/applied to clean pinned source and byte-compared.
Player files preserved. No repair acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. Gameplay capture is automatic.


## 2026-10-26 - D37 movement failure research (Needs review)

[Note 254](254-d37-movement-failure.md) records a reproduced save-load animation
memory failure: new-game -> UI slot 9 gives partial restore and clears the animation
header while guest globals keep pointing at it. After resume, WASD cannot move
horizontally but mouse yaw and frame counts advance. Original pre-restart logs
show partial restores; restart logs show full restores and animation application.
Historical atop/journal/backup checks do not support sustained host contention.
Exact original live state was not captured. Research only, no fix implemented.
Accepted binary unchanged; private test settings/cards and copied savestates only.
No acceptance closeout, commit, push or next job.


## 2026-10-26 - D36/D37 backlog intake only

Registered D36 comprehensive first-person body/arms/interaction quality research,
with D36A-F research tasks for the existing-system catalog, weapon arms,
body/quick kick, interactions, architecture alternatives and final roadmap.
Preserved all user reproduction references and research/regression boundaries in
MODERNIZATION_JOBS.md. D37 separately records the approximately 07:26 UK movement
failure and requires historical log/host correlation without assuming a visual bug.

All new jobs are Todo, not started. User permits in-game investigation while
scoping; no launch or investigation was needed for this intake. No source/model/
asset changes, build, player-file access or completed research claims. Existing
accepted first-person jobs remain closed. Future report numbers will be allocated
when research is selected, avoiding collisions. No implementation job is started
or authorized by this intake; future fixes require the researched roadmap and
explicit selection. No commit or push requested for this intake.


## 2026-10-26 - D23D accepted and closed

User requested closeout of D23D, reporting that attempts to reproduce
it found no problems in the playthrough. D23D is Done on user
playtest evidence. The original Level 9 strip-club-area slowdown report is retired;
no residual slowdown was reported. This does not establish its historical cause
or prove attribution to an earlier optimization. D23C's brief moat water-entry
observation remains separate and unchanged.

Documentation-only closeout; no new automated profiling, gameplay/framework edits,
build or game launch. Accepted executable remains
`9a81112c57148d928c00f8cfbd7aed33a88365640cc766395d45d1305c6beb04`.
Existing framework changes and dependency pins preserved; player files untouched.
Reopen on a reproducible report and correlate host activity with gameplay telemetry
before optimizing. No next job started.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D23C accepted and closed

User approved closeout. D23C is Done: the original sustained moat/Necro slowdown
no longer reproduces in current user playtest and the bounded private recheck.
The brief water-entry game-image cadence dip remains recorded, cause unresolved.
[Note 253](253-d23c-moat-recheck.md) and its measurement summary preserve the
acceptance limits. No optimization, rebuild or post-acceptance launch.
Accepted executable remains
`9a81112c57148d928c00f8cfbd7aed33a88365640cc766395d45d1305c6beb04`.
Documentation/evidence closeout authorized. Existing framework edits and pins
preserved; player files untouched. No next job started.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D23C moat recheck ready for review

The user no longer meaningfully reproduces the old slowdown. Three private
slot-2 water routes and a fresh level-6 check hold approximately 120 presents/s
and normal emulation speed. A brief underlying game-image cadence dip remains
near water entry (about 20 to 15-16/s, then recovers), with no identified cause.
No sustained slowdown or host contention observed. Recommend retiring the original
report on acceptance; D23C is Needs review, not closed. [Note 253](253-d23c-moat-recheck.md).
No gameplay/framework edits or rebuild; accepted executable unchanged. Player
files preserved, diagnostics stopped. No commit/push or next job started.


## 2026-10-26 - D23 accepted and closed

User accepted the findings and explicitly authorized marking D23 complete
and closing it out. D23 is Done. [Note 252](252-d23-performance-baseline.md),
its chart/JSON and the authored audit/summarize tools preserve the bounded
performance baseline and measurement limits. No new gameplay changes, builds
or launches were needed for closeout.

Accepted executable remains
`9a81112c57148d928c00f8cfbd7aed33a88365640cc766395d45d1305c6beb04`.
No framework edits for D23; existing local framework changes and dependency
pins are preserved. Player files and private evidence remain local. D23C's
D23 prerequisite is satisfied; D23C remains Todo and has not started.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-26 - D23 performance baseline ready for review

D23 is Needs review. [Note 252](252-d23-performance-baseline.md) and its linked
chart/JSON document two roughly 15-minute private offscreen audits, each with
nine level loads and ten minutes of sustained gameplay. Modernized: 120.000
presents/s, p99 8.960 ms; both profiles: 59.941 emulated fields/s, zero warmed
output underruns, no hang, clean shutdown under 0.08 s. Loads: 5.98-8.08 s.

The raw memory-growth threshold triggered follow-up: newly resident pages
were predominantly fixed-size SIO/audio/other diagnostic histories, not an
established unbounded leak. Dummy-audio overflow was absent in separate
Pulse/PipeWire checks; post-routing steady windows were clean. SDL initially
ignored PULSE_SINK, so the test stream was explicitly moved to the private
sink. Sink removed and default output verified unchanged. See the note for
exact attribution, desktop/YouTube conditions and measurement limitations.

Accepted executable remains
`9a81112c57148d928c00f8cfbd7aed33a88365640cc766395d45d1305c6beb04`.
All 91 recorded player files unchanged. No game/framework edits, rebuild,
commit or push. Repeat helpers: `tools/local/performance_audit.py` and
`tools/local/summarize_performance_audit.py` under recomp. No next job started;
D23C remains the separate targeted moat/Necro investigation after review.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08Q9 accepted and closed

User accepted jetpack walk/run and steroid pace and explicitly authorized
lock-in/closeout. D08Q9 is Done. Modern/EDuke32 horizontal flight follows the
shared ground pace and existing Shift/Caps Lock choice, with active steroids.
Classic and Vanilla retain their behavior. [Note 251](251-d08q9-flight-pace.md)
records native tests, private gameplay routes and measurement limits.

Accepted executable: `9a81112c57148d928c00f8cfbd7aed33a88365640cc766395d45d1305c6beb04`.
No post-acceptance gameplay edits, builds or launches. Runtime patch re-export
unchanged; all 52 authored framework files reconstruct against the clean pin.
Player data and dependency pins untouched. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08Q9 flight walk/run pace (Needs playtest)

User requested a dedicated job and immediate implementation. Modern/EDuke32
horizontal flight now uses the shared land walk/run target, the existing
Shift/Caps Lock choice, and the native steroid speed proportion while active.
Horizontal root resolution removes native thrust/animation timing error before
collision. Classic keeps native burst physics; Vanilla bypasses the adapters.

Build, native controls with supplied level fixtures, EDuke32 fuel/toggle,
input and aim checks pass. Final private Modern/60/third-person and
EDuke32/120/first-person routes pass flight reload, directional movement,
steroids, live Shift release, hover, descent and J-off. Short-window travel
measurements vary; user feel acceptance remains pending. See
[note 251](251-d08q9-flight-pace.md). No framework edits or pin changes.

Candidate: `9a81112c57148d928c00f8cfbd7aed33a88365640cc766395d45d1305c6beb04`.
Player settings/cards/saves untouched; diagnostic processes stopped. No commit
or push authorized. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08Q8 accepted and closed

User accepted the ordinary-flight surface following revision and explicitly
authorized lock-in/closeout. D08Q8 is Done. Modern/EDuke32 follow confirmed
floor/ceiling slopes without held Space/Ctrl, with edge release and blocked-wall
handling. Classic retains native thrust/landing; Vanilla is unchanged.
[Note 250](250-d08q8-flight-clearance.md) records tests, private routes and
coverage limits.

Accepted executable: `b259c3ed80956758203ddd2e7ef7d6c334e6cd4718d6aab971d152c2fb7c71cb`.
No post-acceptance gameplay edits, builds or launches. Runtime patch re-export
unchanged; all 52 authored framework files reconstruct against the pinned clean
dependency. Player data and dependency pins untouched. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08Q8 ordinary-flight surface following (Needs playtest)

User found that holding Space smoothed contact, while ordinary horizontal
flight still juddered. Modern/EDuke32 now follow a contacted slope continuously
without Space/Ctrl, revalidating the plane and route each update. Following
releases at edges; blocked horizontal motion cannot carry its vertical tangent.
Fractional height carry prevents rounding drift. Classic retains its native
thrust and landing; Vanilla is unchanged.

Native controls, input, aim and fuel tests pass. Private no-thrust slot-12
routes cover Modern/third-person and EDuke32/first-person; outdoor, firing and
flight save/load checks are recorded with build boundaries in
[note 250](250-d08q8-flight-clearance.md). User feel acceptance remains pending.
No commit/push closeout. Player data untouched.

Candidate: `b259c3ed80956758203ddd2e7ef7d6c334e6cd4718d6aab971d152c2fb7c71cb`.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08Q7 accepted and closed

User accepted flight fire-to-draw and explicitly authorized lock-in/closeout.
D08Q7 is Done. Held left click draws and fires; a settled short click draws
without a delayed shot. [Note 249](249-d08q7-flight-fire-draw.md) records
implementation, native tests, private three-scheme routes and coverage limits.

Accepted executable: `f3d2f69f4d0e8272d96bd94a52849dcc4dde605905143fd15b605760d6a73de8`.
No post-acceptance gameplay edits, builds or launches. Runtime patch re-export
unchanged; all 52 modified/new files reconstruct against the pinned framework.
Player data and dependency pins untouched. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08Q7 flight fire-draw candidate (Needs playtest)

Left click now draws a settled holstered weapon during authenticated jetpack
flight, using the existing single native Circle tap. Held fire then shoots;
a released short click does not queue a shot. Native restrictions remain.
Build and controls/input/aim suites pass; private Modern, Classic and EDuke32
routes pass. [Note 249](249-d08q7-flight-fire-draw.md) records evidence and the
player checklist. User acceptance pending; no commit/push closeout.

Candidate: `f3d2f69f4d0e8272d96bd94a52849dcc4dde605905143fd15b605760d6a73de8`.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08A27 accepted and closed

User accepted the full-width toxic gas fix and explicitly authorized closeout.
D08A27 is Done. Modernized gas now follows the active widescreen viewport;
native gas simulation, Bio Mask behavior, 4:3 and Vanilla remain unchanged.
[Note 248](248-d08a27-widescreen-gas.md) records implementation, private slot-11
captures, native tests, 60/120-target boundary routes and coverage limits.

Accepted executable: `019d10de6a4977d6319f53811227121e8befc2a7b5057294b9ad8b13d65e741c`.
No post-acceptance gameplay changes, builds or launches. The unchanged framework
patch reconstructs all 52 modified/new files against the clean pin. Player data
and dependency pins are untouched. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08A26 accepted and closed

User explicitly authorized commit, push and closeout after accepting the mesh
and native-lighting pass. D08A26 is Done: the first original custom mesh is
integrated, with editable Blender/Photon assets and CC0 texture provenance.

Accepted executable: `c775837d26203c05f46d50503f6a657b7ae1b85e01bbb0ec062c1e388fe15e62`.
No post-acceptance gameplay changes, builds or launches.
[Note 247](247-d08a26-bio-mask-mesh.md) records tests and coverage limits.
D08A27 is the user-selected next job: fix the gas's 4:3 cutoff in widescreen,
using a private copy of UI slot 11. This closeout does not implement that job.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08A26 lighting revision; D08A27 next

User accepted the mesh visually and requested native PS1 lighting before
closeout. The mask now shares the weapon's environment RGB modulation, with
Duke's current brightness as the no-weapon fallback. Packet/control tests and
private slot-11 120-target lighting/fire/holster/gas/load checks pass. See
[note 247](247-d08a26-bio-mask-mesh.md). Final lighting play acceptance pending.

D08A27 is queued for the toxic gas's 4:3 cutoff in widescreen, with slot 11 as
the test case. The user selected it to begin after D08A26 closeout. Do not lose
this next-job instruction. No commit/push or closeout yet.


## 2026-10-25 - D08A26 Bio Mask mesh candidate (Needs playtest)

The user approved the Blender shape and requested game integration. Modernized
first person now renders the real low-poly respirator with the active native
mask, existing bob and replay timing. Vanilla emits no added mesh.
Editable sources, CC0 texture provenance and exporters are included.

Private lifecycle checks pass at 60 FPS/4:3 and 120-target/16:9; the latter
verified replay correctness but did not sustain 120 presents/s offscreen.
Native packet/control/input/aim tests pass. An animation/DMA allocation conflict
was fixed before final checks. [Note 247](247-d08a26-bio-mask-mesh.md) records
implementation and remaining visual/performance acceptance. No commit or push.

Launch: `python3 recomp/tools/local/run.py`; use P for first person, B for the
owned/charged mask, or enter gas with automatic Bio Mask enabled.


## 2026-10-25 - D08A24 accepted and closed

User accepted. D08A24 is Done. Automatic gas entry and exit,
instant manual use while firing, and the edited on/off gas cue are accepted.
Implementation, tests, licensed asset/provenance, manual and documentation
closeout/commit/push are authorized as MusicMonsterMod.

Accepted executable: `bc3828d8fc5b2a2cfaf3d82edd92ebda1d382124f4f8a9fafcdbdaddaa1e48b4`.
No post-acceptance gameplay changes, builds or launches. Runtime patch export
is unchanged; all 51 files match the clean patched pinned dependency. Dependency
pins and player data are untouched. [Note 246](246-d08a24-auto-bio-mask.md) retains
verification evidence and coverage limits. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08A24 revision 2: automatic mask removal (Needs playtest)

User requested automatic removal after leaving gas. AUTO BIO MASK now removes
an active mask after three consecutive native updates without head exposure,
playing the removal cue once and stopping charge drain. Entry remains instant;
brief boundary dips reset the exit grace. Firing, weapon and camera stay live.
Manual use in clean air remains available. Active gas saves stay protected;
active clean-air saves resolve off after the grace with one removal cue.

Build and native controls suite pass. Private slot-11 routes at 60 FPS third
person and 120 FPS first person pass three repeated crossings during fire,
exact cue counts, stopped charge drain, manual clean-air use and both load cases.
All 40 player source save/card files retain this revision's initial hashes/mtimes.
Diagnostics stopped. No framework, audio asset/mixer or settings-schema changes
in this revision. No acceptance closeout, commit/push or next job.

Candidate: `bc3828d8fc5b2a2cfaf3d82edd92ebda1d382124f4f8a9fafcdbdaddaa1e48b4`.
[Note 246](246-d08a24-auto-bio-mask.md) contains evidence and remaining limits.
Launch: `python3 recomp/tools/local/run.py`; slot 11, walk into and out of gas.


## 2026-10-25 - D08A24 automatic/instant Bio Mask (Needs playtest)

User selected UI slot 11, requested instant use while shooting, and supplied a
licensed gas-decompression cue for activation/removal with editing authorized.
AUTO BIO MASK ON (default) activates at native toxic-area head exposure before
gas damage. B/Enter also toggle instantly while firing; OFF restores native
manual behavior. The mask stays on outside gas, draining normally; manual-off
in gas lasts until exit/re-entry. Loads reset that suppression, preserve native
saved mask/charge, and do not play an activation cue for an active saved mask.

The 0.55-second edited sound follows effects volume, with no queued repeats.
Build, controls/input/aim/audio suites, 104 profile tests, private 60/120 FPS
routes, live menu OFF/ON and host PCM checks pass. Final 120 FPS smoke confirms
the strict gas-area caller guard and cue on automatic activation/manual removal.
All 40 source save/card files retain hashes/mtimes. Private diagnostics stopped;
no player-data, dependency pin or framework changes. Existing framework edits
remain preserved. User control-feel and sound-mix acceptance remain.

Candidate: `e68d5f45dd835ce4281284fb9e5aa06186cf699880a77e92fd2a4b3567bd93e7`.
[Note 246](246-d08a24-auto-bio-mask.md) records implementation, licensed audio,
evidence and limits. No acceptance closeout, commit/push or next job.
Launch: `python3 recomp/tools/local/run.py`; load slot 11, walk into gas while
firing, and try B/Enter. AUTO BIO MASK is under OPTIONS > ADVANCED > ITEMS.


## 2026-10-25 - D08A25 accepted and closed

User accepted. D08A25 is Done. The chosen
0.24-second A cue on both Modern night vision activation and manual removal
is accepted. Implementation, licensed asset/provenance, tests, manual and
documentation are authorized for commit and push as MusicMonsterMod.

Accepted executable:
`a92f2378eb3ed1f9502aee095c22632d463b2eb6be37caca5212a94cc2020313`.
No post-acceptance gameplay changes, builds or launches. Runtime patch export
is unchanged; all 51 files match the clean patched pinned dependency.
Dependency pins and player data are untouched. Existing framework edits are
preserved in the exported patch. [Note 245](245-d08a25-night-vision-sound.md)
retains test evidence and coverage limits. D08A24 remains Todo; no next job
started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08A25 removal cue revision (Needs playtest)

User liked A in game and requested the same sound when taking goggles off,
as in Duke 3D. Successful Modern N/Enter toggles now play A in both directions.
Failed/empty activation, held-key repeats, depletion and load/pause remain silent.
Original/Vanilla and the approved asset, gain and audio mixer are unchanged.

Build and controls/audio native tests pass. A private 120 FPS first-person
route verifies on/off through N and Enter, repeated toggles while firing,
held-key suppression and no extra cue on pause or active save/load. Host PCM
captures match A on activation (correlation 0.583) and removal (0.631); both
are absent with effects muted (below 0.002). This is pipeline verification;
the revised in-game listening check remains with the user.

All 40 player source files retain hashes/mtimes; private session stopped.
No new framework edits, asset edits, commit/push or acceptance closeout.
Candidate: `a92f2378eb3ed1f9502aee095c22632d463b2eb6be37caca5212a94cc2020313`.
Launch: `python3 recomp/tools/local/run.py`; press N on and off.


## 2026-10-25 - D08A25 selected A integrated (Needs playtest)

User selected A-tight, the 0.24-second night vision activation cue. The licensed
asset is embedded and plays once after successful Modern N/Enter activation,
including during fire, with native effects volume and host master volume.
No cue on removal, failed/empty activation, depletion, pause or active save/load.
Original/Vanilla remain unchanged. Framework seam mixes host PCM only, with
load/mute cancellation and bounded rapid-toggle restart.

Build, controls/input/aim/audio tests, private 60 FPS third-person and 120 FPS
first-person routes pass. Host PCM captures verify A in the enabled mix and
its absence when effects are muted. Original native equip/removal passes with
zero new cue events; Vanilla exclusion is native-test coverage. All 40 player
source files retain hashes/mtimes. Framework patch applies cleanly and matches
all 51 changed files against the pinned dependency. Diagnostics stopped.

[Note 245](245-d08a25-night-vision-sound.md) records the contracts,
asset provenance, evidence and limits. User in-game listening/mix acceptance
remains. No acceptance closeout, commit or push; no next job started.
Candidate: `0db3051ee6370c402916f059cbc4dee4e7c8388894a964a5c4cb3fece596b48b`.
Launch: `python3 recomp/tools/local/run.py`; N with NIGHT VISION MODERN.


## 2026-10-25 - D08A25 night vision sound options

User requested a new job and audio options first. D08A25 is In progress
(audio options), dependent on completed D08A23. Gameplay integration awaits
sound selection. Local auditions are in `research/d08a25-nightvision-audio/`:
A-tight (0.24 s), B-balanced (0.32 s), C-fuller (0.42 s), and
`ABC-comparison.wav` (each twice, A/B/C order). WAV masters are mono 48 kHz
16-bit PCM; MP3 previews also exist. `make_options.py` reproduces the edits;
`manifest.json` records source hash, provenance, processing and measured levels.

The supplied Pixabay camera-flash recording is the only candidate audio source.
Its rising tonal body is reversed, time-compressed and lowered in pitch, with
a short source transient at the front and shaped decay/fades. The Duke 3D capture
is reference only: the first isolated event is approximately 1.17-1.38 s with
a falling tonal contour. Capture ambience limits exact pitch/envelope matching.
All three files have -21 dBFS RMS, peaks below -6 dBFS, correct durations and
zero-valued endpoint samples. Waveform/spectral verification completed; no
claim of listening acceptance or in-game mix verification. User should audition
and select/refine before implementation. Planned cue is successful Modern
activation only, respecting effects volume and preserving Original/Vanilla.

No gameplay source edits, build, launch, player-data changes, commit or push.
Existing framework modifications preserved. Source/license URL and acceptance
criteria are in the D08A25 backlog entry. This is preparation, not closeout.


## 2026-10-25 - D08A23 accepted and closed

User accepted. D08A23 is Done. Instant night vision with
uninterrupted fire and the persistent MODERN / ORIGINAL setting is accepted.
Implementation, tests, manual and documentation are authorized for commit and
push as MusicMonsterMod. D08A24 remains Todo; no next job is started.

Accepted executable:
`ec32ea578286344faea16de7d073a80dc120ff4c0ca72f62f8d4b7c4afaf9ec6`.
No post-acceptance gameplay changes, builds or launches. Player data and
framework pins are untouched. Runtime patch export is unchanged; all 51 files
match the patched clean dependency. [Note 244](244-d08a23-instant-night-vision.md)
retains the verified coverage and limits. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08A23 instant night vision candidate (Needs playtest)

Modern night vision now toggles immediately with N or inventory Enter, including
while firing, without holstering or taking weapon/movement animation ownership.
TTK's effect and native battery drain/depletion remain. OPTIONS > ADVANCED >
ITEMS > NIGHT VISION offers MODERN (default) / ORIGINAL, applied on CONFIRM;
launcher schema 51, `--night-vision modern|original`, terminal settings N.
Vanilla retains original behavior. D08A24 remains Todo.

Build, controls/input/aim suites and all 102 profile tests pass. Private Xvfb
60 FPS third-person and 120 FPS first-person routes cover held fire, repeated
N and inventory Enter, held-key suppression, movement, depletion, active save/load
and pause/resume. The live menu applies both choices; Original retains native
holstering. Forty player save/card files retain their hashes and mtimes.
User combat-feel/presentation playtest remains; this is not campaign-wide proof.
[Note 244](244-d08a23-instant-night-vision.md) records native contracts and limits.

Candidate: `ec32ea578286344faea16de7d073a80dc120ff4c0ca72f62f8d4b7c4afaf9ec6`.
No framework/generated/pin changes, acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. Modern input captures automatically.


## 2026-10-25 - D08T9 accepted and closed

User accepted. D08T9 is Done. Repeat grabs
on the verified LEVEL05 dumpster Z lane are accepted. Implementation, tests,
manual and documentation closeout is authorized as MusicMonsterMod. No next
job is started.

Accepted executable:
`5ea6c549eb2fc1d3cb4ed8c8f14af031927b4b67556dd16ccfc3d4a6212ba5cc`.
No post-acceptance gameplay changes, builds or launches. Player data and
framework pins are untouched. Runtime patch export is unchanged; all 51 files
match the patched clean dependency. [Note 243](243-d08t9-level5-dumpster.md)
retains coverage and limits. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D08T9 level-5 dumpster candidate (Needs playtest)

Private current slot 8 reproduces loss of regrab after longer movement:
Duke crosses onto a floor tile whose original grab permission is clear.
The verified LEVEL05 movable dumpster now has Z-lane acquisition, retaining
original line-up, support and collision checks. The separate fixed dumpster
is unchanged. Build and controls/input/aim suites pass; private 60/120 FPS
routes pass repeated push/pull, release/regrab, boundary save/load, both lane
limits and pause/resume. Alley and fixed-scenery regressions pass. All 40
player source files retain their hashes and mtimes.

Candidate `5ea6c549eb2fc1d3cb4ed8c8f14af031927b4b67556dd16ccfc3d4a6212ba5cc`.
User playtest remains: slot 8, push, release, reapproach, grab and try W/S.
[Note 243](243-d08t9-level5-dumpster.md) records the exact coverage and limits.
No framework/generated/pin changes, acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35G1 accepted and closed

User accepted. D35G1 is Done. Hidden viewmodel arms
stay excluded from the mantle draw path during armed edge step-ups. The fix,
regression test, backlog research and documentation are authorized for commit
and push as MusicMonsterMod. D08A23 instant night vision and D08A24 automatic
Bio Mask remain Todo. No next job is started; D35 remains closed.

Accepted executable:
`58821f8d6191768dde25a04940386ace8d98b5caf0ca52a7ae860d6bad37094f`.
No post-acceptance gameplay changes, builds or launches. Existing framework
changes, dependency pins and player data are untouched. [Note 242](242-d35g1-jump-edge-artifact.md)
retains the verified routes and limits; acceptance does not expand that coverage.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35G1 jump artifact candidate; gadget backlog research

D08A23 (instant N night vision, immediate fire) and D08A24 (automatic Bio Mask
on gas-area entry) are Todo with independent settings toggles and initial source
research on the board. Neither gadget feature is implemented.

D35G1 is Needs playtest. Native armed step-up 134 retained the pistol while the
mantle near-cull bridge revived its hidden native arms, producing stretched
skin-colored polygons. Hiding an arm now clears its interaction classification.
Build and four native suites pass, including a regression that fails before the
fix. Repeated private 60/120 routes remove the reproduced artifact; E-stowed
native hands remain visible. [Note 242](242-d35g1-jump-edge-artifact.md) records
routes, displayed-window captures and limits. User edge/corner playtest remains.

Candidate `58821f8d6191768dde25a04940386ace8d98b5caf0ca52a7ae860d6bad37094f`.
No framework/generated/pin changes, player-data writes, acceptance closeout,
commit or push. D35 stays closed; only its focused child is under review.
Launch `python3 recomp/tools/local/run.py`, load slot 5 and repeat the video
route, ordinary landings and E mantles. F10 captures if needed.


## 2026-10-25 - D35K4 accepted and closed

User accepted. D35K4 is Done. Wheel pose 270 retains
first person under USE INTERACTION VIEW with native action restrictions and
camera safety guards preserved. D35/D35K remain closed; no next job is started.

Accepted executable:
`fe660aaf2bd31c478c58d8bbf48b1989513adf9662c3644419d982a5c0375614`.
Implementation, tests, manual and documentation are authorized for commit/push
as MusicMonsterMod. No post-acceptance gameplay changes, builds or launches.
Existing framework changes and dependency pins are untouched; no player data
changed. [Note 241](241-d35k4-wheel-first-person.md) retains the limits: fresh Vanilla activation, successful wheel
world activation and other variants were not verified by the diagnostic runs.
Acceptance does not expand that coverage. Launch: `python3 recomp/tools/local/run.py`.



## 2026-10-25 - D35K4 wheel turn candidate (Needs playtest)

Current slot 5 is LEVEL00's type-206 wheel, native pose 270. It now follows
USE INTERACTION VIEW with committed-action and camera safety guards intact.
Build and four native suites pass; private 60/120 routes retain first person
and complete. Action/global Third Person, pause/load and Vanilla saved-action
completion pass. The checkpoint exercises a restricted wheel attempt; successful
world activation and fresh Vanilla activation remain unverified. All 40 player
save/card hashes and mtimes are unchanged. User framing playtest remains.
[Note 241](241-d35k4-wheel-first-person.md) records evidence.
Candidate `fe660aaf2bd31c478c58d8bbf48b1989513adf9662c3644419d982a5c0375614`.
No framework/generated/pin changes, acceptance closeout, commit or push.
Launch `python3 recomp/tools/local/run.py`; slot 5, global and USE INTERACTION
VIEW First Person, approach the wheel and press E. F10 captures if needed.


## 2026-10-25 - D35K3 accepted and closed

User accepted. D35K3 is Done. The statue's native pose
279 retains first person under USE INTERACTION VIEW, with native effects,
action restrictions and camera safety guards preserved. D35/D35K remain Done;
no further job is started.

Accepted executable:
`0e18a38e16e0a0a3a87afe62b44e559a87e7cad569c6a82267c4c1819439339f`.
Implementation, tests, manual and documentation are included in the authorized
MusicMonsterMod commit/push. No post-acceptance gameplay changes, builds or
launches. Existing framework changes and dependency pins are untouched; no
player data changed. [Note 240](240-d35k3-statue-first-person.md) retains the validation limits, including fresh
Vanilla activation and other statue variants. Acceptance is not campaign-wide
coverage. Launch: `python3 recomp/tools/local/run.py`.



## 2026-10-25 - D35K3 statue candidate (Needs playtest)

Current UI slot 5 is LEVEL09's type-926 winged statue. Its naturally selected
pose 279 now follows USE INTERACTION VIEW under the existing native action,
mode/history, script and camera ownership guards. Build and four native suites
pass; private 60/120 routes retain first person, complete and set the native
one-time effect flag. Action/global Third Person and pause/load checks pass.
Vanilla saved-action completion passes; fresh Vanilla activation remains
unverified. [Note 240](240-d35k3-statue-first-person.md) records evidence/limits.
User framing/comfort acceptance remains. D35/D35K stay Done. No framework,
generated-code or dependency-pin changes; no acceptance closeout, commit or push.
Candidate `0e18a38e16e0a0a3a87afe62b44e559a87e7cad569c6a82267c4c1819439339f`.
Launch: `python3 recomp/tools/local/run.py`; load slot 5, global First Person,
USE INTERACTION VIEW First Person, approach the statue and press E.



## 2026-10-25 - D35K3 statue interaction queued (Todo)

User reports interacting with the statue in current UI slot 5 switches to third
person. D35K3 records this as a focused backlog job; level, object and pose are
not yet verified. Use a fresh private copy when selected, not the old slot-5
door/toilet identity. Follow note 222's method and notes 238/239's interaction
evidence. D35/D35K remain Done. No implementation, build, launch, commit or push.


## 2026-10-25 - D35K2 and overarching D35 accepted and closed

User accepted and declared that this concludes the overarching
D35 job, closing it too. D35K2 is Done; D35K bounded research and D35
parent are Done by explicit acceptance. The user may report further first-person
drops as they encounter interactions. Keep D35 as their category; create focused
child jobs using the existing evidence and fixes rather than reopening the whole
audit or starting an unsolicited sweep. Preserve deliberate cinematics and the
accepted third-person death behavior. D35N1 missing mirror voice remains Todo.

Accepted executable `d819cd7ad757ff3f3adf04b1382393b2cbcc70d3e822f3e84754439e753d996a`.
No new gameplay changes, build or launch during closeout. Explicit authorization
covers committing/pushing the toilet implementation, tests, manual and research
notes as MusicMonsterMod. Existing framework changes and pins are untouched.
Evidence limits in [notes 238](238-d35k-interaction-inventory.md)/[239](239-d35k2-toilet-first-person.md) remain; acceptance is not all-campaign proof.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35K2 toilet first-person candidate (Needs playtest)

Pose 275 now uses the existing USE INTERACTION VIEW presentation rule with
native action, mode/history and camera ownership guards intact. Build and four
native suites pass; private 60/120 use routes retain first person and complete.
Action view choice, pause/load and Vanilla saved-action completion pass.
Fresh Vanilla activation from the supplied checkpoint remains unverified, as
does fresh healing: its one-time effect was already consumed and stays so.
[Note 239](239-d35k2-toilet-first-person.md) records evidence and limits.
Candidate: `d819cd7ad757ff3f3adf04b1382393b2cbcc70d3e822f3e84754439e753d996a`.
User framing/comfort playtest remains. No framework/generated/pin changes,
commit or push. Broader D35K findings are not automatically implemented.
Launch: `python3 recomp/tools/local/run.py`; load slot 5, global First Person,
USE INTERACTION VIEW First Person, press E at the toilet.


## 2026-10-25 - D35K interaction inventory ready for review

Research from current slot 5's toilet confirms native pose 275
loses first person at 60/120, with normal ownership and recovery. Shared
interaction selector classes are mapped; direct alternate-camera entry calls
resolve to nine trigger subtypes in LEVEL00/05/09. Their gameplay identity,
control semantics and routes remain open. [Note 238](238-d35k-interaction-inventory.md).
D35K is Needs review; proposed toilet fix D35K2 is Todo, not started.
Slot-7 mirror 278 retains first person. Vanilla activation attempt did not
trigger the action and does not establish Vanilla toilet coverage.
No gameplay changes or build; accepted executable remains `4f8a04989350f79c087aef6e106a4f3b81b03828245692c294c40df316cbec69`.
All 40 source save/card hashes and mtimes match; private diagnostics stopped.
Existing framework changes/pins preserved. No commit/push or acceptance closeout.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35K1 door perspective and kick accepted and closed

User accepted. The delivered slot-5 first-person door
opening and visible right-leg kick are accepted as D35K1 Done. The bounded
fix retains native action timing/events, view choices and Vanilla behavior.
D35K remains Todo for broader scripted-event research; no next job started.
[Note 237](237-d35k-slot5-door.md) preserves validation and coverage limits.
Accepted executable: `4f8a04989350f79c087aef6e106a4f3b81b03828245692c294c40df316cbec69`.
Implementation, tests, manual and documentation are included in the authorized
MusicMonsterMod commit/push. No post-acceptance gameplay changes, builds,
launches, player-data changes or framework/pin edits. Existing framework
working-tree modifications remain untouched.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35K right-leg door-kick polish (Needs playtest)

The user confirms the perspective fix works and requested a visible right-leg
kick. The revised candidate reuses existing kick poses/meshes and thigh
rendering on the right, driven by native pose-116 channel progress. It adds
no attack damage or sound and retains native door events. [Note 237](237-d35k-slot5-door.md).
Build and four native suites pass; private 60/120 captures, action/global
Third Person, pause/load and Vanilla saved-action completion pass. Framing
playtest remains. Diagnostics stopped; private saves/settings only. The older
source manifest predates the user's latest slot-5 save; note 237 records that
comparison limit. No framework/generated/pin changes, commit or push.
Candidate: `4f8a04989350f79c087aef6e106a4f3b81b03828245692c294c40df316cbec69`.
Launch: `python3 recomp/tools/local/run.py`; use the door with global First
Person and USE INTERACTION VIEW First Person. Broader D35K inventory open.


## 2026-10-25 - D35K slot-5 door candidate (Needs playtest)

Current UI slot 5's hinged-door action uses pose 116, previously excluded from
first-person use presentation despite normal camera ownership. The candidate
adds it to USE INTERACTION VIEW with native action lockouts and all existing
identity/death/script/ownership guards intact. [Note 237](237-d35k-slot5-door.md).

Build and four native suites pass; private 60/120 routes, action/global Third
Person, pause/load and Vanilla saved-action completion pass. User playtest is
pending; the broader D35K scripted-event inventory remains open. D35 remains
Needs review and D35L remains Done/no action needed.
Candidate: `e8c065ed61fb9cb44d0205a933ce4a52d34aac7050f4ed8cfe39aa7070deccd7`.
Diagnostics stopped, player saves/cards unchanged, private settings only.
No framework/generated-C/pin changes, acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. Use slot 5 with global First Person
and USE INTERACTION VIEW First Person; approach the door and press E.


## 2026-10-25 - D35L accepted as-is; no action needed

The user explicitly prefers the existing third-person death presentation,
reports no issue with the behavior and requested closing D35L. D35L is Done
(user-accepted; no action needed). Preserve existing death/respawn behavior;
no first-person death option or additional research is requested.
This is a documentation-only closeout, based on user acceptance rather than
new agent verification of death variants or recovery routes. No code changes,
builds, launches or player-data changes. Existing framework modifications
remain untouched. D35K remains Todo and D35 remains Needs review.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35J4 accepted and closed

User accepted and requested closeout. D35J4 is Done.
Slot-9 crystal-holder take/return poses 268/267 now retain first person under
USE INTERACTION VIEW. Native action/item handling, Third Person choices and
Vanilla retain their behavior. [Note 236](236-d35j4-time-crystal-perspective.md)
records the build, four native suites, private 60/120 routes, pause/load and
Vanilla action-load evidence, including the initial load invalidation limit.

Accepted executable: `7da56adc98ba7b4bde4b92591a06cd35953da1a7b117450607363684264b5663`.
Implementation, regression tests, manual and documentation are included in the
explicitly authorized MusicMonsterMod commit/push. No post-acceptance gameplay
edits, rebuilds or launches. No framework edits/pin changes; existing framework
working-tree modifications preserved. No player data changed. Acceptance does
not establish additional underwater/crystal/campaign coverage.
D08Q7, D08T9, D35N1 and D08Q8 remain Todo; no next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35J4 time-crystal candidate (Needs playtest)

The user selected D35J4. Slot-9 crystal-holder take/return poses 268/267 now
retain first person under USE INTERACTION VIEW. Native action and item handling
remain unchanged; global/action Third Person and Vanilla retain their behavior.
[Note 236](236-d35j4-time-crystal-perspective.md) records evidence and limits.

Player build and controls/input/aim/near suites pass. Private 60/120 sequences,
third-person comparisons, pause/load and Vanilla saved-action completion pass.
The immediate load invalidation precedes stable first-person restoration;
user framing/comfort and broader crystal variants remain for playtest.
Candidate: `7da56adc98ba7b4bde4b92591a06cd35953da1a7b117450607363684264b5663`.
Diagnostics stopped; player save/card hashes and mtimes unchanged. No framework
or generated-C edits, player settings writes, implementation commit/push or
acceptance closeout. The other four reports remain Todo, including the
user-confirmed slot-8 dumpster repeat-push failure. Launch:
`python3 recomp/tools/local/run.py`. Test slot 9 with global First Person
and USE INTERACTION VIEW set to First Person.


## 2026-10-25 - Five new reports queued; D35J4 first

Backlog-only intake authorized with commit and push. All five jobs are Todo:
bug 1 D08Q7 (holstered weapon draw during jetpack flight), bug 2 D08T9
(level-5 dumpster repeat push/pull), bug 3 D35N1 (slot-6 missing mirror quote),
bug 4 D08Q8 (slot-12 jetpack floor/ceiling clearance), and bug 5 D35J4
(slot-9 time-crystal perspective). See the [canonical backlog](../jobs/first-person.md#user-reported-follow-ups-queued-2026-10-25).

**D35J4 is first when the user later authorizes work. Do not start any job yet.**
The user confirmed the slot-8 level-5 dumpster cannot be pushed again after
the first push. Repeat pulling and the cause remain unverified. The jetpack
reference is `jpacking-stairs.mp4` in `screencaps`; no video or save inspected.
These are user reports, not agent-reproduced findings. The accepted D35J/M/N result
remains the baseline, with a newly reported crystal gap awaiting investigation.
No gameplay changes, build, launch or player-data changes in this intake.


## 2026-10-25 - D35J/J1-J3/M/N accepted and closed

User explicitly accepted the combined candidate and authorized closeout.
D35J bounded research and D35J1-J3, D35M
and D35N are Done. Idle gestures and held inventory retain first person;
USE INTERACTION VIEW covers the verified NPC, lever, key/door and crystal
actions. Independent MIRROR VIEW covers mirror use; reflected Duke remains
opaque up close in Modernized. Vanilla retains its existing behavior.

Evidence: [note 233](233-d35j-transient-perspective-research.md),
[note 234](234-d35j-use-and-idle-first-person.md),
[note 235](235-d35n-mirror-interaction-and-opacity.md). Player build, four native
suites, 100 profile tests, private 60/120 routes, live settings, pause/load and
Vanilla action-load checks passed before acceptance. Closeout makes no further
gameplay changes. Framework export matches the tracked patch and applies to
the clean pinned dependency; its existing working-tree modifications remain
intentional. No player saves/settings changed or next job started.

Accepted executable SHA-256:
`78687162fae6d941cf1beb9245d8687c7467c994214783a97cc5f127b2702d09`.
Untested damage/hazard variants and broader campaign coverage are not implied
accepted. Launch: `python3 recomp/tools/local/run.py`; Modernized is default,
`--vanilla` remains a one-launch override. Future work requires a new selection.


## 2026-10-25 - D35N mirror extension (Needs playtest)

Slot 12 mirror use now stays in first person, with an independent MIRROR VIEW
setting. Slot 7 reflected Duke stays opaque at close range in Modernized.
Intentional effects and Vanilla retain their policy. Previous idle/use work
remains included; the user reported it solid so far.
[Note 235](235-d35n-mirror-interaction-and-opacity.md).

Build, controls/input/aim/near suites and 100 profile tests pass. Private
60/120 mirror routes, global third person, live menu, pause/save/load and
Vanilla saved-action completion pass. Reflected head and arms remain visible.
User framing/comfort and broader mirror variants await playtest.
Candidate: `78687162fae6d941cf1beb9245d8687c7467c994214783a97cc5f127b2702d09`.
Private sessions stopped; player source saves unchanged. No authored framework
changes, player settings/card writes, acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. Test slot 12 with E and slot 7
close to the mirror; global First Person is required for the eye-view action.


## 2026-10-25 - D35J1-J3 / D35M candidate (Needs playtest)

All reproduced idle/NPC/lever/key/crystal and held-inventory perspective gaps
have a candidate fix. Idle/inventory retain the selected eye; USE INTERACTION
VIEW independently chooses First Person (default) / Third Person for the
verified use-action family. Native action permissions and events are retained.
[Note 234](234-d35j-use-and-idle-first-person.md).

Player build, controls/input/aim/near suites and 99 profile tests pass. Private
60/120 routes, item consumption, weapon return, third-person choices, live
menu, pause/load and Vanilla action-load checks pass. User comfort/framing
and broader variant coverage remain; jobs are Needs playtest, not accepted.
Candidate: `7c490764e5fd86316d1ef833e59467243a54489e31d72f6e3e0530cddea7d148`.
No framework/generated-C/pin changes, player settings/card writes, acceptance
closeout, commit or push. Private sessions stopped; source saves unchanged.
Launch: `python3 recomp/tools/local/run.py`. P selects First Person; gameplay
captures automatically. Test idle, slots 8-11 and held/released Scroll Lock.


## 2026-10-25 - D35J research candidate (Needs review)

Tests on private copies reproduced all five supplied cases:
idle fidgets (64/65/66), slot 10 NPC (277), slot 11 lever (118), and slots
8/9 key/crystal use (266). Held native inventory also drops first person
through its 0x200 guard. Normal camera ownership and the selected preference
persist; observed cases recover. One survivable RPG blast retained first
person. Enemy-hit variants, knockdown, heavy-fall and water-hazard coverage
remain unverified. [Note 233](233-d35j-transient-perspective-research.md).

D35J1-J3 are Todo, not started; D35M owns the use-interaction implementation.
No gameplay changes or build. Accepted D35I executable remains current:
`6b2b0ec48fa56c3fbd3a0a5aefac23dcb111ea4c95d9e66010f989e5408a2d42`.
Private sessions stopped; source save hashes/mtimes unchanged. No player
settings/cards changed, acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35I accepted and closed

User accepted. D35I is Done.
First-person wall climbing, WALL CLIMB VIEW and fluid Modern WASD/diagonal
movement are accepted. [Note 232](232-d35i-wall-climbing.md) records tests,
implementation and the remaining campaign/other-wall coverage limits.

Accepted executable: `6b2b0ec48fa56c3fbd3a0a5aefac23dcb111ea4c95d9e66010f989e5408a2d42`.
Authored implementation, tests, manual and documentation included in authorized
MusicMonsterMod closeout. Runtime patch re-export unchanged; all 51 changed/new
files match against the pinned clean framework index. No dependency pins
changed. No post-acceptance gameplay edits, rebuilds or launches. No player
data changed and no next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35I wall climbing candidate (Needs playtest)

WALL CLIMB VIEW independently offers First Person (default) / Third Person.
Modern WASD now climbs walls fluidly, including normalized diagonals and prompt
stop/reversal, retaining native boundary/transfer queries and exits. The
user's slot-10 wall route is verified on a private copy; its top exit is left
of the straight-up obstruction. [Note 232](232-d35i-wall-climbing.md).

Player build, controls/input/aim/near suites and 98 profile tests pass. Private
first/third-person routes cover catches, mounts, directions, panel transfers,
upper/bottom exits, drop, saved attachment and pause/resume. Live menu and
Vanilla checks pass. User framing and movement-feel playtest remains; this is
not whole-campaign coverage.

Candidate: `6b2b0ec48fa56c3fbd3a0a5aefac23dcb111ea4c95d9e66010f989e5408a2d42`.
All diagnostic sessions stopped. Player slot-10 hashes/mtimes unchanged; no
player settings/cards, framework source or pins changed. Generated hook added
through the normal generator. No acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. P selects First Person; gameplay
captures automatically. WALL CLIMB VIEW is under Advanced Action Perspective.


## 2026-10-25 - D35F1 accepted and closed

User accepted. D35F1 is Done.
The attached chain now stays visible when its owning lower room leaves the
visible-room list, with native exit continuity and render replay support.
[Note 231](231-d35f1-chain-visibility.md) records the cause, tests and limits.

Accepted executable: `c604343e8378f0f8dcb438e892fa4e1082f3d94ad58cabbfba6085cc1303b306`.
Authored implementation, tests and documentation included in authorized
MusicMonsterMod closeout. Runtime patch re-export unchanged; all 51 changed/new
files reproduce against the pinned clean framework index. No dependency pins
changed. No post-acceptance gameplay edits, rebuilds or launches. Broader
campaign and direct attachment-cleared exit-save limits remain explicit.
No player data changed and no next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35F1 chain visibility candidate (Needs playtest)

Current UI slot 10's chain spans rooms. It vanished when its owning room 43
left the visible-room list during ascent in room 44. The candidate draws only
the attached pole-family object through the native renderer when that room
is absent, including native exit continuity and render replay. Movement,
attachment, room membership and Vanilla are unchanged.
[Note 231](231-d35f1-chain-visibility.md).

Player build and native controls/input/aim/near suites pass. Private routes
verify first-person upward/downward look, descent, Ctrl drop and upper exit;
the Third Person action choice also completes the upper exit. Primitive trace
confirms chain draws in the live process and all three replay workers while
room 43 is absent. User slot-10 playtest and broader campaign coverage remain.

Candidate: `c604343e8378f0f8dcb438e892fa4e1082f3d94ad58cabbfba6085cc1303b306`.
Diagnostic sessions stopped. No player settings/saves/cards, framework source,
generated C or pins changed. No acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. Gameplay captures automatically.


## 2026-10-25 - D35H accepted and closed; D35F1 queued

User requested closeout after recording
a separate backlog job. D35H is Done: OVERHEAD VIEW independently chooses
First Person / Third Person for monkey bars and ceiling hangs, retaining the
existing eye/hands and movement. [Note 230](230-d35h-overhead-perspective.md).

New Todo D35F1 records the user's current UI slot-10 chain disappearing as
Duke climbs toward the top. Backlog only: do not start it until selected.
No chain investigation, fixture capture or gameplay change was performed.

Accepted executable: `3fd09af36c36682d3ca94da1bba1c4bad4229dbd5060c4de3f9410bd78b3a164`.
Authored implementation, tests, manual and job records included in authorized
MusicMonsterMod closeout. Runtime patch re-export unchanged; all 51 changed/new
files reproduce against the pinned clean framework index. No post-acceptance
gameplay edits, rebuilds or launches. Recorded slot-9/campaign coverage limits
remain; no player data changed. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-25 - D35H overhead perspective candidate (Needs playtest)

The user reports first-person monkey bars already working. Confirmed in code:
D35G's mode-7 mantle eye/hands cover ceiling hangs. OVERHEAD VIEW now independently
offers First Person (default) / Third Person in Advanced Action Perspective,
using the existing eye/hands and unchanged D08J4 movement. Schema 47;
`--overhead-view`. See [note 230](230-d35h-overhead-perspective.md).

Player build, controls/input/aim/near suites and 97 profile tests pass. Private
historical grate route covers both choices, all travel directions, object
transfers, edge holds, mouse turning, saved hangs and Ctrl/Space drops. Live
menu cancel/confirm and global P pass. The current slot-9 copy loads on the
moat walkway; its route and user acceptance of the option remain unverified.

Candidate: `3fd09af36c36682d3ca94da1bba1c4bad4229dbd5060c4de3f9410bd78b3a164`.
All diagnostic sessions stopped. No player settings/saves/cards, framework
source, generated C or pins changed. No acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. P selects First Person;
OVERHEAD VIEW is in OPTIONS > ADVANCED > ACTION PERSPECTIVE. CONFIRM saves it.


## 2026-10-24 - D35G accepted and closed out

User accepted. D35G is Done. MANTLE VIEW offers First
Person / Third Person through mantles, ledge hangs, shimmy and water climb-outs,
with a stable eye and native hands. Movement and collision remain unchanged.
See [note 229](229-d35g-first-person-mantles.md) for tests and coverage limits.

Accepted executable: `96cb138081ecd17feda384a95f41ff7d26a49d9721563da34c898e6838d9f41d`.
Authored implementation, tests, manual and job records included in authorized
closeout as MusicMonsterMod. Runtime patch re-exported unchanged and verified
against the pinned clean framework index: all 51 changed/new files matched.
No post-acceptance gameplay edits, rebuilds or launches. Acceptance does not
establish unrecorded whole-campaign or blocked-ceiling coverage. No player data
changed and no next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D35G first-person mantles (Needs playtest)

MANTLE VIEW in Advanced Action Perspective offers First Person (default) /
Third Person for ledge hangs, shimmy, pull-ups and water climb-outs. Stable
body-height eye and native hands; movement/collision/attachment unchanged.
Schema 46, launcher `--mantle-view`. [Note 229](229-d35g-first-person-mantles.md).

Build, native controls/input/aim/near and all 96 profile tests pass. Private
alley, sewer, airborne catch and natural level-6 water exit retain first
person; both action choices, saved hangs, global P and live menu cancel/confirm
pass. Pull-up image sequence and menu inspected. User comfort and broader
campaign/blocked-ceiling coverage remain unverified.

Candidate: `96cb138081ecd17feda384a95f41ff7d26a49d9721563da34c898e6838d9f41d`.
All diagnostic sessions stopped. No player settings/saves/cards, framework
source, generated C or pins changed. No acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. P selects First Person;
MANTLE VIEW defaults to First Person. Gameplay captures automatically.


## 2026-10-24 - D35F accepted and closed out

User accepted. D35F is Done.
CHAIN/POLE VIEW offers First Person / Third Person, with a steady eye and
native hands through chain/pole traversal. Existing movement and attachment
remain unchanged. See [note 228](228-d35f-first-person-poles.md).

Accepted executable: `f8fcbc1703d1c2ff713c9df54c2eef10f794bb647284e002c0277814e6105506`.
Authored implementation, tests, manual and job records included in authorized
closeout as MusicMonsterMod. Runtime patch re-exported unchanged and verified
against the pinned clean framework index: all 51 changed/new files matched.
No post-acceptance gameplay edits, rebuilds or launches. Unlocated solid-pole/
lamppost and natural no-floor-bottom coverage limits remain; acceptance does
not establish unrecorded full-campaign coverage. No player data changed and
no next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D35F first-person chains/poles (Needs playtest)

CHAIN/POLE VIEW offers First Person (default) / Third Person in Advanced
Action Perspective. Stable body eye, column clearance and native hands;
existing movement, attachment, A/D latch and exits unchanged. Schema 45;
launcher `--pole-view`. See [note 228](228-d35f-first-person-poles.md).

Build, native controls/input/aim/near suites and all 95 profile tests pass.
Private chain types 842/841 cover top and airborne catches, circle/look,
descent/exits, explicit drop, pause/save/load, menu cancel/confirm, global view
and Third Person comparison. Shared catch 148's brief camera gap was found
and fixed. Separate solid pole/lamppost and natural no-floor-bottom traversal
remain unverified; user eye/hand/transition comfort acceptance is pending.

Candidate: `f8fcbc1703d1c2ff713c9df54c2eef10f794bb647284e002c0277814e6105506`.
All diagnostic sessions stopped. No player settings/saves/cards, framework
source, generated C or pins changed. No acceptance closeout, commit or push.
Launch: `python3 recomp/tools/local/run.py`. P selects global First Person;
CHAIN/POLE VIEW defaults to First Person; gameplay captures automatically.


## 2026-10-24 - D35E accepted and closed out

User accepted. D35E is Done. LADDER VIEW offers First
Person / Third Person, with a stable body eye and native climbing hands through
plain-ladder traversal. Existing movement and collision remain unchanged.
See [note 227](227-d35e-first-person-ladders.md) for tests and coverage limits.

Accepted executable: `f1a319d4581e1713f7cf2a78c81480a0aa1674916690856c06c4ca5cf9b55ebc`.
Authored implementation, tests, manual and job records included in authorized
closeout as MusicMonsterMod. Runtime patch re-exported unchanged and verified
against the pinned clean framework index: all 51 modified/new files matched.
No post-acceptance gameplay edits, rebuilds or launches. Acceptance does not
establish unrecorded full-campaign or every-costume coverage. No player data
changed and no next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D35E first-person ladder candidate (Needs playtest)

LADDER VIEW in OPTIONS > ADVANCED > ACTION PERSPECTIVE offers First Person
(default) / Third Person, live on CONFIRM and saved (schema 44). Plain ladders
retain a stable body eye and native hands through mount, climb, hang and exit;
shared pole/ledge transfers keep their earlier policy. Existing movement and
collision remain unchanged. See [note 227](227-d35e-first-person-ladders.md).

Build, native controls/input/aim/near and all 94 profile tests pass. Private
lifecycle, enemy-at-top exit, rung save/load, pause, global view, menu cancel/
confirm and third-person comparison pass within the note's coverage limits.
The final extra 120-setting route covers failed grab, standing catch and
hang-to-ladder transfers. Camera comfort, hands and near-panel feel await the
user's playtest. No full-campaign or every-intermediate-frame certification.

Candidate: `f1a319d4581e1713f7cf2a78c81480a0aa1674916690856c06c4ca5cf9b55ebc`.
All diagnostic sessions stopped. No player settings/saves/cards, framework
source or pins changed. New getter hook generated normally; no hand-edited
C. No acceptance closeout, commit or push. Launch:
`python3 recomp/tools/local/run.py`. P selects First Person; capture is automatic.


## 2026-10-24 - D35D accepted and closed out

User accepted. D35D is Done. PUSH/PULL VIEW offers
First Person / Third Person, with a stable body eye and native hands during
grab/push/pull. Movement and limits remain unchanged. See
[note 226](226-d35d-first-person-push-pull.md) for tests and coverage limits.

Accepted executable: `09c5d8237e1f6da7da0c2651cf794ec27e1db12c466f88cebe7f9d558c0bca45`.
Implementation, tests, manual and job records included in authorized closeout
as MusicMonsterMod. Runtime patch re-exported unchanged and verified against
the pinned clean framework index: all 51 modified/new files reproduced.
No post-acceptance gameplay edits, rebuilds or launches. Acceptance does not
establish unrecorded full-campaign or damage-interruption coverage. No player
data changed and no next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D35D first-person push/pull candidate (Needs playtest)

PUSH/PULL VIEW offers First Person (default) / Third Person under Advanced
Action Perspective. Stable body eye, native arm poses and ordinary world-depth
near clipping; existing movement, lanes and limits unchanged. Global Third
Person wins. Schema 43; launcher --push-view. See [note 226](226-d35d-first-person-push-pull.md).

Build, native controls/input/aim/near and all 93 profile tests pass. Four prior
private dumpster/symbol-block saves pass acquisition with W held, stop/reverse,
boundaries, looking around, blocked fire and release/redraw at 120 FPS setting:
1,072 sampled states retained first person, including 991 push states. At 60,
menu cancel/confirm, global view, pause and private grab save/load pass. Opposite
dumpster-face regrab, fixed-object exclusion and held W+E mantle also pass.
Eye height, hand visibility and transition feel await user playtest.

Candidate: `09c5d8237e1f6da7da0c2651cf794ec27e1db12c466f88cebe7f9d558c0bca45`.
All diagnostic sessions stopped. No player data, framework source, generated C
or pins changed. No commit, push or acceptance closeout. Launch:
`python3 recomp/tools/local/run.py`. P selects global First Person; gameplay
captures automatically.


## 2026-10-24 - D35C accepted and closed out

User accepted. D35C is Done. JETPACK VIEW offers
First Person / Third Person, applies live on CONFIRM and persists independently
of the flight scheme. Global third person wins; flight exits follow the current
global view. See [note 225](225-d35c-jetpack-perspective.md).

Accepted executable: `9265a3f7b044df83eb47ba3de49e310993eabae3358892f8b24da772389f4053`.
Implementation, tests, manual and job records included in authorized closeout
as MusicMonsterMod. Runtime patch re-exported unchanged and verified against
the pinned clean framework index: all 51 modified/new files reproduced.
No post-acceptance gameplay edits, rebuilds or launches. User acceptance does
not establish unrecorded water/contact or full-campaign coverage. No player
data changed and no next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D35C jetpack perspective candidate (Needs playtest)

JETPACK VIEW in OPTIONS > ADVANCED > ACTION PERSPECTIVE offers First Person
(default) / Third Person, live on CONFIRM and persistent independently of the
flight scheme. Global third person wins; leaving flight follows the current
global view. Shared resolver/replay policy and accepted D11F bridges reused.
Schema 42; launcher --jetpack-view. No flight, fuel, hover or flame code changes.
See [note 225](225-d35c-jetpack-perspective.md).

Player build, native controls/input/near-clipping/EDuke32 fuel suites and all 92
profile tests pass. Private real-menu cancel/confirm, airborne switching,
flight save/load and relaunch passed. Two-level third-person routes cover all
three schemes (1,066 samples, 775 in flight). Platform descent passed 138 active
samples; mirror capture shows reflected flames. Sound continuity checked by
native loop handle with dummy audio, not listening. Natural water/contact
interruptions and camera-transition feel remain for user playtest. Final EDuke32
fuel-out/fall/landing, global view toggles, pause/resume and flight save/load
also passed. All diagnostic sessions stopped.

Candidate: `9265a3f7b044df83eb47ba3de49e310993eabae3358892f8b24da772389f4053`.
No player data, generated C or framework sources changed. No acceptance
closeout, commit or push. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D10B1 accepted and closed out

User accepted. D10B1 is Done. Native third-person
obstruction handling and Duke/scenery fading are the default again; D10B is
available only with explicit developer opt-in `DNTTK_TIGHT_CAMERA=1`.
The earlier fade-curve experiment is superseded and removed. No other job
started. Accepted executable:
`eb44c596365fdc76922aff91fd294be84510ce497a8c133436ae82f065aa5cb5`.

Build, controls (unset/0/1) and near-clipping tests passed as recorded below.
User acceptance does not establish exhaustive campaign verification. Authored
implementation, tests, manual and job records included in authorized closeout
as MusicMonsterMod. Runtime patch re-exported unchanged and checked against
the clean pinned framework index. No post-acceptance gameplay edits or rebuild.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D10B1 rollback candidate (Needs playtest)

User's slot-6 comparison found native box translucency useful during combat;
D10B's opaque scenery reduced visibility. Logged D10B1 before implementation.
Ordinary launch now uses the former `DNTTK_TIGHT_CAMERA=0` behavior: native
third-person obstruction/fade handling, no D10B compression, centering,
follow overrides or patterned Duke dissolve. Only explicit
`DNTTK_TIGHT_CAMERA=1` enables the historical D10B comparison. No saved setting
changed. Earlier and subsequent jobs remain intact. The unaccepted later-fade
curve experiment was removed; its historical record is retained below.

Build PASS. Native controls suite PASS with environment unset, 0 and 1;
near-clipping suite PASS, including native third-person occluder input and
retained first-person suppression. Default tests cover native minimum/follow,
untouched Duke fade and disabled replay coverage. Updated two old assertions
that assumed D10B was always active. Logs: `recomp/analysis/d10b1/` (local).
Candidate SHA-256: `eb44c596365fdc76922aff91fd294be84510ce497a8c133436ae82f065aa5cb5`.
No new live gameplay observation; slot-6 acceptance of this build and cramped
routes remain for user playtest. Framework modifications were not changed;
shared renderer/replay support remains inert by default. No commit/push or
acceptance closeout. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D10B later proximity fade (Needs playtest)

User requested a later, gentler fade with the existing spatial pattern.
Coverage now transitions over 450-1350 world units (previously 650-1700),
keeping Duke solid closer to the camera. At centered distance 1200, coverage
is about 93% instead of 54%. Shoulder relief and camera behavior are unchanged.
Player build and native controls regression suite passed. No live visual
verification in this follow-up; user playtest remains. No framework edits,
commit, push or acceptance closeout. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-24 - D35B accepted and closed out

User accepted. D35B is Done: SWIMMING VIEW
selects First Person / Third Person, applies live on CONFIRM, and persists
independently of swimming pace. Global third person wins; exit follows current
global view. Mantles retain their existing policy. See [note 224](224-d35b-swimming-perspective.md).

Accepted executable: `37b2f270bb73c026ac094963adf283e82083f565cba536d31d71130d1d7558b5`.
Implementation, tests, manual and supporting documentation are included in
authorized closeout as MusicMonsterMod. Runtime patch re-export unchanged;
clean pinned-framework verification reproduced all 51 modified/new files.
No gameplay edits, rebuilds or launches at closeout. Existing coverage limits
remain recorded. No next job started; D35 research review status is unchanged.
Launch `python3 recomp/tools/local/run.py` with saved preferences.


## 2026-10-24 - D35B swimming perspective candidate (Needs playtest)

SWIMMING VIEW in ADVANCED > ACTION PERSPECTIVE offers FIRST PERSON (default)
or THIRD PERSON. CONFIRM applies live and persists independently of
swimming pace. Global third person wins; exits follow current global view.
Mantles retain their third-person policy. Schema 41; launcher --swim-view.
See [note 224](224-d35b-swimming-perspective.md).

Player build, native controls/input and all 91 profile tests pass. Private
menu cancel/confirm, live switch, underwater load/relaunch and 64 two-level
matrix samples pass (both paces/views, configured 60/120 FPS). Natural entry/
exit and transition feel await user playtest. Candidate:
`37b2f270bb73c026ac094963adf283e82083f565cba536d31d71130d1d7558b5`.
No player data changed; diagnostic processes stopped. No framework edits,
acceptance closeout, commit or push. D35 research is complete as a deliverable,
with its review status unchanged. No next job started.
Launch `python3 recomp/tools/local/run.py`; select first person with P if needed,
then try both SWIMMING VIEW choices. Gameplay captures automatically.



## 2026-10-24 - D35A accepted and closed out

User confirmed unchanged behavior and explicitly requested closeout. D35A is
Done: shared presentation policy, replay-safe resolved state and settings
helpers, with current action support and guards preserved. No new action
options. See [note 223](223-d35a-action-perspective.md).

Accepted build: `d0710eb9081889a13856dc12a203cccc27a4fd09b169ed1bb264a420e4db8fc3`.
Implementation, tests and supporting documentation are included in authorized
closeout as MusicMonsterMod. No gameplay edits, rebuilds or launches at
closeout. D35B-D35N remain unstarted; D35 research status remains Needs review.
Launch `python3 recomp/tools/local/run.py` with saved preferences.


## 2026-10-24 - D35A foundation candidate (Needs playtest)

The shared presentation resolver, replay-safe policy state and settings helpers
are implemented. Existing first-person support/fallbacks and action permissions
are preserved. No action toggle is exposed before its implementation. Launcher
wording now reflects accepted swimming/jetpack support. See
[note 223](223-d35a-action-perspective.md) for changes and evidence.

Player build, controls/input/profile tests and private offscreen view/save-load
and menu cancel/confirm/resume checks passed. User regression playtest remains.
Candidate: `d0710eb9081889a13856dc12a203cccc27a4fd09b169ed1bb264a420e4db8fc3`.
No acceptance closeout, commit or push; prior D35 research and framework changes
preserved. Launch `python3 recomp/tools/local/run.py` with saved settings.

## 2026-10-24 - D35 first-person audit ready for review

Research only: [note 222](222-d35-first-person-audit.md) inventories host camera
ownership, blend/release/reset and indirect anchor failures, native special-view
entry/exit, supported actions, missing action perspectives and configuration.
D35 is Needs review; D35A-D35N are Todo and none is started.

Swimming and jetpack FP are already accepted; only per-action legacy-view
choices are missing. Push/pull and attached traversal explicitly yield FP.
Doors and mirror interactions are user-confirmed transitions with exact native
causes still awaiting traces, tracked separately as D35M/N. Damage/inventory,
other scripts and death have focused research stages. Whole-campaign coverage
remains D22; no claim of exhaustive dynamic event coverage.

Recommended start after research acceptance: D35A shared policy, then D35B/C
small configuration jobs; reproduce doors/mirrors early, then bounded push/pull
and climb work. No gameplay/settings/animation changes, builds or launches;
existing framework modifications preserved. No commit/push or acceptance
closeout. Current saved-settings launch remains:
`python3 recomp/tools/local/run.py`.


## 2026-10-24 - D10B accepted and closed out

User accepted. D10B is Done. Accepted
collision-aware third-person compression, shoulder centering and eased return,
Duke-only proximity fade, and solid near doors/walls. Saved framing, Vanilla
and Original camera behavior are preserved.
Accepted build: `4396ea72a48d95b6de13999501ff8b4f53f46515533b8aa7d7a6ca42d54429eb`.

Implementation, regression tests, exported framework patch and documentation
included in authorized closeout as MusicMonsterMod. Existing test evidence and
limits remain in [note 221](221-d10b-tight-camera.md). No post-acceptance gameplay
edits, rebuilds or launches. Runtime patch re-exported and verified against the
clean pinned framework. No next job started.
Launch `python3 recomp/tools/local/run.py` with saved preferences.


## 2026-10-24 - D10B tight-space camera candidate (Needs playtest)

Collision-aware third-person compression, shoulder centering, held/eased return
and Duke-only proximity fade on OpenGL are implemented. Near doors/walls stay
solid. Saved framing is preserved; Vanilla and Original camera retain their
behavior. Software retains the native body fade.

Build, controls/input/aim/near-clipping and replay codec tests pass. Final private
60/120 FPS apartment routes passed yaw/shoulder/view changes, firing and private
save/load; the sewer ladder-bottom heading sweep also completed. Runtime patch
exported and verified against the clean pinned framework. See
[note 221](221-d10b-tight-camera.md) for evidence and remaining acceptance.

Candidate: `4396ea72a48d95b6de13999501ff8b4f53f46515533b8aa7d7a6ca42d54429eb`.
User playtest remains for camera feel, fade appearance and wider campaign routes.
No commit, push or acceptance closeout. Launch `python3 recomp/tools/local/run.py`
with saved preferences; select third person (P by default) to try D10B.


## 2026-10-24 - D11F accepted and closed out

User accepted. D11F is Done. Accepted first-person
jetpack flight in all three schemes, with Modern/EDuke32 floor/platform hover,
descent below departed platforms, release-height retention and mirror flames.
Accepted build: `85d6969593b96e0dc0b8358e310daca0b83e31e0f12ee95780bcf191042a3fd9`.

Implementation, regression tests and documentation included in authorized
closeout as MusicMonsterMod. Existing test evidence and limitations remain in
[note 220](220-d11f-first-person-jetpack.md). No post-acceptance gameplay edits,
rebuilds or launches. Runtime patch re-exported unchanged and verified against
the clean pinned framework. No next job started; user chooses next work.
Launch `python3 recomp/tools/local/run.py` with saved preferences.


## 2026-10-24 - D11F slot 12 platform correction (Needs playtest)

The earlier ground-level fix trusted a stale native floor cache. A fresh native
collision sweep now prevents descent onto platforms from ending flight and
allows Ctrl to descend below them after leaving. Space/Ctrl release keeps the
new height. Modern 60 FPS / EDuke32 120 FPS private slot-12 routes pass;
final EDuke32 route includes release-height and J-off checks (138 samples).
Native controls and EDuke32 fuel/toggle/safety suites pass. See
[note 220](220-d11f-first-person-jetpack.md) for setup limits and mirror evidence.

Candidate `85d6969593b96e0dc0b8358e310daca0b83e31e0f12ee95780bcf191042a3fd9`.
No framework changes, player-save writes, commit, push or acceptance closeout.
Launch `python3 recomp/tools/local/run.py`; user slot-12 playtest remains.


## 2026-10-24 - D11F ground-hover and mirror follow-up (Needs playtest)

Modern/EDuke32 Ctrl descent keeps the pack running at a low ground-level hover,
including its sound and flames; release holds, Space climbs and J shuts it off.
The mirror now receives the flame flags consumed by the primary Duke draw.
Classic and Vanilla physics remain unchanged. Build/native controls (including
EDuke32 fuel/toggles), input, aim and near-clipping suites pass. Private Modern
60 FPS / EDuke32 120 FPS club-floor routes passed 248 samples, including J-off;
mirror flames visually verified. Remaining user playtest and limitations are in
[note 220](220-d11f-first-person-jetpack.md).

Candidate `46a93ab9f8eef1a500275f4013a3bd59b98efba9484b25dc9bd8e0151a9fe769`.
No framework edits, commit, push or acceptance closeout.
Launch `python3 recomp/tools/local/run.py`; press P if needed.


## 2026-10-24 - D11F first-person jetpack candidate (Needs playtest)

Modern, Classic and EDuke32 retain selected first person through flight,
with a stable eye and presentation coverage for pack-off/fuel-out/landing.
Flight physics, controls and third-person policies remain unchanged.
[Note 220](220-d11f-first-person-jetpack.md) records implementation and limits.

Build/native suites pass. Two-level 120 FPS flight matrix: 1,070 samples.
Final executable: native controls plus 224 Modern/EDuke32 60 FPS transition
samples, including flight save/load, pause/resume, toggles and fuel-out.
Broader campaign/weapon/clipping coverage and user camera-feel acceptance remain.
Candidate `9912e67e4ba820de6b620bf6727c7990125c5c8578261e8b21e98050e76c2438`.

No framework edits, commit, push or acceptance closeout. Private diagnostic
sessions stopped. Launch `python3 recomp/tools/local/run.py`; press P if needed.


## 2026-10-24 - D08S accepted and closeout authorized

User accepted. Revision 4 is accepted:
J starts immediately, ground starts lift slightly, and midair starts hold
the activation height without a boost. Modern and EDuke32 share these
controls; EDuke32 retains its 61-second fuel rule. D08S is Done.

Implementation, tests and player documentation are included in closeout.
Existing build/native tests and private 60/120 FPS evidence stand; no
post-acceptance gameplay changes or additional game launches. Runtime patch
re-exported unchanged and verified against the clean pinned framework.
Commit and push authorized as MusicMonsterMod. No next job started.

## 2026-10-24 - D08S revision 4: no midair boost

Latest user clarification: ground starts keep the accepted lift; airborne
starts arrest vertical movement and hold the activation height. Modern and
EDuke32 now skip both startup lift and extra host floor-clearance climb on
air activation. Native collision and explicit Space/Ctrl controls remain.
[Note 219](219-d08s-instant-jetpack.md).

Build/native controls suites pass. Private jump/falling-restart checks at
60/120 FPS held exactly; ground lift remains 642 units. Candidate:
`8e976893091271ddbaaa019878cba08f5acede6874433336fcdfca69a611b548`.
Needs playtest. No closeout, commit, push or next job.

## 2026-10-24 - D08S revision 3: Modern midair activation

User accepted the lift/controls and requested J activation in midair too.
Modern now starts flight during jumps/falls; rapid off/on can reverse the
pack's own closing transition. The accepted lift/flight feel and fuel are
unchanged. [Note 219](219-d08s-instant-jetpack.md).

Build/native suites pass; private live rising-jump and rapid falling off/on
checks pass at 60/120 FPS. Candidate:
`d57f64b3c33bdff4182b5bc66f81f5a933abc26e26c14428f0018389214e7ae6`.
D08S remains Needs playtest for this addition. No commit/push or next job.
Launch `python3 recomp/tools/local/run.py --jetpack modern` (saves Modern).


## 2026-10-24 - D08S revision 2: J-only lift in Modern

User supplied `research/screencaps/eduke32-jetpack.mp4` and corrected Modern:
J must start flight and lift slightly without Space. Modern now enters
flight from grounded J; Modern and EDuke32 share a short automatic lift
through native velocity/collision, then hover. Their fuel rules remain
unchanged; Classic still requires Space. [Note 219](219-d08s-instant-jetpack.md).

J-only private live checks pass at 60/120 FPS (640-642 unit rise and stable
hover); controls and D08S native suites pass, including early Ctrl override.
Candidate `6564b4e4101957de920a0773dedc4237a25ba761c593462cd635097dee7ed89c`.
D08S remains Needs playtest. No commit/push or next job.
Launch `python3 recomp/tools/local/run.py --jetpack modern` (saves Modern).
Press J alone; Space climbs further and Ctrl descends. Capture is automatic.


## 2026-10-24 - D08S candidate ready for playtest

D08S is Needs playtest. The new `eduke32` jetpack scheme gives instant J
activation on ground/in midair, instant J-off/fuel-out into a fall, and a
61-second full tank including hover. Existing Modern flight supplies movement,
hover and collision; native landing/water transitions close the pack.
[Note 219](219-d08s-instant-jetpack.md) records implementation and evidence.

Player build, native controls/input/aim and 89 profile tests pass. Private
60/120 FPS tank runs timed about 61.1 seconds; live toggles, movement/fire,
pause, landing, water and Modern/Classic regressions are recorded. Wider
campaign and user feel remain acceptance work. No framework edits, commit
or push. Candidate:
`de95de02b313f248375862ab39bcc46405807473f5bf96dd135c670dc1a1f887`.

Launch `python3 recomp/tools/local/run.py --jetpack eduke32`. This saves the
scheme; `--jetpack modern` restores the existing default. J on/off, Space up,
Ctrl down, WASD/mouse; capture is automatic. Flight remains third person
(D11F is separate). No next job started.


## 2026-10-24 - D08Z6 accepted and closed

User accepted revision 2 and explicitly requested lock-in/closeout. D08Z6 is
Done. [Note 218](218-d08z6-blocked-run-jumps.md) records forward carry after
clearance and first-press response during grounded run stops, with native
and live evidence and the separate diagnostic reload-halt limitation.
Earlier Needs playtest entries below are historical.

Accepted executable:
`e250b5b5ec43c2a2a8fd1c39e6ab414b89d90d3b0329979dbdb42ba05a7fa78f`.
No gameplay edits, rebuild or new live test after acceptance. Runtime patch
re-exported unchanged and verified against clean pinned framework
`08ec704a974b1f3a16335b4afeb340b9eff19926`: all 51 files match. Pins unchanged.
Implementation, tests, manual and documentation commit/push explicitly
authorized as MusicMonsterMod. No next job started.

Launch `python3 recomp/tools/local/run.py`. Current saved settings select
manual jumping and slide walls. Slot 10: Shift + W against the step, then
one Space tap. P changes view; capture is automatic.


## 2026-10-24 - D08Z6 revision 2: first Space press

User reports the first Space press does nothing. Reproduced a short tap during
grounded stop animation 94 expiring before idle; the earlier 2-second waits
missed this interval. Manual running now starts the same 96 preparation from
grounded 94/95 on a fresh press, with camera/epoch/identity and action guards.
Forward carry and original clearance remain intact. [Note 218](218-d08z6-blocked-run-jumps.md).

Build and controls suite pass. Single-tap tests cover both views at 60/120 Hz,
early/late stop and settled idle. Candidate is Needs playtest, not accepted.
Executable `e250b5b5ec43c2a2a8fd1c39e6ab414b89d90d3b0329979dbdb42ba05a7fa78f`.
A preliminary private reload dispatch halt and its evidence limits are in
note 218; valid jump tests used fresh launches. No framework edits or commits.
Launch `python3 recomp/tools/local/run.py`; UI slot 10, Shift + W into the
step then one Space tap. P switches views; capture is automatic.


## 2026-10-24 - D08Z6 candidate ready for playtest

D08Z6 is Needs playtest. [Note 218](218-d08z6-blocked-run-jumps.md) records
the blocked-run standing-speed cap and bounded manual air-steering correction.
The existing 97 -> 98 clearance handoff now permits held running input to
build toward normal running-jump speed, preserving the native vertical arc
and collision. Walking, assisted, ordinary running and Vanilla are unchanged.

Player build and native controls/input/aim suites pass. Private live routes
cover both views at 60/120 Hz, slot-10 middle/right approaches, early and late
release, lateral steering, and matched accepted-build obstacle/open-run checks.
Same tested apex; greater forward carry onto the target ledge. Player saves,
cards and settings unchanged; diagnostic games stopped. Wider geometry and
user feel remain acceptance work. No framework edits, commit or push.

Candidate executable: `eff4617cd7d7558db0f1308c3d742bbbc6d4e0655f53d5007bca8348eaa56045`.
Launch `python3 recomp/tools/local/run.py`. Current player settings already
select manual jumping and slide walls. Load UI slot 10, hold Shift + W into
the step near its right corner until stopped, then press Space without
releasing Shift + W. P changes view; capture is automatic. No next job started.



## 2026-10-24 - D08AF accepted and closed

User accepted the plunge-to-swimming handoff and explicitly requested lock-in
and closeout. D08AF is Done. [Note 217](217-d08af-plunge-swim-handoff.md)
records the accepted horizontal blend, native resistance/collision/release
behavior and existing test limits. No gameplay edits, rebuild or new live
test after acceptance; earlier candidate entries below are historical.

Accepted executable:
`710de20931fbebc816ef47e3b601b0b76afb381a6f1c4fafd4c84f7d22d1605c`.
Runtime patch re-exported unchanged and verified against clean framework pin
`08ec704a974b1f3a16335b4afeb340b9eff19926`: all 51 files match. Pins unchanged.
Implementation/tests/manual/documentation commit and push explicitly authorized
as MusicMonsterMod. Wider campaign geometry remains unexhausted. D08Z6 remains
Todo; no next job started.

Launch: `python3 recomp/tools/local/run.py`. Capture is automatic; P changes
camera view. SWIMMING MODERN includes the accepted handoff.


## 2026-10-24 - D08AF candidate ready for playtest

D08AF is Needs playtest. [Note 217](217-d08af-plunge-swim-handoff.md) records
the native residual-fall motion dip and bounded horizontal swim-input blend.
The accepted-binary comparison shows a reduced slot-9 late motion dip, equal
sampled entry depth and identical released-input final XYZ/zero velocity.
24 candidate entry routes cover both cameras, 60/120 Hz and two water
locations; separate swim/oxygen/fire/Original/Vanilla checks complete.
All 40 player save/card files retain their hashes. User feel and wider
geometry acceptance remain outstanding. No commit/push or next job started.

Launch `python3 recomp/tools/local/run.py`. Load UI slot 9, hold Shift + W,
press Space and keep moving into the water. Judge the end of the plunge;
release/reapply W as a second check. P switches cameras. Capture is automatic.
The previous D08AF Todo entries below are historical.

## 2026-10-24 - D11E accepted and closed

User accepted first-person swimming and explicitly requested lock-in/closeout.
D11E is Done. [Note 216](216-d11e-first-person-swimming.md) records the accepted
stable swim eye, animated weapon display, replay publication, holster-camera
continuity and deliberate third-person mantle behavior, with test limits.

Accepted executable:
`6725addce03114878375d08d81331a4bd4032aa5169d21fff74a586602b73ea6`.
No gameplay changes, rebuild or new live test after acceptance. Existing native
and live results were reviewed; acceptance does not add unperformed coverage.
Implementation, tests, manual and research/candidate notes are in closeout.
Runtime patch re-exported unchanged and verified against clean framework pin
`08ec704a974b1f3a16335b4afeb340b9eff19926`: all 51 files match. Pins unchanged.
Commit/push explicitly authorized as MusicMonsterMod.

D08Z6 (slot-10 blocked-run ledge jump) and D08AF (slot-9 plunge-to-swim
hesitation) remain Todo. No next job started. Earlier D11E Needs review /
Needs playtest entries below are historical.

Launch: `python3 recomp/tools/local/run.py`; P selects first person if needed.
Space ascends, Ctrl dives, E climbs out. Capture remains automatic.


## 2026-10-24 - D11E candidate ready for playtest

User authorized first-person swimming implementation after the research phase.
D11E is Needs playtest. [Note 216](216-d11e-first-person-swimming.md) records
the stable surface/underwater eye, animation-channel swim weapon display,
replay publication, swim holster presentation guard and early mantle override.
Mantles still use third person and return to the selected view on supported land.

Player build and final native controls suite pass, with new swimming/weapon/
worker/transition coverage. Input, aim and near-clip suites pass. Evidence
includes 415 swimming samples across levels 2/6 at configured 60/120/240,
real keyboard holster/P/pause/console/save-load checks, plus final first/third/
Vanilla and actual 4:3 regression captures. Note 216 distinguishes candidate
revisions and failed diagnostic attempts. Full natural entry/climb-out routes,
wider geometry/costume coverage and user feel remain acceptance work.

Candidate executable:
`6725addce03114878375d08d81331a4bd4032aa5169d21fff74a586602b73ea6`.
Accepted pre-D11E baseline remains `95b61d027a5b0a3bf152d8fb59a1ab3881a6bc9dc173ef4eb8c879902de9e88f`.
Private test profiles/cards only; diagnostic game/Xvfb processes stopped.
No framework/generated-C/media changes, commit or push. No new job started.
Launch `python3 recomp/tools/local/run.py`; press P if needed. Space ascends,
Ctrl dives, E climbs out; capture is automatic.


## 2026-10-24 - D11E swimming first-person research ready for review

User selected D11E for deep research before implementation. The board now says
Needs review (research; implementation outstanding).
[Note 215](215-d11e-first-person-swimming-research.md) is the implementation
handoff: current source contracts, six owned-EXE guard matches, original camera
flow, 360 private baseline samples in levels 2/6 at configured 60/120 FPS,
proposed eye/weapon/replay work and explicit remaining questions/test matrix.

The first-person preference survives swimming; current source deliberately
refuses the eye view. Raw neck position changes by hundreds of units with swim
posture, so merely removing that refusal is insufficient. Research supports a
bounded prototype, not finished waterline/weapon rendering. Preserve current
swim physics, oxygen, combat, costume lookup and D26B ownership. Decide and
verify the existing temporary third-person mantle exception explicitly.

No gameplay/framework edits or rebuild; accepted executable remains
`95b61d027a5b0a3bf152d8fb59a1ab3881a6bc9dc173ef4eb8c879902de9e88f`.
No player saves/cards/settings used by diagnostics; private test processes
stopped. No commit/push. Local evidence: `recomp/analysis/d11e-research/`.
Implementation, visual playtesting and acceptance remain outstanding.


## 2026-10-24 - D08T6 accepted and closed

User explicitly authorized completion notes, Done status, commit and push.
D08T6 now ties its acquisition-versus-held-travel investigation to accepted
D08T7 lane reacquisition and D08T8 apartment-platform pull-up/drop.
[Note 211](211-push-pull-lock-zones.md) preserves the original research and adds
completion evidence, corrected location and links to both implementation records.

Documentation-only closeout after source/native-assertion/retained-evidence
review; no build, new live test or gameplay/framework edits. Accepted executable
remains `95b61d027a5b0a3bf152d8fb59a1ab3881a6bc9dc173ef4eb8c879902de9e88f`.
Wider placement coverage remains limited. The intermittent reload GPU halt is
still unresolved; note 213's recurrence guidance applies. No next job started.
Earlier Needs review entries for D08T6 below are historical.


## 2026-10-24 - D08T8 accepted and closed

User confirms the apartment-platform fix works exactly as intended and
explicitly authorizes lock-in and closeout. D08T8 is Done. Accepted build:
`95b61d027a5b0a3bf152d8fb59a1ab3881a6bc9dc173ef4eb8c879902de9e88f`.
Implementation, native tests, manual and evidence are included in closeout.
[Note 214](214-d08t8-alley-platform-hang.md) preserves test coverage and limits.
The private high-refresh reload GPU halt remains unresolved; revisit note 213
if it recurs. This acceptance does not claim that GPU problem was fixed or
that every campaign placement was tested. No subsequent job is started.
Earlier Needs playtest entries below are historical.

## 2026-10-24 - D08T8 candidate ready for playtest

Implemented the apartment-platform pull-up retry using the original clearance
query, plus Space-to-Down drop with held-input consumption. Dumpster/dragging
and platform route pass; W, Space, S, pause, stowed climbing and fresh regrab
pass in private runs. Native controls/input/aim pass; Vanilla remains original.
Both cameras reach the platform. One first-person 120 FPS private hang reload
halted with GP0 0x1F323232; subsequent baseline/candidate restores passed.
Cause unresolved and live post-mortem capture incomplete; see D20G recurrence
checklist and [note 214](214-d08t8-alley-platform-hang.md). No GPU changes.

D08T8 is Needs playtest, not accepted. Wider placement/obstruction matrix and
fresh live ladder/ceiling/crouched-escape checks remain. Test processes stopped;
all 41 player source hashes unchanged. No framework edits or commit/push.
Candidate identity and test evidence are in note 214. Earlier entries below
are historical, including the pre-fix executable and reproduction-only status.

## 2026-10-24 - D08T8 apartment platform hang reproduced

User corrected the location: current UI slot 7, climb the dumpster successfully,
then mantle the apartment platform directly ahead. Dragging checks pass by user
report. Two private routes reach the platform hang; separate W/Space/S checks
confirm W cannot pull up, Space cannot drop, S releases. Mode 6, animation 149;
host pad routes all three inputs with capture active. Cause remains open.

[Note 214](214-d08t8-alley-platform-hang.md) records evidence and limits.
D08T8 is Needs review for this requested reproduction, with fix outstanding.
D08T6 remains Needs review; D08T7 remains Done. All 41 player source files
unchanged; test processes stopped. No gameplay/framework edits, build or
commit/push. Accepted executable remains `0a4f3a5a5837e867936095107c2ae6f5f20dc33e4007ab88113ae3708e117078`.


## 2026-10-24 - D20G investigation accepted and closed

D20G is Done by explicit user instruction. 82 private restores across accepted
D08T7 and pre-D08T7 D08T5 passed; the original slot-11 GPU halt remains
unreproduced, with cause and regression origin unresolved. No fix is claimed.

**If similar save/load GPU halts, wrong colors or scrambled geometry recur,
consult Done job D20G and [note 213's recurrence checklist](213-d20g-slot11-load-halt.md#recurrence-checklist-for-future-done-job-reviews).**
Capture live mod-memory aperture/Expansion 1 as well as RAM before quitting;
the earlier RAM-only DMA walk was invalid after its aperture link. Retain load
sequence, settings, binary hashes and host history. Mid-composition host render
state is a diagnostic lead, not a proven cause. D20C remains relevant background.

No gameplay/framework changes or rebuild. Current accepted executable remains
`0a4f3a5a5837e867936095107c2ae6f5f20dc33e4007ab88113ae3708e117078`.
Player files unchanged. User authorized documentation/commit/push closeout.
D08T8 remains Todo; await the user's next selection.

Launch: `python3 recomp/tools/local/run.py`; automatic gameplay capture.


## 2026-10-24 - D08T7 accepted and closed; D20G next after context clear

User: the mechanic was solid after several tests, then explicitly
requested backlog creation and commit/push to lock in the completed task.
D08T7 is Done. Accepted executable:
`0a4f3a5a5837e867936095107c2ae6f5f20dc33e4007ab88113ae3708e117078`.
Implementation, tests, manual and evidence are part of authorized closeout.
No gameplay edits or rebuild after acceptance; player files unchanged.
Runtime patch re-exported unchanged and verified against clean pin
`08ec704a974b1f3a16335b4afeb340b9eff19926`: all 51 files match.

**Next work: D20G (Todo), only after fresh context.** Investigate the captured
UI slot 11 reload GPU fatal halt, assess regression versus baseline and whether
any fix is necessary. [Note 213](213-d20g-slot11-load-halt.md) is the intake.
This closeout does not start that investigation or implement a speculative fix.
After its review/closeout, return to push/pull work; D08T8 remains Todo.
D08T6 is the earlier research record, still Needs review on the board.

Launch: `python3 recomp/tools/local/run.py`; automatic capture.


## 2026-10-24 - UI slot 11 reload fatal halt captured (08:46:44 BST)

User reports D08T7's mechanic is solid across several tests, but asked to inspect
an app frozen while loading UI slot 11 before giving further feedback. No job
acceptance closeout or commit/push was requested.

`session-20261024-083523.log`: internal slot 10 preflight/apply succeed, 20.2 ms
restore and 22.9 ms total load; then fatal GPU GP0 command 0x1F, word 0x1F20161D.
The same slot loaded successfully earlier in the session. At capture, debug
frame is 40732 and savestate generation 4 reports last load successful. The
fatal dump shows GPU DMA channel 2 active. This establishes a post-restore
emulation halt, not a host process crash or proof of a corrupt save. Root cause
and any relationship to D08T7 remain unproven; do not suppress the opcode blindly.

Private evidence: `recomp/analysis/slot11-halt-20261024/`: copied session log,
28 MB automatic fatal dump, full 2 MiB live RAM, debug status/input, system journal,
process snapshot, private copies of current UI slots 11/12 and SHA-256 manifest.
All six source save/sidecar/thumbnail files unchanged. Debug quit initially
reported busy/frozen; the app exited before the subsequent TERM attempt (PIDs
already absent). No application process remains. No gameplay or framework edits.

Host snapshot at 08:47:44: CPU/I/O/memory pressure avg10/avg60 zero, about 25 GiB
available RAM, negligible swap, no Timeshift/rsync process found. Journal:
automatic upgrades 08:41:10-08:41:21; Bottles scope ended 08:46:18; PackageKit
ended 08:46:19; firmware metadata refresh 08:47:06. These do not establish host
conditions at every frame or a cause of the fatal GPU command. No OOM or GPU
reset appears in the captured interval. No new reproduction/build was attempted
for this immediate log inspection; preserved evidence supports later isolation.


## 2026-10-24 - D08T7 lane regrab candidate (Needs playtest)

The alley dumpster and three verified LEVEL06 symbol-block lanes can acquire a
new grab when Duke's original floor permission bit is clear. Original alignment,
standing/support/collision checks and the X 7292 ladder cap remain. Fixed LEVEL05
scenery stays fixed. Policy uses authenticated level/type/lane/rotation, not RAM
addresses, slot numbers or previous host grabs, so boundary reloads work.

Private real-input tests pass: boundary regrab/reverse, midpoint, exact return,
save/reload, both dumpster ends, recent slots 9-11, fixed-dumpster control and
first-person preference at 120 FPS with pause/resume. Build and native
controls/input/aim pass, including all 21 level guards. 40 intake-source files
unchanged. See [note 212](212-d08t7-lane-regrab.md) for evidence and limitations.
Candidate: `0a4f3a5a5837e867936095107c2ae6f5f20dc33e4007ab88113ae3708e117078`.

User feel and broader approach coverage remain. D08T8 side mantle is unchanged
and Todo. No framework edits, acceptance closeout, commit or push. Launch:
`python3 recomp/tools/local/run.py`; automatic capture, saved player preferences.


## 2026-10-24 - Push/pull lock-zone research and adjacent mantle backlog

D08T6 is Needs review; D08T7 (lane-wide regrab) and D08T8 (dumpster side mantle)
are Todo. See [note 211](211-push-pull-lock-zones.md). Current source and retained
D08T5 traces show held reverse works at X 7292, but new grabs can fail because
Duke's floor lacks the original grab bit. A mobility policy must also cover
original acquisition and reloads while preserving fixed scenery and guardrails.
The reported side mantle W/Space failure is not freshly reproduced; no common
cause is established. Research only, no build/live run or gameplay changes.
The accepted D08T5 executable remains current. No commit/push or acceptance
closeout. Implementation remains separate incremental work.


## 2026-10-24 - Slot 12 mantle slowdown: not reproduced on user retest

User reported severe slowdowns while pushing the dumpster to its limit, mantling
it and mantling the alley platforms from UI slot 12. The local session log
`recomp/build-local/logs/session-20261024-080422.log` confirms internal slot 11
loaded and emulation fell to 33.0 and 26.7 frames/s around the climbing sequence,
with high-refresh presentation reduced.

Read-only system checks found Timeshift started at 08:00:01 BST and its rsync
processes were still active at 08:07, overlapping the 08:04-08:05 gameplay.
Backup and game shared the same physical disk. At inspection, I/O pressure
averaged about 54% over the preceding minute; about 27 GiB RAM was available
with negligible swap use. Flatpak update activity also overlapped gameplay.
These observations make host contention a suspect, not a proven cause of the
mantle-specific stalls. The log did not contain per-frame profiling, and the
available historical atop sample ended before this gameplay session.

The user then reported they could not reproduce it on another attempt. No code,
settings or background processes were changed by the agent; no regression or
fix is established. Do not reopen mantle work on this evidence alone.

Standing user instruction: whenever performance is reported, check the state
of the computer at the time, including backups and updates, before assuming a
regression. Capture current evidence promptly and correlate system history with
the gameplay log. This rule is also recorded in `AGENTS.md`.

## 2026-10-24 - D08T5 accepted and closed

User accepted. D08T5 is Done: the dumpster stops at slot 7's
X 7292 reference position. Prior build/native/live evidence and existing grab-floor
restrictions are retained in [note 210](210-d08t5-dumpster-limit.md).
Accepted executable: `bf634052fc9cf7758e08474d8c1f87d73d7b259a00e8a9e9cf36f70a9d397459`.
No gameplay edits or rebuild after acceptance. Runtime patch re-exported unchanged
and verified against the clean pin (51 files match). Implementation, tests,
manual and evidence included in authorized MusicMonsterMod closeout.
No next job started. Launch: `python3 recomp/tools/local/run.py`; automatic capture.

Candidate history below predates acceptance.


## 2026-10-23 - D08T5 dumpster ladder limit (Needs playtest)

User selected a new job and authorized immediate work. Current UI slot 7's
LEVEL00 dumpster center is (7292,-9728,13829); Modern push now stops at X 7292,
1126 units before the former boundary. Held reverse and exact return verified;
other pushable support/collision checks and Vanilla retained. Native suites pass.
Real-input slot-7 approach catches the ladder and reaches climbing animation 187.

Existing west-side regrab refusal reproduces on both baseline and candidate:
that floor's original grab bit is clear. No new floor-rule exemption added.
Final spacing/ladder feel awaits user playtest. See [note 210](210-d08t5-dumpster-limit.md).
Candidate: `bf634052fc9cf7758e08474d8c1f87d73d7b259a00e8a9e9cf36f70a9d397459`.
All 36 intake source save files unchanged. No framework changes, commit/push or
acceptance closeout. Launch: `python3 recomp/tools/local/run.py`; automatic capture.


## 2026-10-23 - D08L1 accepted and closed

User accepted (working).
D08L1 is Done: user gameplay confirmation closes the remaining forced-crouch
walk-off acceptance. Native/live tests, Vanilla comparison and unchanged object
edge restrictions are recorded in [note 209](209-d08l1-walk-offs.md). Automated
tests did not reproduce the exact slot-12 climb; that limitation remains recorded.

Accepted executable: `8de27e4cae38b5053c5b456c3fc60ef96a2d2a46df4630dbb7309a8c01a63097`.
No gameplay changes or rebuild after acceptance. Authored implementation, tests,
manual and evidence are included in the authorized MusicMonsterMod closeout.
No next job started. Launch: `python3 recomp/tools/local/run.py`; automatic capture.

Candidate history below predates this acceptance.


## 2026-10-23 - D08L1 walk-offs candidate (Needs playtest)

Standing walks now use the original fall path for larger drops at walking speed.
Modern crouch walking permits collision-checked departures and hands support loss
to the original fall, without snapping down to the floor. Native/loaded forced
kneels can acquire Modern crouch ownership; stand-up still checks clearance.

Build and controls/input/aim suites pass, including all 21 level guards. Accepted
binary comparisons reproduce standing/crouched platform stops and the crouched
bed-edge stop; candidate third-person 60 FPS and first-person 120 FPS routes fall
and land. Slot 9's block still stops at X 8700 and reverses; slot 12's dumpster
still stops at X 8418. All 15 checked player save/sidecar/thumbnail hashes match.

**Primary acceptance remains unverified:** real-input front/side approaches did
not complete the slot-12 mantle. Separate diagnostic top placements fall, but
do not establish the actual forced-crouch escape or ceiling-safe appearance.
The user confirmed they mantled onto it; gameplay acceptance is still needed. Do not mark Done or claim the exact
softlock resolved. See [note 209](209-d08l1-walk-offs.md) for evidence and limits.

Candidate: `8de27e4cae38b5053c5b456c3fc60ef96a2d2a46df4630dbb7309a8c01a63097`.
No framework/pin, media or player-settings edits; no acceptance closeout, commit
or push. Launch: `python3 recomp/tools/local/run.py`; automatic capture.


## 2026-10-23 - D08T3 accepted and closed; D08L1 Todo

User accepted Free Push after final testing of slots 9-12 and explicitly
requested closeout and commit/push. D08T3 is Done: free dumpster movement to the
ladder, box push/pull, stable enemy collision and supported-edge refusal all
confirmed. Accepted executable: `1e6c1004a8d32da3758035c3eca3a90de66de3971ade2a5e4c27731738c3c118`.
No further gameplay changes or rebuild after acceptance. Authored source,
native regression tests, manual and [note 208](208-d08t3-manual-push-pull.md)
are included in closeout; player saves and media unchanged.

**Next selectable job: D08L1 (Todo)** in [the job board](../jobs/traversal.md#d08l1---modern-locomotion---allow-walking-and-crouch-walking-off-ledges).
After pushing the slot-12 dumpster to the ladder and mantling it, low overhead
clearance forces crouching and Duke cannot crouch-walk off. Record this as a
separate locomotion softlock, not a Free Push defect. Investigate original vs
modern ledge restrictions, grounded/crouched support and falling transitions.
Allow standing and forced/voluntary crouched walk-offs while preserving object
ledge safety, jumps, mantles, collision and Vanilla. Not implemented or started.

Candidate history below predates this acceptance.



## 2026-10-23 - D08T3 candidate (Needs playtest)

Review revision: reproduced and fixed the held-W grab timing failure that
escaped the first pass, plus the dumpster crossing its ladder. Flat panels
and complete room object lists now block the dumpster before contact. Final
private routes on slots 9-12 pass held-W grabbing, neutral hold, reverse,
sustained boundary refusal and release; native regressions cover both bugs.
Earlier pause/focus/mantle evidence below is from the first candidate.

Manual held push/pull and supported-edge checks are built. W/S stop immediately
on release, Grab stays held, reverse works, and a blocked object stays held.
Slot 9 stops at its ledge; slot 8's already-floating block is not relocated.
Build/native suites and isolated gameplay checks pass for the supplied objects,
release/pause/focus, saved moving pose, repeated loads and E mantle. User feel,
sound and puzzle-completion acceptance remain. See
[note 208](208-d08t3-manual-push-pull.md) for evidence and limits.

Candidate: `1e6c1004a8d32da3758035c3eca3a90de66de3971ade2a5e4c27731738c3c118`.
No player-save/settings or framework changes. No acceptance closeout, commit or
push. Launch: `python3 recomp/tools/local/run.py`; automatic capture.


## 2026-10-23 - D26B accepted and closed

User accepted the view/control ownership candidate and explicitly requested
closeout. D26B is Done. The authored camera/input changes,
native regression tests, manual and evidence notes are included in the
MusicMonsterMod closeout. No new implementation or build after acceptance.

Accepted executable:
`a7ef7350de0b11fcb8235786e8a790faff19ddcc12dc9c186f6b320b4cc2caec`.
[Note 207](207-d26b-view-ownership.md) records the ownership contract, verification,
deliberate overrides and remaining coverage limits. Runtime patch re-exported
unchanged and verified against the clean pinned framework (51 files match).
No framework/pin or player-save changes. No next job started.
Launch: `python3 recomp/tools/local/run.py`. Automatic capture, no F10 step.


## 2026-10-23 - D26B view/control ownership candidate (Needs playtest)

D26B now covers the user's requested ownership of view/control choices across
console, menus, focus, saves/loads and transitions. Reproduced console/pause
camera teardown on input release. Player preferences now survive inactive
snapshots; authenticated camera presentation is separate from action/capture
permission. Loads and level teardown discard old world-specific camera state;
newly acquired supported cameras start in the selected view, including jumps.

Build and native input/aim/controls suites pass, with all 21 level guards. Six
live first/third-person runs at 60/120/240 FPS cover console, pause, focus, F7,
cross-perspective loads and rapid load/Escape. Final live level transitions,
same-level restart and Vanilla save/pause checks pass. See
[note 207](207-d26b-view-ownership.md) for evidence and explicit coverage limits.
Legacy/Original camera and unsupported traversal retain deliberate overrides;
they do not overwrite the saved view. User gameplay acceptance remains.

Candidate: `a7ef7350de0b11fcb8235786e8a790faff19ddcc12dc9c186f6b320b4cc2caec`.
No commit/push or acceptance closeout. No framework or player-save changes.
Launch: `python3 recomp/tools/local/run.py`. Automatic capture, no F10 step.

## 2026-10-23 - D17Y accepted and closed

User confirmed both slot-8 graphical oddities are completely resolved, fully
accepted the fix and explicitly requested closeout. D17Y is
Done. The missing-animation face filter and direct open upper portal correction
are accepted, with their authored implementation and regression tests included
in the closeout. See [note 206](206-d17y-slot8-rendering.md) for diagnosis,
validated build, capture matrix, native tests and coverage limits.

Runtime patch re-exported unchanged and verified against the clean pinned
framework. No new framework edits or player settings/save changes. No next
job started; wait for the user's selection. Launch:
`python3 recomp/tools/local/run.py`. Gameplay capture remains automatic.


## 2026-10-23 - D17Y rendering candidate (Needs playtest)

Both current slot-8 reports reproduced and corrected in focused captures.
The fire platform was covered by missing-animation faces sampling the live
framebuffer; Modernized now filters those faces from a private mesh copy.
The wall strips were clipped at an open upper portal boundary; Extended draw
distance now extends only the direct taller sky-room neighbor's top edge.
Downstream apertures, valid flame textures and original meshes are preserved.

Build and native near/controls regression suites pass. First/third-person,
4:3/16:9, 60/120 FPS captures pass. Saved Auto was checked offscreen, where
it resolves to 60 without a physical monitor. User playtest and physical-display
Auto remain. See [note 206](206-d17y-slot8-rendering.md) for diagnosis, private
save identity, executable hash, evidence and limits. Player profile and all
39 save/card files unchanged. No framework edits, commit or push.

Launch: `python3 recomp/tools/local/run.py`. Resume captures automatically;
no F10 step. Await the user's slot-8 retest before acceptance/closeout.


## 2026-10-23 - D04B accepted and closed; D17Y queued

User accepted D04B (much better) and authorized the bounded follow-up and
implementation/documentation commit/push. A brief post-load Escape interruption
still recovers automatically; no claim that every split-second interruption is
gone. Quick win: confirmed menu exit bypasses the generic 12-frame capture
cooldown, while requiring a new authenticated gameplay offer. Build and input
regression suite pass; focused live timing checks are in [note 205](205-d04b-control-recovery.md).
Final executable: `41bb0257acb5bd2e89677b5062fad2c74da0ed0e94d08cca546ae9847dd564c5`.
Broader prior evidence and coverage limits remain in that note.

D17Y is Todo: current UI slot 8, jumping while looking at the fire platform to
Duke's right causes severe flicker; turning 90 degrees right and jumping makes
the upper castle walls disappear until landing. User report only; not started.
Choose a job before any further implementation. Framework patch re-exported
unchanged and verified against the clean pin (51 files). No player saves/cards
changed. Launch: `python3 recomp/tools/local/run.py`; no F10 step required.


## 2026-10-23 - D04B control recovery candidate (Needs playtest)

Quickload plus rapid Escape reproduced a permanent host capture hold on the
accepted D17S baseline. The candidate ends that hold on explicit menu
acknowledgment or fresh gameplay after the Start pulse. F10 is inert; no
implicit tank fallback. OPTIONS > CONTROLS > CONTROL SCHEME is the persistent
MODERN / LEGACY choice (schema 40, default Modern). Identity guards retained.

Build, native input/aim/controls suites (all 21 overlay guards), 100 Python
tests, 36 timing sequences across 30/60/120/180/240/Unlimited and both views,
real menu/save/load/console routes, and Vanilla save/pause checks pass.
[Note 205](205-d04b-control-recovery.md) records evidence and remaining player
acceptance / live death and traversal limits. Candidate:
`31b9ed43bc8738ad4eeb968af629d3be423ff2172a97cfa0d22305766bed950c`.
D17S remains the accepted baseline. No commit/push or player-save changes.
Launch: `python3 recomp/tools/local/run.py`. No F10 step required.


## 2026-10-23 - D19Q2 accepted (Done); D04B queued (Todo)

User accepted the paused-save investigation and explicitly requested commit
and push. [Note 204](204-d19q2-paused-saves.md) retains evidence and limits.
No gameplay changes or rebuild; D17S executable remains the baseline.

New separate report: loading then pressing Escape shortly afterward can lose
Modern controls. D04B is Todo: Modern default, persistent settings-only
Modern/Legacy choice, no implicit Legacy fallback, no F10 scheme switching or
manual recovery requirement, reliable pause/focus/load transitions. Detailed
acceptance is on the board. D04B has not started; choose it explicitly before
implementation. D19Q2 testing does not disprove this new timing report.

Documentation-only closeout authorized as MusicMonsterMod. Player saves/cards
unchanged. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-23 - D19Q2 paused-save investigation (Needs review)

No confirmed regression on the unchanged D17S executable `482a3479813ddca0da3a5237034b2b84edf22c77ede8061f339a64c313eba1e9`.
The reported UI slot 10 preserves pause on debug load, but quickload resumes.
SAVE GAME/F2, gameplay quicksave, F3/title loads, F7/debug and Vanilla routes
checked on private copies. Real keyboard loads resume and recapture correctly.
Legacy/debug paused saves without `resume 1` deliberately remain paused.
[Note 204](204-d19q2-paused-saves.md) records the matrix and limits.
No gameplay change, rebuild, player-save modification, commit or push.
Awaiting user review; do not mark Done or perform acceptance closeout yet.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D17S accepted (Done)

User fully accepted AUTO and explicitly authorized closeout. D17S is Done.
New Modernized profiles use AUTO: a whole display-refresh divisor capped at
120 FPS; existing choices and Vanilla remain intact.
[Note 203](203-d17s-auto-frame-rate.md) retains evidence and measurement limits.
Accepted executable: `482a3479813ddca0da3a5237034b2b84edf22c77ede8061f339a64c313eba1e9`.
No gameplay changes or rebuild. Framework patch re-exported and clean-pin
verification matches all 51 changed/new files. Implementation, tests and
documentation included in the authorized commit/push as MusicMonsterMod.
No next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D17S AUTO frame rate (Needs playtest)

AUTO added to FRAME RATE and the launcher, default for new Modernized profiles;
existing saved choices retained. Compatibility-first target is the highest
display-refresh divisor at or below 120 FPS (180 Hz -> 90, 240 Hz -> 120),
unknown display -> 60. Live display changes re-evaluate the target.
Build, compiled rate/setter tests, 88 profile tests, isolated offscreen live
menu transitions and clean-pin patch verification pass. Physical monitor
pacing and user acceptance remain. [Note 203](203-d17s-auto-frame-rate.md).
Candidate: `482a3479813ddca0da3a5237034b2b84edf22c77ede8061f339a64c313eba1e9`.
Launch: `python3 recomp/tools/local/run.py --frame-rate auto` (saves AUTO).
No commit or push.


## 2026-10-22 - D17X accepted (Done)

User fully accepted both fixes and explicitly authorized closeout.
D17X is Done: boat-support flat host depth and native warped-quad triangles
for soil floor contact. [Note 202](202-d17x-posts-soil.md) retains test evidence
and limits. No further gameplay changes or rebuild. Accepted executable:
`e5a6a69cf7bf8ff9d72581ee2171b1b8c7f64546f71809b846b0b3de3f3e7b4a`.
Framework patch exported and clean-pin verification matches all 50 files.
Implementation, tests and documentation included in the authorized commit/push
as MusicMonsterMod. No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D17X soil revision (Needs playtest)

User confirmed slot 6 fixed. Slot 7 now reproduces as triangular soil cutouts
exposing brighter ground during movement; the earlier nonreproduction note
is superseded. Warped host quads retain the native diagonal and per-triangle
plane depth/contact correction. World ordering and the boat fix are retained.
Build and owned geometry/ordering tests pass, as do the GL batch tests.
Inspected 60/120 FPS, 16:9/4:3 routes and continuous redraw sequences retain
the soil edges; boat, minecart and six older scenes checked.
[Note 202](202-d17x-posts-soil.md) records details and limits.
Candidate: `e5a6a69cf7bf8ff9d72581ee2171b1b8c7f64546f71809b846b0b3de3f3e7b4a`.
Recheck UI slot 7, first person, slowly forward/back and sideways near the
soil corners. F10 if needed. Launch: `python3 recomp/tools/local/run.py`.
No acceptance closeout, commit or push.


## 2026-10-22 - D17X candidate (Needs playtest)

Boat-support white slivers reproduce on private UI slot 6 and are corrected
by honoring opaque host flat/gouraud depth in GL. UI slot 7 soil white corners
did not reproduce on the current baseline; their cause remains unestablished.
Build, compiled GL batch checks and owned near tests pass. Offscreen 60/120,
16:9/4:3 routes cover both saves and the preserved D17W cart; six older scenes
were inspected. [Note 202](202-d17x-posts-soil.md) records evidence and limits.
Candidate: `8ef0ab59d8889f80a1f89e58282c8e30a4c62a602359ebc34d3bd60ae060c4a3`.
Framework patch exported and verified against the clean pin (50 files).
Player saves/profile unchanged. No acceptance closeout, commit or push.
Player check: first person, slowly forward/back at the slot 6 posts and slot 7
soil corners. F10 if capture is needed. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D17M1 accepted (Done)

User confirmed the ladder/platform fix and explicitly authorized closeout.
D17M1 is Done on user gameplay acceptance; [note 201](201-d17m1-ladder-platform.md)
retains automated evidence and the scripted traversal limitation.
Accepted executable: `1381185d45a6b0a68b5f8529fe6f4e812e5130c645a9a313319cb0d37186559f`.
No new gameplay changes or rebuild. Framework patch export unchanged;
clean pinned-dependency verification matches all 50 patched files.
Implementation, tests and documentation included in the authorized commit/push.
No next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D17M1 candidate (Needs playtest)

Plain ladder upper panels now share depth with the intervening platform while
retaining their original draw ordering. Authenticated type flags select the
correction, not a slot or mesh address. Original textures, Vanilla and climb
controls retain their existing paths. Build, renderer/trace tests and offscreen
60/120/180 camera sweeps pass; older-scene and performance checks recorded in
[note 201](201-d17m1-ladder-platform.md). Player ascent/descent acceptance remains.
Candidate: `1381185d45a6b0a68b5f8529fe6f4e812e5130c645a9a313319cb0d37186559f`.
Use updated UI slot 10 with Corrected textures; F10 if capture is needed.
Launch: `python3 recomp/tools/local/run.py`.
No framework edits, acceptance closeout, commit or push.


## 2026-10-22 - D17M accepted; D17M1 ladder backlog

User fully accepted D17M and explicitly authorized closeout, commit and push.
D17M is Done; accepted executable remains
`8a034f815fc3abf27c27f843dfcc27e01444b4a5e383fa177fe7370ed98412da`.
No rebuild or further gameplay edits. Framework patch export unchanged;
verification against the clean pinned dependency matches all 50 patched files.
[Note 200](200-d17m-platform-ammo.md) retains test evidence and limits.

Brief inspection of a private copy of updated UI slot 10 supports a separate
D17M1 Todo for upper-ladder/platform visibility. The compact-object depth gates
are a plausible lead, not an established cause. Board entry records save hash,
reproduction and acceptance. No implementation started. D19Q2 paused-save
investigation also remains Todo. Earlier D17G/H/I/J triage and D17M code/tests
are included in the explicitly authorized commit/push.

Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-22 - D17M platform ammo correction (Needs playtest)

Current reproduction is UI slot 10. The candidate gives thin overhead
platforms depth and narrowly extends compact depth coverage to walk-over
pickups in Corrected textures. Original textures and Vanilla keep their
existing paths. Owned-EXE renderer tests pass in five settings combinations;
primitive-trace tests pass in both texture modes. Offscreen captures cover
first person at 60/120/180, third person at 120, elevated pickup visibility,
and six older regression scenes. The final 180-target stationary samples
measure 178.6/s at the old table and 180.3/s at the platform, with zero dummy-
audio underruns. User ladder ascent/descent and gameplay acceptance remain.
Player saves/cards/profile unchanged. No framework/generated-source edits,
commit or push. [Note 200](200-d17m-platform-ammo.md) records bounds and evidence.
Candidate: `8a034f815fc3abf27c27f843dfcc27e01444b4a5e383fa177fe7370ed98412da`.

Added D19Q2 Todo at the user's request for recurring paused-save behavior.
It remains deferred; diagnostic loading into a pause menu alone does not
prove a player SAVE/LOAD regression. No other job started.

Load slot 10 with Corrected textures for playtest:
`python3 recomp/tools/local/run.py` (F10 if mouse capture is needed).

## 2026-10-22 - D17J complete, no action necessary

The user confirmed the apartment, alley platform, pavement, club stairs and
bar-stool environments are all stable and explicitly requested completion
with no action necessary. D17J is Done on user gameplay evidence. Frame rate
and camera were not reported; no specific resolving change is established.
No gameplay changes, rebuild or automated tests. The accepted D12D executable
remains the baseline. Documentation only; no commit or push. D17M is the next
unfinished D17 report for manual review; implementation has not started.


## 2026-10-22 - D17I complete, no action necessary

After receiving the manual Unlimited camera test instructions, the user
explicitly requested completion with no action necessary. D17I is Done
on user acceptance. No detailed test observations or settings were supplied;
no measured timing improvement or specific resolving change is claimed.
No gameplay changes, rebuild or automated tests. The accepted D12D executable
remains the baseline. Documentation only; no commit or push. No next job started.


## 2026-10-22 - D17H complete, no action needed

The user could not reproduce the old train-control and platform/ledge stutters
after receiving the manual test route, reporting smooth play.
They explicitly requested completion with no action needed. D17H is Done
on user gameplay evidence. Frame rate was not reported; no specific resolving
change is established. No gameplay changes, rebuild or automated tests.
The accepted D12D executable remains the baseline. Documentation only;
no commit or push. No next job started.


## 2026-10-22 - D17G complete, no action needed

The user retested the old strip-club translation-jerk report on the current
player build and could not reproduce it, reporting perfect graphics and
stability in that area. They explicitly requested D17G be marked complete
with no action needed. D17G is Done on user gameplay evidence; frame rate
and camera were not reported, and no specific resolving change is established.
No gameplay changes, rebuild or automated tests. The accepted D12D executable
remains the baseline. Documentation only; no commit or push. No next job started.


## 2026-10-22 - D12D accepted (Done)

User accepted. Upgraded first-person
weapon framing is accepted. Implementation, tests and documentation commit/push
explicitly authorized. Accepted regression baseline:
`bb86f2da7265785ba692c3dadbbcc19e03e5d5f19e0a02d2cd85a57b28e390d0`.
[Note 199](199-d12d-upgraded-viewmodels.md) retains tests and coverage limits.
No gameplay rebuild; framework export unchanged and verified against the clean
pinned dependency (all 50 patched files match). No next job started.
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D12D upgraded viewmodels (Needs playtest)

Challenge Stage 4's held record 29 had no first-person framing or firing
seed. The three separate upgraded records now share their base presentation
slots (27/28/29 -> 9/7/8), with original weapon gameplay records untouched.
Candidate `bb86f2da7265785ba692c3dadbbcc19e03e5d5f19e0a02d2cd85a57b28e390d0`.
Build and native input/aim/controls suites pass; live offscreen captures cover
stage 4 at 60/120 Hz, stages 23/25, all six campaign upgrades standing/firing/
crouched, and third-person/Vanilla exclusion smoke checks.
[Note 199](199-d12d-upgraded-viewmodels.md) records evidence and limits.
User visual acceptance remains. No framework changes, commit or push.
Launch: `python3 recomp/tools/local/run.py`; P first person, F10 if needed.


## 2026-10-22 - D08K5 and D08K accepted (Done)

User accepted.
Final coverage accepted; D08K5 and the D08K crouch-walking parent are Done.
Documentation, commit and push closeout explicitly authorized. No gameplay
changes or rebuild. Accepted executable remains
`c8524d2c08d0b935b92f54780642d9e2e92e9f218ac88823212278d491aa0318`.
[Note 198](198-d08k5-crouch-coverage.md) retains verification and coverage limits.
No next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D08K5 coverage ready for final acceptance

D08K5 Needs playtest (final acceptance), D08K still awaiting it. No gameplay
changes; accepted D17R2 executable remains `c8524d2c08d0b935b92f54780642d9e2e92e9f218ac88823212278d491aa0318`.
Fresh multi-era/camera, combat, saves, traversal and death/Continue checks,
all three native suites and reviewed Vanilla route pass. Prior terrain
coverage and fixture-only low-ceiling evidence are distinguished in
[note 198](198-d08k5-crouch-coverage.md). User reports extensive happy use.
No request for a full campaign replay. No acceptance closeout, commit/push
or next job started. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-22 - D17R2 accepted (Done)

User fully accepted D17R2 and explicitly requested closeout. Accepted executable
`c8524d2c08d0b935b92f54780642d9e2e92e9f218ac88823212278d491aa0318`.
The angle-dependent black sky is fixed; [note 197](197-d17r2-angle-dependent-black-sky.md)
records implementation, tests and coverage limits. Implementation, tests and
documentation commit/push authorized. Framework export unchanged; verified
against the clean pinned dependency, all 50 patched files match. No rebuild
for documentation closeout. No next job started; wait for user selection.


## 2026-10-22 - D17R2 sky-pass omission (Needs playtest)

Current UI slot 8 is LEVEL06 room 28. Turning away from a sky-flagged
neighbor culls that neighbor and skips the entire original sky pass.
Modernized now draws the loaded sky background independently of that flag,
after its original far-limit use. No world visibility or Vanilla changes.
Candidate `c8524d2c08d0b935b92f54780642d9e2e92e9f218ac88823212278d491aa0318`.
Build, native sky/near contracts, current-slot 60/120 motion and angle sweep,
4:3/third-person/original precision-distance samples and previous sky views
pass. [Note 197](197-d17r2-angle-dependent-black-sky.md) records evidence and
limits. User slot-8 left/up playtest remains. No framework changes or commit/push.
Launch: `python3 recomp/tools/local/run.py` (F10 if capture is needed).


## 2026-10-22 - D08AE accepted; D17R2 queued

User fully accepted D08AE after testing the reported deep-water locations
and shallow water, all solid. D08AE Done; accepted executable
`c1781e76badc0d8fb0459ef3fee4afd0abcc3dd960709eb92af06c40b26869af`.
[Note 196](196-d08ae-deep-water-entry.md) retains tests and coverage limits.
Commit/push of authored implementation and documentation explicitly authorized.
Framework export unchanged; patch verified against the clean pinned dependency
and all 50 patched files match. No gameplay rebuild for closeout.

D17R2 Todo: current UI slot 8, look left then slightly upwards; sky turns
black. [Note 197](197-d17r2-angle-dependent-black-sky.md) records source-only
findings, candidate matrix/clipping/packet paths, prior D17O/D17R/D17R1 work
and acceptance criteria. No live reproduction or confirmed cause, no rendering
code changed, no build/launch. Wait for selection before implementation.


## 2026-10-22 - D08AE deep-water entry (Needs playtest)

Deep entry now releases shallow-flight protection when native queried local
volume depth exceeds 640. Original body/neck entry and effects take over;
no new drag constants, velocity writes, hooks or framework edits.
Candidate `c1781e76badc0d8fb0459ef3fee4afd0abcc3dd960709eb92af06c40b26869af`.
Private slot 9/2 entry matrix and 24 verified-depth routes pass, together with
shelf/slope, gait/crouch, swim-fire/dive/ascent, ORIGINAL and Vanilla checks.
Build, native controls over 21 overlays, input/aim and hook contracts pass.
All 39 original player manifest files unchanged. [Note 196](196-d08ae-deep-water-entry.md)
records evidence, sampling limits and an existing crouch-branch warning.
User entry-feel review remains; D08AD stays the accepted baseline.
No acceptance, commit/push or next job. Launch from this workspace with
`python3 recomp/tools/local/run.py`, test pool UI slot 9 and moat UI slot 2.


## 2026-10-22 - D08AD accepted; D08AE queued

User accepted D08AD: the animation is fixed.
The accepted executable remains
`9bf9a7ff60c818149978f0a4317b7ff4f6464c2943a1bd26b08c5999d6030c68`.
Implementation, documentation, commit and push authorized after creating
D08AE: restore deep-water entry resistance and timely swim handoff.

D08AE stays Todo, investigation only. Private current UI slots 9 (pool) and
2 (moat) reproduce submerged airborne descent almost to the bottom under
MODERN. ORIGINAL enters swimming much earlier. Cached support equals water
surface, despite deep native volume: D08AC's shallow-flight bypass predicate
is strongly implicated. No deep-water fix applied; do not automatically start
it. [Note 195](195-d08ad-deeper-water-animation.md) and
[note 196](196-d08ae-deep-water-entry.md). Prior tests of already-swimming
states did not establish entry fidelity. Framework export unchanged and
verified against the pinned clean dependency; no gameplay rebuild needed.


## 2026-10-22 - D08AD deeper-water animation fix (Needs playtest)

Walking's terrain probe invalidated the D08AC patch scope before native
dispatch, resetting the walk clip every update. A separate native completion
selector restarted the same running stride half. Arm the scope after the
probe and retain native land stride choices at completion. No physics or
backpack-specific changes. [Note 195](195-d08ad-deeper-water-animation.md).

Candidate `9bf9a7ff60c818149978f0a4317b7ff4f6464c2943a1bd26b08c5999d6030c68`:
full 72/74 and 76/78 cycles at 60/120 Hz, private updated slot-10 route and
visual captures; native controls over 21 overlays, input, aim and hook-contract
tests pass. Paired jump heights, crouch, deep swimming, ORIGINAL and Vanilla
regressions checked. All original save/card hashes unchanged. User playtest
pending; no acceptance, commit or push. Existing framework edits preserved.


## 2026-10-22 - D08AD queued (backlog/source investigation only)

Added one Todo follow-up for frozen third-person walking and abbreviated
running in the user's updated deeper-water UI slot 10. D08AC movement/jump
physics and D08K11 crouching remain accepted. [Note 195](195-d08ad-deeper-water-animation.md)
records depth classification, legacy 80/81 conversion and possible repeated
track resets; these are source findings and hypotheses, not a reproduced
root cause. No gameplay edits, build, launch or save/card access. Implement
only when selected; no commit/push authorized by this backlog request.


## 2026-10-22 - D08AC accepted (Done)

User accepted. Grounded shallow/mid-water
land movement, jumps, air control and landing accepted. SWIMMING MODERN
uses shared land mechanics; ORIGINAL retains its legacy wade jumps and
ledge assistance. Deep swimming and Vanilla remain unchanged.
[Note 194](194-d08ac-shallow-water-locomotion.md) records implementation,
paired traces, native suites and live regressions. Executable
`30ca9b3fa5bd0a6350dd8b7ef1a509914ecfb3e60dcf74ec9ebba0982b7eb838`
is the accepted regression baseline. Broad campaign/shoreline coverage
remains an ongoing regression concern, not a claim of exhaustive testing.
Implementation and documentation commit/push authorized. No next job started.


## 2026-10-22 - D08K11 accepted (Done)

User accepted the behavior.
Shallow/mid-water Modern crouch and crouch walking accepted; documentation,
commit and push authorized. [Note 193](193-d08k11-shallow-water-crouch.md).
Executable `1e16b7eaabeef854bddc5f777cbc2f487b89f839491a9dfca4a78b576039c1f8`
is the accepted regression baseline. D08K5's broad collision/campaign sweep
remains separate. No next gameplay job started.

Closeout CI sweep: [run 39793587393](https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/actions/runs/39793587393)
failed importing `ttk_anim` because NumPy was not installed. Local requirements
now include NumPy/Pillow and CI installs them before testing. A clean source-only
checkout with a fresh Python environment passes 180 tests (23 owned-input/tool
skips), the media-validator build, and all three framework regression scripts.
The exported framework patch is unchanged and applies idempotently to the pinned
clean dependency. This CI fix changes no gameplay or accepted executable.


## 2026-10-22 - D08K11 shallow-water crouch (Needs playtest)

Modern crouch/crouch walk now works in grounded shallow and mid-depth water,
including native mode 1; the original mid-water stand-up veto is bypassed
only during an owned crouch dispatch, then restored. Deep-water handoff
uses the original clearance-checked stand-up and native swim rules.
Build and native input/aim/controls pass; private slot 10, direction/fire/
stand-up checks, both cameras and water options, controlled depth fixtures
and separate swimming/Original/Vanilla regressions completed. Natural
shoreline and player feel review remain. [Note 193](193-d08k11-shallow-water-crouch.md).
Candidate `1e16b7eaabeef854bddc5f777cbc2f487b89f839491a9dfca4a78b576039c1f8`.
D08K10 remains the accepted baseline. No commit/push or next job.


## 2026-10-22 - D08K10 accepted (Done)

User accepted. First-person crouched
weapon alignment, including revision 2's high-refresh crouch walking, accepted.
Documentation, commit and push authorized. [Note 192](192-d08k10-crouched-viewmodel.md).
Executable `72edb8aec75b3786e92359e29b654ef6e18911ae27c7edda0ea46049698d623f`
is the accepted regression baseline. No next job started; no rebuild needed
for documentation closeout.


## 2026-10-22 - D08K10 revision 2: replay crouch poses (Needs playtest)

User confirmed idle but reported bad weapon poses while crouch walking.
Reproduced at 120 Hz: render workers lacked the crouch eligibility state
and used stale fork-time values. Each published frame now includes it.
Player build and native controls pass, including a forked-worker snapshot
regression. Actual presented captures verify all six weapons while moving
forward/sideways/backward. The earlier high-refresh verification claim
was too broad; this revision checks the worker's visible output.
[Note 192](192-d08k10-crouched-viewmodel.md). Candidate
`72edb8aec75b3786e92359e29b654ef6e18911ae27c7edda0ea46049698d623f`.
User retest pending. No framework edit, commit/push or next job started.


## 2026-10-22 - D08K10 crouched first-person weapons (Needs playtest)

Animated weapons and held items now read the right arm's animation channel
for the eye-view copy during Modern crouching, avoiding the crouch body's
shoulder compensation. Standing and seeded guns retain their framing;
third-person animation, Original crouch and Vanilla paths are unchanged.
Build and native input/aim/controls pass; private 60/120 Hz weapon checks
completed. User review of appearance and transitions remains.
[Note 192](192-d08k10-crouched-viewmodel.md). Candidate executable
`fd7ed0ef639a96d79cfdb27b4cf18e2c72e3128a856575e125198f4418abced0`.
D08K9 remains the accepted baseline. No commit/push or next job started.


## 2026-10-22 - D08K9 accepted (Done)

User accepted. Held crouch on touchdown and the final
CROUCH-toggle/menu revision accepted. LANDING is hidden from Advanced;
crouch-on-landing follows CROUCH alone. Documentation, commit and push
closeout authorized. [Note 191](191-d08k9-crouch-on-landing.md). Executable
`a77ba035cdbbbfa983e6f02ca1d02aca552f97c1bf07531afa672f0e1d0bef91`
is the accepted regression baseline. No next job started.


## 2026-10-22 - D08K9 crouch on landing (Needs playtest)

Crouch held through a jump takes over in the soft touchdown update, with
a flight-to-kneel/walk blend and no recovery wait or intermediate gait.
Private slot 4: 24/24 cases across both jump styles/cameras at 120 Hz;
60 Hz follow-ups, release/late press and damaging-fall fixture pass. Native
input/aim/controls and player build pass. User review of feel is pending.
[Note 191](191-d08k9-crouch-on-landing.md). Candidate executable
`5bff834e83785cb7d7023001198aebba1d66df881de7d05cbe13d051b081b091`.
D08K8 remains the accepted baseline. No commit/push or next job started.
Functional behavior accepted by the user; follow-up hides LANDING from
Advanced and makes crouch-on-landing follow CROUCH alone. Build, native
controls and live LANDING ORIGINAL check pass. Revised candidate
`a77ba035cdbbbfa983e6f02ca1d02aca552f97c1bf07531afa672f0e1d0bef91`.


## 2026-10-22 - D08K11 opened (Todo, backlog only)

[D08K11: shallow-water crouching](../jobs/traversal.md#d08k11---enable-modern-crouching-and-crouch-walking-in-shallow-water)
records the user's slot 10 flooded-subway report and a source-only investigation.
Crouch entry and walk eligibility explicitly reject the broad water predicate;
176 also serves as a water-dip animation. Depth/state, collision, input ownership
and head-submersion handling need a later private-copy runtime investigation.
No gameplay changes, build or launch; the D08K8 accepted build remains current.
Include D08K11 before D08K5's final coverage; no implementation job started.


## 2026-10-22 - D08K8 accepted (Done)

User accepted. Stationary kneel and
transitions accepted; closeout authorized. [Note 190](190-d08k8-stationary-kneel.md).
Executable `d798757cb2de56f946074165423faea379a1711d51f81b60cf00c70d8780e1f3`
is the accepted regression baseline. Next suggested: D08K9, D08K10, then D08K5.
No next job started; no rebuild needed for documentation closeout.


## 2026-10-22 - D08K8 stationary kneel (Needs playtest)

CROUCH MODERN now holds the original one-knee pose, blending from the last
shown pose into and out of walking. Saved animation tables refresh on load.
Build and focused tests pass; private 60/120 Hz checks completed. User visual
acceptance and unarmed gameplay review remain. See [note 190](190-d08k8-stationary-kneel.md).
Executable `d798757cb2de56f946074165423faea379a1711d51f81b60cf00c70d8780e1f3`.
No commit or push; D08K7 remains the accepted baseline.


## 2026-10-22 - D08K7 accepted (Done)

- User accepted
- D08K7 Done (note 189). Executable
  `a98a334afdc8f5860894c73f82cfd5d515cebd2e14a998dd241054c6db591963` is the regression baseline. Next suggested: D08K8, D08K9, then D08K5.

## 2026-10-22 - D08K7 stuck crouch on objects (Needs playtest)

- Slot 10 dumpster: crouch walks over the top and stops at the edge where the
  standing walk stops; releasing Ctrl stands Duke; W never rolls in CROUCH
  MODERN. Objects are judged as the original walker (`0x8007926c`) judges
  them; a refused stand-up keeps the crouch walk on the directions and stands
  Duke once there is room. Note 189. Executable
  `a98a334afdc8f5860894c73f82cfd5d515cebd2e14a998dd241054c6db591963`.
- Next suggested: D08K8 (kneel as the still crouch), D08K9, then D08K5.

## 2026-10-22 - Crouch refinements D08K7-D08K9 opened (backlog only)

- User report and requests, research only, no code changed. D08K7: Ctrl
  released on the slot 10 dumpster leaves Duke kneeling and W rolls. Likely
  cause: `crouch.inc` refuses stand-up whenever `player+0x174` (object
  contact) is set, and with Ctrl released the original handler gets the
  directions and rolls. D08K8: the one-knee kneel (178) as the still crouch;
  D08K4 revision 2 replaced it because of a kneel/walk pop, which must be
  solved. D08K9: crouch held through a jump; `landing_recover()` skips
  crouch, so 105 or the run gait plays before 176. Suggested order K7, K8, K9,
  then D08K5.

## 2026-10-22 - D08K6 accepted (Done)

- User accepted it end to end: the animation and the technical implementation are complete and fully playable.
- D08K6 Done (note 188). D08K waits only on D08K5. Executable
  `789d532a18086bf3c1f0612897106ac8ddde51f8007bbbdc81eb07e179cefa03` is the
  regression baseline.

## 2026-10-22 - D08K6 revision 4: variant C, head up, hunched firing (Needs playtest)

- Default crouch is variant C. Head looks ahead (an arm-range bug left it on
  the kneel's head when armed). Firing keeps the hunch: the chest's aim
  look-at is tilted down 50 degrees and the shoulders compensate, so the gun
  stays on the crosshair. Note 188 revision 4. Executable
  `789d532a18086bf3c1f0612897106ac8ddde51f8007bbbdc81eb07e179cefa03`.

## 2026-10-22 - D08K6 revision 3: crouched shots aimed up fixed (Needs playtest)

- While firing, the original aim build points the chest at the view; our lean
  and arm compensation on top tipped the gun 49-58 degrees up. The upper body
  now uses its channels' own pose while the aim bit is set. Crouched fire is
  level, also while crouch walking. Note 188 revision 3. Executable
  `cd48d3e3d7cd5f0b35f3364b2179d0a4209b1ca3ac79b67ec6354312f92db900`.

## 2026-10-22 - D08K6 revision 2: arms straight down after crouch fixed (Needs playtest)

- Armed crouch left both arms at identity in every later animation: channel
  joint masks grew (left arm/chest channels gained the right arm and chest)
  and the weapon-arm compensation compounded on stale records. Masks trimmed
  to each channel's original joints; weapon arm from its channel frames.
  Note 188 revision 2. Executable `6ca0122ee58dce894263394fa0d1ba7623763e8bba5aa36f6967bf9c6d77dbcf`.

## 2026-10-22 - D08K6 tactical crouch walk (Needs playtest)

- New crouch-walk look: hips higher (0.62 leg lengths), feet under the hips,
  chest 48 degrees over the knees, head level, fists up front; upper body
  written after every blend, so the armed left-arm shake (animation 178's
  upper channels churning) is gone. Note 188 also records everything needed
  for future custom animations and models. Variant packs a/b/c/d under
  `recomp/analysis/d08k6/packs/` for `DNTTK_ANIM_PACK`.
- Executable `dda1d28f2626ffa5b0464d0adcc83bb99483dc3879ef9e1009069d342382a3be`.
  Limits: pistol idle hangs at the thigh; first person not judged.

## 2026-10-22 - D08K1-D08K4 accepted (crouch walking, technical)

- User accepted the jobs as functionally working and fulfilled on a
  technical level, and closed the done tasks. D08K1-D08K4 Done (notes 184-187).
  Executable `993c2c705d1f86fa27c1608ed92ba0574a1ade50097c909918b656b65e1c46c5` is the regression baseline.
- D08K6 opened (Todo): crouch-walk look (Solid Snake, not a squat as if on a toilet) and
  the slight left-arm shake while crouch walking.

## 2026-10-22 - D08K4 Modernized crouch walking (Needs playtest)

- CROUCH MODERN (default) walks low with held crouch plus a direction, Duke
  facing the view; CROUCH ORIGINAL rolls; Vanilla unchanged. Profile schema 39.
  Clips built from the disc at build time. Note 187. Executable
  `862d7b9b8a98c91c55427ada9a49e402ef2d3083be99450a5e7475e02fc81c32`.

## 2026-10-22 - D08K3 crouch-walk loops (Needs review)

- New IK gait for a crouch walk (the original has only a kneel): forward,
  backward and strafes, planted feet (slide under 2 units vs 23-40 in the
  original walks), footstep events, generated locally from the disc by
  `ttk_crouch_walk.py`. In-game preview by pack; Blender file for review.
  D08K2 hull raised to 0x2c0 for the walk's 654 height. Note 186.

## 2026-10-22 - D08K2 crouch-height collision (Needs review)

- A crouch probe asks the original move queries (object probe, floor and
  ceiling, head ray, slope) with a 0x2c0 crouch hull instead of the standing
  0x370, refuses steps up or drops over 0x100, and follows the floor. Debug
  console `crouchwalk` / `crouchgo` (test mover) and `crouchscan`; Modernized
  only, nothing changes without them. Stand-up keeps the 0x370 rule.
- Finding: no crouch-only ceiling or overhang at any selectable level start
  (levels 0-3, 5-12); the walkthrough agrees, so the hull is a safety rule and
  the feature's value is precise combat movement. Live: walls, props, curbs,
  stairs and two edges behave; clearance gate shown with a test hull; native
  fixture covers the crouch-only case. Note 185. Executable
  `3e58625a743856ff8e1832cfc5baac9c86e5d797b80cf2fa21e1f94e6d61b8e0`.

## 2026-10-22 - D08K1 animation pipeline (Needs review)

- Duke's skeleton, meshes, textures and animations are decoded from the disc
  (HIE/MOD/ANM/FRM/ROT, A/B.RAW) by `recomp/tools/local/ttk_anim.py`; every
  clip of DB00-DB09 (9,481) re-encodes byte for byte. An animation's four
  clips are body channels (legs/root, right arm, left arm, chest+head), so a
  crouch walk needs only a new legs clip.
- Renders and offline FK match live memory (joints within 4.4 units, blended
  quaternions within 8/4096). Blender bridge (`ttk_anim_blender.py`) exports
  rigged, textured Duke with clips as actions and imports edits back.
- Runtime override packs (`recomp/src/ttk/anim_override.cpp`, Modernized
  only, `DNTTK_ANIM_PACK` or `ttk-anim.pack`; none ships): a Blender
  re-encoded idle plays within 2.39/4096 of the original; a demo pack makes
  Duke idle kneeling; savestates adopt or restore it. Vanilla unaffected
  (route reviewed). Note 184. Executable
  `5998cf36936d588c5433f3cc5e9cc001308a8717e78a4b9388ec029f3f6d3cfe`.

## 2026-10-22 - D20E accepted (ENEMIES KILLED X OF Y)

- User accepted. D20E Done. Note 183. Executable
  `156b7e93695588bf65a8e1ed64957a1dbe1686d07adea819665668c2d79f61ef` is the regression baseline.

## 2026-10-22 - D20E statistics research: ENEMIES KILLED X OF Y (Needs playtest)

- The statistics screen's kills line now reads `X OF Y`. Y uses the level
  load's own rule for its enemies-left count (placement table, same totals on
  7 levels and on every difficulty); the live count is not used because
  dancers are counted but never subtracted. Kills survive death and Continue.
- Accuracy dropped by the user (shots `+0x3b2` and hits `+0x3b4` documented
  only); damage taken parked (no original counter). Note 183.
  Executable `156b7e93695588bf65a8e1ed64957a1dbe1686d07adea819665668c2d79f61ef`.

## 2026-10-21 - D18D accepted (music after Continue)

- User confirmed the music started with no further issue and
  accepted. D18D Done. Note 182. Executable
  `23bea317011d6444d73fe58140fb80f5e8ae149bc0ea98c06b7b262bd911842a` is the regression baseline.

## 2026-10-21 - D18D music after Continue (Needs playtest)

- Cause: the runtime finished the near CD seek at Continue (drive paused a
  few sectors from the music's resume point) in 0x800 cycles, inside
  libcd's `CdControl`, before Time to Kill installed its seek callback, so
  the music player stuck in state 1, CD muted, until a voice line.
- Fix in the framework (`cdrom.c`, exported patch): near SeekL/SeekP use
  Beetle's seek time (min 20000 cycles, plus the paused-drive restart).
  Modernized and Vanilla resume music two frames after CONTINUE; level-start
  voice-to-music and intro FMV unchanged; about 37 ms more per level load.
  Not yet heard on the real audio device. Note 182. Executable
  `23bea317011d6444d73fe58140fb80f5e8ae149bc0ea98c06b7b262bd911842a`.

## 2026-10-21 - D11G canceled (cannot reproduce)

- The user canceled the job: it no longer reproduces; it is closed as
  not reproducible and will be reported if it returns. No code changed.
- Six routes from a private copy of UI slot 11 all started the next level in
  first person with no input (debug load, pause LOAD GAME, title LOAD GAME,
  F3, statistics SAVE GAME then CONTINUE; the player's profile at 120 fps in
  a window and on the real GPU). If it returns, keep the session log: the
  likely causes are capture-related (focus lost during the load, an F10
  opt-out) or a level-start state that holds the camera lease inactive.
  Regression baseline unchanged:
  `076f949136de1f29bd0675da8cefd3a1fd7222a73468880c6014e888ad803d5d`.

## 2026-10-21 - D20D accepted (richer statistics); D11G opened

- User accepted. D20D Done.
  Note 181. Executable
  `076f949136de1f29bd0675da8cefd3a1fd7222a73468880c6014e888ad803d5d` is the regression baseline.
- D11G (Todo, not actioned; next up): a new level can start in third person
  although first person is selected (player UI slot 11, next level); a left
  click brings first person back.

## 2026-10-21 - D20D richer statistics screen (Needs playtest)

- Approved layout: level name, DIFFICULTY:, kills, time, BEST TIME (NEW
  BEST! when beaten), continues, secrets, MISSION ITEMS, challenge item,
  HEALTH / ARMOR. Best times per level and difficulty in
  `ttk-best-times.txt` beside the savestates. `!` and `%` now drawn in the
  game's own small font; the font picker shows ( ) % and the double quotes
  (section 16). Offscreen checks pass, Vanilla unchanged. Note 181.
  Executable `076f949136de1f29bd0675da8cefd3a1fd7222a73468880c6014e888ad803d5d`.

## 2026-10-21 - D20F accepted (statistics screen list)

- User accepted (much better). D20F Done.
  Note 180. Executable
  `3e1b96bc8faab8834e9c9e2ed3ffaceb236ed72de7e4c2fcd7142b1be13be496` is the regression baseline.
  D20D (richer statistics, builds on this layout) and D20E stay Todo.

## 2026-10-21 - D20F statistics screen list (Needs playtest)

- CONTINUE and SAVE GAME are a selectable list under the statistics lines
  (lines moved up 25); Up / Down / wheel, Enter chooses, V still saves;
  Escape or a save returns on SAVE GAME; CONTINUE only before the final
  ending. The original's wait is about 1 s, not 5 s (note 179 corrected).
  Offscreen checks pass, Vanilla unchanged. Note 180. Executable
  `3e1b96bc8faab8834e9c9e2ed3ffaceb236ed72de7e4c2fcd7142b1be13be496`.

## 2026-10-21 - D20B accepted (statistics screen); D20F opened

- User confirmed it working and positioned correctly with the overlap, and closed the current work to break the task down. D20B Done. Note 179. Executable
  `f9687072f1387bb2b343cc291aa0d2bbb6501ad87f5f53fdcdf681d0888d2866`.
- D20F (Todo, not actioned): CONTINUE and SAVE GAME as a selectable list on
  the statistics screen (V is legacy and not discoverable on keyboard and
  mouse). D20D (richer statistics) and D20E (research) stay Todo; D20D now
  builds on D20F.

## 2026-10-21 - D20B first playtest: SAVE GAME date overlap fixed (Needs playtest)

- User: works functionally; on SAVE GAME from the statistics screen the date
  overlapped the line under the picture (their 1444x1020 window). The host
  image used the 16:9 fit while menu frames there are presented at 4:3; it now
  follows the presented rect (framework, patch exported). Also covers the
  title LOAD GAME in tall windows. Note 179. Executable
  `f9687072f1387bb2b343cc291aa0d2bbb6501ad87f5f53fdcdf681d0888d2866`.

## 2026-10-21 - D20B statistics screen rebuilt (Needs playtest); D20D, D20E opened

- Option B, part 1 (the user chose option B, removing the built-in save):
  after a one-player level the statistics screen is ours in the original's
  look; V (SAVE) opens SAVE GAME (savestate slots), never the memory card;
  CONFIRM goes on. Saves there show the level's last picture and LEVEL
  COMPLETE on LOAD GAME and load back onto the screen. Vanilla and two-player
  unchanged. Hooks `0x8001FCBC`, `0x800270E8`; codegen hash unchanged.
  Note 179. Executable
  `b217e8898cbfa52a2baabe0efa01d13a3cbea83d9b016950fff636a6757bbbf4`.
- Testing aid: console `endlevel` ends the level as its exit does. Executable
  `c4bc40729ab7a1efaf7ac90b3ec8492bbdc7bd2a7ad2c9cf123c574a182bc82a`.
- Playtest: backtick, `endlevel`; wait for the prompts, V to save, Escape /
  save back, Enter to continue; then load that slot from LOAD GAME.
- D20D (richer lines, best times) and D20E (enemy total, accuracy, damage
  research) opened, not actioned.

## 2026-10-21 - D20C and D20A accepted

- User accepted: the artifacting no longer appears on load after
  recreating the steps. D20C and D20A Done (one cause: savestates now carry mod memory).
  Note 178. Executable
  `03bbe5f438a99b402b07e18ce25ade8685da787b6584d93f0950d8f711ebb0e5`.

## 2026-10-21 - D20C wrong colors after a load fixed (Needs playtest); D20A same cause

- Cause: savestates did not carry mod memory (Expansion 1 and the GPU-DMA
  aperture). The first-person near clip's packet arena is in the aperture and
  linked from the game's ordering table, so a load could walk another frame's
  packets: scrambled textures, wrong colors kept in VRAM, or a GP0 halt.
  D20A's halting list `0x80F40BD0` is in that arena: same bug.
- Fix: framework section `BS_SEC_MODMEM` (restored on matching layout; the
  aperture is otherwise filled with end-of-list headers, also for older
  saves); near clip reserves its arena at startup and resumes past the
  loaded region. Codegen hash unchanged. Note 178. Executable
  `03bbe5f438a99b402b07e18ce25ade8685da787b6584d93f0950d8f711ebb0e5`.
- Playtest: load the player's slot 1 several times (F9 / LOAD GAME), in first
  person; also F6 right after F9, restart, load.

## 2026-10-21 - D20 accepted (quick save and quick load); D20C opened

- User confirmed it all working. D20 Done. Note 177.
- D20C (Todo, not actioned): colors sometimes wrong after loading a
  savestate (their slot 1, intermittent; it may take several loads to see).

## 2026-10-21 - D20 quick save and quick load (Needs playtest); D20A, D20B opened

- EDuke32-style, Modernized one-player: F6 quick save over the last slot
  used (saved to or loaded from; none at launch: SAVE GAME opens), F9 quick
  load (no slot: LOAD GAME), F2 / F3 open SAVE / LOAD GAME from play (Escape
  back to play), console `quicksave` / `quickload`, KEY BINDINGS SAVES rows,
  launcher schema 38. F6 port swap off in Modernized. Note 177. Executable
  `20f8edc1d1d6260e59747df7d31ae4a438f4081a8eb19ee402ea9924f1b3e930`.
- D20A (framework, pre-existing): a save within ~1.5 s after a load can halt
  the emulator when loaded after a restart (GP0 0xFA). D20B: the original
  memory card saves, split from D20.

## 2026-10-21 - D19T1 accepted (no quotes on DELETE SAVED GAME:)

- User accepted. D19T1 Done.

## 2026-10-21 - D19T1 no quotes on DELETE SAVED GAME: (Needs playtest)

- Ad hoc user request: the slot name line on DELETE SAVED GAME: (LOAD GAME
  and SAVE GAME) is drawn without quotes. D19T quote glyphs kept. Built, not
  launched.

## 2026-10-21 - D19T accepted (real double quotes)

- User accepted. D19T Done: real opening
  and closing double quotes in the menu font and the font pack (steel name
  line on DELETE SAVED GAME:). Note 176.

## 2026-10-21 - D19T real double quotes in the menu font (Needs playtest)

- `"` in Modernized menu text draws as real double quotes in both menu
  sizes, built from the font's own apostrophe (opening one turned half
  round), and in the font pack (Console steel: the DELETE SAVED GAME: name
  line, after the user's first playtest). Test with `DNTTK_TEST_MENU_TEXT`.
  Note 176. Executable
  `52f5f1a3ae67040f6e9d52d544ba914e7115c1e38985a23ce066937c22aea29c`.

## 2026-10-21 - D19S accepted (delete saves from LOAD GAME); D19T opened

- User accepted. Delete on a used LOAD GAME / SAVE GAME slot
  asks DELETE SAVED GAME: with the name in Console steel (NO first); YES
  removes only that slot's files. Note 175.
- D19T opened (Todo): real double quote marks in the game's menu font.

## 2026-10-21 - D08Z5 accepted

- User accepted. D08Z5 Done; executable
  `4114333b209e8f1797ef6b4cf12b4898f97f22ee4d379c0c6b0659a3223b82da` is the regression baseline.

## 2026-10-21 - D08Z5 second playtest: slope jump climbs (Needs playtest)

- The user disliked the feel: a jump up a gradient slope should carry Duke a little higher, but his jump felt almost canceled out. The Modern slope jump (98) never rose: Duke took off
  pressed into the face, so the air sweep `0x8007a98c` called it floor on the
  first update and landed him. Modern now keeps the jump's rise, drifts up the
  slope only as fast as the arc clears the face (k 0.25 of the rise against
  the face's tilt `+0x2be`), and while rising tests each update with the
  original sweep (drift, straight up, or lifted up to 160 units). A jump at
  the bottom of the face gets the same rise. Slot 10 car: jumps rise about
  430 units and land 90 to 390 higher on the face; tapped runs ended on the
  car in 3 of 6. Executable `4114333b209e8f1797ef6b4cf12b4898f97f22ee4d379c0c6b0659a3223b82da`. [Note 174](174-d08z5-wall-backflip.md).

## 2026-10-21 - D08Z5 first playtest: backflip still there, fixed (Needs playtest)

- User: the delivery did not fix it, and Duke could sometimes slip out
  of first person. The player's
  logs showed animations 99/100, not the launch the first delivery removed:
  Jump pressed while Duke slides on the car face, facing up the slope, makes
  the slide handler's jump branch (`0x800547ac`) start the backflip 99/100
  (up to about 2400 units back). The first harness only tapped Space before
  the landing, so it never reached it. Modern now starts the original's own
  slope jump 98 in Duke's facing instead (armed by the branch's facing test
  `0x8005446c`, ra `0x800547fc`; rewritten at the initializer `0x800493a4`).
  The camera lease now also covers 99/100 from mode 0 or 9 (it dropped first
  person in ORIGINAL). Mashing Space into the slot 10 car: 18 Modern runs, no
  99/100, 17 slide jumps turned into 98; ORIGINAL keeps the backflip with the
  camera held. Executable `cd458c38c3ab3b22658ef1b0896fc3bed36df2cf02a8976ce391d2514bd261d2`. [Note 174](174-d08z5-wall-backflip.md).

## 2026-10-21 - D08Z5 wall backflip option (Needs playtest)

- The backflip off the slot 10 police car is the original steep-slope
  slide (mode 2, slip pose 145) followed by a backwards launch from the fall
  table `0x800c27c8` when the face ends (525 to 812 units back). New
  ADVANCED > MOVEMENT > WALL BACKFLIP, MODERN (default) / ORIGINAL: Modern
  keeps the slide but zeroes that launch (`wall_backflip.inc`), so Duke drops
  where the face ends (70 to 410 back). Profile schema 37, `run.py
  --wall-backflip`, Vanilla original. Hooks `0x8005446C`, `0x8003F060`
  regenerated (codegen hash unchanged). Executable
  `191646ef67d6890ec435ddc771a9f31c9da349eb6e83d8a8c5b341860a4d3647`.
  [Note 174](174-d08z5-wall-backflip.md).
- Separate finding: the player's slot 10 save halts the emulator on some
  reloads in one session (GPU GP0 unknown command). Not investigated.

## 2026-10-21 - D17R1 accepted

- User accepted. D17R1 Done; executable
  `9b296ae1b7d828c5d9ca5880257cd24e4443dd5919d9b2e5c1097dc98adece3f` is the
  regression baseline.

## 2026-10-21 - D17R1 first playtest: redraws broken, fixed (Needs playtest)

- The user reported many graphical breakages. The redraw workers'
  ordering-table walk ended at any bit-23 link, and every new host-packet
  arena address has bit 23 set, so high-refresh in-between images lost
  everything after the sky. Framework `render_replay.c` now ends the walk as
  the live GPU walker does. Moving replay sequences checked whole. Executable
  `9b296ae1b7d828c5d9ca5880257cd24e4443dd5919d9b2e5c1097dc98adece3f`.
  [Note 173](173-d17r1-sky-blocks.md).

## 2026-10-21 - D17R1 sky cloud blocks fixed (Needs playtest)

- The stair-stepped holes in the clouds came from the near clip's packet
  budget: with the extended draw distance the game filled 61% of its render
  ring, the near clip's 60% cap was spent, and the sky (drawn last) fell back
  to the original path, which drops its near cloud quads. The near clip now
  has its own packet arena in the GPU DMA aperture; framework `gpu.c` keys
  those addresses apart from RAM. 0 fallbacks in the canal and four sweeps.
  Camera jerk not reproduced. Executable
  `d632379685d59dd1fa953f088459ac69af1bff6022ef5bd8886ac2a0bbf27f03`.
  Awaiting the user's playtest. [Note 173](173-d17r1-sky-blocks.md).

## 2026-10-21 - D17R accepted; D17R1 and D17X opened

- User accepted. D17R Done; executable
  `fbab9bc39f40bc820e4acf06dc161b6ada7ae730814ba174cb35f1807606552d` is the
  regression baseline.
- New Todo jobs: D17R1 (sky artifacting when looking up/down and turning,
  medieval UI slot 2 with possible camera jerk, UI slot 8) and D17X (small
  white triangles on boat posts, UI slot 6, and grave-dig soil, UI slot 7, in
  first person; backlog, not started).

## 2026-10-20 - D17R sky edges fixed (Needs playtest)

- The black top corners and dark side edges when looking up in 16:9 came
  from the shared sky routine still drawing for 4:3. New plugin
  `recomp/src/ttk/sky_widescreen.cpp` (no regeneration, no framework change)
  widens the fill, the backdrop and the sky clip rectangle. Checked offscreen
  on slot 9, medieval slot 2, D17O slot 10, third person, 21:9 and 120 FPS.
  HOG HEAVEN outdoors was not reached offscreen. Executable
  `fbab9bc39f40bc820e4acf06dc161b6ada7ae730814ba174cb35f1807606552d`. Awaiting the user's playtest.
  [Note 172](172-d17r-sky-edges.md).

## 2026-10-20 - D26G accepted

- User accepted. D26G Done; executable
  `5ac80ba1394f8942b4998159d79fd515e09e959d73aea456e65b4eb95b7b03da` is the
  regression baseline.

## 2026-10-20 - D26G console key repeat (Needs playtest)

- Held Backspace and characters repeat in the backtick console (framework
  `debug_console_event` accepts SDL repeat events for them). Checked with
  real X keys on private Xvfb. Executable
  `5ac80ba1394f8942b4998159d79fd515e09e959d73aea456e65b4eb95b7b03da`.
  Awaiting the user's playtest.

## 2026-10-20 - D17W accepted

- User accepted the cart. D17W Done; executable
  `8169621316e555cd08b72367c835c1189e9a8d5ae68216497e2b04391cf4700c` is the
  regression baseline.

## 2026-10-20 - D17W minecart fixed (Needs playtest)

- Slot 10's cart is clean in first person from every distance and angle
  tried. Fix in `near_clip.cpp` `rank_coplanar` (coplanar overlapping faces
  of one object mesh keep the original's paint order; `DNTTK_NEAR_COPLANAR=0`
  compares). A/B on 12 other saves showed no change. Executable
  `8169621316e555cd08b72367c835c1189e9a8d5ae68216497e2b04391cf4700c`. Awaiting
  the user's playtest; D19Q1's Done header, misfiled under D17W, moved back.

## 2026-10-20 - D19Q1 accepted

- User confirmed it working. D19Q1 Done; the executable below is the
  regression baseline.

## 2026-10-20 - D19Q1 fixed (Needs playtest)

- SAVE GAME's picture came from stale CPU VRAM (the image at the previous
  save, under OpenGL); not first person. `savestate_grab_thumb` syncs
  first. Two saves in one session, first person, after LOAD GAME and Vanilla
  F7 all store play. Executable
  `92178369fc5153178009edf801bd5c07299fee5d6d9bab927ea6ca2b6fc3e043`.

## 2026-10-20 - D19Q1 opened (SAVE GAME thumbnail shows the menu)

- Player UI slot 1's picture is the OVERWRITE THIS SAVE? page; first person
  pauses on a third-person view, untested by D19Q. Research in the job.

## 2026-10-20 - D19Q accepted

- User accepted. D19Q Done; executable
  `15e3d7b2c761613f7f3999d107b0ae251fc333ad5322d85bf377f44daffe999b` is the regression baseline.

## 2026-10-20 - D17W opened (minecart white triangles)

- New Todo D17W: player UI slot 10, the overturned minecart shows white
  untextured triangles in first person only (also with GEOMETRY ORIGINAL;
  clean in third person). Leads in the job (D11B near clip first).

## 2026-10-20 - D19Q SAVE GAME (Needs playtest)

- Pause list SAVE GAME opens LOAD GAME's page with every slot open; empty
  saves at once, used asks OVERWRITE THIS SAVE? (NO first); SAVED TO SLOT NN
  or THE GAME COULD NOT BE SAVED. Thumbnail = play when the pause opened;
  LOAD GAME on such a save resumes play. Framework: atomic slot writes,
  thumbnail grab / write. Identity guard no longer covers the card-restored
  GAME SETTINGS values. Executable
  `15e3d7b2c761613f7f3999d107b0ae251fc333ad5322d85bf377f44daffe999b`,
  [note 171](171-d19q-save-game.md).

## 2026-10-20 - D19R done: startup card wait at host speed

- The user delegated testing and closeout. States 1 and 2 (card probe, file
  read) run their VBlanks unpaced with the framework idle skip on for that
  window only (new `psx_mod_request_unpaced`, exported patch; codegen hash
  unchanged). States 1-2: about 1.9 s to 0.24 s; black after the movies about
  0.35 s. Settings still load; blank and fresh cards continue; Vanilla
  unchanged. Executable `2fb1bd3cc0e8ee78fd94c41da6c66c39a5fe7d5ff4eddd813e321bc2f2833408`,
  [note 170](170-d19r-card-wait.md).

## 2026-10-20 - D19K accepted; D19R opened

- User confirmed it working as intended and accepted. D19K Done; executable
  `37966f924ec6348e1dfcb4a8ce17c5ad320c8b3535c40c4f8610a542abd2afe9` is the regression baseline.
- New Todo D19R (startup card probe hang, research in the job): state 1's
  card probe blocks the main loop for about 1.5 s (90 fields) in the BIOS card
  routines, black screen; options listed (unpaced card wait, keep the title
  image, defer the probe, host settings read).

## 2026-10-20 - D19K revision 2: LOAD GAME opens on slot 01 (Needs playtest)

- User confirmed everything working as intended; LOAD GAME now opens on
  slot 01 instead of the newest save. Executable `37966f924ec6348e1dfcb4a8ce17c5ad320c8b3535c40c4f8610a542abd2afe9`.

## 2026-10-20 - D19K revision 1: steel text, startup card check unseen; D19Q opened (Needs playtest)

- LOAD GAME's save time and the in-game warning (now UNSAVED PROGRESS WILL BE
  LOST) in Console steel TTK Medium Italic with its shadow, drawn by the host
  with the thumbnail. Modernized startup no longer shows CHECKING MEMORY CARD,
  CHECKING SAVE GAME FILE or the no-card message; the card reads and the
  settings unpack still run (hook `0x8008B454` regenerated, codegen hash
  unchanged). New Todo D19Q (SAVE GAME screen to match). Executable
  `2856af4971e912b38805cf51e43fa949c65f197e721abbcf147a410cd31c9d46`, [note 169](169-d19k-load-game.md).

## 2026-10-20 - D19K LOAD GAME from our savestates (Needs playtest)

- LOAD GAME on the title, pause and death lists now opens our page (layout A
  of the mockup): the 12 savestate slots by level name, newest selected, the
  chosen slot's thumbnail, era and save time beside them, then LOAD THIS
  GAME? and a load like F7's. Empty and other-build slots are grayed; a failed
  load keeps the game and says so. The memory card LOAD stays Vanilla's.
  Framework: thumbnail draw in both present paths; `boot_state_check_buffer`
  no longer passes every slot when given no reason buffer. Offscreen loads
  from pause, title and death; Vanilla original; tests pass; patch verified
  against the pin. Executable `2856af4971e912b38805cf51e43fa949c65f197e721abbcf147a410cd31c9d46`,
  [note 169](169-d19k-load-game.md).

## 2026-10-20 - D08Z4 accepted

- User accepted. D08Z4 Done; executable
  `117653dd0e38fa1c6cac2efe6e885449990ee1a5ffeaf23523024587a22e3778` is the regression baseline.

## 2026-10-20 - D08Z4 falls keep the eye view (Needs playtest)

- Slot 6 cop car: the original slope slide on the car body alternates 145/108/105,
  and each 108 counted as an unowned fall, which first person showed from the
  orbit (the brief third-person view the user saw). Unowned falls (107/108) now stay in the
  eye, game-wide; mantles, hangs and climbs keep the orbit. 40 scripted jumps
  (gaits, headings, both jump styles, both wall-contact modes) stay in the eye;
  E-held mantles still use the orbit; third person and Vanilla unchanged;
  native suites pass. Executable `117653dd0e38fa1c6cac2efe6e885449990ee1a5ffeaf23523024587a22e3778`,
  [note 168](168-d08z4-falls-keep-eye.md).

## 2026-10-20 - D34 accepted

- User accepted the report. D34 research Done; follow-ups D34A-D34G stay
  proposed in note 167 for another day.

## 2026-10-20 - D34 multiplayer research (Needs review)

- Research only (no code, build or game run). [Note 167](167-d34-multiplayer-research.md):
  two-player mode is one shared simulation drawing one viewport per game
  frame; our build has no port-2 pad (`MAX_PLAYERS 1`) and every Modernized
  system is player-1-only, so two-player play falls back to the original
  controls and presentation. Recommended route: deterministic input sync of
  the game's own two-player mode (framework `recomp-net`), own view full
  screen through D17 replay, self-hostable relay. Proposed follow-ups
  D34A-D34G await the user's review. Executable unchanged
  (`6b7f5415dd0f18044358548e80661ca8aa91606a44ea8b1ad4e1417a40cd7a33`).

## 2026-10-20 - D19N accepted

- User accepted. D19N Done; executable
  `6b7f5415dd0f18044358548e80661ca8aa91606a44ea8b1ad4e1417a40cd7a33` is the
  regression baseline. Backlog: D19K, D19F, D26G.

## 2026-10-20 - D19N review pass (Needs playtest)

- Fixed the title CONTROLS screen and ADVANCED going blank when a slider was in
  view at a high frame rate (slider objects now in guest RAM, the original
  SOUND screen's). GAME SPEED's slider has room; AUTO AIM moved to ADVANCED >
  ORIGINAL GAME beside RED DOT; USE ITEM is Enter only (profile schema 36).
  Executable `6b7f5415dd0f18044358548e80661ca8aa91606a44ea8b1ad4e1417a40cd7a33`, [note 166](166-d19n-options-layout.md).

## 2026-10-20 - D19N OPTIONS, the rest under ADVANCED (Needs playtest)

- Layout A as approved: OPTIONS is SOUND (original), CONTROLS, DISPLAY,
  GAMEPLAY and ADVANCED (one list under headings). AUTO AIM (profile, default
  OFF) replaces AIM ASSIST and sets the game's auto aim; GORE, STATUS BARS and
  GAME SPEED stay the original's values on the card; CONFIGURE CONTROLLER is
  gone from Modernized, which forces the default pad layout (a card copy keeps
  Vanilla's layout and auto aim in saves). Dependent rows are dimmed.
  Hooks `0x80082F64`, `0x80089920` regenerated (codegen hash unchanged).
  Executable `ce2b297e1f854aad818b5318b3636183986742973b94c1bed6d35bad2bcff6a9`,
  [note 166](166-d19n-options-layout.md). Offscreen and tests as described.
  Awaiting the user's playtest.

## 2026-10-20 - D24D + D24E accepted

- User accepted. D24D and D24E Done; font pack
  `2609f2e6077a080c25d327582471ca1a19ab816ca1e078a44ddadeaaafe7316d`,
  executable `bbfaf117ca261268335c0c19847663a3c02ac7185d24c77fda9ca81f38eecc29`
  unchanged. Backlog: D19K, D19F, D19N, D26G.

## 2026-10-20 - D24D + D24E TTK-font ( ) and % (Needs playtest)

- `<` `>` were already native. ORIGINAL MOVEMENT uses `( )`, which the disc
  fonts lack, so they are now built from each font's own `O`. `%` is `./.`
  from its own `/` and periods. Only the font pack changed (executable
  `bbfaf117...` unchanged). Font tests pass, and offscreen MEDKIT 100% and
  console `(PAREN) 50%` show them in the TTK fonts.
  [note 165](165-d24d-d24e-font-glyphs.md). Awaiting the user's check.

## 2026-10-20 - D19G1 accepted

- User confirmed it works and accepted. D19G1
  Done; executable `bbfaf117ca261268335c0c19847663a3c02ac7185d24c77fda9ca81f38eecc29` is the regression baseline. Backlog: D19K, D19F,
  D19N, D24D, D26G.

## 2026-10-20 - D19G1 FRAME RATE live after a 60 launch (Needs playtest)

- In-game FRAME RATE now applies on CONFIRM from a 60 launch (replay
  presentation and its render workers start mid-session) and 60 stops it from
  any launch, back to the original presentation. Software renderer: NEXT
  LAUNCH. Framework request `psx_mod_request_present_replay` in the tracked
  patch. Executable
  `bbfaf117ca261268335c0c19847663a3c02ac7185d24c77fda9ca81f38eecc29`,
  [note 164](164-d19g1-live-frame-rate.md). Offscreen as described; tests
  pass. Awaiting the user's playtest.

## 2026-10-20 - D08T4 accepted

- User accepted. D08T4 Done; executable
  `810c815782bce5874332bd762d9e69c66de4fe2e15ef4b9bc0b5a829a5a27df4` is the
  regression baseline. Backlog: D19G1, D19K, D19F, D19N, D24D, D26G.

## 2026-10-20 - D08T4 slot 10 dumpster (Needs playtest)

- Fixed by design: the level marks the floor at that dumpster as no-grab
  (original idle grab `0x80051890` checks bit 0 of byte 4 of Duke's floor
  record `*(player+0x48)`); Vanilla cannot grab it either, only climb it. Our
  grab hint ignored that gate. Now the hint and Grab apply only where the
  original can grab, game-wide; alley dumpster and medieval block unchanged,
  Vanilla unchanged. Executable
  `810c815782bce5874332bd762d9e69c66de4fe2e15ef4b9bc0b5a829a5a27df4`,
  [note 163](163-d08t4-fixed-pushables.md). Native tests pass. Awaiting the
  user's playtest.

## 2026-10-20 - D10D accepted

- User accepted. D10D Done; executable
  `02150d53b5bdaf636ce7fb5abfe8b311d7cb61f75e75e347bac2a2e511da2892` is the
  regression baseline. Backlog: D19G1, D19K, D19F, D19N, D24D, D26G.

## 2026-10-20 - D10D keyboard turning (Needs playtest)

- Left / Right arrows turn the view (and Duke) everywhere in Modernized play:
  on foot, first and third person, swimming, jetpack; Duke 3D rates (slow
  first 1/8 s, then about 79 degrees/s walking, 158 running), smooth at high
  refresh. Captured, the arrows no longer reach the original D-pad, so the
  jetpack stops strafing on them; the tank fallback turns Duke with them.
  KEY BINDINGS CAMERA rows TURN LEFT / TURN RIGHT, `--bind`; launcher schema
  35. Lab offscreen (level 1 slot 9) as described. Executable
  `02150d53b5bdaf636ce7fb5abfe8b311d7cb61f75e75e347bac2a2e511da2892`, [note 162](162-d10d-keyboard-turning.md). Native and Python tests
  pass. Awaiting the user's playtest.

## 2026-10-20 - D10C accepted

- User accepted. D10C Done;
  executable `ee9d3adee53e952bce7acb0c9bc36840cf44fe0aba37b3e11a56d96038efaa19` is the
  regression baseline. New Todo: D10D (Left / Right arrows turn left / right
  in Modernized). Backlog: D10D, D19G1, D19K, D19F, D19N, D24D, D26G.

## 2026-10-20 - D10C Duke 3D look keys (Needs playtest)

- Page Up / Page Down look up / down while held and ease back on release;
  Home / End tilt and keep the view (a Page Up / Down tap brings it back).
  First and third person, mouse look on top, smooth at high refresh (late
  camera). KEY BINDINGS CAMERA rows and `--bind`; launcher schema 34 adds the
  keys to older profiles. Lab offscreen (level 1 slot 9): holds, locks,
  taps, mouse and V as described; KEY BINDINGS swap saved. Executable
  `ee9d3adee53e952bce7acb0c9bc36840cf44fe0aba37b3e11a56d96038efaa19`,
  [note 161](161-d10c-look-keys.md). Native and Python tests pass. Awaiting
  the user's playtest; open question whether center should be level.

## 2026-10-20 - D07F accepted

- User accepted. D07F Done;
  executable `38076cd85f3e0b686cd04d25e8ad6db2c6c2d213d695c775e0c57b8ce0e120ef` is the
  regression baseline. Backlog: D10C, D19G1, D19K, D19F, D19N, D24D, D26G.

## 2026-10-20 - D07F airborne shots follow the crosshair (Needs playtest)

- Jumps and falls hold only the camera-only lease; shots there now use the
  view aim (`airborne_shot_ready()`). Lab: 24 airborne shots (RPG, shotgun,
  pistol; manual and assisted; first person; up and down), 0 misses, rockets
  explode at the crosshair point. Executable
  `38076cd85f3e0b686cd04d25e8ad6db2c6c2d213d695c775e0c57b8ce0e120ef`,
  [note 160](160-d07f-airborne-shots.md). Native and Python tests pass.
  Awaiting the user's playtest.

## 2026-10-20 - D19G accepted

- User accepted. D19G Done;
  executable `0d42f4523da0c8ec32abd470a6ccc03f1e84ec7dc5bc905265ea33cd3f3b03da` is the
  regression baseline. New Todo: D07F (airborne shots ignore the crosshair),
  D10C (Duke 3D look keys), D19G1 (frame rate live after a 60 launch).
  Queued: D19K, D19F, D19N, D24D, D26G.

## 2026-10-20 - D19G KEY BINDINGS and live settings (Needs playtest)

- PC CONTROLS > KEY BINDINGS: every Modernized action in five groups; Enter,
  then a key or mouse button binds it at once and saves it (a taken key
  swaps, Escape cancels, Backspace clears, V asks RESTORE DEFAULT KEYS?).
  Live on CONFIRM now: mouse sensitivity and invert, display mode,
  widescreen, camera, view, shoulder, camera distance, weapon aim, and frame
  rate unless launched at 60. Design approved from a Photon mockup built from
  the disc's own interface art. Offscreen and Xvfb checks, Python 153 OK,
  native suites, patch and `check_repo.py` pass. Executable
  `0d42f4523da0c8ec32abd470a6ccc03f1e84ec7dc5bc905265ea33cd3f3b03da`,
  [note 159](159-d19g-options-stage-2.md). Not verified: the real display
  (borderless / exclusive, window reshape) and the user's feel.

## 2026-10-20 - D33 accepted

- User accepted. D33 Done; executable
  `fa415f5e183167b3b8a64b54959a9d3333f247a823527c7451553e2445d3dff2` is the
  regression baseline. Queued: D19K, D19G, D19F, D19N, D24D, D26G.

## 2026-10-20 - D33 Modernized by default, `--vanilla` one launch (Needs playtest)

- Plain `run.py` always launches Modernized; `run.py --vanilla` plays Vanilla
  for that launch only (never saved). `--mode` removed; the in-game PROFILE
  row removed; a saved Vanilla choice moves to Modernized once with a notice.
  Offscreen checks, Python 152 OK, native suites and `check_repo.py` pass.
  Executable `fa415f5e183167b3b8a64b54959a9d3333f247a823527c7451553e2445d3dff2`,
  [note 158](158-d33-default-profile.md). Not verified: the user's launches.

## 2026-10-20 - D08AB accepted

- User accepted. D08AB Done; executable
  `c7557a215c099cfb6ae10484af3555b869a1c7acb627bd0ab72506d246922508` is the
  regression baseline. Queued: D19K, D19G, D19F, D19N, D24D, D26G.

## 2026-10-19 - D08AB SWIMMING MODERN / ORIGINAL option (Needs playtest)

- New SWIMMING row in OPTIONS > MODERNIZED (after LANDING): MODERN (D08AA
  pace, default) / ORIGINAL (pre-D08AA water speeds with modern controls,
  including the forced run in shallow water - user choice). Live, saved
  (schema 33), `run.py --swimming modern|original`; Vanilla always original.
  Lab: ORIGINAL reproduces the D08AA "before" table (surface 26 / 6 / 15,
  underwater 27.6, subway forced run), MODERN unchanged, a mid-swim menu
  change applies at once both ways; regressions and suites pass. Executable
  `c7557a215c099cfb6ae10484af3555b869a1c7acb627bd0ab72506d246922508`,
  [note 157](157-d08ab-swimming-option.md). Not verified: the user's
  playtest. Queued: D19K, D19G, D19F, D19N, D24D, D26G.

## 2026-10-19 - D08AA accepted; D08AB queued

- User accepted: swimming is responsive, lets the player dodge enemy fire and no longer has jarring speed changes. D08AA Done; executable
  `5e48b2c7cd4d44c92e59f2c7c7d78cd219c0d2f64af53b97570276cc99ed6366` is the
  regression baseline. New Todo D08AB: a SWIMMING MODERN / ORIGINAL row in
  PC CONTROLS (user request). Queued: D08AB, D19K, D19G, D19F, D19N, D24D, D26G.

## 2026-10-19 - D08AA one walk/run pace on land and in water (Needs playtest)

- Shallow water forced the run; the mid-depth wade walked at twice the land
  walk; surface strokes (~26 forward, ~6 sideways) and underwater thrust
  (~28) ignored Shift. One shared pace (the land baselines, walk ~10.5 and
  run ~50 units per vblank) now drives all of them: shallow uses the land
  gait with Shift, the mid-depth root follows the pace step, and a new hook
  at the swim tail's rotation (`0x80066e34`, ra `0x80046ec8`) rescales the
  original stroke velocity; Space / Ctrl keep their vertical speed. Measured
  walk 9.9-11.1 and run 49-51 in every state; swim regressions and Vanilla
  unchanged; suites pass. Executable
  `5e48b2c7cd4d44c92e59f2c7c7d78cd219c0d2f64af53b97570276cc99ed6366`,
  [note 156](156-d08aa-unified-pace.md). Not verified: the user's playtest.
  Queued: D19K, D19G, D19F, D19N, D24D, D26G.

## 2026-10-19 - D19O and D19L accepted

- User accepted. D19O
  and D19L Done; executable
  `114a77530e92839c095aeb833078a84823b312417e7256c5c476460c1d7f38b2` is the
  regression baseline. Queued: D19K, D19G, D19F, D19N, D08AA, D24D, D26G.

## 2026-10-19 - D19O round 2 and D19L: the menu stays up through demo scene loads (Needs playtest)

- User playtest: judder at scene changes and loading screens; held Down
  stopped when the demo scene changed. Our menu skipped the guest's second
  pass of an image at two load hand-overs (gone about 100 and 200 ms), the
  presenter showed the older real image in a long logo pause, and held keys
  did nothing for the 1.9 s blocking load (then a burst). Now the menu is
  drawn on every image, moves during the whole load, and the repeat never
  bursts; load timing unchanged. Covers D19L's acceptance too. Executable
  `114a77530e92839c095aeb833078a84823b312417e7256c5c476460c1d7f38b2`,
  [note 155](155-d19o-menu-flashback.md#round-2-the-users-playtest-2026-10-19).
  Not verified: the user's playtest.

## 2026-10-19 - D19O menu flash after a stall or demo/logo switch (Needs playtest)

- The flash came after a replay timeline reset (a host stall; every demo/logo
  switch during a demo scene load), not from each menu change: D19J measured
  it right after its own dump stall. For about 100 ms the real image, one to
  two images behind the redraws, was shown. The newest menu image is now
  redrawn on its own until a pair exists, and the last redraw stays through
  the reset. Executable
  `226719899432b4b43694269a108943d1823e25fbe87c13089489278d64af5161`,
  [note 155](155-d19o-menu-flashback.md). Not verified: the user's playtest.

## 2026-10-19 - D07E accepted

- User tested Modernized `view` and `original` weapon aiming: both play
  solidly and work as intended. D07E Done; executable
  `1b3f3283586656df529f440547327307144d17523fe12382bcd3d8b40f2502f5` is the regression baseline.
  Queued: D19O, D19K, D19L, D19G, D19F, D19N, D08AA, D24D, D26G.

## 2026-10-19 - D07E stale lease and original-aim facing (Needs playtest)

- Modern shots and movement lost their lease when the game ran below 15 fps
  (upgraded energy stream: 34 of 107 shots used the original auto-aim). The
  lease window is now one game frame, 4..10 vblanks (4 at the normal 20 fps).
- `original` weapon aiming: Duke now faces the camera (user choice), so the
  original shot, auto-aim and energy lock follow where he looks instead of the
  save's heading. Executable
  `1b3f3283586656df529f440547327307144d17523fe12382bcd3d8b40f2502f5`,
  [note 154](154-d07e-frame-lease.md). Not verified: the user's playtest.

## 2026-10-19 - D19P accepted

- User accepted. D19P Done; executable
  `959bc0d76db2f1af64b666e84a9a57046394cea10ac36305877f3bfc9594fa63` is the
  regression baseline. Queued: D07E, D19O, D19K, D19L, D19G, D19F, D19N,
  D08AA, D24D, D26G.

## 2026-10-19 - D19P death screen QUIT TO MENU (Needs playtest)

- Death list QUIT is now QUIT TO MENU, asking QUIT TO MENU?; YES still goes
  through the game over screen to the title. Fixed on the way: the D19
  identity guard covered the selected item `0x800c3f94`, so Modernized menus
  could stay original for a session. Executable
  `959bc0d76db2f1af64b666e84a9a57046394cea10ac36305877f3bfc9594fa63`,
  [note 153](153-d19p-quit-to-menu.md). Not yet verified: YES in level 1 and
  first person, the user's playtest.

## 2026-10-19 - D22D accepted

- User accepted. D22D Done; executable
  `3442279bb8cdde64dbb8d7239586b7f769d5aa311dfae372d61390d1e374ac98` is the
  regression baseline. New Todo D19P (death screen: QUIT becomes QUIT TO
  MENU beside QUIT GAME). Queued: D19P, D07E, D19O, D19K, D19L, D19G, D19F,
  D19N, D08AA, D24D, D26G.

## 2026-10-19 - D22D energy weapon damages enemies (Needs playtest)

- Cause: a D07C Modernized regression. The beam updater `0x800733C8` damages
  only the actor in projectile `+0x14`, and D07C cleared it on every
  view-aimed beam. Vanilla (same save, same enemy) locked and killed it; the
  Modernized baseline never damaged it.
- Fix: the first beam locks onto the targetable actor under the crosshair,
  within the original reach (6000), or none (a miss); the upgrade's extra
  beams keep the original's other locks inside 45 degrees of the view. The
  completion no longer races the host input sequence. Executable
  `3442279bb8cdde64dbb8d7239586b7f769d5aa311dfae372d61390d1e374ac98`,
  [note 152](152-d22d-energy-beam.md).
- Lab: levels 1 and 0, two enemy types, first and third person, kills; 8
  degrees off is a miss; upgraded extra beam; Vanilla unchanged.
  `ttk-aim-test` links again with a D22D case; controls, input, Python 146
  OK. New Todo D07E (stale-lease shots use the original auto-aim; `original`
  weapon aim keeps a stale aim vector). Not yet verified: the user's playtest.

## 2026-10-19 - D17V accepted

- User accepted, including play on STRONG. D17V Done;
  executable `a1fea19a0a437d9637211d993747a55a8767f8238d1d7773e1ceed6fe9a06193`
  is the regression baseline. Queued: D19O, D19K, D19L, D19G, D19F, D19N,
  D08AA, D24D, D26G.

## 2026-10-19 - D17V modern view bob (Needs playtest)

- Modernized first person: the bob now keeps Duke 3D's steady tempo (about
  1.5 dips a second) walking and running, dipping deeper rather than faster
  when running, with no sway; the eye glides evenly instead of riding Duke's
  stride surge. Off restores the plain D17C eye. Executable
  `a1fea19a0a437d9637211d993747a55a8767f8238d1d7773e1ceed6fe9a06193`,
  [note 151](151-d17v-view-bob.md). Pre-existing: `ttk-aim-test` lacks the
  D19J `psx_mod_host_call_*` stubs and does not link.

## 2026-10-19 - D19J accepted

- User accepted. D19J Done; executable
  `a0246cadbcdb5ee4719dc6e5b08bfa8a0945cf696e47dd22e4a1af27e6873a3d` is the regression baseline.
  Now unblocked: D19K (needs D24B, accepted) and D19L. Queued: D19O, D19K,
  D19L, D19G, D19F, D19N, D08AA, D24D, D26G.

## 2026-10-19 - D19J title main menu re-implemented (Needs playtest)

- Modernized: after PRESS START our main menu in the original's look (ONE
  PLAYER, TWO PLAYER, LOAD GAME, OPTIONS, QUIT GAME), plus CHOOSE DIFFICULTY
  LEVEL, TWO PLAYER OPTIONS and CHOOSE CHARACTER, drawn with the originals'
  calls on state 12 / sub-screen 12 (new entry hook `0x80022324`). Starting a
  game hands the page to the original handler with one Cross press. One
  keyboard picks both two-player characters. LOAD GAME stays original
  (D19K). Framework: saves and loads wait for plugin guest calls
  (`psx_mod_host_call_begin/end`); a save inside a menu call had crashed the
  run. Executable
  `a0246cadbcdb5ee4719dc6e5b08bfa8a0945cf696e47dd22e4a1af27e6873a3d`,
  [note 150](150-d19j-title-menu.md). New Todo D19O (frontend redraw
  flash-back, also in the original menus). Still queued: D19G, D19F, D19N,
  D08AA, D24D, D26G.

## 2026-10-19 - D19M accepted

- User accepted. D19M Done; executable
  `de5a152192ba04979e408a436c5f5541f72c6c36aade7e96d4091c86a7937d43` is the regression baseline.
  Title main menu QUIT GAME comes with D19J. Queued: D19J, D19G, D19F, D19N,
  D08AA, D24D, D26G.

## 2026-10-19 - D19M QUIT GAME (Needs playtest)

- QUIT GAME is the last item of the pause list and the death list (the death
  list's QUIT still means game over); QUIT GAME? YES / NO, NO highlighted;
  YES sends the window close event, exit code 0, settings kept. Title main
  menu gets it in D19J (user choice). Executable
  `de5a152192ba04979e408a436c5f5541f72c6c36aade7e96d4091c86a7937d43`,
  [note 149](149-d19m-quit-game.md). Still queued: D19J, D19G, D19F, D08AA,
  D24D, D26G.

## 2026-10-19 - D19I accepted; D19M and D19N added

- User confirmed it working as intended. D19I Done; executable
  `f99b46632c62d1ce43a674b3a494c8246dc5513c0c1b2651d3692db12a557f9c` is the regression baseline.
  New Todo: D19M (QUIT GAME item that closes the program, YES / NO prompt),
  D19N (merge the original OPTIONS screens with ours: one OPTIONS screen,
  the rest under ADVANCED; first-pass overlaps: AUTO AIM vs our aim rows,
  CONFIGURE CONTROLLER vs PC CONTROLS / D19G, GAME SPEED vs CPU SPEED; design
  artifact first). Still queued: D19J, D19G, D19F, D08AA, D24D, D26G.

## 2026-10-19 - D19I in-game menu text at full brightness (implemented)

- Our pause list, death list, briefing, prompts and pause OPTIONS were drawn
  at the view composition, into the world's drawing chain, under the paused
  world's darkening quad (`0x80025f28`) and behind Duke. In gameplay they are
  now drawn in the pause-dispatch tick, after the quad, where the original
  draws its pause text; title menus unchanged. Text measures 255 red like the
  original (briefing exactly the original's 255, 176, 34; was 135, 95, 25).
  World darkening unchanged; 120 Hz presents never lose the text. Executable
  `f99b46632c62d1ce43a674b3a494c8246dc5513c0c1b2651d3692db12a557f9c`,
  [note 148](148-d19i-menu-brightness.md). Still queued: D19J, D19G, D19F,
  D08AA, D24D, D26G.

## 2026-10-19 - D19H accepted; D19I-D19L added

- User accepted (working). D19H Done; executable
  `681ae485de9d04bbd91949f4811c7d62c65859d486414a51e94371ef5adc1ca2` is the regression baseline.
  New Todo: D19I (in-game menu text drawn at half brightness, likely under
  the paused-world quad), D19J (title main menu re-implemented like
  OPTIONS), D19K (LOAD GAME from our savestates inside the menus, replacing
  the memory-card LOAD in Modernized), D19L (menus stay up during demo scene
  loads). Still queued: D19G, D19F, D08AA, D24D, D26G.

## 2026-10-19 - D19H pause menu and death screen as lists (Needs playtest)

- Modernized: Escape opens RESUME / MISSION BRIEFING / OPTIONS / LOAD GAME /
  RESTART LEVEL / MAIN MENU (layout B); the death screen lists CONTINUE / LOAD
  GAME / RESTART LEVEL / QUIT (challenge: REPLAY LEVEL / GIVE UP), with YES / NO
  prompts, in the original menu style (game's own draw calls, screen values 8
  and 9). Each choice runs the original handler's and main loop's own
  sequence; LOAD uses the original screens. Menu taps come from key events.
  D19's glyph guard no longer covers menu variables. Offscreen: every choice,
  challenge stage 1, Vanilla and title OPTIONS match the originals; suites
  pass. Executable
  `681ae485de9d04bbd91949f4811c7d62c65859d486414a51e94371ef5adc1ca2`,
  [note 147](147-d19h-pause-menu.md). Continues kept as the original's (user
  expects to scrap them later). Still queued: D19G, D19F, D08AA, D24D, D26G.

## 2026-10-19 - D08O4 accepted

- User accepted. D08O4 Done; executable
  `3fe77432bdd35d84b0236bbe98dd19ee1d9a31300a1bb0362204cab2f7f4d42d` is the regression baseline.
  Still queued: D19G, D19F, D08AA, D24D, D26G.

## 2026-10-19 - D08O4 short Ctrl dive stops on release (Needs playtest)

- The surface dive (original anim 133) is a fixed ~30-update thrust along
  body pitch that ignores Square; after Ctrl was released the host pitched
  Duke back to the view, so the dive carried him forward. With no swim input
  held, the host now ends 133 the way the original handler does (anim 127).
  Slot 3 copy: drift after release 1474 -> 9 units (3-update tap), 796 -> 10
  (15-update hold); W, W + fire, Space surfacing, Ctrl+W and Vanilla
  unchanged; suites pass. Executable
  `3fe77432bdd35d84b0236bbe98dd19ee1d9a31300a1bb0362204cab2f7f4d42d`.
  Still queued: D19G, D19F, D08AA, D24D, D26G.

## 2026-10-18 - D08O2B accepted; D08O4 added

- User confirmed Duke shoots in the right direction. D08O2B
  Done; executable
  `93093366872c16d100b05746cfc7d6c7745b0560eadecad459b474d2971bae25` is the
  regression baseline. New Todo D08O4: in slot 3 a brief Ctrl dive keeps
  carrying Duke forward with the dive/forward stroke after release (lab: about
  850 units of horizontal drift after a 15-frame tap). Queued: D08O4, D19G,
  D19F, D08AA, D24D, D26G.

## 2026-10-18 - D08O2B swim-fire on every Duke model (Needs playtest)

- Slot 3 (level 2 sewer, file 02) uses a Duke model whose joints are ordered
  differently from level 6, where D08O2A was tuned by record number; the hook
  turned a leg instead of the shoulders. Shoulders/chest are now found by part
  (`duke_model.inc`, shared with first person). Slot 3 copy dive + W + fire:
  gun hand 85 -> 221; level 6 regression matches; Vanilla no arming; suites
  pass. Executable `93093366872c16d100b05746cfc7d6c7745b0560eadecad459b474d2971bae25`,
  [note 146](146-d08o2b-swim-fire-costumes.md). Still queued: D19G, D19F,
  D08AA, D24D, D26G.

## 2026-10-18 - D08G5 accepted

- User accepted. D08G5 Done; executable
  `18597e61f8fe332da32aff5154465d533dd852e6baefde24017766b109f23b79` is the regression baseline.
  Still queued: D19G, D19F, D08O2B, D08AA, D24D, D26G.

## 2026-10-18 - D08G5 partial cheat entry keeps mouse look (Needs playtest)

- While `dn...` was pending, the input layer dropped all mouse events (so the
  camera stalled) and the key that broke the sequence was eaten. Now typing
  owns the keyboard only: mouse look and wheel stay live, a click cancels the
  prefix and acts, and a breaking key (W, Space, ...) acts at once.
  `ttk-input-test` PASS (new check fails on the old source). Executable
  `18597e61f8fe332da32aff5154465d533dd852e6baefde24017766b109f23b79`.
  Still queued: D19G, D19F, D08O2B, D08AA, D24D, D26G.

## 2026-10-18 - D08A22 accepted

- User accepted. D08A22 Done; executable
  `67eb7bc2d189b38624879a25f9b8c76c5567aa40a61e357a5e07352f394d4546` is the regression baseline.
  Still queued: D19G, D19F, D08O2B, D08AA, D24D, D26G.

## 2026-10-18 - D08A22 strips scale with the picture (Needs playtest)

- The inventory/mission switcher strips and the mission card take their scale
  from the fitted game picture (picture height / 480, fractional, at least 1x)
  instead of an integer floor of the window height, and sit inside the
  pillarbox/letterbox. Strip icons now match the native HUD icons at every
  window size (offscreen: 18 vs 18 px at 1440x1080, 10 vs 10 at 800x600;
  OpenGL 4:3 and 16:9, Software). Framework patch re-exported and verified.
  Executable `67eb7bc2d189b38624879a25f9b8c76c5567aa40a61e357a5e07352f394d4546`.

## 2026-10-18 - D19 accepted

- User accepted. D19 Done; executable
  `fb169a561aa15a979b4b10b4903dbd5758b17708ebe24b669f58966faf16760b` is the regression baseline.
  New Todo D19G (key bindings screen, live display/camera options). Queued:
  D19G, D19F, D08O2B, D08AA, D08A22, D24D, D26G.

## 2026-10-18 - D19 stage 1: in-game OPTIONS extended (Needs playtest)

- Modernized OPTIONS (title and pause) adds PC CONTROLS, DISPLAY and
  MODERNIZED, drawn by the game's own menu code so they look like GAME
  SETTINGS. Settings save to the profile; eight gameplay options apply at
  once, the rest at the next launch. New hooks 0x800220F4 and 0x80025FB0
  (regenerated; savestates still load). Executable
  `fb169a561aa15a979b4b10b4903dbd5758b17708ebe24b669f58966faf16760b`. [Note 145](145-d19-game-menu.md).
  New Todo D19F1 (prompt icons follow the input device). Next for D19: key
  bindings screen, live display/camera changes, D19F icons.

## 2026-10-18 - D19 menu mockup; D19F queued

- Design only (no code, build or launch). Interactive HTML mockup of the
  original menus in the disc's own font and button sprites, with proposed PC
  CONTROLS, DISPLAY and MODERNIZED screens: private artifact
  https://claude.ai/artifact/6FxFwzfzdCp2doDjSesfHA. User loved it. D19 now
  replicates the existing menu (Sonic 3 A.I.R. dropped). Menu text is the big
  italic font squeezed to 0.725 with a 3 px glyph overlap. Queued D19F: PC
  button icons in the exact PS1 prompt style (Photon Studio). D19B stays
  Todo. Still queued: D08O2B, D08AA, D08A22, D24D, D26G.

## 2026-10-18 - D19D accepted

- User accepted. D19D Done; executable
  `08bba860a9171fe2d147e211e569a8de90e434d262600749c476f4caf6b7e9fe` is the regression baseline.
  Still queued: D08O2B, D08AA, D08A22, D24D, D26G.

## 2026-10-18 - D19D PC menu keys (Needs playtest)

- Modernized menus: **Escape/Backspace** back out one level (Triangle),
  **Enter** confirms (Cross; Start on PRESS START), **V** is Square, the
  **mouse wheel** moves menu cursors. Escape never quits: it resumes in the
  pause menu (Triangle there is QUIT) and does nothing on PRESS START and the
  death screen. CONFIGURE CONTROLLER (assigns any pressed button) takes Start
  for both keys until its prompt. Fixes Escape confirming the death screen's
  REALLY QUIT?. Gameplay Escape/Enter, movies, F7 and Vanilla unchanged.
  Executable `08bba860a9171fe2d147e211e569a8de90e434d262600749c476f4caf6b7e9fe`. [Note 144](144-d19d-menu-keys.md).
  Accepted 2026-10-18.

## 2026-10-18 - D30 recomp.board listing (Done)

- The project's row on [recomp.board](https://recomp.fyi/game/duke-nukem-time-to-kill-ps1)
  was written by the board's scan and unclaimed, with an empty toolchain,
  status and targets and a wrong Europe SLES-01515 "works from" entry.
  `.recomp.json` at the repository root now claims and writes it: USA
  SLUS-00583 only, Psxrecomp, in-progress, Linux, maintainer, links, help and
  notes. Validated against `https://recomp.fyi/schema/v1.json`. README has a
  recomp.board badge and link. The row shows claimed after the board's next
  daily read. Update the file when status or targets change (D22, D24, D25).
  No game code changed; nothing built or launched.

## 2026-10-18 - D19E accepted

- User accepted. D19E Done; executable
  `0092e2b261b333e0f1848e77b6a6a824079efbaba886e2fb158b3b9023e51aaf` is the regression baseline.
  The interim original-menu work is closed out. Still queued: D08O2B, D08AA,
  D08A22, D24D, D26G, D19D.

## 2026-10-18 - D19E menu responsiveness close-out (Needs playtest)

- Menu taps are no longer lost while the loading spinner plays or on LOAD
  GAME with a saved game. A Modernized menu press is held until the game has
  read it (its own pad history), and taps made meanwhile are queued. Menus
  over the spinner are drawn from the newer image, so press to screen there
  is 100-113 ms mean (was 191-220). 90 of 90 taps over the spinner (was 24 of
  30); every screen in the sweep took every tap exactly once at 120, 180 and
  60. Demo menus, smoothness, load timing, gameplay and Vanilla unchanged.
  Executable `0092e2b261b333e0f1848e77b6a6a824079efbaba886e2fb158b3b9023e51aaf`. [Note 143](143-d19e-menu-closeout.md).
  Limits: the original hides the menu for the first 1.8 s of a demo scene
  load (presses land when it returns); menu text still at 10 Hz. Accepted 2026-10-18. Still queued: D08O2B, D08AA, D08A22, D24D, D26G, D19D.

## 2026-10-18 - D19C accepted; D19E queued

- User: more responsive while the demo plays, less while the loading
  spinner plays; the user asked for a commit at this point. D19C
  Accepted for demo-backed menus; executable
  `1e1a4795ab8af038f9c95b50d2159cab10bfb1f4a363d84b1ac741025e3d6828` is the regression baseline.
  New Todo D19E: menus over the loading spinner are less responsive; fix
  that and sweep every menu screen for best response (close-out). Still
  queued: D08O2B, D08AA, D08A22, D24D, D26G, D19D.

## 2026-10-18 - D19C more responsive original menus (Needs playtest)

- Menu presses reach the screen about 100 ms sooner at the saved Modernized
  rate: main menu press-to-screen 220 -> 124 ms mean (24 of 24 taps one step
  each). Frontend in-betweens are drawn from the newer image of each pair,
  the world blended back toward the older poses; the guest, its 10 Hz tick
  and the demo behind the menu are untouched. Smoothness, gameplay start, 60
  and Vanilla unchanged. Executable
  `1e1a4795ab8af038f9c95b50d2159cab10bfb1f4a363d84b1ac741025e3d6828`.
  [Note 142](142-d19c-menu-response.md). Awaiting the user's playtest.
  Still queued: D08O2B, D08AA, D08A22, D24D, D26G, D19D.

## 2026-10-18 - D17U accepted

- User accepted. D17U Done (smooth spinning-logo
  loading screens at the saved Modernized rate); executable
  `e1d32dc00d9b2e870f5c1aab4b3e4a21bb74b242c20c7483d4f6eeed7011f9fc` is the regression baseline. Still queued:
  D08O2B, D08AA, D08A22, D24D, D26G, D19C, D19D.

## 2026-10-18 - D17U smooth loading screens (Needs playtest)

- The spinning-logo loading screens now get D17 in-between images at the
  saved Modernized rate: level loads 119 distinct presents/s at 120 (30 guest
  images, 5 counted before), demo scene loads 112 (guest 10); 180 and 240
  scale. Load time unchanged (6.82-6.84 s); Vanilla and 60 original. Hook
  `0x80025554` added and regenerated (codegen hash unchanged). Executable
  `e1d32dc00d9b2e870f5c1aab4b3e4a21bb74b242c20c7483d4f6eeed7011f9fc`.
  [Note 141](141-d17u-loading-screens.md). Awaiting the user's playtest.
  Still queued: D08O2B, D08AA, D08A22, D24D, D26G, D19C, D19D.

## 2026-10-18 - D17T accepted; D17U, D19C, D19D queued

- User confirmed it works as a good first step. D17T Done;
  executable `7ab8877528b05a46a1e793556660ab6cf09c538d93c7b2f1e6cb5bb744ce9829`
  is the regression baseline. New Todo: D17U (smooth loading screens, the
  spinning Duke logo), D19C (more responsive original menus), D19D (Esc backs
  out of sub-menus; PC-friendly menu navigation). Still queued: D08O2B,
  D08AA, D08A22, D24D, D26G.

## 2026-10-18 - D17T smooth title menu and attract demo (Needs playtest)

- Frontend (mode 0) runs 10 images/s by the original's flip (6 fields); a
  30 Hz experiment desynced the attract demo, so the guest pace stays.
  Frontend images now get D17 in-betweens at the saved Modernized rate
  (118-119 distinct/s at 120), and short menu taps are held for 6 fields
  (45 ms taps 12/12, 7/12 before). Executable
  `7ab8877528b05a46a1e793556660ab6cf09c538d93c7b2f1e6cb5bb744ce9829`.
  [Note 140](140-d17t-frontend-smoothness.md). Awaiting the user's playtest
  on their display. Still queued: D08O2B, D08AA, D08A22, D24D, D26G.

## 2026-10-18 - D17T queued (smooth title menu and attract demo)

- User: the title menu and attract demo should present at the saved
  Modernized frame rate. New Todo D17T. Found: D17 replay refuses outside
  gameplay mode (`0x800bcbb0 == 1`); the attract demo measured at about 10
  guest images per second (offscreen, 180, private profile). First step of the
  job: find whether 10 Hz is frontend pacing or CPU-bound. Still queued:
  D08O2B, D08AA, D08A22, D24D, D26G.

## 2026-10-09 - D08G6 accepted (`dntlod`)

- User accepted. D08G6 Done. Fun typed cheat shows "Play Zaxtor's
  Oblivion!" only. Executable
  `74cec66e398217530d0b8abc3fa0ccfe06308f6b73a17e5aafa628b3f0f2a540` is the
  regression baseline. Queued: D08O2B, D08AA, D08A22, D24D, D26G.

## 2026-10-09 - D08AA queued (unify walk/run speeds)

- User: surface swim too slow; underwater and shallow/ankle-deep water force
  run without Shift. New Todo D08AA - unify walk/run horizontal speeds across
  land, shallow water, surface and underwater to the current land baselines;
  shared path preferred; no baseline retune here; keep swim physics and
  swim-fire. Test: UI slots 2-3, slot 8. Still queued: D08O2B, D08A22, D24D,
  D26G.

## 2026-10-09 - D08O2B queued (swim-fire aims down again)

- User: UI slot 3, swimming and firing points the weapon down again; slot 2
  still aims forward. New Todo D08O2B (depends D08O2A; note 119). Still
  queued: D08A22, D24D, D26G.

## 2026-10-09 - D08A20 accepted (option A square)

- User accepted. D08A20 Done; executable
  `a047b37bbb833b84902a3ad344fff2e16c22ae3dc0093ad441d80c3eb9235a95` is the
  regression baseline. [Note 139](139-d08a20-challenge-hud.md).
- Layout: 14x14 challenge icon in the native box's left cell (option A). Font
  picker section 15 marks A accepted; section 8 shows E as shipped.
- Still queued: D08A22, D24D, D26G.

## 2026-10-09 - D08A21 accepted; challenge icons tracked; D08A22 queued

- User approved the change. D08A21 Done; executable
  `72429e350806e0639f36e50cff0cb969f18df1662a2336794e17bd2263614c21` is the regression baseline.
- Challenge item icons tracked: `assets/ui/items/hud-challenge.png` (14x14 art)
  and `16px/hud-challenge.png` (from the user's `challenge-16.gif`), both with
  15-color copies; items.json lists CHALLENGE ITEM (not drawn until D08A20).
- New: D08A22, host switcher strips scale with an integer floor of
  output height / 480, so they read small in small windows.

## 2026-10-08 - D08A21 14x14 HUD icons swapped in (Needs playtest)

- The user's 14x14-in-16x16 medkit, steroids, invincibility, invisibility and
  Double Duke icons (`research/inv/items-14/`) are now the active art in
  `recomp/assets/ui/items/` under the same names; 15-color copies remade with
  `reduce_icon_15col.py`; the five cell/CLUT tables in
  `recomp/src/ttk/gadget_hud.inc` regenerated.
- The full 16x16 versions are kept, unused by the build, in
  `recomp/assets/ui/items/16px/` (user: for a future interface).
- Verified offscreen (private card copy): power-up, steroids and medkit boxes
  now leave a gap inside the frame; the switcher strip shows the new medkit and
  steroids. `test_ui_art` / `test_ttk_inv_icons` OK (new border test).
- Executable `72429e350806e0639f36e50cff0cb969f18df1662a2336794e17bd2263614c21`.
- Also 2026-10-08: backlog D08Z4, D08A20 (challenge icon delivered, top-right
  mockups in the font picker), D12D, D18E, D22D, D24E.

## 2026-10-08 - D08A12 accepted

- User accepted. D08A12 Done; executable
  `2d54e00b64bcf38917e41db47805338f75977b0b63a0868cb962242ffaaadb9d` is the regression baseline.
- Still queued: D24D, D26G.

## 2026-10-08 - D08A12 modern dynamite (implemented)

- **Original:** drawing dynamite lights it (fuse 4000 at the draw completion
  `0x8004e5ac`, burned by `0x8004dea4` case `0x8004e018`, about 3.7 s). The
  case ignores weapon requests and the holster button, so a switch waits for
  the throw or the blast.
- **Modern (`dynamite` = `modern`, default):**
  - A drawn stick stays unlit: fuse held full, sparks dark, sizzle refused.
  - 3, other weapon keys, the wheel, X or E's holster stow it, as for the Holy
    Hand Grenade.
  - Fire (Cross) lights it with a full fuse, and the original runs from then
    on.
- **Option:** profile schema 32, `run.py --dynamite original` (menu T).
  Vanilla stays original.
- **Hooks:** three new entry hooks, regenerated; codegen hash unchanged
  (savestates load).
- **Verified live (private copies):** held 6 s unlit, stow, wheel
  pass-through, a savestate round trip, then a lit throw and its explosion.
  Original: the stick exploded in hand and the switch waited.
- **Follow-up:** after a throw the next stick is drawn (unlit) once fire is
  let go; none when no sticks are left. Live: four throws in a row redrew.
- **Executable:** `2d54e00b64bcf38917e41db47805338f75977b0b63a0868cb962242ffaaadb9d`.
  [Note 138](138-d08a12-modern-dynamite.md). Nothing committed.

## 2026-10-08 - D08A19 accepted

- User accepted the feature as finished: the kind of design extension wanted, something the original game never had that looks at home in it. D08A19 Done; executable `d67705eba48232029a90647cc781f3201d0aae29799678466b2b5b9337b5dbe8` is the regression baseline.
  Still queued: D24D, D26G.

## 2026-10-08 - D08A19 used mission items (Needs playtest)

- User art delivered (`mark-used.png`, 8x8 green tick); font picker section 14
  shows it. Used mission items keep their full-color icon with the tick in the
  strip and on the card, status USED (gold), counted as collected; Enter on one
  says ALREADY USED.
- "Used" = bit 0 cleared while Duke holds that item (animation 47); marker
  `0x4000` in the item's own flag, so saves keep it and a level reset clears it.
- Verified live in level 0 (red crystal at its holder) and by staged writes in
  level 6; savestate round trip; Vanilla never marked. Executable
  `d67705eba48232029a90647cc781f3201d0aae29799678466b2b5b9337b5dbe8`.
  [Note 137](137-d08a19-used-mission-items.md). Nothing committed.

## 2026-10-08 - D08Z3 accepted; D24D, D26G, D08A19 queued

- User accepted. D08Z3
  Done; executable `11187493c04ae830482c47c93b97ac332fbfce1de95f8eedaa2f8637d7fe164e` is the regression baseline.
- Queued: D24D (`<`/`>` message fallback), D26G (console key repeat),
  D08A19 (USED status and green tick; placeholder in font picker section 14,
  8x8 `recomp/assets/ui/items/mark-used.png`).

## 2026-10-08 - D08Z3 modern landing (Needs playtest)

- Stand-still after landing = the original recovery 105 (straight-up jump,
  direction released before touch-down, bounce), about 0.6 s with no input,
  in Vanilla too. Modernized `landing` = `modern` (default): a held direction
  walks/runs off the update after the touch-down, a jump press hops again;
  `run.py --landing original` restores it. Schema 31 (the player's profile
  migrates on next launch).
- Measured: `original` 36..44 fields to move, `modern` 3..8; routes
  unchanged. Executable `11187493c04ae830482c47c93b97ac332fbfce1de95f8eedaa2f8637d7fe164e`.
  [Note 136](136-d08z3-modern-landing.md). Nothing committed.

## 2026-10-08 - D08Z2 accepted

- User accepted. D08Z2 Done (armed scramble plays full body; the D08Z1
  safety net no longer freezes the legs). Executable `bfd41760f9c66f2f03cf859f820f7b7d27cd8991e8ce1f304f5456ea29bf8986` is the regression
  baseline. Next: D08Z3.

## 2026-10-08 - D08Z2 revision 1: legs frozen after a corner bump (Needs playtest)

- User: after a bump at the statue (UI slot 8) Duke's lower half stays locked
  in one pose whatever he does (UI slot 6).
- Cause (D08Z1 safety net): its 107 undo ran at the next animation runner
  call, after the update had started 107 on the tracks; track 3's OR-only
  joint mask kept 107's leg joints (`0x1c00` -> `0x1cef`), freezing the legs,
  also in savestates. Reproduced at the monument corner; the original bounce
  never does it.
- Change: undo at the bounce's contact sound `0x8006bbd8` (ra `0x80055a10`),
  right after the 107 write; new opt-in hook, regenerated, codegen hash
  unchanged, savestates load.
- Evidence: three corner catches, mask stays `0x1c00`, legs stride after;
  native 45 groups, Python 136 OK. Executable `bfd41760f9c66f2f03cf859f820f7b7d27cd8991e8ce1f304f5456ea29bf8986`.
  [Note 135](135-d08z2-mantle-upper-body.md#revision-1-legs-frozen-after-a-corner-bump).
- The player's new UI slot 6 keeps the frozen legs (saved polluted state).
  Nothing committed.

## 2026-10-08 - D08Z2 mantle upper body (Needs playtest)

- Cause: the D08Y low-lip step-up (no E) could start with a weapon drawn, and
  since D08Z1 it starts from every wall slide. The original mantles only with
  a free upper body (`0x80051cf0` refuses on upper-table bit 8) and sets only
  the lower animation, so the legs played 134 while the upper track held the
  static weapon-ready pose 20. Holstered E mantles, crate mantles and the
  slot-12 grab and pull-up were full body and matched `original` frame for frame.
- Change: `jump_mantle_start` (one start for the crate, lowered-catch and
  step-up mantles) hands a weapon pose on the upper track to the mantle;
  `mantle_upper_restore` puts the kept upper block back when the mantle ends
  (without it the weapon stayed lowered and would not fire).
- Evidence: armed slot-5 step-ups play full body, weapon pose back one update
  after, Mouse1 fires; D08Z1 regression routes same outcomes; native 45
  groups (D08Y group extended), Python 136 OK. Executable `9de8da617862f53e545ac3c8be0f23623979fea2265944e2f3cdfaa3ec3f96b0`.
  [Note 135](135-d08z2-mantle-upper-body.md).
- Open: the user's playtest. Nothing committed.

## 2026-10-08 - D08Z1 accepted; D08Z2, D08Z3 queued

- User accepted: mechanically significantly better. D08Z1 Done; executable `3f909c9f2cc4e5b09ba6faab5129ec9ae0ff938c4735e264ac67a66405c1ed34` is the regression baseline.
- D08Z2 (next): the mantle now plays as a static leg pose, a regression from
  D08Z1. D08Z3: occasionally Duke is stuck for about a second after landing.
  Leads in the job board.

## 2026-10-08 - D08Z1 revision 1: monument corner (Needs playtest)

- The slot-6 monument corner bounced (convex corners defeated the wall clip).
  Jumps now turn around a corner in 15-degree steps, and any original bounce
  that still happens is turned into a slide, with its 107 undone in the same
  update. Slot 6 corner: no 107 in 21 jumps; earlier routes unchanged.
  Executable `3f909c9f2cc4e5b09ba6faab5129ec9ae0ff938c4735e264ac67a66405c1ed34`. [Note 134](134-d08z1-jump-wall-slide.md).

## 2026-10-08 - D08Z1 jump wall slide (Needs playtest)

- Modernized jumps no longer bounce off walls: a wall only stops the motion
  into it, so Duke keeps his arc and slides along it (EDuke32 style); rising
  into a ceiling stops the rise and keeps the forward speed. No 107 stagger,
  rumble or contact sound. `run.py --jump-walls original` (menu K) restores
  the bounce; Vanilla unchanged. Profile schema 30.
- Verified offscreen: no 107 in 48 wall jumps over three levels, both jump
  styles; D08X/D08Y/D08U/D08W/D08Z routes keep their grabs, mantles and
  scrambles; native 45 groups, Python 136 OK, `check_repo.py`. Executable
  `c91a3ef128d9f98d923efe858fef75f432b8d729b2ffe5f16654f0034a56b627`. [Note 134](134-d08z1-jump-wall-slide.md).
- Needs the user's playtest. Nothing committed.

## 2026-10-08 - D24C accepted

- User accepted. D24C Done: TTK-font `!` and `>` console prompt.

## 2026-10-08 - D24C TTK-font `!` and `>` console prompt (Needs playtest)

- Messages, headings and the console now draw `!` from the TTK font's own I
  and period (build-time, `build_ttk_fonts.py`) instead of the 8x8 system font.
- The console prompt and echoed commands start with `>` instead of `]`.
- Verified in a private offscreen run (`dnstuff`, console); suites pass. Needs
  the user's look in their own window.

## 2026-10-08 - D08A18 accepted

- User accepted. D08A18 Done.

## 2026-10-08 - D08A18 built (Needs playtest)

- Enter / U on the browsed mission item: at the lock that takes it, the normal E
  interaction (the original uses it up); elsewhere CAN'T USE THIS HERE, or NOT
  FOUND YET, as cheat-style notices. Note 133.
- Verified offscreen in level 0 (crystal holder use, both refusals); suites
  pass. Card readers / key doors and other levels need the user's playtest.

## 2026-10-08 - D08A17 accepted

- User confirmed it all working as intended. D08A17 Done; executable
  `8f338cde1c2dc4cf73da747621cffafe2478512f6419078a41d11b0d3b9268a9` is the regression baseline.

## 2026-10-08 - D08A17 power-up countdowns (Needs playtest)

- Invincibility (`+0x8a0`), invisibility (`+0x89c`) and Double Duke (`+0x89e`)
  are 6000-unit timers (20 s) set by their pickups and drained by Duke's
  update; death zeroes them and Continue gives 1500 invincibility (original).
  In Modernized each running one now has a lit box with the user's D08A16
  icon counting down in percent, stacked above the selected gadget, an
  active jetpack and running steroids (`gadget_hud.inc`). User choices:
  percent, the Continue protection shows, no expiry warning.
- Executable `8f338cde1c2dc4cf73da747621cffafe2478512f6419078a41d11b0d3b9268a9`;
  private Xvfb evidence and suites pass;
  [note 132](132-d08a17-powerup-countdowns.md). Waiting for the user's
  playtest. Not committed.

## 2026-10-08 - D08A16 accepted

- User accepted. D08A16 Done: the user's power-up icons are in
  `recomp/assets/ui/items/` (`hud-invincibility`, `hud-invisibility`,
  `hud-double-duke`, each with a `-15col` copy). There is no switcher-strip
  variant (power-ups are never held). D08A17 (countdown boxes) is now ready.
  Not committed.

## 2026-10-08 - D08A16 picker section ready (waiting for the user's art)

- D08A16 In progress: local picker `recomp/analysis/d24a-fonts/ttk-font-picker.html`
  section 11 has placeholders, in-game coin references (all one radiation
  coin; gold/orange invincibility, silver-violet/blue invisibility,
  silver/pink-red Double Duke), 15-color previews and a stacked HUD mockup.
  Next: the user delivers `hud-invincibility.png`, `hud-invisibility.png`,
  `hud-double-duke.png` to `recomp/assets/ui/items/`; reduce them with
  `reduce_icon_15col.py`, rerun `make_picker.py`, user accepts. No gameplay
  change; nothing committed.

## 2026-10-08 - D08A14, D08A15, D08G4 accepted; D08A16, D08A17 queued

- User accepted. D08A14, D08A15 (with the
  pickup correction) and D08G4 Done. Executable
  `87fe38d4f0ea8560312f53171345c207f332e26b6f4d2ed7220e1afae66ba472` is the regression baseline.
- Queued: D08A16 (power-up coin icons for invincibility, invisibility and
  Double Duke; human design ticket, placeholders in the local font picker
  when it begins) and D08A17 (HUD countdowns for the three power-ups, after
  the icons). Not started.

## 2026-10-08 - D08A14, D08A15, D08G4 (Needs playtest)

- **D08A14:** death ends steroids in Modernized `portable`: running and held
  doses are cleared while Duke is dead (user chose that a held dose is lost
  too), so after Continue there is no box, heartbeat or switcher entry.
  `original` and Vanilla keep them. [Note 127](127-d08a4-portable-steroids.md#d08a14---death-ends-steroids).
- **D08A15:** the heartbeat restarts with a beat at once when `dnhyper`
  refreshes steroids mid-run. Corrected by the user: a steroids pickup mid-run
  now stops the run and leaves a full held dose (Duke 3D feel), like the
  inventory cheats; executable `87fe38d4f0ea8560312f53171345c207f332e26b6f4d2ed7220e1afae66ba472`. Cause: a refresh to 9000 never read
  above the run's first reading (9000 minus one drain step), so the old beat
  count held the next beat back. [Note 129](129-d08a10-steroids-heartbeat.md#d08a15---restart-mid-run-beats-at-once).
- **D08G4:** `dnstuff`, `dnitems`, `dninventory` set armor to 100 (10000, the
  original full armor value); running steroids stop and a full dose is held
  (user rule when selected). [Note 38](38-debug-cheats.md).
- Final executable `a4cd7a4f8efcfc44ef86e816adc3b245fcde9a733acd1e9f503fdf51e0235ef0`.
  Suites: `ttk-controls-test` 44 groups (new D08A14, D08G4), input,
  inventory, Python 131 OK (2 skipped), overlay guards, `check_repo.py`.
- **Not yet verified:** the user's playtests. Nothing committed.

## 2026-10-08 - D08A13 accepted; D08A14, D08A15 queued

- User accepted. D08A13 Done; executable
  `5f7052656083349168451c0e217fb24fcd9b0a3372d188a38d0319b459c01f05` is the
  regression baseline.
- Queued: D08A14 (death and Continue end steroids and remove them from the
  inventory) and D08A15 (heartbeat silent for a few seconds when steroids
  restart mid-run). Not started.

## 2026-10-08 - D08A13 steroids independent of damage (Needs playtest)

- **Found:** the coupling is original. Duke's damage handler `0x800a40a8`
  checks running steroids first (`0x800a4154`): the hit is canceled entirely
  (no armor or health loss) and costs the steroids 1500 of 9000. The armor
  element only displayed the countdown.
- **Changed (Modernized, `steroids` `portable`):** new entry hook
  `0x800A40A8` (one regenerated line, codegen hash unchanged, savestates
  load) turns the running bit off for Duke's damage call only. The hit takes
  the normal path (armor 75%, health, death and its return value), and the
  timer is untouched. The bit returns at the next TTK hook, before the drain,
  kick, status bar or heartbeat read it. Vanilla, `original` and
  `DNTTK_STEROID_SHIELD=original` keep the shield.
- **Evidence:** pig cop on savestate slot 3: 5-10 hits per run, timer drains
  5 per frame regardless (60 and 120 fps, armor, `dnhyper`, R dose,
  savestate); Vanilla 4 absorbed hits of 1500. Death and Continue resume the
  remaining time. Suites, Python 131, overlay guards, Vanilla route. Executable
  `5f7052656083349168451c0e217fb24fcd9b0a3372d188a38d0319b459c01f05`.
  [Note 127](127-d08a4-portable-steroids.md#d08a13---steroids-independent-of-damage).
- **Note for the user:** steroids no longer protect Duke in Modernized.
- **Not yet verified:** the user's playtest; explosions, falls and drowning
  in isolation; natural pickups.

## 2026-10-08 - D12C accepted

- User accepted. Executable
  `7508b61525de474d12482cf32bbb524b5b48a6101fa5a903887a8f79edf55b7f` is the regression baseline.
- D12C: a connecting kick (first or third person, Modernized) plays the wall
  bump thud `0x2007` one octave up at three times its volume, once at the
  first contact; misses stay silent. [Note 131](131-d12c-kick-impact.md).

## 2026-10-08 - D12C kick impact sound (Needs playtest)

- **What:** in Modernized, a kick that connects (an enemy, a breakable or
  other object, a wall) plays the game's own wall-bump thud `0x2007` once, at
  the first contact; empty-air, missed and out-of-range kicks stay silent.
  First-person quick kick and the third-person original kick.
- **How:** the damage sphere `0x800a979c` stores the attacker in its own
  frame only when it strikes something; host calls read that slot. Walls use
  the original segment query where the boot reaches. Third person: new entry
  hook `0x800A979C` (one regenerated line, codegen hash unchanged, savestates
  load) makes the kick's sphere call on the host and leaves the original call
  touching nothing, so damage is applied once. `DNTTK_KICK_IMPACT=off` turns it off.
- **Evidence:** private runs on the first street and the alley (pig cop, club
  door, garbage bag, head-on wall, empty air, floor, out of range); suites,
  Python 131, Vanilla route. Executable
  `3873288acd438d2e367ca2c0fffa20f0953134de61af7715522fec0ffcc87c98`.
  [Note 131](131-d12c-kick-impact.md).
- **Not yet verified:** the user's ear in play; a multi-kick crate; other levels.
- **Revision (same day):** the user found it very quiet; 92% of the thud's
  energy is below 150 Hz. It now plays one octave up (user's pick):
  `0x8006b73c` with pitch byte 48, SPU pitch `0x7E8`. Executable
  `b62af2b911cfdcc7c300ac025f00f1218b6f8c7439bbd8eda460ce9243283e3d`.
- **Revision 2:** user asked to double its volume: the impact's own sound
  object volume `+0x6a` is doubled (5192 -> 10384); live voice `0xC2A` ->
  `0x1855`. Executable `de112f13e75afef2e31543f48f09ec58c49ba4f6ada9a93b914d2e66cf0d9dbd`.
- **Revision 3:** multiplier 3 by default; the silent first kick at a wall
  was the routine refusing a `0x2007` already playing (Duke's quiet wall
  bump). A playing `0x2007` is now stopped first (`0x80068900`). Executable
  `7508b61525de474d12482cf32bbb524b5b48a6101fa5a903887a8f79edf55b7f`.

## 2026-10-08 - D27A accepted; D12C queued

- User accepted: a long-wanted change with a large effect on play.
  Executable
  `71e6c7ae711ec30aaf596470b4a2d8f28ec7d22c84520cfb8e8e214b20370829` is the
  regression baseline.
- New Todo D12C: kick impact sound driven by the real kick hit result (wall,
  crate, actor), using the existing wall-collision thud (not Duke's grunt);
  empty-air and out-of-range kicks stay silent; no duplicates over targets'
  own damage sounds; kick gameplay unchanged.

## 2026-10-08 - D27A Modern Shift/run is silent (Needs playtest)

- **What:** in Modernized, pressing, holding and releasing Shift no longer
  plays the walk/run click (`0x0001`); running is unchanged and the D08A10
  steroids heartbeat still plays the same click on its beat.
- **How:** a new entry hook on the player update `0x800412A4` stores the run
  state the original toggle is about to set at `player+0x27b` first, so the
  original sees no change and never clicks (`run_click.inc`; one regenerated
  line, codegen hash unchanged, savestates load). Vanilla's L1 toggle still
  clicks. `DNTTK_RUN_CLICK=original` keeps the click.
- **Evidence:** SPU KEYON counts of the click sample per leg: Shift taps 10 -> 0,
  hold/release 2 -> 0, walking taps 8 -> 0; beat identical with or without
  Shift (19 beats, 15/15/18 fields). Suites and Python 131 pass. Executable
  `71e6c7ae711ec30aaf596470b4a2d8f28ec7d22c84520cfb8e8e214b20370829`.
  [Note 130](130-d27a-silent-shift.md).
- **Not yet verified:** the user's ear in play.

## 2026-10-08 - D08A11 accepted; D27A and D08A12 queued

- User accepted. Executable
  `2ebef6a88598649b2fade42d6306a253d1b7228df7cc57763e5f041791fde892` is the
  regression baseline.
- New Todo D27A: Modern Shift/run silent. The sound is the known walk/run
  toggle click `0x0001` via `0x8006bbd8(1)` (note 129); remove it from the
  Modern Shift path only and keep the D08A10 heartbeat, which uses it.
- New Todo D08A12: Modern dynamite - selecting it (6 twice, mouse wheel) must
  not commit Duke to a fuse; research the original equip/arm/fuse state
  machine first; Dynamite Behavior Modern (Modernized default) / Original.

## 2026-10-08 - D08A11 `dnhyper` in the steroids box (Needs playtest)

- **What:** with portable steroids, `dnhyper` now counts down in the D08A8
  steroids box (lit pill icon, stacked or selected like a used dose) and the
  armor element shows only armor. It ends with nothing held.
- **Cause and fix:** `dnhyper` sets the running bit without the owned bit;
  the HUD predicates in `steroids.inc` now treat the running bit alone as
  running steroids, and the status-bar hide/restore no longer depends on the
  owned bit (savestate-safe). A pickup during a `dnhyper` run selects steroids
  (`pickup_select.inc`). R still takes only a held dose.
- **Evidence:** 60 and 120 fps private runs (no armor, armor 50, savestate
  reload, end, pickup refresh, R dose regression, `original` profile); suites
  and Python 131 pass. Executable
  `2ebef6a88598649b2fade42d6306a253d1b7228df7cc57763e5f041791fde892`.
  [Note 127](127-d08a4-portable-steroids.md) (D08A11 section).
- **Not yet verified:** the user's look in play.

## 2026-10-08 - D08A10 accepted; D08A11 queued

- User accepted: it now sounds much like the Duke3D one. Executable
  `146e7ce5a9e5a762d64f3ccd9a878285ea05952d1b8065a0a28e3bc690ecdcca` is the regression baseline.
  [Note 129](129-d08a10-steroids-heartbeat.md).
- New Todo D08A11: `dnhyper` shows its countdown in the original armor
  element instead of the D08A8 steroids box. Likely cause: `dnhyper` sets the
  running bit without the owned bit that the HUD predicates require.

## 2026-10-08 - D08A10 sound fix: the Shift click (Needs playtest)

- User on the first build: the timing was right but the sound was wrong;
  the sound wanted is the one played when Shift is pressed. Found it: sound `0x0001`, the
  walk/run toggle click, played through the non-positional call
  `0x8006bbd8(1)` (SPU sample `0x012F0`, pitch `0x228`-`0x22F`). The beat now
  makes that exact call; same sample and pitch as a real Shift press in levels
  0 and 6, rhythm unchanged. Suites pass. Executable
  `146e7ce5a9e5a762d64f3ccd9a878285ea05952d1b8065a0a28e3bc690ecdcca`.
  [Note 129](129-d08a10-steroids-heartbeat.md).

## 2026-10-08 - D08A10 steroids heartbeat (experimental, Needs playtest)

- **What:** in Modernized with portable steroids, a low heartbeat thump (the
  game's own sound `0x1012`, Duke's bank 1) plays at Duke while steroids run,
  225 bpm as Duke 3D's `DUKE_HARTBEAT` (reference video: 268 ms between beats).
  Stops with the effect, a damage cut skips ahead, death and level change end
  it. `DNTTK_STEROID_BEAT=off` silences it, `=<id>` tries another sound (the
  Shift-run footstep is `0x2000`). Console `sfx <id>` auditions any sound.
- **How:** `steroids_beat.inc`, one beat per 80 units of the steroids timer
  (300 units/s) from the existing authenticated player-update hook; the
  original sound call on a private stack. No new hooks or codegen change.
- **Evidence:** identical rhythm at 60 and 120 fps; pickup + R, savestate load,
  damage cuts, `level 6`, level 6 play, `original`/`off`; suites and Python 131
  pass. Executable
  `d0d1f09355d69f4ea3ff1a1a6ea7737bf261f512d83443b3d0f3edf20c861acf`.
  [Note 129](129-d08a10-steroids-heartbeat.md). Previews:
  `recomp/analysis/d08a10-beat/preview/` (local).
- **Not yet verified:** the user's ear (keep, change sound, or revert); the
  rhythm steps 250/250/300 ms in 20 Hz scenes; death while running.

## 2026-10-08 - D08A9 accepted; D08A10 queued (experimental)

- User accepted. Executable
  `c4feb970850e28eeaeaecad473926da3056f94057e80de881511230b738a46f6` is the
  regression baseline. [Note 128](128-d08a9-pickup-selection.md).
- New Todo D08A10 (experimental, may be reverted): while steroids run, a
  heartbeat-like sound at 226 bpm as in Duke 3D, using a game sound (an
  existing heartbeat if any, else Duke's Shift-run sound). Reference video
  `research/screencaps/Video_2026-10-07_23-59-03.mp4`.

## 2026-10-07 - D08A9 picked-up gadget becomes the selection (Needs playtest)

- **What:** in Modernized, picking up a jetpack, Bio Mask, goggles, medkit or
  steroids (or topping one up) makes it the `[ / ]` selection and the HUD box
  at once, as in Duke 3D; Enter / U then use it. Keys, mission items, full
  gadgets left on the ground and `dninventory` leave the selection alone.
- **How:** `pickup_select.inc` compares items 1-5 around the original pickup
  dispatcher (`0x80081a48` entry, `0x8001ca4c` ra `0x8007fe78`; existing
  hooks) and selects through the guest menu ID `0x800c3f94`. Waits while a
  gadget is mid-activation. No new hooks or codegen change.
- **Evidence:** private Xvfb runs in levels 0 (60 fps) and 6 (120 fps), new
  native D08A9 group, suites and Python 131 pass. Executable
  `c4feb970850e28eeaeaecad473926da3056f94057e80de881511230b738a46f6`.
  [Note 128](128-d08a9-pickup-selection.md).
- **Not yet verified:** natural (non-spawned) pickups, death/Continue, the
  user's feel.

## 2026-10-07 - D08A8 accepted; D08A9 queued

- User accepted, noting the row shift when switching and on steroids. Executable
  `e9e0cfa7aeec88ace33f794b4a831ebc0b536b09bd4dce54df6e52e85865ffc8` is the regression baseline.
  [Note 127](127-d08a4-portable-steroids.md).
- New Todo D08A9: when Duke picks up a gadget (jetpack, Bio Mask, goggles,
  medkit, steroids), it becomes the `[ / ]` selection and the HUD box, as in
  Duke 3D. Mission items and keys leave the selection alone.

## 2026-10-07 - D08A8 steroids countdown in the steroids box (Needs playtest)

- **What:** in Modernized (`steroids` `portable`), running steroids count down
  in their own HUD box with the pill icon, lit: in the item slot while selected
  (they now stay selected after R, so the box counts down in place), otherwise
  one box row above (above an unselected jetpack that is on). The armor element
  on the left shows only armor, and stays hidden with no armor.
- **How:** status bar element 2 shows steroids whenever `+0x364` bit 1 is on.
  For the status bar draw only, bit 1 is off; it comes back at the first hook
  after the status bar returns (`0x8001fc44`, or new lightweight hook
  `0x8002E850`; one regenerated line, savestates still load).
- **Evidence:** private Xvfb runs (GL/Software, 4:3/16:9, 60/120 fps), Vanilla
  unchanged; native suites and Python 131 pass. Executable
  `e9e0cfa7aeec88ace33f794b4a831ebc0b536b09bd4dce54df6e52e85865ffc8`. [Note 127](127-d08a4-portable-steroids.md).
- **Accepted** (see the entry above).

## 2026-10-07 - D08A4 accepted; D08A8 queued

- User accepted: mechanically the steroids work; pick them up and press R
  to run. Executable
  `f91c4ec92e7494dd8854b98b0e2332fc17f9c1f8280e7b85798e1b4c9ea10bd5` is the
  regression baseline. [Note 127](127-d08a4-portable-steroids.md).
- New Todo D08A8: the running countdown uses the original armor element and
  icon; show it in the steroids box with the pill icon instead (reference
  `research/screencaps/ttk-roids.png`).

## 2026-10-07 - D08A4 built: portable steroids, EDuke32 style (Needs playtest)

- **What:** in Modernized (`steroids` `portable`, the default), picking up
  steroids keeps them: STEROIDS shows as before, and they appear in the `[ / ]`
  switcher after the medkit and in the HUD item box with the user's own
  pill-bottle icon. **R**, or Enter/U with steroids selected, takes them
  (`USED STEROIDS`, the pickup sound, the original effect). One at a time: more
  steroids stay on the ground while one is held; a pickup while they run
  refreshes them, as in the original. `original` and Vanilla keep the original
  rule. `run.py --steroids portable|original`, `--settings` S (profile schema 29).
- **How:** the original still has a held steroids item (item 4, `+0x364` bit 0
  with its amount `+0x366`); only its pickup case `0x800827e8` runs it at once.
  The pickup is turned into a held item at the pickup tail's own sound call (new
  entry hook `0x8006B73C`, one regenerated line; savestates still load). A first
  design with a count in spare flag bits was replaced after a write trace showed
  the level-end snapshot `0x80083348`, which the card save writes, keeps only
  bit 0.
- **Evidence:** private copies of the user's cards and savestates, levels 0 and
  6: pickup held, second pickup left, R runs it, refresh while running;
  savestate reload, level completion with the stats-screen card save, loading
  that save, and death with Continue keep it; `original` and Vanilla unchanged;
  suites pass. Executable
  `f91c4ec92e7494dd8854b98b0e2332fc17f9c1f8280e7b85798e1b4c9ea10bd5`.
  [Note 127](127-d08a4-portable-steroids.md). Next: the user's playtest.

## 2026-10-07 - D08V1 accepted

- User accepted: replaying that area felt comfortable throughout. Their playtest log `session-20261007-202257.log` shows
  two chain top exits (196) with no identity failure.
  Executable `cf00c0826e85cea9d555ebca0bec650d17837ffd9e7b5dad3cdf1522068a4e43`
  is the regression baseline. [Note 126](126-d08v1-control-loss.md).

## 2026-10-07 - D08V1 built: Modernized controls never lost to a chain exit (Needs playtest)

- **What:** climbing a chain or pole out at the top (the original exit 196,
  which the user reached after a mid-air catch) no longer switches Modernized
  controls off for the rest of the session. If the game's code check ever fails
  for real, the screen says `MODERN CONTROLS PAUSED - MOUSE TURNS, WASD MOVES`,
  the mouse turns Duke and WASD move him, and Modernized returns when the check
  passes. Vanilla unchanged.
- **Cause:** the original pole/hang side probe `0x800439e4` toggles bit 0x40 of
  the flag-table entry of Duke's current animation. A code guard covered that
  table, so the game's own write (`0x61 -> 0x21` on entry 196) read as tampered
  code. The fallback had no way to turn.
- **Fix:** the table is now a masked state guard (bit 0x40 on all 280 entries,
  and entry 265's low half for `BONUS.OVR`), with every other bit still
  authenticated. New `guard_writer_audit.py` (static, delay-slot aware, and live
  via `--port`) found no other reachable writer into any guard set.
- **Evidence:** private copy of UI slot 3. The baseline reproduced the lockout
  on the first top exit. Fixed: top exit, catch jumps, a missed jump and fall
  keep the lease; the live audit is clean; a forced loss turns with the mouse,
  moves and recovers; Vanilla host idle; suites pass. Executable
  `cf00c0826e85cea9d555ebca0bec650d17837ffd9e7b5dad3cdf1522068a4e43`.
  [Note 126](126-d08v1-control-loss.md). Next: the user's playtest.

## 2026-10-07 - D08J5 accepted; D08V1 queued

- User accepted (working).
  Executable `3c0ca76e96fd7577a3875b8e7dce1d0c31fbeb0af27ff9591eddde7abd11d6be`
  is the regression baseline. [Note 125](125-d08j5-chain-descent.md).
- New job D08V1: after a missed jump that caught the chain in the air, the
  code guard on the upper-body animation flag table (`0x800c2a8c`) tripped on
  entry 196 (the original cleared bit 0x40 at run time) and Modernized
  controls stayed off for the rest of the session. Log copied to
  `recomp/analysis/control-loss-20261007/`. Modern controls must never be lost
  this way.

## 2026-10-07 - D08J5 built: climb down chains and poles (Needs playtest)

- **What:** in Modernized, at the top of a chain or pole press **E**
  (`E TO CLIMB DOWN` shows): Duke grabs it, swings round to the far side and
  hangs facing the platform. **S** climbs all the way down and steps off at the
  bottom; **W** climbs back up; **Ctrl** or **Space** lets go anywhere; S at an
  end with nothing below lets go. Vanilla unchanged.
- **Cause:** the original has no top mount for poles/chains and the jump from
  the slot-3 platform overshoots. Its down probe also accepts a floor above
  Duke, so on the platform side near the top Down climbed him back out
  (original, Vanilla too); a new codegen hook `0x8003964C` stops that in
  Modernized (regenerated one line; savestates still load).
- **Evidence:** private copy of UI slot 3: mount, full descent and step-off in
  third and first person, W exit, Ctrl/Space, A/D, platform-side descent;
  Vanilla and the slot-5 ladder regression unchanged; suites pass. Executable
  `3c0ca76e96fd7577a3875b8e7dce1d0c31fbeb0af27ff9591eddde7abd11d6be`.
  [Note 125](125-d08j5-chain-descent.md). Next: the user's playtest.

## 2026-10-07 - D08J3 accepted; D08J5 queued

- User accepted.
  Executable
  `5a405e4fdb659cffaf8beb8ff9241a23c7157cf888b18ec57b9b1eb130c7b520` is the regression baseline.
  [Note 124](124-d08j3-climb-camera.md).
- Backlog: D08J5, climbing down chains (UI slot 3, re-saved with a chain in
  front of Duke).

## 2026-10-07 - D08J3 follow-up: climbs center the view (Needs playtest)

- User confirmed it working and asked that climbs center the view whatever
  the over-the-shoulder setting. Built: the shoulder offset eases to center
  during ladder/pole/chain climbs and back afterwards; the saved preference is
  unchanged. Chain run and suites pass. Executable
  `5a405e4fdb659cffaf8beb8ff9241a23c7157cf888b18ec57b9b1eb130c7b520`. [Note 124](124-d08j3-climb-camera.md).

## 2026-10-07 - D08J3 built: free camera on ladders, poles and chains (Needs playtest)

- **What:** in Modernized, the mouse camera stays free while Duke climbs
  ladders, poles, chains and climbing walls (orbit, look up/down, Alt+wheel,
  V recenter). On poles and chains A/D go left/right on screen from any
  camera side. Vanilla unchanged.
- **Finding:** the climb keeps the normal camera; in mode 3 the original only
  swaps in a high look-down boom, and the host orbit lease stopped there.
- **Evidence:** private copies of UI slots 5 (ladder) and 3 (chain): full
  orbit while climbing, climbing unchanged, A/D screen-relative behind, front
  and side; ladder top/enemy/descent regression and Vanilla unchanged; suites
  pass. Executable `2c94f72ffcb081320298ae37b3dd5bf66dee5f1f7dd654ee705d493a6cd6e593`.
  [Note 124](124-d08j3-climb-camera.md). Next: the user's usability playtest.

## 2026-10-07 - D08J4 accepted

- User accepted. Executable
  `0385fbf271054ac23474f18b719ecfefee113db2042ed15a32d476a914fd01fa` is the regression baseline. [Note 123](123-d08j4-ceiling-hang.md).

## 2026-10-07 - D08J4 built: climbable ceilings (Needs playtest)

- **What:** in Modernized, hanging from a climbable ceiling (monkey bars),
  WASD move Duke relative to the camera like walking and he no longer lets go
  in mid-travel; at an end he keeps hanging. Ctrl or Space lets go. Vanilla
  unchanged.
- **Cause:** the falls were ours: the D08X object-hang release let go after W
  had been held about 40 updates (and on S). The tank steering is original
  (mode 7: Up/Down along the facing, Left/Right turn).
- **Evidence:** private copy of UI slot 3: camera-relative travel in all
  directions, no drops, ends hold, Ctrl/Space let go; suites pass. Executable
  `0385fbf271054ac23474f18b719ecfefee113db2042ed15a32d476a914fd01fa`.
  [Note 123](123-d08j4-ceiling-hang.md). Next: the user's playtest, including
  whether the red-carpet ledge can be reached.

## 2026-10-07 - D08J2 accepted; D08J4 queued

- User accepted. Executable
  `129a64f2df3f5395f2d3485a310a03d74c85f9b1086c7dab37fee59277c7968b` is the regression
  baseline. [Note 122](122-d08j2-pole-chain-sidestep.md).
- Backlog: D08J4, ceiling monkey-bar climbing drops Duke at the wrong points
  (UI slot 3, re-saved at the top of the chain).

## 2026-10-07 - D08J2 built: pole and chain A/D direction (Needs playtest)

- **What:** in Modernized, while Duke hangs on a pole or chain, A takes him
  round it to the left and D to the right on screen. Vanilla unchanged.
- **Cause:** original. Left/Right on the hang-climb (192..195) reach the
  sidestep `0x800439e4`; D-pad Left carries Duke to his own right, then
  `0x80043c08` turns him to face the object. A was D-pad Left.
- **Evidence:** private copy of UI slot 3 (the chain): A/D in third person and
  the first-person profile, W/S climbing; Vanilla D-pad unchanged; suites pass.
  Executable `129a64f2df3f5395f2d3485a310a03d74c85f9b1086c7dab37fee59277c7968b`.
  [Note 122](122-d08j2-pole-chain-sidestep.md).

## 2026-10-07 - D08U2 accepted

- User accepted. Executable
  `e8eebb809c3d5a4b29779f11f0c9db55efcd846dc5c71b39d5a59d43158eb08e` is the
  regression baseline. [Note 121](121-d08u2-ladder-top-enemy.md).

## 2026-10-07 - D08U2 built: climb off a ladder past an enemy (Needs playtest)

- **What:** in Modernized, an enemy (or other character) standing near a
  ladder top no longer keeps Duke on the top rung: holding W, he climbs off
  with the original exit and stops short of the enemy. Walls and other
  objects still block; the enemy is not pushed (user: optional). Vanilla
  unchanged.
- **Cause:** original. The exit test `0x8007d240` refuses when its forward
  probe `0x8007cde8` meets any cell object, characters included.
- **Evidence:** private copies of UI slots 5 and 12: slot 5 in both views,
  the second alley ladder with an enemy respawned on its landing, D08U/D08U1
  mounts and descents unchanged; suites pass. Executable
  `e8eebb809c3d5a4b29779f11f0c9db55efcd846dc5c71b39d5a59d43158eb08e`.
  [Note 121](121-d08u2-ladder-top-enemy.md).

## 2026-10-07 - D08U2 queued

- Backlog: D08U2, an enemy standing at a ladder top stops Duke climbing off;
  Duke should push it back. Test location: the user's UI slot 5.

## 2026-10-07 - D08O3 accepted; D08J2 and D08J3 queued

- User accepted after a passed playtest.
  [Note 120](120-d08o3-e-in-water.md).
- Backlog: D08J2 (poles and chains: A turns right, D turns left; make A
  left and D right; chain test location: the user's UI slot 3) and D08J3 (free camera while climbing ladders, poles
  and chains; needs investigation and usability testing).

## 2026-10-07 - D08O3 built: E in water keeps the weapon (Needs playtest)

- **What:** E while swimming still stows the weapon (needed to climb out at
  a ledge), but without a climb-out Duke draws it again automatically,
  without stopping his swimming. Land E and Vanilla unchanged.
- **Evidence:** private level 6 lab: walls, ledge, underwater, 11 swimming
  runs; regressions and suites pass. [Note 120](120-d08o3-e-in-water.md).

## 2026-10-07 - D08O2A accepted

- User accepted: solid and fully
  playable. Known minor issue: one final shot at the end of a burst can
  fire with the weapon pointing down (seen in the user's capture).

## 2026-10-07 - D08O2A built: natural swim-fire pose v2 (Needs playtest)

- **What:** in Modernized, swimming underwater while firing now raises only
  Duke's arms and weapon toward the crosshair; the chest, head and legs keep
  the swim stroke (v1 stood the whole upper body up). Vanilla unchanged.
- **How:** new hook on the matrix composition `0x800b42ec` re-orients the
  two shoulders to their floating-fire pose relative to the view, at either
  model build; no aim bit or other game memory is written.
- **Evidence:** private level 6 lab, six weapons x four directions, 120 fps:
  gun hand near the floating-fire value, chest unchanged from plain
  swimming; floating, surface, ground and Vanilla unchanged; suites pass.
  [Note 119](119-d08o2a-natural-swim-fire-pose.md).

## 2026-10-07 - D08O2 accepted (v1); D08O2A queued

- User accepted it as a first version. The more natural pose (torso
  stays in the stroke, arms raised to fire, head looking up) is Todo D08O2A.
  [Note 118](118-d08o2-swim-weapon-forward.md).

## 2026-10-07 - D08O2 built: weapon forward while swimming and firing (Needs playtest)

- **What:** in Modernized, swimming underwater while firing turns Duke's
  upper body and weapon toward the crosshair, as when he fires floating still;
  the legs keep the stroke. Vanilla unchanged.
- **How:** new hook `0x800411b8` sets the original aim bit `0x100` for Duke's
  model build only (cleared at the neck's aim call), so the original arm-aim
  builder runs during the stroke and the D07A hook gives it the view.
- **Evidence:** private level 6 lab, six weapons x four directions, gun hand
  along the view equals the floating-fire pose; 60 and 120 fps; Vanilla,
  ground and surface unchanged; suites pass.
  [Note 118](118-d08o2-swim-weapon-forward.md).

## 2026-10-07 - D23E and D24A accepted

- User accepted D23E and D24A as working significantly
  better. D23E (busy-scene stutter,
  [note 104](104-d23e-busy-scene-stutter.md)) and D24A (open assets,
  [note 112](112-d24a-open-assets.md)) are Accepted. No code changed.

## 2026-10-07 - D08A7 accepted: custom medkit gadget icon

- User accepted (Done). The medkit shows the user's sprite
  in the switcher and the HUD box; health keeps the cross.
  [Note 116](116-d08a7-medkit-icon.md).

## 2026-10-07 - D08A7 built: custom medkit gadget icon (Needs playtest)

- **What:** in Modernized the medkit's inventory picture is the user's own
  sprite, full color in the `[` / `]` strip and 15 colors in the D08A6 HUD
  box. The health box keeps the cross. Vanilla unchanged.
- **How:** the strip pack takes item 5 from `assets/ui/items/gadget-medkit.png`;
  the HUD box draws a medkit record whose 4bpp cell and palette sit in rows the
  disc's HUD sheet leaves empty (cell 960,205, palette 1008,206), loaded by a
  GP0 `A0` packet in the HUD ordering table each frame the box is drawn.
- **Evidence:** live VRAM survey (band empty in intro, title, pause, Select,
  six levels; the game fills x 960-991 from row 223 at run time), GL 4:3 /
  16:9, Software 4:3, 120 fps with savestate reload, Vanilla no upload.
  [Note 116](116-d08a7-medkit-icon.md).

## 2026-10-07 - D08A6 accepted: selected gadget on the HUD

- User accepted (Done). The gadget picked with `[` / `]` always has
  its original-style box over ammo, lit when on, dim when off; it follows the
  selection at every frame rate. [Note 115](115-d08a6-selected-gadget-hud.md).

## 2026-10-07 - D08A6 playtest fix (Needs playtest)

- User saw the medkit box stay after hovering the jetpack, with both shown.
  Cause: at 120 fps the D17 worker redraws replay the status bar on a copy of
  guest memory, where the host selection was stale. The box now reads the
  original menu ID `0x800c3f94`, kept equal to the selection.
- `[` / `]` now hover in every gameplay state (flight, swimming, firing); the
  selected jetpack lights in place without sliding out of the ammo box.
- Verified from a copy of the user's savestate with the user's settings,
  three runs. [Note 115](115-d08a6-selected-gadget-hud.md).

## 2026-10-07 - D08A6 built: selected gadget on the HUD (Needs playtest)

- **What:** in Modernized the gadget chosen with `[` / `]` (the one Enter / U
  uses) always has a box at the original item slot over ammo: the HUD's own
  box, icon and red digits with its charge. Lit when on, dim digits when off,
  medkit (health cross) always lit. An unselected jetpack that is on moves
  one row up; Bio Mask / goggles keep their original place left of ammo.
- **How:** the status bar's own calls, from its entry hook after the D14 shift
  (`src/ttk/gadget_hud.inc`); dim digits are the original glyph packets at
  color 0x31. The whole HUD layout is now saved and restored each draw.
- **Evidence:** private Xvfb runs: every selection, cycling, N / J / Enter,
  stacking, savestate load, level change, GL 4:3 / 16:9, Software 4:3, Vanilla
  unchanged; native tests and Python 120 OK.
- **Open:** user look confirmation; death / Continue and resize not run;
  Software 16:9 cuts the right HUD with or without this job (existing).
  [Note 115](115-d08a6-selected-gadget-hud.md).







## 2026-10-07 - D08A5 accepted: mission inventory on , / .

- User revision after the first try: mission items are their own **mission
  inventory** on `,` / `.` (previous / next, the < > keys), in the switcher's
  place with the item card at the top. `[` / `]` show gadgets only. Enter / U
  while it is open just close it, so an instinctive Enter no longer toggles
  the jetpack. The `\` binding is gone.
- Original strafe (Comma/Period, PS L1/R1) is unbound by default; profile
  schema 28 moves the keys and drops schema 27's `\` action.
- Verified in native tests, Python 120 OK and a private Xvfb run (browse,
  wrap, Enter swallow, `[` back to gadgets). User accepted (Done).
  Open for later: controller input for both inventories.
  [Note 114](114-d08a5-mission-tracking.md).

## 2026-10-07 - D08A5 built: mission item tracking (Needs playtest)

- **What:** design E is in the game (Modernized only). `[` / `]` show a mission
  row under the gadgets in every level with mission items; `\` browses it and
  shows the item card at the top (FOUND / NOT FOUND YET), clearing 2.5 s after
  the last press. The gadget frame is the tile0020 orange swap.
- **Playtest fixes:** `\` now works on UK keyboards (the key left of Z, SDL
  `NONUSBACKSLASH`); mission and gadget frame borders are even (pixel-center
  stretch) and the panel outline has margin below it.
- **Profiles:** schema 27 adds the `\` binding to saved profiles (custom
  bindings kept); older launchers refuse the migrated file.
- **Data:** the original Select inventory's own list (name function
  `0x80087d4c`, flag `player+0x354+4*i` bit 0). Crystals are items 11-13 and
  level 6's skeleton keys items 7-8, not the ticket's guesses.
- **Evidence:** native and Python suites pass; private Xvfb runs show the row,
  card, timeout, a live jewel pickup (1/5), level travel and no row in level 8;
  Vanilla unchanged. `ttk-controls-test` fails on stale fixtures with or
  without the change.
- **Open:** user look confirmation in play; controller D-pad focus is not
  implemented (no controller path opens the switcher); the block sits about
  26 px higher than the mockup. [Note 114](114-d08a5-mission-tracking.md).

## 2026-10-07 - Mission item icons in; tracking design E locked; D08A5 queued

- **Icons:** the user's original 16x16 icons are tracked in
  `recomp/assets/ui/items/`, with `items.json` mapping all 15 mission items
  and steroids to a file, the game's object types and levels:
  - one keycard drawing serves all seven key-slot items;
  - Scrap of Paper also serves Torn Paper (user-confirmed);
  - every other item has its own drawing.
  `test_ui_art.py` checks coverage and format.
- **Keycards:** every key-slot key (types 153/154, named per level) is the same
  flat keycard object in the game, including medieval level 7. A pig carries
  and drops it there. Checked in RAM.
- **Tracking design:** the user compared four mockups (A panel, B HUD tracker,
  C pickup card, D switcher row) in the research page and iterated a fifth,
  **E**, which is locked: the mission row under the `]` switcher, `\`
  browsing, and a card at the top. Exact spec in **D08A5** on the board.
- **Next session: build D08A5.** Start from the board entry. The working
  mockup code (layout, palette swaps, card) is `drawE()` and `swapped()` in
  `recomp/analysis/d24a-fonts/picker.template.html` (local).
  - Switcher code: `src/ttk/inventory_hud.cpp`; packs via
    `tools/local/build_ttk_inv_icons.py`.
  - Item names and found state: the player's mission flags (`+876`..`+916`,
    see the job). Level crystals (items 11-13) are confirmed by D26F
    ([note 117](117-d26f-crystals.md)): taken from holders, not walk-over
    pickups; `spawn 761` (generic crystal) sets item 14 instead. D26F (accepted)
    adds `spawn 1761/2761/3761`: the real crystals as custom
    walk-over pickups (recipe in note 117).

## 2026-10-06 - D24A, D24B, D26E: open assets, TTK fonts, savestate menu, debug spawn

User, end of session: accepted the progress and the research document.

- **D24A (Needs playtest: fresh-clone test).** No Duke Nukem 3D art or
  `research/` input remains:
  - TTK disc fonts (Big and Medium Italic, system 8x8) are built from the
    player's disc;
  - switcher digits are the CC0 3x5 Microfont;
  - the selection frame and crosshair are the user's original art;
  - HUD icons are built from the disc in every build;
  - messages and the console draw at half scale, in the "Console steel"
    palette with a navy shadow.
  The README credits PSXRecomp, Alexbeav's PS1 Recomps, recomp-ui and
  Microfont. Remaining: the fresh-clone test against the pushed commit.
  [Note 112](112-d24a-open-assets.md).
- **D24B (Accepted).** The F7 savestate menu uses the TTK fonts and disc art,
  with level names recorded per slot. [Note 113](113-d24b-savestate-menu.md).
- **D26E (Accepted).** The console has `spawn <item>` and `items`, now working
  from the real console and along the camera view; the half-sunk landing is
  the game's own drop. It also gained scrollback (512 lines, PgUp/PgDn/wheel),
  Up/Down command recall and `history` (D26C, accepted).
  [Note 111](111-d26e-debug-spawn.md).
- **Research page:** the local UI and font research page (fonts, palettes, UI
  sprites, BS stills, per-level mission items, design slots, savestate mockup)
  is `recomp/analysis/d24a-fonts/ttk-font-picker.html`. It is retail-derived
  and local only; `research/TTK-UI-and-Font-Research.html` links to it.
- **Next:** the user designs the open icons (15 mission items and keys, plus
  steroids) for the placeholders on that page.

## 2026-10-06 - D24A queued (public clone completeness)

A fresh-clone test of `main` built and played the same as the working copy,
but lacked the TTK inventory icons (disc-derived, not built by `build.py`),
the Duke message font and the green digits (Duke 3D art in `research/`). New
Todo D24A covers moving them into a proper build route. It notes that Duke 3D
art cannot be committed without a license, and lists the options (derive from
the TTK disc, an original font, or user-supplied files).

## 2026-10-06 - D08Q6 accepted

User accepted the Modern jetpack fix (the test passes and it plays
well): revision 5b, with height held, the original's speed,
flame and poses. Not committed.

## 2026-10-06 - D08Q6 revision 5b: original speed, flame and poses (Needs playtest)

Modern flight now moves at the original jetpack's top speed (about 10x the
5a cut) and shows the original flame (moving, climbing and hovering) and lean
poses. The original's flight inputs are fed again and their thrust is
canceled so the host still owns the velocity. Height hold, landing, J, fire,
switching and fuel are verified live; Classic and Vanilla are unchanged; all
suites pass. Next: the user's playtest. See
[note 109](109-d08q6-jetpack-altitude-hold.md).

## 2026-10-06 - D08Q6 revision 5: Modern flight model rewritten (Needs playtest)

Root cause found: the original root apply `8004ac08` throws away horizontal
motion whenever the vertical root is 0, so a precisely held height left WASD
dead unless Space or Ctrl was held. Modern flight was rebuilt from scratch.
The host owns the flight velocity: eased camera-relative WASD/arrows,
Space/Ctrl, height hold with the floor cap, and a +-1 vertical step while
moving. The original keeps collision, landing, cut-outs, firing and fuel
(drained at the original rate). Verified live with a copy of the user's
profile; all suites pass. Duke keeps the hover pose while moving. Next: the
user's playtest. See [note 109](109-d08q6-jetpack-altitude-hold.md).

## 2026-10-06 - D08Q6 revision 4: Right Shift dropped capture; idle creep (Needs playtest)

From the user's session log: pressing Right Shift sent the original Select,
which silently released Modernized capture mid-flight. The host stopped with
the hover lock on, so WASD barely moved until Space. Right Shift now counts as
Shift and never sends Select while captured (game-wide; on foot it runs like
Left Shift). The idle creep was a stalled horizontal coast, now stopped while
hovering. Both were reproduced and fixed live. Suites pass. See
[note 109](109-d08q6-jetpack-altitude-hold.md).

## 2026-10-06 - D08Q6 revision 3: Shift and arrow keys in flight (Needs playtest)

Shift no longer reaches the original hover toggle in Modern flight; that
toggle was dropping Duke 128 units against the new hover. The arrow keys now
fly like WASD; before, they sent raw D-pad input that the hover pin throttled.
`dnkroz` keeps the jetpack the whole time god mode is on. Live: arrows fly,
Shift has no effect on height, and the largest step is 7 units. Suites pass.
Next: the user's retest. See [note 109](109-d08q6-jetpack-altitude-hold.md).

## 2026-10-06 - `dnkroz` now gives the jetpack (D08Q4 follow-up)

`dnkroz` turning god mode on now also grants the jetpack (full fuel) when Duke
lacks one, at the user's request during the D08Q6 retest. Unlimited fuel for
an owned pack already worked. Cheats are still refused in mid-air. Verified
live and in the native suite. Not committed. See
[note 38](38-debug-cheats.md).

## 2026-10-06 - D08Q6 revision 2: smooth hover (Needs playtest)

The user found revision 1 jerky. Its hover twitched +17/-25 about every 6
updates, because phase 0 left one timestep of the steep part of the bob sine and
the error-driven slew echoed it. Revision 2 parks the bob at its flat peak and
slews the base gently. Hover is flat and stops settle over 3 updates, while the
altitude still holds. Suites pass. Next: the user's retest. See
[note 109](109-d08q6-jetpack-altitude-hold.md).

## 2026-10-06 - D08Q6 Modern jetpack altitude hold (Needs playtest)

Modern flight no longer creeps upward. The altitude captured when Space or
Ctrl ends is held through flight, turning, looking up/down and hovering.
Level flight steers back to it, hover pins to it with the original bob off, and
it is capped at the original floor approach height over higher ground. The lab
circuit ends within 9 units (before: about 460 units of climb in six legs).
Ctrl landing, J fall, firing, weapon switching, Classic and Vanilla are
unchanged. Suites pass. Next: the user's LEVEL01 playtest. Not committed. See
[note 109](109-d08q6-jetpack-altitude-hold.md).

## 2026-10-06 - D08Q5 accepted; D08Q6 queued

User accepted weapon switching in jetpack flight.
New Todo D08Q6: in Modern flight Duke's altitude creeps upward over long
circuits (LEVEL01 apartment/alley, `dnkroz`, much looking up); height should
stay fixed unless Space or Ctrl is used. Not committed.

## 2026-10-06 - D08Q5 weapon switching in jetpack flight (Needs playtest)

Number keys, the wheel, semicolon/apostrophe and X now switch weapons while
flying (Modern and Classic). The original mode-10 state already completes the
ground weapon request with the normal holster/draw; our shortcut layer had
stopped at the J check. Verified live with every weapon, firing after each
switch; swim rules, ground and Vanilla unchanged; suites pass. Dynamite's own
blast still knocks Duke out of flight (original). Next: the user's playtest.
Not committed. See [note 108](108-d08q5-jetpack-weapon-switch.md).

## 2026-10-06 - D08G3 and D08Q4 accepted; D08Q5 queued

User accepted `dnupgrade` and the Duke3D-style `dnkroz`. New Todo D08Q5:
weapon switching with number keys and the wheel while flying the jetpack.
Committed and pushed.

## 2026-10-06 - D08G3 `dnupgrade` and D08Q4 `dnkroz` (Needs playtest)

`dnupgrade` upgrades weapons 4/5/7/8/9/10 through the original upgrade bit and
the persistent mask `+0x85f` (which saves and pickups reapply), carrying ammo
to the Laser Gatling, Incendiary RPG and HiTemp Flamethrower records.
`dnkroz` now raises health to 100 (never lowering an Atomic Health surplus;
the original pickup already caps at 200) and keeps an owned jetpack full in
every scheme. Verified live in levels 6 and 12, Modern and Classic flight, a
savestate round trip and Vanilla, on private copies; suites pass. Next: the
user's playtest. Not committed. See
[note 38](38-debug-cheats.md).

## 2026-10-06 - D08O1 accepted; D08O2 queued

User accepted fire while swimming (mechanically it does what it is
meant to). Remaining issue, now Todo D08O2: the weapon points downwards while
Duke swims and fires; make it point forward. D08Q4 scope extended to Duke3D's
`dnkroz` (health to 100, unlimited jetpack, Atomic Health to 200). Committed
and pushed.

## 2026-10-06 - D08O1 fire while swimming (Needs playtest)

Underwater the original tests fire before the swim thrust, so holding fire
stopped Duke. Modernized now keeps him swimming while he fires (fire hidden
from the swim handler only, restored right after; new hooks `0x800455bc`,
`0x80055e80`, codegen hash unchanged). Swim shots use view aiming and the
crosshair; weapon keys work in water, limited to the weapons the original
allows there. Verified live in level 6 on private copies; Vanilla, ground and
jetpack firing unchanged; suites pass. Next: the user's playtest at their
location and a second level. Not committed. See
[note 107](107-d08o1-swim-fire.md).

## 2026-10-06 - Backlog: D08A4, D08S reopened, D08Q4, D08Z1, D11F; D08O1 started

User requests: D08A4 EDuke32-style portable steroids (stored item, R to use);
D08S reopened as the EDuke32 jetpack scheme (instant J on/off, midair, 61 s
of fuel); D08Q4 `dnkroz` gives unlimited jetpack fuel; D11F first person while
flying the jetpack; D08Z1 keep jump momentum when bumping a wall (Modernized
option for the future menu). All Todo. D08O1 (fire while swimming) selected
and In progress.

## 2026-10-06 - D23H accepted

User accepted after a play session with several saves. Not committed; no next
job selected.

## 2026-10-06 - D23H implemented (Needs playtest)

Cause measured: a shed was permanent at fixed/display rates (`late_pace` runs
only at Unlimited on the present timeline), and one-off hitches (saves 83-98 ms,
F7 menu) shed. New `replay_load_window()` (`src/ttk/frame_replay.cpp`), driven
by `overclock_lease()`: shed on two behind seconds in a row, step up after clean
seconds with decaying backoff. `[TTK pace]` log lines show every change and a
per-minute summary. Offscreen A/B and a 21-minute run hold 120. Next: the user
plays a long session with saves (the default settings) and checks the session
log's `[TTK pace]` lines. Not committed.

## 2026-10-06 - D29 added (progression items and objectives legibility)

From the user's Level 2 playthrough: the bank-vault papers can be collected
without noticing, cannot be inspected later, and nothing connects them to the
vault (the user needed a walkthrough). New Todo D29, research and design
first: how the papers, the code data and the vault check work internally,
what the game tracks and shows, whether original item data and Objectives
text can be read or updated (not by extending the inventory switcher; the
user will bring presentation options), a game-wide audit of similar opaque
progression, a lightweight information model, presentation options, objective
guidance without spoilers, and a smallest first build. Principle: remove
unnecessary obscurity without removing discovery. Not started.

## 2026-10-06 - D23H added (presents fall to about 60 over long play)

The user reports that after about 10 minutes of play on the D23F default, presents
fall from 120 to what looks like 60 and stay there. The session logs tie all 13
slowdown events to savestate saves and loads (about a second's stall). Likely
mechanism: D23E sheds presents to every 2nd refresh, and the step-up backoff
(`pace_backoff`) doubles and never decays, so after a few saves 120 needs minutes of
perfectly clean play to come back. Not reproduced or measured yet: presents/s
are not logged. Job written up with the evidence and a measure-first plan; to
continue next session. Nothing built or committed.

## 2026-10-05 - D23F accepted; fast timing is the Modernized default

User accepted D23F (responsiveness now matches a PC
game) and made it the default: profile schema 26,
`cpu_timing` fast by default (older saved accurate switches once). New Todo
jobs D23G (finish the fast path: dispatch, overlays, interpreter, observers,
redraws) and D17S (auto frame-rate default capped at 120). Documentation,
commit and push not yet authorized. No next job selected.

## 2026-10-05 - D23F fast CPU timing: Needs playtest

New Modernized setting `--cpu-timing fast` (default accurate; Vanilla always
accurate): a purpose-built timing model for the recompiled game code,
force-included into the generated shards, leased from gameplay. Generated C
and hashed headers untouched (savestates still load). At 150%/120 Hz slots
1, 9, 10 keep 120 presents/s (accurate: about 40) with no shedding or pauses;
the emulation thread drops by about 40% at 100%. Candidate
`e0737a9f712aa5622d1b057ee5071e12c33cc9a18de8e6d40ee8eee31083f966`,
[note 105](105-d23f-fast-timing.md). The Vanilla route diverges from its old
captures with or without D23F (cause not established). Nothing committed.
Next: the user plays with `--cpu-timing fast --cpu-overclock 150` at 120 Hz
and decides whether fast becomes the default.

## 2026-10-05 - D23F added: faster timing model (big Todo)

The user prefers 100% CPU for now. At 150% and 120 Hz one emulation thread
cannot run the faster game and 120 redraws per second, so presents drop even
in light scenes (slot 1 75/s, slot 9 54/s); still images are identical. New
big Todo D23F: observers off in player sessions, then a design study of a
Disruptor-style fast timing model (cycle model is about 34% of the thread).
D23E stays Needs playtest at 100%. User authorized commit and push.

## 2026-10-05 - D23E western-town stutter: Needs playtest

Slots 9 and 10 are in the western town. At the player's `cpu_overclock 100`
the 16:9 view overloads the emulated CPU (game frames 4 fields with 5-6 steps;
Vanilla 4:3 slot 9 is a steady 3). At 120 Hz the default 150% could not hold:
redraws took 19% of the emulation thread, emulation fell behind and the
safety net paused the overclock 5 s at a time. Now the redraws shed load
first (presents every 2nd/3rd refresh) and the overclock stays. 150%/120 Hz:
slot 9 about 93% of frames at 2-3 fields (was about 30%), slot 10 98% at 3.
Candidate `18fc1c6e63f182217c9b2c6b6aaf8d21fa224394d46fdbcd906afad5bf8fd19e`,
[note 104](104-d23e-busy-scene-stutter.md). Nothing committed. Next: the user
plays slots 9/10 at `--cpu-overclock 150` and judges turning and audio.

## 2026-10-05 - D23E added (enemy-area stutter)

New Todo D23E: stutter while walking left/right looking down at enemies in UI
slot 9, and walking the strip in UI slot 10 with `dnkroz`. Savestate hashes
are recorded in the job. Profile first; check overlap with D23C, D23D and
D17H. Not started. No next job selected.

## 2026-10-05 - D11D and D12B accepted; closeout

User accepted both jobs and authorized documentation, commit and
push. First-person joints are found by part through the model's table, so
the cowboy levels (1, 2, 3, 27) get the right eye height, head hide and kick
leg. Regression baseline
`0694b59dde72db57a536cdc3df4a20eff0866fdd0ca30dcad1da7d0f9ccfca4b`.
No next job selected.

## 2026-10-05 - D11D and D12B: first-person joints found by part, Needs playtest

The cowboy costume (levels 1, 2, 3, 27) orders Duke's joints differently: the
neck is joint 15 there, not 9, and the right leg is joints 5-8, not 14-17. The
eye, head hide, weapon torso, arm hiding and kick leg now find joints through
the model's own part table (`desc+0x24`). The neck sits 691-705 above the toes
in all 21 levels, and the cowboy kick shows the jeans and brown boot.
Medieval, Roman and the first map are unchanged. Candidate
`0694b59dde72db57a536cdc3df4a20eff0866fdd0ca30dcad1da7d0f9ccfca4b`.
Nothing committed. Next: the user checks slot 8 (dancer height) and the kick
in a cowboy level. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-05 - D08U1 accepted; D08T2/D22C accepted; closeout

User accepted. Accepted today: D22C (F10
recapture opts back in to automatic capture), D08T2 (object type range 1062:
Duke-symbol blocks push with RMB; hints on every contact) and D08U1 (slot-12
ladder: last-rung stop and let-go, mount blend finished after dropped frames).
Regression baseline
`4f76da406a12958fe50e4751c7a99832b90a9f562710326060e2d1a66a732c83`.
New Todo: D08T3 (free manual push/pull, suggested next), D08O1 (fire while
swimming); D17R gained the UI slot 2 medieval sky report. No next job
selected.

## 2026-10-05 - D08U1 cause found: mount blend cut short by dropped frames

The user's `[TTK ladder]` log showed the mount ending at y -9114 (offscreen
always -8901), and Duke frozen there while S looped the step poses. With
dropped frames the original 156 transfer ends before the host's 12-update
blend, leaving Duke above the climbing line. Reproduced with a longer
diagnostic blend (stuck at -9115 with the old code); the host now finishes
the blend while Duke rests on the ladder. Candidate
`4f76da406a12958fe50e4751c7a99832b90a9f562710326060e2d1a66a732c83`.
Nothing committed. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-05 - D08U1 not reproduced; robustness fixes and ladder log line

User: slot-12 ladder still glitches on S. Their log shows Duke never reached
the bottom (only 186-189 near the top, three retries). Not reproduced with a
private copy of their profile (first person, 120 fps) for held/tapped S, E
held, E taps or mouse look. Fixed: E-held swing at the bottom, rest-pose
latch, E's Cross blocking the let-go. New `[TTK ladder]` session-log line per
ladder pose change. Candidate
`071487b1f35bcbfd9bf4734c69fd06926fb1b1c11283c2c29dce80156428784a`.
Next: the user retries and describes the glitch; read their newest
`recomp/build-local/logs/session-*.log`.

## 2026-10-05 - D08T2 accepted; D08U1 slot-12 ladder bottom fixed, Needs playtest

User accepted D08T2 (type range, hints) except the slot-12 ladder (Duke
glitched there). Cause: the ladder's last rung is ~990 above the floor, so the
original swings off sideways (156 -> 211) into a bottom-rung hang (207). Now
the player update asks the original's own probe `0x8007ded0`; at an open
bottom the descent flag is cleared so the original stops on the last rung,
and S lets go with the original Square (clean fall and landing). Hold or tap
S both work in third and first person; W climbs back; the sewer ladder keeps
its 185 step-off. Candidate
`cf90d94246907355d3b81c8d2734715069e48edb23df8f8009ce895d029461da`.
Nothing committed. Next suggested: D08T3 (free push/pull).
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-05 - D08T2 retest fixes; D08T3 added

User retest: hints never reappeared (D08T1 capped them per session; now every
fresh touch/grab/ladder top, at most every ~5 s); slot-12 ladder S glitch
(the ladder ends above the floor and the original hangs from its bottom rung;
S now lets go with the original Square and Duke drops to the floor). New Todo
D08T3: free manual push/pull while holding Grab, suggested as the next job.
D08T2 and D08U1 Needs playtest. Candidate
`fa28448d26694572d1c58d4ab2498c8da8329261200e3fc19c24f186418d774e`.
Nothing committed. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-05 - D08T2 Needs playtest (also fixes D08U1)

The medieval Duke-symbol block (UI slot 1) is object type 924; the shared
object type lookup in `push.inc` refused types `>= 512`, but the original has
1062. Fixed from the original allocation (`0x7428 / 28`). RMB now grabs and
pushes it in third and first person; the D08U1 slot-12 ladder (type 639) now
mounts with E and descends; dumpster and Vanilla unchanged; native tests pass.
114 more climbable types now reach the D08X mantle too. Candidate
`06c1f8b10fde4f6249f1e692d39de6b6abb83a2086c19cc0a9cfab5e391b8b55`.
Nothing committed. [Note 103](103-d08t2-object-type-range.md).
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-05 - D22C accepted; D08T2 in progress; D08O1 added

User accepted. D22C is Accepted; candidate
`f9d4a09a8a6c946f5717d4ca6eb20164f99bf7757bd88504e672ca60fd646c8b` is the new
regression baseline. D08T2 selected (UI slot 1, file 00, medieval
Duke-symbol block). New Todo D08O1: fire weapons while swimming (UI slot 2,
file 01), modeled on the D08Q3 jetpack work. D17R gained the UI slot 2
medieval sky report (strange behavior of the sky directly ahead).

## 2026-10-05 - D22C control mode persists through level select, Needs playtest

Reproduced with real keys: after an F10 release and F10 recapture, every
later `level N` (11 and 12 tested) arrived with the mouse free, which looks
like Legacy controls until F10. F10 that captures now opts back in to
automatic capture (`recomp/src/ttk/pc_input.cpp`); an F10 release still opts
out. Not specific to Level 11. Native input/controls/aim/near tests pass.
Candidate `f9d4a09a8a6c946f5717d4ca6eb20164f99bf7757bd88504e672ca60fd646c8b`.
Nothing committed. Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-05 - D22B accepted; game-wide playtest backlog

User accepted. D22B is Accepted; executable
`5b486ce0ba6ad569d03f0246a8a82edc81631c0c350a50f5eb3153e42c394017` is the new
regression baseline (the candidate entry below is historical). The user's
`level N` playtest passed: first-person height and costume-aware kick in the
medieval and Roman/HOG HEAVEN eras, Level 9 armed rolls, general playability.
New Todo jobs, none started: D23C (medieval moat/Necro slowdown, profile
later), D23D (Level 9 strip-club-area slowdown, low priority), D08U1 (player
slot 12 ladder, E cannot descend; file 11 SHA-256 `1608ee9c...`), D08T2
(Duke-symbol pushable blocks, modern RMB grab game-wide), D22C (Level 11
started in Legacy controls), D26B (console leaves first person), D26C (console
history), D26D (authoritative level-select numbering; level numbers in these
reports are console indices until D26D). D17R now also reproduces in HOG
HEAVEN. Documentation only. No next job selected.

## 2026-10-04 - D22B every level candidate, Needs playtest

Modernized controls and the selected first- or third-person view now work in
all 21 levels `levels` lists. The lease authenticates each level by a body
derived from the owned disc (`recomp/tools/local/level_overlay_guards.py`,
`--check` keeps `control_guards.inc` honest). Dodge rolls and steep-slope
slides keep the mouse camera and view; the original's own back-steps and
strafes are taken over by the lease; unowned jumps keep the camera in third
person too; landing poses 94/95/106 keep it. Statistics screen, savestates,
pause and level select return Modernized control by themselves. Offscreen:
zero identity refusals in every level; LEVEL00 slots and Vanilla unchanged.
Not covered: first person while swimming (new D11E), real death/Continue and
natural level exits outside LEVEL00; occasional jump camera gaps seen in two
runs are unexplained. Candidate
`5b486ce0ba6ad569d03f0246a8a82edc81631c0c350a50f5eb3153e42c394017`; codegen
hash unchanged, savestates load. Nothing committed. See
[note 102](102-d22b-every-level.md).
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-04 - D26A accepted; next D22B

User accepted. D26A is Accepted; executable
`58f4fb3532f384edb74291b398b992c066364912a40edd07cfe04f3560804851` is the new
regression baseline. The candidate entry below is historical. **Next: D22B,
Todo - next** (not started): Modernized controls and first person in every
level. Today only LEVEL00 and LEVEL01 authenticate; the other 19 selectable
levels fall back to original controls and third person. Use `levels` /
`level N` to reach them. The user authorized documentation, commit and push.

## 2026-10-04 - D26A debug level select candidate

Backtick console: `levels` lists the 21 levels the original title-screen
level-select cheat offers, with the game's own names (0 TIME TO KILL, 1-3, 5-12,
21-26 challenge stages, 27-29 bosses). `level N` ends the current level with the
pause menu's restart code and loads level N through the original mode 1 init.
The level index changes only inside that init; changing it earlier crashed Old
West pairs. Offscreen: all 21 levels load in one session with their own
overlay; savestates, Vanilla and the pause/title refusals work. Modernized
controls stay limited to LEVEL00/LEVEL01 (D22B). Candidate
`58f4fb3532f384edb74291b398b992c066364912a40edd07cfe04f3560804851`; codegen hash
unchanged. **Needs playtest:** in a game, backtick, `levels`, `level 2`,
savestate there. Nothing committed. See
[note 101](101-d26a-level-select.md).
Launch: `python3 recomp/tools/local/run.py`.

## 2026-10-04 - D22A accepted; new Level 2 jobs

User playtest confirmed and accepted D22A as working. The portal into
LEVEL01 (the user's Level 2) works and the level is completely playable with
Modernized controls. D22A is Accepted; executable
`9c9e2c3f3b07ddb2ad0dd9fea48b7adcf000037b03f2cd75295dfea7f95b34c0` is the new
regression baseline. The candidate entry below is historical. See
[note 100](100-d22a-portal-level-identity.md).

New Todo jobs (reproductions: player UI slots 8/9 = files 07/08, LEVEL01;
hashes in the board entries): D11D first-person eye height (slot 8), D12B
costume-aware first-person kick (slots 8/9), D17R sky black at the edges when
looking up (slot 9), D26A debug level-select panel, D22B Modernized controls
owning every level, state and transition end to end. The user's rule: fix the
shared system, not the level. The user plans to survey the rest of the game
with D26A. The user authorized documentation, commit and push. No next job
selected or started.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D22A portal level identity candidate, Needs playtest

Cause: the Modernized lease authenticated only the LEVEL00 overlay body; the
first map's portal loads LEVEL01.OVR over the same base `0x800ca968`, so the
lease failed closed and original controls/third person returned. LEVEL01 is
now an authenticated level overlay (tag-keyed `level_overlays[]` in
`control_guards.inc`, owned-disc digests, same scratch-tail rule as LEVEL00);
unknown levels still fail closed and the apartment conveniences require
LEVEL00. Offscreen: movement, mouse look, jump, fire, pause/resume and first-
and third-person all work after the portal, repeated in one session, with zero
identity refusals; the 12 LEVEL00 slots and Vanilla are unchanged. Tests pass;
codegen hash unchanged. Candidate
`9c9e2c3f3b07ddb2ad0dd9fea48b7adcf000037b03f2cd75295dfea7f95b34c0`.
**Needs playtest:** UI slot 7 -> portal -> continue, then play the Old West
level with Modernized controls in first and third person. Nothing committed.
See [note 100](100-d22a-portal-level-identity.md).
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17Q accepted (Done)

User accepted the whole job after extended play, noting
how cleanly the game now plays. D17Q (residual wall
flicker from per-triangle UV seams) is Done, user-accepted. Accepted
executable `a6f8c8cbaa3329028c5aed15fd26ca6a2dc45975e0482be8c17723d4af7cb960` is the new regression baseline. The candidate entry below is
historical. See [note 99](99-d17q-uv-seams.md) for cause, fix and limits. The
user authorized documentation, commit and push. No next job selected or
started.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17Q UV seam candidate, Needs playtest

The diagonal line still visible after D17N (UI 12 panel at the crosshair on
load, flickering on W/S) is a one-texel UV seam, not geometry. The GL/VK
backends applied the 2D mirrored-sprite UV bump (`gpu_uv.h`) per triangle.
A world-wall triangle with an exactly vertical integer edge qualified while
its partner did not, so the two halves of one polygon sampled one texel
apart, and movement toggled which halves qualified. Traced positions, integer
SZ and UVs form one consistent perspective map (about 0.03 texel); an offline
exact render is seamless. Fix: perspective-corrected 3D triangles use full UV
limits and no sprite bump (`PSX_UV_3D_LEGACY=1` compares). Original textures
and Vanilla are pixel-identical; UI 12 and the UI 11 stage canopy lose their
seams. The 12-slot 120 Hz sweep and 60/180 Hz runs had zero replay misses.
Tests pass and the codegen hash is unchanged, so savestates load. Candidate
`a6f8c8cbaa3329028c5aed15fd26ca6a2dc45975e0482be8c17723d4af7cb960`.
**Needs playtest:** walk forwards/backwards in UI 12 and elsewhere with
texture precision `corrected`. Nothing committed. See
[note 99](99-d17q-uv-seams.md).
Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17N accepted; D17Q added

User playtest accepted. D17N (world subdivision zigzag; the
user's message called it D17P) is Accepted. Accepted executable
`12f42ccf0962c67791e467c208e3409b9dbc5fded9e991da7e7ce86919b1c31f` is the new
regression baseline. Cause, solution and fallback behavior: [note 98](98-d17n-world-subdivision.md).
The candidate entry below is historical. New Todo job D17Q: residual subtle
wall/surface flicker as independent Corrected-renderer stability polish (see
the job board; references D17N, D17P, D15 and R01). D18D (music after Continue)
remains Todo. The user authorized documentation, commit and push. No next job
selected or started.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17N world subdivision candidate, Needs playtest

The vibrating diagonal lines on walls (UI slot 12, and generally) come from the
original world renderer: every polygon within `0x2000` units goes through a
screen-space subdivision (`0x80012960` triangles, `0x8001205c` quads) whose
midpoints are integer screen averages with rounded UVs and no projection data.
D15's Corrected textures therefore skipped those pieces and they were drawn
affine; the bends follow piece diagonals and move with the eye. With Corrected
texture precision, world polygons whose corners all have exact projections and
fit the GPU primitive limit are now drawn whole with exact perspective (hooks
`0x800114EC`/`0x8001160C`; `DNTTK_WORLD_SUBDIVISION=1` compares the old path).
Original textures, Vanilla and software are unchanged.

Private offscreen evidence: straight panel borders across 120 Hz W/S sequences;
12-slot sweep, exact-projection share 0.29-0.43 to 0.73-1.00, lower packet use,
game rate unchanged, zero budget hits or replay misses; 60/180 Hz checked.
Tests pass; codegen hash unchanged, so savestates load. Candidate executable
`12f42ccf0962c67791e467c208e3409b9dbc5fded9e991da7e7ce86919b1c31f`.
**Needs playtest:** walk forwards/backwards in UI 12 and elsewhere with texture
precision `corrected`; recheck accepted D15/D17 cases. Nothing committed.
New backlog job D18D (music silent after death and Continue) was added, not
started. See [note 98](98-d17n-world-subdivision.md).

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17P accepted (Done)

D17P is Done, user-accepted: the Modernized
Draw distance option (`extended` default) removes the UI slot 8 subway bands.
Accepted executable `5130824841bfc816e09243d47bb3ecd3635bd2fb3d2519ed06e49b511f75ae50`.
The user authorized documentation, commit and push. The candidate entry below
is historical. See [note 97](97-d17p-distant-bands.md) for cause, evidence and
limits. No next job selected or started.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17P distant bands candidate, Needs playtest

The UI slot 8 subway bands are three original rendering limits, present in
Vanilla too: the far cut-off (rooms past the render limit are never drawn and
the fog fade before it spans a pixel or two), integer portal rectangles a pixel
or two short of distant openings (whole ceiling strips dropped), and integer
NCLIP on one-pixel distant faces. New Modernized **Draw distance** option,
`extended` by default (`original` restores the limits; Vanilla always original):
render-only limits doubled, portal rectangles 2 native pixels wider, exact PGXP
NCLIP signs when geometry or texture precision is Corrected. Profile schema 24,
`run.py --draw-distance original|extended`, settings menu **D**.

Private offscreen evidence: matched 4x views show a continuous ceiling and the
real corridor end; all 12 private slots keep their game rate with ring use at
most 50% and no budget hits or replay misses; 120 Hz cost unchanged; Vanilla
untouched; existing savestates still load (codegen hash unchanged). Tests pass.
Candidate executable `5130824841bfc816e09243d47bb3ecd3635bd2fb3d2519ed06e49b511f75ae50`.
**Needs playtest:** walk forwards in UI slot 8 and look around; recheck the
accepted D15 cases. Nothing committed. See
[note 97](97-d17p-distant-bands.md).

Launch: `python3 recomp/tools/local/run.py` (the first launch migrates saved
settings to schema 24 with Draw distance `extended` and keeps a recovery copy).


## 2026-10-04 - D15 Accepted; new subway slot 8 is D17P

The user accepts the final playtest: slot 5 left-side black/missing areas no
longer reproduce, slot 6 closet and surrounding furniture are stable, and the
previous slot 8 door remains opaque. Geometry stability, floor seams and idle
polish were already accepted. D15 is **Accepted** at the primary 120 Hz target.
See [implementation, tests, user evidence and limits](96-d15-accepted-precision.md).

The user explicitly authorized documentation, implementation commit and push
on the current branch. Preserve the title changes and exported framework patch;
Vanilla remains available and precision is optional in Modernized/OpenGL.
Accepted executable: `35756df57b9a6ddd31ee0dabdffb51876faf7a3b0c05effb78be285dfd9dc9a7`.

**Immediate next job: D17P**, selected by the user. They replaced UI slot 8
with a subway corridor state: walk forwards and watch multiple horizontal
black bands in distant geometry/textures. Treat culling as a possible cause, a
hypothesis, compare rendering paths, and preserve the accepted D15 baseline.
This is separate from the accepted previous slot 8 opacity case. The new
state identity, private-copy intake and acceptance criteria are on the
[canonical board](../jobs/graphics.md#d17p---distant-horizontal-black-bands-in-the-new-subway-slot-8).
No technical cause is established by intake alone.

Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17L accepted (Done)

D17L is Done, user-accepted.
Preserve implementation `1e6fb0a` and the evidence in
[note 95](95-d17l-tabletop-depth.md). Earlier Needs playtest and unresolved
candidate entries below are historical. Busy-scene 180 FPS limitations remain;
this acceptance does not close other jobs or establish full campaign coverage.

The user clarified the workflow: implement and test, obtain acceptance, then
wait for an explicit instruction to document, commit and push. They authorized
this closeout in the next message. AGENTS.md records that approval requirement;
background development testing remains authorized. This closeout changes only
documentation and instructions, with no new build, launch or gameplay test.
No next job selected or started.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17L tabletop depth fix, Needs playtest

Runtime primitive/provenance capture identifies the remaining cup cut-off:
its depth-tested triangles were followed by a native tabletop quad that
painted over them without depth testing. The fix gives eligible opaque upper
faces of authenticated static eight-corner boxes depth while retaining native
integer positions, affine textures, quad topology, culling and OT order.
The broad upper-surface experiment was rejected on measured cost.

Approach/retreat captures at 60/120/180 retain the full cup. Accepted shelf,
closets, blood and subway routes remain intact; replay restore oracle passes
312 checks, Vanilla reports no host depth/replay workers, and Python runs 102
tests: 100 pass, two conditional skips. Primary 120 samples have zero output
underruns; 180 remains below target in these busy scenes with a small added
candidate deficit. User visual/audio acceptance is still required.

The user replaced the no-launch restriction: background/offscreen development
tests are authorized; foreground windows are reserved for necessary visual
verification. AGENTS.md records this. Player files are unchanged and test
games are closed. No Disruptor code was copied; no framework/generated code
changed. See [cause, fix and evidence](95-d17l-tabletop-depth.md).
Launch: `python3 recomp/tools/local/run.py`; F7 UI 11, F10 if capture is needed.


## 2026-10-04 - D17L selected; offline primitive diagnostics ready

D17L is In progress for the bounded cup diagnosis. Added opt-in title-owned
per-instance/per-face tracing and offline observational-equivalence checks.
No Disruptor code copied. The private UI 11 hash matches note 89. Native packet
and controls fixtures pass; the player build succeeds. No new game run or
cause/fix is claimed. Isolated diagnostic launch authorization was requested
under AGENTS.md and is pending. See [scope, evidence and continuation](94-d17l-primitive-diagnostics.md).
R01, D08Q3 and D17O remain Done; accepted rendering baselines are unchanged.


## 2026-10-04 - R01 DisruptorRecomp reference research complete

[Comparative review and pinned source index](93-disruptor-reference-research.md).
R01 is Done as a research-only job. Retain clean, ignored
`research/DisruptorRecomp` at `408f214d3109dbc6cbdded7edd128cbf8de6466a`,
framework `193a60b805e1eaa853129d6ccf63022440d4b143`; project patches were read,
not applied. The review records acquisition, architecture, all requested systems,
source/functions, applicability, licensing/provenance and ranked experiments.

Recommended next choices: a primitive/provenance census for D17L/M/N, D15's
optional Original/Corrected geometry with independent texture correction, and
measured CPU-accounting overhead. No experiment selected or started. Disruptor's
image crossfade does not replace D17; its gap rims do not establish fixes for
TTK culling/depth; TTK already has gameplay-scoped CPU overclock. Preserve
accepted D17/D17B/D17O and the primary 120 FPS baseline.

User confirms research-only reuse: learn techniques and write purpose-built TTK
code, with no 1:1 copying or mechanical translation.

The included license text differs from standard PolyForm Noncommercial despite
its label; clarify before future code adaptation. No source imported. Ignore
and clean-reference checks passed. Static research only: no build, launch,
gameplay/renderer edit or player-file write; no new gameplay evidence claimed.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17O accepted (Done)

User accepted and authorized documentation, commit and push.
D17O is Done. Preserve implementation `25734d1` and player binary
`8b7253ce043395795e6c8002d1e0079f549e756b9df34cce77332e2722af588d`.
The preceding implementation's Needs playtest status below is historical.

[Architecture, cause, verification and remaining limits](92-d17o-sky-intake.md).
Original sky geometry/coarse animation and busy-club 180 FPS limitations remain;
this acceptance does not establish full campaign coverage or close other jobs.
Documentation-only acceptance closeout: no new gameplay test, build, launch or
player-file write. No next job selected or started.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D17O sky camera-relative replay repair (Needs playtest)

Verified original sky architecture and a high-refresh defect: the three
camera-relative sky matrices were recorded under the last world object, then
substituted with older world-space matrices. A narrow, resident-code-authenticated
exemption retains the original sky transforms, art and timer. In the sampled
turn sweep, camera-origin displacement fell from up to 1075.397 units to zero.
No framework, generated C, flight-control, clipping or media changes.

Private captures cover 60/120/180, ground first person, third-person flight,
multiple headings/pitches and a second street location. Near/input/aim/controls/
inventory suites and final player/shard checks pass. Modern/Classic pistol fire,
reticle eligibility, actual pack-off, landing/first-person return and reflight
pass. 1106 worker surface checks had zero mismatch. All 28 player file hashes
and mtimes match intake. Existing runtime patch stack verified already applied.

Primary 120 FPS routes were clean. Busy club 180 FPS still repeats frames and
can underrun audio, reproduced with the previous sky path too; do not claim
universal 180 FPS stability. Original coarse cloud motion and high-pitch geometry
limits remain. User sky appearance confirmation is required; no next job started.

[Full architecture, provenance, diagnosis, A/B evidence and limits](92-d17o-sky-intake.md).
Build SHA-256: `8b7253ce043395795e6c8002d1e0079f549e756b9df34cce77332e2722af588d`.
Launch: `python3 recomp/tools/local/run.py`. Load UI slot 10 and look/turn/move;
F10 captures Modernized input if needed. The fix applies to high-refresh redraws.


## 2026-10-04 - D08Q3 accepted; next D17O sky appearance

User accepted D08Q3. Done; preserve `f284dc1`.
The older Needs playtest entry below is historical. No new gameplay test was
performed for this acceptance closeout.

**Next: D17O, Todo - next.** Load UI slot 10 (file 09), look up at the sky and
investigate its strange/glitchy movement. This is not jetpack-specific. First
establish how the original game renders/animates sky, then diagnose and test a
bounded stabilization. The user explicitly requires substantial documentation
of architecture, cause, evidence, implementation and remaining limitations.
[Canonical job](../jobs/graphics.md#d17o---unstable-sky-appearance-when-looking-up-slot-10).

[Detailed intake/plan and exact save identity](92-d17o-sky-intake.md).
Immutable private snapshot: `recomp/analysis/d17o-sky-intake-20261004/cards-intake`;
28 files with adjacent hash/mtime manifest. Current slot 10 differs from the
older jetpack fixture. Use a separate writable copy and private preferences.
Do not assume a skybox, parallax defect or high-refresh cause from the report.
Preserve Vanilla, accepted visual work and D08Q2/Q3.

This checkpoint only records acceptance/backlog and copies intake data. Sky
investigation has not started; no code edit, build, game launch or player-file
write. Commit/push this handoff before the user clears context.
Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D08Q3 implemented, Needs playtest

Flight now admits Modernized view aiming, weapon presentation, energy-beam
completion and the enabled crosshair through the existing guarded jetpack lease.
Ground movement eligibility, flight physics, Vanilla and D08Q2 are preserved.

Private Modern/Classic routes verify six weapon types, mouse yaw/pitch, firing
while moving/climbing/descending, I toggle, J-off, fuel exhaustion, landing and
first-person fallback/return. Native aiming/controls/input/inventory suites and
the player build pass. All 28 player file hashes/mtimes match intake.
[Cause, verification and coverage limits](91-d08q3-jetpack-aim.md).

User confirmation remains. Select weapons before takeoff; flight switching is
unchanged. Thrown/upgraded variants are not all separately live-validated.
No next job started. Build SHA-256:
`5b4add2a896a3ab5ae16e5e02fb8163d551ef3b4a9eaad954ebd6c3837500327`.

Launch: `python3 recomp/tools/local/run.py`. F10 captures Modernized input if
needed. Check the reported jetpack aiming/crosshair in both flight schemes.


## 2026-10-04 - D08Q2 accepted; next D08Q3 jetpack aiming/crosshair

User confirmed D08Q2 fixed and accepted. Marked Done; preserve the
accepted recovery from `2f02967`. Earlier Needs playtest and immediate-next
D08Q2 entries below are historical. No additional gameplay tests in this closeout;
the natural map-pickup replay remains outside the recorded automated evidence.

**Next: D08Q3, Todo - next.** User cannot aim to shoot while using the jetpack,
and the crosshair is missing. Cause, affected weapons/scheme and exact location
are unverified. Read the [canonical job](../jobs/traversal.md#d08q3---jetpack-weapon-aiming-and-missing-crosshair)
for scope/acceptance. Investigate view aiming and reticle eligibility separately;
preserve Modern/Classic flight, ground aiming, existing flight camera transitions,
Vanilla and the accepted D08Q2 fix. The old slot-10 private snapshot is a regression
fixture, not yet a confirmed reproduction of this new issue.

Documentation only this session: D08Q3 has not started; no code edits, build or
launch. Launch when wanted: `python3 recomp/tools/local/run.py`.


## 2026-10-04 - D08Q2 repaired, Needs playtest

The reported UI slot 10 is repaired automatically in captured Modernized ground
play: original jetpack pending `0x8001` becomes owned/off `0x1`, with full fuel
unchanged. Death during deployment can strand pending across Continue; the
original `dnstuff` grant preserves it. A private extended-deployment timing
fixture plus real RPG death/Continue reproduced the baseline failure and verifies
the repair. The user's exact original timing is not established.

Only the inactive closed/off endpoint is repaired. Picker/J, Modern and Classic
flight, fuel rejection/depletion and private save/load pass. Native controls,
input, aiming and inventory suites and the player build pass. All 28 player
card/state hashes/mtimes still match intake. Framework/renderer unchanged.
Natural map-pickup replay and user acceptance remain; no next job selected.
See [D08Q2 evidence](90-d08q2-jetpack-continue.md).

Build: `c8f979d50bd502ded05294fde2e55b59c90f132f386d21a89865538ca8836a41`.
Launch: `python3 recomp/tools/local/run.py`. Load UI slot 10, try brackets,
J and Space; F10 captures Modernized input if needed. No repeat cheat required.


## 2026-10-04 - Immediate next investigation: D08Q2 jetpack unavailable

The user will clear context after this checkpoint. **Start next with D08Q2**,
not another D17 job. Status: Todo - immediate next; investigation has not
started. User sequence: died -> Continue -> returned to gameplay -> entered
`dnstuff` -> jetpack cannot be used, and the inventory picker skips it.
Failing state is **UI save slot 10 (file 09)**.

Private snapshot: `recomp/analysis/d08q2-jetpack-20261004/cards-reported`;
manifest alongside it. Slot hash:
`161253aa41f4f2c407f57ef7cff1371ba7889c4bdeba793183f9045b6184e18e`.
Use private cards/settings. The saved result may not reproduce the preceding
transition by itself; compare working inventory and the full death/Continue/
cheat sequence. Trace ownership, fuel, picker eligibility and activation
alongside Continue/reset and cheat grants. Cause is unknown; picker exclusion
is evidence to inspect inventory state, not proof of a particular defect.
See the canonical [D08Q2 job](../jobs/traversal.md#d08q2---jetpack-unavailable-after-death-continue-and-dnstuff).

This checkpoint only records the report and preserves a copy. No gameplay
code, build, launch or player-file changes. D17L stays open; D17M/N remain
queued; D17C/D/E/F/K accepted behavior must be preserved.


## 2026-10-04 - D17E/K accepted; D17L open; new D17M/N backlog

The user accepts D17E subway peripheral visibility and D17K stable ground
blood. Preserve their current behavior from `72085d7`. D17C remains Done;
D17D/F remain Accepted. D17L returns to Todo: the isolated cup still flickers,
while nearby bar cups/bowl remain stable. It does not merely await acceptance.

Subsequent user retest on 2026-10-04 reports no visible change. D17L remains
open (Todo); no new fix is claimed. This checkpoint documents that retest
only. Further implementation is deferred.

Offline inspection of current UI 11 confirms polygonal table/cup meshes and
shared cup/bowl prototypes across table and bar placements. The residual
instance-level failure is not yet explained; the next L pass must trace the
specific cup and occluding surface across good/bad frames. No gameplay changes
or game launch occurred in this follow-up.

New separate Todo jobs: D17M, UI 9 shotgun ammo visible through its platform
while climbing the ladder; D17N, UI 12 jagged diagonal/vibrating walls during
forward/back movement. Causes remain unclassified. Slots 9/12 have changed;
preserve older private shelf/blood states for accepted regression checks.
[User results, current save hashes and mesh inspection](89-d17-playtest-followup.md).

Launch from this workspace: `python3 recomp/tools/local/run.py`.


## 2026-10-03 - D17C accepted; D17E/K/L visual candidate

D17C is Done on the user's acceptance of the current camera stability and look.
D17E/K/L were selected together and are now Needs playtest. D17D/F remain
accepted; no other job started.

- D17E: no missing peripheral subway wall reproduced on full-width wall/edge
  and stair routes at 60/120/180. Awaiting player closure, not a claimed new
  visibility fix.
- D17K: enhanced floor pieces now retain the original source polygon's
  farthest-corner ordering key, preserving native blood in front of the floor.
- D17L: compact static props (up to 256 local units per axis, authenticated
  caller) keep depth across the near radius. Opaque faces share an ordering
  key to avoid excessive draw-state changes. Actors and larger distant
  scenery keep the previous takeover boundary; Vanilla remains available.

[Causes, private save identities, implementation and verification](88-d17e-k-l-visuals.md).
Current UI 11 is the table report, UI 12 the blood report; older closet states
were checked separately. The accepted shelf/closets and camera are preserved.
Final 120-target samples have zero audio underruns, worker failures or new
mesh-budget fallbacks. At 180, final club samples are about 178-179 distinct
images/s, with a small table-route output underrun still measured; do not claim
zero-cost 180 FPS or actual-device audio acceptance. User should also listen
for crackle at their usual refresh setting.

New owned-EXE packet/guard tests and existing near-plane math pass. Python:
98 passed, two skipped. Original player files/settings were not written.
Framework patch and generated game code are unchanged.
Candidate SHA-256: `151ea6aab6957eeb2c3da5cf990700d566a227eb723eb829d13600146c098520`.

Historical candidate next action (superseded by the 2026-10-04 report above):
user playtest of UI slots 3, 11 and 12, starting at 120
and then their usual refresh setting. F10 captures Modernized input if needed.
Launch from the workspace: `python3 recomp/tools/local/run.py`.


## 2026-10-03 - D17D/F accepted; next-round visual and portal bugs

The user explicitly accepts the UI 9 prop, UI 11 closet and closet inside
the strip club as fixed. D17D and the related closet job D17F are Accepted.
Preserve the source-plane depth correction and bounded static-prop contact
tolerance from `b88d0e5`; do not reopen these jobs for the separate new reports.
Accepted binary: `7c3b7600e145e4d0f0c7d8899817ecb8afaba6e7eabfd0d4f0eaf52930ff658c`.
[Cause, implementation, tests and user acceptance](87-d17d-contact-depth.md).

Next-round backlog (all Todo, none started):

- D17K: UI save slot 12, blood on the ground directly in front of Duke.
  User describes coplanar blood; exact renderer/placement cause unverified.
- D17L: UI save slot 11, props sitting on the table directly ahead. Walk
  forwards/backwards: props get cut off and reappear as Duke moves closer.
  This is distinct from the accepted closet in that save.
- D22A: UI save slot 7 -> walk into the portal -> start the next level.
  Duke loses all Modernized controls and first-person view. Cause unverified;
  inspect transition/overlay coverage and control/view state without bypassing
  identity guards. Preserve the selected mode and camera when gameplay resumes.

Read the new board entries for scope and acceptance. Verify current save hashes
and make dated private copies before testing; slot numbers alone do not prove
that an older `cards-user8` snapshot is still the current reproduction. Use
background/offscreen tests and preserve the accepted UI 9/11/club fixes.
The user will clear context and choose the next job; no implementation starts
from this handoff alone. This closeout changed documentation only, with no
build, game launch or player-data changes. Launch: `python3 recomp/tools/local/run.py`.


## 2026-10-03 - D17A/B accepted and implementation published

Read [86](86-d17-acceptance-and-regression-baseline.md) first. D17A and D17B
are **Accepted**, explicitly closed after natural play at 120/180 FPS. Do not
reopen the broad parents for residual defects. The board has D17D-J and D18C
with current/historical private save identities. No next job was started.
120 is the primary quality baseline, 180+ supported high refresh, 240+
robustness, Unlimited stress/debug. Do not impose a 120 ceiling or destabilize
accepted mouse response, opening/club/apartment, idle eye, PS1 character or FMVs.

Important repository correction: `recomp/` source/tools/tests/configuration are
now tracked at the root. Never restore its blanket exclusion. Framework/UI are
pinned root submodules; build applies the complete tracked
`recomp/patches/time-to-kill-accepted-source.patch`. Old incremental patches
are historical only. Export future framework edits with
`python3 recomp/tools/local/export_runtime_patch.py`; unchanged gitlinks do not
save local modifications. Media, generated C, builds, saves, analysis, research
and extracted retail assets stay ignored. Original disc dump is now under game/.

Accepted executable and local snapshot hashes are in note 86. The local binary
is not replaced by the separate clean-source verification build. Do not infer
new 120 numeric benchmarks from the earlier 180 synthetic tests; user acceptance
is a natural-play result. A field clock near 60 is not the Unique image rate:
120 can show 120 freshly rendered views without 120 simulation updates.


## 2026-10-03 - accepted baseline and bounded movement polish

Read [85-movement-polish-and-isolated-artifacts.md](85-movement-polish-and-isolated-artifacts.md)
first. User accepts the previous build as the first polished/enjoyable baseline.
Preserved executable/source: local `polish-baseline`; new private states:
`cards-user8` (UI 12 club Shift+W/S; UI 10 now train-platform ledge; UI 9 furniture).
Never reuse old slot descriptions without checking the current manifest.

Retained change: `run.py` defaults PSX_GL_PERF off except when
PSX_REPLAY_PROFILE=1; explicit overrides survive. Only native addition is
DNTTK_POSE_TRACE=1 capture/completion timestamps. Accepted renderer algorithms,
90 ms world delay, mouse sampling and audio remain unchanged. Faster phase
correction and 130 ms buffering were tested and removed/rejected.

Slot 12 remains open: roughly 67 ms capture intervals plus about 38 ms
composition time and advance scheduling exhaust the coherent snapshot pair.
Regular present intervals and fresh late mouse rotation do not imply smooth
world translation. Next work should address snapshot availability without
blindly adding movement latency or speculative geometry. Slot 10 can drain
audio under movement stress; do not declare crackle solved from slot 1's
zero-underrun result. Full train sequence and actual audio-device listening
remain unverified. D17D Todo tracks isolated furniture/closet/subway artifacts;
slot 9's board defect appears at 60 Hz too. No visual workaround shipped.

100 Python tests pass; real movement/jump/fire and opening/dancer mouse routes
recorded. Opening/dancer camera steps stay under one degree, approximately
179-180 images/s and zero underruns. Original 12 states match hashes/mtimes.
Build `1c03b6a2c2c8fa6363376135d0ffa066dcdc0eb50e3f792efe198af1b9779287`,
codegen `8bab543c`. Game closed; no commits or player-setting changes.


## 2026-10-03 - save-driven camera stability candidate (D17A/B Needs playtest)

Read [84-warmup-and-camera-stability.md](84-warmup-and-camera-stability.md)
first. New private states are `cards-user7`, UI N = file N-1: 1/2 slow,
3 subway peripheral culling, 4 improved opening, 5 early club, 8 minor slowdown,
10 later club. Old reports' slot meanings are obsolete. Never test against the
player's originals. Original hashes are in `warmup-baseline/save-manifest.json`.

Preserve these fixes: camera ownership no longer expires after four fields;
late redraws get two presents' grace and unfinished expirations inform the
readiness estimator; mixed opaque/dual-source batches retain original order;
GPU profiling avoids blocking query readback; pinned fetched SDL3 X11 events
map milliseconds into SDL nanoseconds; known render/kick/aim scratch is reserved
before workers fork. SDL repair is idempotent and fails closed on source drift.

Fixed 180 Hz is substantially improved in measured real 500 Hz mouse sweeps.
Unlimited remains a failing adaptive-scheduler stress case (114 ms stale camera
sample); do not report that mode as solved. Subway culling was not reproduced
in the bounded full-width capture route, so no claimed fix. Further campaign
visibility, actual audio listening and subjective mouse acceptance need the
user's test. Codegen remains `8bab543c`. Final executable SHA-256:
`28554051d10f40fcf67c4f242998f02bc5ff960e570098dd9ae2a2fab3dbe264`.
Final checks: 100 Python tests and four native suites pass; 2,848 GP0 and
3,056 RGBA comparisons are exact. Third-person club, kick/shot, pause/resume,
repeated loads and the Vanilla route pass their bounded checks. Original save
hashes/mtimes match. No commits or player-setting changes. Game left closed.


## 2026-10-03 - latest opening/club candidate (D17B Needs playtest)

Read [83-opening-responsiveness.md](83-opening-responsiveness.md) first; it
supersedes the older performance conclusions below. The player's saved first
person / Match Display / CPU 100% settings are unchanged. The final cold route
has zero audio underruns or failed workers, camera p99 6.0 ms and max 8.3 ms
from the first valid redraw. Final Match Display club turning delivers 179.5
distinct images/s, p99 6.18 ms and realtime emulation. Unlimited is adaptive,
not guaranteed to outperform a fixed target. Minor UI 8/9/11 geometry pops
remain open; UI 10 is the good comparison. Full campaign and audio listening
still need the user's playtest. Do not mark D17B Done without that acceptance.

Important fixes to preserve: per-image code-guard invalidation and reconstruction
after restore; exact initialized math shard; deferred-cycle-aware pipeline
deadlines; timestamped interpolation; ordered translucent batching; worker
refresh on new DLLs rather than invalidated movie functions; atomic worker
start timestamps and guarded timeout subtraction. The old restore bitmap clear
was unsafe and must not be restored as a performance shortcut. The math shard
uses normal byte validation. CPU 150% is a different stress workload and did
not establish the stock-CPU result.

Codegen `8bab543c`; known old player and intermediate saves explicitly
compatible, wrong hash/ABI rejected. Final binary SHA-256
`ae4333a81c35dbeae2ccc5c5eb2b3ac2f3c99a71d84c36af35b8f950fce2da22`.
Runtime and generator patch reverse checks pass. The 98-test Python suite,
new compiled guard/deadline tests, GP0/RGBA comparisons and Vanilla route pass;
see note 83 for the old structural-test limitation and RAM/MMIO interpretation.
Nothing committed. Tests use private cards/profiles under local analysis.
The player build is left closed; launch with `python3 recomp/tools/local/run.py`.

## 2026-10-03 - renderer quality pass (D17A/B Needs playtest)

Read [82-renderer-quality-pass.md](82-renderer-quality-pass.md) first. The new
candidate fixes verified replay writes outside the saved live framebuffer
band and related depth restoration defects. Camera/visibility provenance and
Unlimited scheduling also received systemic fixes. D17C idle behavior remains
unchanged. No claim of stable 180 distinct images/s in the club: the worker
CPU tail remains the main measured limit (p95 about 21 ms). Final real-display
180 target gives about 85 distinct images/s in the turning sample; Unlimited
about 100. Treat the earlier "refresh or two" response claims as superseded.

Surface checks: 227 copy-on-write + 232 fallback, zero mismatches. Normal
visual route: 24 sequences without detected backsteps. Endpoint route: 409/412
pixel-exact; three street images differ during turning and lack generation
labels to classify. Do not call this a clean endpoint pass. Use private card
copies and the quality scripts; no player saves were used. Next performance
work should measure worker dispatch/cycle/cache costs and actual display/input
latency, not optimize average FPS. Campaign playtest is still required.
No-input RAM/MMIO equivalence is 630/630; driven 60/180 has two transient
RAM mismatches (629/631), with MMIO exact and repeated 60/60 exact. Keep that
open; earlier synthetic-driver sensitivity is a clue, not a diagnosis.
Vanilla fresh-card capture route passes. The final real-mouse sweep still
has long low-motion/repeat runs; the retained baseline does too, with nearly
identical p99 presentation intervals. The yaw-threshold heuristic cannot
prove image freezes or input latency. See the A/B details in note 82.
Nothing committed. The player build
is left closed; launch with run.py.

## 2026-10-03 - fifth pass: loss of control, late camera rebuilt (Needs playtest)

Ask the user for a fresh-game playtest: turning smoothness (start area and
club), loads of several saves in a row, holstered weapon + fire. Not
reproduced: UI 1 table artifact, UI 6 closet popping; ask for a screenshot or
a description. Measure turning with `realsweep.sh` + `holds.py` (STEP_S=0.001
PX=1) on the real display only. New switches: `DNTTK_LATE_SAMPLE`,
`DNTTK_LATE_LOG`; removed: `DNTTK_LATE_OVERRUN`, `DNTTK_LATE_JIT`. Nothing
committed.

## 2026-10-03 - D17A see-through fixed, D17B dancer jerk (Needs playtest)

Ask the user to replay UI 1-4 (`cards-user4` copies): doorway, statue,
apartment (no see-through), and sweeping across the dancers. Idle stability is
accepted: do not change the D17C eye. If turning still hitches, measure with
`realsweep.sh` + `staleclass.py` (real window and mouse); the remaining limit
is worker latency at 4x, and the next step would be reprojection with the
world and the HUD/weapon captured separately. New switches:
`DNTTK_LATE_OVERRUN`, `DNTTK_LATE_DUE_FREE`; lead default 16 ms. Nothing
committed.

## 2026-10-02 - D17A/B/C third pass (Needs playtest)

Ask the user to replay UI 1-5 (`cards-user3` copies) at Match Display: club
turning with the dancers (late camera, paced), idle stability and view bob
settings, closet, collar, apartment wall. If turning still feels heavy at
every 2nd/3rd refresh, next is present-time reprojection on the GPU. Developer
switches added: `DNTTK_LATE_PACING`, `DNTTK_VIEW_BOB` (numeric scale),
`PSX_HOST_DEPTH`, `PSX_HOST_UV`. Open: Duke stuck after the earlier UI 3 load.
Nothing committed.

## 2026-10-02 - D17A precise near geometry, D17B late camera (Needs playtest)

Ask the user to replay the strip club (dancers in view, turning) and the UI 4-9
states at Match Display. If it feels heavy, compare `DNTTK_LATE_CAMERA=0` and
the 150% CPU option. Developer switches: `DNTTK_LATE_CAMERA`,
`DNTTK_LATE_LEAD_MS`, `DNTTK_LATE_PEEK`, `DNTTK_LATE_JIT`, `DNTTK_LATE_TEST_YAW`,
`DNTTK_NEAR_MODE=conservative|full`, `DNTTK_NEAR_PRECISE`,
`DNTTK_NEAR_SPLIT_PX`, `DNTTK_NEAR_SPLIT_RATIO`, `DNTTK_REPLAY_NEAR_STATE`,
`DNTTK_REPLAY_LOG`. Open: Duke stuck after loading UI 3 not reproduced; cost on
the real display unmeasured (offscreen 93-180 distinct/s). Nothing committed.

## 2026-10-02 - D17C parked; D17A in progress

D17C parked (user saw no difference with the bob off). D17A: in-between
fidelity proven (alpha 0/1), near-wall flicker reproduced in the club at
16:9 first person and localized to the conservative world near clip's piece
ordering (documentation/81-d17a-instability.md). Next: insert the taken
polygon's pieces at its own position in the mesh order; test with
`recomp/analysis/d17-high-refresh/cwtest.py TAG` (STEER=1, CARDS=cards-club,
SLOT=1, OC=100, SCALE=2; target 0 back-and-forth) and `deferab.py` stills
(apartment/street, no vanished walls). Ask the user for F7 savestates at the
other reported places. Nothing committed.

## 2026-10-02 - D17 accepted; D17A/B/C added; D17C experiment (Needs playtest)

**Next session starts with D17C** (user's choice): get the user's playtest
verdict on `DNTTK_VIEW_BOB=off`, then keep it off, make it an option, or
redesign it. After that D17A or D17B.

D17 is Done (user-accepted). Next jobs on the board: D17A (instability and
black areas at the places the user listed), D17B (mouse-to-present latency
measurement, then a late camera update if the 30 Hz camera is the cause), D17C
(view bob). D17C test: `DNTTK_VIEW_BOB=off python3 recomp/tools/local/run.py`
(first person; environment only, not saved). Measure with
`recomp/analysis/d17-high-refresh/bobframes.py KEYS SECS` (per-field root and
eye height; STEER=1). Nothing committed.

## 2026-10-02 - D17 second playtest fixes (Needs playtest)

Recheck at Match Display (180 Hz): the street, the apartment (sink, wardrobe,
light switch), the subway past the EXIT sign and the power button should now be
smooth and stable; backtick console `fps` should show about 180 FPS, a Unique
count near it and Game 30. Developer switches added: `DNTTK_TEST_INPUT=FILE`
(scripted input), `PSX_REPLAY_COW=0` / `PSX_REPLAY_COW_CHECK=1`. Harness:
`steer.py`, `monitor.py`, `popsweep.py`, `seqcheck.sh`, `shift2.py`,
`CARDS=cards-apartment|cards-subway` (private copies of the D11B states).
Offscreen runs keep the GPU at its P5 clocks (no display), so they are a worst
case. Open: inherent snapping and original-mesh cracks; `ttk-input-test` needs
a live desktop session. Nothing committed.

## 2026-10-02 - D17 playtest review fixes (Needs playtest)

Recheck the first playtest's problems at the saved rate (`run.py`; the profile
has 120): the strip-club street and other heavy outdoor areas should now be as
smooth as the sewer with no audio artifacts; walking through doors should not
show other rooms; the intro and level movies should look like 60 Hz (no
flicker, normal brightness); after a first-person quick kick (Q) the leg should
be gone. Player sessions now run with `PSX_FORENSICS=0` (launcher; use
`--diagnostics` or `PSX_FORENSICS=1` for the forensic rings). New developer
switches: `PSX_GL_STATE_CACHE=0`, `PSX_PROF=FILE` with `PSX_PROF_CALLERS=1` or
`PSX_PROF_REPLAY=1` (profiler, `symprof.py`), `DNTTK_ROOM_WALK=always|off|probe`,
`DNTTK_TEST_KICK=<frames>` (with `DNTTK_TEST_DRIVE`). Harness additions in
`recomp/analysis/d17-high-refresh`: `slotscan.sh` (per-slot coverage and load),
`mipsdis.py` (static code from the generated C), `genpatch.py` (regenerates the
runtime patch). Open: vertex snapping and affine warp with small camera steps
(geometry correction off), third-person camera lerp around wall corners, fewer
in-betweens than asked above 120 Hz in the heaviest scenes. Nothing committed.

## 2026-10-02 - D17 high refresh rate (Needs playtest)

Playtest on the 180 Hz monitor: `run.py --frame-rate display` (saved;
`--frame-rate 60` returns to the original). Check: camera turns, running and
enemies look smoother than at 60 with no change in game speed; no tearing in
windowed and fullscreen (if exclusive fullscreen tears, try
`PSX_REPLAY_VSYNC=1`); `--frame-rate 30` and `120/144/240` also behave;
first person, widescreen, menus, movies and level loads; any flicker between
real and in-between frames (a mismatch) or stutter in busy scenes. Developer
switches: `DNTTK_FRAME_INTERP=off` (pacing only), `DNTTK_INTERP_STEPS`,
`DNTTK_REPLAY_BUDGET_MS`, `DNTTK_REPLAY_SLACK_MS`, `DNTTK_REPLAY_WORKERS`,
`DNTTK_REPLAY_TEST=alpha0|alpha1` (fidelity), `PSX_FP_RAM_HASH=1`
(equivalence). Harness: `recomp/analysis/d17-high-refresh` (`d17.py`,
`trip.sh`, `equiv.py`, `cadence.sh`). Runtime patch
`time-to-kill-zzzzzzzzzz-render-replay.patch` (new files render_replay.c/h,
render_worker.c). Regenerated hooks: `0x80026164`, `0x800632B0`,
`0x80031D10`, `0x80032E78`, `0x80031C14`, `0x8001FBA0`. Open: driven-input
equivalence at 180/unlimited (one pad sample), vsync on the real display,
moving room geometry. Pre-existing: `ttk-near-test` link error
(`frame_trace_*`). Nothing committed.

## 2026-10-01 - D08J1 accepted (Done)

User playtest: working solidly. Committed. Next job: user's choice.

## 2026-10-01 - D08J1 overhead ladder grab (Needs playtest)

Playtest at save slot 6: hold E and run (or walk) at the ladder; Duke should
leap and grab it with no Space, then W climbs. Also: stop under it and tap E;
start a little to one side; try with a weapon drawn (E stows first; pressed
late while running, Duke stops at the wall and then leaps straight up).
Without E he should stop at the wall as before. Tuning:
`ladder_leap_distance()` windows (750/800/450), `leap_side` (180),
`leap_step` (70), rise limits 300..1400 in `recomp/src/ttk/ladder_top.inc`;
`DNTTK_TRAVERSAL_TRACE=1` logs `ttk-ladder-leap`. Scripts:
`recomp/analysis/d08j1-ladder-run` (`sweep.py`, `leap2.py`, `regress.sh`).
Binary `108d3a97a40b129d4f922d4aada3d9bdf20e7dd573293d52a55544f61b084607`. Nothing committed.

## 2026-10-01 - D08Z accepted (Done)

User accepted. Player profile stays on `jump: manual`
(assisted remains the default for new profiles). Next job: user's choice.

## 2026-10-01 - D08Z manual jump style (Needs playtest)

Playtest with `run.py --jump manual` (saved; `--jump assisted` returns to the
default). Check: running jumps leave on the press, the slot-5 gap by timing,
late presses just after an edge, steering with the mouse + W and braking with S
mid-air, quicker standing jumps, E grabs/mantles still work. Tuning knobs:
`air_accel_fraction` (0.14), `manual_edge_grace` (14), `quick_takeoff_scale`
(3) in `recomp/src/ttk/manual_jump.inc`; `DNTTK_AIR_CONTROL=0..3` scales the
steering without a rebuild. Analysis scripts: `recomp/analysis/d08z-manual-jump`
(`measure.py`, `gap.py`, `pit.py`, `regress.sh`). Binary `4f11af3a04d6987c99b0fea1ea7279c13c1c9e05144a0d61553f242f92d17a3a`.
Nothing committed.

## 2026-10-01 - D08Y accepted (Done)

User confirmed the slot-5 jump and that stutter, audio slowdowns and freeze
frames are fixed (round 5: leased 150% CPU overclock, lip-launch jumps, jump
mantles, budgeted reach retries). Nothing committed yet. Next job: user's
choice; D08Z (optional manual modern jump) is in the backlog. User found
`--cpu-overclock 100` and `150` equally playable; 150 stays the default.

## 2026-10-01 - D08Y round 5: overclock leased to gameplay (Needs playtest)

Boot/loading audio slowdowns at 150% fixed: the overclock is renewed from the
player update and lapses outside gameplay; a safety net pauses it for 5 s if
emulation falls behind (`[TTK cpu]` log line). Binary `0bdb53c328b12252c02edda0635950f9c1dbe11b6c93d380d887ed21d43508f2`. If the user still
hears slowdowns, check the session log for `[TTK cpu]` lines first.

## 2026-10-01 - D08Y round 4: emulated CPU overclock (Needs playtest)

Playtest: play normally (first person, 16:9) for a few minutes, slot 5 and
elsewhere; freezes while running should be gone. The profile migrates to
schema 19 on launch (backup kept) with `cpu_overclock` 150. If a scene still
drops, try `run.py --cpu-overclock 175` and report it; `--cpu-overclock 100`
restores the original speed. Measure performance on the real GPU, not Xvfb:
SDL offscreen + `DNTTK_TEST_DRIVE`, see documentation/10-tooling.md and
`recomp/analysis/d08y-gap-jump/gpuperf.py`. Runtime change:
`recomp/patches/time-to-kill-zzzzzzzzz-cpu-overclock.patch`. Binary `f4d22e958ce333f575aa977b094e2bbb43c1d36235497ae5bb59d6bd124cea4a`.
No commits until asked.

## 2026-10-01 - D08Y round 3: smoothing (Needs playtest)

Freeze frames during E reaches and the jump-mantle pop fixed; binary `b7f038c03a042cfea9580270e639e1d8cc5e1ace3e79ca6a5d282ee14d61f9f9`.
Check: E jumps at slot 5 and other ledges feel smooth, no hitch, no snap into
the mantle. Tuning: `reach_core_budget`/`reach_extra_budget` and the try lists
in `ledge_reach_retry()`, glide in `mantle_glide()` (`ledge_reach.inc`).
Diagnose with `DNTTK_FRAME_TRACE=1` (frames over 25 ms or 3 ms of hooks).
D08Z (manual modern jump) is backlogged. No commits until asked.

## 2026-10-01 - D08Y round 2 (Needs playtest)

Playtest: slot 5, run at the gap and tap Space anywhere in the last few steps:
Duke should leap from the very lip and land (no E needed). Check the hitch
after E jumps is gone, and that bed/couch jumps in the apartment still fire
instantly. Also any other gap or pit: jumps pressed near it now leave from the
lip like the original. Code: `0x800780b4` hook (`modern_controls.cpp`, 768
threshold), `edge_jump_queued()` + `pc_input.cpp` hold (40 updates),
`ledge_reach.inc` (D08Y mantles), `shortcuts.inc` word copies. Private scripts:
`recomp/analysis/d08y-gap-jump` (`sweep.py`, `mjump.py`, `furniture.py`,
`latency.py`, `regress2/`). Binary `fdbaee0d01f0e8a24b128a8518ba6305a13bb0df924c3b79a3360ec3998e6379`. No commits until asked.

## 2026-10-01 - D14 widescreen accepted (Done)

User accepted. Committed with the case study
(DuckStation stretches 2D by 4/3; native-wide does not). Next job: user's choice.

## 2026-10-01 - D14 widescreen (Needs playtest)

Modernized defaults to native 16:9 (profile schema 18, `run.py --widescreen
off|16:9|16:10|21:9|auto`). Fixes: dropped `nw_hud_corners` (it shifted world
polygons: the off-center, torn preview), widened TTK's portal root rectangle
`0x800d2210` at the render's projection load, D11B near clip in third person,
HUD layout `0x800dd778` moved out while the status bar draws (new hooks
`0x8008BA30`/`0x8001FC44`, regenerated). Binary `3f726b91...af2c`. Next: user
playtest across levels at 16:9 (and 21:9/auto if wanted); real-GPU fps.
`build.py` stops at the runtime-patch check (`time-to-kill-stopped-window.patch`);
the generate/build steps were run directly (04-build-and-run.md).
DuckStation testing: the flatpak ignores an `XDG_CONFIG_HOME` override and uses
the player's config (resume-on-exit on); use the portable copy in
`recomp/analysis/d14-widescreen/r2/ds/app/bin` (`portable.txt`).
Nothing is committed yet.

## 2026-10-01 - Session locked in; next: D14

All session work accepted (D08U, D08W, D08A3, D08X Done). D14 16:9 preview is
off center with geometry holes; start the next session from the ordered steps
in documentation/76-d14-widescreen-first-pass.md (A/B `native_wide = false`
first). Standing permission: close the player's open game and continue.

## 2026-10-01 - D08X accepted (Done)

User accepted. Binary `60161f81...369c`. Nothing committed yet.

## 2026-10-01 - D08X flush hang (Needs playtest)

E-jump ledge catches settle to the shimmy-aligned hang height (ledge top +
456). Binary `60161f81...369c`.

## 2026-10-01 - D08X crate-to-crate mantles (Needs playtest)

Jump mantles onto any climbable object are proximity-based with the original
line-up; crate-to-crate 18/18 at any angle to 45 degrees. Binary `ccb4eb2a...0107`.

## 2026-10-01 - D08X angle forgiveness (Needs playtest)

E reach retries the original acquisition with the heading turned +-25/+-51
degrees as well as lifted. Binary `8bb01385...1701`. Playtest: slot 11 crate
top to the ledge in front at an angle.

## 2026-10-01 - D08X higher grab confidence (Needs playtest)

E reach retries the original acquisition up to 480 higher, easing Duke into
the hang. Binary `43eda09c...0f61`. Playtest the drained-water ledges.

## 2026-10-01 - D08X first-tier crate hang (Needs playtest)

A jump catching a stacked crate into the original pole-style hang (mode 7,
A/D circled Duke round it) now lets go at once. Binary `c1c49119...6fe7`.

## 2026-10-01 - D08X crate hang fix (Needs playtest)

Fixed: object hang toggling flag-table bits broke the identity guard (all
Modernized controls lost); stuck crate hang now lets go (S, or W without a
climb). Binary `bf368b68...bd45`. New log line `[TTK identity] guard N` names
any future guard failure.

## 2026-10-01 - D08X crate mantle (Needs playtest)

Boxes room (private copy of user UI slot 11): an E running jump into a crate now
starts the original mantle mid-jump instead of bouncing. Binary `9bade2a5...ba9c`.
Playtest: Shift + W + Space with E held into the crates from a few steps back.
Standing permission (2026-10-01): close the player's open game and continue.

## 2026-10-01 - Playtest: D08U, D08W, D08A3 Done; D08X boxes follow-up

User accepted D08U, D08W and D08A3. D08X ledge grabs accepted; next work is the
boxes room (private copy of user UI slot 11 in recomp/analysis/d08x-boxes):
Shift + W + Space with E held should mount a crate mid-jump instead of bouncing.
16:9 preview: `DNTTK_WIDESCREEN=16:9 DNTTK_GAME_CONFIG=recomp/analysis/d14-widescreen/game-16x9-preview.toml run.py` (Modernized profile).

## 2026-09-30 - Chain: D08U (Needs playtest), then D08X, D08W, D08A3, D14 start

User authorized an unattended chain: D08U, D08X, D08W, D08A3, then start D14;
no commits; a combined playtest later. D08U: E at a ladder top lowers Duke onto
it (host blend over the original 156 transfer); S climbs down and steps off.
Binary `6129f2ab...5683`. Details: documentation/72-d08u-ladder-top.md.
D08X (Needs playtest): E held through a jump arms the original reach at
takeoff, so close ledges are caught. Binary `bd153dd5...65b3`. Details:
documentation/73-d08x-ledge-grab.md.
D08W (Needs playtest): shallow-water jumps follow the held direction.
Binary `7ca63455...3328`. Details: documentation/74-d08w-wade-jump-direction.md.
D08A3 (Needs playtest): switcher icons are now TTK's own HUD art from
/DATA/FONTS.RAW (pack rebuilt by build_ttk_inv_icons.py). Details:
documentation/75-d08a3-ttk-inventory-icons.md.
D14 (In progress, first pass): inert 16:9 activation plugin and package;
experiment shows TTK's 4:3 culling gaps at the widened edge; no player option
yet. Details: documentation/76-d14-widescreen-first-pass.md.
Final binary for the playtest: `db5288c2a3431eb5d84f96ffc9cfcc00193442cd950a9ad1f420bbcb39323689`.

### Playtest checklist for this chain

1. D08U: walk to the edge of the sewer walkway next to the ladder (slot 12),
   press E. Duke should stow, turn and lower onto the ladder smoothly. Hold S:
   he climbs all the way down and steps off, pistol back out. Also try the top
   of the first alley ladder. Walking or running off the edge without E must
   still drop as before.
2. D08X: hold E and jump (W + Space) at a ledge within reach, for example the
   wall at the side of the slot-12 walkway. Duke should grab and pull up.
   Without E it bounces as before. Try running jumps and ledges elsewhere
   (apartment exterior, crystal-2); armed, hold E a moment before jumping.
3. D08W: in the subway shallow water (slot 1), A/D/S + Space should jump in
   that direction, including after running forward. Also the crystal-2 wade.
4. D08A3: press [ or ] to show the switcher; the icons should be TTK's own HUD
   art (health cross for medkit, jetpack, Bio Mask skull, goggles), green %
   and frame unchanged.
5. General: ladders, mantles, run-jump ladder transfers and Vanilla feel
   unchanged.

## 2026-09-30 - D04A accepted (Done)

User accepted on binary `198673f5...ded68e`. Escape pauses with a
free cursor and resumes with automatic recapture. Next job: the user chooses.

## 2026-09-30 - D04A Escape mouse release (Needs playtest)

Ad hoc user job: Escape sometimes left the mouse captured. Recapture raced a
missed Start tap; now Escape pulses Start and holds auto-recapture until the
pause stops gameplay offers. Only `recomp/src/ttk/pc_input.cpp` and
`recomp/tests/local/pc_input_native.cpp` changed. Needs the user's windowed
playtest; look for `Mouse released (Escape)` in the session log.
Playtest fix: the resume Escape no longer holds recapture (it had left the
mouse free after resuming). Rebuilt: binary `198673f5...ded68e`.

## 2026-09-30 - D07D, D08T1, D08V accepted (Done)

User accepted. All three Done on binary `123c7910...693e`. D08X
(hold-E ledge grab) is now unblocked. Next job: the user chooses from the board.

## 2026-09-30 - D08V implemented (Needs playtest); D07D, D08T1, D08V await playtest

Camera-only lease through mantle/hang/pull-up, post-mantle 0/8 and 0/9 gait
and unowned 107/108 falls; `traversal_camera_ready()` replaces the tank
fallback there. Repro and sweep scripts in `recomp/analysis/d08v-sewer`.
Binary `123c7910...693e`. D08X (depends on D08V) stays blocked on the D08V
playtest. Next job: the user chooses from the board.

## 2026-09-30 - D08T1 implemented (Needs playtest)

Hold Grab (RMB/Alt) grabs pushables; E mantles them like any climbable.
New generated entry hook `0x80051890` (E's Cross masked at the idle grab);
`0x80051CF0` mask only while Grab owns Cross. Schema 17 (`grab`, `grab_alt`;
`original_aim` Unbound). `build.py` stops in the stale runtime patch-stack
check; regenerate with `psxrecomp_cli.py generate` directly (see
documentation/70). Binary `66097cf8...3015`.

## 2026-09-30 - D07D implemented (Needs playtest)

Red dot off by default in Modernized (schema 16, one-time migration with a
backup). `marker_hook` owns the dot at enqueue `0x8002BC18`/RA `0x80033DB0`
using S4 == Duke and the frame RA `0x8003543C`; no entry lease or LEVEL00
gate. Tests: `ttk-aim-test`, Python 85 OK, `pc_input_probe --controls red-dot`
on/off runs. Playtest: look for the dot with targets in third/first person,
held aim, jetpack, swimming, scripted cameras. The legacy `aim-options` route
fails in stale sampler/D04 checks (not changed). Binary `db5bf964...ec67b`.

## 2026-09-30 - D07D added (no red autoaim dot in Modernized)

New Todo D07D: the user finds the original red autoaim dot next to the modern
crosshair confusing. `red_dot` is off by default in every Modernized profile
(with profile migration), covering every state where `marker_hook` currently
steps aside; the option stays, and Vanilla keeps the dot. Next job: the user
chooses from the board.

## 2026-09-30 - D08T1 added (E always mantles, hold RMB to grab)

New Todo D08T1 from a user brief: pushable objects must not change traversal
controls. E always mantles; a new rebindable held Grab / Manipulate action
(default right mouse in Modernized, where precision aim is not needed; Vanilla
keeps it; Alt is the proposed second binding and the legacy-aim grab)
grabs, W/S push/pull, release lets go. Audit the Mouse2 /
`original_aim` paths first. Brief:
`documentation/69-d08t1-grab-manipulate-brief.md`. Next job: the user chooses
from the board.

## 2026-09-30 - D08X added (hold-E ledge grab)

New Todo D08X: in Modernized, holding E while jumping toward a ledge at
grabbing height should reliably catch it and mantle up, like run-jump + E on
ladders (D08J). Trace the original ledge eligibility (anims 134-142, 6/7
hanging dispatches) before choosing a fix. Next job: the user chooses from
the board.

## 2026-09-30 - D11C Done (user accepted)

User confirmed Duke's head is back and accepted. Binary `d14b04f062dc88271fa9072288f0b37a170637563309920f2c92e139eb908f58`. Next
job: the user chooses from the board.

## 2026-09-30 - D11C stale head-hide reclaim (Needs playtest)

`first_person_draw(duke,eye)` clears an unowned bit 0 on Duke's joint 9
record at Duke's draw entry (debug `fp.head_reclaims`), then hides it again
only in first person. The original never sets that bit (static scan of the exe
and the 30 unique overlays). A private slot-12 copy loads with the head drawn in
third person; first person still hides it. Awaiting the user's slot-12 check;
then D11C can be Done. Binary `d14b04f062dc88271fa9072288f0b37a170637563309920f2c92e139eb908f58`.

## 2026-09-30 - D17 expanded to high refresh rate rendering

User brief for Match Display / 30-240 / Unlimited rendering without changing
gameplay timing was folded into D17 (still Todo, depends on D01, D13). Brief:
`documentation/68-d17-high-refresh-brief.md`. Audit and plan first. Next job: the
user chooses from the board.

## 2026-09-30 - D16A canceled; D08A3 added

D16A (HRP research) is Canceled by the user; original TTK assets are the
direction. New Todo D08A3: extract original TTK medkit/biomask/jetpack/steroids
(and goggles) icons to PNG and rebuild `ttk-inv-icons.pack` so the switcher no
longer uses Duke3D tiles. Next job: the user chooses from the board.

## 2026-09-30 - D13 Done (user accepted)

User approved D13. Final
binary `79e8cc5c579e7afa50f13b312e253d5104da5cdf82a51535245b171a20f1086b`. New backlog from the D13 playtest: D08U (top-of-ladder mount),
D08V (sewer mantle lease), D08W (subway shallow-water sideways jumps), D10B
(tight-space camera transparency/doors), D11C (savestate stuck head-hide
flag, slot 12). Next job: the user chooses from the board.

## 2026-09-30 - D13 F11 fullscreen key (Needs playtest)

F11 is the only default fullscreen key (`host_keymap.c`); Alt+Enter and Ctrl+F
are unbound. The D13 patch was regenerated and checked forward/reverse. Launcher
text says "F11:". Awaiting the user's confirmation of windowed start, F11 and
the remembered state; then D13 can be Done. Binary `79e8cc5c579e7afa50f13b312e253d5104da5cdf82a51535245b171a20f1086b`.

## 2026-09-30 - D13 windowed default + remembered display (Needs playtest)

Schema 15 (`fullscreen_mode`), runtime `--fullscreen-mode` and
`--presentation-state` (written in `shutdown_runtime`), and
`absorb_presentation_state` / `save_presentation_state` in the launcher. The
user's profile is set to windowed at 4x (backup
`recomp/config/player-profiles.json.recovered-2a7d56cb...`). Awaiting the user's
confirmation of windowed start, Alt+Enter and the remembered state; then D13
Done. Binary `7bd2a001a295330397d45c73ca9bc2ca0bc575c0d889bab3259d06778b3a3d1c`.

## 2026-09-30 - D13 playtest follow-up (Needs playtest)

User confirmed 4x at 60 fps; Modernized default now 4x. Fixed Alt+Enter
(`host_keymap.c` exact modifier compare, now `mod_groups`) and SDL3 exclusive
(`psx_apply_fullscreen_display_mode` in main.cpp); both in the D13 runtime
patch, which was regenerated and checked forward/reverse. Awaiting the user's
confirmation, then D13 can be Done. New backlog from the same playtest: D08U
(top-of-ladder mount), D08V (sewer mantle lease), D10B (tight-space camera).
Slot 12 is `saves/local-play/openbios/state_800AB6FC_slot11.pst`; a private
copy is in `recomp/analysis/d13-resolution/cards/openbios/`
(`probes/start.sh RUN 11 ...`). `ptrace` attach is blocked on this machine, so
use temporary log lines instead of gdb attach. Binary `ecc9328065b8a6c3311423e1640936b1835e1517d35b923605609595e2f3a95d`.

## 2026-09-30 - D13 resolution and display (Needs playtest)

Runtime patch `recomp/patches/time-to-kill-zzzzzzzz-presentation-cli.patch`
adds `--internal-scale/--display/--window-width/--output-filter`; profile
schema 14 (`player_profiles.py`) saves them per profile and `run.py` passes
them (`presentation_args`; software forces 1x via `effective_scale`). Test
harness: `recomp/analysis/d13-resolution/` (`probes/start.sh RUN SLOT
[run.py args]`, `stop.sh`, `measure.py RUN`; port 9193, display :93, `WM=1`
starts metacity for fullscreen checks). `screenshot_hires` does not see the
OpenGL hr FBO; use window captures. Awaiting the user's desktop test (fps at
2x-4x on the GTX 1080 Ti, exclusive fullscreen). Pre-existing: patch-stack
check fails on `host_osd.c` drift vs the inventory-strip patch (see the D13
note). Binary `14fde30b76f3907effa6680603a367d28458dda0ed5aea69cb65c79711bee71d`.

## 2026-09-30 - D08L Done (user accepted)

User accepted. Final binary `a16c13ca3bd9cba5e864213fdc6ba57526a976cbe2be8df7301f85b0bd697eb8`. Next job: the user chooses
from the board (remaining Todo includes D09, D13, D19B, D20).

## 2026-09-30 - D08L inertial edge run-off (accepted)

Running falls over 768 that directly follow a ground stride now get the D08F
short-fall lease (`recomp/src/ttk/terrain.inc`, previous-animation gate 72..79,
`large_fall`, counter `run_offs`); all departures capped 10000 running / 2048
walking in the `0x8003ebf4` ballistic hook (`modern_controls.cpp`). Note: the
adapter never sees mode 9/0 on the first fall update (already 9/9), so do not
gate on it. Test state: `recomp/analysis/d08l-edge/apt-cards` slot 1
(apartment), 2 (on the bed), 3 (fire-escape platform, run west off the end);
probes port 9191, display :91 (`probes/start.sh`, `stop.sh`, `tr.py`).
Previous binary `before.bin` (`1452391c...`). Open follow-ups: other
exterior ledges, very high falls. Binary
`a16c13ca3bd9cba5e864213fdc6ba57526a976cbe2be8df7301f85b0bd697eb8`.

## 2026-09-30 - D12A Done (user accepted)

User accepted. Final binary `1452391c97b4eb59df0e7482a939d48673e1270cacae2b52a51d9a54e115e956`. Next job: the user
chooses from the board (D12A is closed; remaining Todo includes D08L, D09, D13).

## 2026-09-30 - D12A thigh 0.13, E never kicks, Q chains (accepted)

Thigh drop default 0.13 (user's choice). `kick_convert` kicks only with the
attack held (E suppressed); Q queues during a kick, held Q repeats. Awaiting
the user's test. Binary `1452391c97b4eb59df0e7482a939d48673e1270cacae2b52a51d9a54e115e956`.

## 2026-09-30 - D12A follow-up (Needs playtest)

After the user's first playtest: sphere at the crosshair trace hit
(`view_segment_query` in weapon_aim.cpp, within 480 horizontal) else 340;
held attack with Boot kicks in first person while moving; thigh drawn end
for end from the knee (`DNTTK_FP_KICK_THIGH=0` off). Garbage bags: alley
state in `recomp/analysis/d12a-kick/alley-cards` (slot index 4), bags
`0x801dcf44`/`0x801dcd64`. Private copies of the user's slots 0-4 in
`recomp/analysis/d12a-kick/user-cards` (index 3 = street near the subway
stairs; the pallet was not identified). Open: thigh framing options, the
pallet. Binary `e48dc442889800d962ace3274f2c4b2f019f50928cddb06a9aff5e20e05e37c3`.

## 2026-09-30 - D12A first-person quick kick (Needs playtest)

Q in the eye view = host quick kick (`recomp/src/ttk/kick.inc`); Boot-selected
original requests (112..115) are converted at `0x800493a4`. Hit = original
sphere `0x800a979c` along the view on each update of frames 8..20; leg =
joints 14..17 from 115 poses via the D12 private-matrix path. Framing knobs
`DNTTK_FP_KICK`, `DNTTK_FP_KICK_TILT`, `DNTTK_FP_KICK_REACH`,
`DNTTK_FP_KICK_FREEZE`. Test state: `recomp/analysis/d12a-kick/fresh-cards`
savestate slot 3 (first street, god mode, pig cop ahead); probes use port 9181
and display :81 (`probes/start.sh`, `stop.sh`). Previous binary `before.bin`
(`941593c0...`), sources in `before-src/`/`after-src/`. Open: user playtest of
feel/framing/damage; knockback (enemy reaction 84) not reproduced. Binary
`93b08bf7f89d1183dae2afb1fa8118a27774a2fd77a59776fe715d194e6cfb27`.

## 2026-09-30 - D08T pushable objects (Done, user-accepted)

E grabs / W,S push-pull / E lets go / Space climbs, for objects flagged
`0x08000000`; see `documentation/64-d08t-pushable-objects.md`. Test state:
private copy of the user's slot-5 alley savestate in
`recomp/analysis/d08t-push/cards` (slot index 4), sources before the change in
`.../before-src/`, previous binary `before.bin` (`65226a9d...`). New generated
hook `0x80051CF0` (regenerated with `psxrecomp_cli.py generate` as in the D12
note, then `cmake --build --preset local-dev` and `build_movie_overlay.py`).
Probes use port 9171 (`PORT` env). User playtest: it works much better than the original and is solid, with high confidence. Possible
follow-up: other pushable objects/maps; host pre-alignment if the line-up angle
ever feels strict. Binary
`941593c077bae11e441ce8a89832f2292f97934681648eba08df4b7c36b1e0ac`.

## 2026-09-30 - D12 Done (user accepted); next D12A

User accepted. First-person weapons are Done
on binary `65226a9d8b4335f67b955b35af1172fb6a42357adcbd0027c97ebd5744612798`. Next job chosen by the user: D12A, keep the kick (Q) in first
person. Per-weapon framing lives in the offset/tilt/scale tables in
`recomp/src/ttk/first_person.inc`; `DNTTK_FP_WEAPON_SLOT<n>`, `..._TILT<n>` and
`..._SCALE<n>` override them for one launch.

## 2026-09-29 - D12 framing tweaks; next job D12A

User accepted most weapons as they look; shotgun, gatling and throwing blades
retuned (per-slot tilt/offset tables in `first_person.inc`). Next job chosen
by the user: D12A, keep the kick (Q) in first person.

## 2026-09-29 - D12 twin cannons (Needs playtest)

Slot 8 (key 5) framed after the Devastator references; HUD now over the
weapon (viewmodel in OT slot 1). Tune per weapon without rebuilding:
`DNTTK_FP_WEAPON_SLOT8=x,y,z`, `DNTTK_FP_WEAPON_TILT8=p,y,r`,
`DNTTK_FP_WEAPON_SCALE8=f`. Club test state: private copy of the D11 route
cards in `recomp/analysis/d12-first-person-weapons/club-cards` (slot 1, main
room facing the mirror after a 180-degree turn). Binary
`b756d71f9558ce7a3ce5c68e12d3283eeff3e702ef11d0e6ca6df433da93a81e`.

## 2026-09-29 - D12 first-person weapons (Needs playtest)

Real hand + weapon meshes drawn as a viewmodel in first person; see
`documentation/63-d12-first-person-weapons.md`. Test state: private copy of
the street savestate in `recomp/analysis/d12-first-person-weapons/cards`
(slot 1; `PSX_LOAD_SLOT=1`), sources backed up in `.../before/`. `build.py`
still stops at the runtime patch drift: after changing hooks run
`psxrecomp_cli.py generate` with `PSXRECOMP_GAME`/`PSXRECOMP_BIOS` set to
`build-recompiler/`, then `cmake --build --preset local-dev` and
`build_movie_overlay.py`. Before launching an isolated instance, stop any
earlier one on port 9177 (a stale instance answered one survey). Re-survey
seeds with `DNTTK_FP_WEAPON_TRACE=1` (fire each weapon standing, level view)
if placement math changes. Next: user playtest of placement/size/feel; then
holster/draw animation, left hand, projectile origin. Binary
`1f232bc162e6354f8e3aa2d87994401e11410cf38bd653236f0ac2167a125ccc`. No commits.

## 2026-09-29 - D11B Done (user accepted); jetpack sprite confirmed

User accepted: it no longer peeks through the doors (the new jetpack sprite is also available). Next first-person job: D12 (hands and weapon). Binary
`84168b78fb49318312a6acf586ab0b8aef98606caf7bbc16598376bd9ace3b73`.

## 2026-09-29 - D11B occluder fade in first person (Needs playtest)

User: conservative default is the best-looking; keep `DNTTK_NEAR_CLIP=0` as
Vanilla rendering and `full` for research. Invisible subway door = original
occluder fade (`0x80031fa0` loop, overlap test `0x8002ee50`, fade distance
camera+0xa0, Duke rect camera+0xa8). New hook `0x8002EE50` hands the test an
empty rect in the eye view; `DNTTK_FP_OCCLUDER_FADE=1` restores it. Both are
logged as D19 menu toggles. Private copies of the user's F7 slots in
`recomp/analysis/d11b-near-clip/subway-cards` (file slot 01 = F7 slot 4,
02-04 = F7 slots 1-3). Binary
`84168b78fb49318312a6acf586ab0b8aef98606caf7bbc16598376bd9ace3b73`. No commits.

## 2026-09-29 - D11B third pass: conservative default (Needs playtest)

User saw dotted black lines on floors at 1080p with the subdividing mode. Test
at 1080p by capturing the window (`g.wshot`, `XRES=1920x1080` in
`recomp/analysis/d11b-near-clip/probes/launch.sh`, `look.py`); the runtime's
`screenshot_file` shows the software raster, not the OpenGL window. Default is
now `conservative` (clip only what the original gets wrong, no subdivision,
whole-polygon sort); `DNTTK_NEAR_MODE=full` keeps the subdividing mode;
`DNTTK_NEAR_CLIP=0` is off. Street test state:
`recomp/analysis/d11b-near-clip/street-cards` slot 1 (fresh game, street
spawn). Binary
`2b5670b5bcb0a4942901b16a5b6b04b3f2c653c2124dfce384ba174b3017209d`. No commits.

## 2026-09-29 - D11B second pass (apartment artifacts; Needs playtest)

User reported comb/popping on the apartment wardrobe (the closet). Fixed by
average-depth piece sorting, a -4 OT prop bias (actors excluded via
`first_person_actor_drawing()`), prop takeover to 3072, outward rounding of new
corners, and a per-frame packet budget (the render arena is a 139,744-byte
ring; see `documentation/62-d11b-near-clip.md`). Apartment test state:
`recomp/analysis/d11b-near-clip/apartment-cards` slot 1 (debug savestate on
private cards); probes in `recomp/analysis/d11b-near-clip/probes/`
(`closet.py`, `walkseq.py`, `roam.py`, `apt_route.py`). Compare with
`DNTTK_NEAR_CLIP=0`; `DNTTK_NEAR_TINT=1` colors host pieces by renderer. Binary
`9029435a8bddb3fcc7ca4e572d13626fc222535f1f7f2c069405196c562b8f5e`. No commits.

## 2026-09-29 - D11B near-wall clipping (Needs playtest)

Code: `recomp/src/ttk/near_clip.cpp` (+ `near_clip.h`), hooks `0x80010000`
and `0x80011020` added to `game.local.toml` and regenerated with the built
recompiler (`PSXRECOMP_GAME=build-recompiler/psxrecomp-game ... psxrecomp_cli.py
generate`), wired through `first_person_view_live()` /
`first_person_duke_drawing()` in `modern_controls`. New native target
`ttk-near-test`. `DNTTK_NEAR_CLIP=0` turns it off for A/B.

Findings worth keeping: the level is drawn by two hand-written renderers at the
start of the executable (world `0x80011020`, object `0x80010000`); the GTE RTP
ring's `ra` for them is garbage (both use `$ra` as a scratch register - 0x100 is
H). `0x8002ef90` is a horizontal grid surface, not walls. Near the eye one
texel spans 15-25 pixels, so any host subdivision must cut on whole-texel lines
or straight texture lines kink.

Probe helpers: `recomp/analysis/d11b-near-clip/probes/` (`sweep.py TAG X Z YAW`
places Duke on the private route cards and sweeps; `perf.sh`; private port
9177, display :77). Wall spots: club side wall (5486, -4096) yaw -61.3; entry
corridor (5442, -800) yaw -90. D11 binary backup
`recomp/analysis/d11-first-person/d11-accepted-dd7b85b4.bin`, toml backup
`game.local.toml.before-d11b`. Binary
`d294c3d8d228a1ad6a3cdeff7aeac2b9ee2576c4df6a1e3fcc1f34902afc5aaa`. No commits.

## 2026-09-29 - D11 first-person prototype (Done, user accepted)

Code: `recomp/src/ttk/first_person.inc` (header comment lists every original
address it relies on), wired in `modern_controls.cpp` (`fp_blend`,
`eye_jump`, `orbit_constraint` blend, hooks `0x800348d8`, `0x8001ca4c`,
`0x8002a038`, `0x800b4d9c`), `pc_input` action `camera_view` (P) placed after
`camera_shoulder` (wire payload now 39 entries), profile schema 13 `view`,
`--view`. New `game.local.toml` hooks `0x800348D8`, `0x8002A038`,
`0x800B4D9C`; regenerated with the built recompiler (one file per hook); the
launcher rebuilt the movie shard.

Findings worth keeping: camera `+0x42` is H = 160/tan(angle at `+0x40`/2) =
386; the camera sits H/2 behind its anchor; the world renderer flags vertices
nearer than H/2 and the joint draw skips joints nearer than H. Duke's model
record at `[player+0x40]`: 19 joints, record `+0x44+0x28*j`, byte 0 bit 0 skips
the joint, byte 2 level; joint 9 is the neck/head. The original camera eases
per axis through `0x8002a038` with rates from `0x800c0d4c`. Save states are
taken at scheduler boundaries (VSync waits), but the debug server reads mid
frame, so a debug read can see the relaxed 768 word; the runtime repairs any
captured value.

Probe helpers are in the session scratchpad (`g.py`, `route.py`,
`wallcheck.py`, `perf.sh`, `launch.sh`/`start.sh`/`stop.sh`; private port 9177,
display :77). Fixture copies: `recomp/analysis/d11-first-person/` (profile,
cards from D10, `route-cards` slot 1 = club main room, first person; the D10
binary backup `d10-accepted-84669bb6.bin`). Developer override
`DNTTK_FP_PROJECTION=160..386` for FOV/near tests. User accepted D11 after extended play. Next:
D11B (near-wall polygons) and D12 (hands and
weapon) follow; D11A was canceled (the P toggle suffices). Binary
`dd7b85b49eda500bf5646830dd7fddf4a061986bd3982dda7ae8533507d271c5`. No commits.

## 2026-09-29 - D10 Done (user accepted); D08S canceled

User accepted after about five minutes of play. D11 (first-person
prototype) is now ready. No commits.

### D10 recenter / shoulder / saved distance implementation notes

D08S canceled at the user's request (keep the scope text; may revisit). D10
options pass: actions `camera_recenter` (V) and `camera_shoulder` (H) sit
before `weapon_previous` in `input_bindings.def`, so they are edges, not guest
commands. Wire payloads now have 38 entries; the native test fixtures were
updated. The camera side is in `orbit_begin`/`orbit_constraint`
(`modern_controls.cpp`, debug JSON `shoulder_offset`, `recentering`,
`recenters`, `rest_pitch`). Persistence: runtime side file
`<settings>.camera-state`, merged by `run.py` after exit and at launch; profile
schema 12. The probe is in the session scratchpad (`d10_probe.py`; phases
main/relaunch/nudge/strafe; `SLOT=1|2`, `EXTRA` launcher flags). The fixture
copy is `recomp/analysis/d10-camera`. The debug `quit` returns "emu busy or
frozen"; SIGTERM the game child to exit cleanly. Duke's heading equals the view
on foot, so any recenter yaw work must target states where facing diverges.
Binary `84669bb67650eb117aa042b3b12344192403a813618bb5adfe69e8b2c61c7c91`. No
commits.

## 2026-09-29 - D08R Done; D08Q1 faster Modern Ctrl descent (Done)

D08R accepted (solid). D08Q1: `k_jet_descend_velocity`
5500 in `jetpack.inc` (Modern only) gives 29.5 units/frame, the underwater
Ctrl dive rate from `/tmp/swimlab/deep4.log`. User verified it working. Probe script `descent` in the
scratchpad `jet_probe.py`; health is `player+0x32`. Binary
`9c01cae0183eb90824cc8fe56308871145010a2a243908e66c24a5801bebaf5f`. No commits.

## 2026-09-29 - D08R selectable jetpack scheme (revision 2, now Done)

`--jetpack classic|modern` -> profile schema 11 control `jetpack` ->
`DNTTK_JETPACK`. Gate `jetpack_classic()` in `modern_controls.cpp`. Classic
shares the entire Modern control path (lease, `face_view`, WASD bridge, J,
fall grace); `jetpack_update()` in `jetpack.inc` returns before the host
vertical layer (hover, Ctrl descent, trim). Do not give Classic the original
camera or D-pad turning again: the user rejected that (revision 1) because
mouse turning failed and controls slipped out of modern. Probe harness copy
lives in the session scratchpad (D08Q `/tmp/jetlab/jet_probe.py` plus
`classic2`, `wcheck`, `turn2`, `tables`; `PORT`/`EXTRA` env). Binary
`1a8907148aadaa80902b34c644f61631c627845739cf6f525590666d197f03c2`. No
commits until asked.

## 2026-09-29 - D08B accepted (Done)

User accepted D08B as completely done after testing all of the
cases. The user playtested the old D08B limits
(contact jumps, bed run-off slowdown, unopened-bed pipe bomb, oblique couch
entry, pig-cop ladder stall) and accepted them. Board and status updated; no
build or automated replay. D10 is the only
In progress job. No commits until asked.

## 2026-09-29 - D23B intro FMV stranded movie shard (Done)

Intro-only stutter after D23A. Cause: `psxrecomp-game --overlay-config-hash`
covers the `game.local.toml` hook list, so each new host hook moves the
movie shard's cache folder (`cache/SLUS-00583/gcc/linux-x64/cg10_..._gc<hash>_f0`)
and the loader silently interprets MOVIE.OVR. Now: `ttk-movie-shard` target in
the `local-dev` build preset, `run.py` `ensure_movie_shard()`, and
`fmv_poll.c` logs `ttk-fmv: native movie decoder active (19 functions)` or a
WARNING carrying `overlay_loader_last_msg()`. After adding a hook, just build
or launch normally. If the intro stutters: check the `ttk-fmv:` line in the
session log first. Launch tests in `tests/local/test_player_profiles.py`
must pass `--no-session-log` and stub `run.ensure_movie_shard`, or they
start the real game on the player's cards. Binary
`3d370c02d4706e710eb3b1ef4f9e55930c49129fa8afc86e054c3157c39d0161`. No commits until asked.

## 2026-09-29 — D23A Modernized frame budget: identity guard cost (Done, user-accepted)

User reported the stuttering audio and slowness issue before the D08Q playtest.
Measured with the runtime's telemetry in an isolated Xvfb instance
(`/tmp` harness; `audio_stats`, `phase_profile`, `phase_hot`, `frame`,
`ttk_input`): Modernized 47.5–49.3 fps + continuous underruns, Vanilla
60.0 clean, Sep‑27 binary 57.5. Cause: `identity()` walked all 20,305
guarded words via `psx_mod_read_word` on every call, 46 calls/frame ×
108 µs = 5 ms/frame (24 % wall). Fix: `code_identity.h` memcmp fast path
on `g_psx_ram` (exact per-word fallback keeps the apartment substitute),
`IdentityMemo` per `input_host_frame()` × `g_dirty_ram_code_gen` in
`modern_controls.cpp` and `weapon_aim.cpp`. Now 1 check/frame, 28 µs,
59.94 fps, 0 underruns, fill 267 ms. Debug JSON `identity_calls`,
`identity_checks`, `identity_us`. Tests: mocks define `g_psx_ram` /
`g_dirty_ram_code_gen`, `poke()`/`pokeb()` bump the generation; new memo
case. All three native suites PASS. If stutter returns: check
`identity_checks` ≈ 1/frame and `audio_stats.out.fill_ms` vs target first;
`perf` is unavailable (paranoid=4). Do not add per-call guard walks again;
new guards are now nearly free. Binary
`81a4a9090fc25cb67a9d7be5c832ce36ebbab67d9c6070d6faa90f8981024d72`. No
commits until asked.

## 2026-09-29 — D08Q modern jetpack flight controls (Done, user-accepted)

Accepted: the jetpack works, J to equip it, Space to ascend, Ctrl to descend.


User: jetpack uncontrollable except Space; WASD blocked; modern controls
fail. Isolated baseline on `79a3fd5b…` (turret-room / ledge states copied to
`recomp/analysis/d08q-jetpack/`, `dninventory` cheat, J, Space): original
mode 10 (anims 163–170) matched no lease → no mouse; WASD via tank fallback
relative to an unturnable body; idle gravity landed Duke in 1–2 s. New
`recomp/src/ttk/jetpack.inc` from the existing `8005a210` hook, camera-only
lease clause `jet` in `state()`, `jetpack_input_ready()` for `input_pad()`
(W/S → Up/Down, A/D → layout strafe pads) and `select_weapon` (J only in
flight), `locomotion_input_ready`/`airborne_input_ready` false in flight and
the 108 fall grace. Host writes: hover lock `+0x224 |= 0x08000000` + base
`+0x860 = Y` when idle; Ctrl → lock off, `+0x1f8 = 2800`, `+0x1e8 = 0`; WASD
→ lock off, `+0x1f8 = 0`, `+0x1e8 = 18` trim; `face_view()`. Do **not**
drive `+0x860` for descent or hover during WASD (57-jetpack-controls.md,
"Rejected on evidence"). Guards `8004aaf8`/272, `8004ac08`/472,
`8004ade0`/1972. Live probes: headings within 4° of the camera, level ±25,
25–29 units/frame, Ctrl 489/30 frames → 105, J off → 108 with live mouse →
ground run. ttk-input-test, ttk-aim-test, ttk-controls-test PASS (controls
test: use `analysis/pc-input/d08-camera-final/level00-guard-fixture.bin`;
the `d08p-turret` fixture is Modernized-patched and fails the Vanilla
assertion). Binary
`81a4a9090fc25cb67a9d7be5c832ce36ebbab67d9c6070d6faa90f8981024d72`. Playtest:
J, Space, mouse, WASD, release → hover, Ctrl → land, J in the air. If the
feel is off, the tunables are `k_jet_descend_velocity` (2800) and
`k_jet_level_trim` (18) in jetpack.inc; `DNTTK_JET_TRACE=1` logs each
update. No commits until asked.

## 2026-09-29 — D08P overlay scratch identity + mid-depth wade handler (Done)

User: the whole ledge area (F7 UI slot 3) kills run, mouse and jump for good;
depth is not the cause. Their `session-20260929-005059.log` showed
`[TTK lease] inactive (identity)` from the ledge onward. Live guard diff on the
isolated slot 3 copy: only `0x800ccf1c/20/24` changed — the LEVEL00 overlay's
trailing scratch vector, written by the zone script's `0x8007177c` hit test
from overlay code `0x800cb1a4`. The overlay guard now covers 9652 bytes
(code/tables), digest `274d71dd…`; `ttk_state_probe.py` matches; the controls
test proves the vector write keeps the lease and the last table word is still
guarded. Then the same water (depth 512, original mode 1 / clips 80/81,
Vanilla 8–14 units/frame) got its handler `0x800539f8` hooked — added to
`game.local.toml` `mod_function_entry_funcs`, regenerated (one generated line;
`build.py` itself stops at the pre-existing runtime patch-stack drift, so
generation was run directly with the built recompiler) — retargeting the
world root to camera-relative WASD in the land run band (gain 4, 80..120 per
tick). Guards added for `0x800486b0`/260, `0x800539f8`/452, `0x800788e0`/200.
Live: 45–58 units/frame, mouse steering, strafe, wade jump 98, 0 refusals,
turn/run/jump after the zone; slot 2 regression clean. Wading into a wall
idles (original handler); turning resumes. ttk-input-test, ttk-aim-test,
ttk-controls-test PASS. Binary
`79a3fd5b4cd7eb535d472089e680982516100fc65b1a00c3a5dd546b85ea527a`.
Isolated cards: `recomp/analysis/d08p-slot2/cards/openbios/` now holds copies
of state slots 01 and 02. User playtest: it works ->
D08P **Done**; docs committed and pushed. Next session: pick the next job from
the board (no job auto-started).

## 2026-09-29 — D08P held keys across recapture, fresh capture offers (Needs playtest)

User: iteration 4 changed nothing for them (session log shows a fresh launch
and F7 slot 2 load 30 s before the report). Live Xvfb + xdotool probes
(`/tmp/d08p_live_probe*.py`, isolated `recomp/analysis/d08p-slot2/`, software
and OpenGL, debug load and the real `F7 → 2 → l` menu, the user's own profile)
all show the wade at 48–54 units/frame with mouse look; slow headings are the
original wall slide beside the spawn. Reproduced instead: a Shift/W held
through any recapture was wiped by `clear()` → walk gait + Walk pad until
re-pressed. Fixes: capture resyncs bound keys/mouse buttons from SDL device
state; capture offers expire after 8 frames so the original pause menu is not
captured; sustained tank fallback announces `ORIGINAL MOVEMENT (reason)`;
`run.py` mirrors stderr to `recomp/build-local/logs/session-*.log`. ttk-input-test,
ttk-aim-test, ttk-controls-test PASS. Binary
`f8122f58e828a35b39fd11708195ccb5901b24e7e5207e593446b70b658564fb`.
If the playtest still degrades, read the session log's `[TTK lease]` /
`[TTK input]` lines first. Turret itself not reached in probes (S doorway →
bridge → deep water; N platform → W walkway dead end). No commits until asked.

## 2026-09-28 — D08P waist-deep land locomotion (Needs playtest)

User: after speed recovered, the turret wade still crawled, mouse look was
dead in the water, and after leaving they only walked with no Shift. Isolated
slot 2 already uses land run anim 78 on D-pad forward; Modernized dropped
the lease on tank turns 70/71 and injected Walk. Waist-deep / mid water
now keeps the land camera lease, faces the view, converts 70/71 to run,
and does not inject Walk. ttk-input-test, ttk-aim-test, ttk-controls-test
PASS. Binary
`b642ab9fbfdac845a0e3c23157b3e2550f1fde520d4351b2b2585b4764414ecd`.
Playtest F7 slot 2: run + mouse in the wade and after stepping out. No
commits until asked.

## 2026-09-28 — D08P identity reader stall (Needs playtest)

User: after the slot-2 recapture binary, everything ran slow including
audio. The apartment pair check ran on every word of every identity
guard, many times per frame. It now only inspects the two LEVEL00
apartment words. F7 recapture behavior is unchanged.
ttk-input-test, ttk-aim-test, ttk-controls-test PASS. Binary
`44abdda343cc0014f3bfd6602cb42211d8807e00f2f5d57d30a62eac672b5d4c`.
Restart the player build; the running session will not pick this up.
No commits until asked.

## 2026-09-28 — D08P F7 slot 2 recapture (Needs playtest, iteration 3)

User: iteration 2 did not restore the turret room; F7 UI slot 2 (file
`state_800AB6FC_slot01.pst`, turret around the corner) lost Modernized
entirely. Isolated dump matches the flooded wade (depth `0x100`, anim 63,
normal camera, apartment words already patched). F10 left
`initial_capture` false; F7 released the mouse and did not request
recapture; the F7 menu could eat `capture_offer`. F7 now sets
`initial_capture` even if the cursor is already free; offers stay until
`allow_capture`; identity remaps the complete patched LEVEL00 pair.
ttk-input-test, ttk-aim-test, ttk-controls-test PASS (including F7
recapture and slot-2 patched overlay). Binary
`48e5c25f282d65741a94fd69eb58fc5409f7ac1fcf3282cbdf9bab9604e87336`.
Playtest: F7 load slot 2, mouse/WASD/strafe/crosshair without a manual
F10. No commits until asked.

## 2026-09-28 — D08P turret wade (Needs playtest, iteration 2)

The placed checkpoint is host F7 savestate slot 1, not a memory card. Isolated
dump: flooded turret room, depth `0x100`, anim 63, normal camera, no
`0x20000000`. First tank fallback made A/D turn (D-pad L/R → anims 71/70) and
classified 70 as free swim, which hid the crosshair and blocked Escape
recapture. Fixes: free swim only at original `≥0x281` or states 4/5; A/D
fallback L2/R2 strafe; recapture from `0x8005a210`; reticle on camera-only
locomotion. ttk-input-test, ttk-aim-test, ttk-controls-test PASS. Binary
`5cf66b4e2469b0045265e47135a1bdc305d2ae842edc3603caf283e8d78fed56`.
Playtest from that savestate: mouse, A/D strafe, crosshair, Escape resume.
No commits until asked.

## 2026-09-28 — D08P turret WASD freeze (Needs playtest)

Crystal-2 ceiling turret (after first crystal, broken-bridge water corridor)
dropped the modern camera lease. Captured WASD was inert because move actions
use pad 0 and Forward inject requires the lease. F10 could not restore WASD.
First fix: captured play without a lease feeds original D-pad tank bits
(iteration 2 replaced A/D turn with strafe). stderr
`[TTK input] WASD tank fallback` and `[TTK lease] inactive (...)`. Playtest
that room; if the window ignores keys entirely, that is a guest halt, not this
path. D07A/B, D08A, D08H and D10 distance closed on user play acceptance.
Binary `fd9e4c4d015673ec6fa1dcdedb3bcd60d9b74ddb4377786afb5a241d0f4e4c28`.
No commits until asked.

## 2026-09-28 — D08N canceled (scuba item out of scope)

User: do not add a scuba device to this game. D08N is **Canceled**. TTK
underwater air stays original and automatic; Bio Mask stays gas-only. No scuba
prototype, inventory slot, HRP scuba art, or toast. Historical notes that once
listed D08N as a swim follow-on are superseded. Next job: pick from the Todo
list (D08L, D09, and other open rows; not D08N). No code change. No commits.

## 2026-09-28 - game/ drop folder (tested)

First run of `run.py` / `build.py` creates `game/` with a README. Importer accepts
Redump USA `.cue`/`.bin` or CloneCD `.img` (hashes `708c0404...` and `230a34c2...`)
when the EXE pin matches. Europe/PAL `SLES-01515` prints a console error. User
tested the drop-folder flow. Original media is never overwritten.

## 2026-09-28 — D08O closed (accepted); nothing pending from the swim work

Playtest 3 on binary
`78b68e42ab05ad831a6668c8b4a084413f014a449b08bd74bb09e776059e75bb` accepted
everything: A/D strafe, Ctrl dive, underwater W/A/S/D/Space/Ctrl, mantle-only
exit, the round-3 shallow → platform ledge jump, and the `biomask-small.png`
item-switcher icon. D08O is **Done**; the entries below are history. Do not
reopen the swim/ledge code without a reported regression (55 §6 rules 7–9).
Next job: pick from the Todo list in `MODERNIZATION_JOBS.md` (D08L, D09 are
open; D08N scuba is canceled). No commits.

## 2026-09-28 — D08O.4 ledge jump: plain 98 arc, taller (Needs playtest)

Playtest on binary
`78b68e42ab05ad831a6668c8b4a084413f014a449b08bd74bb09e776059e75bb`.
Swimming (Ctrl dive, underwater WASD/Space/Ctrl, A/D strafe, mantle) and the
Bio Mask icon are **accepted** — do not touch. Only the ledge jump changed:

1. **Subway shallow water → platform** (west platform, room 21 → 57). From
   touching the wall, from a few steps back, running or standing, Space alone
   or with W: Duke does the ordinary directed jump (98) — not the tall 97 hop of
   round 2 — about a head higher than his normal shallow-water jump, and lands
   on the platform. At the wall / one step back he rises first and moves onto
   the platform only once his feet are above the lip (XZ held, then 3400/4000);
   from further back he travels from takeoff (1900 + 3.5·distance, max 6400).
   Landing is 98's normal landing (sometimes the hard 105). From ≳1650 units the
   ledge is out of probe reach and the plain 98 falls short — intended.
   `ledge_assists` in the debug JSON counts assisted jumps; `DNTTK_SWIM_TRACE=1`
   prints `ttk-ledge probe/launch/clear/abort/ballistic` and per-tick `ttk-swim`
   lines to stderr (`runs/<name>/runtime.log` in the lab).
2. If it still looks too high: `k_ledge_vy` (−9000; 98's own ≈−6900, rise scales
   ≈ VY/96·ticks — −8000 was not tried, apex margin at −9000 is ≈200 above the
   635 ledge). If it bumps the wall: `k_ledge_hold_distance` (320) / the hold
   speeds. If it overshoots into the back wall: `k_ledge_speed_per_unit` (3.5).
3. Regressions to keep: everything in the D08O.2/.3 entry below.

Mechanics (`swim.inc`): `swim_ledge_ahead` (probe 0/320/640/960/1280),
`swim_try_wade_jump` → `swim_start_airborne_jump(…,98)` + `delayed_vertical =
k_ledge_vy` (applied at the `8003ebf4` ballistic hook, `terrain_epoch` gated),
`swim_ledge_ballistic` (called from the same hook each ballistic tick: hold
XZ = 0 below the lip when `swim_ledge_hold_xz`, else exact XZ via
`swim_boost_want` / `swim_boost_horizontal`; clears `swim_ledge_pending` once the
foot is 32 above the top). `swim_update` drops a stale pending flag whenever
anim ≠ 98 or state ≠ 9. Lab: `/tmp/swimlab/ledge17.json` (15 trials),
`deep3.json`, `walk`. No commits.

## 2026-09-28 — D08O.2/.3 native dive + wade ledge assist (Needs playtest)

Playtest on binary
`71d2a1394ca4dad6c6a1e6fe9c1347cdb7eec8ecdacb3fbd54f9009a604edec5`:

1. **Ctrl at the surface** → Duke dives (original anim 133, `+0x22c` = 5).
   Underwater: **W/A/S/D** swim where the camera looks (thrust 128–130),
   **Space** ascends, **Ctrl** descends, looking up/down + W follows the view.
   Duke surfaces automatically (122, state 4); Ctrl again re-dives. If Ctrl is
   still inert: `swim_dives` in the debug JSON must increment; `swim_try_dive`
   refuses while `+0x224 & 0x241` or `+0x244` (timer) is non-zero.
2. **Subway shallow water → platform** (west platform with the hazard stripe,
   room 21 → 57). From touching the wall, from a few steps back, running or
   standing, Space alone or with W: Duke should hop high and land on the
   platform every time, with no bump-off (107) and no splash-cancel. Landing
   is the original hard-landing 105 (the 97 arc is higher than 98's). From
   >≈1300 units the plain 98 still falls short — intended. `ledge_assists` in
   the debug JSON counts assisted jumps; `DNTTK_SWIM_TRACE=1` prints
   `ttk-ledge launch/switch/abort` and probe lines to stderr.
3. Facing a plain wall in shallow water with W+Space → vertical hop (was a
   canceled 98 splash).
4. Regressions to keep: A/D surface strafe (123/124), Space ascend only, E /
   mantle exit, shallow W/S/A/D wade, Space 98 in open water, Ctrl 105.

Mechanics (`swim.inc`): `swim_ledge_ahead` (standing probe `800797f4` from
0/320/640/960 along the view, world XZ written and restored inside the query),
`swim_try_wade_jump` launches 97 and arms `swim_ledge_pending`,
`swim_ledge_assist_update` (early hook, runs without the swim lease) switches to
98 when `+0x10` ≤ ledge top − 96, keeps VY via `delayed_vertical`/`delayed_takeoff`
(applied at the `8003ebf4` ballistic hook), XZ = 2200 + 3.2·distance (max 5400)
via `swim_boost_want`; `swim_reassert_boost` now also runs in flight.
Native swim: `swim_try_dive` (`80045564`), `swim_steer_underwater`,
`swim_thrust_input_ready` (Square injection in `pc_input.cpp`). Lab scripts live
outside the repo in `/tmp/swimlab` (`swim_lab.py`, `ledge*.json`, `deep3.json`).
No commits.

## 2026-09-28 — D08O implemented (Needs playtest)

Playtest the deep-water trio on binary
`d72fa5f82575b6e45e929947795d3b0b616aab76a7466d301d1d8798c83c121e`:

1. **A/D** while swimming → camera-relative strafe (anims 88–93), no turning.
   If A/D still turn, dump `800d1a68/800d1b80[player+0x233]` — the strafe pad
   bits are resolved from those layout words (default L2=0x100 / R2=0x200).
2. **Ctrl** at the surface and mid-water → descend; **Space** → ascend to surface.
   Dive stops at `+0x1c8 − 0x1e0` (floor margin) or `surface + 0x1800`.
3. **Space** at a ledge no longer hops out; leave via **E** / original mantle.
   Shallow wade jump / ledge hop (`8003e2d0(97|98)`) is unchanged.

Regression already confirmed in the shallow subway savestate: W/S/A/D wade with
stable heading, Space wade jump 98, Ctrl crouch 105. ttk-controls-test and
ttk-input-test PASS. No deep-water savestate exists; deep zones (rooms 31, 35,
42, 64, 65, 68, 72) sit behind a keypad door (−7400,51700) and a fence
(40636,49390) from the subway state, and teleporting snaps Duke to geometry.

Code: `recomp/src/ttk/swim.inc` (`swim_strafe_pads`, `swim_apply_vertical`,
`swim_try_mantle` removed), `pc_input.cpp` free-swim block,
`modern_controls.h`, `tests/local/pc_input_native.cpp` stub. No commits.

## 2026-09-28 — D08O marked next (docs only)

**Next job to pick up: D08O** — deep free-swim polish.

Locked design in `documentation/55-swim-controls-research.md` (§1.2, §8) and
`documentation/54-swim-redesign.md`:

1. Fix A/D camera-relative strafe (W/S already OK)
2. Fix Ctrl descend from surface / mid-depth
3. Strip free-swim Space→ledge exit → **mantle / E only** (keep shallow wade jump)

D08M closed: shallow jump + ledge hop Done (do not reopen unless regression).
Space↑, W/S, E mantle accepted on binary
`47ead3263582cdcb6d7eb397686de924d4f628e46310619f286044754a2b20dc`.

Hard rules: no invented `+0x20c`, no entry `+0x1f8` clear, no world-XYZ swim.

This session: documentation/design only — no `swim.inc` changes.

```sh
python3 recomp/tools/local/run.py
```

No commits.
