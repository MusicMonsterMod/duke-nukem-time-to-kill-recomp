# 585 - D17BF8: horde tier design report

Job [D17BF8](../jobs/graphics.md#d17bf8---horde-tier-near-medium-far-enemies),
[note 578](578-d17bf5-enemy-pool-report.md) option C. Design report first: tier
rules, handover, what the medium tier keeps of TTK's behaviour, placement
format, draw budget. New maps are out of scope.

Status: report written 2026-11-30; UZDoom study and the recommended rundown added the same day (sections 10 and 11). Waiting for the user's choices (section 9, recommendations in section 11).
No game code, title code, framework or player setting changed. Lab scripts
(local): `recomp/analysis/d17bf8/cost.py` (the D17BF5 cost lab, its near count
fixed for the Expansion 1 pool and a real look-away turn) and `prof.py` (the
D17BF7 profile lab with a dormant window). Labels: **[V]** verified from
disassembly of the owned EXE and level overlays or from a run, **[I]**
inferred, **[E]** estimate.

## 1. Summary

- **After D17BF9-BF12 a fighting enemy costs about 3.6 ms of emulation-thread
  time per game update, and about 1.4 ms of that is drawing it.** A standing
  (dormant) enemy in view costs 1.4 ms; out of view almost nothing **[V]**.
  Hundreds in view cannot go through the game's per-actor draw, whatever runs
  their AI.
- **The game's AI is one data-driven controller for the ground shooters**
  (types 26, 57, 95, 634, 635, 1044: class 6, `0x80065040`). Flyers, alarm
  units, turrets and bosses have handlers in each level's overlay **[V]**. A
  purpose-built medium tier is practical for the class 6 family. The other
  families stay in the near tier or stand.
- **Placements need new rows.** The level's spawner rows are an exact heap
  allocation of the level file's rows plus 6 spare rows that the game itself
  uses for reinforcements. Each row needs its own AI node **[V]**. A horde
  source therefore means a row array and node supply in mod memory, fed from
  a per-level placement file (section 7).
- **Proposed design.**
  - **Near tier:** the game's own AI for a fixed number of enemies, counting
    hurt ones too.
  - **Medium tier:** class 6 enemies run the game's controller at a reduced
    rate (option M1) or a native horde brain built on the game's own clips,
    fire and damage routines (option M2).
  - **Far tier:** stands or masses.
  - **Drawing:** a host crowd draw path that skips the guest actor renderer
    for medium and far enemies (section 6).
  - **Promotion and demotion** go through the game's own AI fields at safe
    moments, with hysteresis (section 5).
- Proposed child jobs and their order are in section 8. The fidelity, fire
  and budget choices for the user are in section 9.

## 2. Cost by tier (measured)

Lab: level 9 by a fresh `goto`, god mode. 13 enemies (57, 95, 204, 623 mix) are
spawned in front of Duke, 10-11 of them within 6,000 units. Third person,
offscreen SDL on the desktop's GPU, dev build at HEAD `c262304`, 180 Hz,
private profile and card copies. "Dormant" sets the original radius
`0x800dd9e0` to 1000^2, so the same enemies stand without AI and stay in view.
20 s windows (profile run) or 15 s (cost runs).

| Level 9, 180 Hz | CPU SPEED 150%: updates/s, thread | 200%: updates/s, thread |
| --- | --- | --- |
| 0 spawned | 29.9, 0.50 | 30.0, 0.50 |
| 5 spawned (3 near) | 19.1, 0.75 | 25.9, 0.70 |
| 13 spawned (10-11 near), fighting | 13.3, 0.95 | 20.0, 0.95 |
| the same 13, dormant, in view | 28.5, 0.98 | 30.0, 0.91 |
| the same 13, dormant, Duke turned away | 30.0, 0.24 | 30.0, 0.23 |

Profiled (`PSX_PROF_STACKS`, CPU SPEED 200%), emulation-thread time per game
update:

| Window | Updates/s | Total | Guest | Title hooks | Dispatch | Devices |
| --- | --- | --- | --- | --- | --- | --- |
| no enemies near | 30.0 | 17.3 ms | 5.8 | 3.6 | 3.7 | 4.1 |
| 10 near, fighting | 18.1 | 53.4 ms | 17.5 | 12.7 | 12.4 | 10.9 |
| the same 10, dormant, in view | 30.0 | 31.2 ms | 10.2 | 8.6 | 6.5 | 6.0 |

- **Fighting:** 3.6 ms per enemy per update (4.8-8.3 before D17BF9-BF12,
  [note 580](580-d17bf7-fighting-enemy-cost.md)). At 150% the 13-enemy fight
  is again limited by emulated cycles (13.3 updates a second at 0.95 of a
  core, against 20.0 at 200%).
- **Drawing a standing enemy: about 1.4 ms per update.** The split per
  drawn enemy, from the dormant window minus the empty one:
  - the guest actor renderer, joint loop and vertex renderer
    (`0x80032e78`, `0x80033160`, `0x80010000`) with their dispatch: about
    0.7 ms;
  - the near clip's object emit (`near_clip.cpp`): about 0.11 ms;
  - the native skeleton pose (rebuilt at every draw, though a dormant enemy's
    animation does not advance): about 0.08 ms;
  - entry hooks, the frame capture and the redraw hand-off: under 0.1 ms
    each.
- **Out of view an enemy costs almost nothing.** With Duke turned away the
  thread fell to 0.23-0.24, below the empty corridor's 0.50, because the
  level geometry left the view too.
- **The fighter's own share is about 2.2 ms** (3.6 minus the 1.4 draw). It
  is the gunfire and sight segment queries, the animation runner, movement
  and the controller.

Sizing at the player's settings (desktop, 180 Hz, CPU SPEED 150%, budget about
33 ms an update at 30 updates a second and 50 at 20) **[E]**:

| Per enemy per update | Today | Target in this design |
| --- | --- | --- |
| Near tier (the game's AI, guest draw) | 3.6 ms | 3.6 ms (unchanged) |
| Medium tier | 3.6 ms (it would be a near enemy) | M1 about 1.4 + 2.2/k ms; M2 about 0.3-0.5 ms |
| Far tier, in view | 1.4 ms (dormant) | 0.1-0.25 ms (host crowd draw, section 6) |
| Any tier, out of view | about 0 | about 0 |

At those targets the desktop at 20 updates a second could hold, for
example, 5 near fighters + 20 medium + 100 far in view (18 + 8 + 15 ms
over the 17 ms base) **[E]**. Hundreds in view need the far tier at the
low end, 0.1 ms. That is the draw work of section 6, not AI work. The field
laptop and the TV PC have not been measured for this design.

## 3. How the game runs an enemy (disassembly)

Sources: the owned `SLUS_005.83` and the extracted level overlays (base
`0x800ca968`), with RAM images per level.

**Classes.** The type table (28-byte entries, byte 6 the class) is read from
disc file 1 into the boot heap (`0x800ec404`), not per level; a few entries
change at runtime **[V]**. The class handler table `*0x800dd850` is a static
array inside each level overlay (`0x800cd9e4` in level 9) **[V]**:

| Family | Types | Controller |
| --- | --- | --- |
| Ground shooters | 26, 57, 95, 634, 635, 1044 | EXE `0x80065040` (class 6); differences are data (weapon `+0x22b`, AI kind) plus small checks for 1044 and 635 **[V]** |
| Class 15 | 621-623 | an overlay copy of the class 6 pattern (level 9 `0x800cbbd0`) **[V]** |
| Class 7 (Necro 50, 1057) | | overlay, per level **[V]**; flyer **[I]** |
| Class 8 (123, 167, 1013 ...) | | overlay; damage class 4 can call reinforcements **[V]**; alarm/turret role **[I]** |
| Class 9 (204, 540, 605) | | overlay, kind 1, no animation runner **[V]** |
| Specials and bosses | 61, 62, 847, 848, 901 | overlay **[V/I]** |

Every family shares the EXE brain `0x800a87cc`, the animation runner
`0x8005a210` and the fire code **[V]**.

**Class 6, each update, in order [V]:**
1. Angle to Duke (`0x80029c74` into `+0x1f0`).
2. Wound stage (`0x80099ab4`).
3. Collision-list link (`0x80077c00`).
4. Push against each player (`0x80058640`).
5. Pain check (`0x80064e4c`).
6. Turn plus head and torso aim (`0x80066130`, then `0x800a4888` twice).
7. Animation runner `0x8005a210(actor, 0x800c38fc)`.
8. Floor and room (`0x8005d358`), room relink (`0x80095d9c`).
9. Brain `0x800a87cc(actor, 0x800c6060)`.
10. Clip change when the desired action `+0x2a7` differs from the applied one
    `+0x2a6` (`0x80064d08`).
11. Floor height (`0x8005b85c`), collision unlink (`0x80077c9c`).

**State [V].**

| Layer | Field | Values |
| --- | --- | --- |
| AI mode | `+0x2ab` | 0 idle/patrol `0x800a6afc`, 1 `0x800a76c8`, 2 attack `0x800a71fc`, 3 search `0x800a6d9c` (timers `+0x294`, `+0x296`) |
| Action | `+0x2a7` desired, `+0x2a6` applied | 0 clip 63; 1 clips 70/71 (turn); 2 clip 76 (334 for 1044); 3 clip 82; 4 clip 72; 5 clip 84; 6 no AI |
| Body clip | `+0x60` | per-frame jump table `0x80015d44[clip - 0x3f]`: 72-85 locomotion with root motion and footsteps; 220/221 pain; 157-263 death, fall and gibs (`0x8006639c`) |

- Movement is root motion added in the locomotion clip cases. `0x80077c00`
  only links the collision list **[V]**.
- Four animation channels sit at `+0x60`, `+0x74`, `+0x88` and `+0x9c` (0x14
  bytes each: clip, `+8` state, `+0xa` frame) **[V]**.

**Sight [V].**
- Runs when the cooldown `+0x29e` reaches 0, through `0x800a5aa8`.
- Range: the fog radius `*0x800da450` and the AI kind's range
  (`0x800c5ef4[kind]`).
- Duke's light `+0x1b` must reach the kind's threshold.
- The line itself is `0x800a5958`, which is the full round segment query
  `0x8006d980`: actor tests, model boxes, skeleton poses. It counts as seen
  only when the first hit is Duke (type 0x20).
- Cooldown: 300 ticks out of range, otherwise `distance * 300 / range`. Near
  enemies look almost every update.

**Fire [V].**
- `0x80064bd4(actor)` takes the muzzle `+0xbc`, aim `+0x144` and weapon
  `+0x22b` and calls `0x800725ec`, then the projectile launch `0x80071b88`,
  the same launcher as Duke's weapons.
- Refire comes from `0x800c4590[weapon]`; the fire gate is `0x80073970`.
- Weapons: 15 for type 26, 16 for 57 and 1044, 32 for 95, 20 for 50, 24 for
  623 **[V, RAM]**.

**Damage [V].**
- `0x800c5ecc[victim +0x16](victim, hit position, amount, kind, attacker ...)`.
- Class 6 uses `0x800a39a0`: health, the hit flag `+0x224` bit 2 (pain timer
  `+0x230` 1500), the pain sound.

**Other per-update costs.**
- Head and torso aim twice (about 180 instructions each) **[V]**.
- Floor, room, collision link and unlink, and the player push **[V]**.
- Steering maths with random draws (`0x800a84dc`, `0x800a8094`) **[V]**.
- Node scans for patrol and cover (`0x800a5240`, `0x800a5f48`; how often:
  **[I]**).

**Corrections to [note 431](431-d17bf-sleeping-enemies-report.md) section 1.**
- Row `+0x29` is the AI kind: an index into `0x800c5ef4` (18 kinds); out of
  range or 0xff means kind 6, no brain. It is not a room **[V]**.
- The position table `0x800d2548` (32-byte entries, `+0x1c` owner) is the AI
  node table the patrol and cover code uses **[V]**.

## 4. Tier rules

Modernized extended only; Vanilla and the `original` draw distance are
unchanged. One tier manager runs at the spawner tick (the D17AQ `reach_tick`,
before the actor loop) and gives each live enemy a tier for this update.

- **Near (the game's AI).** At most `N` enemies.
  - Default `N`: the level's own count, as D17BF3 does today.
  - The rule changes in one point: hurt enemies count toward `N`. Today a
    hurt enemy (`woken`) stays active for good outside the count. In a horde,
    one rocket would wake twenty and the update rate would collapse (section
    2).
  - Order: dying enemies first (always near; dying is short), then enemies
    hurt in the last few seconds, then enemies that see Duke, nearest first.
  - Only class 6 and 15 enemies can leave the near tier for medium. Every
    other class is near or far, as today.
- **Medium.** Class 6 enemies (and class 15 if its overlay copy proves
  identical, **[I]**) inside the extended draw reach and inside the medium
  budget `M`, nearest first. See section 5 for what they run.
- **Far.** Everything else that is live. As today's dormant enemies: the
  class swap skips the controller, and the enemy stands on its row. Massing
  (walking toward the fight with locomotion clips and the floor height only,
  no sight or fire) is an option for the user. Far enemies in view use the
  crowd draw (section 6).
- **Hysteresis.** A tier changes at most every 0.5 s per enemy, and distance
  bands overlap by 1024 units, so enemies near a band edge do not flip.
- **Fixed budgets.** `N` and `M` are settings, not frame-time feedback: the
  frame rate never changes and no quality falls back on its own (D23AO). A
  crowd larger than the machine can carry plays slower, and the struggle
  points get optimised. An adaptive budget is listed as a choice in section
  9 only because it would be a departure from that rule.

## 5. Medium tier and handover

### Option M1: the game's controller, thinned

- A medium enemy runs its own class 6 controller once every `k` updates (`k`
  2-4, staggered so the tier's work spreads evenly). On the other updates it
  is skipped with the existing class swap. Its time step is scaled for the
  call by the enemies' animation rate `0x800c3d14`, which GAME SPEED already
  sets (`0x80089920`).
- **Keeps** everything TTK does: sight, cover, patrol, weapons and sounds,
  played coarser in time.
- **Saves** about `2.2 * (1 - 1/k)` ms per enemy. The draw stays the guest's
  until section 6 lands.
- **Not established [I]:** that every timer (sight cooldown `+0x29e`, AI
  timers `+0x294`/`+0x296`, refire `+0x22e`, pain `+0x230`) and the root
  motion scale with `0x800c3d14`. A timer that counts updates instead would
  run `k` times slower. That is the first lab check.
- Enemy gunfire keeps its full segment query cost per shot.
- **Smallest change, highest fidelity, smallest gain.**

### Option M2: a native horde brain (class 6 only)

Purpose-built title code, run in the controller's place. It uses the game's own
pieces for what the player sees and hears:

| Need | Uses |
| --- | --- |
| Turn toward Duke | yaw `+0x1c` toward `+0x24`, as `0x80066130` does (head and torso aim skipped) |
| Move | the locomotion clips 72-85 through the animation runner `0x8005a210`, so root motion, footsteps and their sounds are the game's own |
| Stay on the floor | `0x8005d358`, `0x80095d9c`, `0x8005b85c` (room, relink, floor height) |
| Shoot | `0x80064bd4` at the weapon's own refire (`0x800c4590`), the projectile from the game's launcher |
| See Duke | the world line test `0x80060980` only (no actor tests, no poses), at a native cadence (every 0.25-0.5 s) |
| Be hurt | unchanged: the class 6 damage handler `0x800a39a0`; a hit promotes the enemy (below) |
| Die | always promoted first, so the game's own death and gib clips (157-263) run |

- **Costs [E]:** about 0.1-0.2 ms per enemy without fire, plus the drawing.
- **Fire costs [I]:** each round is the game's own projectile with its own
  hit tests (0.1-0.4 ms a shot, note 580). The tier's shots therefore need a
  budget, a choice in section 9.
- **Leaves out:** cover and patrol nodes, search mode, the push against Duke,
  and burst patterns beyond the weapon's refire.
- **Charges no emulated cycles.** It is new code with no original to match,
  so the emulated-cycle limit at 150% does not apply to it.

### Promotion and demotion

- **Medium to near.**
  - Set the class back.
  - Write the AI mode `+0x2ab` (2 when the medium brain saw Duke in the last
    second, else 3 search).
  - Write the last seen position `+0x2bc`-`+0x2c4` and the sight cooldown
    `+0x29e` = 0.
  - Leave the running clip alone: the controller changes it only through
    `+0x2a7`/`+0x2a6` (`0x80064d08`), so a locomotion clip continues into the
    game's own next action. No seam: the same clip, frame and position
    **[I]**.
- **Near to medium.** Only at a safe moment:
  - not in a pain or death clip (220/221, 157-263);
  - no burst in progress (`+0x22a` 0);
  - the desired and applied actions equal;
  - near for at least 0.5 s.

  The medium brain takes over the current clip.
- **Hits.** A hit on a medium enemy promotes it at the next tick when a near
  place is free. If none is free, the hit's own pain flag still plays the
  game's pain clip through the pain check `0x80064e4c` (called by the medium
  brain) **[I]**.
- **Savestates.** The tier is not saved. After a load every enemy starts near
  or far by the rules, and the class swap heal of D17AQ covers a state taken
  inside the swap window.

## 6. Draw budget: the crowd draw path

Section 2 measured a standing enemy in view at 1.4 ms, about half of it the
guest's own draw code. Proposal, Modernized extended, for medium and far
enemies (near enemies keep the guest draw):

- **Skip the guest actor renderer** `0x80032e78` for crowd enemies. The title
  calls the near clip's object emit directly for each joint mesh:
  - the mesh comes from the skeleton's joint list;
  - the joint matrices come from the native pose (D17BF10) or a shared pose;
  - lighting, fog, colours and texture animation are the same as the guest
    path.

  The near clip already emits every actor polygon with host depth (D17AM3), so
  the picture is built from the same mesh and matrices.
- **Shared poses.** Crowd enemies of one type in the same clip and frame share
  their joint-local matrices. Only the root (position, yaw) differs per enemy.
  A far enemy's animation can advance every second update.
- **Instanced far draw** (later, if needed). Past the near-clip distance a
  far enemy's polygons need no clipping. Its mesh can go to Polymorph once
  per type and pose, then be drawn per enemy with a transform.
- **Validation.**
  - A single enemy drawn by both paths with 0 differing pixels (the D17BF9
    picture method).
  - Security monitors and game-owned views (D52) still show crowd enemies.
  - The 180 Hz redraw blends crowd enemies like any actor (D17BF11).
- **Targets [E]:** about 0.25 ms per drawn enemy with the host emit and the
  native pose; about 0.1 with shared poses; under 0.05 instanced.
- The sleeping copies (D17BF, capped at 16 drawn a frame) use the same path
  and lose their cap.

## 7. Placements beyond the level's rows

**What exists [V].**
- Rows are `*0x800de720`, 0x30 bytes each, count `0x800c56a0` = the file's
  rows + 6.
- The 6 spare rows (from `*0x800d253e`) are filled by the game's
  reinforcement code `0x80091920`: type, position from a node, facing, kind
  `+0x29` = 2, node `+0x2a`, flags 0x20010040, then the spawn check. A spare
  row is disabled when its actor is removed (one-shot).
- Creation `0x80098f3c` -> `0x80096614` -> brain init `0x800a65fc` needs:
  - `+0` a type whose table bit 0 is set;
  - `+4` = 0;
  - position `+8` and quaternion `+0x18`;
  - none of flags `0x17` set;
  - kind `+0x29` 0-17;
  - a nonzero node `+0x2a` owned by nobody else (`0x80098eb0`).
- The node table holds the highest node id + 20 entries (282 in level 9).
- The spawner tick visits 4 rows a frame (`0x800c56ac`), so hundreds of rows
  would take seconds to cycle.
- Every row access is base + index * 0x30. Rows are referenced by int16 index
  (actor `+0x30`, node `+0xe`). No 24-bit packing and no main-RAM test was
  found; the one range test (`0x80091864`, an owner above `0x80000000`)
  admits `0x9F...` **[V]**.

**Proposal.**
- **Horde rows in pinned mod memory.** At the spawner setup, the row array
  is copied into a pinned Expansion 1 block with room for the placements
  (the D17BF6 pattern), and the count is raised.
- **Nodes.** Horde rows get nodes from the 20 spares or from a grown node
  table in mod memory.
- **The tier manager visits horde rows itself.** It creates through the
  spawner's own creation (`0x80098f3c`, as D17BF4's wakes do), so the
  game's 4-row round-robin is never stretched.
- **The enemy pool grows with it.** D17BF6 caps it at 64 slots (132 KB,
  2068 bytes a slot). 256 slots take 529 KB, so `MOD_MEMORY_SIZE` (1 MiB)
  grows too.
- **Types.** A level can only use types whose models its load brought in.
  The console `spawn` list is already filtered that way. A placement file
  naming another type is refused with a log line.
- **Placement file.** One tracked file per level of our own authored data
  (positions and types, no retail content), for example
  `recomp/data/hordes/level09.toml`:

  ```toml
  # groups stand at a point and spread on the floor around it
  [[group]]
  type = 57          # pig cop
  at = [5120, -6204, 18400]
  facing = 90        # degrees
  count = 24
  spread = 600
  kind = 2           # AI kind (0x800c5ef4)
  wake = "room 25"   # stand until Duke enters room 25, or "seen", "always"

  [[wave]]           # spawn points: enemies appear over time
  trigger = { kills = 20 }    # or { room = 31 }, { seconds = 45 }
  at = [7000, -6204, 21000]
  types = [57, 95]
  count = 30
  rate = 2.0         # per second, only where Duke does not look
  ```

- **Authoring in game.** Developer console words: `horde place <type>
  <count>` at the crosshair point, `horde wave ...`, `horde save` (writes
  the file), `horde clear`. Placements are tested by spawning in front of
  Duke, as the lab already does.
- **Not established:**
  - whether rows sharing a node can be live together **[I]**;
  - the arenas' and boss levels' scripted rows, which are left alone;
  - savestates with horde rows (they follow the pinned-memory rules of
    D17BF6, **[I]**).

## 8. Proposed child jobs (order)

1. **D17BF8A - crowd draw path** (section 6). The largest gain, and it pays
   off without any AI change: today's dormant enemies and sleeping copies get
   cheaper at once. Exact picture validation against the guest path.
2. **D17BF8B - tier manager and near budget** (section 4): hurt enemies count
   toward `N`, hysteresis, the far tier as today's dormant stand. Lab:
   rocket a crowd of 20 and hold the update rate.
3. **D17BF8C - medium tier** (section 5, M1 or M2 by choice), with promotion
   and demotion. Lab: a 30-enemy crowd moving through the tiers, a seam check
   at 180 Hz on the real display.
4. **D17BF8D - horde placements** (section 7): rows and nodes in mod memory, a
   bigger pool, the placement file and console authoring.
5. **D17BF8E - first horde** in one existing level, chosen with the user, and
   the field laptop and TV PC figures.

## 9. Choices for the user

1. **Medium tier fidelity.**
   - M1: the game's own AI at a reduced rate, everything TTK does but
     coarser in time.
   - M2: a native horde brain that chases, turns, shoots and is hurt and dies
     through the game's own clips and damage, without cover, patrol and
     search.
   - Or M1 first, with M2 if M1 does not gain enough.
2. **Medium tier gunfire.**
   - Full rate.
   - A shared budget of shots a second across the tier.
   - Or no fire until promoted (the tier approaches; near enemies shoot).
3. **Far tier.** Stand on their rows (today) or mass toward the fight.
4. **Near budget `N`.** The level's own count (today), or a setting.
5. **Budgets fixed or adaptive.** Section 4 recommends fixed, under the
   frame-rate rule.
6. **Emulated cycles of native tiers.** Charge none (recommended: there is
   no original code to match), or a token per enemy.
7. **Placement authoring.** The per-level file and console words above, or
   another format.

## 10. How UZDoom carries a slaughter map (study, 2026-11-30)

Sources: the UZDoom source (shallow clone of master `a241ab9`, local under
`research/uzdoom-src`). Measurements: UZDoom 5.0.3 (Flatpak) with a private
config, on Xvfb (`research/uzdoom-lab`, local). The test map was the
slaughter map `oku2v31.wad` (local research copy, Doom 2 IWAD).

**The map.** One Doom-format MAP01 with 27,700 things, of which 23,241 are
monsters, over 3,797 sectors and 24,023 lines:
- 5,025 imps, 4,838 demons, 4,699 revenants and 3,923 hell knights;
- 1,714 cacodemons, 1,341 barons, 542 arch-viles, 478 mancubi and 325
  arachnotrons;
- 171 cyberdemons and smaller groups.

Up to 256 monsters stand in one 1024-unit square. There are no scripts: every
monster runs stock Doom AI **[V]**.

**Measured (`stat think`, desktop CPU, 35 tics a second).** Render figures on
Xvfb are software rendering and are not used.

| Scene | Thinkers | Think time per tic | Of which action functions |
| --- | --- | --- | --- |
| start room, the horde asleep | 28,434 | 6.1 ms | 0.54 ms |
| after 50 shots in the sealed start room | 28,434 | 6.3 ms | 0.55 ms |
| god mode warped into the densest cluster, hundreds awake and swarming | 28,445-28,448 | 7.0-7.6 ms | 1.23-1.27 ms |

- An asleep monster costs about 0.2 us a tic.
- Waking hundreds added about 1-1.5 ms a tic in all.
- For scale, one TTK enemy standing in view costs 1.4 ms per game update
  (section 2), about 7,000 times an asleep Doom monster.

**Why it is cheap [V, file and function].** UZDoom has no special horde
path. The inherited Doom design does almost nothing per idle actor per tic:

- **Thinking happens on state changes.**
  - `AActor::Tick` counts the state's tics down; an action function runs only
    when the state changes (`SetState` -> `CallAction`, p_mobj.cpp).
  - A sleeping monster checks for the player every 10 tics (`A_Look`, about
    3.5 a second).
  - A chasing monster steps every 4 tics (`A_Chase`, native C++).
  - It picks a new direction only when `movecount` (0-15 steps) runs out or a
    move is blocked (`P_TryWalk`, p_enemy.cpp).
  - Missile checks are skipped while `movecount` is not 0. Then one sight
    test and a random roll against distance decide (`P_CheckMissileRange`).
- **Fast paths for no motion.** Monsters walk by direct moves
  (`P_Move` -> `P_TryMove`) with zero velocity. `P_XYMovement` returns at
  once, gravity is skipped while on the floor, and the render sector list is
  untouched when the position did not change.
- **Cheap sight, in order of cost** (`P_CheckSight`, p_sight.cpp):
  1. the precomputed sector-pair REJECT table;
  2. distance and a 180-degree view cone (`P_IsVisible`);
  3. only then a blockmap line walk.

  There is no other cache.
- **Sound wakes in one pass.** `P_NoiseAlert` floods sectors breadth-first
  (doors and sound-block lines stop it) and stamps `LastHeard` on the things
  there. That is once per gunshot, not polling per monster.
- **Spatial grid.** A 128-unit blockmap. Collision walks only the cells an
  actor touches, with cheap flag and box rejects first (`P_CheckPosition`,
  p_map.cpp).
- **Drawing.**
  - Visibility comes first: a BSP walk with a 1D occlusion clipper, and only
    actors in reached subsectors are touched (`HWDrawInfo::RenderBSP`,
    `RenderThings`, hw_bsp.cpp).
  - Sprite setup runs on one worker thread (`gl_multithread`).
  - A monster is a single quad, one draw call each, without batching
    (hw_sprites.cpp).
- **3D models.**
  - Bones are computed on the CPU per drawn actor per frame
    (`IQMModel::CalculateBones`) into one persistent bone buffer of 80,000
    matrices (`BoneBuffer::UploadBones`).
  - Skinning happens on the GPU (`main.vp`).
  - One indexed draw per mesh per actor, with no instancing and no pose
    sharing between actors.
- **No actor level of detail.** Optional distance culls exist
  (`r_distance_cull_type`, default off, and a per-class `distancecheck`).

**What this means for TTK.** The gap is per actor, not per horde:
- an asleep TTK enemy must cost a counter, not a skipped guest controller;
- a standing one in view must cost a bone upload, not a guest draw.

The Doom techniques that carry over: thinking on state changes with
cadences, cheap wake ladders, a one-off sound flood, zero-motion fast paths,
a grid, visibility before any per-enemy draw work, and GPU skinning from one
bone buffer. Shared poses and instanced draws are where TTK can go further
than UZDoom does.

## 11. Recommended rundown (every choice picked for resource gain)

Section 9's choices, with the recommendation for each and its expected gain
**[E]**. Desktop dev build, per enemy per game update, against section 2's
figures.

1. **Medium tier: M2, a native horde brain built the Doom way.**
   - A native state machine on the game's own clips.
   - It decides on clip and state changes, not every update: looks for Duke
     3-4 times a second, steps every update with root motion, re-chooses its
     direction every few steps or when blocked, and gates attacks by a step
     counter and a distance roll.
   - M1 is dropped. It keeps the guest controller and its full segment query
     sight tests and saves at most `2.2 * (1 - 1/k)` ms.
   - Gain: about 2.2 ms of AI down to about 0.05-0.1 ms.
2. **Gunfire: the game's own projectiles, Doom-gated.**
   - Medium enemies fire through `0x80064bd4` (the same visuals, sounds and
     damage), only when the step counter allows and the distance roll passes,
     as `P_CheckMissileRange` does.
   - Their sight test is the world line test alone.
   - Every round's hit test already runs natively (D17BF12).
   - Gain: shots per enemy fall to a few a second at most, and the sight cost
     about 0.5 ms down to about 0.01 ms.
3. **Far tier: Doom sleep and wake, then mass.**
   - **Asleep:** far enemies are host records, not game actors. They cost a
     counter per update and are drawn only when in view (choice 8).
   - **Waking**, in order of cost:
     1. a room-pair table built at level load from the room portal graph (the
        REJECT analogue);
     2. distance and a view cone;
     3. the game's line test.

     A sound flood over the room portals on each of Duke's shots stamps
     "heard" on the rooms it reaches, as `P_NoiseAlert` does.
   - **Massing:** woken enemies walk toward the fight with the medium brain.
     They become game actors, first medium and then near, as slots free.
   - Gain: about 0 for asleep enemies out of view; game actor slots are
     needed only for medium and near enemies (64-256), so a thousand
     placements need no 2 MB of actors.
4. **Near budget: a setting.** Default the level's own count; hurt
   enemies counted (section 4).
   - Gain: a bounded worst case of `N * 3.6` ms. Today that is unbounded:
     every enemy hurt stays fully active.
5. **Fixed budgets.** UZDoom's adaptive cull is off by default too.
   - Gain: no feedback overhead and steady behaviour. Load shows up as known
     struggle points to optimise, under the frame-rate rule.
6. **Native tiers charge no emulated cycles.**
   - Gain: the medium and far tiers add nothing to the emulated CPU, which
     limits fights at CPU SPEED 150% (section 2).
7. **Placements: the per-level file and console words** (section 7).
   - It adds groups with a count and spread, so an Okuplok-scale crowd is a
     few lines.
   - Asleep enemies are host records (choice 3), so a level can carry
     thousands without growing the row array past the medium and near slots.
8. **Drawing (added): visibility first, then GPU skinning.**
   - Before any per-enemy work, the game's own room list for this frame and a
     distance cull.
   - Then the crowd draw:
     - each type's joint meshes are uploaded once;
     - poses are computed at the game-update rate, shared per (type, clip,
       frame), into one bone buffer (UZDoom's `BoneBuffer`);
     - skinning runs on the GPU;
     - instanced draws per type, which UZDoom does not have.
   - Near enemies keep the guest draw.
   - Gain: about 1.4 ms per enemy in view down to about 0.02-0.05 ms on the
     emulation thread, plus GPU vertex work.
9. **Collision (added): a native 128-unit grid** for enemy-enemy push and
   medium-tier moves. Corpses stay non-solid.
   - Gain: local cost only, linear in density; no scan of the actor list.

**Expected scale on the desktop at 20 updates a second [E]:**
- 5 near fighters (about 18 ms over the 17 ms base);
- about 100 medium in view (8-15 ms);
- thousands asleep (about 1 ms).

A fight like UZDoom's awake cluster is then limited by the near and medium
budgets, not by the crowd. The field laptop and the TV PC need their own
figures.

The rundown was chosen by the user on 2026-11-30. D17BF8A's engineering design and measured cost bound are in [note 586](586-d17bf8a-crowd-draw-design.md).

**Revised order of child jobs** (replaces section 8's order):
1. **D17BF8A:** crowd draw with GPU skinning and shared poses. It pays at
   once for today's dormant enemies and sleeping copies.
2. **D17BF8B:** tier manager, host-record far tier, and the Doom wake ladder
   with the sound flood.
3. **D17BF8C:** the native horde brain with gated fire, and promotion and
   demotion.
4. **D17BF8D:** placements and the grid.
5. **D17BF8E:** a first horde in an existing level, plus field laptop and TV
   PC figures.
