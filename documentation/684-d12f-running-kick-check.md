# D12F - Running kick: the check and the build

## Built (2026-12-23, user-accepted)

The user picked the motion of note 681's option A page. It differs from the check below in one way
that matters: the hips follow the hop, not the run's own bob. That removes the reach limit, so the
boot takes the whole step.

| Part | Where |
| --- | --- |
| Speed | The walking-pace cap (`tp_kick_pace`) is gone; the 35-unit step is skipped at a run |
| Right leg | `recomp/src/ttk/tp_kick_hop.inc`, called from `tp_kick_pose` (`0x800411b8`) |
| Hips | 498 +/- 26 units over the floor, lowest at 223 ms. Added to the root matrix in the scratchpad at the pelvis compose (`0x800b42ec`, ra `0x800988c8` / `0x80097d74`), so Duke's position, hull and camera never move |
| Landing | First update from 133 ms, ankle 240 ahead and 60 to the right, at the floor grid's height; the toe is stored as a world point |
| Planted | Two-bone solve to that point, rolling on the toe up to 60 degrees; lets go 245 behind or when the leg runs out |
| Swing | Up to 235 units of lift to the next landing |
| Fades | 80 ms when he stops, meets a wall or leaves the ground; 350-450 ms at the end of a kick |
| Direction | Travel within about 53 degrees of his heading; otherwise the live run keeps the right leg |

Private offscreen games, player files hash-checked unchanged:

| Check | Result |
| --- | --- |
| Held kick, third person | 2961-3003 units a second (forward, left, right, firing, both styles); was 1000 |
| Held kick, first person | 2963 and 2998 |
| Planted toe drawn against its floor point | 5.2 units at most, 444 checks in levels 2, 9 and 14, including steps, slopes, walls and enemy hits |
| Smallest distance between leg bones | 103 units (71 in the original run) |
| Offline test of the solver at 30 and 20 updates a second | toe moves under 0.5 units; boot down at least 60% of the hit window |

Third person kicks 2.7 times a second, first person 2.1.
On uneven ground the boot sometimes lets go early (at most 1 or 2 in a 2.6 s charge). Several test games launched at the
same instant can collide on a shared mod-state file; a single launch cannot.

D12F1 (2026-12-23, user-accepted): pictures of the kick in a jump, both styles, show the boot
upright. They are in the online page and stay out of the repository, so the tracked copy of the
page shows their captions only.

## The check before the build

2026-12-23. The user chose option A of [note 681](681-d12f-charge-kick-research.md) and asked for a
check of how it can be built. No game code or build changed. Page:
[running-kick-build-plan.html](artifacts/running-kick-build-plan.html).

## Measured in the current build

Private offscreen games, level 2's flat start straight, one run each, about 1.35 s.

| Running | Units a second |
| --- | --- |
| Third person, no kick | 3037 |
| Third person, kick held | 1000 |
| First person, no kick / kick held | 2984 / 2955 |

- The stutter that note 681 computed is real: steps of 22 units, 57 at the forward step, and one
  of 112-130 at every chained kick.
- The pelvis bob of the run (492-551 over the floor) continues through the kick. Today's support
  toe goes from 8 units in the floor to 51 over it, and slides about 22 units an update.

## Correction to note 681

The fixed 485-unit sweep timed by a clock cannot be built. With the boot flat, the longest step is
522 units at the lowest pelvis height, 480 at 505, 357 at 535 and 263 at 551.

Instead, per player update:

1. Landing: first update at or after 133 ms. The ankle goes 120 units ahead of the pelvis, or as far
   as the leg reaches at that height. The toe's world position is stored.
2. Planted: the ankle is solved from the stored point. When the leg runs out, the boot rolls up on
   its toe, to 60 degrees; past that it lets go.
3. Swing: from the lift-off point to the next landing, 60 units of lift, over the time left.
4. The leg is solved in the travel frame and then made local to the kick's pelvis, which takes out
   the angled boot's hip turn. Side offset 60. Blend out as today (350-450 ms).

## Evidence (offline)

Duke's skeleton over his recorded live run (joints agree with the decoded clips 76 and 78 to about
1 degree) at 30 updates a second, and over the decoded run at 20. Both styles, held and single,
started at each update of a stride: 112 cases.

| Check | Worst | Reference |
| --- | --- | --- |
| Planted toe movement per update | 0.3 units | 11-24 in the original run |
| Share of the 133-333 ms hit window with the boot down | 57% (mean 77%) | - |
| Largest support-leg joint turn per update | 74 degrees (30/s), 81 (20/s) | kicking leg 102 and 110 |
| Smallest distance between leg bones | 74 units | 71 in the original run |
| Toe joint under the floor | 7 units, single kick blend out | 8 today |

Redraws blend Duke's world joint matrices with linear translation (note 80), so a toe held at two
updates stays held between them.

## Limits

- Flat ground only. Stairs and slopes need the floor height at the landing point.
- The 50 ms hit pause, walls, release, jumps and sideways or backward kicks are not solved.
- The page's body is a stand-in; the view of Duke's own model is a local render.

## Build order planned then

1. `tp_kick_pace` and `tp_kick_update`: no cap and no 35-unit step for a kick started at a run.
2. Two-bone solver and the planted point in `tp_kick_pose`.
3. Fade to today's kick within 80 ms on slowing, a wall or leaving the ground.
4. Tests of note 681, plus the planted toe logged live.
