# D23AU - Visual performance struggle points (survey)

2026-12-11. Status: Done (user-accepted 2026-12-11). Job:
[D23AU](../jobs/campaign-performance.md#d23au---search-and-destroy-visual-performance-struggle-points).
Follows D23AS and D23AT (notes [633](633-d23as-explosion-frame-drops.md),
[634](634-d23at-burning-baskets.md)). Report only: no gameplay or
presentation change. A private artifact holds the charts and screenshots.

## Method

- **Profiler (new developer switch).** `PSX_FNTRACE_S3_CYCLE=1` makes the
  fntrace ring's `s3` field hold the low 32 bits of the guest cycle count
  (framework, `runtime/src/fntrace.c`, exported patch). With the ring armed
  for every call (`fntrace_arm 0xFFFFFFFF`), a dump gives every guest call
  with its cycle stamp; a call ends at the dispatch of its return address.
  About 7k calls a field, so the 4M ring holds about 500 fields.
- Lab (`recomp/analysis/d23au/`, local): `lab.py` (boot, travel, record,
  call matcher), `summ.py`, `top.py`, `ptree.py`, `pathto.py`, `levels.py`,
  `fight.py`, `sweep.sh`, `cadence2.py`, `gdasm.py` (disassembly from the
  owned EXE, read only), `callers.py`.
- Matcher rules learned the hard way: leaf routines such as the list step
  `0x8001ca4c` return without a dispatch (they are closed when a later call's
  return address shows their caller further up); a dispatch whose target is
  its own return address, or a jump inside a function, is not a call; the
  native entries record a call twice (both end at the same return).
- **Free spans:** inside a `psx_cycles_free` span the cycle counter still
  runs and is rewound at the span's end, so callees of the D23AS/D23AT
  entries look billed. Their subtrees are excluded; the entries themselves
  read 0, as they should.
- **Budget:** every update is 1.118M billed cycles (`0x8002666c` inclusive);
  the VSync wait `0x800aee6c` inside it is the headroom.
- **Stepping:** 30 consecutive presents at 180 Hz with the camera still
  (`present_shot` with `count` and a `.raw` path; PNG bursts stall the game
  and repeat one image). Pairs where most of the screen changes are update
  boundaries; a block that changes only there steps, one that changes in
  between is blended.
- Runs: private offscreen games on the desktop at 180 Hz with a copy of the
  player's profile, god mode and `dnstuff`; every campaign level (rest at the
  start, then a fight with two spawned enemy types and the gatling gun), and
  HOG HEAVEN's spot (`goto -27846 524 -56092`) with each weapon.

## Results (MEASURED, billed cycles an update)

No run produced a slow update (field delta above 10). The busiest were the
flamethrower at HOG HEAVEN (898k, 80%) and the FAMILY JEWELS fight (856k).

| Level | Rest: busy / composition | Fight: busy / composition |
|---|---|---|
| TIME TO KILL | 461k / 154k | 437k / 125k |
| DUKE HILL | 662k / 251k | 785k / 272k |
| MINER 69ER | 633k / 241k | 761k / 272k |
| GOLD AND GUNS | 260k / 80k | 476k / 132k |
| OBEY OR DIE | 348k / 168k | 677k / 161k |
| FAMILY JEWELS | 806k / 490k | 856k / 476k |
| RESISTANCE IS FEUDAL | 390k / 153k | 461k / 137k |
| HOLY TERROR | 330k / 98k | 536k / 180k |
| PIG FACTORY | 568k / 349k | 584k / 290k |
| HOG HEAVEN | 522k / 75k | 730k / 132k |
| LET THE GAMES BEGIN | 339k / 231k | 583k / 295k |
| BLOOD BATHS | 351k / 126k | 405k / 103k |

### Cosmetic or presentation work still billed

1. **The live view composition** `0x80026164`: rooms (`0x80031d10`,
   `0x800348d8`), props and actors (`0x80032e78`, object renderer
   `0x80010000`), the water builder `0x8002ef90` (FAMILY JEWELS: 168k) and
   the portal walk `0x8006276c`. 75k-530k an update, 7-47% of the frame;
   about 20-40k per visible enemy. Polymorph draws the picture on the host,
   but the original pipeline still runs on the emulated clock. Gameplay
   inside it: the flamethrower's draw `0x8003cca4` calls the radius damage
   `0x800a9ee0` (type 5) at `0x8003d1ac` for each flame, and the actor draw
   `0x80032da4` writes the actor's aim center (+0xec..+0xf4).
2. **Spent casings**: creator site `0x800727f8` in `0x800726b8` (weapon table
   `0x800c4590`), particles `0x0501070x` (kind 5, bounce with collision; note
   417 names them). 26k-68k an update while firing and for seconds after.
   Already blended at 180 Hz (D23AS blends every particle).
3. **Camera update** `0x8003ade4` (four-ray solve `0x8003aa48`, follow easing),
   first person included: 17k-55k every update.
4. **Enemy rocket smoke trails**: creator site `0x80070550` in `0x800704a4`
   (from the rocket mover `0x80070568`), flags `0x0400330c`; 452 made in a
   PIG FACTORY tank fight.

Particle creator sites seen in all runs (`DNTTK_DEBRIS_CENSUS=1`): the six
D23AS sites, `0x800727f8`, `0x80070550`, `0x80081638` and `0x8006e160` (one
or two each). The other billed sites did not fire.

### Stepping in the redraws

- **Sprite projectiles** step: the flamethrower's stream, HOG HEAVEN's wall
  jets, fireballs and blasts. D08A58 keys model rounds by their pool record;
  camera-facing sprites (type flag `0x200`) and streaks (`0x1000`) keep the
  old path (`frame_replay.cpp`).
- Smoke and debris particles blend (D23AS).
- Flipbook sprites (torches, explosion fireballs) and light flicker change
  once per update: inherent in the art; nothing proposed.

### Gameplay (stays billed; recorded)

- **HOG HEAVEN wall flame jets** (the first lead): projectile kind 14 (flames,
  range 3072) owned by the jet objects `0x801d4xxx`, 4-18 alive. Each runs
  the handler `0x8006f7a4` (move `0x8006ed5c`, sweep `0x8006dd2c`, actor tests
  `0x800a9ee0` -> `0x800a9d98`): about 23k each, 130k-330k an update. They
  burn Duke.
- **Flamethrower:** +390k an update (its flames' sweeps and the damage inside
  the draw).
- **Level code** (overlays above `0x800c0000`): MINER 69ER `0x800cb4e0` ->
  `0x80080c20` 105k-150k; OBEY OR DIE 28k at rest and 176k-229k in combat
  (projectile kind 29). Not yet classified.
- D17BF2's stretched rounds live longer in the pool (minor).
- The projectile pool tick is `0x8006cefc` over `0x800da978` (96 x 0x60,
  kind +0x30, handlers via `0x800c4bc0` byte +9 and `0x800c3af8`).

## Proposed follow-ups (for the user's selection)

1. The live composition off the clock, after a write audit, with billed
   carve-outs (the flamethrower damage; whatever the audit shows gameplay
   reads). Possibly the camera update with it.
2. Casings and rocket smoke as cosmetic creator sites.
3. Sprite rounds blended at 180 Hz.
4. Level code classification (report only).

All four were filed on 2026-12-11 as D23AV (casings and rocket smoke), D23AW
(composition and camera), D23AX (sprite projectiles at 180 Hz) and D23AY
(level code report), with D23AZ as the closing review and V2 cut.

## Limits

Desktop only; the field laptop's margin is not measured. Fights were short
spawned scenes. Stepping was filmed at one spot per weapon.
