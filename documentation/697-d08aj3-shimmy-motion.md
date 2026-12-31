# D08AJ3-5 - The host-driven shimmy

2026-12-25. User accepted. Modernized. Code: `recomp/src/ttk/shimmy.inc` (motion), `shimmy_pose.inc` (pose). Analysis: [note 696](696-d08aj-shimmy-analysis.md).
M = measured in the game, T = offline test, R = read in the code.

## What the user picked in the lab

Hand over hand; 600 units a second, 250 at a gentle stick; 0.12 s to pace, 0.10 s to stop, 0.15 s to turn round; reach 300, overlap 25
percent, lift 35, sway 13 degrees, legs 0.12 s behind, head 22 degrees, bob 12; Shift or a full stick 1.25 times faster; corners: go round;
firing stops him; the ceiling hang in the same job.

## The original, measured (M)

| | Left | Right |
|---|---|---|
| Pace over 7 s, units a second | 290 | 244 |
| A stroke | 239 units, 0.91 s | 190 units, 0.91 s |
| Backward in each stroke | 67 units | 132 units |
| First motion | 0.12 s | 0.12 to 0.15 s |
| Still after letting go | 0.13 to 0.81 s | 0.15 to 0.80 s |
| Turned round | 0.33 s | 0.31 s |

A started stroke always finishes. He stops 143 to 167 short of an outside corner and 153 to 231 short of an inside one.
The bars: about 625 units a second, 0.15 s to start sideways, 0.25 s backward.

## How it works

- The original stays in its hang idle 149, the one state in which it reads pull-up, drop and grab (R). It gets no Left or Right (`pc_input.cpp`),
  so clips 152 / 153 never start. A save made in mid-shimmy is a plain hang.
- The step runs at 0x80055e80, right after the original's hang code. The handler 0x800471ec has no entry hook in the generated code, and none is needed.
- Duke's place is a function of the distance gone along the lip. An offset eases away: a catch above the ledge (as D08X), a hang not yet squared.
- Where he may go is the original's own ledge test 0x8007e340, asked every 32 units up to 450 ahead of him, with stand-in hands: it reads the posed
  ones. Ends are found to 4 units. Rays at chest and boots find walls. He brakes into both.
- Corners of 60 to 120 degrees: two rays give the new face, the original's test must hold a hand every 25 units on it, 17 lines must be free, and there
  must be 1000 units of nothing below. Outside he swings round the edge at the wall's distance (107); inside he cuts it in a curve. 220 units of each
  face belong to the corner. Let go there, he goes on to the nearer face; W waits, S and Space drop.
- The update lasts word 0x800d21fc / 300 seconds (M: 10 ticks at 30 updates a second). The clip clock runs a tenth faster.
- Bars (mode 7): a velocity vector over the grates, each step asked of 0x8007e6f8; at an edge he slides along it. The original hangs him from his left
  hand's drawn place, so a lifted hand would throw him up and down: his height is written over it.
- A save made between two faces loads on the nearest face the original lets him hold.
- `face_view` no longer turns a hanging Duke over shallow liquid. That was an older fault, seen over the lava of level 11.

Setting (schema 99): OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > SHIMMY, FLUID or ORIGINAL, live; `run.py --shimmy`; MODERN has FLUID, CLASSIC
ORIGINAL. Developer: `DNTTK_SHIMMY_POSE=0` (no pose). Debug port: `shimmy`, `shimmy_pose`.

## Result (M, 2026-12-25)

| | Measured |
|---|---|
| Pace, keys, at 60, 120 and 180 fps | 598 to 600 both ways; Shift 750 |
| Stick, every STICK RUN setting | 253 at 0.2, 305 at 0.3, 434 at 0.55, 600 at 0.9, 750 at 1.0 |
| First motion | 0.02 to 0.08 s |
| Still after letting go | 0.10 to 0.13 s, from 750 up to 0.15 s |
| Turned round | reverses in 0.06 to 0.10 s, full pace in 0.16 to 0.26 s |
| Direction held through a catch | moves 0.5 to 0.6 s after it, when the catch clip is over |
| Surveyed corners | 44 of 48 taken; one refusal undecided (stepped rock, level 2) |
| Bars | 587 to 597, Shift 747 |

Faults found by the testers and fixed:

- The view in first person stayed behind at corners: `shimmy_step` turns it by what Duke turns.
- That turn came once an update, so the drawn view stood still on every second frame at 60 a second (D08AJ6, 2026-12-31). `carried_yaw` counts it and `apply_late` blends it as it does the eye and the hands.
- The hang code can run twice in an update and moved him 20 to 36 units under the bars: the host's place is written back.
- A direction held through a catch started clip 152 or 153 at its end, and they repeat while it is held. Left and Right are now withheld from the catch on.
- STICK RUN stretches every lean to a full one: the pace reads the raw push (`InputFrame::push`). On a ledge the stick has four ways, so a low thumb does not drop him.
- After a corner the camera looks from right beside him, where rounding chose the side: within 10 degrees of that the last answer stands.
- The camera's follow rate at a pull-up is four times the hang's, which made it lurch: a lead from the hang keeps the hang's rate (`clear_lens.inc`).
- The rear hand closed up into the other (59 apart, 26 at a corner): 90 is kept.

Known: round an outside corner his body has more way to go than the edge and is faster for a moment, inside slower. Evening it out broke the
pose's turn limits. W and fire wait in a corner until he is on a face. Ledges on crates and moving objects were not tested: no hang on one was reached.
