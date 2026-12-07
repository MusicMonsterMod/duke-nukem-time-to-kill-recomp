# D35I4 - Pole and chain climb at ladder pace

2026-12-06 to 2026-12-07. Done (user-accepted 2026-12-07). Follows D35I3 (note 623); built the way D35I2
built the wall climb (note 232).

## The request

Once climbing, poles and chains were slower than ladders: the original
hang-climb 194/195 rises about 317 units a stroke in 29 fields, about 640
units a second, where the ladder's two strokes 188/189 rise 518 units in 42
fields, about 740. The user asked for every climb at ladder pace. Playing
194/195 faster is ruled out (no sped-up clips), so the user chose an authored
climb, picked from three styles rendered in the D35I3 design artifact: A
grip, B frog, C rope. The user chose A.

## The climb (tools/local/ttk_pole_climb.py)

- The ladder's two strokes give the rhythm, body and reach; the hands and feet
  are posed onto the pole by inverse kinematics (`ttk_crouch_walk` Leg/Arm),
  as `ttk_wall_climb.py` does for the wall's X frame.
- Pole axis `POLE_Z` = 225 ahead of the pelvis: the original places Duke 225
  from the axis along his heading (`pole_climb.inc`), so the authored pose
  matches every pole and chain without per-object data.
- Style A (grip): hands on the pole 34 to each side of its center line, 30 in
  front of the axis, one above the other; the holding hand is locked where it
  took hold for its stroke, the released hand eases into its reach over 30% of
  the next. Feet pinching the pole in front, 26 to each side, ankles 95 short
  of the axis so the toes stop at its front, stepping up in turn on the
  ladder's own foot heights; knees a little out.
- Sampled by distance climbed: 32 keys over the 518-unit cycle; host clip 73 in
  `ttk-anim.pack` (`pack_entries`, built by `ttk_crouch_walk.py`). Holding-hand
  slip over a cycle 1.5 units.
- `--render DIR [--styles A,B,C] [--today]` draws behind, side and
  front-quarter GIFs with the pole (`ttk_anim.render` now takes optional flat
  scene triangles, `extra`, in its depth buffer).

## Runtime (src/ttk/pole_climb_pose.inc)

Modernized with LADDER CLIMBING MODERN, on a pole or chain (type flags 0x400
without 0x300) in the hang-climb 192-195, mode 3. The original handler still
owns the climb: its strokes and their sounds, the top exit 196, the step-off
191 and letting go.

- Pace, at 0x8005a210 after `climb_catch_update`: the host adds
  `740/640 - 1` of the height the original moved Duke since the host last left
  him, up or down (about 3 units an update). Moves over 64 units in an update
  are placements, not the climb, and are left alone; nothing is added while
  the D35I3 catch lift eases.
- Pose, at 0x800411b8 after every channel blend: clip 73 between the two
  nearest keys of a phase that follows the distance Duke actually climbs, so
  the holding hand stays on the pole at any pace, the pose waits while he
  rests and climbing down plays the cycle backwards. Eased in and out over 4
  updates (`wall_climb_ease`) around catches, mounts and exits. A sidearm out
  on the pole (D08J6A) keeps its arm (ROT 13-15).
- Developer: `DNTTK_POLE_CLIMB=original` keeps the original climb,
  `DNTTK_POLE_PACE` overrides the multiplier.

## Measured

Offscreen lab (`recomp/analysis/d35i3/probe.py`, the user's pole and chain
save states as private copies):

| Climb | Before | After |
| --- | --- | --- |
| Chain, W held | about 640 units/s | 2156 units in 176 fields, about 735 |
| Pole from the floor | about 640 | 1435 in 118 fields, about 730 |
| Pole, climbing down | about 640 | 363 in 30 fields, about 726 |
| Ladder (unchanged) | 740 | 740 |

- Up, a stop (rest 193), down to the bottom and the original step-off 191 to
  the floor, on the pole and the chain.
- Third-person frames (pole and chain): hand over hand on the pole, feet
  pinching it. First person: the hands reach to and grip the pole, presented
  much as the original climb's arms were (`recomp/analysis/d35i3/shots/`).

## Tests

- `ttk-controls-test`: the D35I3 group checks the pace (20 up gains 3, 20 down
  gains 3, a placement gains nothing, CLASSIC nothing), the phase following
  the distance, and the pose easing in and asking for clip 73. Suite passes.
- `test_ttk_anim`: the pack holds 25 clips (pole climb added).

## Limits

- Offscreen only: how the new climb looks at the player's frame rate, in both
  views, is the user's playtest. Tuning left open: grip width, how far the
  knees go out.
- The original step-off at a pole's or chain's bottom (191) still takes about
  90 fields (1.5 s) before Duke walks; not part of this job.
- Before/after GIFs (behind, side, front quarter; today's 194/195 against
  style A) are kept locally in `research/before-after/D35I4/`.
