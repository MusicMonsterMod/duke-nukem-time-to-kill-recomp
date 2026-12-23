# D08G10: cheat review, pad codes and LEVEL SELECT

2026-12-23. Done, user-accepted. Modernized only; Vanilla keeps the original pause
screen and its 19 codes.

## What the disc has

The original pause handler (`0x800857e4`) calls the pad code reader `0x80083680`
once, from `0x80085a14`. It compares each new press with the 19 sequences at
`0x800c3d8c` (count `0x800c3ddc`, buffer `0x800dd758`) and jumps by case (table
`0x80016e38`). The message id goes to `0x800c3dd8`, its timer `0x800c3dda` is 900
(3 seconds), and sound `0x3000` plays. Our pause page replaces that handler
(D19Z12), so since then no code reached the game in Modernized: 0 of 19 in the
lab, against 19 of 19 in Vanilla.

The published tiny head enemies code (R1 x9, Right) is not in the table. The
disc's is R1 x3, L1 x3, R2 x3, Right. We take both.

| Effect | Address | Values |
| --- | --- | --- |
| Duke's head | `0x800c0bf4` | 4096 normal, 8192 big, 2048 tiny |
| Enemies' heads | `0x800c0bf6` | the same |
| Invisibility, Double Duke, invulnerability | player `+0x89c`, `+0x89e`, `+0x8a0` | 6000 (20 s) |
| The original's level row | `0x800bdea6` | not used by our menus |

Left out: 99 continues (ours are unlimited, D42) and the four movie selectors
(the console's `movies`).

## Pad codes

`cheat_codes.h` holds the words (`cheat_codes`), the codes (`pad_codes`) and the
matcher (`PadTyping`): the last ten presses, reset by Cross, Triangle, Circle,
Square or Start. `game_menu.cpp` feeds it from `controller_input` while the pause
list is up. A match waits for the next pause dispatch (`gameplay_tick`), where
`pad_cheat` (`cheats.inc`) runs the cheat as its word does, with the same
refusals; only the readiness check differs (`paused_identity_ready`). Its text
goes to the page, not to a notice. No word may begin with another word: typing
acts on the first whole one (tested).

## LEVEL SELECT

`dnlevels` or its pad code flips `level_select_on`, a host flag of this run. It is
not guest memory on purpose: a savestate would bring `0x800bdea6` back.

- `level_select_rows` (`level_select.cpp`) gives the rows from the game's own
  progression (D26D): each episode's levels, then its challenge stages. Hidden
  levels are not in it.
- `Page::Levels` and `Page::LevelAsk` in `game_menu.cpp`, on LOAD GAME's layout,
  with its keys, pad, mouse, wheel, scroll bar and menu-layer variants.
- In play YES runs RESTART LEVEL's way out with the travel of the console's
  `level` command pending (`level_travel_menu`), so the same loadout rules hold.
  On a stage's live death list it sets `death_travel`, as `dnscotty` does.
- On the title it sets the level choice (`0x800bdeaa`) and opens the difficulty.

The episode headings (user review: the first version's dimmed gold read as grayed
out) are the rows' own font, TTK Medium Italic, in the project's title red (note
374): font set 17 `list_heading`, drawn in the page's host overlay at the menu
font's size and letter positions. `DNTTK_LIST_HEADING=steel` (developer) shows them
in Console steel.

## Pictures

`tools/local/build_level_pictures.py` launches the built game privately, travels
to each of the 21 levels and photographs one of its vista spots
(`assets/atlas/vistas.txt`). Output: `build-local/ttk-levels.pack` (128x96 RGB,
774,248 bytes), read once by `level_picture`. Retail-derived, never tracked.
Without it the page shows names only. Launches start three seconds apart: two in
the same instant collide on one shared state file and one of them exits.

## Evidence

Offscreen, private settings and cards, player files unchanged.

- Modernized with a virtual gamepad: 15 of 15 codes act; LEVEL SELECT on, page,
  prompt, travel E1L1 to E1L2, and off again (27 checks).
- Death list to E1C1, a stage's live death list to E1C2 (9 checks).
- Title: row, page, difficulty and back to the same level, new game at E2L2.
- Loadout after the page's travel equals the console's `level e1l2`.
- A save made with the row on, loaded with it off: still off; and the reverse.
- Vanilla: 19 of 19 codes.
- 360 Python tests, `ttk-input-test`, `ttk-controls-test`.

Not checked: a physical gamepad, and the head sizes in every era.
