# D08AM - JUMP MOMENTUM

2026-12-30. A row of CUSTOMIZE STYLE for the Modernized profile: ORIGINAL or KEEP (SOURCE).
Needs JUMP MANUAL. `src/ttk/jump_momentum.h` holds the rule, `jump_momentum.inc` its state.

## Why

`air_steer` pulls a flight toward the keys' direction at the flight's full speed. A or D without
W asks for no forward speed, so it was spent in about 0.2 s. With no key at all the flight kept it.

## The rule

It acts with A or D and neither W nor S (a stick: from 21 degrees behind sideways up to the diagonal).

- The push acts to the side only, at the strength steering has anyway, until the flight leans 45
  degrees: 0.707 of its speed forward and to the side, what W and A together give.
- It turns the speed he has. The speed never passes the flight's cap.
- When he swaps sides the forward part comes back on the way over, up to the speed the flight had
  by itself. A flight that goes mostly sideways is only braked by the other key, and makes no way forward.
- A stick partly forward asks for that much forward speed at least, as before.

## In the game

- Running and walking jumps, falls and the original-push standing jump: `manual_air_steer` through `momentum_flight`.
- The pushed standing jump 97 and its long fall: `stand_drive`. Its wish keeps the forward speed he has.
- A held hop on A or D alone (`source_jump`): it takes off along his motion while he is faster
  than half a run, instead of turning into a standing jump.
- `air_way` is the flight as the keys steer it. Only its forward part is remembered when a wall takes
  the speed; sideways his real motion counts. The flight goes back toward it at the steering's
  strength, and GRAB and HIGH LEDGES look along it. Without this he slid off along a ledge that
  W held catches. A real bounce, a savestate and every takeoff start it afresh.

## Measured

Offscreen, SOURCE, level 1, 60 fields a second, one trace line for each player update; W for 36 fields, jump, then the keys named.

| Jump | Before | KEEP |
| --- | --- | --- |
| W and A held: forward, side | 2452, 2043 | 2452, 2043 |
| A alone after takeoff | 547, 2214 | 2467, 2052 |
| A, then D | 562 forward | 2704 forward |
| No key; S | 3440; -2030 | 3440; -2030 |
| Standing with A; running to the side; side then the other key | 2195; 682; 2397 | 2195; 682; 2397 |
| Four hops, A and D in turn | 548 | 9038 (W held: 8628) |

Stick: 0, 15 and 30 degrees forward of sideways land 2467, 2449 and 2467 ahead. First person as third.
MODERN with KEEP: 2362 against 2333 with W held. Changed in the menu during play: 2466, 546, 2466.

Fourteen ledges, each met at 45 degrees: 8 caught with W held, the same 8 with W let go. With W held he
also climbs at once; with A alone he hangs until W, as in every style.

ORIGINAL, MODERN and CLASSIC: the same scripts from one savestate match the build before update by
update (position, velocity, animation). `tests/local/test_jump_momentum.py` holds the rule.
