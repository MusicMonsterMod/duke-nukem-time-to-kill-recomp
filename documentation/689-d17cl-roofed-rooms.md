# 689 - D17CL: a roofed room never shows over a wall

2026-12-24. Done, user-accepted. Modernized, both renderers; Vanilla never had the fault.

## Report and cause

LET THE GAMES BEGIN (level 11), start courtyard (room 1), UI slot 1: a dark box stands on
the wall over the door to the hall (room 3). It is the inside of the hall's ceiling.

- Rooms 2 and 3 are near twins. Room 2 is 6 cells wide with a sharp ridge at y -3328. Room 3 is
  7 cells wide, and its middle cell is raised another 1024, to y -4352. An odd span with a crown
  one cell wide is the game's own convention (note 617, 2.5), so the shape is a design, not a
  defect. The courtyard wall ends at y -3072.
- World faces are single-sided. From the courtyard the near end of the raised strip is
  culled and its far end, 7 cells back, shows.
- Vanilla does not show it: the original draws the hall only through its door. Our over-the-walls
  rule (D17AQ, D17BB) adds rooms that have the sky bit (flags 0x8) and stand higher than the wall.
  The disc sets that bit on this hall although it is roofed all over. From higher up,
  room 2's ridge showed too.

## The rule

A room is roofed when every grid cell with a floor has a ceiling above its highest floor
(`roofed_room.h`). A roof with an outer side counts as a floor on top, so a building made to be seen
from outside is not roofed here. A roofed room is not offered over a wall. It shows through its
openings: those of the camera's room (the portal walk, as before) and those of a yard that itself
shows over the wall, when they face the eye (`roofed_through_openings`). Only rooms the old rule
offered are followed, so nothing is added.

The second part is needed: with roofed rooms simply left out, DUKE HILL's porch (room 28, behind
yard 27) lost the wall seen through its open front.

Roofed sky rooms: DUKE HILL 28; level 6 18; level 8 61; LET THE GAMES BEGIN 0, 2, 3, 4, 5, 7, 24,
31, 32, 39, 40; Challenge 1 5-9. No other room is near the line: HOG HEAVEN 47, a yard, has 12 of
132 cells open.

Developer: `DNTTK_ROOFED_ROOMS=0` restores the old rule. Debug: `open_sky.roofed_skipped`.

## Evidence

- Private copy of UI slot 1, offscreen, rule on and off: the courtyard is clean from the save's view and
  from wall-top height toward both halls, in Polymorph and Classic. Vanilla is pixel-identical before
  and after the change.
- 148 views in levels 1, 6, 11 and 21, from each open yard toward its nearest roofed rooms, near the
  ground and at wall-top height, rule on and off: 54 room lists differ. By eye, what went is the inside of
  roofed rooms; no scenery was lost.
- `test_roofed_room.py`: synthetic and malformed rooms, and every sky room of 21 levels against a
  separate Python reading (dumps are local; CI skips that part).

## Remaining

- From wall-top height in the later yards of LET THE GAMES BEGIN (28, 29, 35) small scraps still
  show: part of room 31's ceiling through an opening, and thin pieces of other rooms.
