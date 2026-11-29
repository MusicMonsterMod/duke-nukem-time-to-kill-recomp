# 582 - D17BF10 part 1: the native skeleton pose

Job [D17BF10](../jobs/graphics.md#d17bf10---native-skeleton-pose-and-actor-hit-test),
proposals 2 and 8 of [note 580](580-d17bf7-fighting-enemy-cost.md). Modernized
only; Vanilla never registers it. The actor hit test (proposal 3) is not part of
this step (section 8); it is now D17BF12.

Status: Done (user-accepted 2026-11-29: "im not seeing any problem with the
enemy animations, in combat or death poses etc"; "lock it in and close it
out"). Default cycle charge: the original's. Charging nothing (section 3) stays
the user's open choice.

## 1. What changed

- **Framework** (`dirty_ram_interp.c`, `dirty_ram_interp.h`, exported into the
  framework patch): a table of trusted native function bodies,
  `dirty_ram_register_native_function(address, fn)`.
  - The game dispatcher consults it for a game-text call before the compiled
    body. While the table is empty that costs one load and a branch.
  - A registered body is entered like the compiled one: only while the entry's
    own text is native-safe, and after the same dispatch-entry interrupt check.
  - The callback returns 1 when it ran the whole call (the architectural state
    the routine leaves, `pc` set to the return address), or 0 to decline, and
    then the compiled body runs.
  - Not consulted while a lockstep comparison window is armed. At most 8
    addresses.
  - Counters `native_function_calls` and `native_function_declines` in the
    debug `dirty_ram_stats` reply.
  - New CI runtime test `test_native_function.py`.
- **Title** (`recomp/src/ttk/native_pose.cpp`, new): the skeleton pose
  `0x80098204` and the routines it calls, ported instruction by instruction
  onto the live `CPUState`:

  | Routine | What it does |
  | --- | --- |
  | `0x80098204` | the pose: root, then each joint into the actor's table |
  | `0x8002ae14` | angles to matrix (sine `0x800b3a9c`/`0x800b3ad8`, cosine `0x800b3b6c`) |
  | `0x8002a5ac` | joint quaternion to matrix |
  | `0x800b3e5c` | matrix normalise (vector normalise core `0x800b3d9c`) |
  | `0x800b42ec` | compose (its D08O2A entry hook is called at the same point) |
  | `0x80010d60` | the table copy |
  | `0x80097b90`, `0x800b444c` | the joint offset (ApplyMatrixLV) |
  | `0x80097a44`, `0x800978f8` | the aim joints (look along a direction); `0x80097a44`'s entry hook is called |
  | `0x80067344`, `0x800b3d3c` | scale and normalise a long vector |

  - Every general register, HI/LO and every store is done in program order,
    including the dead stack frames.
  - Every COP2 transfer and command keeps the register file exactly as the
    framework's `gte_write_data`/`gte_read_data`/`gte_execute` leave it. The
    four commands the pose uses (MVMVA with the rotation matrix and no
    translation, SQR, GPF, OP) work on the register file directly instead of
    unpacking the whole GTE state per command. `DNTTK_NATIVE_POSE_GTE=ref` uses
    the framework's functions.
  - The head aim (`0x8002b328`, `0x80066f88`, 9% of aim joints) runs the game's
    own code as nested guest calls with the original's registers.
  - The error paths (no table, too many joints) decline.
  - The native runs only while the live text of all 15 routines is native-safe
    (`0x800b3d9c` passes through the D17BF9 equivalence). Registered when the
    Modernized profile activates, after that equivalence.
  - Activation log line: `ttk: native skeleton pose 0x80098204 (cycle charge
    ...)`.

The codegen hash is unchanged (`0xebce51ea`): no generated file changed.

## 2. Exactness

Check mode `DNTTK_NATIVE_POSE_CHECK=N`: on every Nth call it does these steps.

1. Run the original from the current state through the dispatcher (the native
   declines inside the check).
2. Restore main RAM, the scratchpad, the enemy pool and the registers.
3. Run the native.
4. Compare all 2 MB of main RAM (stack included), the scratchpad, the enemy
   pool (where actors and skeleton tables live since D17BF6), all 32
   registers, HI/LO, and all 64 GTE data and control registers.
5. Keep the original's result.

A call interrupted mid-way is skipped, because the interrupt handler's writes
are not the pose's. The redraw workers (forked processes) run the pose too and
check it the same way.

Final code, level 9, 13 spawned (10-11 near Duke), 180 Hz, CPU SPEED 150%,
every 2nd call, 30 s (`bf10-final`):

| | Count |
| --- | --- |
| Calls compared | 9,617 |
| Exact | 9,114 |
| Diverged | **0** |
| Skipped (an interrupt mid-call) | 503 |
| Exact by caller: drawing (ra `0x80033000`) / hit tests and others | 4,115 / 4,999 |
| Aim joints exact: `0x80097a44` / `0x800978f8` / head | 7,133 / 2,018 / 713 |

Earlier runs of each development stage were also exact:

- guest aim helpers: 9,301 and 9,234 compared;
- the fast GTE: 2,277;
- native aims: 2,272.

None diverged. The forked redraw workers' checks had no divergences either.

**Negative control** (`DNTTK_NATIVE_POSE_FAULT=1`, one table half flipped after
the native): every check reported it, naming the address and both values
(`ram 800D6A30 FFCF0291 vs FFCE0291`).

## 3. Emulated cycles (proposal 8)

The native charges emulated cycles itself, because the compiled body's
per-instruction charges no longer run. The check measures the original's cycles
per call and fits them by least squares to the number of joints and aim joints
(less what the native's own nested guest calls charge):

- **original**: 12,676 cycles a call on average (924 a joint);
- **default charge**: 924 a joint + 78 an aim joint - 119 a call (fit over the
  9,114 exact calls). On average Modernized's emulated timing is the original's.

The charge is one figure at the end of the call. Interrupts that fell inside
the pose's callees are delivered after it, like after any long leaf routine.
The instruction cache model and the GTE/load stall stamps do not see the
native's work. Picture effect: section 5.

`DNTTK_NATIVE_POSE_CYC=B,J,A` sets the charge. `0,0,0` is the alternative from
note 580 proposal 8: the pose costs no emulated time (a targeted overclock of
this routine in Modernized extended). **This is the user's choice; the default
keeps the original's timing.**

## 4. Cost (desktop dev build, level 9, 180 Hz, CPU SPEED 150%)

Host time per pose call, in place, same scene (8 spawned; `DNTTK_NATIVE_POSE_TIME=1`
and `DNTTK_NATIVE_POSE=orig`, which runs and times the original through the same
entry):

| | Original | Native |
| --- | --- | --- |
| Host time a call | 107.8 us | 33.4 us |

Development stages, timed in the check mode (cold caches after the restore):

| Stage | Host time a call |
| --- | --- |
| Original | 202-216 us |
| Native, framework GTE calls, guest aim helpers | 71 us |
| + fast GTE | 44 us |
| + native aim helpers | 34-35 us |

Of the last stage, the nested head-aim guest calls take 1.4-1.6 us. What remains
is mostly the framework's load and store paths, which the original pays as well.

Game updates a second, same binary, native off then on, two interleaved rounds
(`bf10c-*`, 20 s windows; the thread is the emulation thread's share of a core):

| Spawned (near Duke) | Off | On | Off thread | On thread |
| --- | --- | --- | --- | --- |
| 0 | 29.9 / 29.9 | 29.9 / 29.9 | 0.49 | 0.48-0.49 |
| 5 (3) | 18.4 / 18.4 | 18.9 / 18.8 | 0.70-0.72 | 0.67-0.69 |
| 13 (10) | 13.1 / 13.0 | 13.8 / 14.2 | 0.98-0.99 | 0.93-0.95 |

- With 13 the thread is below a full core with the native, so the emulated CPU
  budget is again the limit (note 578 section 4).
- With the pose charging nothing (`DNTTK_NATIVE_POSE_CYC=0,0,0`, an earlier build
  of the same native, `bf10b-free*`):
  - 5 spawned: 19.8 / 20.2 updates a second;
  - 13 spawned: 14.7 / 16.1.
- Fights differ from run to run, so single 13-enemy windows vary by about 1
  update a second.

## 5. Pictures and Vanilla

- **Modernized** (state slot 5, 240 settle frames, 60 Hz; `analysis/d17bf10/pictures.py`).
  As in note 581, a picture lands a few frames apart in Duke's idle animation,
  so pairs fall into discrete moments:

  | Pair | Differing pixels |
  | --- | --- |
  | on / off | 1,255 |
  | on2 / off2 | 3,973 |
  | off / off2 (control) | 221,086 |
  | on / on2 (control) | 220,887 |

  The on/off differences are inside the noise of identical settings. A
  frame-locked comparison remains impossible (no pause or step).
- The crowd shots of the cost runs (13 enemies) show intact skeletons.
- **Vanilla** (`run.py --vanilla` lab launch, `analysis/d17bf10/vanilla_check.py`):
  `Profile: Vanilla`, no native-pose line, 0 native calls and 0 declines.

## 6. Developer switches

| Switch | Effect |
| --- | --- |
| `DNTTK_NATIVE_POSE=0` | off (the compiled body) |
| `DNTTK_NATIVE_POSE=orig` | the original, run through the native entry (timing A/B) |
| `DNTTK_NATIVE_POSE_CHECK=N` | compare every Nth call (section 2); stderr summary every 2,000 checks and at exit |
| `DNTTK_NATIVE_POSE_FAULT=1` | the check's negative control |
| `DNTTK_NATIVE_POSE_CYC=B,J,A` | cycle charge |
| `DNTTK_NATIVE_POSE_GTE=ref` | framework GTE functions instead of the fast path |
| `DNTTK_NATIVE_POSE_AIMS=guest` | the aim helpers as guest calls |
| `DNTTK_NATIVE_POSE_TIME=1` | host time per call |

## 7. Not established

- Picture equality frame for frame (section 5).
- Laptop and citadel figures (LTO+PGO): all figures here are the desktop dev
  build.
- Other levels and enemy types beyond the lab's 57, 95, 204 and 623 mix. The
  check covers any actor that reaches the pose, so a playtest with the check on
  would extend this.
- Observability: the pose's inner calls no longer pass the dispatcher, so the
  call ring (`fntrace_record`) and the debug entry log see the pose call only,
  not its callees.

## 8. Moved to D17BF12

The actor hit test (proposal 3: `0x80076984` -> `0x80076330` -> `0x80075f0c` ->
`0x80074b18` under the round segment query) is not ported.

- Its skeleton poses already run natively, since the hit test reaches
  `0x80098204` through `0x80074b18`.
- What remains is the test's own code: note 580 put the whole hit-test group
  at 0.29-1.26 ms per enemy per update, of which the poses were 0.08-0.45.
- The same native table and check pattern apply. A damage-trace A/B
  (`DNTTK_AIM_TRACE`) is its extra validation.

## 9. Lab

- `recomp/analysis/d17bf7/prof.py` (local), with:
  - `NOPROF=1 KS="0 5 13" SECS=20 EXTRA='{"DNTTK_NATIVE_POSE":"0"}'` for the
    cost A/B;
  - `EXTRA='{"DNTTK_NATIVE_POSE_CHECK":"2"}'` for the check.

  Logs are in `recomp/analysis/d10g-latency/runs/d17bf7-<TAG>/run.log`.
- `recomp/analysis/d17bf10/` (local): `pictures.py`, `vanilla_check.py`.
