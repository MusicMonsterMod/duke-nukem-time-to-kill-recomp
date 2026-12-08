# D35I5 - Off a climb without the wait

2026-12-08. Done (user-accepted 2026-12-08). Follows D35I3 (note 623, getting on) and D35I4
(note 624); uses the same setting, OPTIONS > ADVANCED > MOVEMENT > LADDER
CLIMBING MODERN.

## The complaint

Getting onto a climb flowed after D35I3, but getting off still dragged: the
step-off at a pole's bottom took about 1.5 s before Duke walked (found in
D35I4), and ladder exits were slow too. The user asked for the D35I3 recipe
on the way off. After the measurements and a design artifact (options A, B,
C for the bottom and the top) the user chose B for both.

## Measured (before)

Offscreen lab (`recomp/analysis/d35i5/exit.py`, local): empty cards, a
private settings copy, the player's files hash-checked by `atlas.Guard`;
fields at 60 a second from the first frame of the exit clip to the first
frame in mode 0 (control). Spots: LEVEL 0 alley ladder, the LEVEL 0 room 68
sewer ladder (top), the LEVEL 0 street pole and chain of the D35I4 playtest,
the LEVEL 2 room 40 wall.

| Exit | Clip | Before | Where the time goes |
| --- | --- | --- | --- |
| Pole, chain bottom | 191 backward | 89-90 | feet down at about 46, then about 44 standing up, hands still out |
| Wall bottom | 197 backward | 74 | feet down at 46, 28 more |
| Ladder bottom | 185 backward | 64 | a slow climb down, about 300 units/s |
| Ladder top | 190 | 100 | keys 0-4 a still hang (48), pull-up 24, stand-up 28 |
| Wall top | 206 (same clips as 190) | 100 | as the ladder |
| Pole, chain top | 196 | about 73 (clip) | keys 0-2 a hang; not reproduced live |
| Letting go | 108, landing 105 | about 70 from 700 up | the shared fall landing; unchanged |

The three bottom step-offs are the floor mounts played backward (the
channel's reverse flag, set by the climb handler at 0x80044378). Side-view
keyframe strips: `recomp/analysis/d35i5/sheet.py` (renders local under
`research/d35i5/`).

## How the original moves Duke in an exit

Read from the code and checked per frame in the lab:

- A body channel (player +0x60, +0x74, +0x88, +0x9c; note 184) holds the
  animation, ticks left, previous and current frame (absolute FRM indices),
  state and the reverse flag. The game advances 11 ticks an update (+0xba).
- In mode 8 the root motion is world motion: each update the handler
  (0x80046e8c: 0x800451a0, turned by 0x80066e34 with the yaw +0x1c plus
  +0x2b4) gives Duke the root translation of the frame being blended into,
  spread over its ticks: forward, the current frame's root; backward, minus
  the root of the channel's previous frame. The first frame also carries the
  change of pelvis offset from the clip before it, which depends on that clip
  (about -21 after the ladder climb, +190 after the wall climb).
- A backward 185 or 191 ends at 0x8004cb68: mode 0, animation 63, state 0,
  reverse 0 on channel 0; the mode-0 handler then picks the walk from input.

## Change (`recomp/src/ttk/climb_exit.inc`)

At 0x800411b8 (after the animation runner, before the model build) and the
player update 0x8005a210 (the surface Duke climbed, remembered while in mode
3, since the object pointer is cleared in mode 8). Modernized with LADDER
CLIMBING MODERN; an exit is recognized by its clip, its direction and the
surface it follows (plain ladder, wall, pole or chain), never by level.

- **Entered at the weight.** On the clip's second update every body channel
  holding it jumps to the first kept key (pole and chain 191: the drop, key 3
  in play order; ladder 185: the last rungs, key 3; wall 197: the drop, key
  3; ladder and wall tops 190/206: the pull-up, key 5; pole top 196: key 3),
  still blending from the climb pose on screen. The motion of what is skipped
  is given over the kept key (smoothstep): the first key's remainder (its
  measured rate over its ticks, so the pelvis change the game chose is kept),
  the skipped keys' roots, and, backward, the difference between the drop's
  own motion and the one the game gives from the climb clip's previous frame.
- **Handed to the floor.** When the feet are down (pole and chain: key 5;
  ladder and wall: key 6) or on the top (key 8; 196: key 6), Duke gets the
  original end of the clip early: mode 0, the idle 63, the channel
  restarted; the height still to come is given at once so he stands where the
  original leaves him. At the bottom the stand-up's step (back from the pole,
  sideways off the wall) is left out; at the top the step onto the floor is
  eased over the first 4 updates. A direction held walks on at once; the game
  blends the pose out of the crouch into the walk or the idle.
- No clip plays faster: keys are skipped and the clip is handed over.
- Not changed: letting go, the floor mounts (D35I3 converts them), the climbs
  themselves, CLASSIC and Vanilla. Developer: `DNTTK_CLIMB_EXIT=original`.

## Measured (after)

| Exit | Before | After | End height (before / after) |
| --- | --- | --- | --- |
| Pole bottom | 89 | 24 | -9736 / -9731 |
| Chain bottom | 90 | 25 | 504 / 509 |
| Ladder bottom | 64 | 29 | -9737 / -9734 |
| Wall bottom (L2) | 74 | 30 | 5545 / 5586, the floor takes him up within 3 updates |
| Ladder top (sewer) | 100 | 30 | -5615 / -5611 |
| Wall top (L2) | 100 | 30 | 1553 / 1553 |
| Letting go (pole, ladder) | 70 | 70 | unchanged |

- S held at the bottom walks back 2 fields after the hand-over, W over the
  top walks on 2-6 fields after it.
- First person stays effective through every exit and after it (same as the
  original).
- CLASSIC unchanged: pole 90, ladder bottom 64, ladder top 100, wall top 101.
- Third-person frames reviewed (`recomp/analysis/d35i5/shots/`, sheets
  `crop-*.png`): the pole drop lands in a crouch and rises into the backward
  walk; the ladder and wall tops pull straight up and over as the original's
  pull-up does, then step off; the ladder bottom climbs down and walks off.

## Tests

- `ttk-controls-test`: new D35I5 group with synthetic clip tables: the pole
  step-off entered at its drop with every skipped motion term, handed over at
  the feet with only the height; the ladder top entered at its pull-up and
  handed over with its step eased; floor mounts, CLASSIC, Vanilla and
  `DNTTK_CLIMB_EXIT=original` untouched. The harness had stopped linking
  after D26N changed `input_take_cheat`'s signature; its stub now matches.
  181 groups pass.
- `python3 -m unittest discover -s recomp/tests/local`: 335 tests OK.

## Limits

- Offscreen only (llvmpipe, dummy audio): how the hand-overs look and feel at
  the player's frame rate is the user's playtest.
- The pole and chain top exit 196 was not reproduced live (the lab pole and
  chain end under a ceiling); its keys come from the clip and the same
  mechanism as 190/206. A save state at a pole or chain whose top leads onto a
  floor would let it be checked.
- Level 7's wall (RESISTANCE IS FEUDAL room 16) was not reached from the lab
  spot; the wall exits were measured at LEVEL 2 room 40.
- With no direction held at the end, Duke settles from the crouch into the
  idle over its long first frame (about 25 fields), under control throughout.
