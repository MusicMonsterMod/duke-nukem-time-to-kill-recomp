# 583 - D17BF11: cheaper 180 Hz joint blending

Job [D17BF11](../jobs/graphics.md#d17bf11---cheaper-180-hz-joint-blending),
proposal 4 of [note 580](580-d17bf7-fighting-enemy-cost.md). Title code (the
redraw blends, Modernized) and one framework change (the entry-hook lookup,
both profiles, same behaviour).

Status: Done (user-accepted 2026-11-29: "perfect. lock it in close it out. excellent").

## 1. What changed

- **Blend decomposition once per captured matrix** (`frame_replay.cpp`).
  - Every present blends each drawn joint and object transform from the base
    frame toward the next one. `blend_rot` did all of it each time: column
    scales (6 square roots), two matrix-to-quaternion conversions, two
    quaternion-to-matrix round trips for the residuals, then the slerp.
  - It is now split. `decompose` holds the half that depends on one matrix
    only: column scales, unit quaternion, and the round-trip residual
    `a - from_quat(q) * s`. `blend_dec` holds the slerp and the output.
  - A frame's matrices never change after capture, so each decomposition is
    kept beside its matrix: `ActorState::dec` for the joint matrices patched
    in RAM, `Frame::xf_dec` for the transforms substituted at `0x800292a0`.
    It is filled at the matrix's first blend and reset when the slot is
    recaptured.
  - Each decomposition is reused about 17 times in the lab (each frame is the
    base and the target of several presents at 180 Hz).
- **Same arithmetic, same halfwords.**
  - `blend_dec` is `blend_rot`'s code, operation for operation.
  - The dev and LTO+PGO builds use no `-march` and no fast-math, so there is
    no FMA contraction and the doubles are identical.
  - A negated quaternion gives exactly the same `from_quat` matrix (every term
    is a product of two components), so the stored residual of the target
    does not depend on the sign the slerp picks.
- **Direct entry-hook table** (framework, `mod_runtime.cpp`).
  - `psx_mod_function_entry` used to scan all 83 registered hook addresses on
    every hooked game-function entry.
  - It now probes an open-addressed table from address to that address's
    callbacks, kept in registration order (4 or more slots a distinct
    address, Fibonacci hash).
  - A registration builds a new table; older tables stay allocated, so a
    dispatch already running keeps reading its own table. The title registers
    every hook at startup (`TTK_REGISTER`).
  - The unused address list is gone.
  - New CI runtime test `runtime/tests/test_function_entry_table.py` runs the
    real source. It checks: order, an address with no hook, duplicate and
    invalid refusals, 300 colliding addresses, and a registration from inside
    a callback (taking effect from the next dispatch).
- **Not done: moving the blend to the redraw workers.** After the cache the
  blend is 0.4% of the game's samples. Moving it would add a parameter format
  and a second blend site for little gain (the leanest option).

## 2. Exactness

`DNTTK_BLEND_CHECK=1` runs the original `blend_rot` beside the cached path for
every blend and compares the success flag and all nine halfwords.

Lab: level 9, god mode, 0, 5 and 13 enemies spawned in front of Duke (57, 95,
204 and 623 mix), CPU SPEED 150%.

| Run | Blends compared | Differing | Decompositions made / reused |
| --- | --- | --- | --- |
| 180 Hz, 0/5/13 spawned | 3,052,483 | 0 | 329,094 / 5,775,872 |
| 120 Hz, 0/13 spawned | 1,227,071 | 0 | 175,003 / 2,279,139 |
| Negative control `DNTTK_BLEND_FAULT=1`, 5 spawned | 673,460 | 676 | 90,580 / 1,256,340 |

- The negative control flips a low bit on every 997th cached result (and
  shows the original, so pictures are unaffected). The check caught every
  one.
- Since every blend's output equals the original's, the job data handed to
  the redraw workers is unchanged, and so are the pictures. A frame-locked
  picture comparison is impossible (note 582 section 5). The crowd shots of
  the cost runs show intact skeletons.

## 3. Cost (desktop dev build, level 9, 180 Hz, CPU SPEED 150%)

- **Blend host time**, `DNTTK_BLEND_TIME=1`: the gameplay jobs' `build_params`
  and `append_xf`, per game update. Same binary, `DNTTK_BLEND_CACHE=0` (the old
  path) against the default, two interleaved rounds. The ranges are the
  2,000-job reports in each window, as enemies join the fight.

  | Spawned | Per present (old) | Cached |
  | --- | --- | --- |
  | 0 | 138-140 us | 91-106 us |
  | 5 | 245-296 us | 186-222 us |
  | 13 | 653-1,719 us | 415-1,135 us |

  A job holds 18-19 joint blends and 74-293 transform blends. Per job the cost
  falls by 23-37%.
- **Hook lookup.** In a `perf` sample of the 13-enemy fight,
  `psx_mod_function_entry` falls from 1.50% to 0.30% of all of the game's
  samples.
- **Game updates a second** (20 s windows; thread = the emulation thread's
  share of a core):

  | Build | 0 | 5 | 13 | Thread at 0 |
  | --- | --- | --- | --- | --- |
  | Before the table, old blend | 29.9 / 29.9 | 18.9 / 19.2 | 12.6 / 12.6 | 0.58 |
  | Before the table, cached | 29.9 / 29.9 | 19.1 / 19.0 | 13.7 / 12.5 | 0.56-0.58 |
  | Table and cache (final) | 29.9 / 29.9 | 18.7 / 18.6 | 12.7 / 12.4 | 0.51-0.55 |

  - At 5 and 13 the gain (0.6 ms an update at 13, under 1% of the thread) is
    inside the fight-to-fight noise of about 1 update a second.
  - With no enemies the thread drops by about 0.03-0.05 of a core.
  - One 13-enemy window recorded under `perf` read 8.3 updates a second; two
    repeat rounds of the same build read 12.4-12.7. That window is noise, not
    a regression.
- The gain is smaller than note 580 estimated (0.3-0.6 ms an enemy): there the
  0.25-0.4 ms counted the whole present path (`timeline_provider` and
  queueing), not the blend alone.

## 4. Vanilla

- `run.py --vanilla` lab launch (`analysis/d17bf11/vanilla_check.py`, local):
  `Profile: Vanilla`, frames advancing, gameplay picture normal.
- No blend runs there (the check reports no blends).
- The hook table changes only how callbacks are found: the same callbacks run
  in the same order.

## 5. Switches

| Setting | Effect |
| --- | --- |
| `DNTTK_BLEND_CACHE=0` | the old per-present `blend_rot` (A/B) |
| `DNTTK_BLEND_CHECK=1` | compare every blend against `blend_rot`; summary every 200,000 and at exit |
| `DNTTK_BLEND_FAULT=1` | the check's negative control |
| `DNTTK_BLEND_TIME=1` | host time of the gameplay jobs' blends, every 2,000 jobs |

## 6. Limits

- The camera's `blend_view` and the camera `blend_rot` (one each a job) keep
  the old path.
- The cost is measured in one lab scene (level 9 street).
- Gameplay acceptance: the user accepted the build on 2026-11-29.

## 7. Lab

- `recomp/analysis/d17bf7/prof.py` (local) with
  `NOPROF=1 KS="0 5 13" SECS=20 EXTRA='{"DNTTK_BLEND_TIME":"1","DNTTK_BLEND_CACHE":"0"}'`.
  Logs are in `recomp/analysis/d10g-latency/runs/d17bf7-bf11-*/run.log`.
- `recomp/analysis/d17bf11/vanilla_check.py` (local).
