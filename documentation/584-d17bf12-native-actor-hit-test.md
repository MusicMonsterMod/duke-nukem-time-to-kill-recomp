# 584 - D17BF12: the native actor hit test

Job [D17BF12](../jobs/graphics.md#d17bf12---native-actor-hit-test), proposal 3
of [note 580](580-d17bf7-fighting-enemy-cost.md), on the D17BF10 native table
and check pattern ([note 582](582-d17bf10-native-skeleton-pose.md)).
Modernized only; Vanilla never registers it.

Status: Done (user-accepted 2026-11-29: "nothing at all seems off. enemies
respond absolutely fine"; "lock it in and close it out"). The cycle charge
stays the original's: the user tried charging nothing and felt no difference.
The port is tracked title code (section 1, `AGENTS.md`).

## 1. What changed

Title only (`recomp/src/ttk/native_hit.inc`, new, included by
`native_pose.cpp`; activated from `frame_replay.cpp` after the native pose).
No framework edit, no generated file changed (codegen hash `0xebce51ea`).

The native body is registered at the actor hit test `0x80076330`, so it serves
every caller: the gunfire actor query `0x80076984` (ra `0x80076a70`), the
movement segment query (ra `0x800775f0`) and the E use finder. Ported routines:

| Routine | What it does |
| --- | --- |
| `0x80076330` | the hit test: pre-test, then one of the three actor tests |
| `0x800755ac` | bounding-box pre-test (the actor's box about its `+0x5a` radius) |
| `0x80075f0c` | model-box test: the skeleton pose, then each joint's boxes |
| `0x80075840` | box-list test (actors with a `+0x44` list) |
| `0x80075bfc` | plain box test |
| `0x80074b18` | box clipper (outcodes, faces, a 22-entry jump table at `0x80016c38`) |
| `0x8007492c`, `0x800749d0`, `0x80074a74` | the face tests |
| `0x80074778`, `0x800745c4`, `0x8007441c` | their plane intersections (divides) |
| `0x8002afe4` | angles to matrix (on the pose's sine, cosine, normalise) |
| `0x800b4c9c`, `0x80010dc0`, `0x800b4ccc` | GTE rotation and translation loads |
| `0x80010e20` -> `0x800b4478` | ApplyMatrixLV with the current rotation |

- The same rules as the native pose: every general register, HI/LO, every
  store in program order (dead stack frames included), every COP2 transfer and
  command (both MVMVA forms on the pose's fast GTE path; the backing made
  canonical at the first GTE access, so a call that never reaches the GTE leaves
  it untouched). `div` follows the compiled body (MIPS rules for a zero divisor;
  `break` is a no-op).
- The skeleton pose is called directly on the native pose (D17BF10), under its
  own conditions; otherwise it is a guest call.
- Guest calls remain for `0x800987cc` (flag 2, an attached model's pose),
  `0x8001fe80` (the no-boxes report), and a jump-table word outside the table's
  EXE targets (the compiled clipper continues from it). None occurred in the
  runs below.
- The entry hook of `0x80076330` (apartment switch and mirror use queries,
  D23N4b's hit hash) is called at the same point as the compiled body calls it.
- Used only while every ported routine's text (and the native pose's) is
  native-safe, and only on a CPU whose store callbacks are the defaults. A
  sandboxed or recording CPU (D23N4b's `hit_hash`, the redraw check modes)
  keeps the compiled body; counted as `declined on a wrapped CPU` (0 in play).
- How it was written: the lab translator `recomp/analysis/d17bf12/xlate.py`
  (local) decodes the owned EXE, including COP2, and drafts goto-exact C++ on
  the pose's primitives. A frame written by hand goes around it: entry, guards,
  pose bridge, trampoline, fallback, check, charge. Each statement carries its
  guest address; `n+=K` counts each basic block's instructions for the cycle
  charge. `analysis/d17bf12/gen.sh` rebuilds the file from the EXE.

## 2. Exactness

`DNTTK_NATIVE_HIT_CHECK=N` does on every Nth call what the pose's check does:

1. Run the original from the current state (the dispatcher, native declined).
2. Restore everything and run the native.
3. Compare all 2 MB of main RAM, the scratchpad, the enemy pool, the 32
   registers, HI/LO and the 64 GTE registers.
4. Keep the original's result.

Calls with an interrupt inside are skipped.

| Run (every 2nd call) | Compared | Exact | Diverged | Skipped |
| --- | --- | --- | --- | --- |
| level 9, 13 spawned (10-11 near), first build | 26,852 | 26,609 | **0** | 243 |
| level 9, 13 spawned, all three tests native | 29,484 | 29,284 | **0** | 200 |
| level 9, 13 spawned, default charge | 29,172 | 28,940 | **0** | 232 |
| level 8, 8 spawned, native pose off (guest pose) | 11,008 | 10,993 | **0** | 15 |

Paths in the exact checks of the third run: model-box 2,250 (every pose
native), box list 532, plain box 1,916; the rest were pre-test misses.

Negative control (`DNTTK_NATIVE_HIT_FAULT=1`, one output word flipped after the
native): 12,189 of 12,230 checks reported it (the rest skipped), e.g.
`ram 801FFC18 7FFFFFFE vs 7FFFFFFF`.

## 3. Emulated cycles

As in D17BF10 the native charges cycles itself. The check fits the original's
cycles per call (less the native pose's charge and nested guest calls) by least
squares to the instructions executed and the divides:

- default charge: 356 a call + 1.332 an instruction + 30 a divide (fit over
  29,284 exact calls, level 9);
- level 9 with the default: original 1,486 cycles a call, charged 1,494 (+0.5%);
- level 8 (guest pose, other actors): original 1,573, charged 1,440 (-8.5%).

So emulated timing is close to the original's in the crowd lab, and up to
about 8% light in another scene. `DNTTK_NATIVE_HIT_CYC=B,I,D` (I in
milli-cycles) sets the charge; charging less, a targeted overclock, is the
user's open choice, as for the pose.

## 4. Cost (desktop dev build, level 9, 180 Hz, CPU SPEED 150%)

- Host time per call in place, same scene with 13 spawned
  (`DNTTK_NATIVE_HIT_TIME=1`, against `DNTTK_NATIVE_HIT=orig`): **65.0 us
  original, 29.4 us native** (both include the pose; 160,000 calls each).
- Guest-stack profile, 0 -> 10 near (`groups.py`, ms per game update per added
  enemy):

  | | Before (bf12-base2) | After (bf12-on-prof) |
  | --- | --- | --- |
  | Gunfire hit tests, guest code + dispatch | 0.476 | 0.125 |
  | - of which dispatch | 0.209 | 0.054 |
  | `native_hit.inc` itself (hooks bucket) | - | 0.161 |

  Net about 0.19 ms per enemy per update, about 1.9 ms an update with 10
  fighting. That is the low end of note 580's 0.2-0.7.
- Game updates a second, same binary off/on, two interleaved rounds (20 s):
  0 spawned 29.9/29.9 vs 30.0/30.0; 5 spawned 18.9/18.8 vs 19.1/19.0; 13 spawned
  12.5/13.9 vs 13.7/13.6. The 13-enemy windows vary by more than the gain
  (fights differ run to run).

## 5. Damage A/B and Vanilla

- Damage (`analysis/d17bf12/shots_ab.py`): level 9, first person, a pig cop
  spawned in front of Duke, centred pistol shots, native off then on. The first
  shot matches: the same aim check (the spawned actor, check kind 2), the same
  target point, the same damage, 3750 -> 1876. Later shots part because the
  lab's turn-to-aim does not converge in that crowded spot; the shots land on
  different actors, which is not a hit-test difference. The old D10G
  `hitbox.py` sweep no longer aims (all shots reported the world in both
  modes); not used as evidence.
- Vanilla (`analysis/d17bf12/vanilla_check.py`, `run.py --vanilla` lab launch,
  four shots fired): `Profile: Vanilla`, no native lines, 0 native calls and 0
  declines.

## 6. Developer switches

| Switch | Effect |
| --- | --- |
| `DNTTK_NATIVE_HIT=0` | off (the compiled body) |
| `DNTTK_NATIVE_HIT=orig` | the original through the native entry (timing A/B) |
| `DNTTK_NATIVE_HIT_CHECK=N` | compare every Nth call; stderr report every 2,000 checks and at exit |
| `DNTTK_NATIVE_HIT_FAULT=1` | the check's negative control |
| `DNTTK_NATIVE_HIT_CYC=B,I,D` | cycle charge (I in milli-cycles an instruction) |
| `DNTTK_NATIVE_HIT_TIME=1` | host time per call |

## 7. Not established

- Frame-for-frame picture equality (as note 582).
- The fallback paths (`0x800987cc`, `0x8001fe80`, the jump-table fallout)
  were not reached in any run; they are guest calls into the game's own code.
- Laptop and citadel figures (LTO+PGO).
- The charge's scene dependence (section 3).
- Found while reviewing: the native pose (D17BF10) stores through
  `psx_write_word` directly, so a recording or sandboxed CPU (developer redraw
  checks) does not see its stores. In play the CPU's writer is that function, so
  nothing changes there; the hit test declines on such a CPU instead. Whether
  the pose should do the same is open.
- Observability as note 582: the inner calls no longer pass the dispatcher.

## 8. Lab (local)

- `recomp/analysis/d17bf12/`: `xlate.py`, `calls.json`, `gen.sh`, `head.inc`,
  `foot.inc`, `shots_ab.py`, `hitbox_ab.py`, `vanilla_check.py`.
- `recomp/analysis/d17bf7/prof.py` with `EXTRA='{"DNTTK_NATIVE_HIT_CHECK":"2"}'`
  (tags `bf12-check*`, `bf12-fault`, `bf12-check-l8`), `bf12-off*`/`bf12-on*`,
  `bf12-tnative`/`bf12-torig`, `bf12-base2`/`bf12-on-prof` (with
  `PSX_PROF_GUEST=1`).
