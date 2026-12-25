# D09F - A released stick's rebound no longer moves Duke

2026-12-25. Labels: measured (a real PlayStation 3 pad's raw reports, or offscreen runs of the real game with private
settings and cards), read (from code).

## Cause

A stick let go quickly springs past its center for a moment. The game reads the stick once per input frame (60 Hz), and any
reading past STICK DEADZONE is a push at full pace (D09D, read). One such reading turned Duke round, and the stride it
began played on: 846 units against the flick (measured). It needs an input frame to fall on the rebound, so it comes and
goes. Without a rebound Duke never moved against a flick (measured), so the direction handling itself is right.

Measured on the user's pad (a report every 10 ms, 70 releases and 14 reversals, `recomp/analysis/d09f/`, local):

| | Rebound after a flick | Deliberate fast reversal |
| --- | --- | --- |
| Largest reading, share of a full push | 0.67 forward and back, 0.46 sideways and diagonal | 0.85 to 1.0 |
| Shape | past center in 1 or 2 reports, under 0.2 after 20 ms | past 0.8 in 10 to 20 ms, and stays |

Every fast forward and back flick in the final recording passed the 15% dead zone on the far side. A larger dead zone is
no answer: it would have to be 70%.

## Fix (Modernized)

`recomp/src/ttk/stick_spring.h` (`StickSpring`): a reading on the far side of the center, within 60 ms of a push and under
80% of it, is the rebound. Until 50 ms after it began, readings that small count as rest. A larger one is a reversal and
counts at once; everything else passes unchanged. `pc_input.cpp` feeds it every report of the gameplay pad at its own
time (an SDL event watch), so a flick shorter than an input frame still explains the rebound after it. All of Duke's
Modernized stick movement and STICK RUN's rule use the result.

Unchanged: the right stick, keys, Vanilla and split-screen (they do not read this path).

## Measured

| Case | Before | After |
| --- | --- | --- |
| The recording replayed at every frame phase: a release that reads backward | 64 to 69% | 0 of 70 releases |
| Recorded flicks in the game, land: Duke went against the flick | 21 of 40 | 0 of 60 |
| Recorded flicks, water surface: a direction against the flick | 14 of 24 | 0 of 24 |
| Recorded flicks, crouched | not run | 0 of 24 |
| Recorded reversals in the game: crossing the center to Duke moving back | 19 to 33 ms | 14 to 54 ms |
| Vanilla, stick forward and back: distance | 1688 and 1246 | the same |

Land was run in third and first person. Replayed at every phase, a fast reversal reads 16 ms later on average (33 ms at
most): its first reports look the same as a rebound. A quick reversal that stops short of 80% waits up to 50 ms. Slow
pushes, starts, stops and turning the stick round its rim are not delayed.

## Checks

`ttk-stick-test` (portable, also in CI): rebounds at every angle and frame phase, recorded ones, short flicks, reversals,
rolls and double flicks. `ttk-input-test` covers the real gamepad path. Developer tools: `DNTTK_TEST_CONTROLLERS` replays a
recorded flick from `PATH.flick`, and `DNTTK_STICK_TRACE=path` writes the raw stick, the direction and Duke's position per
input frame.

## Acceptance and limits

- User accepted 2026-12-25, played with the real pad.
- One pad was measured. A worn stick that rebounds past 80% of a push would still get through.
- Climbing, the jetpack and split-screen were not run with recorded flicks.
