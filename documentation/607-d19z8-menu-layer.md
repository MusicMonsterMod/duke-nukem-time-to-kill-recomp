# 607 - D19Z8 the menus at the display rate (the menu layer)

Status: Done, user-accepted 2026-12-03.
Job: [D19Z8](../jobs/menus-ui.md#d19z8---the-menus-at-the-display-rate).
Builds on [note 604](604-d19z7-cursor-display-rate.md) (D19Z7, the dart at
the display rate), [note 592](592-d19b-menu-response.md) (D19B, menu response
measurements) and [note 598](598-d19z3-menu-cursor.md) (D19Z3).

## What was wrong

After D19Z7 the dart moved on every present, but everything else on our menu
pages still changed only when the guest drew a new image. Those images come
about 10 times a second on the title (the frontend tick, held for the attract
demo) and 30 times a second over the paused game. The highlight under a gliding
dart therefore trailed it in 100 ms or 33 ms steps. D19B measured press to
screen at about 100 ms on the title and 80 ms over the pause.

The guest's pace cannot change: the attract demo desyncs if the frontend
ticks faster (D17T). So the pages had to leave the guest picture.

## Design

1. **Capture (title code, `game_menu.cpp`).** Every packet a page draws goes
   into ordering-table slot 0 through the linker `0x8002bc18`: glyphs,
   sprites, prompt keys, our art and its VRAM loads. Bucket
   `0x800d27a0 + 8 * slot` holds {newest packet, oldest packet}. A packet links
   to the previous newest, an empty bucket sets bit `slot` of the bitmap
   `0x800d26a0`, and the GPU walks a bucket newest first. With the layer on,
   `draw_page` empties bucket 0, draws the page, takes the chain and puts the
   bucket and bitmap back. The game's own picture then has no menu, in the
   live image and in every redraw worker's image.
2. **Decode.** Every packet our pages draw is an opaque `POLY_FT4` (`0x2C`),
   plus `A0` VRAM loads; measured on the title, pause, OPTIONS, settings and
   LOAD pages. The chain's loads are applied in order onto a view of VRAM,
   since one scratch cell serves several D19AG pieces. Each quad's texels are
   decoded (4/8/15-bit, CLUT, texel 0 transparent) into an RGBA atlas with
   identical tiles de-duplicated. Each quad becomes the renderer's two
   triangles, with the shared PS1 uv model (`runtime/src/gpu_uv.h`): sampled
   texel limits and the mirrored-axis bump. Anything else in a chain
   (semi-transparency, a texture window, another command) links the chain back
   into the picture instead.
3. **Present (framework, `gpu_gl_renderer.c` `gl_draw_menu_layer`).** On every
   OpenGL present with replay presentation, before the HUD overlays and the
   tint (where the baked page sat), the renderer asks `ttk_menu_layer_quads`
   for the page to show.
   - When the triangles change, it draws them into a transparent image of the
     picture's size at the internal scale, the way the primitive shader draws:
     the `u_shift` grid shift, nearest or the Beetle-PSX bilinear clamped to
     the triangle's limits (the texture filter setting), and color * 2 unless
     raw.
   - It then lays that image over the picture with the picture's own uv rect,
     filter and flip, premultiplied, so the edges blend into the world as the
     baked page's did.
   - The 4:3 menu area is the native band: the wide picture's center,
     `g_wide_off` native pixels in.
4. **Heartbeat.** Being asked tells the title the layer is drawn. With no ask
   for 250 ms it keeps its pages in the picture: the software renderer, the
   original 60 Hz presentation (FRAME RATE 60) and Vanilla never ask.
5. **Variants: the display-rate selection.** A page drawn with row r selected
   depends only on the page's content and r. For every other row the pointer
   can select (Row and Slider hotspots), the page is drawn again with that
   selection, as `pointer_select` would leave it. Each variant is captured,
   the menu's state is put back and the shared glyph ring is rewound (the
   packets were copied).
   - Variants are cached in one persistent atlas, where identical tiles get
     identical texels. A draw that matches the cached variant of its own
     selection keeps the cache, so a selection change costs nothing.
   - A content change (a value, a page, a scroll) restarts the cache from that
     draw. Missing variants are then drawn a few per page draw, about 3 ms,
     nearest the selection first.
   - Slider drags and KEY BINDINGS' key wait draw none.
   - DIFFICULTY and TWO PLAYER keep their selection in the original's own
     cursors (`0x800c3d7c`, `0x800dd1b0`). A variant sets and restores them
     there.
   - LOAD / SAVE: while a variant draws, its thumbnail and save-time overlay
     (`overlay_commit`) are captured instead of shown. They are composed only
     when they differ from the drawn page's, and `ttk_menu_thumb_image` shows
     the overlay of the variant on screen. Each slot's picture is read once
     per save stamp (a cache in `overlay_compose`): reading it from disk for
     every variant stalled the emulation thread (82 ms hover outliers).
6. **The presenter's choice.** Each present shows the row under pointer motion
   the menu has not taken yet (`input_menu_pending_pointer`: motion still
   queued on the event thread, as D19Z7 peeks it). Otherwise it shows the
   selection the menu will show next (`coming_selection`: on the title pages a
   picked row waits in `title_cmds` for the frontend tick). A present inside a
   page draw (one can run within its guest calls) keeps the selection already
   on screen.

The original 60 Hz presentation keeps the baked pages: every present there is
a new image anyway.

## Evidence

Harnesses in `recomp/analysis/d19z-mouse/` (local): `z8b.py` and `z8d.py`
(the same frozen pause frame with `menulayer 1`, `0`, `1`), `z8c.py` (hover
to screen), `z8e.py` (cost). Offscreen runs use the real GPU; `z8c` uses Xvfb
with XTest pointer motion.

**Look.** Same frame, layer against baked, 1024x576 at internal scale 4 with
the texture filter on. Pixels differing by more than 8 (0..255), with the
frame-to-frame noise (the moving gun, the console's message) removed:

| Page | Differing > 8 | Max |
| --- | --- | --- |
| Pause list | 40 | 25 |
| OPTIONS | 147 | (world pixels) |
| SOUND settings (sliders, description) | 120 | (world pixels) |
| LOAD GAME (thumbnail over the layer) | 29 | - |

The remaining small differences are within the dither noise. Three fixes got
there: the internal-scale image (drawing at window resolution was crisper
than the game's filtered picture), the renderer's bilinear texture filter,
and the picture's own uv rect (an internal-pixel inset sampled half a native
pixel off).

**Hover to screen (Xvfb, real XTest pointer hops between rows, 12 hops).**
The time from the hop to the first present showing the new row (layer), and
to the game's own draw of it (baked: this is before the image reaches the
screen, about 30 ms more on the title and 44 ms over the pause, note 592):

| Page | Layer, shown | Baked, drawn |
| --- | --- | --- |
| Title | mean 4.1-7.7 ms (most 3-6 ms; one 34 ms) | mean 125-227 ms |
| Pause (steer-file pointer events) | mean 15-17 ms | mean 82-122 ms |

After the user's first check (main menu, OPTIONS and ADVANCED felt right,
LOAD GAME and TWO PLAYER still lagged), the variants were extended to
DIFFICULTY, TWO PLAYER and LOAD / SAVE (Design 5). Same harness on the title
side (`z8f.py`, 12 hops each):

| Page | Layer, shown | Baked, drawn |
| --- | --- | --- |
| DIFFICULTY | mean 6-8 ms (one 36 ms) | mean 171-259 ms |
| TWO PLAYER | mean 5-7 ms, max 9-14 ms | mean 162-200 ms |
| LOAD GAME | mean 4.8 ms, max 9.2 ms | mean 241-265 ms |

The thumbnail, save time and DELETE change with the hovered slot (EMPTY on an
empty one). Same-frame LOAD GAME, layer against baked: 22 pixels differ by more
than 8 beyond the frame noise.

The pause figures use the steer file's pushed pointer events, because XTest
motion is clamped in relative mode there (note 604). Those events are picked
up once per main-loop pass and taken by the same pass, so they are never
"pending", and the layer then waits for the menu's own read (about a field).
Real mouse motion takes the pending path, as the title figures show.

**Cost (offscreen, real GPU, 180 Hz, pause).**
- Presents: 180/s with the layer and baked.
- GPU: no measurable difference (clock-weighted utilization 20-24 for both).
- The presenter call: 6-7 us a present with the pointer still. D19Z7's queue
  peek adds about 40 us while it moves.
- Variants: drawn only on content changes. In one pause run, 5 of 912 page
  draws drew any (about 3.5 ms each); 893 reused the published page unchanged.

**Paths.** Software renderer and FRAME RATE 60: pages baked, correct.
Vanilla: not reached (no replay presentation, and our pages are Modernized
only). `menulayer 0|1` (developer console) and `DNTTK_MENU_LAYER=0` (developer
environment) switch the layer.

Unit tests 318 (2 skipped), including the console syntax table with
`menulayer`. CI's runtime tests pass. The framework patch applies to the
pinned clean framework.

## Playtest

The user played the build on the desktop's real display at 180 Hz: after the
first check (LOAD GAME and TWO PLAYER still lagged a little) and the
extension, every menu page responded at the display rate. User accepted.

## Not verified

- The death list, KEY BINDINGS, the ask pages and SAVE GAME were not compared
  pixel by pixel or hover-timed. They share the path (`draw_page`).
- The statistics screen is drawn elsewhere and stays in the picture.
- The field laptop and the TV PC (Wayland).
- `runtime/tests` discovered as a whole: three `render_replay.c` tests fail
  to compile (`s_rec_job`). That is pre-existing and unrelated; CI does not run
  them.
