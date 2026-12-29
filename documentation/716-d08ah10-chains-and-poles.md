# D08AH10 - Chains, poles and climbing walls with GRAB: AUTO

2026-12-28. Modernized with JUMP MANUAL and GRAB: AUTO or AUTO CLIMB. HOLD KEY and Vanilla are unchanged.

## Cause

With **E** held the original acquisition `0x80055208` takes anything with type flags `0x700`: ladders (`0x200`), poles and
chains (`0x400`) and climbing walls (`0x100`). AUTO only asks for a catch when its own look ahead (`air_grab.inc`) finds a
target, and that look knew plain ladders and ledges only. So chains, poles and climbing walls were never asked for.

## Rules

`pole_grab.h` (what "toward it" means; pure) and `pole_grab.inc` (finds the target). Everything else is the ladder's:
in the air only, reach by GRAB REACH, a clear way, not with fire, aim or crouch, not moving away, the weapon stowed as
before, and the original acquisition decides the catch.

- **Pole or chain:** the push points within 45 degrees of the axis, and its line passes within 120 of the pole's side.
  A wider miss is flying past. Distance counts to its surface.
- **At a corner of its box** (45 degrees between two faces) the original's facing test hangs on rounding. The heading
  is turned 3 degrees to one face, to the other after a refusal.
- **Climbing wall:** as a ladder panel, with panels one above the other taken as one.
- **Just let go of:** that chain or pole is no target until Duke lands or holds another; any other is one at once, without
  the ladder's wait of 12 updates. The panels of a wall wait until the direction is let go or turned off it.
- Duke is drawn in over six updates, where E sets him 225 from the axis in one.

The first build relied on the original's contact field `+0x17c` to skip the one just let go of. The original clears it at the
release, and he caught the same pole again within two updates. The game side now keeps the object itself.

## The objects

From the level data, 39 poles and chains and 24 climbing wall panels:

| Level index | Kind | Type | Count | Height | Bottom over the floor |
| --- | --- | --- | --- | --- | --- |
| 0, 5, 9 | street pole | 160 | 6, 5, 6 | 2923 | 0; one in level 5 hangs higher |
| 0 | pole or chain | 612 | 2 | 9216 | 3072 to the pit, 0 to the ledge beside it |
| 0, 6 | pole or chain | 613 | 2, 4 | 6144 | 0; two in level 6 2033 |
| 5 | pole | 678, 679 | 4, 8 | 5120, 2048 | 0 |
| 6 | chain | 841, 842 | 1, 1 | 3072, 4096 | 0 |
| 2 | wall panel | 756, 757 | 20 together | 1023 each | tiled |
| 7 | wall block, four faces | 882 | 4 | 8192 | 0 |

## Space held into a catch

On a ladder the original's jump (Square) lets go. A Space still down from the jump that caught it was read as that: with
**W** and **Space** held at an alley ladder Duke caught and dropped it 12 times in 194 frames, one update each, moving up to
226 units in one. `pc_input.cpp` now withholds a Space that was already down when he took hold (`climb_jump_spent`) on a
ladder, pole, chain or climbing wall until it is released once. A fresh press jumps off as before. The rule does not depend
on GRAB, so it also covers a catch with **E**.

## Checks

Test games, a representative of each kind, no exhaustive sweep of the final build:

- Direction alone catches from a standing, late and running jump; SOURCE and MODERN, first and third person, stick and keys.
- No catch: flying past, moving away, facing away, strafing, no direction, fire, crouch, walking or running into it on the
  ground, and the one just let go of. A new jump catches it again.
- HOLD KEY: the direction alone catches nothing; with **E** as before.
- Space held into a ladder, a pole and a wall: one catch, he stays on; a fresh Space jumps off.

Not shown in a test game: a leap from one pole to the next. The nearest pair (level 5, 836 apart) is out of reach of a leap
with GRAB AUTO CLIMB and with HOLD KEY and **E** alike; the rule is covered by the native test only.

## After a review

- Letting go of a chain or wall no longer keeps him from a ledge or ladder that is nearer than it.
- The Modernized wall climb runs with the withheld Space too (`wall_climb.inc`); it had left him to the slower original.
- A Space pressed during the mount from the ground (mode 8) counts as fresh.
