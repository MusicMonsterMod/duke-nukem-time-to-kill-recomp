# 597 - D19Z2 menu cursor design

Status: Done, user-accepted 2026-12-02: the font dart in Stats red.
Job: [D19Z2](../jobs/menus-ui.md#d19z2---design-a-time-to-kill-mouse-cursor).
Implementation follows in
[D19Z3](../jobs/menus-ui.md#d19z3---implement-the-approved-custom-menu-cursor).

Design only: no runtime code, input or cursor changes. The Modernized menus
still show the system cursor (note 593) until D19Z3 installs this one.

## Decision

The user chose the **font dart in Stats red**: the notched dart's upright
shape drawn in TTK Big Italic's style, colored by index with the font
picker's Stats red, as the menu lettering would be. The approved art and its
spec are tracked in `recomp/assets/ui/cursor/` (below).

## Pixel grid

The menus draw on the 512x240 guest screen, but D19Z maps the pointer into
the 4:3 rectangle of the picture's height, and the menu art in that rectangle
has square texels: the prompt buttons measure 2.4 x 2.4 screen pixels per
texel in a 1024x576 capture (576 / 240). The cursor grid is therefore the
320x240 menu area: **one cursor texel = picture height / 240**, the texel of
the lettering (menu font 13 texels tall, small font 9) and of the 16x16 prompt
icons.

| Picture height | Exact texel | Whole texel | Arrow (15 texels with shadow) |
| --- | --- | --- | --- |
| 720 | 3.00 | 3 | 45 px |
| 900 | 3.75 | 4 | 60 px |
| 1080 | 4.50 | 4 | 60 px |
| 1440 | 6.00 | 6 | 90 px |
| 2160 | 9.00 | 9 | 135 px |

## Candidates

Drawn by `recomp/tools/local/draw_menu_cursors.py` (original pixel art, no
disc art read). It imports the D19F prompt icons' outline color and gray ramp,
and the shading follows them: lit from the top left, bright top and left rims,
dark bottom and right rims. Every color comes from an existing project ramp:
the font picker's Gold (menu lettering) and Blue (highlighted row), the prompt
icons' eight grays, the font picker's Menu silver (the steel arrow's hover),
Stats beige and Stats red, its navy drop shadow, and the Modernized
crosshair's lime. No new color was added, so the font picker needs no new
entry.

| Design | Size with shadow (texels) | Hotspot | States |
| --- | --- | --- | --- |
| Gold arrow (first recommendation) | 11x15 | (0, 0) | normal, hover (lit gold), press (darker) |
| Palette arrow | 11x15 | (0, 0) | the gold arrow as shading levels, swapped through any font picker palette |
| Palette dart | 9x13 | (0, 0) | the notched dart as shading levels, swapped like the palette arrow |
| Italic dart | 14x15 | (4, 0) | the notched dart in TTK Big Italic's style (lean, outline, shading, navy drop shadow), in the font's palette indices |
| **Font dart (chosen, in Stats red)** | 11x15 | (0, 0) | the palette dart's upright shape in the italic dart's Big Italic style; normal, hover (+2 levels), press (-2) |
| Gold arrow, compact | 9x13 | (0, 0) | as above |
| Steel arrow | 11x15 | (0, 0) | normal (prompt-button gray), hover (Menu silver), press (darker gray) |
| Notched dart | 9x13 | (0, 0) | as the gold arrow |
| Pointing glove | 17x17 | (5, 0) | normal, hover, press (finger one texel shorter), drag (fist) |
| Crosshair (study) | 9x9 | (4, 4) | normal only: `recomp/assets/ui/crosshair.png` itself, at its in-game scale |

The palette arrow and the palette dart are the gold arrow's and the notched
dart's shapes and shading stored as levels
(`cursors.json` `levels`: 0 clear, 1 outline and shadow, 2 and up the fill,
dark to light). One dropdown swaps both. The page swaps any TTK font picker palette in the way the
picker swaps the item frame: the palette's steps sorted by brightness (the
black key dropped), the second-darkest one for the outline and shadow (one
step above the darkest, so the edge is not the palette's blackest color), the
fill levels spread over the ramp. Body, outline and shadow therefore change
together; with Gold the outline is a dark brown from the ramp, not `#080808`.

The italic dart is drawn in TTK Big Italic's own palette indices (index 1 the
outline, 2-13 the fill: bright top surfaces, darker sides and bottom, the
letters' pixel texture) with the font picker's one-pixel navy drop shadow
(12, 12, 24). Its left edge leans down-left about one texel every three to
four rows, like the letters. The page applies the chosen palette by index,
exactly as the font is colored, so palettes stored light to dark (Silver,
Khaki, Steel) invert it as they invert the letters. `cursors.json` keeps its
grids as `font_levels` (16 marks the shadow). The font dart is the same style on an
upright silhouette: a vertical left edge, the right edge at 45 degrees to an
eight-texel wing, a deep notch and a three-row spur (the notched dart's
head-to-spur proportion; a four-row spur read as a plain triangle). Its outline
caps the tip with three texels (one either side of the point), and two texels
above the cap's left end make an even point where the left edge ends.

Every candidate except the crosshair also has a `hover-blue` variant, for
comparison only. A hovered row already turns blue, so a blue cursor would sit
on blue lettering; the lit gold stays distinct from it.

A first glove drawing, with the bare finger centered over equal knuckles, read
as an offensive gesture. It was redrawn on the conventional pointer-hand
layout: the finger on the thumb side, the folded fingers stepping down to the
right, and a fingerless black glove over the palm.

## Approved design and specification

- **Art:** `recomp/assets/ui/cursor/font-dart-normal.png`, `-hover.png` and
  `-press.png`, 11x15 texels with the shadow, drawn by
  `recomp/tools/local/draw_menu_cursors.py --assets`. `cursor.json` holds the
  spec and the three index grids (0 clear, 1 outline, 2-13 the fill's palette
  index, 16 the shadow) so D19Z3 can draw or recolor them.
  `tests/local/test_ui_art.py` keeps the PNGs and the spec equal to the
  generator.
- **Shape:** a vertical left edge rising to a two-texel point over a
  three-texel cap, the right edge at 45 degrees to an eight-texel wing, a deep
  notch and a three-row spur.
- **Colors:** the font's indices through Stats red
  (`280400 ... f45c40`, index 1 the outline), with the font picker's navy drop
  shadow (12, 12, 24), one texel down-right. Fill: bright top surfaces,
  darker sides and bottom, the letters' pixel texture; the left edge evened
  out (step corners without the top highlight, a smoothed left band, edge fill
  floored at level 4 in normal).
- **Hotspot:** texel (0, 0), the point's left texel. In screen pixels, that
  texel's center (whole scale n: `(n / 2, n / 2)`).
- **Transparency:** 1-bit. Every pixel is opaque or clear.
- **States:** normal; hover over any D19Z hotspot (row, slider, scroll piece,
  prompt, DELETE, device icon), two levels brighter; press while the left
  button is held, two levels darker. There is no busy, text or drag pointer.
- **Scaling:** drawn by the game, the cursor follows the menu exactly (menu
  texel = picture height / 240, nearest sampling): 11x15 texels is 50x68 px at
  1080p. As an OS cursor (an SDL color cursor), whole pixels:
  `n = round(drawable height / 240)`, halves rounding down, minimum 1, from the
  drawable pixel height (not window points) on HiDPI, rebuilt on resize and
  DPI change.
- **Visibility (proposed for D19Z3):** hidden while KEY BINDINGS waits for a
  key, and after a menu key or pad press until 8 points of mouse travel (the
  D19Z arming rule). Hidden in captured gameplay.
- **Who draws it (for D19Z3):** three paths exist.
  1. A guest sprite in the menu's own picture, the way the D19F prompt icons
     are queued. It is exactly on the menu grid, but it moves only when the
     game draws a frame.
  2. The host overlay, the way the console, the mission row and card, the item
     switcher and the view crosshair are drawn: an ARGB image composited over
     the picture on every present (`gl_swap_with_osd` through
     `gl_draw_osd_image`, the SDL path through `host_osd_draw_sdl`). It sits on
     the menu grid when scaled to picture height / 240, follows the display
     refresh (180 Hz with the redraw workers), and reads the latest pointer
     position at each present, at most one present behind.
  3. An SDL color cursor (the OS cursor plane): no lag, but whole-pixel
     scaling only.

  Path 2 is the likely D19Z3 route: no OS cursor-plane exposure, true menu
  texels, and the same code as the crosshair.
- **D19Z3 risk:** a custom OS cursor still uses the hardware cursor plane. The
  D19Z4 light square (note 557) appeared when that plane sat over a scaled
  primary plane, so check a custom cursor on the TV PC's scaled Wayland
  session.

## Study: the crosshair as the pointer (EDuke32)

EDuke32 draws no cursor art in its menus. At the end of `M_DisplayMenus`
(`source/duke3d/src/menus.cpp`) it draws the CROSSHAIR tile at the mouse
position with `rotatesprite_fs_alpha(x, y, 65536, 0, CROSSHAIR, 0,
CROSSHAIR_PAL, 2|8, CURSORALPHA)`. Without the top-left flag the tile is
centered, so the hotspot is the crosshair's middle. `menus.h` 497-513 holds the
fade: `CURSORALPHA` starts 85/255 translucent; 90 ticks (0.75 s at 120 Hz)
after the last mouse activity it fades by 2 per tick, and at
`M_MOUSETIMEOUT` (210 ticks, 1.75 s) the pointer is gone and mouse hover stops
counting. Scripts can substitute a tile through `EVENT_DISPLAYCURSOR`;
`names.h` defines an unused `MOUSECURSOR` tile 2488.

The approach costs almost nothing: no art, one sprite, and the fade keeps it
out of the way. It was not chosen:

- A centered open cross has no tip, so a click on a 6-texel slider track or a
  16-texel scroll key is ambiguous.
- Thin single-color strokes vanish over busy frames (LOAD GAME) and bright
  scenes, more so at about 67% opacity.
- It reads as aiming: over the pause menu it looks like the view crosshair
  left on.
- It has no hover or press state.

The review page shows the study with our own in-game crosshair
(`recomp/assets/ui/crosshair.png`, the same pixels) at its in-game scale,
max(2, picture height / 480) screen pixels a texel (`host_osd.h`), centered on
the pointer and always shown, without EDuke32's fade.

## Evidence

- Private review page (artifact): every candidate is usable live over
  six local captures (title menu, pause over the street, LOAD GAME, DISPLAY
  with the scroll bar, SOUND with sliders, a bright scene). Hover, press and
  drag respond to the real D19Z hotspot rectangles, recovered from the D19Z
  `*-boxes.png` captures. Includes exact or whole-pixel scale, game-drawn or
  OS-cursor drawing, snap to texels, the D19Z hide-until-travel rule, and
  1:1 previews at 720p, 1080p, 1440p and 4K over dark, busy and bright
  backgrounds. In a narrow viewer pane the stage, and therefore every cursor,
  shrinks with the picture (a texel of about 1.5 px), so the page has a
  full-screen stage (true in-game size for the monitor) and a 4x loupe.
- Local, untracked: `recomp/analysis/d19z2-cursor/` (candidate PNGs,
  `cursors.json`, contact sheet, the page sources and builder).

## Research: cursors in other games

Part 2 of the review page is a research gallery of 66 real cursors, grouped
by design idea, each usable on the menu stage at its own game's scale. The
cursors belong to their games and mods: they are shown for research only,
never used or tracked here. Sources:

- Extracted from games installed on the desktop: the GZDoom and UZDoom base
  and `game_support.pk3` sets (Doom's rabbit head, Heretic's gauntlet, Hexen's
  blood X, Strife's Sigil, Chex), Brutal Doom, Selaco, Strife and Strife:
  Veteran Edition, Duke 3D tiles (the spinning nuke selector, the crosshair),
  the BuildGDX menu cursor (tile 9217 in each game's resource pack: Powerslave
  sword, Seven Paladins dagger, colored arrows for Duke 3D and its add-ons,
  Blood, Redneck Rampage, Shadow Warrior, TekWar, Witchaven), Unreal Gold's
  UWindow set (arrow, hand, wait, move, resize; hotspots from the package
  defaults), System Shock 2, and the System Shock remake's reticle masks.
- Online: mod repositories on GitHub (Brutal Doom Platinum and Community
  Expansion, Project Brutality, Painslayer, Blade of Agony, the Wolf3D TC,
  Doom 64 EX, MechDoomer) and an archived StarCraft sheet. Fan uploads of
  Diablo, Warcraft, Dungeon Keeper 2, Carmageddon, Fallout, The Neverhood,
  Serious Sam and Age of Empires II are marked as unverified copies.

Patterns: the hero's own hand or gauntlet; an in-joke emblem; the weapon tip
as the hotspot; states shown by pose (Dungeon Keeper 2, The Neverhood, Serious
Sam); short animation loops (StarCraft, the Sigil, the nuke); gore kept at the
far end from the tip. Most cursors are 20-32 px on a 640x480 screen, the
loudest 64-88 px. GZDoom's hardware cursor is limited to 32x32 and `CursorPic`
cannot animate. Local, untracked: `recomp/analysis/d19z2-cursor/research/`
(`local/`, `online/`, manifests, `build_wild.py`).

## Remaining

- D19Z3 installed the cursor on the host overlay path above
  ([note 598](598-d19z3-menu-cursor.md)); the real display, including the TV
  PC's scaled Wayland session, waits for a playtest.
- A louder, themed second round in Photon (the research's ideas) was planned
  but not needed: the user settled on the font dart.
