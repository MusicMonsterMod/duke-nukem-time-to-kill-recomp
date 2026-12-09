# D17BX - static props' translucent faces depth-tested

2026-12-08. **Done, user-accepted 2026-12-08**. Job:
[D17BX](../jobs/graphics.md#d17bx---level-7-glow-showing-through-the-vats-room-17).

## Report

LEVEL 7 (RESISTANCE IS FEUDAL) room 17, `NAME 7 -23 7687 29940 181`,
hovering among the vats with the jetpack: pale triangles over the vats'
sides. Video `research/screencaps/Video_2026-12-08_00-31-40.mp4`.

## Identification (MEASURED)

Private offscreen lab (`recomp/analysis/d17bw/vt.py`, local), first person,
Duke held at the reported height.

- A near-clip primitive trace (`DNTTK_PRIMITIVE_TRACE`) at the view: the
  pale pixels belong to a static prop face (caller 0x80032288), mesh
  `0x80150464`, GT3 opcode 0x36 (semi-transparent), texture page 0x2669
  (blend mode 3, additive at a quarter), a soft vertical gradient.
- The mesh: a flat 2048 x 1280 sheet (nine vertices in its plane, four
  triangles). Three copies on LEVEL 7, in the window recesses beside the
  room 17 walkway: objects at -1536 6784 27648 (yaw 1024), 1536 6784 27648
  (yaw 3072) and 0 6784 25088. A recess is 1024 deep, 2048 long and 1280
  tall (6144-7424), so the sheet fills its middle exactly.
- Moving one copy's record (position at +4) moved the triangle with it.
- Unified geometry (D17AM2, note 325) draws every translucent scene face in
  painter order with no depth test. The game's slot put the sheet after the
  vat surfaces in front of it, so it showed through them wherever its
  outline fell on screen.

## Fix

Modernized with unified geometry: a translucent face of a static prop (the
game's static prop loop) tests the scene's depth without writing it, as the
held weapon's translucent faces do (D36O). The host's prop glows (D41L,
second texture bank), planar model shadows (D41S), water, sky and the
first-person layer keep their rules. Classic and Vanilla: unchanged.
`DNTTK_PROP_TRANSLUCENT_DEPTH=0` (developer) keeps painter order alone.
Code: `recomp/src/ttk/near_clip.cpp` (Frame `static_prop`,
`prop_test_only`).

## Evidence

- The reported view: the triangles are gone with the rule on, present with
  it off (`research/before-after/D17BX/level7-room17-vats-*`).
- The recesses seen from the walkway: the glow looks the same off and on.
- Every level's start view (26 levels, `ldiff.py`), off against on: under
  0.15% of pixels differ on 21 levels; the rest (1.5-4%) differ only in the
  held weapon's idle sway and level 12's animated floor, which change
  between captures. No surface appears or disappears.

## Follow-up: D53I (2026-12-09)

The rule also took the D53 security TV's glow ring: the TV copy is drawn by
the static prop loop, and the rule checked `poly.foreign` but not
`f.borrowed`. The test-only mode then replaced the second-bank flag, so the
ring sampled retail VRAM and the bezels flickered between live frames and
redraws. The rule now skips borrowed meshes, and a second-bank face keeps
the bank with any depth mode. See [D53I](../jobs/graphics.md#d53i---security-monitors-flicker-ui-slot-12).
