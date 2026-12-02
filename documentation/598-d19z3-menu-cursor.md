# 598 - D19Z3 the menu cursor, installed

Status: Done, user-accepted 2026-12-02.
Job: [D19Z3](../jobs/menus-ui.md#d19z3---implement-the-approved-custom-menu-cursor).
Design and spec: [note 597](597-d19z2-menu-cursor-design.md) (D19Z2, the font
dart in Stats red). Pointer input and hotspots: [note 593](593-d19z-menu-pointer.md).

## What the player sees

In the Modernized menus the system arrow is replaced by the approved font
dart, drawn by the game over the picture in menu texels. Normal by default,
hover (two levels brighter) over any D19Z hotspot of our pages (row, slider,
scroll piece, prompt, DELETE, KEY BINDINGS device icon), press (two levels
darker) while the left button is held. It follows D19Z's arming rule: it
appears after 8 window points of travel or a click, and hides after a menu
key or controller press until the mouse moves again. It is hidden while
KEY BINDINGS waits for a key and in play. Vanilla is unchanged: no game
cursor, the system cursor exactly as before.

## Who draws it (path 2 of note 597)

The host overlay, like the crosshair and the LOAD GAME image:

- `recomp/src/ttk/menu_cursor_art.inc`: the three state PNGs as ARGB tables,
  written by `draw_menu_cursors.py --assets` with the PNGs and `cursor.json`;
  `test_ui_art.py` (MenuCursor) checks the include against the PNGs.
- `ttk_menu_cursor_image` (`game_menu.cpp`): the state image, hotspot and the
  latest pointer sample in window fractions; hover is `pointer_active` with a
  hotspot under the pointer on the current layout (`layout_current`), only
  on our own pages.
- `input_menu_cursor` (`pc_input.cpp`): the pointer sample when the cursor
  shows: Modernized, focused, uncaptured, console closed, a pointer menu up
  (one of our pages has the keys, or PRESS START / the intro, where a click
  is Enter), the pointer armed and inside the window, KEY BINDINGS not
  waiting.
- Framework (in `recomp/patches/time-to-kill-accepted-source.patch`):
  `gl_swap_with_osd` draws it after the D39B tint (a damage tint never colors
  it) and before the console; `host_osd_draw_sdl` draws it for the software
  renderer in output pixels (SDL3) or the logical picture (SDL2). Both use
  D19Z's own transform: texel = the presented picture's height / 240
  (`s_pic_lh` / `host_osd_picture`), nearest sampling, size rounded, the
  hotspot texel's center on the pointer. A new `s_osd_overhang` flag lets
  the cursor clip at the window's right and bottom edges at its own scale
  (the shared OSD draw squeezes an image into the window there).

## No duplicate cursor

`cursor_sync` (`pc_input.cpp`, main thread: every frame in `input_frame`,
every pad read and menu poll) hides the system cursor (`SDL_HideCursor`)
exactly while the cursor context above holds (without the arming and
KEY BINDINGS conditions: then no pointer shows at all, the D19Z rule), and
shows it again on capture, focus loss, the console, a menu handing back to
play, or uncaptured gameplay waiting for recovery. Vanilla never calls it.
No custom OS cursor is created, so the hardware cursor plane keeps the
system's own image (the D19Z4 light square on the TV PC came from that
plane over a scaled primary plane; with the system cursor hidden in menus it
should not appear there, unverified).

## Evidence (offscreen, real GPU, private profile and cards)

`recomp/analysis/d19z-mouse/t12.py` (local) drives the pointer through
`DNTTK_TEST_INPUT` and compares each present screenshot with the cursor
expected at the pointer, every opaque texel by color:

| Run | Checks | Result |
| --- | --- | --- |
| OpenGL, 16:9, 1024x576 (texel 2.4 px) | title OPTIONS: hidden after the opening key, hover on a row, normal off target, press, hidden after Down, re-armed by travel; play (none); pause hover; KEY BINDINGS wait (none) and hover after; after RESUME (none) | 11/11, exact (score 1.0) |
| OpenGL, 21:9, 1024x438 (texel 1.825 px) | the title checks | 6/6 exact |
| Software renderer, 16:9, 1023x576 | the title checks | 6/6 exact |
| Vanilla | pointer moved over the title | no cursor pixels drawn |

The right-edge shot shows the cursor clipped at full scale. Unit tests 316
(2 skipped), `ttk-input-test`, CI's runtime tests; the patch applies to the
pinned framework.

## Playtest

The user played the build on the TV PC (KDE Wayland at 145 % scale,
borderless fullscreen, OpenGL) and found the cursor working well. The intro
showing the cursor is D19Z5 (no cursor there; PRESS START keeps the dart).
In the first TV session the OSD text (run mode notice, F7 menu) fell back to
the framework font because only the binary had been copied: the TV PC's
older font pack is a format this binary rejects. With the desktop's current
build packs beside the binary the fonts were right; a copied build needs its
changed `build-local` packs too.

## Not verified

- The desktop's real display at 180 Hz, exclusive fullscreen and windowed
  resizing (the TV PC ran borderless at 60 Hz).
- Windows.
- The offscreen window stays 1024 wide, so the 1080p (4.5 px texel) and 4K
  sizes are by the same formula, not shot.
