# 581 - D17BF9: the patched normalise runs its compiled body

Job [D17BF9](../jobs/graphics.md#d17bf9---patched-normalise-runs-its-compiled-body),
proposal 1 of [note 580](580-d17bf7-fighting-enemy-cost.md). Modernized only;
Vanilla runs exactly as before.

## 1. What changed

At start-up the game rewrites two words of its vector normalise core
`0x800B3D9C` ([note 83](83-opening-responsiveness.md)):

| Address | EXE word | Live word |
|---|---|---|
| `0x800B3DBC` | `0x016C5820` (`add t3,t3,t4`) | `0x016C5821` (`addu`) |
| `0x800B3DC0` | `0x016D1020` (`add v0,t3,t5`) | `0x016D1021` (`addu`) |

The dispatcher used to refuse the compiled EXE body for these live bytes, so
every call went through the overlay loader to the cached variant
`000B3D9C_5B2AAC32.so` (candidate matching, the library call,
`overlay_flush_leave`).

- **Framework** (`memory.c`, exported into the framework patch): a table of
  recorded code-identity equivalences,
  `dirty_ram_text_register_equivalent(phys, image_word, live_word)`.
  - The static-text range check consults it only after its byte compare
    has already failed. A range then passes only when every differing word
    is a registered pair at its own address, with the reference image
    holding the image word and RAM holding the live word.
  - The decision is a pure function of the live bytes and the image. Nothing
    can go stale across restores, render-worker images, or the game writing the
    original word back. Any other word blocks the static body as before.
  - Accepted checks are never cached as page-clean results.
  - Registration may come before the boot image is registered, because title
    plugins activate first; each use then checks the image word.
  - New counter: `text_equivalent_accepts` in `dirty_ram_stats`.
- **Title** (`frame_replay.cpp`, `record_normalise_equivalence()`): records the
  two pairs when the Modernized profile activates. Developer A/B:
  `DNTTK_NORMALISE_EQUIV=0`.
- The codegen hash is unchanged (`0xebce51ea`). The change is a runtime table,
  not the emitter, so no generated file changed.

## 2. Why the EXE body is exact

- **Emitted C.** The lab (`recomp/analysis/d17bf9/emit_diff.py`) compiles the
  192-byte routine through the normal overlay recompiler (CPS), once from the
  EXE bytes and once from the patched bytes. The two 684-line files differ in
  exactly two lines: the word handed to `PGXP_ALU` (`0x016C5820` vs `0x016C5821`,
  `0x016D1020` vs `0x016D1021`).
- **Against the static body.** The static `func_800B3D9C` in the generated
  game code matches the overlay emission of the EXE bytes line for line. The
  only difference is the overlay's entry-PC check, which the static dispatch
  table replaces. Neither emission traps: every generated ADD is a wrapping
  addition.
- **PGXP.** `psx_pgxp_alu` handles funct `0x20` and `0x21` in one case and only
  distinguishes OR and SUB, so the two words are treated identically. This
  answers note 580's open question.
- **Same-state comparison** (the dispatch-segment comparator, `lockstep_func`,
  armed on entry `0xB3D9C` only). The EXE body was run, then the interpreter
  replayed the live ADDU bytes from the same state.
  - Level 9, 8 spawned enemies, 1,800 frames, CPU SPEED 150%, 180 Hz:
    **930,049 segments, 0 divergences**. 674,710 calls took an interrupt
    mid-call and were skipped by design.
  - Negative control, `DNTTK_NORMALISE_EQUIV=0`: 0 segments and 0 accepts. On
    the old path the static body never runs for this entry.
- **The old path** (the overlay loader's same-state differential,
  `PSX_OVERLAY_DIFF_ADDR=0x800B3D9C`, the cached variant): 891 calls, no
  register, HI/LO or memory difference. One `SHDIFF_MULDIV_TS` record, a
  multiply/divide ready timestamp, with a negative interpreter replay clock.
  Note 83 lists overclock compression as outside that diagnostic's replay
  model, and the lab ran at 150%.

## 3. Comparator fixes found on the way

The first comparator runs reported false divergences (rule 15: fix the tool).

1. **Quiet sessions.** `PSX_FORENSICS=0` (every `run.py` session) silences the
   per-block observer the comparator records from. Every segment then counted as
   `skipped_unhandled` and the result read as a clean 0. The `lockstep_func`
   reply now carries `observers_quiet`; labs pass `PSX_FORENSICS=1`.
2. **Copied CPUStates.** Title hooks run guest code on `CPUState` copies
   (sleeping enemies, steroids, push, cheats and others). The function
   comparator took its replay entry state from the global `debug_cpu_ptr`
   instead of the `CPUState` the segment was dispatched with. It now keeps the
   dispatching one.
3. **Host reads in the trace.** `widescreen_active()` reads `0x800C27BC`
   through `psx_mod_read_word` inside the routine, from a hook on its GTE
   commands. Both comparators recorded or replayed that host read as a guest
   load: compiled `0x800C27BC` against interpreted `0x800C8F8C` (the table
   base) and `0x800C910A`.
   - `psx_mod_read_byte/half/word` now run inside
     `ls_suppress_begin/end`.
   - A suppressed read during a replay reads RAM directly instead of
     consuming a trace entry.

   No effect outside an armed comparator (`g_ls_mode` is 0 in play).
4. **Entry filter.** `lockstep_func` takes an optional `"entry"` (a physical
   address, decimal) so `segments_checked` counts one routine.

## 4. Cost (desktop dev build, level 9, 180 Hz, CPU SPEED 150%)

Same binary, A/B with `DNTTK_NORMALISE_EQUIV=0`. Lab: note 580's `prof.py`,
0 then 13 enemies spawned, 20 s windows.

| | Old path | Compiled body |
|---|---|---|
| 0 enemies: emulation thread | 56% of a core | 53% |
| 0 enemies: dispatch | 149.5 ms CPU/s | 119.5 ms CPU/s |
| 13 spawned (10-11 near): game updates a second | 10.9 | 11.5 |
| 13 spawned: dispatch per update | 27.2 ms | 20.7 ms |
| `overlay_flush_leave` (0 / 13) | 22.5 / 65.3 ms CPU/s | none |
| samples in the variant library | 2.36% | 0 |

At 13 enemies the thread is at a full core in both runs, so the gain shows as
updates a second: +5.5%. Note 580 predicted 6% with no enemies and 8-10% in a
crowd. Fights differ between runs, so per-enemy figures carry their usual
spread.

## 5. Pictures and Vanilla

- **Modernized** (state slot 5, 240 settle frames, 60 Hz): an on/off pair with
  **0 differing pixels**.
  - The lab shoots after polling the frame counter, so each picture lands a
    few frames apart in Duke's idle animation.
  - Runs fall into a few discrete moments (27 to 221,000 pixels apart) that do
    not follow the setting: off/off pairs differed as much as on/off ones.
- **Vanilla does not record the pairs** and runs the overlay path exactly as
  before. A `run.py --vanilla` lab launch showed `Profile: Vanilla` and 0
  accepts.
  - Reason: the static and overlay paths reach interrupts differently. The
    static dispatch checks pending interrupts at the routine's entry, like
    every compiled function. The overlay route goes through callback wrappers
    that can defer (call-unit depth, suppression, budget).
  - Vanilla times its updates from the emulated clock, so any shift in
    interrupt delivery can move its animation phases. Byte-identical Vanilla
    pictures can therefore not be promised for the static path.
  - Enabling it there is a separate choice for the user.
- An earlier lab run believed to be Vanilla was in fact Modernized. `run.py`
  treats an edited profile file as a migration. Use `--vanilla` for Vanilla
  labs.

## 6. Not established

- An exact frame-locked picture comparison. The framework has no pause or step
  (ring buffers only), and the per-frame RAM ring keeps small windows.
- Whether the static path's interrupt timing moves Modernized game state at
  all: the 0-pixel pair suggests not at 60 Hz with fast timing.
- Laptop and citadel figures (LTO+PGO). All figures here are the desktop dev
  build.

## 7. Playtest (2026-11-29, Done)

The user played two crowded areas in Modernized with the change on (180 Hz,
CPU SPEED 150%): level 8 from a save state (9 enemies to 1), then the level 5
corridor fight (43 to 28 live).

- A read-only watch of the debug port and host took 226 two-second samples,
  with up to 57 live enemies.
- The game held 30 updates a second throughout, except one sample at 20 as
  the corridor fight opened. The log has no hitch report for it.
- Emulation thread at most 0.61 of a core; host load 1.2-2.8 from the game
  alone.
- User: "felt amazing, i love that corridor sequence"; "i see no issue with
  gameplay on these 2 character heavy areas".

## 8. Files

- `recomp/psxrecomp/runtime/src/memory.c`, `runtime/include/dirty_ram_interp.h`:
  the equivalence table and its range-check use.
- `runtime/src/dirty_ram_interp.c`, `runtime/include/lockstep.h`,
  `runtime/src/debug_server.c`, `runtime/src/mod_runtime.cpp`: comparator
  fixes, `text_equivalent_accepts`.
- `runtime/tests/test_text_equivalent.py` (new, in CI): registration refusals,
  the exact pair only, a byte change inside a recorded word, write-back of the
  original word, differences before and after, registration before the image.
- `recomp/src/ttk/frame_replay.cpp`: `record_normalise_equivalence()`.
- Lab (local, `recomp/analysis/d17bf9/`): `emit_diff.py`, `lockstep.py`,
  `overlay_diff.py`, `pictures.py`, `matrix.py`, `vanilla_check.py`,
  `so_share.py`. Profiles in `recomp/analysis/d17bf7/out/bf9-{on,off}`.
