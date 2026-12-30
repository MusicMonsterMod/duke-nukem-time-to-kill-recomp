# D19AO - The left stick in the menus: one direction, one step

Job: [D19AO](../jobs/menus-ui.md). Builds on [D19B](592-d19b-menu-response.md) (menu input), [D09D](693-d09d-gamepad-feel.md)
and [D09F](701-d09f-stick-rebound.md) (the rebound). Labels: measured (offscreen runs of the real game with SDL's virtual
pads, or recordings of a real pad), read (from code).

## Cause (measured)

The menus took the stick as d-pad bits made by the framework (`controller_source_pressed_h`): each axis for itself, past 10
percent, one line for press and release. In OPTIONS > CONTROLS a push down leaning 30 degrees also changed the row's value, a
light touch stepped, a flick stepped back with the stick's rebound, a stick resting at 15 percent ran through the list and
the values, and noise near the line pressed again and again. In the recordings of a real pad (note 701) 86 percent of the
pushes meant for one direction also pressed another. STICK DEADZONE never applied there.

## Change (Modernized)

`recomp/src/ttk/menu_stick.h` (`MenuStick`, a small struct without SDL or guest state) takes every report of the stick and
holds one direction at most:

- it presses at 50 percent of an axis, the stronger axis; left and right, which change values, must be 1.25 times as
  strong as up or down (up to 51 degrees off, a push down is never sideways; between 45 and 51 degrees nothing happens);
- it stays until its own axis falls under 30 percent, whatever the other one does;
- the rebound is rest (`StickSpring`, note 701);
- a push that came and went between two reads counts once;
- a stick already pushed when a menu starts to read it counts only after it was let go.

`input_menu_stick` (`pc_input.cpp`) feeds one per seat from the same event watch as Duke's stick. `menu_reads_pad`
(framework `main.cpp`) puts the direction into the pad word our pages read, in place of the left stick's raw bits; the
player's `input.ini` mapping still decides which source is which. From there a held direction is the held d-pad: the same
press, the same repeat. The word the game itself reads is unchanged.

A stick held while a page closes now moves the player at once in a split match too: the rule that keeps a closing press from
the original (D19Z9) had also held back player 1's stick until it was let go. Buttons and the d-pad keep that rule.

## The pages

| Page | Before | Now |
| --- | --- | --- |
| PRESS START, main menu, difficulty, episode, multiplayer, CHOOSE CHARACTER (both seats) | raw d-pad bits, 10 % | `MenuStick` |
| Pause, death, OPTIONS and every settings screen, SOUND TEST, LOAD / SAVE GAME, LEVEL SELECT, questions | the same | `MenuStick` |
| KEY BINDINGS | the same | `MenuStick`; nothing while it waits for a button, and then only after the stick was let go |
| Statistics, game over | the same | `MenuStick` |
| Savestate panel (F7) | left and right past 49 %, one line, also when opened with the stick held | `MenuStick`, up and down too, as its d-pad; Vanilla keeps the old reading |
| Setup window | d-pad only | `MenuStick`, one step a push, as its d-pad |
| Mission inventory, level map | in-game controls, no menu reading | unchanged |
| Console, movies | do not read the stick | unchanged |
| Rewind strip (off by default) | left and right past 49 % | unchanged |

## The numbers

Tried on the real recordings (92 single pushes and flicks, up to 34 degrees off their axis, at 34 read phases): press 40
to 70, release 15 to 40 and both sideways rules all gave one step each, so the pad does not choose between them. Made
pushes do:

| Choice | Why not lower | Why not higher |
| --- | --- | --- |
| press 50 % | 30 % takes a 35 % touch for a push | 60 % loses a quarter of the pushes that stop at 65 % |
| release 30 % | at 10 % a stick that rests at 31 % never lets go; 20 % fails now and then | 40 % did as well; 30 % keeps more room for an unsteady push |
| sideways 1.25 | at 1.0 half of the pushes down that lean 40 to 49 degrees change a value, at 1.2 a fifth | 1.4 refuses pushes to the side that lean 36 degrees; recorded ones reach 34 |

## Measured, before and after

Both executables, the same scripted pads. OPTIONS > CONTROLS over a paused level, six times each:

| Push | Steps meant | Steps before | Steps now | Settings changed unasked, before | Now |
| --- | --- | --- | --- | --- | --- |
| light (35 %) | 0 | 1 | 0 | 0 | 0 |
| firm | 1 | 1 | 1 | 0 | 0 |
| leaning 30 or 40 degrees | 1 | 2 | 1 | 1 | 0 |
| slow, 15 degrees off | 1 | 4.2 | 1 | 1 | 0 |
| flick with a rebound of 67 % | 1 | 3 | 1 | 1 | 0 |
| noise at half a push | 1 | 1 | 1 | 0 | 0 |
| noise at 10 % | 0 | 8.8 | 0 | 0 | 0 |
| resting at 15 %, 1.5 s | 0 | 26 | 0 | 6.5 | 0 |
| held down, the thumb rolling 60 degrees to each side | 1 | 3 | 1 | 0 | 0 |

The title (both seats), pause list, KEY BINDINGS, death list, statistics and the setup window gave the one step meant too. In
one title run with the coarse two-seat feed a flick gave two steps once in six; 20 of 20 were right in the repeat.

Response, 100 presses each at random phases of the 16.7 ms read, both games interleaved (median / 95th percentile):

| Press | Before | Now |
| --- | --- | --- |
| d-pad | 16.6 / 30.3 ms | 17.6 / 30.8 ms (99 of 100 on the first read, before 97) |
| stick, full push at once | 16.8 / 30.9 ms | 17.6 / 31.5 ms (99 of 100 on the first read, before 93) |
| stick, a push that takes 40 ms | 30.6 / 58.6 ms | 43.2 / 60.9 ms |

So no read is lost; a real push is later by the time the stick travels from 10 to 50 percent. On the real pad's recordings
that is 11.8 ms on average (press at 40 %: 9.2; at 10 %: 0.0). It is the price of ignoring light touches. The repeat is the
same: 18 steps in 1.5 s, the second after 500 ms, then every 60 ms, stick and d-pad, before and now. Duke's own movement
is identical (3753 units in 80 input frames). The reading costs 0.14 microseconds.

Limits: no person has tried it with a pad yet; the old F7 panel was read from code only.

## Checks

`ttk-menu-stick-test` (portable, also in CI): light, slanted, slow, flicked, noisy, wandering and circling sticks, a worn one
in twelve directions, a stick held as the menu opens, two seats. `ttk-input-test`: the SDL path for both seats, the title's
gap, KEY BINDINGS' wait, the panel. `DNTTK_TEST_CONTROLLERS` now also plays in the savestate panel.
