# D19Z - The mouse pointer in the Modernized menus

Job: [D19Z](../jobs/menus-ui.md#d19z---full-mouse-support-for-the-menu-ui).
Status: Done (user-accepted 2026-12-02). Follow-ups in the same family: D19Z1
(top-left Back control), D19Z2 / D19Z3 (custom cursor). Until D19Z3 the
system cursor is the pointer.

Builds on [D19](145-d19-game-menu.md) (our pages, drawn with the game's own
text and sprite calls), [D19B](592-d19b-menu-response.md) (where a menu press
goes), [D19F / D19F1](590-d19f-pc-prompt-icons.md) (prompts) and
[D19K](169-d19k-load-game.md) (the LOAD GAME image placed in the menu area).

## Design

**Hotspots drawn with the page.** Each Modernized page records, while it
draws, where its targets are, in menu units (the text call's own centered
space, `Geometry` x0 .. x0 + w, y0 .. y0 + h): rows, slider tracks, scroll
bar arrows and grooves, prompts and buttons. The list is swapped in when the
page finishes (`hot_begin` / `hot_end` in `draw_page` and `stats_flip`), with
the page, screen, first row and KEY BINDINGS wait state it was drawn for. The
pointer only uses a list that matches the page now on screen, so a stale list
from a page just left is never hit. Widths come from the game's own width
call (`fn_width`), so every target follows the text it covers; heights use
the lettering's height (small font 9, menu font 13 units) centered in its row
place, so neighboring rows meet without dead gaps.

**Window to menu units.** The presenter notes the picture rect of every
present that shows one, with the drawable size (`host_osd_note_picture`: GL
`pres_record`, and the SDL software path's logical presentation rect). The
input layer keeps the pointer as fractions of the window (points), so window
points, drawable pixels and HiDPI scaling cancel out. The menu area is the
4:3 rectangle of the picture's height, centered in the picture, as
`ttk_menu_thumb_image` places the LOAD GAME image; menu x = x0 + (X - ax) *
w / aw, y = y0 + (Y - py) * h / ph.

**Input (pc_input).** While uncaptured (menus, the title) and the console is
closed: motion updates the position; it counts as a move only once 8 window
points of travel have accumulated since the last menu key, pad press or
capture change (`pointer_disarm`). The warp motion SDL sends when capture
ends, or a hand resting on the mouse, therefore never moves the selection.
Left presses and releases are counted, with the first press's place. A right
press is a Back tap (as Escape). While KEY BINDINGS waits for a key, a left
press goes to the capture as before (it binds LEFT MOUSE) and its place is
kept (`input_captured_key_at`). The menu reads all of this at its usual pad
read (`menu_owns_keys`, `MenuKeys::pointer`).

**Behavior (game_menu `pointer_input`).**

| Pointer | What happens |
| --- | --- |
| Move over a row | It becomes the selection (the arrow keys' sound); title pages through a new `Cmd::Pick` |
| Press | Selects the row; on a slider sets the value at that point and starts a drag; on a scroll groove or thumb starts a thumb drag; on an arrow steps (held: the arrow keys' repeat) |
| Release over the hotspot pressed, same page | Acts: list rows confirm; settings rows take their next value (KEY BINDINGS link opens); prompts do their key (Cross confirm, Triangle back, Square default, CHANGE next value); DELETE asks |
| Wheel | Only scrolls: on a page with a scroll bar (over a slider too), scrolls the list a row a notch, the selection the row then under the pointer (pointer off the list: kept in view); on a page with no scroll bar, nothing |
| Right click | Back |
| Key or pad tap | The selection is the keys' again; prompts stop lighting and DELETE hides |

Settings keep their draft semantics: a click changes the draft; CONFIRM
applies and saves, CANCEL discards, as Enter and Escape do. Acting on release
over the same target and page means a click never acts on the page it opens,
and a RESUME or difficulty click has its button up before play recaptures
(capture resyncs bound buttons from SDL's live state, `resync_held`).

**Visible feedback and the mouse-only additions.** A hovered row is the
highlighted (blue) selection. A prompt under the pointer has its label blue
(the game's prompt helper replaced by ours for that prompt, same art). LOAD
GAME and SAVE GAME show DELETE (dim, blue under the pointer) under a used
slot's details while the mouse is in use: the Delete key's DELETE SAVED
GAME:, NO first. KEY BINDINGS while waiting: a click on CANCEL cancels; a
click anywhere else binds that button, so LEFT MOUSE stays bindable. A held
left click is Enter on the intro and PRESS START (the original frontend's
screens), through the same latch as Enter.

**Settings sliders (2026-12-02).** Every settings slider is laid out as the
rows around it: label with a colon in the label column, the bar from the
value column, its value just after it, all bars ending clear of the scroll
bar. FIRST-PERSON FOV and CAMERA DISTANCE, the fine-stepped ones, put a wide
bar on the line under their label instead (three row places). The settings
scroll bar counts first rows (`settings_max_top`), so the thumb reaches the
end with the list.

## Page inventory

| Page | Rows | Other targets | Mouse-only check (offscreen) |
| --- | --- | --- | --- |
| Intro, PRESS START | - | click = Enter | 6 intro clicks and one PRESS START click reached the main menu |
| Title main menu | 4-5 items | CONFIRM | hover moved the cursor (2, 0, 3); OPTIONS click opened OPTIONS |
| Difficulty | 4 | CONFIRM, RETURN | hover moved the guest cursor (2, then 1); click started the level |
| TWO PLAYER OPTIONS | 4 (click: next value) | CHANGE, CONFIRM, CANCEL | two clicks on TIME: 5 to 15 minutes; hover row 3; CONFIRM to character select |
| Character select | player 1's row | CHANGE, CONFIRM, CANCEL | click changed player 1's character (0 to 1); CANCEL back |
| OPTIONS (title, pause) | 5 | CONFIRM, CANCEL / RETURN | every page opened by click |
| SOUND, CONTROLS, DISPLAY, GAMEPLAY, ADVANCED | every row | sliders, scroll bar, 4 prompts, DEFAULT | MASTER dragged to a quarter; ADVANCED thumb dragged to the end (top 37), up arrow; CANCEL and right click back |
| KEY BINDINGS | every action | scroll bar, CHANGE, RETURN, DEFAULT; CANCEL while waiting | CANCEL click kept JUMP's key; a click elsewhere bound LEFT MOUSE (FIRE moved to SPACE); DEFAULT, YES restored; thumb drag |
| RESTORE DEFAULT KEYS?, QUIT prompts | YES, NO | CONFIRM, CANCEL | MAIN MENU: hover YES, click NO |
| Pause list | 7-8 | CONFIRM, RESUME | hover every row; RESUME click unpaused and released the menu |
| MISSION BRIEFING | - | RETURN | RETURN click |
| Death list | 4 (or 2) | CONFIRM | hover; LOAD GAME click |
| LOAD GAME / SAVE GAME | 9 slots | scroll bar, CONFIRM, RETURN, DELETE | save to slot 1 and 2, OVERWRITE YES, DELETE then YES |
| LOAD THIS GAME? | - | CONFIRM, CANCEL | CONFIRM click loaded the slot and play resumed |
| OVERWRITE THIS SAVE?, DELETE SAVED GAME: | YES, NO | CONFIRM, CANCEL | YES clicks |
| Statistics | CONTINUE, SAVE GAME | CONFIRM | SAVE GAME, RETURN, CONTINUE started the next level |

Exceptions, resolved:

- **LEVEL** on the title main menu (shown only with the original's debug level
  choice) changes its level with Left / Right only; a click starts it.
- **Clearing a binding** (Backspace while KEY BINDINGS waits) has no mouse
  route; DEFAULT restores all keys. Not needed to finish menu use.
- **The original screens** that Modernized no longer shows (the original
  CONTROLLER layout, the memory card SAVE page of a Vanilla-state statistics
  screen) keep their pad keys.
- **Player 2** on character select is the second controller's, as before.
- **The death scene** (D42) opens its list with the USE binding (E, or a
  mouse button bound to it), as play input; the list itself is mouse-operable.
  Pausing from play stays Escape.

## Evidence

- Harness `recomp/analysis/d19z-mouse/` (local, not tracked): `m.py` drives
  the pointer through the `DNTTK_TEST_INPUT` steer file (`ptr=X,Y`, `lmb`,
  `rmb`, turned into real SDL motion and button events) and reads the
  hotspots from `DNTTK_POINTER_TRACE` layout lines; offscreen on the real GPU,
  private profile, cards and savestate slots, port 9344. `t2.py` (title
  OPTIONS pages), `t3.py` (difficulty, pause, KEY BINDINGS, SAVE / DELETE,
  RESUME), `t4.py` (TWO PLAYER, character select, briefing, QUIT prompt,
  death list, LOAD, statistics), `t5.py` (clicks through the intro, 21:9),
  `t6.py` (Vanilla). `shots/*-boxes.png` outline every hotspot on the
  screenshot: every target covered its text, slider and prompt at 16:9
  (1024x576, title and gameplay 512x240 guest screens, statistics 320) and
  21:9 (1024x438).
- Vanilla: clicks on the intro and PRESS START, and moves, left and right
  clicks over the original main menu changed nothing (state 7, cursor 0);
  no pointer trace (the pointer code sits behind the Modernized checks).
- `ttk-input-test` D19Z block: travel arming, key disarm, press / release
  places, right click Back, capture place, the PRESS START click latch.
- Unit tests 300 pass (2 skipped). The framework part (picture note) is in
  `recomp/patches/time-to-kill-accepted-source.patch`, which applies to the
  pinned framework.

## Not verified

- The real display: the user's mouse feel, the system cursor over the
  picture, fullscreen (borderless and exclusive) and windowed resizing.
- HiDPI / scaled Wayland (the TV PC): the mapping works in window fractions,
  but has not been seen on a scaled screen.
- The SDL software renderer's picture note (BACKEND SOFTWARE); written, not
  run.
- Click-through after RESUME on a real capture: by construction the button is
  up before play recaptures; offscreen runs have no real capture.
