# 605 - D19Z6 the Time to Kill cursor wherever a cursor shows

Status: Done, user-accepted 2026-12-03.
Job: [D19Z6](../jobs/menus-ui.md#d19z6---the-time-to-kill-cursor-wherever-a-cursor-shows).
Builds on [note 598](598-d19z3-menu-cursor.md) (D19Z3, the dart),
[note 599](599-d19z5-no-intro-cursor.md) (D19Z5, none over the intro) and
[note 604](604-d19z7-cursor-display-rate.md) (D19Z7, the live position).

## The report

In Modernized, the system arrow still showed on the loading screen after
CONTINUE on the statistics screen and when the backtick console opened. D19Z3
hid the system cursor only while a pointer menu was up; every other
uncaptured state showed it.

## The rule now

In Modernized, while the window has focus, the system cursor never shows.
Each situation shows the dart or nothing (`cursor_show` in
`recomp/src/ttk/pc_input.cpp`):

| Situation | Cursor | Why |
| --- | --- | --- |
| Boot screen, intro movies, the title's loading splash | none | D19Z5; a click still skips as Enter |
| PRESS ENTER, the title menus and every page of ours (pause, OPTIONS, LOAD / SAVE, death list, statistics, briefing) | dart | D19Z3, unchanged: hover, press, arming rule |
| Game over screen (mode 3, CONTINUE: after pause MAIN MENU or death QUIT TO MENU) | dart; our page (D19Z12 revision 2): CONTINUE lights blue under it, Enter or a click on it continues (no dart while a movie decodes there) | D19Z12 (2026-12-10) |
| Backtick console (over a menu or over play) | dart, drawn over the console | the console takes the mouse: drag selects, right click pastes, the wheel scrolls |
| Captured play | none | relative mouse |
| Uncaptured play waiting for a click to recapture (after the window regains focus) | dart (once the mouse moves) | the mouse is free and a click acts |
| Level loading screen (the radiation wheel: checked after a new game and statistics CONTINUE; any level load in the same state) | none | no pointer input; mode 1 while the play phase `0x800ce1b0` is not yet 2 |
| F7 savestate menu, runtime settings, rewind filmstrip | none | keyboard-only host pages (capture not allowed) |
| Any other original screen without pointer input (transitions, the statistics and death screens before our pages take them) | none | |
| Unfocused or minimized window | system | the desktop's own pointer |
| Vanilla | system | unchanged: the game never touches the cursor |

## Changes

- `pc_input.cpp`: `cursor_show()` replaces D19Z3's `cursor_context()`.
  `cursor_sync` hides the system cursor whenever the answer is not System,
  and is now also called on every host frame and on entering the F7,
  settings and rewind loops (`input_allow_capture`), on console open and
  close, and on focus changes. Before, those loops left the system cursor as
  the capture release had made it.
- The console's dart: the console takes the mouse events itself, so they
  never reach `input_event`. `console_pointer` draws the newest queued
  motion (D19Z7's peek), else SDL's own mouse state while the pointer is over
  the window; held is the left button. No hover state.
- `capture_now` forgets the pointer sample only when the capture succeeds.
  Before, a failed capture attempt reset it on every offer, so the dart
  could never show in uncaptured play.
- Framework (`recomp/patches/time-to-kill-accepted-source.patch`): the dart
  is drawn after the developer console in both present paths:
  `gl_swap_with_osd` (OpenGL) and `host_osd_draw_menu_cursor_sdl` (the
  software renderer, now its own function, called after the console).

## Evidence

Offscreen (`SDL_VIDEODRIVER=offscreen`, real GPU, private profile and cards,
test input uncaptured), `recomp/analysis/d19z-mouse/t16.py` (local): each
shot compared texel by texel with the dart at the pointer.

| Check | OpenGL | Software |
| --- | --- | --- |
| title menu | dart, exact | dart, exact |
| console over the title (top, lower edge) | dart over the console, exact | dart over the console, exact |
| new game loading screen (4 shots, pointer moving) | none | none |
| uncaptured play | dart, exact | not reached (see below) |
| console over play (2) | dart, exact | |
| pause menu | dart, exact | |
| statistics page | dart, exact | |
| CONTINUE loading screen (5 shots, phases 0 and 1) | none | |
| next level, uncaptured play | dart, exact | |

OpenGL 18/18. The system cursor trace (`DNTTK_POINTER_TRACE`) shows it hidden
once at the first pad read and never shown again in the whole run.

Under Xvfb with real X pointer motion and keys (XTest), no test input and real
capture (`z6x.py`, local): title dart; console over the title through SDL's
own mouse state, including the press state with the button held; captured
play none; console over captured play dart; after the console closes and
play recaptures, none; pause dart; after RESUME (recaptured) none. The two
title shots match the dart exactly 1-2 pixels from the XTest target (pause 1),
so they miss the scorer's exact position; the D19Z3 offscreen title checks
are exact.

Regressions: D19Z3's `t12.py` passes every check except `resumed`, which now
shows the dart because offscreen capture fails, so play stays uncaptured; the
Xvfb run covers the real recapture. D19Z5's `t13.py` passes (no cursor over
boot, intro and splash; six clicks reach PRESS ENTER; the dart there).
Vanilla (`t12.py vanilla`) draws nothing. Unit tests 316 (2 skipped),
`ttk-input-test`, and CI's nine runtime tests pass. The exported patch
applies to the pinned framework and reproduces the working tree.

## Found, not changed

The software renderer crashed (SIGSEGV) as play began in `t16`: a null GL
function in `bk_take` from `gl_set_lights` (the dynamic lights hook,
`dynamic_lights.inc`). It is outside the cursor path and not caused by this
change; the software checks above stop at the loading screen for that
reason. Filed as D41AE.

## Not verified

- The real display: the desktop at 180 Hz, the TV PC's scaled Wayland session.
- The F7 / settings / rewind pages and a real focus return to uncaptured play
  were not shot; they follow the rule by code.
- Windows.
