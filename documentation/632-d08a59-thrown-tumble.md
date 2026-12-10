# D08A59 - Thrown pipe bombs and Dynamite tumble and land at natural angles

2026-12-10. Status: Done (user-accepted 2026-12-10). Job:
[D08A59](../jobs/items.md#d08a59---thrown-pipe-bombs-and-dynamite-tumble-and-land-at-natural-angles).
Modernized only; Vanilla never runs it (gated on `input_modernized()` like the
D49E bolts).

## How TTK draws a thrown round (SLUS-00583, read-only)

- The projectile draw loop `0x8006d08c` draws each round through `0x8003177c`
  (round in s3, its model in s2, the type table `0x800c4bc0` +6 naming the
  model in `*0x800ddb18`). For a model round (no type flag 0x200 camera-facing,
  no 0x1000 stretched) it builds the rotation from the three angles at round
  `+0x24` (shorts, 4096 a turn) with `0x8002afe4`, puts the round's position
  (`+4`) beside it and loads the transform with `0x800292a0` (return
  `0x80031900`). The matrix is stored by rows and `0x800292a0` multiplies the
  camera by its transpose (`0x80010d60`), so row r is model axis r in the world.
- Measured (offscreen lab, level 0 street, every frame of a tap): a thrown
  pipe bomb (type 4) has angles 1883,-53,0 on its first drawn frame only and
  0,0,0 from then on, in flight, on every bounce and at rest. Dynamite (12) and
  the grenade (11) are the same. So pipe bombs and Dynamite always fly and lie
  along the world z axis, whatever direction they were thrown: level, and all
  pointing one way. The round record keeps no spin.
- At rest `+0x2c` changes from 4 to -252; a tap bounces in long hops (about
  230 units high) before it stops. The game frame counter is `0x800bcba4`;
  rounds move once per count.
- Models (bounds at model +0x18 min, +0x20 max): pipe bomb 443 x -19..13,
  y 15..48, z -57..81 (a pipe along z, its origin 48 above its underside);
  Dynamite 947 x -14..9, y 20..43, z -67..81; grenade 944 y -189..0 (upright,
  origin at its base; the D08A47 look rewrites the mesh and bounds in place).

## Change (`recomp/src/ttk/thrown_tumble.inc`)

At that transform load, before the frame replay records or substitutes it,
the draw's stack copy of the matrix takes a pose of our own. The round's
record (angles, position, physics, fuse, pickup, detonation) is untouched.

- **Pipe bomb and Dynamite.** On the first frame with travel, the model's long
  axis turns to the throw's heading and the round tumbles end over end about
  its center: the top end leads, 9-32 degrees a frame from the throw's speed
  (a tap about 21, about 1.8 turns a second; a full throw 32), randomized
  +-15% per throw. A floor bounce (falling turned to rising) keeps 40-60% of
  the spin, turns the heading by up to +-35 degrees (eased in at 6 degrees a
  frame) and gives a small roll about the long axis (at most 12 degrees a
  frame); a wall (horizontal travel reversed) reverses the spin at half rate.
  On the ground (still, or two flat frames) the round is laid to the nearest
  lying pose (up to 20 degrees a frame), the roll settles onto the nearest
  face (both cross-sections are about square) and the pose tilts onto the
  floor's slope. The resting heading is the throw's plus the bounces' turns,
  so bombs no longer all point one way.
- **Holy Hand Grenade.** First version (a proposal): upright with a light
  wobble in flight and a rock on each bounce; the user liked it and asked for
  a proper tumble as well. Revision after playtest: it tumbles end over end
  like the others about its center (9-26 degrees a frame, a little slower).
  A big hop keeps 65-80% of the spin and at least 7 degrees a frame. Once the
  hops are small (a rebound under 40 units a frame) or it is on the ground, it
  rights itself to the nearest upright turn (at least 6 degrees a frame, a
  weighted base). Each bounce still kicks the rock (10-16 degrees, at most
  22), which settles it upright. `DNTTK_THROWN_WOBBLE=0` drops the rock.
- **Floor guard.** The floor under the model's center comes from the D41S
  floor grid (`lamp_bake_floor_height`, its height and slope, also available
  to redraw workers). The drawn model is lifted so no corner of its bounds is
  deeper in the floor than the native pose's (without a floor found, on the
  ground only, no lower than the native underside). A tumbling bomb meeting
  the floor rides on its end instead of sinking.
- **High refresh.** The pose advances once a game frame on the live thread;
  the posed matrices are what the D08A58 replay records, so redraw workers
  blend them (a tumble step is at most 32 degrees, well under the replay's
  120-degree cut). The newest frame's posed matrices and offsets also ship in
  the render state (`TumbleView`, 16 rounds) for a redraw with no recorded
  copy.
- Developer: `DNTTK_THROWN_TUMBLE=0` (native pose, A/B), `DNTTK_THROWN_WOBBLE=0`,
  `DNTTK_TUMBLE_TRACE=1` (one line per round per frame: velocity, heading,
  tumble, roll, bounces, floor, offset).

## Evidence

Lab: `recomp/analysis/d08a59/probe.py` (local): throws on private settings
and empty cards, dumps every live projectile record each frame, optional
close-ups of the resting round. Captures in `research/before-after/D08A59/`.

- Tap on the level 0 street, trace: heading -91.7 (thrown along -x), tumble
  21.3 degrees a frame, three bounces (spin 9.1, then 3.7, then 1.9 degrees
  a frame), laid level 4 degrees from rest, floor found (-9088, flat), the
  native underside 6 above it.
- Rest close-ups from three sides, `DNTTK_THROWN_TUMBLE=0` against on: the
  native bomb lies along world z in every view; posed, it lies along its own
  heading.
- Wall throw (level 10, room 19, first person): the bomb shows tilted
  mid-tumble on its way to the wall.
- Full throw with `DNTTK_XF_TRACE`: 328 in-between substitutions of the bomb
  over 165 recorded frames: the redraws blend the tumble.
- Dynamite (trace): tumble 20.3 degrees a frame, four bounces, laid level, roll
  settled. Its fuse runs out before a close-up of the rest pose can be taken.
- Grenade (trace, revision): tumble 20.3 degrees a frame, then 10.7 and 7.8
  after the first two big hops; righting from bounce 5 (107 degrees to
  upright), rocking 21 degrees and settling.
- Vanilla: no tumble lines in the trace; the Vanilla lab runs did not get a
  pipe bomb thrown, so Vanilla rests on the code gate, not a measured throw.
- `python3 -m unittest discover -s recomp/tests/local`: 345 tests OK.

## Not verified / limits

- A sloped floor (the slope alignment is checked by hand, not in game).
- The feel at the player's frame rate, third person close up, gamepad.
- A tumbling bomb's end can still reach into a wall it hits (the native pose
  can too); the floor guard covers floors only.
- The first drawn frame out of the hand keeps the native pose (no travel yet).
- The grenade's tumble and righting need the player's playtest.
