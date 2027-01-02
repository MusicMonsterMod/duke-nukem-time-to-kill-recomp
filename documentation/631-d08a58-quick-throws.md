# D08A58 - Quick throws, a new pipe bomb from the detonator, smooth thrown objects

2026-12-10. Status: Done (user-accepted 2026-12-10). Job:
[D08A58](../jobs/items.md#d08a58---twitchy-throws-for-pipe-bombs-dynamite-and-the-holy-hand-grenade).
Modernized only; Vanilla is unchanged (it never runs these paths and never
runs the high-refresh redraws).

## Measurements

Lab: `recomp/analysis/d08a58/` (local). TTK runs offscreen on private settings
and empty cards, level 0's start facing 270 (an open street), `dnstuff`.
Times are from the fire press to the thrown object leaving the hand (the hand
empties during the throw track), on the game's monotonic clock
(`DNTTK_THROW_TRACE`). Duke 3D: the D10H1 instrumented EDuke32 lab copy
(private home and save copy; per-tic kickback, weapon and `HEAVYHBOMB` sprites
added for this job), 30 tics a second. Duke is about 1040 TTK units tall
(corrected by note 734: 819 as he stands, about 882 straight);
Duke 3D's eye height is 608 Build units (38 << 8 z), so ranges are also given in
Duke heights.

| | Tap: press to release | Full hold: press to release | Ready again (tap) | Tap range | Full range |
| --- | --- | --- | --- | --- | --- |
| Duke 3D pipe bomb | 12 tics, 412-427 ms | 6 tics held at frame 6 (full distance after 6 tics; longer only delays) | remote at tic 20 (685-694 ms), raised by about tic 30 | 2378 Build (about 3.7 heights) | 5834 Build (about 9) |
| TTK Original pipe bomb | 1219-1225 ms | 1318 ms (a full charge throws by itself at about 0.58 s) | 1734 ms | 365-1379 (charge 0 or 93 by timer phase) | 8078 |
| TTK Original grenade / Dynamite | 1170 / 1219 ms | 1286 / 1287 ms | 1910 / 2259 ms | 362 / 869 | 3807-4715 / 7559-7793 |
| **TTK Modern pipe bomb** | **336-352 ms** | **770-785 ms** | **891 ms** | **3434 (about 3.3 heights)** | **8101-8143** |
| **TTK Modern grenade / Dynamite** | **336-401 / 336-386 ms** | **753-784 / 761-785 ms** | **1043 / 1324 ms** | **3107 / 3452** | **4633 / 7616** |

Crouched (Ctrl held): a hold throws with track 41 (Modern 565 ms, Original
1105 ms). A crouched tap does not throw in either mode; that is the
original's rule, not changed here.

## How TTK throws (SLUS-00583, read-only)

- Held throwable: the handler `0x8004dea4` runs the throw check `0x8004dc74`
  (charge `+0x24c` = 4.67 x the timer `0x800d2650` since the press, at most
  700; release or a full charge throws). It returns track 42 (charge up to
  400), 41 (longer) or 43 (jetpack); the pipe bomb case also counts the bomb as
  live (`+0x254` + 1).
- Arm tracks: channels 1-3 (`player+0x74`, `+0x88`, `+0x9c`, 0x14 bytes:
  animation, ticks left, previous frame, current frame, state, reverse). The
  runner `0x80059db0` blends previous to current frame; about 300 ticks a
  second. Clip ids per animation and channel at `0x800c2d64`; ANM at
  `0x800d8328`, FRM pointer at `0x800d8324` (with the D08K animation pack it
  points into mod memory, 0x80faf3c0 measured).
- Throw clips (DB00): 42 = 13 frames of 40 ticks, release event 0x8 as frame 8
  ends; 41 = 12 frames of 30, frame 7; 43 = 8 frames of 60, frame 5. The
  release `0x8004e6a0` spends one, launches the object (`0x8003c500`, charge
  and fuse as arguments) and for the pipe bomb puts the detonator in hand
  (equipment 1, item 0). No other events in the wind-up frames.
- Selection: the draw's completion for weapon 12 (`0x8004e624`) gives the
  detonator while bombs are live, unless `+0x228` bit 0x10 is set (then a bomb,
  and the bit and the detonate flag are cleared).
- Detonation: a detonator press sets `+0x224` bit 16; each live bomb
  (`0x80070ab0`) explodes at once when it is the last one, otherwise after a
  delay of `(count << 7)` plus a random part, so several bombs go off within
  about 0.5 s. Already the original's: one press sets off every thrown bomb.

## Changes

1. **Quick throws** (`recomp/src/ttk/throw_feel.inc`, from the upper-track
   runner hook in `modern_controls.cpp`). At the throw's first update, for
   Duke's pipe bomb, grenade and Dynamite (equipment 2, weapon 12-14, tracks
   41-43, all three channels on their first frame and coming from a pose
   outside the clip), the current frame of the three channels moves to the
   first frame that leaves 60 ticks (200 ms) before the release frame ends: 42
   frame 7, 41 frame 6, 43 frame 5. The previous frame stays the rest pose, so
   the arm blends straight into the late wind-up at the clip's own rate:
   native frames re-routed, no clip played faster (D08J10). Refused when a
   skipped frame carries an event or the channels' frames differ. Developer:
   `DNTTK_THROW_FEEL=original`, `DNTTK_THROW_LEAD` (ticks).
2. **Tap distance.** In the same step a charge under 280 is raised to 280 (40%
   of 700, Duke 3D's tap-to-full share): a tap lands about 3 Duke heights
   away instead of 0.35-1.3. Holds above 280 are untouched. Developer:
   `DNTTK_THROW_TAP` (0 = original).
3. **6 from the detonator draws a new pipe bomb** (`shortcuts.inc`, the D08A37
   queue). With the detonator in hand and bombs left, a 6 press queues weapon
   12 marked as a new bomb; serving it sets `+0x228` bit 0x10 with the request,
   so the original draws a bomb. 6 from that bomb goes on to the grenade, then
   Dynamite, then 12 again (the detonator while bombs are live, as before).
   Throwing the bomb returns the detonator, and one press sets off every bomb.
4. **One overarm throw** (revision after playtest). The short throw 42 is an
   underhand bowl: its bomb leaves about 110 units above Duke's feet, and with
   the back-swing skipped most of what shows is the follow-through lifting the
   arm overhead, so the pipe bomb seemed to leave underarm from an overarm
   throw. Modern plays the overarm throw 41 for every throw on foot: at the
   same first update the three channels take animation 41, its frame 6 and
   that frame's ticks. The bomb leaves at about 375 units (shoulder height in
   third person); the distance is still the charge's. Tap release 269-318 ms
   (pipe bomb 318, grenade 286, Dynamite 269-318), full hold unchanged (770 ms,
   7805 units). Developer: `DNTTK_THROW_TAP_CLIP=original` keeps 42.
5. **Thrown objects draw smoothly at high refresh** (`frame_replay.cpp`). The
   projectile loop `0x8006d08c` draws rounds through `0x8003177c`, which
   loads one transform (return `0x80031900`, the round in s3). No object draw
   names them, so the load fell under the previous object's key, usually Duke
   (never blended), and a thrown bomb stepped at the game's 30 Hz; looking
   down, Duke's legs are drawn, so it happened most then. Model rounds (type
   flags `0x800c4bc0` without 0x200 camera-facing or 0x1000 stretched) are now
   keyed by their pool record. The 1536-unit step gate still drops a reused
   record or a fast round (bolts fly 2000 units a tick). Lab: the bomb blended
   on every frame pair but its first out of the hand (a turn over 120 degrees),
   redraw workers substituting 2-3 in-between positions per game frame.
   Developer trace `DNTTK_XF_TRACE`.

## Evidence

- Timing table above (Modern and `DNTTK_THROW_FEEL=original`, one build).
- Scenario: throw, 6, throw, 6, throw, detonate: three bombs live, each 6
  drew a bomb (`weapon_switch.bombs` 2), one press: all three exploded (the
  first at once, the rest within about 0.5 s), then a bomb was drawn.
- Frame strips, first and third person, Modern against Original: the arm
  rises into the late wind-up and throws; Original spends about a second in
  a crouched wind-up first (first person: the arm lowered out of view).
- `python3 -m unittest discover -s recomp/tests/local`: 345 tests OK.

## Not verified / limits

- Gamepad and jetpack throws (track 43) were not run; they take the same
  paths.
- The bombs' staggered detonation is the original's; Duke 3D's go off within
  about 0.1 s.
- A crouched tap still does not throw (original rule); a possible follow-up.
- Feel needs the player's playtest at the real frame rate.
