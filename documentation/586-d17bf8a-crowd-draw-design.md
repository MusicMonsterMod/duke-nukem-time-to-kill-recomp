# 586 - D17BF8A: crowd draw path, engineering design

Job [D17BF8A](../jobs/graphics.md#d17bf8a---crowd-draw-path), from
[note 585](585-d17bf8-horde-tier-design.md) sections 6 and 11.8 (the rundown
the user chose 2026-11-30).

Status: design and measurements 2026-11-30. Built: a developer cost bound
(section 2) and stage A1b step 1, the exact native actor renderer, on in
Modernized (section 6); it needs the user's playtest. Labels: **[V]** verified from
disassembly, source or a run; **[I]** inferred; **[E]** estimate.

## 1. What the game does to draw one enemy

Actor renderer `0x80032e78(camera a0, actor a1, view rect a2)`. Kind 2 in the
object table `0x800c0bf8` (actor byte `+0x14`). It is called by `jalr` from:

- the object pass `0x800374cc` (return `0x800375fc`);
- `0x80037104` (returns `0x800373e8`, `0x80037480`);
- `0x80037778` (returns `0x8003800c`, `0x8003816c`);
- the title's sleeping copies (`sleeping_enemies.inc`).

No `jal` reaches it **[V]**.

**For a plain type 57 or 95 enemy (type word `0x50208001`) [V]:**

1. Early-outs:
   - the room `+0x2e` out of range;
   - `*0x800c3ca0 == 0`;
   - no skeleton at `+0x40`;
   - after the root transform (`0x8002afe4` Euler `+0x1c..+0x20`, then
     `0x800292a0`), the depth above the far limit ctx `+0x74` or below H;
   - the sphere test `0x80031584` (radius `+0x5a`) fails.

   The depth is then stored to `+0x240`.
2. Pose: `+0x3c` is set to the shared table `0x800d6a30`, then the animated
   pose `0x80098204` (native since D17BF10). The static pose `0x800987cc` runs
   for type flag 0x20000, clip `+0x60` 220 or actor flag 2.
3. Gameplay points from the joint table:
   - `0x80032364`: muzzle `+0xbc..+0xc8`, `+0xcc..+0xd8`;
   - `0x80032bd8`: head `+0xdc..+0xe8`;
   - `0x80032da4`: aim centre `+0xec..+0xf4`.
4. Lighting into the render context `0x800d67a8`:
   - ambient `+0x5c..+0x5e` from byte `+0x1a`;
   - the light colour `+0x54..+0x56` from `+0x1b` or the room's `+0x54`;
   - both fogged by DPCS past the fog start ctx `+0x6c`.
5. The joint loop: for each joint record (skeleton `+0x44 + 40j`, mesh at
   `+0x24`):
   - the transform `0x800292a0(camera, table + 32j)`;
   - depth and sphere culls;
   - vertex buffers `0x80033dd8` (scratchpad below 85 vertices);
   - the object renderer `0x80010000(mesh, OT 0x800d27a0, ctx, bitmap
     0x800d26a0)`, return `0x80033778`.
6. `+0x3c` = 0. When anything was drawn, `+0x5c` = the frame counter
   `*0x800bcba4`. That stamp guards the once-a-frame effects `0x8009d514` and
   `0x8003012c`.

**What a native replacement must keep [V]:**
- the `+0x5c` stamp;
- the points `+0xbc..+0xf4` and `+0x240` (written only when the enemy is
  drawn; readers not traced);
- the transform sequence at `0x800292a0`: the 180 Hz redraw keys each object's
  transforms by (object, order), the root then one per joint (`frame_replay.cpp`
  `transform_load`).

**What it must decline on [V]:**
- actor flags 0x2, 0x8, 0x40, 0x400, 0x800, 0x2000, 0x4000, 0x20000,
  0x200000, 0x04000000, 0x08000000, 0x40000000;
- clip `+0x60` 220, or `+0x3c` already set;
- types other than 57 and 95 (their attachment switches differ);
- `*0x800c0bb8 != 0`, `*0x800c0bf6 != 4096`, any debug global
  `0x800c3c90`/`94`/`98` set;
- a joint mesh of 85 or more vertices.

**No random draws on the plain path [V].** Muzzle flashes, burning and the
spark flags do draw (`rand` `0x800bb64c`).

**Title hooks inside it [V]:**
- At entry: `actor_draw` (the redraw's draw list), `object_room_entry` (a
  widened view rect), the security monitor feed, the night vision glow.
- At `0x800292a0`: `transform_load` (record or substitute).
- At `0x80010000`: the near clip's `object()` emit, including the round
  shadows.

## 2. Measurements

Level 9, 13 spawned in front of Duke, 10-12 within 6,000 units, all made
dormant (the D17BF8 lab, `recomp/analysis/d17bf8/`, local). 180 Hz, CPU
SPEED 200%, desktop dev build. "Work" is the emulation thread's time per game
update minus the guest's VSync wait `0x800aefe4` and device servicing. At the
30-update cap both of those grow when the game finishes early, so raw thread
time overstates cost **[V]**.

New developer switch `DNTTK_CROWD_DRAW_BOUND=1` (`enemy_reach.inc`):
- the actor renderer returns at once for a dormant enemy, so it is not drawn
  at all (11,005 draws skipped in a 35 s run);
- every other actor draws as before;
- it exists only to measure what a crowd path can take away.

| Run | Work, no enemies | Work, dormant in view | Per enemy |
| --- | --- | --- | --- |
| normal (drawn) | 11.1 ms | 23.3 ms (11) | 1.11 ms |
| bound (not drawn) | 12.7 ms | 19.3 ms (10) | 0.66 ms |

Raw thread: 0.98 of a core drawn, 0.81 not drawn. The fighting window rose
from 16.0 to 18.1 updates a second with the bound, because enemies waiting
dormant outside the combat count were not drawn.

**Reading [V/I].**
- **The guest draw is about 0.45 ms per standing enemy.**
- **Merely being a game actor costs about 0.66 ms more** (guest-stack split):
  - the actor loop's prep and class swap hooks, plus the object pass's per-actor
    work;
  - segment queries that meet the enemy and build its pose (the third-person
    camera and the crosshair; the native hit test ran 7.4 ms a second there);
  - the redraw's publishing of the memory those enemies dirty;
  - `+0.155` ms of pose maths whose caller the unwind lost.
- **So a crowd draw alone recovers about 40% of a standing enemy.** The rest
  goes only when far and medium enemies stop being game actors: D17BF8B's
  host records. That confirms note 585's choice 3, and fixes the order:
  - D17BF8A draws host records;
  - D17BF8B makes them.

## 3. Design

### 3.1 Crowd records and the hand-off

- **A crowd enemy is a host record.** It holds:
  - type, row, position, yaw and room;
  - the pose source (clip and frame);
  - light (`+0x1a`, `+0x1b` at its last game tick) and flags.
- **It is not in the game's actor lists.** Its row keeps the D17BF copy
  pattern: no list registration (D17BF8B).
- **Records at the D17BF8A stage** are today's dormant enemies and sleeping
  copies, drawn by the crowd path:
  - the actor renderer declines to the native body only for those (plain
    path, section 1);
  - the native body writes the fields that must stay (`+0x5c`, `+0x240`,
    `+0xbc..+0xf4` from the shared pose), returns, and queues the record.
- **Near enemies keep the guest draw.**

### 3.2 Poses at the game-update rate, shared

- **Pose cache.** Key: (type, skeleton template, clip, frame, the four
  channels' clip and frame).
  - Value: joint matrices relative to the root, from the native pose, built
    once per game update for the first enemy with that key.
  - A dormant enemy's animation does not advance, so standing crowds share a
    handful of poses **[I]**.
- **Root per enemy.** The rotation from yaw (and pitch, roll where present)
  and the translation.
- **Interpolation (180 Hz).** Each record keeps its previous tick's root and
  pose key. The present blends the root (the same `blend_dec` arithmetic as
  D17BF11) and the shared pose pair.
  - This bypasses the redraw's 64-actor table (`max_actors`) and its
    transform-order keying, which a crowd of hundreds would overflow **[V]**.

### 3.3 GPU skinning in the GL backend (framework)

**Inputs.** The GL backend's textured program takes a per-vertex record (screen
position, UV, colour, texture page, CLUT, colour depth, raw flag, limits,
host depth and world position for lights). It decodes PS1 textures from the
raw VRAM mirror in its fragment shader, which also does the D41 lights,
shadows and lightmap (`gpu_gl_renderer.c`) **[V]**.

**New, per type, once per level load:**
- the joint meshes decoded from guest memory (the object mesh format of
  `0x80010000`: vertices, polygon list, record kinds F3 to GT4, flags);
- uploaded as one static vertex buffer: model-space position, joint index,
  UV, texture page, CLUT, colour-table index, flags.

**New, per frame:**
- one bone buffer (UZDoom's `BoneBuffer` pattern) holding:
  - the shared poses;
  - each visible record's root;
  - light and fog terms.
- one instanced draw per type and pass: opaque, then translucent in the
  scene's order.

**The vertex stage.** A new skinned, instanced stage computes what the near
clip computes on the CPU today:
- view position and host depth;
- the screen position with the current H and widescreen;
- the vertex colour from the colour table, light colour, ambient and fog
  (the object renderer's rule);
- world position and normal for the lights.

It emits the textured program's varyings, so the fragment stage is shared
unchanged.

**Depth and order.** The crowd draws with the scene's host depth (the D17AM
unified geometry depth). Translucent faces of crowd enemies sort as the near
clip sorts actor translucency **[I]**: open, check in the lab.

**Redraw carriage.** The worker's recorded frame carries the instance list
beside its GP0 stream (`render_worker.c`, `render_replay.c`). The provider
draws it after the stream's opaque scene and before translucency. Workers
draw it at their own interpolation fraction.

**Fallback.** On the software renderer, or on the Vulkan backend
(`gpu_vk_renderer.c`) until it has the stage, the crowd records are drawn through the near clip CPU emit from the
same cached meshes (stage A1b). Same pictures, more CPU.

### 3.4 Visibility first

- A record is considered only when its room is in this frame's drawn room
  list (the object pass's list; the D17AT6 host visibility), and within the
  extended draw reach.
- Then the sphere test `0x80031584`'s rule, on the host.
- Security monitors and game-owned views (D52) draw records through their own
  camera with the same rule.

## 4. Stages

| Stage | What | Validation | Expected [E] |
| --- | --- | --- | --- |
| A1 (done) | developer cost bound | section 2 | measured: 0.45 ms of 1.11 is the draw |
| A1b | native body at `0x80032e78` for dormant plain enemies: pose cache, host root transform, the near clip's own emit from cached meshes, the kept fields, the redraw's transform sequence | one enemy drawn by the guest and by the native body: 0 differing pixels at 60 and 180 Hz; `+0x5c`, `+0x240`, `+0xbc..+0xf4` equal (check mode); monitors | about 0.45 -> 0.15 ms per drawn dormant enemy |
| A2 | GL backend skinned instanced stage (Polymorph renderer), per-type mesh buffers, bone buffer, redraw carriage | the same pictures as A1b (a pixel threshold set with the user, since GPU and CPU rasterise edges differently) at 180 and 120 Hz on the real display; GPU % at 180 Hz in every graphics mode | about 0.15 -> 0.02-0.05 ms per drawn enemy on the emulation thread |
| A3 | host records from D17BF8B drawn by A2 (no game actor) | the D17BF8B lab | the 0.66 ms of being an actor goes for far enemies |

Vanilla and the `original` draw distance are untouched at every stage: the
native body is registered in Modernized only, and records exist only in
Modernized extended.

## 5. Open questions

- Who reads `+0x240` and `+0xbc..+0xf4` (enemy fire origin and AUTO AIM are
  likely, **[I]**). Crowd records keep them current either way.
- Whether dormant enemies' poses really share keys in play (counted in A1b).
- The translucent order of crowd faces against the scene (A2 lab).
- Whether the Vulkan backend needs the stage as well (it gets the A1b
  fallback until then), and the Classic renderer, which keeps the guest draw.

## 6. Stage A1b step 1: the native actor renderer (2026-11-30)

`recomp/src/ttk/native_draw.inc` (new, included by `native_pose.cpp` after
the hit test; drafted by `analysis/d17bf8/gen_draw.sh`, local, from the owned
EXE with the D17BF12 translator). Modernized only: registered on the D17BF10
native table at `0x80032e78` after the pose and the hit test. Vanilla never
registers it. No framework edit and no generated file changed.

**What it ports.**
- The whole renderer, every branch, for every kind 2 actor, so it never
  declines on a flag.
- The per-joint transform `0x800292a0`, the sphere test `0x80031584`, the
  vertex buffers `0x80033dd8`, H, DPCS, MulMatrix0, ApplyMatrixLV and the
  table copy.
- It reuses the hit test's angles-to-matrix builder and GTE loads, and the
  native pose.
- The entry hooks of every ported routine are called where the compiled body
  calls them. In a redraw the transform record or substitution replaces `a1`
  before the port reads it.
- 17 callees stay the game's code as nested guest calls, among them the
  object renderer (the near clip's emit), the attachment points, effects and
  `rand`.

**Exactness (`DNTTK_NATIVE_DRAW_CHECK=1`).** Each call runs the original,
then the native from the same state. The check compares:
- all main RAM, the scratchpad, the enemy pool, the registers and the GTE;
- since this step, the GPU packets the near clip wrote for the draw, word for
  word. The near clip's host packet cursor is rewound between the two runs
  (new developer `near_clip_packet_cursor` / `near_clip_set_packet_cursor` /
  `near_clip_packet_words`). Without the rewind the second run's packets sat
  further along and every ordering-table link differed.

Level 9, 0, 5 and 13 enemies fighting, then 13 dormant in view, CPU SPEED
150%:

| Run | Exact | Diverged | Skipped (interrupt) | GPU packet words compared |
| --- | --- | --- | --- | --- |
| without packets | 8,420 | 0 | 959 | - |
| with packets | 8,320 | 0 | 891 | 7,332,905 |
| negative control (`DNTTK_NATIVE_DRAW_FAULT=1`, CPU SPEED 200%) | 6 | 3,511 | 184 | - |

**Cycle charge.** The original's own cycles, in proportion to the
instructions the native counts: 1.034 a cycle an instruction (the mean of
1.023 and 1.045 from the two clean runs). That is within about 2% of the
original's charge either way. Under FAST timing a two-term fit gives a
negative base, so it is not used.

**Pictures.** Stills taken 240 frames after loading state slot 5 (60 Hz):
- native on against off: 220,789 differing pixels;
- off against off2: 3,954;
- the original through the native entry (`DNTTK_NATIVE_DRAW=orig`) against
  off: 124.

The amplified difference is a whole-view sub-pixel shift, and the HUD timer
reads 1:50.51 against 1:50.47. The charge's ±2% moved the capture moment by
about a frame; the rendering did not change (the packet check above).

**Speed** (same binary, `DNTTK_NATIVE_DRAW=0` against on, two interleaved
rounds, 20 s windows, 180 Hz, CPU SPEED 150%):

| Level 9 | Off: updates/s, thread | On: updates/s, thread |
| --- | --- | --- |
| 0 spawned | 30.0, 0.50-0.52 | 30.0, 0.48-0.50 |
| 5 spawned (3 near) | 19.1 / 19.7, 0.78-0.80 | 21.1 / 20.5, 0.70 |
| 13 spawned (10 near) | 14.6 / 14.4, 0.97-0.99 | 15.9 / 15.6, 0.87-0.93 |
| 13 dormant in view | 29.9 / 29.8, 0.96-0.97 | 29.6 / 30.0, 0.88-0.94 |

- Host time per call in the check: 534 us original, 338 us native, both with
  the nested object renderer and near clip.
- Vanilla (`run.py --vanilla` lab): `Profile: Vanilla`, no native lines, 0
  native calls.

**Developer switches:**
- `DNTTK_NATIVE_DRAW=0`: off.
- `DNTTK_NATIVE_DRAW=orig`: the original through the entry.
- `DNTTK_NATIVE_DRAW_CHECK=N`: check every Nth call.
- `DNTTK_NATIVE_DRAW_FAULT=1`: the negative control.
- `DNTTK_NATIVE_DRAW_CYC=B,I`: the cycle charge.
- `DNTTK_NATIVE_DRAW_TIME=1`: host time per call.

The cost bound `DNTTK_CROWD_DRAW_BOUND=1` holds the same entry and takes
precedence.

**Next (A1b step 2).**
- Crowd records drawn without the guest object renderer: cached decoded
  meshes and shared poses into the near clip's emit.
- Then A2's GPU stage.
