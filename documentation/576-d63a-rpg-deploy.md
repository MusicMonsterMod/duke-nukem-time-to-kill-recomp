# D63A - The RPG's deploy in the eye view

2026-11-29. Status: Done, user-accepted: "its perfect, thats it. lock it in and close it out". Stage 2, option B of the stage 1 report
(the user chose option E: B now, a purpose-built Blender launcher later).
Modernized first person, WEAPON SWITCH MODERN only; third person, Vanilla and
WEAPON SWITCH CLASSIC keep the original. Code: `recomp/src/ttk/rpg_deploy.inc`
(new), the deploy state in `recomp/src/ttk/switch_motion.inc`, one call in the
weapon mesh hook and the arm rule in `first_person.inc`, the redraw blend in
`modern_controls.cpp`, the copy's ownership in `near_clip.h` and
`near_clip.cpp`. No framework edit.

## Stage 1 findings (S code, M measured)

Full report: `research/d63a/ttk-findings.md` (local), private artifact page
"Time to Kill RPG Deploy"; references from 18 games in
`research/d63a/references.md`.

- S, M: the RPG (records 8 and 29) is a folding launcher drawn as one of seven
  meshes picked by `player+0x850` (0..6, table `0x800c2790`: meshes 1080-1085
  fold poses, 124 armed; the draw at `0x80035280`). The holster
  (`0x8004f55c`, track 36 backwards) starts the fold with `0x800401c0`; the
  draw end (`0x8005079c`) starts the unfold with `0x8004013c` (with ammo; with
  none it stays folded); `0x800401f0`, called only while a flag is set
  (`0x80042484`), steps one state per game update (33 ms). Firing is not
  gated by it.
- In third person this is the original's overhead ritual (reach over the
  shoulder, lift, the tubes swing forward and lock). In the eye view it was a
  30 Hz flipbook that ran after the draw (armed 517-651 ms from the press),
  its mid-fold meshes spanning the view; the faster Modernized holster ended
  mid-fold, so the next draw folded the rest before reopening.
- M: the fold meshes share no vertex set (no blend between them). In the
  armed mesh 124 (60 vertices) vertices 0-15 and 16-31 are the two tube pods,
  identical to fold state 5's; 32-59 are the block and grips; 16 faces join
  the pods to the block. The muzzle vectors (`0x800c27ac`, x 80 and -240,
  y 0, z 100) put the launch end at y about 0: the y -425 collar is the rear
  (exhaust) end, which runs back past the eye to the screen corners.

## Change

1. **The armed mesh, posed.** In the weapon mesh hook (`0x80033e40` from
   Duke's draw) the eye view draws a guest copy of mesh 124 instead of the
   fold state's mesh: a 0x18-byte header (the drawer `0x80010000` reads byte
   6, `+0x10` vertices and `+0x14` primitives) pointing at its own 60
   vertices and the model's own primitives. Each draw (live and redraw) poses
   the pods for the deploy amount `d`: at 1 the copy is the armed mesh
   exactly; at 0 each pod's rear collar (vertices 0, 1, 4-7, 12, 13 and +16)
   is slid 220 units toward the block and the pod is pitched 16 degrees down
   about a hinge at its launch end (`DNTTK_FP_RPG_DEPLOY_SHAPE`), so the
   tubes sit short and low beside the block. Rest values come from the model
   on first use and again when the model table moves.
2. **The deploy amount** (switch layer value 8, value 7 = owned), stepped
   with the D63 phases on the game's frame step and blended by the redraw
   workers: 0 while hidden and when the RPG is in hand; during the 200 ms
   rise it holds for the first 25%, then extends with a smoothstep and seats
   as the rise ends; the settle adds the lock (6% past, at its peak, then
   back); a drop retracts it in the first 120 ms; fire during the rise
   finishes rise and deploy together within 66 ms. Drawn with no rockets it
   stays at 0 (as the original stays folded) until rockets arrive, then
   deploys over 200 ms.
3. **Direct swaps.** A different gun in hand during a drop (shotgun or
   Gatling to RPG share the holster type and skip the empty hands) now takes
   the new slot and rises as the new weapon; before, the layer kept the old
   slot, so the RPG showed its native fold meshes.
4. **Arms.** The RPG's display arms followed track 36's over-the-shoulder
   reach and swung a glove across the view on direct swaps (also at HEAD).
   They are out of view at rest and while firing (lab: no pixel difference
   with `DNTTK_FP_ARMS=0`), so while the deploy owns the launcher they take
   the hidden path.
5. **Host renderer.** The copy lives in mod memory; the near-clip object path
   left meshes outside main RAM to the original routine (different near
   handling, the gun drawn higher). `rpg_deploy_owns` admits it like the
   DeLorean stand's copy (own vertices, the model's faces).

Developer: `DNTTK_FP_RPG_DEPLOY=0` (the native flipbook, A/B),
`DNTTK_FP_RPG_DEPLOY_FORCE=u` (hold an amount), `DNTTK_FP_RPG_DEPLOY_SHAPE=slide,yaw,pitch,roll`,
`DNTTK_FP_RPG_DEPLOY_LOG=1` (one line per draw), debug `fp_motion.switch.rpg`.

## Results (M, 180 Hz offscreen lab, private card copy; ms from the press)

| Switch | In hand | Armed before | Armed after |
| --- | --- | --- | --- |
| Pistol to RPG | 350 | 651 | 550 |
| Shotgun to RPG | 267 | 584 | 467 |
| Gatling to RPG | 183 | 517 | 383 |

Fire held: the rocket leaves at the same time as before (pistol to RPG 817,
shotgun to RPG 751); the launcher is seated at in hand + 167 ms, before it.
At u = 1 the copy matches the native armed launcher (0.2% of pixels differ,
the HUD clock). Redraws blend the amount between game ticks (log: live 0.54
and 0.87 with redraws at 0.43, 0.50, 0.81, 0.86). Captures:
`research/before-after/D63A/before/` and `after/` (local).

## Tests

- `ttk-controls-test` 174 groups (new D63A group: in hand retracted, the
  deploy during the rise, seated with the lock, the retract in the drop, a
  direct swap, drawn empty, fire, CLASSIC; the posed copy on a stand-in mesh:
  the armed mesh when seated, collars in when retracted, the block unchanged).
- `ttk-input-test`, `ttk-near-test` 16, `ttk-aim-test` 11, Python 294 OK.

## Limits

- Judged from offscreen captures; the deploy lasts about 100-150 ms of the
  rise. Timing and the retracted shape are first-pass and the playtest
  decides them.
- The original's panels (fold states 1-2) are not reproduced: option B uses
  the armed mesh's own parts. Option D (a purpose-built launcher with hands)
  was planned as D63B, cancelled by the user on 2026-11-29 (no action
  necessary).
- Not exercised live: traversal redraws with the RPG, the Incendiary RPG
  (same meshes and slot mapping), rockets picked up while drawn empty.
