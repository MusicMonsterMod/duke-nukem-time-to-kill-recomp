# D09D - Gamepad feel: smooth turning, STICK RUN and TURN FEEL

2026-12-24. Labels: measured (offscreen runs of the real game, private settings and cards, a simulated
right stick held still), read (from code), judgment. Demo and research:
[artifact](https://claude.ai/artifact/VSgKJ6UmNuKStsb6JeMHKC), [tracked copy](artifacts/gamepad-feel.html).

## Turning (fixed; confirmed smooth by the user on the real display)

Cause (read): `controller_frame` turned the stick into one finished look step per input frame and put it in the
mouse's sample ring. `input_live_look`, which gives each present its own view, spreads a step over at most 8 ms and
cannot see a step that has not been made yet, so the view stood still and then jumped. The mouse's steps arrive
about every millisecond and its queue is peeked, so it did not show this.

Fix: the stick is a turn rate that holds from the input frame that reads it until the next one (`pad_look`,
`pc_input.cpp`), as the turn keys already work. The look is then known at any time, past or up to 50 ms ahead.
The game's own yaw takes a stick change one input frame later than before; the drawn view does not wait for it.

| Case, stick at full (measured) | Presents with no turn, before | After | Largest step / mean, before | After |
| --- | --- | --- | --- | --- |
| 240 Hz, first person | 75% | 1% | 8.6 | 3.0 |
| 120 Hz, third person | 52% | 2% | 4.6 | 1.2 |
| 60 Hz, first person | 23% | 1% | 2.2 | 2.0 |

"No turn" is under a tenth of the mean step; pauses of 150 ms or more are left out (the trace reaches back to
before the stick moved). A second 240 Hz run of the old build gave 74%. The mouse at 240 Hz: 7% and 1% in two runs.
A PS3 pad at rest moved by one step of 256 in 5 s, inside the dead zone.

## Running (read)

Stick deflection never decides walk or run. `input_running` is RUN MODE (off at every start, no pad button)
reversed by `walk`, which was on L3: a pad player ran only while L3 was held down. Paces are 2030 and 9520 (run is
4.7 times walk). The pace also grew with the push past the dead zone (measured: 113 units a second at 30%, 270 at
50% walking; 1551 at 60% running); the study first missed this.

## As built (Modernized; user's picks are the defaults)

OPTIONS > CONTROLS, schema 97:

- **STICK RUN** (`controller_run`, `DNTTK_CONTROLLER_RUN`): `always` (default) runs past 55% of the left stick and
  walks again under 45%; the WALK / RUN button (L3) switches walking on until pressed again, with a WALK ON / WALK OFF
  notice. The run is kept 80 ms below the line, so a stick springing back to rest does not end in a walking step.
  `toggle`: the button starts a run; a second press or 150 ms at rest ends it (a change of direction does not).
  `hold`: as before D09D. In `always` and `toggle` each pace is full at any push, as on the keyboard and in the demo.
  A large dead zone moves both lines up. `input_running` is the one rule, so jumps, water, the jetpack and
  crouch walking follow it. At rest the pad's rule holds while the pad is the device in use; keys keep their own.
- **TURN FEEL** (`controller_feel`, `DNTTK_CONTROLLER_FEEL`), as shares of STICK LOOK:

| TURN FEEL | Speed | Curve | Extra at the rim, left and right only | Up and down |
| --- | --- | --- | --- | --- |
| STEADY | 90% | 2.0 | none | 60% |
| BALANCED (default) | 100% | 1.8 | +60%, in over 0.25 s | 60% |
| QUICK | 120% | 1.6 | +100%, in over 0.25 s | 65% |
| LINEAR (as before D09D) | 90% | 1.0 | none | 100% |

- STICK LOOK 200 (was 180) and STICK DEADZONE 15 (was 20). Migration moves the old defaults; changed values stay.

Measured in the game at 240 Hz (first person): 618, 590, 2829 and 2913 units a second at 30, 50, 60 and 100%
push; 624 at full push after one L3 click, 2907 after a second; 43, 132 and 320 degrees a second at 50, 80
and 100% of the right stick. Full stick on the final build: no still presents, largest step 1.1 times the mean.

## Schemes offered in the study (judgment)

| Scheme | Run | Turn |
| --- | --- | --- |
| Always run (recommended) | past 55% of the stick, walk again under 45%; L3 toggles walking | 200 deg/s, power 1.8, +120 deg/s at the rim over 0.25 s, pitch 60%, dead zone 15% |
| L3 toggle | one click, ends on a second click or at rest | same |
| L2 run | held L2; GRAB has to move | 180 deg/s, squared, no rim boost |
| Today | held L3 | 180 deg/s, straight line, dead zone 20% |

Comparable open source shooters (QuakeSpasm, Yamagi Quake II, Doom 3 BFG) square the stick, turn at 160 to 240
deg/s and look up and down slower. Sources, with third-party guides marked, are in the artifact.

## Checks

`ttk-input-test` has a new case: equal turn per present before and after the input frame that counts it, and no
movement after release. Three older checks now allow for the rate acting from the frame that reads it.
It also covers the three STICK RUN modes, the four feels' rates, the dead zone and the keyboard beside the pad;
`test_controller_feel_migration` covers schema 97. Native input, aim and controls suites pass (187 PASS lines in the
controls suite); 404 Python tests pass. Both menu rows were photographed and a changed value was saved.
Harness: `recomp/analysis/d09d/` (local only): `runs.sh PREFIX RATE:VIEW...`, `still.py`.

## Acceptance and limits

- User accepted 2026-12-24, played with a real pad.
- Not covered: split-screen (it reads the raw pad) and the free automap's turning.
