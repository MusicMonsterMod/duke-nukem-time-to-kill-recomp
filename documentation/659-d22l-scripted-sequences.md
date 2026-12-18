# D22L - Movies and scripted sequences per level

Job: [D22L](../jobs/campaign-performance.md#d22l---movies-and-scripted-sequences-per-level).
Status: Done (user-accepted 2026-12-18).
Builds on [D18](281-d18-fmv-reliability.md) and [D18F](657-d18f-owned-movies-and-cards.md)
(the movies), [D35K](238-d35k-interaction-inventory.md) (the alternate-camera
callers), [D52](430-d52-security-cameras.md) and [D53D](528-d53d-level05-09-monitors.md)
(the security cameras), [D36P](620-d36p-teleporters-and-level-exits.md) and
[D36Q](622-d36q-level-end-kinds.md) (teleports and level ends) and
[D20L](645-d20l-level-end-vistas.md) (the level-end page). Fills the
**Scripted** column of the [campaign matrix](330-d22e-campaign-matrix.md).

Labels: C code reading (owned SLUS-00583 and the disc's overlays), M
measured offscreen on today's build, U user report.

## The black box at the start of the ending (U, M; fixed)

The user's D20L playtests saw a brief glitch as the ending started; after
D18F it no longer shows, but a black box covered the screen at VICTRY's start
with the movie's left and right edges showing past it, then faded out about a
second later (the user's capture of 2026-12-18, at 49 s).

- **Cause (M, fade trace):** CONTINUE on the level-end page cuts the D17U1
  screen fade (`screen_fade_cut("continue")`): 250 ms to black, then black
  until the next screen's first image, at most 1.5 s, then a 300 ms fade-up.
  Our movie player never counted as that image (only the startup black was
  canceled by a movie, `screen_fade_startup_cancel`), so the black ran to its
  timeout (trace: `in at ... (timeout)`, 1.76 s after the cut) and faded up
  over VICTRY. The tint is drawn in the game's picture rectangle, the 4:3 area
  (the movie's 240-line mode), while VICTRY is drawn at 8:3 across the window
  (D18F): the movie's sides showed past the box. In the capture the box is
  1047 of 1398 x 786 pixels wide: exactly 4:3.
- **Fix:** `screen_fade_movie_shown()` (`screen_flash.cpp`), called when the
  movie player publishes a picture: any fade still dark or rising ends; the
  picture fades itself in (D18F, 0.2 s). It replaces the startup-only cancel
  at that call; the startup black is one such fade.
- **Measured** (`analysis/d22l/movie_box.py`, 16:9 window, shots every
  30-80 ms over VICTRY's first 4 s, the 4:3 middle against the 8:3 sides):
  before, the middle stayed 0.0 (black) for 1.15 s while the sides were lit,
  and rose only by 1.35 s; after, the middle rises with the sides from frame 2
  (0.18 s: 3.8 against 2.4) and the trace reads `dark fade ended: a movie`.
  Before/after: `research/before-after/D22L/` (local). Regression: the game
  over cards (two rounds, `movie_lab.py card`), the ending route to the title
  (VICTRY, CREDIT, the title by itself).

VICTRY also opens on two black censor bars over a pin-up poster (frames
1-70); those are the movie's own content: the game's own player
(`DNTTK_MOVIES=original`, `movie_lab.py ending-original`, run
`d22l-victry-original`) gave 419 of 419 grabs equal to the recomp's decoded
frames (2-152) SHA-256 for SHA-256.

## Every mechanism that takes the camera or the controls (C)

A sweep of the executable and all 50 overlay files on the disc
(`recomp/analysis/d22l/`, local: `scan_camera_calls.py`,
`scan_script_bits.py`, `scan_camera_refs.py`):

- **Calls into the alternate camera** (`0x8003b36c` entry, `0x8003b474`
  exit): entry only from LEVEL00, LEVEL05 and LEVEL09 (the D35K sites);
  exit from Duke's control update (`0x800427d0`, after a button check
  `0x8001e070`) and from a player reset (`0x80043580`, which then clears
  Duke's whole `+0x224` word), so a camera view always ends.
- **Code that sets bit `0x20000000` and stores it**: four places. The
  alternate-camera entry (`0x8003b38c`, Duke `+0x224`), the teleport beam
  (`0x800996bc`, player word `+0`, D36P), a stack temporary (`0x80071754`)
  and a hardware-register helper in the library code (`0x800b99ac`). None
  in an overlay.
- **Code that addresses the camera blocks** (`0x800d6eb0`, alternate
  `0x800d7010`, the portal pivot `0x800dd808`): in the overlays only the
  three security-camera callbacks; the rest is the executable's shared
  camera code (view composition, the alternate-camera exits, the exit lock).
- **Enemy beam-in placements** (placement rows with flag `0x20000000`, note
  620): none in any campaign level (D61 atlas, 15 levels, 0 of 593 rows).
- **Movies**: eight clips, all on the startup route or the ending (note
  657). No level has its own movie.

So the campaign's scripted sequences are the following, and nothing else in
the game takes Duke's camera or controls for a scene:

| Sequence | Levels | Owner |
| --- | --- | --- |
| Security cameras (watch through a camera, step back) | 0 TIME TO KILL, 5 OBEY OR DIE, 9 PIG FACTORY (three each) | D52, D53, D53D |
| Portal exit (a fixed camera watches Duke enter the portal) | 0, 5, 9 | D36P, D36Q |
| Teleporter beam-out exit | 8 HOLY TERROR, 11 LET THE GAMES BEGIN, 12 BLOOD BATHS | D36P, D36Q |
| In-level teleporters (beam out, beam in) | 12 BLOOD BATHS (8 pads), 29 MOLOCH (4 pads) | D36P |
| Area exit (input locked, the time slip) | 1, 2, 3, 6, 7, 10 | D36Q |
| Boss kill exit | 27 THE REAPER, 28 WING'ED DEATH, 29 MOLOCH | D36Q, D22J |
| Ending movies (VICTRY, KILT on the hardest difficulty, CREDIT), then the title | after 29 | D18F, D22M |

Committed use actions (levers, doors, NPCs, the toilet: D35K) keep the
player's camera and end by themselves; deaths and the continue are not
level-specific. Neither is a scripted scene.

## Today's build (M)

All offscreen on the desktop (dev build, private settings copy, empty
private cards; the player's files hashed unchanged by `atlas.Guard`).

- **Level ends, every campaign level** (`tools/local/level_end_lab.py
  --levels all`, report `research/d22l/level-end/`): each level ended for
  real (the exit walked into, or the boss shot dead), then the level-end page
  checked (opens once over the vista, prompts at once, Duke unseen, 60
  updates a second, no pad flare under it, boss bars hidden, CONTINUE starts
  the next level). 13 of 15 passed every check (levels 0, 1, 3, 5-8, 10-12,
  27-29); MINER 69ER (2) and PIG FACTORY (9) are skipped by the lab (their
  exits have conditions `goto end` cannot meet); both have real exits
  recorded in the matrix (2: room 50; 9: the portal, D22H2 and the user's
  playtests).
- **Security cameras, all nine** (`analysis/d22l/sequences.py monitors`):
  warp in front of each monitor, use it, then step back, then S. Found:
  **E did not step back** (Modernized). Only Space did; E, left mouse, W, A,
  S, C and Tab left Duke in the view, against the manual and the accepted
  D53 behavior. Measured cause: while the view is up Duke's script bit closes
  the modern-controls lease, and E reaches the game only through the lease
  (`interaction_ready()`), so none of the game's 20 action slots
  (`0x800d1440`) changed on E. The game's exit (`0x800427d0`) ends the view
  on any newly pressed action (`0x8001e070` mode 0), which Space's jump gave.
  Fixed: while Duke watches a camera (Modernized, in play, `+0x224` bit
  `0x20000000`), E is the game's Cross (`security_view_input_ready()`,
  `pc_input.cpp`). After the fix: 9 of 9 monitors (levels 0, 5, 9: subtypes
  39-41, 17-19, 11-13) watch, step back, and Duke walks 776-1102 units on S;
  E and Space step back; E tapped or held 1 s does not re-enter the view
  (4 s watched). Vanilla is not touched (the gate needs Modernized input).
- **The ending** (`movie_lab.py ending --kilt --credit-skip 20`, run
  `d22l-ending`): from level 29, CONTINUE, then VICTRY played to its end
  (33.8 s, 1.48 M sound frames mixed), KILT on the hardest difficulty (6.6 s,
  0.29 M), CREDIT (Escape after 20 s, 20.6 s of sound), then the title by
  itself; each clip once, 0 decode errors, 0 emulated MDEC decodes.
- **Teleports and portal exits**: not re-run in this job; D36P measured every
  pad and the portal exit by play and was user-accepted, and D36Q's level
  ends are the level-end lab above.

## Matrix

The campaign matrix's **Scripted** column ([note 330](330-d22e-campaign-matrix.md)):

| Idx | Level | Scripted sequences | Evidence |
| ---: | --- | --- | --- |
| 0 | TIME TO KILL | 3 security cameras; portal exit | A cameras (D22L), A level end (D22L), A portal by play (D36P), U (D53) |
| 1 | DUKE HILL | area exit | A level end (D22L) |
| 2 | MINER 69ER | area exit | A real exit, room 50 (note 330), lab skip (D22L) |
| 3 | GOLD AND GUNS | area exit | A level end (D22L) |
| 5 | OBEY OR DIE | 3 security cameras; portal exit | A cameras, level end (D22L), U (D53D) |
| 6 | FAMILY JEWELS | area exit | A level end (D22L) |
| 7 | RESISTANCE IS FEUDAL | area exit | A level end (D22L) |
| 8 | HOLY TERROR | teleporter exit | A level end (D22L), A (D36P) |
| 9 | PIG FACTORY | 3 security cameras; portal exit | A cameras (D22L), U (D53D, D22H2), lab skip for the exit |
| 10 | HOG HEAVEN | area exit | A level end (D22L) |
| 11 | LET THE GAMES BEGIN | teleporter exit | A level end (D22L), A (D36P) |
| 12 | BLOOD BATHS | 8 in-level teleporters; teleporter exit | A level end (D22L), A pads (D36P) |
| 27 | THE REAPER | boss kill exit | A level end (D22L) |
| 28 | WING'ED DEATH | boss kill exit | A level end (D22L) |
| 29 | MOLOCH THE GATEKEEPER | 4 in-level teleporters; boss kill exit; the ending movies | A level end, ending (D22L), U ending (D20L) |

## Limits

- A security camera's E step-back is measured offscreen; the user's play on
  the real display is the playtest. A pad's own use button reaches the game
  through the same Cross; not driven with a real pad here.
- Entering a camera with a drawn weapon takes E's stow first (D08J9), so
  the first E can stow and a second E watches; unchanged.
- The lab ends levels with its own routes; MINER 69ER's and PIG FACTORY's
  ends rest on D22H and the user's playthroughs.
- In-engine events that keep the player in control (MINER 69ER's earthquake
  and drill, boss behavior) are gameplay, covered by D22H and D22J.
- Two-player and the challenge stages are outside the campaign (D22N, V2).
