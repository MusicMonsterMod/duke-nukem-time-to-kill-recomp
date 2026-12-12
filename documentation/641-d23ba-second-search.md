# D23BA - The second search: struggle points after D23AV-D23AZ

2026-12-12. Status: Done (user-accepted 2026-12-12). Job:
[D23BA](../jobs/campaign-performance.md#d23ba---search-and-destroy-the-remaining-struggle-points).
Follows D23AZ (note [640](640-d23az-struggle-points-review.md)), which left
four items open: the D23AW check's drawing difference, the sprite and streak
rounds D23AX could not film, the field laptop and the TV PC, and a fresh
sweep of the scenes the D23AU survey did not cover.

## 1. The D23AW check's drawing difference: the check, not the span

D23AW's exactness check (`DNTTK_VIEW_CHECK=3`) runs every third composition
billed, then again from the same state off the clock, and compares. In PIG
FACTORY fights it found runs of four or five consecutive checks whose drawn
output differed (render context, the packet arena, projected vertices off by
one or two pixels, the view matrix translation by 4-10 units).

Reproduced on the current build (PIG FACTORY: checks 135-138 and 157-160;
FAMILY JEWELS: none in 300). New developer tools in `view_clock.inc`:

- `DNTTK_VIEW_CHECK_TRACE=1`: both runs record every guest load (address,
  width, value, return-address register) through the D23AW audit hook, on
  the emulation thread only (the redraw workers run guest code on their own
  threads and must not mix in); when a check's drawn output differs, the
  report gives, by address, the first read whose value differs between the
  runs.
- `DNTTK_VIEW_CHECK_SAME=1` (control): the second run is billed too.

Findings:

| PIG FACTORY fight, 300 checks | Checks with drawing differences |
|---|---|
| Billed against the span (two runs) | 5 and 9, in runs of four |
| Billed twice (control) | 8, in runs of four |
| Billed twice, geometry and texture precision original | 9, in runs of four |
| Billed twice, third-person view | 8, in runs of four |
| Billed twice, EARTHQUAKES off | 0 |

So the span never caused it. The trace put the first differing value inside
the eye-position routine `0x80039c7c` (the camera rotation it copies), with
no guest RAM read before it differing: a host input. The cause is the D44A
earthquake: the composition-entry hook in `frame_replay.cpp`
(`composition_entry`: `quake_end`, `earthquake_compose`, then `quake_begin`)
runs on every entry of `0x80026164` from the frame routine, so the check's
second run stepped the earthquake countdown to its next tic and shook the
camera by the next offset (21 units, 1.4 degrees). PIG FACTORY's robot
turrets (types 621-623) start 16-tic earthquakes when they blow up: 16
updates are five checks at every third composition, the bursts seen. In play
the composition runs once an update; nothing differs.

**Check fixed** (developer only): `view_check_quake_hold` (frame_replay.cpp)
and `earthquake_hold` (earthquake.inc) save the countdown, the image's offset
and the live quake camera before the first run, put them back before the
second, and put the first run's back after it. With it, two PIG FACTORY runs
(earthquakes on) show no bursts; three isolated checks remain, each only in
packet placement: the RAM arena cursor `0x800d67a8`, the packet pointer
`0x800beb00` and a primitive word `0x800d26a0` (the host packet window
against the game's RAM packet arena, D23AW's known class). No gameplay word
differs. Closed.

## 2. The rounds D23AX did not film

Who fires them (static, from the EXE): an enemy's shot index comes from the
type switch `0x8006cb08` (stored at actor `+0x22b`), Duke's from his
weapon slot through `0x8003dec0` (slots 5, 7, 8, 9 with the per-weapon flag
8 at `+0x2c4` take the alternate rounds); the index picks the round kind from
the shot table `0x800c4590` (44 bytes, kind at `+0xc`). Kind 20 (sprite):
enemy types 50 (MINER 69ER) and 1057; kind 35 (streak): type 62 (MOLOCH);
kind 27 (streak): Duke's slot 7 with the flag (HOG HEAVEN's alternate ammo).

New developer count (`DNTTK_ROUND_COUNT=1`, `frame_replay.cpp`): each redraw
worker reports, by kind, the rounds it placed at an in-between position and
at the update's own.

| Scene | Kind | Redraws in between | At the update |
|---|---|---|---|
| MINER 69ER start | 20 sprite | 1595 | 5 |
| Challenge stage 3, type 1057 spawned | 20 sprite | 4192 | 32 |
| MOLOCH, type 62 spawned, a fight | 35 streak | 2231 | 73 |
| HOG HEAVEN, alternate ammo | 27 streak | 0 | 0 (never placed) |

**Found: fast rounds never blended.** Every blend (poses, joints, particles,
rounds, model-round transforms) keeps a part at its update position when it
moves more than 1536 units in one update: a guard against teleports,
respawns and reused records. Kind 27 moves 1999-2002 units every update
(measured, 226 of 226 steps past the gate), so its streaks stepped at 30 a
second in a 180 Hz picture. From the EXE's round table (speed at `+4` times
10 matches the measured steps), the drawn kinds faster than the gate are
kind 27 (streak, 2000) and kind 18 (model round, 2500); the other fast kinds
(0, 1, 2, 6, 7, 9, 25, 29, 32, 34, 36: bullets and shot) have no model
(`+6` = 0) and are never drawn.

**Fix** (`frame_replay.cpp`, Modernized redraws): a projectile pool round is
known by its record and its allocator generation (D23AX) in both updates, so
reuse cannot pass for motion. Rounds blend up to `round_gate` (8192 units);
everything else keeps the 1536 `step_gate`. Model-round transforms now carry
the round's generation in the transform record's spare field; a different
generation in the same record never blends. `DNTTK_ROUND_BLEND=0` keeps the
old path (no generations, the 1536 gate) for A/B.

| HOG HEAVEN, alternate ammo | Kind 27 redraws in between | At the update |
|---|---|---|
| Before | 0 | 0 (skipped by the gate) |
| After | 3932 | 68 (98% in between) |

180 Hz burst (still camera, 30 presents), pixels changing in the upper
screen between consecutive presents: before, 0 in every in-between pair
(the streaks hold, then jump at the update); after, 100-500 in every
in-between pair. Matched shots: `research/before-after/D23BA/` (local).
Rockets (kind 8, under the gate) blend as before through the new generation
path (256 transforms counted, none past the old gate). Kind 18 was not
reached (its slot is not selectable by the number keys in the probes); it
takes the same model-round path.

## 3. The field laptop and the TV PC

Not measured: the user chose to keep this pass on the desktop. The emulated
budget is machine-independent (billed cycles); host time on the field laptop
is left to the release playtest.

## 4. Fresh sweep: bosses, challenge stages, hidden levels

The D23AU survey (`fight.py`: rest, a spawned fight, the aftermath, bursts)
in the scenes D23AU and D23AZ did not cover, desktop, 180 Hz. Billed cycles
an update (budget 1.118M):

| Level | Rest busy / composition | Fight | Aftermath |
|---|---|---|---|
| THE REAPER (27) | 263k / 23k | 248k / 19k | 279k / 24k |
| WING'ED DEATH (28) | 134k / 23k | 172k / 18k | 162k / 22k |
| MOLOCH (29) | 289k / 21k | 510k / 19k | 387k / 23k |
| Challenge 1 (21) | 425k / 25k | 492k / 22k | 487k / 27k |
| Challenge 2 (22) | 526k / 25k | 538k / 20k | 639k / 23k |
| Challenge 3 (23) | 391k / 23k | 486k / 22k | 280k / 26k |
| Challenge 4 (24) | 407k / 24k | 577k / 24k | 642k / 30k |
| Challenge 5 (25) | 172k / 30k | 134k / 18k | 159k / 22k |
| Challenge 6 (26) | 194k / 24k | 298k / 18k | 184k / 23k |
| TRUE GRIT (hidden, 4) | 144k / 21k | 233k / 20k | 179k / 26k |
| MODERN 4 (hidden, 13) | 335k / 24k | 327k / 19k | 361k / 32k |

No slow update anywhere. The busiest, challenge stages 2 and 4 after a
spawned fight (639k-642k, 57%), are the actor update `0x80065040`
(476k-480k): enemy movement and collision `0x8005a210`, animation and pose
`0x80077c00`, sight `0x800a87cc`/`0x800a5aa8`. Gameplay, as classified in
D23AU and D17BF; nothing cosmetic is billed in these scenes. Stepping in
the redraws: the fast-round gate above; nothing else found.

## Developer switches (new)

- `DNTTK_VIEW_CHECK_TRACE=1` (with `DNTTK_VIEW_CHECK`): the load trace.
- `DNTTK_VIEW_CHECK_SAME=1` (with `DNTTK_VIEW_CHECK`): billed twice.
- `DNTTK_ROUND_COUNT=1`: round blend counts by kind (workers) and
  model-round transforms blended past the old gate (main process).

Lab: `recomp/analysis/d23ba/` (local): `chk.sh`, `sweep.sh`, `summ.py`,
`probe.py`, `count.py`, `alt.py`, `speed.py`, `altburst.py`, `film.sh`; the
D23AU lab gained `CTRL="key=value ..."` profile overrides.

## Limits

Desktop only. Kind 18 not filmed. The user's playtest at 180 Hz is the
visual check (alternate ammo streaks, enemy fireballs and energy blasts).
