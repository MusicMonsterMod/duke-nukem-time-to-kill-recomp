# 698 - D17CM: the skull in the shopping cart

2026-12-25. User accepted. Modernized only; Vanilla keeps the original.

## What it is

TIME TO KILL (level 0), room 48: object type 223, model 518 (`0x206`), beside the shopping cart
(type 222). It has 32 vertices and 38 textured faces, and every face names CLUT `0xffff` on page `0x20`,
so it draws screen memory. The disc has the same in all three levels that load the model (0, 3 and 12);
only level 0 places it. The port did not lose the texture.

The mesh and the texture coordinates the disc kept point to a human skull. That is an inference; no
original texture for it was found:

- an eight-sided cranium, 108 x 120 x 128 units, with a face and jaw on one side;
- coordinates for a half face mirrored about its center line (16 x 32), a side view (32 wide), the
  back, the top and the base;
- the skeleton prop (type 294, model `0x257`) has no head;
- the disc holds skull pictures in levels 2 and 11, worn by the seated dead man (type 755, level 2).

The user chose the painted skull from seven looks tried on the real mesh.

## How it works

- `recomp/assets/props/cart-skull.png` is the project's own painting: a 128 x 32 sheet, 15 bone colors.
  Its side view is blank.
- `build_ttk_look.py` makes the side view from level 2's skull picture on the owned disc (turned,
  background filled, recolored to the sheet), and adds level 0 to `ttk-look.pack`: seven tiles and one
  palette in free VRAM on page 28, and the disc's own coordinates moved onto the tiles. No retail
  pixels are tracked.
- `hidden_level_look.cpp` (D61B) loads it as it does the hidden levels' textures. The faces and
  VRAM are part of a savestate, and an older save takes the skull when it is loaded.
- `DNTTK_HIDDEN_LOOK=0` shows the original (and turns off every other fix in that pack).

- `cart_skull_turn()` in the same file turns the skull to the room (user decision, 2026-12-25). The game
  places it at heading 0, its face to the cage wall; Modernized gives it heading 2560 (4096 a turn).
  It acts only on level 0, room 48, type 223, at the original position with heading 0. Position
  and tilt stay; its collision box (108 x 128, centered) turns with it, inside the cart. `DNTTK_CART_SKULL_TURN=0` keeps the original heading. The heading is part of a savestate.

## Checked

Offscreen, on private copies: the reported save and a fresh level start both draw the skull (38 faces, 8
blocks). The same save with the pack off and in Vanilla still names CLUT `0xffff`. A spawned copy turned through
eight angles shows the face, sides and back in place. Turned, the face shows through the wire
from the open side of the cart, in the reported save and on a fresh start; Vanilla keeps heading 0. The VRAM used is zero in the
level's image and in the reported save, about nine minutes into the level.

## Limits

- From the cart's handle end the skull is seen from the side and above, not face on.
- Levels 3 and 12 load the model but never place it; a copy spawned there stays untextured.
