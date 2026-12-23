# D17CJ - Upright flat props hold on the wall they stand on

2026-12-23. **Done, user-accepted 2026-12-23**. Job:
[D17CJ](../jobs/graphics.md#d17cj---duke-hill-the-open-bookcase-door-flickers-room-22).

## Report

DUKE HILL (level index 1) room 22, UI slot 1: the secret bookcase door, in its
open state, flickers heavily as the view turns. Closed, it is fine.

## Cause (MEASURED)

- The door is object type 615, mesh `0x8014926c`: six vertices on one plane,
  1024 wide and 1920 tall, no thickness. Closed it stands at z -23044, over
  the opening; open it has slid to z -22024, over the shelf wall of room 22.
- The wall's faces are at x 23552, the panel at x 23549: 3 units behind the
  wall, seen from the room. The original's ordering table paints the panel
  over the wall (Vanilla, and `DNTTK_NEAR_CLIP=0`).
- A flat prop took 4 units of contact allowance (D17BI, note 522), so the panel
  won by 1. Primitive traces give gaps of 3.26 and 3.49 at two headings: room
  and prop are rounded separately before projection, so the gap moves with
  the view. Where it reaches the allowance, the wall wins over the whole
  panel at once. That last step is inferred from the pictures; no trace was
  caught at a losing heading.
- Closed, no wall lies behind the panel, so nothing competes with it.

## Fix (Modernized, game-wide)

`recomp/src/ttk/near_clip.cpp`: `flat_mesh` also reports whether the plane is
upright in the model. An upright flat prop (`sheet_prop`) takes 8 units of
allowance instead of 4, in host pieces and scene-depth packets alike. Flat
props that lie (magazines, mats) and base faces (D17BY) keep 4. Only depth
moves. No per-level data; Vanilla never reaches it.

A survey of the flat props of 12 campaign levels at level start found the
upright ones to be sheets on walls: doors, posters, signs and ladders, mostly
4 to 30 units off the wall.

Developer: `DNTTK_SHEET_PROP_CONTACT=4` restores the old rule (0..16).

## Evidence

Lab `recomp/analysis/d17cj/` (local): private copies of the save and cards,
player files hash-checked unchanged by every run.

- 26 headings, each compared with the panel forced behind (0) and in front
  (16): the old rule shows the wall at 3 (2-3% panel pixels), the new rule
  shows the panel at all (88-100%; the rest is the held weapon's sway).
- The closed door on a fresh level: pixel-identical, old and new.
- Old against new near 17 upright sheets on 9 campaign levels, from both
  sides where there is room: no sheet newly lost or showing through. Several
  first pictures differed by a damage flash or a fall; three places were
  repeated after landing and match but for moving creatures.
- `ttk-near-test` and the local unit tests pass.

## Limits

- Lab views are offscreen, first person; confirmed fixed in play by the user.
- Something thinner than 8 units in front of an upright sheet would now lose
  to it; none was seen.
