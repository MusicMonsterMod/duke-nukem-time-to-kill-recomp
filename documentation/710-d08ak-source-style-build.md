# 710 - D08AK3: the SOURCE play style

Date: 2026-12-28. Status: built, waiting for the user's check. Modernized only. MODERN stays the default.

PLAY STYLE has a fourth choice, SOURCE: MODERN with the footwork and jump timing of Half-Life 2 and Counter-Strike.
It is MODERN plus three rows of CUSTOMIZE STYLE: `ground: source`, `jump_weight: heavy`, `grab: climb`.

Labels: M measured in the game, C read from code, I inferred.

## Why MODERN feels loose

The original moves Duke by his clip's root motion, and its walk and run handlers read the keys only when the clip reaches
its next half (C: `0x80053404`, `0x80053500`; step in player `+0xfc/+0x100`, written by `0x80059db0`). A release runs on at
full speed for 0 to 0.23 s and then stops dead; the shortest tap is a whole stride of 800 to 846 units; an opposite tap commits
a stride the other way (M). A jump winds up first (pose 96), and the landing poses 105 and 94/95 and the run's end 78 take no
press (C, M).

## Ground

`src/ttk/ground_drive.h` holds the rule, `src/ttk/source_move.inc` feeds it. Friction 10 a second on at least 1500 units a
second, then acceleration 14 that only fills up the speed missing along the wanted direction. Run 2938 and walk 624 units a
second, the original gaits' own means. The rule is stepped at 300 Hz, so its result does not depend on the frame rate.

The host works out one step an update and hands it to the original handlers in the fields the clip would have filled, so the
probe, walls, steps, drops, objects and the position add stay the original's. A clip never adds travel; its rate follows the
speed. Whatever holds Duke back in an update is taken off the speed kept. Let go within reach of an edge and he stands.

| At a run, units an update (33 ms) | MODERN | SOURCE |
| --- | --- | --- |
| Start | 0, then 108 at once | 18 46 73 90 98 |
| Let go | full speed for 0 to 0.23 s, then 0 | 81 59 40 24 0 |
| Opposite key | a stride of about 820 the other way | 59, 0, -32 |
| Shortest tap | 800 to 846 units | about 40 units |

The first-person eye stops in the same update as the body (M). In MODERN it trails up to 57 units more.

## Jumps

With JUMP MANUAL a jump goes from any ground state straight to the flight's own animation, in the update that sees the press.
The original's initializer and flight then run as always. A press waits 0.2 s for the ground (MODERN 0.13 s); a press during a
climb waits for its end; Space held jumps again on touch-down.

The press is read as late as possible: the player update looks at what the system has delivered since the last field's pump, for
keys, mouse buttons and pad buttons (`input_jump_late`). The event stays queued and counts once.

Height goes with speed: 1076 from a stand, 590 at a full run, linear between. Speed is kept through takeoff and landing, and
chained hops hold one speed. JUMP WEIGHT HEAVY plays the original flight 1.2 times faster, 1.44 times the gravity over the same
path. A jump higher than the running one falls up to 1.17 times faster still. Air steering adds 26442 units a second, per
second, up to the takeoff speed or 2250, whichever is more.

Three limits keep the reach that of the original:

- **The standing jump was 150 units too high at first.** The original launches from its crouched wind-up and tops out near 1070
  above the floor. An upright start at the same launch speed reached 1232, which would have opened ledges of 1152. The launch speed
  is scaled so that it tops out at 1076 again.
- **At a wall the jump has its full height, whatever the speed.** The original's own clearance probe refuses the running jump
  there and picks the standing one; without this a run at a ledge of about 1000 fell short in SOURCE and not in MODERN.

- **The push in the air is 9 percent weaker (AIR PUSH STRONG, only with the instant takeoff).** Without the wind-up the push starts
  sooner, and the high jump reached 106 to 146 units farther than any MODERN jump at tops of 640 to 1024.

A running jump's speed is raised by 3.5 percent, because whole updates cost the shorter flight a part of its last step.

Farthest distance over all takeoffs, by the height of the far side (M, open floor of level 1, 43 takeoffs a style):

| Height | 64 | 256 | 448 | 576 | 640 | 768 | 896 | 1024 | 1088 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| MODERN | 3237 | 2946 | 2565 | 2165 | 1865 | 1732 | 1567 | 1307 | none |
| SOURCE | 3248 | 2947 | 2546 | 2120 | 1792 | 1675 | 1530 | 1318 | none |

## Where the game differs from the demo's rules

- Hop speed is 3670 units a second, not 3546, for the reason above.
- The climb is not interrupted by a press; the press fires when the climb ends.
- The edge grace is the game's own 14 fields, longer than the rule's 0.067 s.
- Without a push toward the run's direction at half speed or more, the jump is the standing one and gains its speed in the air.
- Drawn pictures follow 30 updates a second.

## Behavior to know

- MODERN will not start a run about 500 units before a deep drop: Duke stands still with W held (M, level 3). SOURCE walks up
  to the edge, and over it.
- A jump keeps the speed he has, so one pressed in the first 0.15 s of a run is shorter, and higher, than MODERN's (M).
- Falls off an edge keep the original's speed and tempo.

## Settings

`ground` and `jump_weight` are new keys; a profile without them reads as `original`, and so does a kept CUSTOM mix. No schema
step of their own. `run.py --ground original|source --jump-weight original|heavy --play-style source`. All live on CONFIRM.
Nothing is written to savestates; a load starts from the step the state holds.

`DNTTK_MOTION_TRACE=1` (developer) prints one line a player update.

## Measured

Press to the first drawn picture with Duke higher (M; pad press at random times, 240 pictures, 14 presses each, the
processor in power saver and other work running, so the values are high for both):

| Median ms | MODERN | SOURCE without the late read | SOURCE |
| --- | --- | --- | --- |
| Standing | 192 to 199 | 87 to 97 | 56 to 84 |
| Running | 130 to 136 | 75 to 97 | 69 to 72 |

Game updates from the press to the lift-off (M; scripted keys, first and third person alike):

| State | MODERN | SOURCE |
| --- | --- | --- |
| Standing, or together with W | 4 | 1 |
| Walking | 4 | 1 |
| First 70 ms of a run | 2 | 1 |
| Running, stopping, counter-strafing | 1 | 1 |
| Crouched, Ctrl held or let go | 8 or no jump | 1 |
| On landing and up to 0.33 s after, key held | 1 | 1 |
| The same without a direction | 3 to 6 | 1 |
| Pressed up to 0.13 s (MODERN), 0.2 s (SOURCE) before landing | 1 after touch-down | 1 after touch-down |
| Space held, updates on the ground between hops | 1 to 4 | 1 |

Running at 240 pictures, the step from picture to picture varies by 0.3 units in SOURCE and 2.9 in MODERN (mean 12.4).
Steroids: at most 193 units an update in a jump; walls hold.

## Later: held jumps started too high (D08AK6, 2026-12-29)

A held jump leaves one update after touch-down. The fall's last step ends up to 146 units over Duke's standing place, and the takeoff added its full height to that: 1154 to 1292 instead of
1076 (measured). `source_hover` takes the leftover height from the floor query the jump makes anyway (from the object's own query when he stands on one), and the launch is that much lower.
The height of what he stands on is `+0x1c8` alone, on the floor and on a crate (measured); `+0x1c4` is how far that is over the floor.
