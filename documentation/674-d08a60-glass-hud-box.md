# D08A60 - The Glass HUD box: pixel-art frames for the mission inventory

2026-12-22. Status: Done, user-accepted 2026-12-22. Modernized only; Vanilla unchanged. Job:
[D08A60](../jobs/items.md#d08a60---chunky-pixel-art-borders-for-the-mission-inventory).
Builds on D08A5 (mission inventory), D08A48 (empty panel), D22H3 (socket mark).

## What was wrong

The strip mixed three pixel sizes: icons at 2x, the 25x23 project frame
stretched to 42x39 (1.68x, uneven texels), and a flat 1 px outline, half an
icon texel wide. The game's own HUD boxes (the 46x16 record `0x800c44a4`) are
one lit metal rim whose gleam wanders along it, a dark liner, a black well and
a divider between the cells.

## The design (the user's choice)

A design page showed four treatments over in-game captures (Long HUD box, Key
cap, Wall plate, Corner brackets). The user asked for a fifth, based on the
Long HUD box, without the divider before the card's status and on glass, and
chose it: **Glass HUD box, rim 2, glass backing**.

| Piece | Overlay pixels | Construction |
| --- | --- | --- |
| Strip, five items | 234x74 (was 242x70) | one casing; slots share dividers; label line under them |
| Card | 592x50 (was 592x52) | the item's steel cell, then one open pane |
| Selected slot | 50x50 | the same rim in Console steel, lit all the way round |
| Gadget selection | 54x62 (was 50x60) | the same box in the tile0020 orange, drawn under icon and percent |
| Empty panel | 114x74 | one empty cell, MISSION / NONE; card NO MISSION ITEMS |

The backing stays the 62% `rgba(12,14,20)`. Lettering, icons, tick and socket
mark are unchanged.

## Implementation

- `recomp/src/ttk/hud_frame.h`: the painter, in texels of 2x2 overlay pixels.
  Original pixels from a light formula on the project's ramps; no disc art is
  read. Painted in code, not stored in the mission pack as the job first
  proposed, because the strip's width follows the item count and the label.
- `inventory_hud.cpp` draws the strip, card and gadget selection with it. The
  strip surface is 76 lines (was 72) and the gadget surface 68 (was 64); both
  grow upward, and the gadget icons and percents keep their place on screen.
- `ttk-mission-items.pack` no longer carries the stretched frames (kinds 2-4);
  the loader skips them in an older pack. `item-frame.png` stays in the
  inventory icon pack as its kind 1 entry but is no longer drawn.

## Evidence

- The native test's 13 strip and card images equal the approved design page
  pixel for pixel (0 differing pixels). `ttk-inventory-test` passes.
- Private offscreen runs with a copy of the player's settings (player files
  hash-checked): levels 0, 5 and 8 (items missing, all found, no items),
  browsing, the gadget switcher, a before shot from the previous build, and
  Vanilla without a strip. Shots in `recomp/analysis/d08a60/` (local).
- Unit tests: 338 run in 36 files; `test_ttk_anim.py` could not run (`numpy`
  is not installed on this machine), the rest pass.

Not checked in the lab runs: the used tick and socket mark inside the new cells (native
images only), and the frames in motion at the player's refresh rate.
