# D17BF7 - what makes a fighting enemy expensive: research report

Status: Done (report accepted and closed out 2026-11-29: "lock it in and close
it out"). Proposals 1, 2-3 with 8, and 4 are filed as D17BF9, D17BF10 and
D17BF11.
No game code, title code or player setting changed. One developer-only
framework addition: the profiler's `PSX_PROF_GUEST=1` (section 2), inert unless
set. Lab scripts: `recomp/analysis/d17bf7/` (local): `prof.py`, `ana.py`,
`gstack.py`, `groups.py`, `tree.py`, `hooks.py`, `other.py`, `count.py`,
`mdis.py`.

Filed from [note 578](578-d17bf5-enemy-pool-report.md) section 7, option B:
profile 15 fighting enemies by guest routine, split the cost, and propose
exact-validated native rebuilds and emulation-thread cuts with expected gains.

## 1. Summary

- **An enemy fighting near Duke costs 4.8-8.3 ms of emulation-thread time per
  game update** on the desktop (dev build, CPU SPEED 150%, 180 Hz). The range is
  how much the crowd is firing: 4.8 in a run with light fire, 8.3 with heavy
  fire. D17BF5 measured 4-5.
- **The enemy's own AI decisions are cheap.** The cost is made of:
  - skeleton poses: about 1.1-2.3 ms;
  - the dispatch of the game's many tiny maths calls;
  - drawing: about 1 ms;
  - its gunfire's hit tests: 0.3-1.3 ms;
  - our own 180 Hz joint blending and hooks on the emulation thread: about
    0.9-1.4 ms.
- **The emulation thread at 13 fighting enemies:** guest code 33%, dispatch
  (calls and returns through the scheduler) 30%, title hooks 19%, devices
  18%.
- **The biggest single waste is one 48-instruction routine.** The game patches
  two `add` instructions to `addu` at `0x800b3dbc`/`0x800b3dc0` inside the
  vector normalise core `0x800b3d9c` ([note 83](83-opening-responsiveness.md)).
  - The EXE's compiled body is rejected for that reason, and every call runs a
    separately compiled overlay variant through the overlay loader.
  - That path is 6% of the thread with no enemies and 9-10% in a crowd (0.5-0.9
    ms per update per enemy).
  - The generated code never traps on overflow, so the EXE's own compiled body
    already computes exactly what the patched code does.
- **The recommended path:**
  1. accept the EXE body for the game's own patch (framework, small);
  2. a native exact skeleton pose `0x80098204` with its per-joint helpers
     (title, the D23N2 pattern);
  3. a native exact actor hit test;
  4. a cheaper 180 Hz joint blend.

  Estimated together: 31-41% of an enemy's cost, so about 1.5x as many fighting
  enemies at the same update rate; about 2x with a native live object pass and
  device work moved off the thread. Not hundreds: that remains D17BF8's horde
  tier.
- **Below about 9 fighters at CPU SPEED 150% the emulated CPU, not the host, is
  the limit** ([note 578](578-d17bf5-enemy-pool-report.md) section 4). Host
  savings pay off there only together with a higher CPU SPEED, or if the native
  replacements charge fewer emulated cycles than the original. That is a
  Modernized-extended timing choice for the user (section 6.8).

## 2. Method

Lab: the D17BF5 `cost.py` setup.

- **Run:** level 9 by a fresh `goto`, god mode. The debug spawner moves the
  level's placed enemies in front of Duke, who stands still in third person.
- **Platform:** offscreen SDL on the desktop's GPU, 180 Hz, CPU SPEED 150%,
  private profile and card copies. The player's files were hash-checked
  unchanged after every run.
- **Build:** dev (`-O3`, not LTO+PGO), so the generated functions keep their
  own symbols.
- **Windows:** 20-30 s each after the spawns settle, cut by the field counter.
  The debug `frame` reply is taken at each window's start and end;
  `PSX_PROF_FRAMES=1` tags every sample with it.
- **Near Duke:** enemies within 6,000 units at the window's end. Run d: 0, 2,
  5, 9, 13. Runs a and c: 13 in the crowd window.

**Host attribution (`ana.py`).** The runtime's stack sampler
(`PSX_PROF_STACKS`, 1 ms of thread CPU per sample) is symbolized with inline
chains (`addr2line -i`). Generated functions are host functions
(`func_XXXXXXXX`), so the innermost one is the guest routine running. Each
sample goes to the innermost recognised owner:

- device work nested under the guest's cycle flush (vblank, present, audio,
  CD), which runs inside whatever guest function was executing;
- title hooks;
- the dispatcher;
- runtime helpers the generated code calls per access (charged to that guest
  function);
- or the guest function itself.

Thread CPU comes from `/proc` (a full core in the crowd), not from sample
counts, which undercount at a full core.

**Guest callers (`gstack.py`, new `PSX_PROF_GUEST=1`).**

- Generated calls are continuation-passing (`cpu->pc = 0x...; return; /* CPS
  jal */`; 8,452 such calls against 912 direct calls in the EXE). Each guest
  call and return goes back to the scheduler, and the host stack holds only the
  innermost guest function.
- The profiler addition therefore keeps the guest `$ra`, `$sp` and 256 words
  above `$sp` with each sample (`host_profiler.c`, developer-only).
- The analyser unwinds exactly. It reads each function's prologue (`addiu
  sp,sp,-N`, `sw ra,K(sp)`) from a RAM image taken after the last window,
  follows the saved `$ra` frame by frame, and accepts a return address only
  when the instruction 8 bytes before it is `jal`/`jalr`.
- A dispatch sample is charged to the calling function (`$ra` points into it;
  its frame is live).
- Limits:
  - chains stop at frameless helpers that keep `$ra` in a register (the
    libgte-style routines use `move $a3,$ra`);
  - chains stop where the 1 KB stack copy ends;
  - truncated chains are grouped by their innermost recognisable functions
    (section 4).

A heuristic walk (any return-address-looking word) overcounted outer functions
from stale words, and was not used for any figure below.

Not measured: emulated cycles per routine (no per-function cycle counter
exists). Host time per generated function tracks its instruction count, but the
emulated budget was not split. Exact call counts: the debug `fn_filter` entry
ring stayed empty on this path, even with `PSX_FORENSICS=1`.

## 3. Where the emulation thread's time goes

Run d (profiler on; the profiler costs a little, so updates are slightly lower
than D17BF5's unprofiled table):

| Near Duke | Updates a second | Thread | ms per update | Guest | Dispatch | Title hooks | Devices |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | 29.9 | 50% | 16.7 | 5.1 | 4.4 | 3.4 | 3.8 |
| 2 | 20.6 | 73% | 35.4 | 11.4 | 10.2 | 6.5 | 7.2 |
| 5 | 17.3 | 83% | 48.0 | 15.9 | 13.6 | 8.7 | 9.7 |
| 9 | 14.4 | 97% | 67.4 | 21.9 | 20.0 | 12.0 | 13.2 |
| 13 | 12.7 | 100% | 78.7 | 25.6 | 23.8 | 14.8 | 14.3 |

At 13 near, the other runs: run a 11.2 updates a second (89.3 ms per update),
run c, heavy fire, 9.2 (108.7).

The per-enemy cost grows about linearly: 4.8 ms per update per added enemy in
run d, 5.4 in run a, 8.3 in run c. The actor query under gunfire also grew
linearly over the ladder (0.37, 0.20, 0.19, 0.17 ms per update per enemy at 2,
5, 9 and 13), not with the square of the crowd.

Per added enemy, ms per update (runs d and c):

| Bucket | Light fire | Heavy fire | Largest parts |
| --- | --- | --- | --- |
| Guest code | 1.58 | 2.75 | generated code itself; RAM stores (`psx_write_word_raw` 0.23-0.42); the fast-timing edge and observer (0.2-0.28) |
| Dispatch | 1.49 | 2.68 | overlay variant of `0x800b3d9c` (0.34-0.69); scheduler and lookup (`psx_dispatch_impl`, `psx_dispatch_game_compiled`, `psx_game_find_entry`, text checks; 0.8-1.2); `fntrace_record` (0.17-0.27) |
| Title hooks | 0.88 | 1.39 | 180 Hz joint blending in `frame_replay.cpp` (0.31-0.51); hook lookup `psx_mod_function_entry` (0.11-0.22); near clip `object` (0.16-0.21) |
| Devices | 0.80 | 1.49 | a per-second cost spread over fewer updates (below) |

Devices are a cost per second at 180 Hz, not per enemy: about 115 ms a second
with no enemies and 180-190 in a crowd. The largest parts in a crowd:

| Device work | ms a second |
| --- | --- |
| `frame_pacer_wait` (its final spin) | about 55 |
| `spu_render` (audio mix) | 40 |
| `psx_advance_cycles` | 25 |
| CD | 10 |

Correction to note 578: its "fast-timing edge path 15%" counted every sample
with `ttk_ft_edge_slow` on the stack. That edge services the devices, so the 15%
was mostly vblank, present and audio work nested under it. The edge itself is
under 0.3% of the thread.

## 4. Guest routines

Call tree in the heavy-fire crowd (run c, 13 near, ms per update, exact unwind;
`tree.py`):

```
main loop 0x8001b614 > 0x8001bb84 > frame driver 0x8002666c > object update 0x80025ac8
  enemy controller 0x80065040 (class 6)                 about 12 in all (inclusive table)
    animation runner 0x8005a210 > blend 0x80059004
    weapon fire 0x800a87cc > 0x800a5aa8 > 0x800a5958
      round segment query 0x8006d980                    about 9
        > 0x8006d328 > actor query 0x80076984 > actor test 0x80076330
          > model-box test 0x80075f0c
            > 0x80074b18 > skeleton pose 0x80098204     7.3 in all
            > ApplyMatrixLV 0x800b444c
      world line test 0x80060980
    movement/collision 0x80077c00 > 0x80076f30 > 0x80076e80 > 0x80076d38
  camera update 0x8003ade4
object draw 0x8002e6d0 > object pass 0x800374cc
  actor renderer 0x80032e78 > skeleton pose 0x80098204
  joint loop 0x80033160 > vertex renderer 0x80010000, transform 0x800292a0
```

`0x80098204` has exactly two callers: the actor renderer `0x80032e78` (drawing)
and the model-box test `0x80075f0c` (hit tests). For each joint it calls a
rotation builder through a function pointer (`0x8002a564`-`0x8002b4d8`; no
`jal` callers). The builder then calls:

- the matrix normalise `0x800b3e5c`, three CPS calls into `0x800b3d9c` (the
  patched routine);
- the vector normalise `0x800b3d3c`, which wraps `0x800b3d9c`;
- the compose `0x800b42ec` ([note 477](477-d23n2b-whole-later-job.md)).

A joint is therefore a cascade of tiny CPS calls, each paying a dispatch, and
for `0x800b3d9c` the overlay path as well.

Per added enemy, ms per update, guest code plus the dispatch its calls cause
(`groups.py`; each sample goes to the first group on its chain):

| Group | Light fire (run d) | Heavy fire (run c) | Of which dispatch |
| --- | --- | --- | --- |
| Pose maths whose caller the unwind lost (per-joint helpers, normalise, compose) | 0.83 | 1.54 | 0.60-1.14 |
| Drawing (object pass, joint loop, vertex renderer, actor renderer, sprites) | 0.94 | 1.11 | 0.17-0.18 |
| Gunfire hit tests (`0x8006d980` and below) | 0.29 | 1.26 | 0.10-0.45 |
| - of which skeleton poses inside them | 0.08 | 0.45 | |
| Animation (`0x8005a210`, `0x80059004`, `0x80058ee0`) | 0.15 | 0.24 | 0.03-0.05 |
| Movement and collision (`0x80077c00` chain) | 0.16 | 0.23 | 0.07-0.09 |
| Enemy controller, rest | 0.13 | 0.18 | 0.05-0.06 |
| Skeleton pose, other callers | 0.08 | 0.16 | |
| Camera, view composition, VSync wait, other line tests | 0.13 | 0.18 | |
| Other guest code | 0.87 | 1.21 | 0.26-0.32 |

The pose maths whose caller was lost belongs to the two pose callers (drawing
and hit tests); the unwind cannot split it. All skeleton-pose work together is
about 1.1 ms per update per enemy with light fire and 2.3 with heavy fire.

## 5. The emulation thread's own overhead

- **Calls (dispatch, 30%).** Every guest call and return goes through
  `psx_dispatch_impl` -> `dirty_ram_dispatch` -> `psx_dispatch_game_compiled`
  (entry lookup, the cached code-identity check), with `fntrace_record` and
  interrupt polling before each call.
  - D23G ([note 354](354-d23g-dispatch-fast-path.md)) cut a call to about 148
    ns. What is left is in the emitter: direct host calls for static callees
    would move the codegen hash and need the savestate allowlist review that
    note 354 describes.
  - Most fighting-enemy calls are small maths leaves, where the call costs
    about as much as the work.
- **The patched normalise (`0x800b3d9c`).**
  - The game rewrites two words at start-up ([note 83](83-opening-responsiveness.md)).
    The dispatcher correctly refuses the EXE's compiled body for the live
    bytes, and the overlay loader runs the cached variant
    `000B3D9C_5B2AAC32.so` (the only overlay library mapped in play).
  - Every call pays candidate matching, the library call and
    `overlay_flush_leave`. That path is 5.8% of the thread with no enemies and
    8.9-10.3% with 13 (0.46-0.93 ms per update per enemy).
  - Both bodies are plain wrapping additions: there are no overflow traps
    anywhere in the generated game code or the variant. They differ only in the
    instruction word handed to the PGXP precision hook.
- **Title hooks (19%).**
  - The 180 Hz joint blending recomputes quaternions for every joint at every
    present: `blend_rot`, `to_quat`, `from_quat`, `append_xf`,
    `timeline_provider`, 0.25-0.4 ms per update per enemy.
  - The entry-hook lookup `psx_mod_function_entry` runs on every dispatched
    entry.
  - The near clip's `object` pass.

  These are our code: they can be rebuilt freely, as long as the pictures stay
  identical.
- **Devices (18%).** The 180 Hz pacer's final spin (about 5% of a core) and the
  audio mix (4%) run on the emulation thread.
  - Note 465 already shortened the spin to 0.3 ms.
  - The rule that the frame rate never drops still holds: this is about which
    thread pays, not about pacing.

## 6. Proposals (each exact-validated; gains per added fighting enemy per update)

The ranges come from the light-fire and heavy-fire runs. Where proposals
overlap, the overlap is noted.

1. **Accept the EXE's compiled `0x800b3d9c` for the game's own `add` ->
   `addu` patch** (framework, small).
   - What: a code-identity equivalence for exactly these two words, recorded in
     the title's recipe. The bodies are already the same function, because no
     generated `add` traps.
   - Validation:
     - the note 83 same-state native/interpreter comparison (37,748 passed
       there) run against the EXE body;
     - PGXP equivalence for ADD/ADDU;
     - pictures with 0 differing pixels;
     - Vanilla screenshots byte-identical.
   - Gain: 0.4-0.8 ms per enemy (8-10%), plus about 1 ms per update (6% of the
     thread) with no enemies, in every level.
   - Codegen hash unchanged: a runtime table, not the emitter.
2. **Native skeleton pose `0x80098204`** (title; the D23N2 `xf::compute`
   pattern of [note 456](456-d23n2-transform-camera-visibility.md)).
   - What: a host port of the pose with its per-joint rotation builders,
     normalise and compose, entered through an entry hook. It writes exactly
     the same joint matrices and leaves the same GTE state.
   - Validation: a `DNTTK_..._CHECK=1` mode runs both and compares every store
     and the GTE state. Note 477 already replays `0x80098204` exactly; "a later
     job can skip the game's code only when its rebuild is exact".
   - Gain: 0.6-1.3 ms per enemy after proposal 1 (1.1-2.3 before it; most of
     proposal 1's gain lies inside the pose). It helps drawing and hit tests
     alike, and Duke's own pose.
3. **Native actor hit test** (title, after proposal 2).
   - What: `0x80076984` -> `0x80076330` -> `0x80075f0c` -> `0x80074b18` under
     the round segment query `0x8006d980` (D10G's query, [note 387](387-d10g4-shoot-what-you-see.md)),
     the same answers and stores.
   - Optionally, reuse an actor's pose already built in the same update with
     unchanged inputs: repeat rounds from the shotgun or Gatling test the same
     actors.
   - Validation: as proposal 2, plus a damage trace A/B (D10G's
     `DNTTK_AIM_TRACE`).
   - Gain: 0.2-0.7 ms per enemy (heavy fire gains most).
4. **Cheaper 180 Hz joint blending** (title, our code).
   - What: convert each joint's keyframe rotations to quaternions once per game
     update, not at every present, or move the blend to the redraw workers. The
     entry-hook lookup becomes a direct table.
   - Validation: 0 differing pixels against the current path at 180 and 120
     Hz.
   - Gain: 0.3-0.6 ms per enemy.
5. **Native live object pass** (title, larger).
   - What: the live (non-redraw) pass `0x800374cc`, joint loop `0x80033160`,
     vertex renderer `0x80010000`. The D23T short pass
     ([note 458](458-d23t-object-renderer-short-pass.md)) covers the redraw
     workers only.
   - Validation: the D23T checks (stores, GTE states, `PSX_RT_VALIDATE`).
   - Gain: 0.5-0.9 ms per enemy.
6. **Device work off the emulation thread** (framework).
   - What: the audio mix to its own thread; the present pacing wait to the
     render thread.
   - Gain: 5-9% of a core, per second rather than per enemy.
   - Risk: audio timing and FMV sync (note 415); real-display checks at 180 Hz.
7. **Direct calls for static leaf callees and an opt-out `fntrace_record`**
   (emitter).
   - Game-wide, perhaps a third of dispatch.
   - Needs an emitter change, a codegen hash move and a savestate allowlist
     (note 354). `fntrace_record` is 3.4% of the thread, but the framework rule
     keeps observability rings on (note 507), so that part is the user's call.
   - Report first, after proposals 1-4.
8. **Emulated cycles (a choice, not a rebuild).** By default, native
   replacements charge the original routine's cycles, so emulated timing is
   unchanged and Vanilla is untouched. Below about 9 fighters at CPU SPEED 150%
   the emulated CPU is the limit, so host savings show up there only with a
   higher CPU SPEED. Alternatively, in Modernized extended, the replacements
   could charge less (a targeted overclock).

Recommended order: 1, then 2, then 3 and 4, measured after each. Then 5, 6 or 7
by need. Proposals 1-4 together: about 1.5 of 4.8 ms per enemy with light fire
(31%) and 3.4 of 8.3 with heavy fire (41%).

## 7. Sizing D17BF8's near tier

Budget at 20 game updates a second: 1000 ms minus about 185 ms of devices, over
20 updates, is about 40 ms per update. The game's own update is about 13 ms
with no enemies.

| | Fighters near Duke at 20 updates a second | At 15 updates a second |
| --- | --- | --- |
| Today, measured at CPU SPEED 150% | 2-5 | 8-9 |
| Today, host limit (CPU SPEED high enough) | 6 with light fire, 3 heavy | 9 light, 5 heavy |
| After proposals 1-4 (estimate) | 8-9 light, 5-6 heavy | 12-13 light, 8-9 heavy |
| With proposals 5 and 6 as well (estimate) | 10-12 light, 7-8 heavy | 15-17 light, 11 heavy |

The estimates assume the emulated CPU is not the limit, which means a higher
CPU SPEED or the proposal 8 choice. A horde of dozens still needs D17BF8's
lighter tiers.

## 8. Not established

- Emulated cycles per routine. Exact call counts per update (the debug entry
  ring stayed empty).
- The callers of the pose maths whose chain stopped at a helper that keeps
  `$ra` in a register.
- Laptop and citadel figures (LTO+PGO builds); all figures here are the
  desktop's dev build. Other levels and enemy types beyond the lab's 57, 95,
  204 and 623 mix.
- Whether the PGXP hook treats the ADD and ADDU words identically (a check for
  proposal 1).

## 9. Files

- `recomp/psxrecomp/runtime/src/host_profiler.c`: `PSX_PROF_GUEST=1` (guest
  `$ra`, `$sp` and 256 stack words per `PSX_PROF_STACKS` sample). Exported into
  `recomp/patches/time-to-kill-accepted-source.patch`.
- `recomp/analysis/d17bf7/` (local):
  - `prof.py`: lab run; `KS`, `SECS`, `EXTRA` and `TAG` environment settings;
    writes `out/TAG/`.
  - `ana.py`: host buckets.
  - `gstack.py`: exact guest unwind, inclusive table and dispatch charging.
  - `groups.py`: subsystem split.
  - `tree.py`: call tree.
  - `hooks.py`: title hooks.
  - `other.py`: truncated chains.
  - `count.py`: the entry counter attempt.
  - `mdis.py`: MIPS disassembly of a RAM image.
