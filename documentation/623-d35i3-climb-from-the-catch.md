# D35I3 - Climb straight from the catch (walls, poles, chains)

2026-12-06 to 2026-12-07. Done (user-accepted 2026-12-07). Follows D08J10 (note 562), which did this for
plain ladders, and D35I2 (note 232), the new wall climb.

## The complaint

After a grab, climbing walls, poles and chains waited much longer than
ladders before the first climb step. The user asked for the catch's thud to
stay and the wait after it to shrink. After measuring, the user chose option A
(the ladder recipe everywhere), floor mounts that step straight on like the
ladder's, and every climb at ladder pace.

## Measured (before)

Offscreen lab (`recomp/analysis/d35i3/probe.py`, local): empty cards, a
private settings copy, the player's files hash-checked by `atlas.Guard`; W
held through the catch. Fields at 60 a second (the game updates at 30) from the
catch to the first frame Duke has risen 40 units in a climb clip. Spots: the
LEVEL 0 alley ladder, the LEVEL 2 room 40 medieval wall, the RESISTANCE IS
FEUDAL (level 7) room 16 wall, and a LEVEL 0 street pole and the room 31
chain (type 612) from two save states the user made, loaded as private copies.

| Entry | Ladder Modern | Ladder Classic | Wall | Pole | Chain |
| --- | --- | --- | --- | --- | --- |
| Running jump catch | 18 | 54 | 65 (L7), 32 (L2, no 155) | 53 | 54 |
| Standing jump catch | 10 | 56 | 70 | 56 | 56 |
| W + E from the floor | 10 | 66 | 74 | 90 | 90 |
| Wall corner catch | - | - | 31 (D36S hand-off) | - | - |

- The thud is the same everywhere: 11-14 fields, about 230 units down as the
  hands take the weight.
- Walls: 147/148, then the transfer 155 (about 35 fields) into the wall idle
  199; from the floor the mount 197 (74 fields). With
  `DNTTK_WALL_MOTION=original` the level 7 run took 67: the catch and settle
  were original play, the D35I/D35I2 work starts only at 198-205.
- Poles and chains: 147/148, the transfer 154 (about 24 fields) into the
  hang-climb 194; from the floor the mount 191 (90 fields).

## Change

`recomp/src/ttk/climb_catch.inc`, next to `ladder_grab.inc`: once per player
update at the animation update 0x8005a210, and at 0x800411b8 (after the
animation runner, before the model build). Modernized with LADDER CLIMBING
MODERN (the same setting as D08J10); walls also need the modern wall motion.

- **Catches.** 147/148 on a wall (type flags `& 0x700 == 0x100`) or a pole
  or chain (`0x400` without `0x300`) play until the swing bottoms out (the
  root stops going down, from the second update; at most
  `DNTTK_LADDER_CATCH_MAX`, default 10). A wall then goes to its idle 198
  where Duke hangs: the catch already holds him on the climbing line, where
  155 leaves him too, and the D35I2 climb moves him from there. A pole or
  chain goes to the climb step 194 (the rest 192 when W is not held), lifted
  over the settle to where the original's climb starts: 74 below the catch
  height after 148, 117 above it after 147, measured identically on the pole
  and the chain. Only ever up.
- **Floor mounts.** 197 (wall) and 191 (pole, chain) after the floor convert
  on their first update to 198 and 194 at standing height. The original sets
  them after the animation update, so they are also checked at 0x800411b8 in
  that same update and no frame shows the mount pose. The step-offs (191 or
  the wall's exits after the climb) are left alone.
- **No jump onto the line.** The wall idle's first update moves Duke onto its
  own resting line in one step (55-95 units toward the wall here; the
  original's corner hand-off snaps 170). At 0x800411b8 the host measures that
  step, takes it back before the frame is built and gives it again over the
  settle (3 updates, smoothstep), so the original still chooses the line.
- Not changed: the D08J5 pole top mount (154 from E at a pole's top), D36S's
  corner hand-off, plain ladders (D08J10), first-person ownership (all clips
  used are already owned: wall 197-211, pole 191-196), Classic and Vanilla.

## Measured (after)

| Entry | Wall | Pole | Chain |
| --- | --- | --- | --- |
| Running jump catch | 18 (L7), 20 (L2) | 17-18 | 18 |
| Standing jump catch | 10-11 | 10-11 | 10 |
| W + E from the floor | 6 | 10 | 10 |
| Wall corner catch | 18-19 | - | - |

- The thud is unchanged (232 units in 11-14 fields).
- Placement after the hand-over, wall, per update: standing catch 34581,
  34595, 34622, 34636; floor mount 34541, 34566, 34611, 34636; corner catch
  29461, 29475, 29502, 29516 (before: a one-update step of 55-95).
- W released at the catch: the pole and chain rest in 192, the wall in 198.
- First person stays effective through every case (wall and pole actions,
  no fallback frames); third-person frames of the pole catch and floor mount
  reviewed (`recomp/analysis/d35i3/shots/`): the catch drops onto the hands,
  then the knee-up climb starts.
- Ladders unchanged: Modern 10-17, Classic 54.

## Tests

- `ttk-controls-test` (owned EXE, LEVEL00 guard fixture, LEVEL01 and all
  levels): new D35I3 group (wall catch to the idle with its placement step
  spread, wall and pole floor mounts including the late conversion, pole
  catches into 194 lifted, 192 without W, exits and step-offs, ladders and
  ledges, original wall motion, CLASSIC, Vanilla). The suite passes, 178 groups.
- Suite repairs found on the way: the harness did not link since D36P
  (`input_plant_feet` and `audio_trace_get_stats` had no test stubs), and two
  checks still expected pre-D36S behavior (the wall step of 7 per tick, now
  14 at ladder pace; first person on 207-211 at a wall, owned since D36S). The
  D35I catch-perspective loop now sets its clip each pass, since a still wall
  or pole catch hands over within a frame or two.
- `python3 -m unittest discover -s recomp/tests/local`: 330 tests OK.

## Limits

- Offscreen only (llvmpipe, dummy audio): how the hand-over looks and feels on
  the player's display, in both views, is the user's playtest.
- Third-person wall frames were not reviewable (the level 7 camera sits behind
  the frame, an enemy stands in front of the level 2 camera); walls were
  checked in first person and by placement.
- The lift and line offsets were measured on one pole, one chain and two
  walls. A different wall shape that catches Duke off the line is placed by
  the idle's own step, spread out.
- Pole and chain climbing pace (about 640 units a second against the
  ladder's about 740) is not changed here: D35I4 (note 624) authors a pole
  climb at ladder pace.
