# D36Q: level-end kinds and the time slip (coding standard)

How a level ends in the Modernized profile, and the rule every exit, present
or future, follows. Written for D36Q (levels that end without a teleporter);
builds on note 620 (D36P: every teleporter and level exit). Vanilla keeps the
game's own exits unchanged.

## The rule (user decision, 2026-12-06)

A level ends one of two ways, the same two Duke Nukem 3D has:

| Kind | Duke 3D | Time to Kill | Transition (Modernized) |
| --- | --- | --- | --- |
| **Teleporter exit** | the nuke button (an object Duke uses) | a pad's beam-out, a portal | the departure flare (D36P), broken apart by the time slip |
| **Area exit** | an end-of-level sector Duke walks into | a trigger room, an exit object with no pad, a boss kill off a pad | the time slip at once |

**The time slip** (chosen 2026-12-06 from the D36Q options artifact, for
every ending): the picture shears into 18 horizontal bands that slide apart
in alternate directions, tinted time-travel blue, and collapses to black over
600 ms; after a short black beat the statistics screen fades up over 300 ms.
A first build used a dip to black for area exits and kept D36P's white hold
for teleporter exits; the user then chose the slip for both.

**The kind is never written per level.** It follows from what the level's
own exit actually does, so a level built later (a custom level, a reworked
one) ends with the right transition without a table entry: end it on a
teleporter and it flares into the slip; end it on an area and it slips at once.

Any future exit work (D20L's level-end screen, a level format for custom
levels, new exit triggers) keeps this: classify from the exit's own
mechanism, never by level number or name.

## How the kind is read today

Every exit goes through the game's exit call `0x80094a38(3)` (or the portal's
state 1 to 2), and the exit state `0x800c5684` reaches 7 to count down to the
statistics (note 620, "Exit state and the beam") [C].

- The game itself decides whether a beam runs: call 3 starts Duke's beam-out
  only when the object under Duke (`+0x17c`) is a pad (type 179); a portal
  beams Duke when he steps onto the open portal [C].
- `teleport_flash_exit()` (`recomp/src/ttk/screen_flash.cpp`), called when the
  exit state becomes 7, returns `LevelEndKind::Teleport` when Duke's
  departure beam started within the last 1.5 s and has not arrived (an
  in-level teleport arrives; an exit beam never does), otherwise
  `LevelEndKind::Area`.
- `teleport_frame()` (`recomp/src/ttk/teleport.inc`) cuts the exit countdown
  by kind: 830 ms for a teleporter exit (120 ms flare, the 600 ms slip, a
  black beat), 700 ms for an area exit.
- `level_end_shear()` (`screen_flash.cpp`) gives the band offsets while the
  slip runs (alternate directions, each band 0.25 to 0.85 of the picture's
  width at the end, a fixed seeded spread); `level_end_live()` gives the tint
  over it: the flare (teleporter only, under SCREEN FLASHES, fading as
  (1-k)^2), time-travel blue at 0.35k and black at k^2, k the eased progress;
  black until the statistics screen, which fades up over 300 ms. Both run on
  host time, the same at 60, 120 and 180 Hz.
- Framework (exported in the runtime patch): `psx_mod_set_present_shear`
  (`mod_plugins.h`), drawn by `gl_draw_present_shear` in
  `gpu_gl_renderer.c` just before the present tint: the fitted picture, with
  the title's HUD overlays, is copied (`glCopyTexSubImage2D`), cleared to
  black and drawn back band by band (scissor per band, viewport moved
  sideways). The title sets `hold`: the copy is taken on the first sheared
  present only and the rest of the slip draws that still (lab log
  `[present shear] run: 36 presents, 1 copies of the picture (held)`, at 60
  and AUTO). It runs only while the slip runs; the blank presents between
  the level and its statistics (slot -3) are not sheared (already black).
  The render-thread copies carry the two new names (`rc_names.h`,
  `rc2_names.h`).
- `present_shear` and `present_tint` (`frame_replay.cpp`) answer only in
  Modernized with Polymorph.

So a boss killed while Duke stands on a pad beams out and flares before the
slip; killed anywhere else, the level slips at once. No level number appears in the code.

## When Duke is mid-line (live, then slip)

Duke's lines stream from the CD (XA), and the statistics screen takes the CD
over, so the shortened countdown cut lines that run past the exit (the user
heard it on DUKE HILL's lever, UI slot 3, copied privately to
`research/savestates/d36q/`). The user chose to let the level run on (option
C in the artifact):

- At the exit, if the game's speech state (`0x800c26a8`, 5 to 7 while a line
  streams; the same word `concurrent_music.cpp` reads) shows a line and DUKE
  TALK is on, the exit is classified but the slip waits: the exit countdown is
  held at 2000 ms and the level stays live.
- Duke can look and shoot while he finishes, feet planted (user choice,
  option 2, after trying full freedom: he could jump out of DUKE HILL's
  lift). At an area exit the game's lock (class 5 at `player+0x15`, the camera's follow
  bit 0 at `camera+0x80`, set by `0x80042f90` from the exit call) is lifted
  (class 2, the bit set) and put back as the slip starts. A teleporter exit
  stays locked (its beam is running). Movement is held back on the input
  side while it lasts (`input_plant_feet` in `pc_input.cpp`: no move, jump,
  crouch, strafe, jetpack, grab or use in the gameplay frame, and the D-pad,
  jump, crouch, grab and use bits masked in the pad word, which some paths
  read directly). Lab: W, S, A and Space during the line leave Duke where he
  stands (only the lift carries him); class 5 again when the slip begins, the
  statistics on time. Looking and firing were not checked in the lab (its
  mouse input does not turn Duke offscreen, even before the exit).
- The exit also makes Duke immune: the game's exit lock sets bit `0x10000` in
  his state word, one of the original damage gates (note 370). Not changed.
- The wait ends when the speech state ends, when the CD input has had no
  audible frame for 250 ms (the runtime's always-on audio counter,
  `audio_trace_get_stats` tap `AUDIO_TAP_CD_IN`), or after 4 s. Then the slip
  and the statistics as for any exit (`level_end_classify` /
  `level_end_start` in `screen_flash.cpp`, `teleport_frame` in
  `teleport.inc`).
- Why the quiet test: the game holds the speech state for about 1 s of
  silent stream after the words (measured: words end about 2.6 s after the
  exit, the state about 3.6 s).
- A teleporter exit that waits loses its flare (the beam's flash has fallen
  away by then): the slip starts from the live view.
- Measured (lab, the user's lever save): exit at 2.0 s, the slip at about
  5.0 s, the statistics at 5.76 s with the whole line heard (before: the
  statistics at 2.69 s, about 2 s of the line cut). A quiet exit (FAMILY
  JEWELS) keeps its timing exactly.
- Developer: `DNTTK_EXIT_HOLD_MS` overrides the exit countdown (research).

## Measured (offscreen lab, `recomp/analysis/d36q/`, private card copies)

| Exit | Kind | What shows (mean brightness of the lab's shots) |
| --- | --- | --- |
| FAMILY JEWELS room 27 (`goto room 27` from room 54) | area | bands from the first shot, sliding apart and darkening blue over about 0.55 s, black, the statistics from about 1.0 s; the same at AUTO frame rate (redraw presents) |
| MINER 69ER room 50 (`goto room 50`) | area | the same: black by 0.5 s, the statistics at 0.82 s |
| BLOOD BATHS pad 9 (walked on) | teleporter | the blue-white flare (219), broken into bands and gone to black by 0.6 s, the statistics after |

Lab screenshots trail the game a little (note 620); times are from the lab's
clock, not the display. The first build's dip to black measured: FAMILY
JEWELS black in about 0.3 s, the statistics from about 0.8 s.

## Limits

- The Classic renderer draws no present tint or shear (frozen): there both
  kinds cut straight to the statistics at the shortened countdown.
- The bands move a held picture (Doom's melt holds its last frame): the
  frame the slip starts on is copied once and the game's later frames are
  not shown until the statistics; the game itself keeps running (Duke is
  input-locked by the game's exit).
- Other area exits (DUKE HILL, GOLD AND GUNS, RESISTANCE IS FEUDAL, HOG
  HEAVEN, the bosses) take the same path by construction; they were not each
  played to the end.
- The developer `goto` notice and other host text drawn over the picture are
  not covered by the tint.
- The classification reads the game's own beam. A future owned exit
  framework (D36R) should carry the kind on the trigger itself (a pad or
  button trigger is a teleporter exit, an area trigger is an area exit) and
  keep this behavior as its default.
- Not checked on the player's 180 Hz display yet (host-time driven, so the
  timing does not depend on it).
