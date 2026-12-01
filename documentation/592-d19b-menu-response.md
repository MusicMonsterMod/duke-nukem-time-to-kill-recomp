# D19B - Menu response: measurements, even repeat, no lost taps

Job: [D19B](../jobs/menus-ui.md#d19b--responsive-modern-menu-navigation-and-transitions).
Status: Done (user-accepted 2026-12-01).
Builds on [D19C](142-d19c-menu-response.md) and [D19E](143-d19e-menu-closeout.md)
(the original menus), [D19J](150-d19j-title-menu.md) (our title pages) and
[D19H](147-d19h-pause-menu.md) / [D19I](148-d19i-menu-brightness.md) (our pause
pages).

## Where a menu press goes

Our pages (title main menu and its pages, OPTIONS and every settings screen,
the pause and death lists, LOAD / SAVE GAME) take their keys in
`game_menu_input`, called at every guest pad read (`input_pad`, about once a
field). A keyboard key-down is counted by the SDL event handler
(`note_menu_down`); a controller press is seen at the pad poll
(`game_menu_controller`). The page is drawn with the game's own calls once per
guest image: on the title at the view composition, every 6 fields (the attract
demo runs behind, so the 10 Hz frontend tick stays, D19C); over the paused game
at the pause dispatch, every 2 fields. Above 60 the title's images reach the
screen through the frame replay (in-betweens drawn from the newer image, D19C);
the paused game shows the guest's own images, each one 2 display flips after
it was drawn.

## Measuring it

`recomp/src/ttk/menu_latency.cpp` (diagnostics only) times every visible change
of our pages in four places: the press (event receipt, the poll that saw a pad
press, or a repeat step's due field), the read (the menu acting on it), the
first page drawn with it and the first present showing it. Each change bumps a
revision. The frame replay records the revision drawn into each captured image
and reports the present that first shows it; for presents of the guest's own
image (the paused game) the change counts as shown at the second display flip
after its draw. `render_replay` -> `plugin.frontend.latency` lists the last 32
changes. `game_menu` gains `tap_drops` (key-downs no page took, with the
reason) and `title_gap_taps`. `DNTTK_MENU_TRACE` (developer) logs key-downs,
tap reads and frontend state changes with their field.

Harness: `recomp/analysis/d19b-menus/m.py` (local): offscreen on the real GPU,
private profile and cards, port 9343, keys through the `DNTTK_TEST_INPUT` steer
file (turned into real SDL key events), stamped on the harness side with
`CLOCK_MONOTONIC_RAW` (the clock of SDL's performance counter). Taps of
25 / 40 / 70 ms at random phases (0.25-0.45 s apart), 2 s holds, wheel
notches, page changes. `vpad.py` adds a virtual Xbox 360 pad (uinput,
045e:028e) for the controller route through SDL; it is removed after the run.

## Baseline (before D19B, 120 Hz)

| Route | Press to screen, mean (range) | Taps | Held repeat |
| --- | --- | --- | --- |
| Title main menu, keyboard | 106 ms (70-127) | 15 of 16, then 23 of 24 | steps 70-86 ms; some images moved two rows, others none |
| Title, wheel | 109 ms (64-150) | 8 of 8 | - |
| Title OPTIONS open / back | 114 / 146 ms | - | - |
| Title OPTIONS rows | 111 ms (64-167) | 10 of 10 | - |
| Pause list, keyboard | 82 ms (72-105) | 16 of 16 | shown every 67 / 100 ms alternately |
| Pause OPTIONS open / rows / back | 95 / 83 / 103 ms | 10 of 10 | - |
| Title, controller | 97 ms (47-132) | 16 of 16 | none: one step in a 2 s hold |

Breakdown: the menu reads a key within a field of its arrival. Title: about
70 ms until the next tick's composition draws it, about 30 ms to the screen.
Pause: about 40 ms to the draw, about 44 ms to the screen (2 flips at 30
images a second).

## Faults found and fixed (`game_menu.cpp`)

- **Uneven held repeat.** The repeat ran on an 80 ms clock read at every pad
  read but drawn once per image. Over the paused game (images every 2 fields)
  the steps showed 67 and 100 ms apart in turn; on the title (6 fields) some
  images moved two rows and others none. Now: 21 fields (350 ms), then one
  step every 6 fields (100 ms), never two steps in one drawn image (a
  12-field fallback for screens drawn elsewhere, such as the statistics).
  6 fields is a whole number of images on both, so every step shows for the
  same time.
- **No controller repeat.** The controller path passed new presses only, so a
  held D-pad gave one step. The pad poll now keeps each controller's held
  D-pad and every menu read adds it to the held keys, so the D-pad repeats as
  the arrows do. An idle pad never cancels a keyboard hold; a pad that stops
  polling (unplugged mid-hold) is ignored after 30 fields.
- **A lost tap on the title.** When the frontend reopens its main menu (state
  6, at an attract-demo scene change) or a savestate restores the original's
  pages (8, 9), our page is not owned until the next tick's entry
  (`title_entry`) makes it ours again. A key-down read in that gap was
  dropped, and the guest's pad saw the key. Now, in that gap (under
  `title_entry`'s own conditions, at most 12 fields), the keys stay ours and
  the taps wait for the page.

## After (keyboard unless noted)

| Route | 60 | 120 | 180 |
| --- | --- | --- | --- |
| Title taps, mean (range) | 138 ms (86-184) | 99-131 ms per run (69-172) | 103 ms (67-128) |
| Title hold, shown intervals | 100 ms (83-117) | 100 ms (92-108) | 100 ms (94-111) |
| Pause taps | 89 ms (71-117) | 87 ms (77-108) | 79 ms (67-100) |
| Pause hold, shown intervals | 100.0 ms | 100.0 ms | 100.0 ms |
| Pause OPTIONS open / back | 110 / 101 ms | 71 / 69 ms | 73 / 68 ms |
| Title controller taps / hold | - | 95 ms, 16 of 16 / 18 steps, 100 ms apart | - |

- Taps: 16 of 16, 24 of 24 (the gap tap now carried) and 12 of 12, one step
  each. In three more 180 Hz runs of 24 taps with the trace, every key-down
  that reached the game moved the cursor exactly once and no tap was dropped
  after the menu opened.
- Run-to-run title means vary by about 30 ms: taps land at random phases of
  the 100 ms tick, 16-24 taps per run.
- Vanilla: the original main menu (state 7) appears and moves with the pad
  route; nothing of this applies there (Modernized only).
- `python3 -m unittest discover -s recomp/tests/local` (300 tests, 2 skipped)
  and `ttk-input-test` pass.

## Budgets

From the measurements, the menus answer at the guest's own image pace:

- Title pages: one 10 Hz tick plus the replay's lead, about 100-110 ms on
  average, 70-170 ms at worst at 120-180 (one tick more at 60, which has no
  in-betweens).
- Pages over the paused game: one 30 Hz image plus its 2-flip display, about
  80-90 ms, 70-117 ms at worst.
- A page change (OPTIONS, back) costs one image more when it waits for the
  guest's next tick (`pending_sub`): up to 170 ms on the title.

Nothing here changes the guest's pace, the attract demo or gameplay.

## Colours: beige headings, silver descriptions

After the playtest the user asked for the section headings of the settings
pages and KEY BINDINGS in the title red, and for descriptions in a colour
apart from the rows'. Both are project palettes laid over the lettering's own
palette by brightness, built each page from live VRAM (`say_recoloured`,
`art_flush`):

- **Headings: Stats beige** (the D20I LEVEL STATS values, the font picker's
  "Stats beige (project)", its steps in brightness order), at palette
  (1008,216) where the D19F2 silver was. A first try in Title red (the D43
  level title's ramp) did not suit the titles in the user's view.
- **Descriptions: Menu silver** (the D19F2 heading silver, neutral, apart from
  the rows' gold, the highlight's blue and the beige headings), at a new
  palette (1008,217). Row 217 read zero on the title, in OPTIONS and in play
  (`vram_peek`) before it was used. KEY BINDINGS now loads its palettes after
  its description.
- Ramps in `tools/local/draw_pc_prompt_icons.py` (`HEADING_RAMP`, `SILVER`,
  `DESC_CLUT`), written into `src/ttk/prompt_icons.inc` with `--inc`. Menu
  silver is added to the local D24A font picker
  (`research/TTK-UI-and-Font-Research.html`) as "Menu silver (project)".
- Offscreen shots: ADVANCED (CAMERA AND AIM, ACTION PERSPECTIVE in beige, the
  description in silver), CONTROLS and KEY BINDINGS (MOVEMENT beige, the
  description silver, scroll bar intact). The title and pause lists, which
  have no headings or descriptions, are unchanged.

## What remains (not done; options for a follow-up)

- **Pause pages one field sooner.** While our pages are up the world is
  frozen; ticking the paused loop every field instead of every 2 would cut
  about 30 ms (one read wait and one flip). Changes the pace of the paused
  loop (its own counters, the frame pacing): needs a decision and a check of
  everything the paused tick counts.
- **Title pages at the present rate.** Redrawing only our page's layer between
  guest ticks (the newest image's world, a newer menu) would bring the title
  close to the pause figures or better. A frame replay change (a menu layer
  apart from the captured image), not attempted here.
- **Harness limits.** Keys come through the steer file, read once per main-loop
  iteration; when the main loop stalled (a run at 49.8 fields a second while
  the harness polled `render_replay` twice a tap) one 25 ms tap never became a
  key event and one key-up came late enough to repeat. A real keyboard's
  events queue instead. Mouse menus are the wheel only (D19Z is Todo).
- Not seen on the real display; not measured: the death list, LOAD / SAVE
  GAME and the statistics screen (same input path, same repeat).
