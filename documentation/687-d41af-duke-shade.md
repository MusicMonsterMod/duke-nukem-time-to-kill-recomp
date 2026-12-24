# D41AF - Duke drawn in the light where he is

2026-12-24. **Done, user-accepted 2026-12-24.** Job:
[D41AF](../jobs/lighting.md#d41af---duke-drawn-in-the-light-where-he-is).

## Report

DUKE HILL (level index 1), UI slot 1, third person: on the ladder between the
cellar and the hall Duke is a solid black shape in a visibly lit shaft, and
his light does not change gradually from the dark area to the light one.

## Cause (CODE, MEASURED)

- Duke's update (`0x80041f38` to `0x80041f78`) sets his brightness byte
  `player+0x1b` to half its old value plus half the light byte (byte 5) of the
  collision entry under him, `*(player+0x48)`. It skips this while his flag
  0x20000000 or the byte `0x800c5684` is set.
- The entry is the floor below him at any distance. On this ladder it is the
  cellar's black floor (y 3072, light 0) for the whole climb, also when he
  hangs level with the hall (floor y 0, light 54). His byte read 0 until he
  stepped onto the hall floor, then 53 within about five ticks.
- One entry covers a 1024-unit cell, so light also jumps at cell edges on
  ordinary floors: 95th percentile 54 to 72 steps of 128 on five levels.
- It is the original's behavior, not a regression.

## Fix (Modernized, game-wide)

`recomp/src/ttk/duke_shade.h` (rules) and `duke_shade.inc` (game side):

- **Floors:** the light bytes of the four cells around him, blended by
  position. At a cell's center the value is the original's. Cells behind a wall
  (`colview::Collision::ray`), without space at his height, or with a floor
  above his chest are left out.
- **Height:** a floor counts in full to 384 units below his feet and not at
  all from 1536.
- **Walls:** what the floors lose goes to the painted corners of his room and
  the rooms its portals open to, weighted by nearness (brightest channel,
  which is closest to the light byte in the calibration).
- **Time:** a fifth of the way each game tick, about 150 ms. At once after a
  load or a teleport.
- **The game's own flashes** (writes its update does not explain) are kept on
  top and fade; a held byte (the teleporter's glow) is shown as it is.

Only the picture changes. The byte is replaced for the length of Duke's own
draw (scene and mirror, body and first-person arms and weapon) and put back,
because the game also reads it to decide what notices him. The redraw workers
get the value with the render state. Vanilla never reaches it.

Developer: `DNTTK_DUKE_SHADE=0` restores the original's light; `duke_shade`
in the `ttk_input` debug reply.

## Evidence

Lab `recomp/analysis/d41ah/` (local), private copies of the save and cards.

| Place | Original | Now |
| --- | --- | --- |
| Foot of the ladder shaft | 0 | falling through 29 toward 13 |
| The save's spot on the ladder | 0 | 47 |
| Ladder top | 0 | 57 to 62 |
| Hall floor | 53 | 54 |
| OBEY OR DIE, a run up the street | 40, 77, 113, 134 in jumps | 50 to 129, at most 4 between samples |

- Matched pictures, old and new: Duke changes, the level does not.
- Written 255 (a flash): shown 255, back to 47 with the game's own fade.
- Vanilla: off, byte as before.
- `tests/local/test_duke_shade.py`: blend, height, walls, easing, flashes.

## Ladders lit by height (second pass, 2026-12-24)

The ladder (type 639, y 0 to 3072) had the same fault: one light, the cellar
floor's 0, for its whole length. The user asked for a gradual change kept
close to the top, because the cellar is meant to be dark.

`ladder_top_light` and `ladder_light` (`duke_shade.h`), `ladder_shade`
(`near_clip.cpp`): a plain ladder's top takes the light of the floors it leads
up to, and that fades to its own floor's light over 768 units (a quarter is
left at 512, nothing at 768). Its mesh has a row of corners every 512 units.
Ladders that lead to no floor, or stand in a room with a flat color, keep the
original's light. Polymorph only; Classic and Vanilla unchanged.

## E to climb down (D41AF1, 2026-12-24)

There was no prompt at this ladder's top. The check used Duke's cell list
(`player+0x220`), which holds the objects of his room and its neighbors; the
ladder belongs to cellar room 65, two openings from the hall (37, 66, 65). When the
list gives nothing, `ladder_far_rooms` (`ladder_top.inc`) tries the plain ladders
of rooms up to two openings away by the same rule, with a clear line to the
climbing place. Checked: prompt on at the top, off at the foot and away from it;
E, down to the floor; E, halfway down and back up into the hall; first person too.

## Limits

- Other objects and enemies still take the original's single floor light.
- The farther search is for plain ladders, not poles, chains or wall panels.
- The map's Duke (D70G) still darkens with the original byte.
- Most corners read for one position: 3,568 (OBEY OR DIE), once a game tick
  and only where the floors do not count in full. Its time was not measured.
