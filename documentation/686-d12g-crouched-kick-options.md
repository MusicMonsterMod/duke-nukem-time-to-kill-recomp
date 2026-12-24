# D12G - Third-person crouched kick: the options and the build

## Built (2026-12-23, user-accepted 2026-12-24): option A, the kneeling boot

The user chose A.

| Part | Where |
| --- | --- |
| Clip 53, pelvis and left leg, last in the pack so that no earlier frame number moves | `LOW`, `low_poses` in `ttk_quick_kick.py` |
| When: animation 178 while the crouch walk owns Duke (CROUCH MODERN) | `tp_kick_low` in `recomp/src/ttk/tp_kick_low.inc` |
| Right leg kneeling: world pose kept, the pelvis shifted about its hip joint | `tp_low_support`, `hop.shift` in `hop_root` |
| Right leg moving: the D12F planted boot with a low step, any direction | `tp_kick_hop.inc` (`hop_crouched`) |
| Chest up to 46 degrees out of the crouch walk's lean, arms and head kept in the world | `tp_low_upper` |
| Firing: the aim owns the chest; the crouch walk's lean is eased to 40 percent | `tp_low_lean` in `crouch_walk.inc` |
| Hit sphere 45 over the hips (60 standing); no forward step | `tp_kick_rise` |

A jump kick that lands in the crouch, or a crouched kick that leaves the floor, changes to the right
kick at once while Q is held. Standing up ends the kick with the 80 ms fade.

Private offscreen games, level 2, player files hash-checked unchanged:

| Check | Result |
| --- | --- |
| Kneeling, held 2.2 s | 6 kicks; right hip, knee, ankle and toe move at most 2.4 units |
| Crouch walk, kick held: ahead / backward / firing | 630 / 630 / 632 units a second (629 with the key held before the build) |
| Low run, kick held | 2949 units a second; standing run and kick 2959 |
| Planted toe drawn against its floor point | 4.5 units at most |
| First contact crouch walking into a spawned enemy, 3 runs each | 95-192 units from the start mark; first person 77-194 |
| Standing and running kicks | clips 51 and 52 as before |

The existing native hop test read an unwritten leg on a kick's first update; it now skips it. The
standing assertions pass on the solver before and after this change.

Not covered: slopes and steps, a real low ceiling, CROUCH ORIGINAL (the kick is still refused there),
and first contact is measured only to about one kick's travel.

## Before the build

2026-12-23. The text below is the state when the options were shown. Page:
[third-person-crouched-kick.html](artifacts/third-person-crouched-kick.html). The online copy adds
offline renders of Duke's own model, which stay out of the repository.

## Today (measured in the current build)

Private offscreen games, level 2, player files hash-checked unchanged. Kick held about 2 s.

| Crouched | Third person | First person |
| --- | --- | --- |
| Kneeling (animation 178) | refused: 0 kicks, no sound | 5 kicks |
| Crouch walking | refused: 0 kicks, no sound | 4 kicks |
| Crouch-walk speed, no kick / kick held | 639 / 629 | 637 / 630 units a second |

`tp_kick_ready` (`tp_kick.inc`) accepts lower animations 63 and 72-79 only, so 178 fails with
reason 5. The kneel already has the left foot forward and the right knee down.

## Options (left leg, the standing kick's key times)

| Option | Boot at the strike, kneeling | Support, kneeling |
| --- | --- | --- |
| A Kneeling boot (recommended) | 295 high, 471 ahead | right leg does not move |
| B Low angled boot | 370 high, 481 ahead, hips turned 40 degrees | right foot steps under him, hips +45 |
| C Rising boot | 471 high, 398 ahead | right leg does not move |
| D Floor sweep | 71 high, swings left to right | right leg does not move |

- A, C and D turn the pelvis about the right hip joint, so the right leg stays put. This needs a
  pelvis offset of up to 17 units sideways and 9 ahead, added as the hop's height is (note 684).
- Moving: the right boot lands by 100 ms and holds its floor point to 325 ms (295 at the low run).
- The crouch walk leans the chest 62 degrees. The raised leg went through the head in a first
  version, so the chest comes up to 2-36 degrees during the kick.

## Offline checks on Duke's skeleton

Kneeling every 10 ms; walk (635 units a second) and low run (2960), single and chained kicks from
8 gait phases.

| Check | A | B | C | D |
| --- | --- | --- | --- | --- |
| Highest point, worst case (crouch hull 704) | 673 | 671 | 696 | 639 |
| Shin center line to chest and head, smallest | 50 | 48 | 39 | 39 |
| Ankle spin about the shin, kneeling, degrees | 2 | 1 | 2 | 5 |
| Planted boot slide per frame | 0 | 0 | 0 | 0 |

The accepted standing kicks keep the shin 98 (angled) and 79 (big boot) from chest and head.

## Limits at that point

- None of the options had run in the game. The moving gait is a simplified copy of the crouch walk.
- Low run: the right leg falls up to 18 units short of its target late in the plant.
- The leg against a drawn weapon, slopes, steps, and sideways or backward crouch walking are not checked.
- The third-person sphere starts at the hip, which is lower in a crouch; first person's starts at
  the eye. The build has to compare the reach of the two.

Local only: `recomp/analysis/d12g/` (`live.py`, `sol.py`, `check.py`, `page.py`).
