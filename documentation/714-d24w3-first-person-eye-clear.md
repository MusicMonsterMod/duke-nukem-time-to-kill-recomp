# D24W3 - The first-person eye stays in open space

Date: 2026-12-28. Modernized, first person only. The report: in level 1's crate
room the view went through the ceiling between the dark doorway and the boxes.

## The place

The crate room is room 47 of level index 0 (read from the level data): x 12288
to 22528, z 70656 to 80896, floor -6144, ceiling -9472 (y grows down). The dark
doorway is room 48, at z 80896, x 14336 to 16384, with its lintel at -7552. The
crate tops are at -7216 and -8240. No face is missing from the level.

## Cause

Measured on every picture drawn, in-between pictures included:

1. The eye sits 294 units above Duke's root, at standing height, whatever his
   body does. When he catches a crate just inside the doorway and pulls himself
   up, his body passes under the lintel and the eye goes up into the wall above
   it, by up to about 330 units. From in there the crate room is drawn as sky
   and black. This is the report.
2. Jumping on the upper crates brought the eye to 14 units under the ceiling.
   The near plane is 16 units away and its corners reach 56 (field of view 120,
   21:9), so it cut the ceiling open.
3. The original camera solve runs after our eye is chosen and could move it out
   again (3 of 2802 game pictures near the room); an in-between picture can go
   past the last game picture's eye.

## Change

`recomp/src/ttk/eye_clear.h` holds the eye in open space, from the level's own
collision, in every level. From the body: up to the eye's height under that
ceiling, across to the eye up to a wall, up again; then 64 units clear of walls,
ceilings and lintel edges, or the middle where there is less room. An eye that
is already clear is not changed at all.

It is applied at three points, all only while the view is fully first person:

- the requested eye (`first_person_anchor`), which comes back smoothly after a
  hold (30 percent per camera update);
- the solved eye (`first_person_solved_eye`), after the original solve;
- the drawn eye (`hold_drawn_eye`, `frame_replay.cpp`), for in-between pictures.

If the root itself is in solid for a moment, the last open eye is the start, for
a quarter of a second at most. For the drawn eye it is Duke's root: letting go of
the ledge at (15084, 81241) hands the camera to the original for one update,
whose eye was in the wall. The death view is left alone. Third person and
Vanilla do not run it. One query takes 1.6 microseconds (measured, level 1).

Developer switches: `DNTTK_EYE_CLEAR=0` turns the rule off for a before and
after comparison; `DNTTK_DRAWN_LENS_LOG=<file>` now also lists first-person
eyes. The debug answer `eye_room` counts `held`, `held_most`, `solved_held` and
`drawn_held`.

## Evidence

A picture is flagged when its eye is outside the level's open space or under 48
units from the ceiling over it. The limit of the rule is 64.

| Check | Pictures | Flagged before | Flagged after |
| --- | --- | --- | --- |
| Crate room, level view, FOV 90, 16:9, 240 pictures, half 1 | 235,448 / 238,263 | 75 | 0 |
| The same, half 2 | - / 263,896 | not finished | 0 |
| Crate room, looking up 55 degrees, FOV 120, 21:9, 60 pictures | 128,849 | not run | 1, see below |
| Crate room, looking down 55 degrees, FOV 120, 16:9, 60 pictures | 127,968 | not run | 1, see below |
| The ledge of those two pictures, again after the last fix (up) | 9,301 / 9,429 | 35 | 0 |
| All rooms of level 1 | 307,900 | not run | 0 |
| Climbable objects in levels 2, 3, 4, 6 to 13 (as the game counts) | 53,590 | not run | 4, all the test's own teleports |
| The game's own 30 Hz pictures, crate room | 2,789 | 3, without the solved-eye step | 0 |

- The crate room run: 922 attempts at doorway, floor grid and crate tops
  (standing, crouching, jumping, running, climbing, kicking).
- The two pictures left were the one-update handover described above. The last
  fix is for that; the ledge run above reproduced the handover and held the eye.
  The large runs were made before that last fix, which only acts when the
  game's own eye is already in a wall.
- 60 pictures looked at, at reduced size (jumps and the doorway climb, FOV 90 in 16:9 and 120 in
  21:9): no sky and no black. Before the change the same views showed both.

- Unit tests: `recomp/tests/local/test_eye_clear.py`, a synthetic level and,
  with the owned disc, random bodies and eyes in every level.

## Limits

- Letting go of that ledge turns the view level in one picture. It did so
  before this change too (measured with the rule off); not changed here.
- The rule knows the level's collision, not moving objects: doors, crates and
  other props can still be met by the eye.
- About 4 of 540,000 random body and eye pairs over all levels still end
  closer than the rule wants (measured, synthetic; none met in play).
