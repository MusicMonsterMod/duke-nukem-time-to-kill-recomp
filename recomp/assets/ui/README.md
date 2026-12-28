# UI art

Interface art made for this project, plus openly licensed third-party art in
`fonts/` (each with its own license and `SOURCE.md`).

| Third-party | License | Used for |
| --- | --- | --- |
| `fonts/microfont/` 3x5 Microfont by nimaid | CC0 1.0 | Inventory switcher digits and `%`, generated into `ttk-inv-digits.pack` by `tools/local/build_ttk_inv_digits.py` in every build (D24A; replaced the Duke Nukem 3D THREEBYFIVE digits); also the D08A5 mission row's "MISSION" and count, as font sets 9-11 of `ttk-fonts.pack` |
| `fonts/anton/` Anton and `fonts/barlow-condensed/` Barlow Condensed SemiBold Italic | OFL 1.1 | The title and text of the first start's window, drawn into `setup/letters.png` by `tools/local/build_setup_art.py` (D24) |

## Original art

Interface art by **MusicMonsterMod**, made for this project. None of it is taken or derived from Duke
Nukem 3D or from the Time to Kill disc, so it is tracked here and distributed
with the repository under its license (see `LICENSE`).

| File | Size | Used for |
| --- | --- | --- |
| `item-frame.png` | 25x23 RGBA | The inventory switcher's selection frame until D08A60 (D24A); still in the icon pack, no longer drawn (`src/ttk/hud_frame.h` paints the strips' metal). It replaces the Duke Nukem 3D tile 20 frame, drop-in, through `tools/local/build_ttk_inv_icons.py` (pack entry kind 1) |
| `items/` (21 PNGs + `items.json`) | 16x16 RGBA | Mission item, key, keycard and steroids icons (D24A), the TTK-style open art for the mission item inventory and the steroids HUD icon. The D08A5 mission row uses them through `ttk-mission-items.pack` (`tools/local/build_ttk_mission_items.py`, every build), inside the D08A60 frames (`src/ttk/hud_frame.h`). `items.json` maps each of the 15 mission items, steroids and the medkit to its file, the game's object types and levels; the seven keycards share one drawing, and Torn Paper shares Scrap of Paper's. The medkit gadget icon (D08A7): `gadget-medkit.png` in the inventory switcher (through `tools/local/build_ttk_inv_icons.py`) and its 15-color reduction `gadget-medkit-15col.png` in the HUD box, compiled into `src/ttk/gadget_hud.inc` (`tests/local/test_ui_art.py` keeps them equal). Portable steroids (D08A4): `hud-steroids.png` in the switcher and its 15-color reduction `hud-steroids-15col.png` (`tools/local/reduce_icon_15col.py`, deterministic; the test re-derives it) in the HUD box |
| `security-monitor/` | `tv-atlas.png` 256x256 RGBA, `camera-overlay-frame.png` and `camera-overlay-light.png` 1600x1200 RGBA, Photon Studio sources `tv-atlas.photon` and `camera-overlay.photon` | D53 security monitors (SECURITY MONITORS: DUKE 3D). The TV atlas (bezel, glass screen with the cursor off and on, side plastic, recess wall) is painted in the style and colors of Duke Nukem 3D's security screen and monitor bezel as original pixels: no tile is copied. `make_tv_layers.py` paints the layers into `sources/`, `assemble_atlas.py` assembles them in Photon. The camera frame (corners, REC, record light) follows Duke 3D's placement. All are packed into `ttk-security-monitor.pack` by `tools/local/build_ttk_security_monitor.py` in every build |
| `setup/` (2 PNGs) | `background.png` 960x540, `letters.png` 2048 wide, gray and alpha | The first start's window (`src/ttk/setup_ui.cpp`, D24): scorched metal, and its letters from the two open fonts above. Drawn by `tools/local/build_setup_art.py`, which also writes `src/ttk/setup_letters.inc`; the disc is not read yet when this window shows |
| `prompts/` (72 PNGs + `icons.json`) | 16x16 RGBA (named keys 18-26 wide; D19AG device icons 20x13), 15 colors | D19F PC prompt icons in the style of the disc's PS1 prompt buttons: Enter, Escape, Backspace, Delete, Space, the Up/Down and Left/Right pairs, the four arrow keys, X, C, Z, V, F7, F11, TAB, CTRL, SHIFT, PGUP and the left, right and wheel mouse buttons; D19F1's Xbox set (`xbox-a/b/x/y`, round buttons in the disc buttons' shape with one-pixel letters in the Xbox colors, and the `xbox-dpad-ud/lr` D-pads); D19AG's gamepad-list pieces: the KEY BINDINGS row's device icons (`dev-keyboard`, `dev-ps1` the original PlayStation pad, `dev-xbox`, `dev-switch` the Xbox shape with a gray face-button diamond), `ps-`, `xb-` and `nx-` (Switch Pro) shoulders, triggers, stick clicks, SELECT / START, VIEW / MENU, + / - and the Switch letters, and the shared `dpad-*`, `lstick-*` and `rstick-*` glyphs. Every pixel is drawn by `tools/local/draw_pc_prompt_icons.py --assets` (no disc art is read; named keys use the CC0 3x5 Microfont); `--inc` compiles the six the menus use (Escape, C, Enter, V, Left/Right, Up/Down, and the six Xbox ones in the same cells with their own palette) into `src/ttk/prompt_icons.inc` as 4bpp cells and one palette, plus the Switch Pro prompt set in those cells and every D19AG piece with its own palette. `tests/local/test_ui_art.py` keeps the PNGs, the generator and the tables equal |
| `menu/` (13 PNGs) | track 16x6, knob 12x12, scroll pieces; 16 colors | D19F2 settings-page sliders and scroll bar: the track (filled in the menu lettering's gold, the highlighted row's blue by palette swap, an empty groove), caps, a knob that redraws the title's radiation disc at 12x12 (original pixels), and a scroll bar whose ends are the D19F Up/Down keys. Drawn by `tools/local/draw_pc_prompt_icons.py --assets`, compiled by `--inc` into `src/ttk/prompt_icons.inc` (one HUD-sheet block, rows 96-107 from x 993; palettes 1008,214-215; the silver heading ramp at 1008,216). `tests/local/test_ui_art.py` keeps them equal |
| `cursor/` (3 PNGs + `cursor.json`) | 11x15 RGBA, 1-bit alpha | D19Z2 menu mouse cursor (approved 2026-12-02, note 597): the font dart, an upright notched pointer drawn in TTK Big Italic's style and colored by index with the font picker's Stats red, with the picker's navy drop shadow; `font-dart-normal/hover/press.png`, hotspot (0, 0) on the menu's texel grid (picture height / 240). Every pixel is drawn by `tools/local/draw_menu_cursors.py --assets` (no disc art read); `cursor.json` holds the spec and the index grids. `tests/local/test_ui_art.py` keeps them equal. Installed in game by D19Z3 |
| `crosshair.png` | 9x9, 2 colors (lime `#80ff00` and transparent) | Modernized view crosshair. Its pixels are compiled into `src/ttk/weapon_aim.cpp` (`k_crosshair`, ARGB); `tests/local/test_ui_art.py` keeps the two equal. It replaced the EDuke32 CROSSHAIR tile 2523 (yellow) |

### Complete original-design inventory

The local TTK Font Picker's original-art, mission-item, gadget, power-up,
used-tick and challenge-item sections document **17 distinct designs**:

- Inventory selection frame and crosshair (2).
- Mission items and keys (8): shared keycard, skeleton key, red/blue/green
  energy crystals, Scrap of Paper (also Torn Paper), Old Note and Family Jewel.
- Medkit and steroids (2).
- Invincibility, invisibility and Double Duke power-up icons (3).
- Challenge-item icon and used-item green tick (2).

The `items/` directory contains 15 of these designs as primary PNGs plus six
15-color HUD reductions, for 21 PNGs. The frame and crosshair live one level
above it. Palette reductions and retained full-size variants in `items/16px/`
are variants, not additional designs. `items.json` maps the shared drawings to
21 named mission items, gadgets and power-ups; the used tick is a separate
status overlay. The older mission/gadget description above does not exhaust
the collection: the three power-up icons and challenge-item icon also have
15-color HUD reductions.

Disc-derived art (fonts, HUD icons, buttons) is never stored here. The build
extracts it from the player's own disc.
