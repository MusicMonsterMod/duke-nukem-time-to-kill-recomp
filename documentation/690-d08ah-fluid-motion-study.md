# D08AH1 - Fluid motion study

2026-12-24. Study and browser demo for D08AH2 to D08AH10. No game code changed.
Labels: measured (offscreen runs of the current build, private settings), read (from code),
inferred.

## Causes

| Problem | Cause | Where |
| --- | --- | --- |
| Jetpack cut drops straight down | `jet_eduke_pose` zeroes velocity on all axes (read; horizontal 0 measured). The 108 fall has no `short_fall` and only `jet_fall_grace`, so the air-steer hook refuses it (read) | `jetpack.inc`, `modern_controls.cpp` hook `0x8003ebf4` |
| Standing jump hardly moves with W | The original vertical handler `0x80055b68` applies X/Z only while falling (read); `vertical_cap` is about 800 units/s | `modern_controls.cpp`, D08Z7 block |
| Low gravity feel | Standing jump: 1.37 s in the air for a 1076 apex (measured) | jump 97 |
| Misses from slightly too far back | Ladder, straight up with E: caught at 320, missed at 380 (measured). `ledge_reach_arm` and `ledge_reach_retry` skip jump 97 (read) | `ledge_reach.inc` |
| Pause on top of a mantle | Clip 140 reaches standing height 26 fields before its end, then sinks and stands again; mode 8 ignores input until the end (measured, read) | end handlers `0x8004c7a4`, `0x8004c728` |

## Numbers

| Motion (measured) | Air time | Apex | Speed | Travel |
| --- | --- | --- | --- | --- |
| Standing, W after Space | 1.37 s | 1076 | 800/s, falling only | 567 |
| Standing or walking, direction held | 0.83 s | 463 | 1760/s | about 1800 |
| Running | 1.0 s | about 590 | 2955/s | about 3080 |

| Mantle (measured) | Total | Pause at the top |
| --- | --- | --- |
| 1024 ledge from the ground, 139 then 140 | 1.55 s | 0.43 s |
| From a jump, 148 then 140 | 1.6 s | 0.43 s |
| Low, 134 | 0.9 s | 0.27 s |

140 also hangs nearly still for about 0.2 s before the pull.

EDuke32 (read from `player.cpp`, not played): one horizontal rule for ground, jump, fall and
jetpack; 90 percent of run speed in 0.4 s; friction applies in the air too, so no key slows Duke
down; the cut zeroes only vertical speed. Replaying its jump gives 0.6 to 0.67 s in the air.

## Plan

- D08AH2: save `jet_vel` X/Z before the pose, restore it after, and admit the `jet_fall_grace` 108 fall to
  `manual_air_steer` with its own cap. Do not reuse `short_fall` or `flight_valid`: Space could
  then jump in mid-air. Carry speed through re-lighting too. Classic stays native. As in
  EDuke32, the run key sets the steering pace in the fall.
- D08AH3: velocity writes are not enough while rising; the host must sweep X/Z itself or convert 97 to 98 with its
  vertical speed kept. Respect D08Z6 and D08Z13 at low obstacles and handle walls.
- D08AH4: standing jump only, same apex. Leave 98, 103 and 104 alone: level gaps depend on them. Do not change the
  global gravity `0x800c3d1a`.
- D08AH5: after D08AH3, let 97 use the ledge reach help; then widen the ladder window if still needed.
- D08AH6: hand off beside `climb_exit_late` (`0x800411b8`) when a direction is held: 140 at key 6,
  134 at about key 7; ease in the remaining step (about 220 units) and copy the original end writes
  (`+0x1c4`, `+0x174/+0x178`), which the D35I5 handoff does not. Probe the floor first.
- D08AH8: with E and a direction held at a ledge above the low jump's reach but within the high jump's, take the high
  jump. Found in the demo (model only); measure the same case in the game first.
- D08AH9: D08AH6 leaves the stop at the wall (reach-up clip 139 and the start of the pull). Flow and Vault carry
  forward speed through one move; see the job for the demo's numbers (model only).
- D08AH10: grab in the air by pushing toward the target, without E (tried in the demo).
- D08AH2 and D08AH3 meet in hook `0x8003ebf4`: share one helper. D08AH6 is independent. D08AH7 last.

## Picked values (2026-12-24)

| Job | Values |
| --- | --- |
| D08AH2 | keep speed through the cut; steer; slow down with no key held |
| D08AH3 | push while rising; 2350 units/s; 90 percent of it in 0.28 s |
| D08AH4 | standing jump: 0.34 s up, 0.38 s down, same 1076 apex |
| D08AH5 | ladder reach 500, ledge reach 430 |
| D08AH8, D08AH10 | on |
| D08AH6, D08AH9 | Flow, at its demo time (0.42 s for a 1024 ledge) |

The running jump keeps its arc. These become MODERN itself; CLASSIC keeps the original motion (D19Z14).

## Limits

The demo's ledge reach, ladder pace and body size are stand-ins. Not measured: near misses at ledges, mantles 136 to
138, crates, held fire during a mantle, first person, Classic's cut.
