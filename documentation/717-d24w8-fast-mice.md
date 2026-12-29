# D24W8 - Stutter with very fast mice

2026-12-29. Not accepted yet. Labels: measured (real game, private settings and cards), read (from code), inferred. Report: on Windows 11 the
game stutters with a mouse of more than 4000 reports a second. No Windows computer and no such mouse were available: the reports came from a
virtual mouse of the system or from the game's own test input. Lab files are local.

## Cause

Every picture takes the view as late as it can: the reports the game has taken, plus those still waiting in SDL's queue, which the game empties
once per game update (60 a second). `input_live_look` copied only the first 128 waiting reports. At 8000 a second about 133 come in one
update, at 4000 it takes an update that is twice as late. The newest movement is then missing: the view stands still until the queue is
emptied and jumps (measured; the old code fails the new native test from 129 waiting reports on, at every rate, and passes with 2 and 100).
The free map had the same limit, the menu pointer one of 256.

No report was lost: the turn at the end was right before and after (measured). SDL holds 65535 events (read).

## Change (`recomp/src/ttk/pc_input.cpp`)

- The waiting reports are walked in SDL's queue, all of them, without a copy and without taking them out (`queued_motion`). The rule for the
  view at a given time is the old one, so buttons, keys and the wheel keep their order and a click sees the view of the click.
- Windows only, mouse captured: SDL reads the mouse there on its own thread. While a report under 1 ms old is waiting, the pictures between
  two updates do not ask Windows for messages as well. The other systems deliver reports only when asked, so nothing changes there.
- When a Modernized session ends by QUIT GAME or its window, the session log gets `[TTK input] fastest mouse movement: about N reports a second`
  (most in a quarter of a second, times four). A crash or the console's `quit` leaves no line.
- Test input: `mousehz=N` beside `mousems=N`.

Reports are not joined before the game sees them: their cost did not show (below), and joining would have had to keep times and order.

## Measured

FRAME RATE 240, first person, the same turn (192 degrees a second) at each rate, power-saver profile, other test games beside it. Late: how
far the view was behind the movement, ms, 95% of pictures / worst. Still: pictures with nearly no turn. Jump: over twice the usual step.

| Program, scene | Reports a second | Before: late | still | jump | After: late | still | jump |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Windows program, Proton, virtual mouse, play | 1000 | 1.2-2.2 / 7.1 | 0-0.2% | 0.7-1.2% | 1.3 / 3.6 | 0.1% | 1.3% |
| same | 8000 | 24-35 / 89 | 26-27% | 10-11% | 3.2 / 5.6 | 3.7% | 3.8% |
| same, fight | 8000 | 24.9 / 110 | 24.4% | 10.0% | 3.2 / 6.8 | 3.1% | 4.2% |
| Linux program, virtual mouse, play | 8000 | 14.4 / 30 | 25.9% | 11.9% | 1.5 / 4.4 | 0.3% | 1.2% |
| Linux program, test input, fight | 1000 | 1.0 / 3.2 | 0% | 0% | 1.0 / 2.9 | 0.2% | 0.1% |
| same | 4000 | 0.4 / 9.8 | 1.1% | 0.2% | 0.3 / 2.9 | 0.1% | 0.1% |
| same | 8000 | 7.9 / 24 | 18.1% | 10.9% | 0.2 / 2.2 | 0% | 0% |

Before, Proton, play: four runs. After: one run of the final program (the fight row and two more play runs, 3.1-3.3 / 9.2, are of a build that
differs only in where the Windows step is allowed).

- Free map, 8000 a second, 3 s: 87 pictures without a turn before, 4 after.
- Main thread, test input: no difference between 1000 and 8000 a second in play, fight or menu beyond the spread of the runs.
- **Left over, Proton:** 8000 real reports a second still cost pictures, 149 a second instead of 223. Before it was 136-147, and the game ran
  at 50-54 updates a second instead of 60, with gaps in the sound; now 58-60. The virtual mouse's reports also load Wine's server (175 against 65 ms
  a second) and SDL's reading thread (98 against 29), outside the game's code. The same reports made inside the program cost no
  pictures. Windows has no such server, so this number says nothing about Windows 11 (inferred).

## Tests

- `pc_input_native.cpp`, `fast_mouse`: 125 to 16000 reports a second, 2 to 1000 waiting: exact sums with fractions, order against button, wheel
  and key, the view 0 to 45 ms back against a plain reference, the newest pointer position, the rate.
- Python tests, repository and spelling checks, redraw state check: passed. Vanilla starts, loads a level and runs.

## Open

- Windows 11 with a real mouse of 4000 to 8000 reports a second: play, a fight, the pause menu, with the session log's last line.
- Losing the window's focus during fast movement was not tried in the game.
