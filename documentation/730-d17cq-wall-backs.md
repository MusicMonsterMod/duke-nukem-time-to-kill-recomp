# 730 - D17CQ: no room through the back of a wall

2026-12-31. User accepted 2027-01-01. Modernized, both renderers; Vanilla keeps the original.

## Cause

World faces show from one side only. A room that is taller than the yard beside it has walls turned inward and
nothing on the outside. When the over-the-walls rule (D17CL) offers such a room, its near wall is not drawn (it is
seen from behind), and the inside of its far wall stands in the sky. In LET THE GAMES BEGIN (level 11) these are
rooms 34, 30 and 31, seen from the lava yards 35 and 33.

## Rule

`recomp/src/ttk/wall_backs.h`. A piece offered over a wall is left out when every face of it that is turned to the eye
lies behind the back of an upright wall, a gable or a sloped roof of the rooms under the same sky.

- Each face is asked at five points: near each corner and in the middle.
- Level floors and ceilings do not count as backs.
- A piece whose top is not above the eye is never left out.
- One face alone that continues a wall but is turned the other way (a slip in the level data, such as one tile of
  room 30's shaft) does not bring a piece back.

It follows from the geometry; there is no list of levels or rooms. `DNTTK_WALL_BACKS=0` (developer) turns it off. The debug
port counts the pieces left out as `open_sky.wall_backs`.

## Evidence

- Both reported places, rule on and off, in Polymorph and Classic: the pieces over the walls are gone, the rest is the same.
- 36 views on levels 0, 1, 5, 6, 10 and 28, picked where the rule leaves out the most, several of them above the walls:
  no scenery missing beside the same view with the rule off.
- Ray check on the level dumps, asking every piece from a grid of eyes: on levels 0, 1, 5, 6, 10, 21 and 28 one to four
  pieces a level had any ray that reaches them. Level 11 had 77 of 13,644, many of them pieces of room 30.
- Cost: one wall that covers a whole piece is looked for first, then point by point. Asking every piece took 0.1 to 0.4 ms
  on average on the level dumps. In play at the two reported places a selection of what to draw took 0.26 and 0.67 ms, against
  0.03 to 0.04 ms without the rule (desktop computer; no weaker one measured).
- `recomp/tests/local/test_wall_backs.py`.

## Limits

A sliver of a room that really shows past an edge can be left out with its piece (the ray check above).
