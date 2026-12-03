# 604 - D19Z7 the menu cursor at the display rate

Status: Done, user-accepted 2026-12-03.
Job: [D19Z7](../jobs/menus-ui.md#d19z7---the-cursor-moves-at-the-display-rate).
Builds on [note 598](598-d19z3-menu-cursor.md) (D19Z3, the drawn dart) and
[note 593](593-d19z-menu-pointer.md) (D19Z pointer input and hotspots).

## What was wrong

The job assumed the menus present only when the guest delivers a picture.
Measured offscreen on the real GPU at 180 Hz, they do not: the frame replay
presents at the display rate on the title (179 presents/s while the frontend
draws 9.9 images/s) and over the paused game (180 presents/s, 30 new images/s).
D19Z3 already draws the dart on every present.

The dart's *position* was the slow part. `input_menu_cursor` returned the
pointer sample that `pointer_event` keeps from SDL motion events, and the
runtime pumps SDL events once per guest field (`sdl_vblank_present_body`,
60 Hz). When fields run back to back, as they do while presents are slow,
several fields pass with no new events. Under Xvfb with real X pointer
motion at about 640 Hz (XTest), the dart reached a new position only
23-26 times a second on the title and pause pages. That matches the user's
report of about 30.

## The change (`recomp/src/ttk/pc_input.cpp`)

- `live_pointer`: when the dart is drawn, it pumps SDL events and peeks the
  queued `SDL_MOUSEMOTION` events for the game window (`SDL_PEEKEVENT`, up to
  256), then draws the newest one. This is the method the late camera
  already uses (`input_live_look`), on the same thread. The events stay
  queued, so `input_event` still gets each one at the next field pump. Hover,
  clicks, drags and arming keep their event sample, at most one field older
  than the drawn position. Clicks use the button event's own position, so
  they never drift.
- It only runs on the thread that delivers SDL events (`event_thread`,
  recorded in `input_event`). On any other thread, or with no motion queued,
  the event sample is drawn as before.
- It does not read SDL's own mouse state (`SDL_GetMouseState`). The first
  attempt did, and it failed D19Z3's checks offscreen: test input arrives as
  pushed events that never update that state. Peeking the queue sees real
  and pushed motion alike.
- `DNTTK_MENU_CURSOR_LIVE=0` (developer) draws only the event sample.
  `render_replay` -> `plugin.frontend.game_menu.cursor_reads` reports
  `[live draws, event draws, draws at a new position]`.
- No framework or renderer change. The dart's draw is unchanged in both
  present paths (`gl_swap_with_osd`, `host_osd_draw_sdl`), and so is its GPU
  work: one textured quad per present, as in D19Z3. Vanilla never reaches
  this code (`cursor_context` requires Modernized).

## Evidence

Harness: `recomp/analysis/d19z-mouse/z7c.py` (local). Xvfb 1280x800, game
window 1024x576 (`VIDEO=x11`), Modernized at 180, private profile and cards.
An XTest thread moves the real X pointer in a circle about 640 times a
second. Presents are below 180 here because Xvfb renders with llvmpipe.

| Page | Build | Presents/s | Dart at a new position/s |
| --- | --- | --- | --- |
| Title (OPTIONS) | before (`DNTTK_MENU_CURSOR_LIVE=0`) | 102.9 | 23.6 |
| Title | after | 110.9-120.7 | 109.9-119.7 (every present) |
| Pause list | before | 147.1 | 26.0 |
| Pause list | after | 147.8 | 147.2 (every present) |
| Title, pointer still | after | 102-119 | 0 (no change without motion) |

- A temporary trace showed 45-84 motion events queued between field pumps,
  well under the 256 the peek reads. The field pump drained them every field
  (620-715 events/s handled).
- CPU cost: `live_pointer` took 36-44 us per present on average (max 222 us)
  with the pointer moving at about 640 Hz under Xvfb. Most of that is SDL
  translating X events that the field pump would translate anyway. GPU cost:
  no new GPU work (see above).
- D19Z3's `t12.py` (offscreen, real GPU): OpenGL 16:9 11/11 exact (title
  hover / normal / press / hidden after a key / re-armed, play, pause hover,
  KEY BINDINGS wait and after, RESUME). Software renderer 6/6 exact.
  Vanilla draws no cursor.
- Unit tests 316 pass (2 skipped). `ttk-input-test` passes.

## Harness notes

- On one route the dart stayed at the window's bottom-right corner over the
  pause list, in both builds: `t12`'s steer-file click starts play, and SDL
  relative mode stays on while `DNTTK_TEST_UNCAPTURED` forces the game's
  captured flag off. SDL then reports absolute XTest moves as relative motion
  clamped at the corner. A player cannot reach that state: the captured flag
  and SDL's relative mode change together, and pointer motion is ignored
  while captured. `z7c.py` therefore starts play by real hover and Enter.
- `t12.py` with the software renderer at `WW=1023` gives a 1022x577 window,
  and the texel checks miss in both builds (best state still right). At the
  default width (1023x576, as in note 598) it passes 6/6.
- The Xvfb title wait needs more than `m.py`'s 4 s after PRESS START.
  `z7c.py` waits 8 s and retries.

## Playtest

The user played the build on the desktop's real display and found the
cursor moving smoothly. User accepted.

## Not verified

- The death list, LOAD / SAVE GAME and the statistics screen were not
  measured. They use the same function and the same present path.
- Wayland (the TV PC) and Windows. The peek is plain SDL. The late camera
  runs the same code in play.
