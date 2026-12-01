# 586 - D17BF8A: crowd draw path, engineering design

Job [D17BF8A](../jobs/graphics.md#d17bf8a---crowd-draw-path), from
[note 585](585-d17bf8-horde-tier-design.md) sections 6 and 11.8 (the rundown
the user chose 2026-11-30).

Status: closed out 2026-12-01 (user accepted; foundational; the remaining stages continue in D17BF8I). Design and measurements 2026-11-30. Built: a developer cost bound
(section 2), stage A1b step 1, the exact native actor renderer, on in
Modernized (section 6), the near clip's mesh topology cache (section 7) and the horde's redraw stream
(section 8); they need the user's playtest. Labels: **[V]** verified from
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

## 7. The near clip's mesh topology cache (2026-12-01)

`recomp/src/ttk/near_clip.cpp` (`MeshTopology`, `mesh_topology`,
`smooth_model_normals_cached`, `rank_coplanar_object`). Every Modernized
object draw (enemies' joints, pickups, props). No framework or generated
change; Vanilla draws through the original renderer and never reaches it.

**What was rebuilt at every draw.** Two pieces of the object emit depended
only on the mesh, yet ran for every joint of every enemy each frame:
- the weld of smooth model normals (D41H): the corners sorted by view
  position, then the faces listed by welded corner;
- the coplanar search (D17W, D23Y5) over every drawn face, in view space.

**Exact by construction [V].**
- View positions are exact (`near_project`: integer MAC / 4096). Two corners
  share one exactly when R (p - q) = 0, so with a nonzero integer determinant
  of the GTE rotation the view weld is the model-space weld (the smallest
  index of equal model positions, as the sort's tie order gave). A singular
  rotation takes the full path.
- Only which faces are degenerate this draw (the 1e-12 test on world
  positions) can change the face lists: that set is compared at every draw
  and the lists rebuilt when it differs. The sums then run over the same
  faces in the same order, so the normals are bit-identical.
- Coplanar: each mesh keeps the records that could ever be in a pair (model
  normals within sin 0.1, one face's corners within 8 units of the other's
  plane, a quad's whole face and its folded half). A per-draw bound on the
  rotation (Gershgorin discs of the exact integer R R^T: lmin >= 0.01 * 4096^2
  and lmin / lmax >= 0.3) proves no other pair can pass the rule: angles
  shrink at most by lmin / lmax, distances by s3 (comment in the source). The
  unchanged rule runs on the candidates only. R R^T rather than R^T R:
  with the view's aspect on row 0 (R = A Q) it is diagonal, so the discs are
  tight (with R^T R about 60% of draws fell back to the full search).
- Keyed by (list, vertices), checked against a signature of the vertex
  positions, record headers and corner words that `object()` folds in as it
  reads them.

**Check (`DNTTK_TOPOLOGY_CHECK=1`, runs both).** Level 9 room 25, 5 then 8
spawned, then horde mode with 60, CPU SPEED 150%, 180 Hz:

| | Checked | Differing |
| --- | --- | --- |
| smooth normals | 37,625 meshes | 0 |
| coplanar ranking | 37,640 draws (29,146 on candidates, 8,494 none, 4 full search) | 0 |

- Negative control (`DNTTK_TOPOLOGY_FAULT=1`: no weld, no candidates): 151 of
  18,435 meshes differed.
- In 12 levels (433,480 object draws) the original object search accepted
  no coplanar pair at all, so the coplanar half of the negative control has
  no case to catch; the proof and the check stand for it.

**Speed** (a real crowd: horde mode on at the level load, `spawn enemy 57 100`,
100 created and 115 alive, `fighters 1`, CPU SPEED 150%, 180 Hz; real-time
updates a second, the game step times the video frames shown over 60):

| Topology cache | Run 1 | Run 2 |
| --- | --- | --- |
| off | 11.4 | 11.7 |
| on | 11.8 | 12.3 |

- About 4%. The crowd is limited by the host: only 36-38 video frames a
  second pass (the game runs in slow motion), and with the stand-ins' cycles
  not charged as well it still plays at about 11.
- Correction: earlier runs of this session turned horde mode on after the
  level had loaded, so the live cap stayed at 45 and `spawn enemy 57 100`
  created only 19. Their "a standing horde of 100 holds 30 updates a second"
  was a crowd of about 45; withdrawn.

**Developer switches:** `DNTTK_TOPOLOGY_CACHE=0` (off),
`DNTTK_TOPOLOGY_CHECK=1`, `DNTTK_TOPOLOGY_FAULT=1`; counters in
`near_clip_debug_json` `topology`.

## 8. The redraw stream for a horde (2026-12-01)

**The report.** In the user's session (horde mode, `goto 9 room 25`, `spawn
enemy 57 100`) the picture turned to a 4:3 image while the crowd was in view.

**The log.** The 180 Hz redraw workers failed 536 jobs, 532 of them
overflows; redraw-only switched off again and again ("workers behind", 45-72
presents without a redraw). An overflow is a redraw whose GP0 stream passes
the job's buffer, `RW_OUT_WORDS` (`render_worker.c`): 1,048,576 words. Host
vertices take ten words each, and a crowd in view passes it.

**Measured** (lab, horde mode on at the load, real crowds, 6 fighting, a
temporary 4M-word buffer and a peak counter): 1,390,535 words with 100
spawned, 1,591,185 with 200 (stand-ins are drawn at most 256 a frame).

**Fix (framework, `render_worker.c`):**
- `RW_OUT_WORDS` 1M -> 4M words, more than twice the measured peak. The
  buffers are one shared anonymous mapping whose pages are touched only as far
  as a stream reaches, so ordinary scenes (about 220K words at most) use no
  more memory.
- The worker stats JSON gains `words_max` (the longest stream), and the title's
  stats line (`frame_replay.cpp`) now prints the whole JSON (its buffer was 256
  bytes and cut it).
- Patch exported; a pristine pinned checkout plus the patch matched all 105
  files; the 9 CI runtime tests pass.

**Results** (lab, final build, 20 s windows):

| Crowd | Overflows | Peak stream | Fallbacks to live frames |
| --- | --- | --- | --- |
| 100 spawned (before: 1M buffer) | 12-16 | over 1M | 1-11 |
| 100 spawned | 0 | 1,593,258 words | 13, all "workers behind", none from a failure |
| 200 spawned | 0 | 1,451,190 words | 1 |

**Not established.** The 4:3 picture itself did not reproduce offscreen: the
lab's presented-image shots stayed 16:9, and live frames forced on with the
crowd in view (`redrawonly off`) are 16:9 too. In the user's session the
overflows starved the workers before every switch-off; the remaining "workers
behind" switch-offs come from slow redraw jobs (about 40 ms each with the
crowd). The user's retest on the real display decides.
