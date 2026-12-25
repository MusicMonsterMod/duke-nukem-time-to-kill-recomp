# D09E - The left stick on the water surface

2026-12-24. D09E to D09E3: user accepted. Modernized, both SWIMMING options, first
and third person; Vanilla unchanged. Labels: M measured (offscreen runs of the real game from a copy of the reported slot, simulated pad),
R read (code or disassembly).

## Cause (R, M)

- The surface swim (handler 0x800455bc, mode 4) has four strokes, each along one body axis: 125 forward, 126 back,
  123 / 124 sideways. The body faces the view. A strafe button held with forward or back turns the stroke by a
  fixed offset (+0x2b4). That makes eight directions.
- `controller_frame` marks a direction as held for any lean past the dead zone. A thumb 3 degrees off straight ahead
  pressed Forward and a strafe button, and each change of side swung the offset over.
- A change between forward, sideways and back passes through the idle 122: one update without motion, then the
  button's pressure ramp from the start.

Land and underwater swimming take the stick's angle directly, so they did not show it. None of this is D09D's or
D08AH's code; an older build was not run.

## Fix

- `swim_stroke` (`control_math.h`): one stroke for each stick angle. Forward and back take 67.5 degrees to each side,
  sideways the rest; the held stroke keeps 7.5 degrees more. `input_pad` presses that one button.
- `swim_stick_begin` (`swim.inc`): from the swim handler's entry to the next update step (0x80055e80) the body
  headings +0x1c and +0x24 are set so that the stroke's axis points along the stick. The original's obstacle probe
  (0x8007be9c), wall slide and displacement read them, so Duke is tested along the way he goes. Then the
  view's heading returns.
- The stroke's clip is changed at the entry, without the idle, and the pressure ramp is kept.
- The drawn body turns through +0x2b4, half the remaining turn an update, at most 22.5 degrees.
- Letting go stops the stroke. For an update the buttons are still down, which gave a stroke along the view.
- Climbing out needs the forward stroke, a wall within 45 degrees of +0x24 (0x8007eaf0) and the body heading kept
  through the clip. E takes the forward stroke at any angle; three places that face Duke to the view leave a
  climb begun with the stick alone (`swim_stick_climbing`); and the pad gives only Forward until it ends.

## Measured (M)

| Case | Before | After |
| --- | --- | --- |
| 24 stick angles, run and walk: largest error | 50 degrees | 3.2 degrees |
| The same, mean | - | 1.0 degree |
| Stick turned round once in 3 s at a walk: median / largest error | 42 / 148 | 5 / 9-10 (45 ms of delay is 5) |
| Slowest moment in that turn (mean 650 units a second) | 93 | 480-530 |
| Held forward with a 3 degree sway | about 20 degrees off | about 1 |
| Camera turning about 85 degrees a second, stick at 45: mean error | not measured | 3-6 |
| E at the ledge, stick at 0, 45, 60, 90, 135, 180, -30, -60, -90, -120 with the camera turned to match | forward stroke only | climbs out at each |

First person gives the same angles. Swimming under water after a dive, surfacing again and firing while swimming keep
the angle (within 2.5 degrees).

Keys at that point: W, A, S, D and the diagonals measured as before (changed since, D09E1). The diagonals go 19 to 24 degrees off 45 at a walk; that
is the original offset and was left alone. Vanilla: Up, Down, L2, R2 and both diagonals give the same headings
and clips on the old and the new build, speeds within 3%.

Harness (local): `recomp/analysis/d09e/`: `circle.py`, `feel.py`, `climb6.py`, `moves.py`, `van.py`. Several games at
once cost some rows after a load (the input capture was still off, keys too); those cases were repeated.

## Limits

- STICK RUN HOLD: the surface stroke keeps its full pace at a gentle push, as before.

## D09E1 - Keys on the surface, and the same fault elsewhere

- Keys take the same path as the stick (`swim_dir_begin`; the pad asks for one stroke). M: W, A, S, D and the diagonals
  within 3 degrees; E at a ledge climbs out for W, W+D, D, S+D, S and A turned towards it.
- `controller_held` (`pc_input.cpp`) is now the nearest of eight directions with 5 degrees of hold at each edge. It feeds
  ladders, poles, chains, hangs, unowned falls and the CLASSIC jetpack. `move_x` / `move_y` keep the exact angle.
- `wall_climb.inc`: the clip goes by the held direction, the step by the exact angle, at the same pace.

| Path in degrees (M) | Stick 5 | 15 | 30 | 45 | 60 | 3 degree sway |
| --- | --- | --- | --- | --- | --- | --- |
| Wall climb before | 45 | 45 | 45 | 45 | 45 | -45 to 45 |
| Wall climb after | 6 | 15 | 30 | 45 | 60 | -3 to 3 |
| CLASSIC jetpack before | 28 | 28 | 28 | 28 | 28 | -67 to 16 |
| CLASSIC jetpack after | 1 | 1 | 28 | 28 | 28 | 2 to 3 |
| MODERN jetpack (path was right) | 5 | 15 | 30 | 45 | 60 | -2 to 2 |

The CLASSIC jetpack has the original's eight directions, and its diagonal is 28 degrees with keys too. Ladder: a stick at
85 degrees climbed at full pace and now stays put, as at 90. Not measured: poles, chains, ledge hangs, unowned falls. A
climb caught in the air (`climb_catch.inc`) still accepts any upward lean, on purpose: it is the more forgiving.

## D09E2 - The crosshair above the head in water

`camera_raise_goal()` (`clear_lens.inc`, D10I) gave no raise while swimming. It now gives 1.25 times the land raise on the
surface, where he is upright and his head is nearer the look point, and 0.7 underwater, where he lies forward.
M, highest joint below the crosshair in 240-line pixels at level: land 38, surface 41, underwater 36 (30 to 36 looking
up or down 25 degrees, except one side joint). The existing 150 ms ease covers the dive (206 to 127), surfacing and climb-out.
Not measured: a low ceiling over water (the existing ceiling probe applies). Shots land on the crosshair (playtest).

## D09E3 - The body faces the crosshair while shooting underwater

The original thrust moves along the body yaw, so `swim_steer_underwater` faced the body where Duke swam: M, 90 degrees off
the crosshair with A or D, 180 with S. D08O2A aims only the shoulders. The travel heading is now in +0x1c only
from the swim handler to the next update step (`swim_under_begin` / `swim_under_restore`), as on the surface. The drawn
body stays on the view with a 12 degree lean into a sideways swim (30 degrees still looked sideways from behind, because he
lies flat). It turns half the gap an update, at most 22.5 degrees; the turn used to be instant.
The user accepted this while shooting and asked for the same posture without shooting: it now holds for all underwater swimming.
The travel pitch goes the same way (S looking down swims up and back while he keeps looking down).
Two later steps undid the lean: `face_view` wrote the plain view yaw just before the model build, and the redraw between
updates (`late_heading`) then turned him to the wrong side. Both now know the lean (`swim_body_lean`).
M, chest and hips against the view: A -13, D +11 degrees, toward the side he moves.
M: the path stays within 3 degrees of the asked direction (A, D, S, W+D), at the same pace.

Results and playtest page: [swim-stick-controls.html](artifacts/swim-stick-controls.html).
