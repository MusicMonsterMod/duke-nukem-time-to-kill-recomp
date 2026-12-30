# 726 - D08AL: faster walks, the compact jump and JUMP WEIGHT SOURCE

Date: 2026-12-30. Modernized only. Vanilla and CLASSIC are unchanged. User accepted.
Labels: M measured in the game, C read from code, I inferred.

| Row (CUSTOMIZE STYLE) | Values | MODERN | SOURCE | CLASSIC |
| --- | --- | --- | --- | --- |
| WALK (`walk`, `--walk`, D08AL1) | `brisk`, `source`, `original` | brisk | source | original |
| JUMP ANIMATION (`jump_look`, `--jump-look`, D08AL2) | `original`, `source` | original | source | original |
| JUMP WEIGHT (`jump_weight`, D08AL3) | `original`, `heavy`, new `source` | original | source | original |

All are read live. A profile without `walk` takes the first two from its named style; a CUSTOM mix gets `original`. A profile
on SOURCE from before `walk` existed moves from `heavy` to `source` once. No schema step. Nothing is written to savestates.

## Walk speed

One unit of a Source engine game is 12.45 of ours (note 709). BRISK is 1245 units a second (100), SOURCE 1868 (150), the
original 624. The run is 2938.

Modernized walks every way with the forward pair 72/74 (C); 82/83 and 90/91 are CLASSIC's. The way he goes comes from his
travel against his facing. `walk_pace.inc`:

- GROUND SOURCE: the drive's speed is WALK's.
- GROUND ORIGINAL: the original handler still decides when he starts, stops and turns; the length of its step is WALK's.
- The probe, walls, steps, drops and objects are the original's: its probe looks a fixed 275 units ahead, more than any step here.
- The original track 72/74 is played to keep up with the clip shown, so its footstep events (tick 150 of each half) fall on
  the boot as it lands.
- The deeper wade (80/81), swimming, crouching and the jetpack keep their pace. Shallow water is walked at WALK's.

| Units a second (M) | Before | After |
| --- | --- | --- |
| MODERN walk, all directions | 612 to 616 | 1245 |
| SOURCE walk, forward and back | 624 | 1868 |
| MODERN run / SOURCE run | 2917 / 2938 | 2917 / 2938 |

A stick at 40 percent walks at the same pace as the key. The first movement comes 4 (MODERN) and 2 (SOURCE) input frames after the
press, as before. With GROUND ORIGINAL a release finishes the half cycle: up to 332 units in 16 frames with BRISK (M).

## The clips

`tools/local/ttk_walks.py` makes them from the numbers in its tables: eight walks (four ways, two paces), four jumps and four
landings. They are host-only pack entries (group 0xfffe, 101 to 129), appended last; the 28 entries before them are byte for byte the same
(M). The game's own tables never see them, so frame limits and old savestates are not touched. The pack is the same with and
without numpy.

`walk_look.inc` writes the joints of the model just before it is built (0x800411b8):

- A walk goes by the distance he covered, so the planted boot stands still: 1.0 to 1.9 units an update, 3.0 on a diagonal.
  Before: 12.9 forward, 35 aside, 46.6 back (M).
- The hips turn the way he goes, chest and head stay with the view.
- Changes blend over 0.12 s (walk), 0.10 s (jump) and 0.05 s (landing, wind-up), with the phase carried over to the run.
- A weapon arm keeps the weapon's pose; with both hands on it the chest does too. While he aims or fires the whole
  upper body is the original's.
- First person draws the walk's legs only. Eye, hands and weapon do not move with any of this.
- Kick, reach (109), climbs, water, jetpack, backflip and falls without a jump stay the original's poses.

**The model decides where he lands.** The flight's sweep 0x8007a98c takes the lowest joint of the model last built as his feet (player
`+0x10`), and the ledge catches read the hands (C). A new pose alone moved the touch-down by one update (M). So the model is
built once more from the original's pose, kept (`look_body_keep`) and put back before the next update (`walk_look_restore`).

## Jump height out of the walk

GROUND SOURCE ties a jump's height to speed over run speed (note 710). The 1868 walk counted as 64 percent of a run and topped out
at 773 where the 624 walk reached 977 (M): ledges he used to reach would have been missed. `source_jump_share` gives a takeoff out of a
walk the original walk's share: apex 977, 32 updates in the air, 2208 across (before 977, 32, 2122) (M). Runs, a run slowing down and
hops out of a landing go by speed as before.

## JUMP WEIGHT SOURCE

The original flight has 325 of Half-Life 2's units of gravity where that game has 600 (note 709). HEAVY plays it 1.2 times
faster; SOURCE plays it sqrt(600/325) = 1.359 times faster, 7467 of our units. HEAVY's extra pull on the way down (up to 1.17 times for the higher
jumps) is not used: the gravity is one number, up and down, as there.

Steering, the air speed cap and the takeoff speeds stay in the flight's own time with HEAVY's numbers, so the path in space is
HEAVY's and only the clock differs. Over the top the horizontal speed still drops by HEAVY's factor, for the same reason. The speed kept
by a landing or a hop is HEAVY's too (`source_landing`), so chains do not gain. All of it hangs on the flight's time step
`+0xba`, as HEAVY and steroids do; nothing else in the code assumed 1.2 (C).

| From one savestate (M) | HEAVY | SOURCE |
| --- | --- | --- |
| Standing: apex, seconds | 1080, 1.13 | 1080, 1.07 |
| Walking: apex, seconds, way | 977, 1.07, 2122 | 975, 1.00, 2159 |
| Running: apex, seconds, way | 584, 0.90, 3416 | 581, 0.80, 3440 |

Every difference in the way is under one update's step (72 to 152 units). In a chain of held jumps no hop went higher than the first (M).

## Unchanged, compared update by update from one savestate (M)

- CLASSIC, old build and new: walk, run, turn, standing, walking and running jump: no difference.
- MODERN and SOURCE with the original rows: no difference. HEAVY: no difference.
- MODERN and SOURCE runs with the new walks: no difference.
- JUMP ANIMATION SOURCE against ORIGINAL: position, speed and animation the same in every update of all three jumps.

A savestate made by the old build loads (all of the above start from one).

## Checked besides (M unless marked)

- Edges: 16 rooms of level 1, four headings, the same distance with the old walk and the new one. Of the arrivals with the same start (46
  MODERN, 48 SOURCE) none fell in one build and stood in the other. Shorter ways are people and things that move; the old build varies there too.
- Ledges: 14 ledges and objects of level 1, 1024 to 1536 high, jumped at running, walking and standing. HEAVY caught 31 of 42, SOURCE 33;
  MODERN before 31, with JUMP ANIMATION SOURCE 32. No ledge was lost; one object is missed now and then from the same distances in
  either build (14 of 16 before, 15 of 16 after, 12 of 16 with the old walk and the new pose).
- Footsteps: every event of the walk track in five directions falls in the update the boot reaches the floor (0 to 4 units over it).
- Weapons: all ten, walking, firing, aside, back and in the jump, both styles, third person; SOURCE in first person. Hands stay on them.
- Steroids speed up run and walk; the crouch walk (594 to 630), the jetpack and wades keep the original's poses and pace.
- Biggest turn of a boot between two updates: no transition is rougher than before by more than the faster stride; the running jump takes
  36 degrees where it took 63.
- Vanilla: loads and plays (smoke test).
- In the player build: a style and a single row changed with CONFIRM work at once and are saved; death out of a walk and CONTINUE; four jumps into deep water, both styles.
- Read from code, not tried: wall backflip, poles and chains. None of them has an animation the pose code takes.

## Known limits

- Stopping from a fast backward walk, a boot goes up to 72 units into the floor for one update and 45 for some more. The original's own blend into the
  stance does the latter (34 before).
- At a curb (128 high) he is eased up or down over about 5 updates, a boot up to 65 in the floor meanwhile.
- A hit test on Duke between two updates uses the pose drawn, so the new one (C).

## Sources

Tempo, stride and joint ranges of the walks were set by eye and by published gait data: Fukuchi, Fukuchi and Duarte 2018, walking
(PeerJ, PMC5922232, CC BY 4.0) and Fukuchi, Fukuchi and Duarte 2017, running (PeerJ, PMC5426356, CC BY 4.0). None of their data ships; the
tables in `ttk_walks.py` are ours.

## Files and tests

`src/ttk/walks.h`, `walk_pace.inc`, `walk_look.inc`, `source_move.inc`, `ground_drive.h`, `anim_override.cpp`; `tools/local/ttk_walks.py`.
`test_walks.py`, `test_source_ground.py`, `test_player_profiles.py`, `test_ttk_anim.py`. `DNTTK_MOTION_TRACE=1` prints a second line, `[TTK feet]`: both boots, the
hips, the floor and the clip's place.
