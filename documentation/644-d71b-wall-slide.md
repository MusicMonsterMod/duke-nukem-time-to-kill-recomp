# D71B - Duke slides along walls (Duke 3D's tangent share)

2026-12-12. Status: Done (user-accepted 2026-12-12). Job:
[D71B](../jobs/controls.md#d71b---wall-humping-smooth-slide-along-walls-eduke32-feel).
Modernized only (independent movement); Vanilla never plans a slide.
Implementation: `recomp/src/ttk/wall_slide.inc`, wired in
`recomp/src/ttk/modern_controls.cpp` (ground dispatcher, walk/run hook, probe
redirect).

## How the original meets a wall (CODE)

The walk handler `0x80053404` and the run handler `0x80053500` ask the move
probe `0x8007926c(player, 4)` about one step (note 185, note 617). On a wall
(answer 3) the probe leaves, through `0x800671e8`:

- `+0x1b4/+0x1bc`: the unit (4096) direction of the move's part along the
  wall (the velocity minus its part along the wall's normal, normalized);
- `+0x1c0`: the angle between the move and the wall's normal (`acos`,
  `0x8002b604`): 0 is head-on, `0x400` runs along the wall.

What the handlers do with it:

| Handler | Answer | Original response |
| --- | --- | --- |
| walk `0x80053404` (table `0x800158f0`) | 3 | obstacle action `0x80051cf0` (mantle, ladder, push); otherwise idle 63: a dead stop |
| walk | 1, 4, 6 | idle 63 |
| run `0x80053500` (table `0x80015910`) | 3, angle up to `0x200` | obstacle action, then the bump 94/95 with thud `0x2007` |
| run | 3, angle `0x200..0x400` | slide `0x8003ed40`: speed x (4 x angle - 1024) / 4096 along `+0x1b4`, judged again with mode 6 (table `0x80015930`): a refusal (1, 4) is idle 63, a wall the bump |

So the original slide is a linear ramp: 25% of the speed at 45 degrees into
the wall, 53% at 20, 75% at most (moving along it). Walking never slides.

Measured before (lab `recomp/analysis/d71b/slide.py`, DUKE HILL shelf
corridor, local): running 20 degrees into the wall about 63 units per update
against 96 in the open, 45 degrees 31, 60 degrees a stop at once; W+D
strafe-running into the shelving 31; W+D walking a stop after 6 updates;
W+A strafe-running a stop after 2.

## Duke 3D

`clipmove` keeps the part of the move that runs along the wall it hits: the
speed falls with the cosine of the angle to the wall (94% at 20 degrees, 71%
at 45, 50% at 60) and never to a stop while some of it runs along the wall.

## The slide (Modernized)

Once per update, at the ground dispatcher `0x80048410` (from `0x8004b634`),
before the idle, walk or run handler, for the gaits 63 and 72..79 on settled
ground (mode 0, not in a jump, shallow water as `terrain_step_probe`):

1. **The handler's own question first.** `wall_slide_probe` calls
   `0x8007926c(player, 4)` through `original_call`, Duke's heading kept, the
   probe steered to the requested direction by the `0x800780b4` hook exactly
   as the handler's call is. The heading matters: a first version turned
   Duke's heading to the request for the call (as `terrain_probe` does) and
   got "clear" where the handler, along the same vector and endpoint, hit
   the shelving (MEASURED). The probe's player fields are put back.
2. **Plain walls only.** The slide is planned for answer 3 (a wall) and
   answer 1 (under 880 of headroom, a wall for a standing Duke) when:
   - no object is in contact (crates, pushables, ladders and furniture keep
     the original answer: obstacle action, push, mantle, stop);
   - with E held, the floor ahead is not a climbable ledge (a step of 256 to
     `0x4e0`): the obstacle action mantles those. Without E the original only
     stops at them (MEASURED, LEVEL 2 rock ledge), so they slide;
   - the move is more than 22.5 degrees (`0x100`) off head-on: a press
     straight into a wall keeps the original stop and bump.
3. **The direction.** The original's `+0x1b4` direction when it gives one.
   When it does not (headroom, or no floor under the probe point and the
   normal ray missed, both leave the fields zeroed) the two axis parts of
   the request are tried, the larger first; the level's walls run along the
   grid axes (note 617). The axis part must be over sin(22.5 degrees).
4. **Not into a corner.** The probe is asked again along the slide direction;
   a wall or no headroom there keeps the original answer.
5. **The move.** The walk/run hook writes the velocity as the request's share
   along the wall (`v . t`, Duke 3D's clipmove) instead of the request, and
   the handler's own probe is steered along the wall. The original then
   judges that step as any other: floors, steps up to 256, drops, objects,
   and the position add. The idle start probe uses the same direction, so a
   standing Duke pressing diagonally into a wall starts moving.

`DNTTK_WALL_SLIDE=0` turns it off (lab A/B), `DNTTK_WALL_SLIDE_CONE=<degrees>`
sets the head-on cone, `DNTTK_WALL_SLIDE_TRACE=1` logs each planned slide
(`2` every probe). Counters in `ttk_input` controls, `wall_slide`.

## Measured after (offscreen, private settings, current build)

DUKE HILL shelf corridor from 23044 -635 -22988, 1.6 s holds, units per
moving update (open running is about 96, walking about 22):

| Case | Before | After | Duke 3D share |
| --- | --- | --- | --- |
| run 10 degrees into the wall | 81 | 100 | 98% |
| run 20 degrees | 63 | 94 | 94% |
| run 45 degrees | 31 | 73 | 71% |
| run 60 degrees | stop after 2 updates | 54 | 50% |
| W+D strafe-run (45 degrees) | 31 | 72 | 71% |
| W+D walk | stop after 6 updates | 17 the whole hold | 71% |
| walk 45 degrees | stop after 9 updates | 17 the whole hold | 71% |
| walk 20 degrees | a stop after 34 updates (in both builds before the axis fallback) | 22 the whole hold | 94% |
| W+A strafe-run | stop after 2 updates | slides to the crate, stops there (an object) | |
| straight along the corridor | 97 | 97 | |

The 10-degree run measured above 96 because part of the hold was in the
open (the mean counts only updates that moved). LEVEL 2 start (`goto 2 at 14912 3717 19000 180`, shallow water, a rock
overhang): W+A walk and run under the overhang slide to the ledge face (1317
and 1371 units; before, a stop after 328 and 365). The E mantles there are
unchanged in both builds: E tapped at contact, held, and pressed early all
climb with 134. Running along that wall (W+D) also slides further (3377
against 3274).

## Limits

- Not measured on other levels, ladders, poles or pushable crates in the
  slide's path (objects keep the original answer by design).
- The head-on cone (22.5 degrees) is a choice; Duke 3D has none. A press
  within it keeps the original stop (walk) or bump (run).
- Sliding is on the ground gaits only: the crouch walk (181..184), wading and
  the airborne slide (D08Z1) are unchanged.
