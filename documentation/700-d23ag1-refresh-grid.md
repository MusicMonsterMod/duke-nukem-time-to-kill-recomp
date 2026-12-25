# 700 - D23AG1: a fixed frame rate shows its own number

2026-12-25. User accepted. Modernized with VERTICAL SYNC on; Vanilla does not run this code.

## The fault

With VERTICAL SYNC on, a FRAME RATE that does not divide the display's refresh rate
(120 or 144 on 180 Hz, 144 to 180 on 240 Hz) presented at every refresh, so the
label and the picture count did not match ([note 509](509-d23ag-overnight-chain.md): 120 on 180 Hz
gave 180 presents and 175-177 new pictures). Two clocks disagreed: presents followed
the panel, while the in-between pictures were planned 1 / rate apart. Each picture
was therefore drawn for another moment than the one it was shown in. D23AG had tried
to place the presents at the rate and left the planning as it was: 67-82 new pictures, visible judder.

## The change

- `present_grid.h` (new, pure): refreshes are numbered, and refresh n shows a new
  picture when `floor((n+1) * rate / refresh) > floor(n * rate / refresh)`. Any
  stretch holds the chosen rate to within one picture, and gaps differ by at most
  one refresh. There is no state to drift: a missed slot is lost and the next stands.
- `gl_renderer_rp_tick` presents in those slots. The numbering survives new
  measurements of the vertical blank (D17BH).
- `psx_mod_present_after` gives the title the next slot, and `timeline_provider` plans every
  in-between for the slot that shows it. Placing and planning now use one clock.
- Not affected: AUTO, DISPLAY, whole fractions (60 and 120 on 240 Hz), 30, VERTICAL SYNC off, UNLIMITED.
- Developer: `PSX_PRESENT_GRID=0`, and console `presentgrid [on|off] [RATE]`, which
  sets any rate from 30 to 1000 for the session.

## Measured

A 240 Hz screen (239.76), RTX 5070 Laptop GPU, private game with copied settings, first person,
TIME TO KILL, a steady mouse turn. One session, order old, new, new, old, 7 s each;
means of two. "Old" is the same executable with the grid off. 160 and 192 on this
screen have the ratios of 120 and 144 on 180 Hz.

| Rate | Old: presents / new pictures | New: presents / new pictures | Picture off its moment, ms rms, old / new | Speed variation, old / new |
|---|---|---|---|---|
| 100 | 237 / 210 | 100 / 99.9 | 2.14 / 0.24 | 28% / 7% |
| 144 | 239 / 236 | 143 / 142 | 0.50 / 0.29 | 15% / 11% |
| 160 | 238 / 224 | 159 / 159 | 0.95 / 0.29 | 25% / 11% |
| 165 | 238 / 222 | 164 / 164 | 1.19 / 0.27 | 27% / 12% |
| 180 | 239 / 229 | 179 / 179 | 1.38 / 0.19 | 16% / 11% |
| 192 | 238 / 228 | 191 / 191 | 1.68 / 0.21 | 20% / 11% |
| AUTO (control) | 239 / 239 | 239 / 238 | 0.27 / 0.19 | 12% / 12% |
| 120 (control) | 120 / 119 | 119 / 119 | 0.31 / 0.25 | 7% / 8% |
| 60 (control) | 60 / 60 | 60 / 60 | 0.09 / 0.09 | 4% / 3% |

Controls are one run each (AUTO new: two). "Speed variation" is the spread of the turn's speed
from picture to picture as the refreshes show it; the test's own mouse steps are in
it, so AUTO's 12% is about the floor at that rate. The slow drift of the turn about a straight line
(0.08-0.15 degrees) did not clearly change.

THE REAPER, third person: 144 went from 221 to 143 new pictures, 160 from 228 to 159. One old run at 144
followed the level load and holds its stalls (game 57.8); the other gave 235.

The game ran at 59.6-59.8 in every run of the table. Cost, same runs: processor 108% to 80% of a
core at 144 and 114% to 88% at 160; graphics chip 18% to 12% and 18% to 13%.

Vanilla: two saves, main memory, video memory and pictures at three moments each, two runs per build: all 18 dumps identical to the build before the change.

Tests: `test_present_grid.py` (14 display and rate pairs, a minute each: count within one picture, gaps, re-measured
blanks), and the full local suite.

## Limits

- Not run on a real 180 Hz screen; that case is shown by its ratio.
- Gaps are still one and two refreshes. Speed is right, but AUTO or a whole
  fraction remains the most even choice.
- VERTICAL SYNC off keeps the rate's own clock: 144 presents, and 40% speed variation when
  snapped to refreshes, the same before and after.
- The grid needs one swap that waited to know the blank. A launch at 60 had it by the time play
  began. At low rates it is measured seldom (once in 22 s at 120), so a small error
  in the reported refresh could drift for a while; not seen, not tested over long play.
- With the developer governor (`DNTTK_REPLAY_SHED=1`) a step now really divides these rates (144 on 180 Hz: 72, before 90).
- Mouse delay was not measured.
