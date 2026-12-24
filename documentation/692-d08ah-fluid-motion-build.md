# D08AH - Fluid motion, as built

2026-12-24. Causes and picked values: [note 690](690-d08ah-fluid-motion-study.md). Modernized only; every setting unset
or at its original value, and Vanilla, take the original path. User accepted 2026-12-24.

## Settings

| Profile key | Variable | Values (MODERN first) | Code |
| --- | --- | --- | --- |
| `jetpack_fall` | `DNTTK_JETPACK_FALL` | steer, drop | `jetpack.inc` |
| `air_push` | `DNTTK_AIR_PUSH` | strong, original | `standing_jump.inc` |
| `standing_jump` | `DNTTK_STANDING_JUMP` | original, quick | `standing_jump.inc`, `standing_arc.h` |
| `high_ledges` | `DNTTK_HIGH_LEDGES` | auto, original | `high_ledge.inc` |
| `grab` | `DNTTK_GRAB` | hold, auto | `air_grab.inc` |
| `grab_reach` | `DNTTK_GRAB_REACH` | long, original | `air_grab.inc` |
| `mantle` | `DNTTK_MANTLE` | calm, quick, flow, nopause, original | `mantle_flow.inc` |
| `play_style` | menu and launcher | modern, classic, custom | `game_menu.cpp`, `player_profiles.py` |

Profile schema 96 (94 and 95 were the first builds; their MODERN profiles take the new values once, a CUSTOM mix stays). Unchanged older profiles become MODERN; changed rows stay and give CUSTOM. The style tables are in
`style_rows` (menu) and `PLAY_STYLES` (launcher); a test compares them. `scheme_aim` keeps each control scheme's own
AUTO AIM, RED DOT and CROSSHAIR. CLASSIC selects CONTROL SCHEME LEGACY.

## How it works

- **Air steering** (`air_drive.h`): one step of `v += (wish * pace - v) * (1 - exp(-2.3 / t90 * dt))`, shared by the
  jetpack fall and the standing jump.
- **Jetpack fall:** the horizontal velocity survives the cut-out, a relight and a launch from a jump. The fall 108 is
  driven in hook `0x8003ebf4` before the original gravity and sweep. Player word `+0x86c` (unused, zero in all 21 level
  dumps) marks such a fall in a savestate.
- **Standing jump 97:** the host moves Duke with the original sweep while he rises and gives the vertical speed of a
  shorter arc with the same apex. Below the takeoff height it returns to original gravity. The global gravity
  `0x800c3d1a` is untouched. The true velocities are back in memory before a savestate can be taken.
- **High jump, reach and grab:** the level's collision columns, crates and ladder panels say what is ahead; a pit or a
  wall in front of a ladder rules it out. The original acquisition `0x80055208` still decides the catch.
- **Pushed at a ledge:** the slow standing jump rises past the hands' band before the weapon is away. The weapon now goes
  away on the approach, and the lowered acquisition tries also run while he rises (tops 96 to 576 over the feet).
- **Quick:** Flow's machinery without the run-up: 0.14 s to the wall with the hands going up, then one 0.34 s pull with the
  way over in its second half. A low ledge (up to 700) takes 0.33 s, and so does a climb out of a hang.
- **Flow:** the host owns the root for 0.30 to 0.42 s; the pose is the original climb clip sampled by the height left.
  Without standing room the original climb plays. The camera eases during the move only.
- **Live settings table:** it held 32 names and the frame block 1536 bytes, with 69 live rows: later changes were
  dropped. Now 128 names and 4096 bytes.

## First playtest change (2026-12-24)

The user's values for MODERN: push 1760 units a second with 90 percent after 0.20 s (was 2350 and 0.28), original
standing jump, QUICK mantle. The other values stay. QUICK jump and FLOW mantle remain as choices.
A second change the same day put GRAB on the key (HOLD KEY) and added CALM QUICK (`calm`), now MODERN's: QUICK's pull
slowed to half way between it and the original. Run at a 1024 ledge or a dumpster with E: 0.95 s (0.29 s to the wall, 0.66 s
pull), then the run goes on; a low ledge 0.58 s, out of a hang 0.66 s. (First tried at 1.01 s and timed in the game there; the final values are covered by the native test.) AUTO and QUICK remain as choices. The table below was
measured with AUTO and QUICK.

| Case | First build | Now |
| --- | --- | --- |
| Standing jump airtime | 0.67 s | 1.47 s (original) |
| Space then W on the flat, travel in the air | 876 to 962 | 2055 to 2121 |
| 1024 ledge, Space then W from 330 to 750, on top | 0.71 s | 0.65 to 0.73 s |
| 1024 ledge, W and Space from 900, on top | 0.71 s | 0.68 to 0.81 s |
| 1920 ledge from 850, W first | 0.71 to 0.93 s | 0.78 to 0.95 s |
| 1920 ledge from 1100 | missed with Space first | 0.90 to 1.02 s, either order |
| Alley ladder from 320 to 950, caught | yes | yes, 0.38 s after the press |
| Mantle 1024 from a jump, control back | 0.40 s | 0.47 s |

## Measured, first build

| Case | Before | Now |
| --- | --- | --- |
| Standing jump airtime, apex | 1.47 s, 1066 | 0.67 s, 1076 |
| Space then W, travel | 546 | 876 to 962 |
| First alley ladder caught from | 320 (E) | 320 to 950 (no E) |
| 1024 ledge, Space press to running on top | 1.92 s | 0.71 s |
| 1920 ledge from 850 | missed | 0.71 to 0.93 s |
| Crate | 3.72 s | 0.84 to 1.02 s |
| Mantle 1024, control back | 1.55 s | 0.40 s |
| Low ledge 383, control back | 0.92 s | 0.33 s |
| Jetpack cut at a run, travel over a 5961 fall | 0 | 4775 |
| Walking and running jumps | 280 and 322 ticks | same |

Fall damage, landing speed and the mantle's sounds match the original. Vanilla was played for the jetpack fall and the
mantle. Airborne scan: 0.04 ms on average; two single spikes of 1.6 and 3.4 ms were not reproduced.

## Limits

- In 120 scripted jumps one automatic grab of 11 was probably unwanted (a low prop, level 0, 5614, 15130).
- A 1024 ledge from 900 with W 0.2 s after Space is climbed on the way down (1.41 s): he meets the wall at the top of the jump.
- QUICK stops at the wall for 0.14 s while the hands go up; first person shows them. Flow slows to about a third of run speed at the wall; first person shows no hand on the ledge.
- An enemy that steps onto the landing spot mid-move is overlapped.
- NO PAUSE under a low ceiling and a ladder behind a pit are covered by native tests only.
- Not tested: a physical gamepad, a full level or campaign pass.
