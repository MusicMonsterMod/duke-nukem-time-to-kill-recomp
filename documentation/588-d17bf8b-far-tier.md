# 588 - D17BF8B: far enemies become records again (first version)

Job [D17BF8B](../jobs/graphics.md#d17bf8b---tier-manager-and-doom-wake), with
D17BF8A's stand-in pose cache. Modernized extended only; Vanilla and the
`original` draw distance are unchanged.

Status: implemented 2026-11-30 (first version, then the playtest fixes of
section 6), needs the user's playtest. The Doom wake ladder (room-pair table,
sound flood) is not part of it yet.

## 1. Why a crowd of 100 played at about 8 updates a second

Level 9 room 25, `spawn enemy 57 100` (note 587), desktop dev build, 180 Hz,
CPU SPEED 150%. Emulation-thread time per update:

| Case | Updates a second |
| --- | --- |
| no enemies near | 30 (12.6 ms) |
| 100 spawned, all real (most dormant) | 8.6-9.1 (about 110 ms) |
| the same, dormant enemies not drawn (`DNTTK_CROWD_DRAW_BOUND=1`) | 13.8-14.8 |
| the same with `fighters 1` | 8.0 drawn, 13.8 not drawn |

- The cost was about half drawing the standing crowd and about half the
  standing enemies being game actors.
- The fighters were not the main cost.
- **Being an actor** had no single hot spot. It is spread over the actor
  loop, actor-to-actor hit tests (the camera's and sights' rays through the
  crowd), the third-person camera's collision routine, hook lookups and
  dispatch, and the redraw publishing their memory.

## 2. What changed

**Far tier** (`enemy_reach.inc`, `spawn.inc`). An enemy that would only stand
dormant goes back to its row: the game's own removal `0x80098d70`. The D17BF
stand-in then shows it. The enemy stays real when it is:
- one of the nearest unhurt enemies inside the original radius, up to the
  fighting number (`fighters`);
- within `DNTTK_TIER_NEAR` of Duke (default 600: it must block him);
- hurt by the player;
- dying;
- held by a level script;
- in one of the level's spare (reinforcement) rows;
- not a ground shooter (class 6 or 15; bosses 61, 62 and 901 never).

**Timing.** Demotion comes after 20 ticks dormant, at most 8 a tick.

**Coming back:**
- **Rows below the count:** the spawner's range test (`reach_range`)
  creates a record only where it is wanted (within the near radius, or inside
  the original radius with a fighting place free).
- **Second-cast-list rows:** `cast_promote` does it, nearest first, 6 a
  tick.
- **Hits:** they wake records as before (far_hits.inc).

A second-cast-list row keeps being a record after removal (the game's
one-shot flag 0x10 is cleared).

`DNTTK_TIER=0` turns this off.

**Stand-ins for hordes** (`sleeping_enemies.inc`):
- 1,024 stand-ins in a fixed high block, allocated at registration after the
  second cast list and outside the enemy pool range (`stand_in_lo/hi` in
  `enemy_pool.h`);
- up to 256 drawn a frame (was 16, `DNTTK_SLEEPING_DRAW_MAX`), at most 16
  built a tick;
- row-to-slot matching by a map;
- the second cast list's rows included.

**Two bugs fixed.** Once the second cast list moved the rows and the AI node
table to the horde block:
- main-RAM-only checks (`sleep_ram`) kept stand-ins from being drawn;
- shooting them could not wake them (`far_hits.inc`; `far_mem` admitted only
  the first megabyte).

Both now use the pool-aware checks.

**Stand-in rest poses** (D17BF8A, `native_draw.inc`).
- The native renderer's static joint builder call (`0x800987cc`) is served
  from a cache for a stand-in whose inputs are unchanged: type, skeleton,
  position, facing, clip.
- The cache keeps the joint table, root height and result.
- Real enemies always build. `DNTTK_STAND_IN_POSE=0` turns it off.

**Framework** (`psx_cycles.c`, `mod_plugins.h`; patch exported, 105 files
verified):
- `psx_cycles_free_begin/end`: a span of host-side guest work whose charged
  cycles the overclock's compression takes back at every device service
  inside it.
- Used by stand-ins only with developer `DNTTK_STAND_IN_CYCLES=0`. Measured,
  while the host is the limit it turns a lower update rate at the right game
  speed into slow motion: 10.2 updates a second in real time either way,
  with the game's own step 13.4 charged and 29.9 free.
- Expansion 1 is 8 MB (the whole window, up to the scratchpad at
  `0x1F800000`), with room for the stand-ins.

## 3. Results

Updates a second in real time (the game's frame counter `0x800bcba4` over
wall time):

| Spawned | Before this round | Far tier, near 1,200 | Far tier, near 600 (default) |
| --- | --- | --- | --- |
| 20 | 22.8 | - | - |
| 60 | 10.8 | 11.6-12.3 | **18.7-19.0** |
| 100 | 8.6-9.4 | 10.5-11.2 | 10.4-10.5 |

- With the far tier and the stand-ins not drawn, 100 spawned run at full speed
  (29.9). The game, its AI and memory now carry a horde; what remains is
  drawing.
- The stand-in pose cache took a stand-in's draw from about 630 to about 470
  us (8.5 -> 13.2 by the game's step).
- A stand-in shot from 717 units woke and took the hit (health 1,876 after the
  second shot).
- A new-list enemy killed returned its row (note 587).
- Savestates and Vanilla checks passed again.

## 4. Where the time goes now (perf, 100 spawned, near 500)

The near clip's per-polygon work leads:
- per-mesh topology recomputed at every draw: `smooth_model_normals` 7.2%,
  `coplanar_pairs` 4.5%, `rank_coplanar` 0.6%;
- the emit itself: `draw_shape` 6.7%, `emit` 6.0%, `object` 4.7%, colour and
  depth packing;
- the redraw's transform record (3.9%) and guest stores.

## 5. Next

- **Per-mesh topology caching** in the near clip (exact). About 12% of the
  game in a crowd.
- **The host-only stand-in draw (A1b step 2):** no guest vertex pass, no
  transform record for static stand-ins.
- **The GPU stage (A2),** which is what makes 100 or more in view cheap: about
  0.1 ms a stand-in against 0.43 now.
- **The rest of D17BF8B:** count hurt enemies in the fighting number, the
  wake ladder and sound flood.

## 6. Playtest fixes (2026-11-30, second round)

**The report.** The user spawned 60 in level 9 and played in first person: a
slideshow, glitchier than before (16:9 struggling, the red dot showing for a
moment).

**The session log.** The desktop was quiet. Every round woke about two
stand-ins along its path (D17BF1's near-miss rule, generous for a handful of
copies), so firing into the crowd made it real again. Woken but unhurt
enemies were then demoted and woken again (churn). The glitches are taken to
be the overloaded frames and the churn [I].

**Fixes:**
- **One wake per round.** Only the first copy along a round's path whose body
  column it crosses (0.6 of its radius, was 1.25) wakes, one per round (was
  two).
- **Wake hold.** An enemy Duke woke stays real for 120 spawner ticks
  (`tier_hold_ticks`).
- **Hurt enemies count toward the fighting number** (the accepted rundown):
  - dying and just-woken enemies always fight;
  - everyone else is ranked by distance (those already fighting 20% nearer,
    so the set does not flap; the D17BF3 rule let any enemy that had once
    fought stay fighting past the number);
  - the rest wait dormant and, away from Duke, go back to their rows.
- **Health kept.** A hurt enemy's health is kept by row and given back when
  it returns, woken; it is never healed. The tier's maps reset with a new row
  table or a savestate load (a hurt record loaded from a savestate comes back
  at full health).
- **Debug.** JSON `tier.why`: engaged, dying, held, near, grace, script,
  class, other.

**Results** (level 9 room 25, 60 spawned, firing for 10 s; real-time updates
a second):

| View, fighters | Settled | Firing | After |
| --- | --- | --- | --- |
| first person, default | 29.1 | 29.1 | 28.0 |
| first person, 100 spawned | 21.6 | 24.6 | 21.6 |
| third person, 4 | 19.8 | 12.1 | 13.0 (was 8.6) |
| third person, default (12) | 7.0 | 6.8 | 8.4 |

- **The horde itself is now cheap:** standing, shot into or woken.
- **What remains is the cost of the original fighting AI.** 12 of the
  game's own enemies fighting near Duke cost about 3.5 ms each per update,
  about 7 updates a second in third person (the default 12 are now the
  nearest ones, which really fight). That is D17BF8C's native horde brain.
- **Left:**
  - stand-ins and new enemies all face the way their template row faces
    (they should face Duke);
  - the drawing cuts of section 5.

## 7. The arrival glitch, and the honest fighting cost (2026-11-30, third round)

**The report.** The user killed the whole 60-pig-cop horde (a slideshow at
times) and saw the picture fall back to 4:3, with the original aim marker, on
arrival.

**The session log.** Right after the spawn:
- `[TTK redraw-only] off: a redraw failed`, with 22 misses "render thread
  drawing" and the workers reporting no failures;
- `psx_mod_replay_render_job` turns the render thread's refusal (its queue
  full or that image still drawing, `psx_rt_render` -1) into 0, the same as a
  failure;
- one such refusal switched redraw-only off, and the live frames were shown
  (4:3, the original aim marker).

**Fixes:**
- **Framework** (`render_worker.c`, `mod_plugins.h`; patch exported and
  verified, 105 files): `psx_mod_replay_render_job` returns -1 when the
  render thread is busy.
- **Title** (`frame_replay.cpp`): a busy refusal skips that one redraw without
  counting as a failure (`[TTK redraw] N redraws skipped: the render thread
  was busy`). The feed path treats -1 as not drawn.
- **Spawn spike** (`spawn.inc`): a large `spawn enemy TYPE COUNT` is made over
  several frames, 8 a frame (60 creations in one frame was a spike at
  arrival).

**The honest fighting cost.** The strict ranking of section 6 makes the
fighting number mean what it says: the nearest enemies really fight. Level 9
room 25, 60 spawned, first person, firing for 10 s, real-time updates a
second:

| Fighters | Settled | Firing | After |
| --- | --- | --- | --- |
| 1 | 30.0 | 29.5 | 29.9 |
| 4 | 29.8 | 24.2 | 19.9 |
| 12 (default) | 8.5 | 8.5 | 7.9 |

- The 29 of section 6's first-person table was measured before the strict
  ranking, when the 12 counted as fighting were the level's own far enemies,
  which did not fight.
- An enemy fighting next to Duke in the crowd costs about 7-8 ms an update
  (3.5 in a sparse fight): its sight and gunfire rays run through the dense
  crowd and test every enemy they cross.
- That is the cost D17BF8C's native horde brain removes: its sight is the
  world line test alone.
- Until then, `fighters 4` keeps a 60-strong horde at 20-30.

## 8. Horde mode becomes opt-in (2026-11-30, fourth round)

**The report.** The user's next session:
- the 4:3 picture and a glitching T/K/S counter at the start;
- the horde standing around until shot, unlike Doom;
- a slideshow once it woke.

The 4:3 picture at the start is the level's title card at a `goto` arrival
(ROOM 25, RE-ENTRY POINT, PIG FACTORY), shown pillarboxed only when a horde
spawn lands in the same seconds. It is reproduced in the lab (`arrival.py`,
frames a041-a045). Without the horde machinery and the spawn there are no
pillarboxed frames.

**Decision** (the user agreed): back to a known-good state, and rebuild one
piece at a time, each checked on the real display before it is handed over.
Developer **horde mode** (`enemy_pool.h`: `DNTTK_HORDE=1`, or console
`horde on|off` for the session) now holds:
- the far tier;
- the pool's growth to 1,024 after a level load;
- the stand-ins' horde limits (1,024 kept, 256 drawn a frame);
- the horde wake rule.

**Off (the default):**
- every enemy is real, under the D17BF3 fighting rule;
- the level keeps its D17BF6 slot count (45 in level 9);
- the stand-ins keep D17BF's 48 kept and 16 drawn;
- far wakes follow D17BF1 (up to two a round, 1.25 radii).

Still on by default: the native actor renderer, the stand-in pose cache, the
busy-redraw fix, console chains, `spawn enemy TYPE COUNT` (limited by the
level's slots outside horde mode) and `fighters`.

**Checked:**
- default arrival with `spawn enemy 57 60`: 45 slots, 29 of 60 made (the
  limit), no pillarboxed frames;
- horde mode: 1,024 slots, 60 of 60 made, the title-card frames still
  pillarboxed (a horde-mode bug for the rebuild);
- tests: `ttk-controls-test` 176, the console syntax test (its tab list now
  has `horde`), aim, near, Python 294, Vanilla 0 native calls.

**Next:** D17BF8C, the native horde brain, so many enemies can fight at once.
