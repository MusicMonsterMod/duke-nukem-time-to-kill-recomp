# D08AK1 - How Half-Life 2 and CS:GO move

2026-12-28. Research for the SOURCE play style (D08AK2, D08AK3). No game code changed, no test game run.
Labels: **verified** (read in Valve's public code or convar lists), **measured** (published by the community),
**computed** (our simulation of the verified rules), **inferred**, **uncertain**.

## Verdict

- Duke's run is not the problem: at eye scale 2938 units/s is 236 Source units/s, between HL2's normal run (190) and CS:GO's knife (250).
- The jump is. Our gravity is 325 Source units/s2 against 600 (HL2) and 800 (CS:GO), and a run jump lasts 1.07 s against 0.51 and 0.73 s.
- Neither game stops at once: both take about 0.4 s after the key is released. CS:GO players counter-strafe because of it.
- Recommended: the Source ground rule with more friction than either game, and today's jump paths played 1.2 times faster.

## Scale

| Scale | Ours | Source | Factor | Our run in Source units |
| --- | --- | --- | --- | --- |
| Eye height (used here) | 797 | 64 | 12.45 | 236 |
| Body height | about 1040 | 72 (hull) | 14.44 | 203 |

The hull is a box, not the model, so the body scale is the rougher one. It makes our gravity look weaker still (280).

## Ground

Each tick, in this order (verified, [gamemovement.cpp][gm]): duck and ladder checks, half of gravity, jump, friction (only on the ground),
acceleration, the move with steps, the ground check, the other half of gravity, landing. A jump clears the ground first, so its tick has no friction.

- **Friction:** the speed drops by `max(speed, stop speed) x friction x dt`. Above the stop speed that is an exponential decay; below it a steady brake to a real zero.
- **Acceleration:** only the part of the velocity along the wanted direction counts. The missing part is added, at most `accelerate x wanted speed x dt` a tick. The opposite key therefore brakes with friction and acceleration together.
- **Directions:** the wanted velocity is clamped to the top speed, so diagonals are no faster. Forward, back and sideways are equal in both games; the `sv_backspeed` setting is not used by the walking code.
- **Turning:** speed across the wanted direction is lost by friction alone. In a steady turn the motion trails the view by about `atan(turn rate / friction)`: 31 degrees in CS:GO and 21 in tuning C at 180 degrees/s (derived).

| Setting | HL2 (verified, [movevars][mv]) | CS:GO |
| --- | --- | --- |
| Tick | 0.015 s ([const.h][ch]) | 1/64 s matchmaking, 1/128 s on many leagues (community) |
| Friction / acceleration / stop speed | 4 / 10 / 100 | 5.2 / 5.5 / 80 ([GOKZ][gokz], [VDC list][cv]) |
| Gravity | 600 | 800 |
| Jump speed | 160 | 301.99 |
| Air acceleration / wish cap | 10 / 30 | 12 / 30 |
| Step height | 18 | 18 ([mapper's reference][map]) |

Public CS:GO lists disagree only in rounding: Valve's wiki drops the decimals (5, 5), GOKZ gives 5.2 and 5.5. The wiki's text calls 5.6 the old acceleration.
The friction constants also depend on the surface; normal floors are 1. The Xbox 360 build doubles the friction floor for a standing player (verified): Valve wanted a shorter slide there.

| Top speeds | Units/s | Source |
| --- | --- | --- |
| HL2 walk / normal / sprint | 150 / 190 / 320 | verified, [hl2_player.cpp][hp] |
| HL2 crouch | a third of the above, 63 | verified |
| CS:GO knife 250, most pistols and light SMGs 240, Desert Eagle and P90 230, M4 225, AK-47 215, AWP 200 (scoped 100), Negev 195 | as listed | measured, [weapon sheet][ws] |
| CS:GO walk key / crouch | x 0.52 / x 0.34 | measured in CS2 ([memorin][me]); older CS:GO values per [CSGODOT][cg] |

CS:GO also scales ground acceleration by the held weapon (`sv_accelerate_use_weapon_speed`). The exact rule is not public; the table assumes top speed times 5.5 (uncertain, mostly for walking and crouching).

### Computed from those rules

| From or to full speed | HL2 normal | HL2 sprint | CS:GO knife | CS:GO AK-47 |
| --- | --- | --- | --- | --- |
| 90 percent / full | 0.12 / 0.135 s | 0.12 / 0.135 s | 0.375 / 0.55 s | 0.375 / 0.56 s |
| Release: 34 percent of full | 0.26 s | 0.27 s | 0.20 s | 0.20 s |
| Release: stop | 0.42 s, 33 units | 0.54 s, 63 units | 0.41 s, 37 units | 0.375 s, 31 units |
| Opposite key: 34 percent | 0.06 s | 0.06 s | 0.08 s | 0.08 s |
| Opposite key: zero | 0.09 s | 0.09 s | 0.125 s | 0.125 s |
| Full speed the other way | 0.21 s | 0.21 s | 0.67 s | 0.67 s |

A published [CS2 guide][ts] with the same settings gives about 200 and 80 ms to 34 percent, and 375 to 405 and 110 to 125 ms to a stop: they agree.
The 34 percent line for accurate fire is a community figure; Valve has not published it. For an AK-47 it is 73 units/s.

## Air

| | HL2 | CS:GO |
| --- | --- | --- |
| Apex | 20 computed, 21 on the [wiki][dim] | 54.7 at 64 tick, 55.8 at 128, computed; 54 and 55 measured ([map reference][map]) |
| Air time on the flat | 0.51 s | 0.73 s |
| Travel at full speed | 145 normal, 180 sprint | 184 knife, 158 AK-47 |
| Crouch jump onto | 56 | 63 to 66 |
| Braking in the air with the opposite key | 0.12 to 0.15 s | 0.09 s |

The wiki's HL2 running jump is 176 between two edges. Our 145 plus the 32-unit hull is 177.

- **Air rule (verified):** the wanted speed counts as 30 at most, but the acceleration still uses the full wanted speed. Forward adds nothing at a run, sideways adds up to 30, and the opposite key brakes hard. Releasing every key keeps the speed.
- That rule bends a jump only while the mouse turns with a strafe key. It is a skill of its own and suits neither a third-person camera nor a stick.
- **While rising slowly (0 to 140 units/s)** air acceleration is a quarter (verified in the SDK; [described for CS:GO][dead]).
- **HL2's jump boost (verified):** single player adds half of the forward speed at takeoff, a tenth when sprinting, limited to 1.5 and 1.1 times the top speed. The correction above that limit can push backward, which is the known fast backward hopping.
- **CS:GO's limits:** hopping above the run speed is off by default, and a landing costs stamina. The knife's 250 falls to 183 after a normal jump and the next jump to 40 units ([GOKZ][gokz], measured). `speed x (1 - 0.05 x landing speed / 100)^2`, recovering at 60 a second (about 0.24 s), fits both numbers (inferred). HL2 has no landing slowdown.
- **Holding jump** does not repeat it in either game; the key must be pressed again. CS:GO has a setting for it, off by default.
- **Ladders:** HL2 climbs at 200 units/s and mounts and leaves by itself at the ends (verified). CS:GO scales its ladder speed by 0.78 (measured list value).

## View and weapon

| | HL2 (verified) | CS:GO |
| --- | --- | --- |
| Eye standing / crouched | 64 / 28 | 64 / 46 ([map reference][map]) |
| Crouch / stand up | 0.4 / 0.2 s, eased | about 0.16 s in CS2 (measured); CS:GO uncertain |
| Field of view | 75 | 90, weapon 60 |
| Camera bob | none: only the weapon bobs | none by default (uncertain) |
| Landing | a roll of 0.013 degrees per unit/s, from 303 units/s in single player: a normal jump gives none | view dip uncertain |
| Mouse | raw input on, filter and custom acceleration off in the current SDK | raw input on, custom acceleration off |
| Steps | the eye climbs at 150 units/s, at most 18 behind | not checked |

The eye sits on the simulated position, with no lag sideways. HL2's weapon trails a turn slightly and catches up at 5 a second; its bob follows the real speed, so it dies with the stop. Weight is shown by the weapon, never by delaying the camera.

## Why ours can read as floaty

| | Ours today | HL2 at eye scale | CS:GO at eye scale |
| --- | --- | --- | --- |
| Gravity | 4043 | 7472 | 9963 |
| Run jump: air time, apex | 1.07 s, 590 | 0.51 s, 251 | 0.73 s, 681 |
| Standing jump: air time, apex | 1.46 s, 1076 | same as running | same as running |
| Air stop / reversal at a run | 0.24 / 0.48 s | 0.12 to 0.15 s to stop | 0.09 s to stop |

- Air time is the clearest measured difference: note 690 already names low gravity, and note 692 gives 322 and 280 ticks for the run and walking jumps.
- On the ground the run takes its speed from the animation (note 691). **Start, stop and reversal times are not in notes 690 to 692.** D08AK3 must measure them first; until then nothing here says how far our ground motion is off.
- First person: note 151's glide low-passes the eye's motion and lets it trail the body by up to 64 units. That hides animation jitter but can feel like sliding (inferred). With a smooth host-driven speed SOURCE should not need it; test the VIEW BOB OFF path first.
- The 0.67 s standing jump of D08AH4 was tried and not kept for MODERN (note 692), so very short jumps are not automatically better.

## Tunings for our scale

A and B are the originals at eye scale, for the demo. They are **not** safe for the campaign: their jumps travel 1810 to 2286 units, ours must reach about 3100 (note 77's gap).

| | A: HL2 normal (sprint) | B: CS:GO knife | C: SOURCE, recommended |
| --- | --- | --- | --- |
| Top speed | 2366 (3985) | 3113 | 2938, walk 624 |
| Friction / acceleration | 4 / 10 | 5.2 / 5.5 | 8 / 10 |
| Stop speed | 1245 | 996 | 1200 |
| 90 percent / full | 0.12 / 0.135 s | 0.375 / 0.55 s | 0.17 / 0.21 s |
| Release: stop | 0.42 s, 410 (0.54 s, 790) | 0.41 s, 462 | 0.24 s, 284 |
| Opposite key: zero | 0.09 s, 73 | 0.125 s, 145 | 0.07 s, 90 |
| Full reversal | 0.21 s | 0.67 s | 0.28 s |
| Jump gravity | 7472 | 9963 | 5822 |
| Run jump: air, apex, travel | 0.51 s, 251, 1810 (2236) | 0.73 s, 681, 2286 | 0.89 s, 590, 3172 |
| Air | 10, cap 374 | 12, cap 374 | 0.20 of takeoff speed per update |

### C as formulas

Per 30 Hz update at a run: friction keeps 0.766 of the speed, or takes 320 units/s once below 1200; acceleration gives up to 979 units/s.
Run both once per 1/300 s tick, as many as the update's `dt`. One step per 30 Hz update shortens the stop to 215 units, so the feel would depend on the update rate.

Continuous, along a line, with `w` the wanted speed: `dv/dt = 10 max(w, 1469) - 8 max(v, 1200)` until `v = w`; released, `dv/dt = -8 max(v, 1200)`.

### Why these values

| Choice | Reason |
| --- | --- |
| Friction 8 | CS:GO's slide exists to punish shooting on the move. We have no such rule, so letting go must be enough: it stops in 0.24 s and 284 units, where CS:GO takes 0.41 s and 462 |
| Acceleration 10 | HL2's own. Full speed in 0.21 s keeps a little weight; HL2's 0.135 s leaves four updates for the run's start animation |
| Stop speed 1200 | 41 percent of the run, between CS:GO's 32 and HL2's 53 (normal run). It gives a definite end, no creeping |
| Acceleration floor 1469 | without it a walk (6240 units/s2) could not beat the low-speed friction (9600) and Duke would not move |
| Jump tempo 1.2 | speed x 1.2 and gravity x 1.44 give the same path in space, so every ledge and gap is met at the same height. HL2 also speeds up at takeoff, by 10 to 50 percent |
| Tempo 1.0 within 0.25 s of a landing | a chain of hops averages the run speed. Jumps spaced just over 0.25 s apart still average up to 16 percent more; there is no build-up |
| Steering 0.20 | today's rule, quicker; keeps third person and stick usable. The cap stays the takeoff speed |
| Original gravity off an edge | nothing speeds up a run-off, so a heavier fall would land short of today |

For the build, try scaling the `dt` that the original flight update receives by 1.2, with the remainder carried over. Velocities in memory, landing speed, fall damage and saves should then keep today's values (inferred).
Risks to test: a run jump sweeps about 118 units an update, about 173 on steroids if that jump leaves at 4330 today (144); clip timing of 98, 103 and 104; ledge catches; moving targets.

If it still floats, raise the tempo toward 1.35. If it slides, raise the friction toward 12. If turning feels icy, more friction helps that too. If starts are abrupt, lower the acceleration toward 7.

### Not to copy

Speed from hopping, the 30-unit air rule, CS:GO's landing stamina, either game's fall damage, HL2's low jump and the crouch jumps it needs, movement inaccuracy, and HL2's crouched eye height.
Our step height (256, note 617) already exceeds Source's 224 at eye scale.

## The suggested values

Friction 5.2, acceleration 5.5 and speed 250 are right for CS:GO, but incomplete without the stop speed of 80 and true for the knife only.
Starting with ground friction is sound. By the test "a need to counter-strafe means too much slide", CS:GO itself fails on purpose, so C uses more friction.
Looking at gravity and air control for the jump is also right; for us gravity matters most.

## Files and checks

`simulate.py` writes `tunings.json` and runs 33 checks: the tick simulation against the closed formulas (within 0.5 percent), the published apexes, the AK-47 times, GOKZ's landing speed, and C's jumps against today's at every distance.
The last group holds by construction and does not replace a test in the levels. Curve columns are named in the file; `today` has jumps only.

## Limits

- Neither game was run. CS:GO's code is not public: its settings are, and its rule is assumed to be the public Source SDK's. Leaked code was not used.
- The current SDK is a later branch than the 2004 release of HL2; the constants match the wiki's older measurements.
- Our jump curves are parabolas from note 690's apexes and note 692's tick counts. The walking jump gives 1643 units of travel where note 690 measured about 1800; the difference is not explained.
- The recommended values are judged on numbers, not play.

[gm]: https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/shared/gamemovement.cpp
[mv]: https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/shared/movevars_shared.cpp
[hp]: https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/server/hl2/hl2_player.cpp
[ch]: https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/const.h
[cv]: https://web.archive.org/web/2021/https://developer.valvesoftware.com/wiki/List_of_CS:GO_Cvars
[gokz]: https://github.com/KZGlobalTeam/gokz/wiki/Modes
[map]: https://web.archive.org/web/2021/https://developer.valvesoftware.com/wiki/Counter-Strike:_Global_Offensive/Mapper%27s_Reference
[dim]: https://web.archive.org/web/2020/https://developer.valvesoftware.com/wiki/Dimensions
[ws]: https://docs.google.com/spreadsheets/d/1WiQCyE3wmlMrDZzJoPGcN_0A-2nO5e3JyTG762RCouc
[me]: https://memorin.app/mechanics/movement-constants
[cg]: https://github.com/sidcarrollworks/CSGODOT/blob/main/reference/research/movement.md
[ts]: https://turbosmurfs.gg/article/how-to-counter-strafe-in-cs2
[dead]: https://gist.github.com/zer0k-z/808bc8bfc494e0bbb5a423c2b1ca6685
