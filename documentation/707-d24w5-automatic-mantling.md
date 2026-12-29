# D24W5 - Automatic mantling (GRAB: AUTO CLIMB)

2026-12-28. Modernized with JUMP MANUAL only. HOLD KEY stays the default in every style; Vanilla is unchanged.

## What it is

A third value of the GRAB row: profile key `grab`, value `climb`, `DNTTK_GRAB=climb`, `--grab climb`, menu label AUTO
CLIMB. In the air it is AUTO (D08AH10). On foot Duke also climbs a crate or ledge he is kept walking into, with no key.
Profile schema 100: no saved value changes; the number only makes an older build refuse the file instead of resetting
the row.

## How it works

`auto_climb.inc` (the game side) and `auto_climb.h` (when a push counts; pure, tested by itself).

1. The walk and run handlers call the original obstacle action `0x80051cf0`, which climbs when Cross is held. At its entry
   the host runs it once on a saved Duke with Cross lent and puts every byte back (`PlayerKeep`). An answer of 134-139 means
   E would climb here. Nothing else decides what can be climbed, so a place E refuses is refused here too.
2. That contact has to last 6 player updates (0.2 s) with a direction held, Duke turned to the face, the push within 35 degrees
   of square, the stick at 75% or more, and Duke, his floor and the top of the obstacle all still.
3. Then the climb is E's own: holstered, Cross for that one call, taken back before the Action `0x80051890` can use it;
   with the sidearm out, the D08Z8 loan; with another weapon, E's stow first (the request waits while his arms finish), the weapon back after the climb.

The MANTLE styles start from the climb animation, so all of them apply. FLOW's early start, just before the wall, still
needs E: without the key nothing says that Duke wants up until he pushes.

## What keeps him down

| Case | Rule |
| --- | --- |
| Running along, wall slide, strafing past, a slant over 35 degrees | not a contact |
| Backing away, or backing into it | Duke has to face it |
| Fire, aim, holster, kick or use, crouch, Space, jetpack, Grab (push and pull) | no contact, and none for 0.5 s after |
| After the air, a climb or a hang | none for 0.4 s |
| After letting go of a ledge or ladder; a menu, a quick load, a new level | the direction has to be let go first |
| Lift, platform, conveyor, moving block | the count starts again when the floor, the top or Duke moves |
| Switch, door or pickup in front, a ladder top | E would do that instead |
| Ladders and poles from the ground; climbing out of water | not part of it, E as before |

## Evidence (measured, offscreen lab, lightest graphics)

Every crate and ledge edge the level data gives, walked at from about half a block with **W** alone (AUTO CLIMB) and with
**W + E** (HOLD KEY) as the reference:

| Level | Spots | Both climb | Both do not | Not reached by `goto` | Different |
| --- | --- | --- | --- | --- | --- |
| 1 (index 0) | 223 | 111 | 76 | 32 | 4, all of which climbed both ways on three repeats |
| index 6, half | 63 | 40 | 11 | 11 (3 of them in one run only) | 1, AUTO CLIMB climbed |
| index 8 | 95 | 63 | 13 | 17 | 2, both climbed with AUTO CLIMB on repeats |

Median time from the key to the climb 0.57 s (0.2 s of it the push, the rest the walk there); from the face 0.23 s. A sixth of
level 1 in first person and a sixth with the stick: the same result as with E at every spot reached. HOLD KEY and AUTO
with W alone: no climb at 28 spots each, and the original is not asked at all.

- No climb in 15 cases at each of a ledge, a crate, a second box and the dumpster, third person, and at three of them in first
  person: strafing and running past, 45 and 40 degree slants on keys and stick, S away and S backing in, fire, crouch,
  Grab, half stick, a tap. One exception in both views, by design: running along a ledge into another ledge square ahead.
- W held through a quick load and through the pause menu: no climb until it is let go. Lift of DUKE HILL with W held at
  each wall: no climb while it moves.
- Every weapon slot, sidearm return AUTO and NEVER, CALM QUICK, QUICK, FLOW, NO PAUSE and ORIGINAL: climbs, weapon back.
- GRAB changed in the open game by the menu: works at once. Label and texts fit (text audit).
- `ttk-controls-test`, `ttk-input-test`, `test_auto_climb.py`, `test_player_profiles.py`. Vanilla launches and plays; the code is off.
- Cost of one question to the original: average 0.2 to 0.4 ms with other work on the machine, at most once a player update
  while pushing at something; not measured on a quiet machine.

Lab lesson: write the scripted input file whole (rename). A half written one reads as input let go for a frame, which
starts a new input epoch, and a held direction then rightly does not count.

## Limits

- FLOW's run-up needs E. Climbing out of water, and ladders and poles from the ground, need E.
- Duke keeps walking after the climb while the direction is held, so he can walk off the far side of a narrow crate.
- Not tried: a train or a moving platform beside a ledge in play, enemies pushing him, two players.
