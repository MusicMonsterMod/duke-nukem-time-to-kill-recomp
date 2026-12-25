# D08AJ - The ledge shimmy: what makes it clunky

2026-12-25. Built since: the picked values, the game's own measurements and the result are in [note 697](697-d08aj3-shimmy-motion.md).

Analysis for the shimmy job, before any game code changed. Read from the owned EXE and disc clips, or calculated from
them. The live shimmy has not been measured (D08AJ2): test runs did not reach a settled hang.

## How it works

- Mode 6 is the ledge hang: 149 idle, 152 left, 153 right, 147 / 148 catches, 140 pull-up. Mode 7, the ceiling hang, is separate.
- Start: 0x800473f0 to 0x800474a8 tests Left and Right, asks the ledge test 0x8007e340, then sets 152 or 153.
- During a step 0x80047674 asks again and adds the clip's root motion (+0xfc to +0x100). No input test was found there.
- At the clip's end 0x8004ca2c aligns the hands and the wall (0x80044cac), then picks 152, 153 or 149.

| Clip | Length | Travel | Average |
| --- | --- | --- | --- |
| 152 left | 6 keys of 50 ticks, about 0.9 s | 239 units | about 264 a second |
| 153 right | the same | 190 units | about 209 a second |

Times assume 330 clip ticks a second (from note 690). For comparison, the wall climb goes sideways at about 750
units a second (measured).

## Why it feels clunky

1. It is about a third of the wall climb's sideways pace.
2. Each step surges, then moves backward over its last third.
3. There is almost no travel in the first 0.15 s.
4. Letting go, turning round and pulling up wait for the step to end, up to about 0.9 s.
5. A step to the right is about 20 percent shorter than one to the left.
6. It is all or nothing: no pace from the stick, and holding a direction repeats start and stop.

Unknown: corners, and the start and stop delays in play.

## Approaches

- A. Retimed original: the same clips faster, at a steady pace, with an early exit. Cheapest; the hands may slide.
- B. Hand over hand, driven by distance (recommended): the host moves Duke, an authored cycle follows, and the holding hand
  stays fixed. This is how the wall climb works (note 232, `wall_climb_pose.inc`).
- C. B with momentum: body swing, a lunge on a fast start, corner turns. The best feel, and the most collision and first-person work.

Suggested start for the lab: 600 units a second (250 at a gentle push), 0.12 s to pace, 0.10 s to stop, 0.15 s to turn round,
300 units a reach with 25 percent overlap. The user sets the real values there.

## What has to keep working

- The ledge test for every step, with a half-size retry as in `wall_climb.inc`; the wall alignment and the hang height (`ledge_reach.inc`).
- One-hand fire and aim own the gun arm (`climb_fire.inc`, `climb_aim.inc`); armed, the original refuses to shimmy.
- First-person contact arms and hang eye (notes 257, 305, 306), the camera (`clear_lens.inc`), the pull-up into `mantle_flow.inc`.
- Saves made in mid-step, and Vanilla.

The clip and skeleton data for the lab are local only (`recomp/analysis/shimmy/`): they come from the game. A tracked page uses a stand-in figure.

Lab: [shimmy-lab.html](artifacts/shimmy-lab.html) (D08AJ1).
