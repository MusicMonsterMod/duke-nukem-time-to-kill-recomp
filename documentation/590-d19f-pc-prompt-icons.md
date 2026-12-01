# 590 - D19F PC prompt icons

Modernized menu prompts show the PC keys the menus answer to (D19D) instead
of the PS1 buttons. Vanilla and the PLAYSTATION choice keep the originals.

## The art

`recomp/assets/ui/prompts/` holds 24 icons drawn by
`recomp/tools/local/draw_pc_prompt_icons.py`. Every pixel is computed there:
no disc art is read, so the set is tracked original project art. The style
was measured from the disc's prompt sprites (HUD sprite table `0x800c43b4`,
cells and palette in `/DATA/FONTS.RAW`):

- 16x16 cells; the round buttons are 15x15 with a near-black `#080808`
  outline and a one-pixel shadow to the bottom right;
- an eight-step grey ramp `#41`-`#9c`, lit from the top left, with a faint
  grain;
- a flat one-pixel legend in one bright colour; 11 colours a sprite;
- Up/Down (SELECT) is a flat three-grey shape with no outline; CHANGE is a
  separate record of it turned sideways.

The PC set: keycaps with a lit face and a shaded skirt, legends in the colour
of the PS1 button each key replaces (Enter cyan like Cross, Escape green like
Triangle, V pink like Square, C red like Circle; white for keys with no PS1
counterpart), the Up/Down and Left/Right pairs in the original's flat three
greys, mouse buttons and the wheel, and a keycap that widens for names (TAB,
F7, F11, CTRL, PGUP, SHIFT; Escape and Delete are 18x16). Named keys use the
tracked CC0 3x5 Microfont. The whole set uses 15 colours. The user chose
this set (legend variant A) after a side-by-side review.

## Which key each prompt shows

| Record | PS1 button | Prompts | PC icon |
| --- | --- | --- | --- |
| 4 | Triangle | CANCEL, RETURN, RESUME | Escape |
| 5 | Circle | Circle actions | C |
| 6 | Cross | CONFIRM, CHANGE on KEY BINDINGS | Enter |
| 7 | Square | DEFAULT, SAVE | V |
| 11 | Up/Down sideways | CHANGE | Left / Right |
| 12 | Up/Down | SELECT, the list scroll marks | Up / Down |

## Runtime path

No new hook and no regeneration: the generated code and the savestate
identity are unchanged.

- **The original's prompts.** All 69 call sites of the prompt helper
  `0x8008411c` (title states, pause, death, statistics, OPTIONS, GAME
  SETTINGS, SOUND, difficulty, two player) draw the button with the sprite
  routine `0x8008b678` and then the label with the text routine `0x8008b454`,
  which the menu already hooks. At the text entry with return address
  `0x800841a8`, `s0` is the record index * 16, and the button is the last
  40-byte packet of the ring at `0x800d67a8`.
- **Our own pages.** `Guest::prompt` and the three scroll-mark calls do the
  same right after their sprite call.
- **The swap** (`Guest::pc_icon`, `recomp/src/ttk/game_menu.cpp`): the packet
  must be a POLY_FT4 (code `0x2c`) with the record's own palette. Its UVs and
  palette move to the PC cell; an 18-texel key widens the quad to the left,
  so the gap to its label stays the original's. Then a CPU-to-VRAM load of the
  cell and the palette, followed by a texture-cache clear, is built in the
  same ring and linked into OT slot 0 with `0x8002bc18`, after the button, so
  the GPU runs it first. This is the D08A7 gadget-art method: nothing in VRAM
  has to survive a level load, a savestate or a redraw worker.
- **VRAM.** Cells at rows 54-69 of the HUD sheet: Escape at x 995 (5 words),
  C 1000, Enter 1004, V 1008, Left/Right 1012, Up/Down 1016, ending before
  the D19U2 health-cross copy at 1020. Palette at (1008, 213); row 212 is the
  D08A32 ammo icon's. A live survey with PLAYSTATION icons (title menu, 20 s
  of level play, pause) read every word of the block and the palette row as
  zero, so the game does not use them. The first draft's palette row 212 was
  found that way.
- **The gate** `pc_prompts()`: the Modernized menus are enabled (identity
  checked) and `DNTTK_PROMPT_ICONS` is not `playstation`. It is read live, so
  a confirmed menu change applies at once.

## Setting

OPTIONS > CONTROLS > PROMPT ICONS: KEYBOARD (default) or PLAYSTATION. It is
profile schema 86 `prompt_icons`, `run.py --prompt-icons`, and
`DNTTK_PROMPT_ICONS` (`playstation` in Vanilla). D19F1 will add an automatic
choice that follows the last device used.

## Evidence (2026-12-01, dev build, offscreen lab runs on private settings and cards)

- Keyboard: the title menu, OPTIONS, SOUND (original handler), CONTROLS
  (CHANGE and DEFAULT), CHOOSE DIFFICULTY LEVEL (original), the pause menu
  and MISSION BRIEFING all show the PC keys, pixel-exact against the PNGs.
- PROMPT ICONS changed to PLAYSTATION and confirmed: the next page shows the
  PS1 buttons.
- Vanilla: the original pause screen shows its PS1 buttons; no write to the
  block.
- `python3 -m unittest discover -s recomp/tests/local`: 298 tests OK
  (PcPromptIcons: the PNGs are the generator's drawing, the tables equal
  them, the cells fit the block; PromptIconsTest: migration, flag, env and
  Vanilla).

Not yet covered: the real display at 180 Hz, the death screen and the
statistics screen (same helper path), a Delete prompt on LOAD GAME, and
controller prompts (D19F1).
