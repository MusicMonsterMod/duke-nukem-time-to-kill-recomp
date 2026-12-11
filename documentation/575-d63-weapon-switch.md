# D63 - First-person weapon switching

2026-11-28. Status: Done, user-accepted. Modernized first person only; third person
and Vanilla unchanged. Option: OPTIONS > GAMEPLAY > WEAPON SWITCH, MODERN
(default) or CLASSIC (profile schema 85, `run.py --weapon-switch`,
`DNTTK_WEAPON_SWITCH`; Vanilla always classic). Code:
`recomp/src/ttk/switch_motion.inc`, the transition speed hook in
`modern_controls.cpp` (`0x80059db0`), the weapon mesh scale at `0x80033e40`
and the placement in `first_person.inc`. No framework edit.

## Report

User (2026-11-28): the weapon transitions made the weapons appear to swell in,
an odd look the user had not seen in any other game, and some transitions
were far too long; the new gun should appear in under 500 ms.

## Cause (S, code; M, measured)

- The original draws the held weapon at `player+0x856` (4096 = full), loaded at
  `0x80035308` as `0x80033e40`'s scale. `0x8003f1a4` steps it by (frame step
  `0x800d21fc` x `0x28f5`) >> 10 per update: down while a holster track plays
  backwards (`+0x7e` = 1), up while a draw plays forwards. The swap
  (`0x8004e518` for throwables; guns at their draw start) sets 0x400.
- M: the shrink only reaches 68-78% (Vanilla 58%); long guns (Shotgun, Energy
  Weapon, Crossbow, Gatling, Freezer) appear at 25%, grow to 52-60% and jump to
  full when the draw track ends (`0x80050628`, `0x80050768` set 4096). Pistol,
  RPG, knife and throwables never change size. Vanilla shows the same pops.
- In the eye view the seeded weapons (slots 4-11) keep their firing pose
  through the switch clip (`display_pose`), so the only motion on screen was
  the size change.
- M: press to new gun in hand 434-751 ms, ready 634-901 ms; most switches held
  333 ms of empty hands (anim 1 forward, 18-20 fields) between the holster and
  the draw. Measurements: `research/d63/ttk-measurements.md` (local).

## Research (local, clean room)

Behavior and timing only, no code taken (reports in `research/d63/`, private
artifact page "Time to Kill Weapon Switching"):

| Game | Put away | Draw | First shot | Motion |
|---|---|---|---|---|
| Quake, Alkaline 1.2 (measured), System Shock 1 | none | none | same frame | instant swap |
| Half-Life | none seen | 500 ms median | 500 ms fixed | rises from below, unwinds tilt, ease-out, 1.5-5 degree overshoot |
| Quake III | 200 ms | 250 ms | 450 ms | swings down-right, rises from bottom right rotating in |
| Doom 3 | about 220 ms | 584 ms | about 660 ms | nose-down drop, rise from low left, 1-9 degree overshoot |
| System Shock 2 (measured) | none | about 0.6 s | about 0.8 s | linear rise with pitch-up |
| Quake II, Hexen II | 0.3-0.5 s | 0.4-1.0 s | after the draw | authored drop and rise |

None scales the weapon. User decisions: motion plus a faster switch; a short
put-away; one shared curve with a weight factor; then the lock-in (170 ms
put-away, rise from low right rotating in, subtle settle, fire as soon as in
place, a new choice during the rise sends the gun back down, holstered draws
the same, throwables new motion for switches only, automatic holsters faster
in two steps, an OPTIONS toggle).

## Change (Modernized, eye view, WEAPON SWITCH MODERN)

1. **Full size.** The eye-view weapon mesh is drawn at 4096 times the slot's
   display scale; `+0x856` is untouched and still drives third person.
2. **Switch pose** (`switch_tick`, once per player update at the `0x8005a210`
   entry, the game's frame step as clock). A pose about the grip in the D36N
   convention, added with the motion layer so the arms and wrists follow:
   - Away: any upper track (6, 7, 13, 21, 22, 30, 31, 36, 40) played backwards
     with the weapon drawn. 170 ms ease-in from the current pose to (pitch -40,
     yaw -8, roll -6, x -40, y 430, z 40): below the view, nose down, swung in.
   - Hidden: equipment not 2. A throw (equipment drops without a holster while
     a throwable is out) marks the next draw of the same throwable native.
   - Rise: equipment 2 again. 200 ms ease-out from (pitch -35, yaw 20, roll 14,
     x 130, y 400, z 40), low right; fire held during the rise restarts it from
     the current pose at 66 ms, so the gun is in place before the first flash.
   - Settle: 120 ms x weight, 3 degrees muzzle up and 6 units high at the peak
     divided by weight (Gatling and RPG 1.25, pistol, knife, axe, throwables
     0.8); a shot (flash bit, player word 0 bit 3) ends it.
   - Any holster during a rise or settle starts the drop from where the gun is;
     any non-holster state with the gun in hand during a drop brings it back up.
   Published in `RenderState::fp_switch` and blended by the redraw workers like
   `fp_motion`.
3. **Faster tracks** (`switch_track_factor`, the larger of it and the existing
   rules in the transition hook; the original runner and completion handlers
   run every event):
   - holster asked for by the player (flag 4, no E stow pending): pistol family
     (6, 7, 13) 1.5x, other guns 3x (shotgun holster 20 to 10 fields);
   - empty hands (anim 0 or 1, equipment 0) in a switch: 4x, keyed on the drop
     because `0x8004d8a0` clears flag 4 at the holster end; 4x is the existing
     ceiling (8x left the upper body stuck, D08J6A);
   - every gun draw (equipment 2, forward): 21/22 2.5x, 36 2x, others 1.5x.
     Throwables reach equipment 2 only when their draw ends (the ignition,
     D08A12), so their redraw after a throw keeps the existing rules.
   Holsters the game starts itself (E stow, ladders, mantles) keep their speed;
   their redraws get the draw factors and the rise (lock-in item 8, step 1).

## Results (M, 180 Hz offscreen lab, private card copy; ms from the press)

No fire held (`runs/after2nofire`; before `runs/nofire180`):

| Switch | New gun in hand before / after | Ready before / after |
|---|---|---|
| Pistol to Shotgun | 601 / 350 | 901 / 484 |
| Shotgun to Pistol | 751 / 334 | 884 / 434 |
| Shotgun to Gatling | 434 / 267 | 634 / 434 |
| Pistol to RPG | 567 / 367 | 801 / 501 |
| Pistol to Energy Weapon | 601 / 350 | 901 / 484 |
| Pistol to Freezer | 567 / 350 | 767 / 484 |
| Pistol to knife | 601 / 350 | 767 / 484 |
| Pistol to Pipe Bomb | 617 / 350 | 784 / 484 |
| Slot 6 cycling | 284 / 167 | 484 / 334 |

Fire held from the press (`runs/after3fire`; before `runs/m180`), first shot:
Pistol to Shotgun 1368 / 984, Shotgun to Pistol 1201 / 784, Shotgun to Gatling
1034 / 851, Pistol to RPG 1134 / 817, Energy Weapon 1285 / 901, Freezer
1185 / 918, Gatling to Pistol while firing 1101 / 851, Pistol to Shotgun while
firing 1368 / 1034. The holstered draws are within one field of before (left
click 400 / 417, Scroll Lock 484 / 501). With fire held the old weapon's shot
finishes first (D08A37), so the new gun is in hand at 450-534 ms there.
The shot after ready still waits for each weapon's own fire start (Shotgun
about 330 ms, Energy Weapon charge); that is D10H's.

A first round held fire off until the rise was in place; that made the left
click holstered draw fire 150 ms later (the original queues the shot during its
draw), so it was replaced by the quick finish.

Captures: `research/before-after/D63/before/` and `after/` (local).

## Tests

- `ttk-controls-test` group D63 (173 groups): full size, drop curve, request
  only holster factors, empty-hands 4x keyed on the drop, rise from low right,
  quick finish on fire, settle, a turn back during the rise, the native redraw
  after a throw, CLASSIC, third person and Vanilla.
- `ttk-input-test`; Python 294 OK (new `WeaponSwitchTest`, schema 85).

## Limits

- Follow-up backlog job D63A: the RPG's own draw and holster animation
  (track 36), research then modernize.

- Not exercised live: traversal redraws (ladder, mantle, E, water, jetpack) and
  switching while swimming or flying; covered by the generic draw path only.
- The faster holster before a traversal (lock-in item 8, step 2) is not built:
  to be added one traversal type at a time, each against its regression routes.
- Tuning values (offsets, angles, timings) are first-pass, judged from offscreen
  captures; the playtest on the real display decides them.

## D63C - the throwables' hand-off (2026-12-10, Done, user-accepted)

Report: switching to or from the slot-6 throwables, the incoming item was
well up right after the outgoing one's last lowered frame. Measured causes
(lab `recomp/analysis/d63c/`, local):

- Throwables and guns swap directly (no empty hands) at the end of the
  holster; the 3x holster factor ended a throwable's holster (track 40
  backwards) 100 ms into the 170 ms drop, and the new item rose from that
  pose. Guns swap at about 167 ms and were unaffected.
- The detonator (equipment 1) had no drop: its native put-away played.
- Clip 40 (throwable draw and put-away) swings the arm far above the one-key
  hold clip 39, and the channel blends from clip 40's last frame into 39 over
  about 8 ticks.

Change: the throwables' requested holster is 1.5x (swap about 200 ms in); a
direct swap before 90% of the drop hides the new item for 83 ms and raises it
from low right; the detonator drops on track 40 backwards (detonating is
track 44, native) and rises on a draw after a drop; through those drops and
rises and the clip 40 blend, the eye-view hand holds clip 39's key
(`animated_weapon_channel_live`). `DNTTK_FP_SWITCH_HOLD=0` gives the native
clip (A/B). Throwable to gun: in hand 260-320 ms, in place 460-520 ms (about
100 ms more than before, the empty beat). Throws and detonations keep their
native redraw. Matched frame strips: `research/before-after/D63C/` (local).

## D36U - the Shotgun's support hand in a switch (2026-12-10, Done, user-accepted 2026-12-11)

Report: switching into the Shotgun (from 2, 4 or 1) showed for a frame or
two a lone right hand, then the left hand stretched away from the gun.
Measured (lab `recomp/analysis/d36u/`, local): the Shotgun's draw clip 21
(and 22) is the third-person draw, left hand at Duke's side; D36N's support
hold (clip 20 key 0) covered only the ready, fire and pump clips and faded
in after clip 20 began, so during the rise the support wrist was 510-640
units from the right hand (ready 338). Change: in a modern switch the hold
is full on clips 21 and 22, in the update and in the draw. Result: 337-359
units through every measured draw and put-away. A/B
`DNTTK_FP_SWITCH_GRIP=0`. Other two-handed weapons measured unaffected.

Round 2 (2026-12-11): the right-hand flash on switches through empty hands
was Duke's native unarmed right glove reaching over the shoulder for the next
gun, 38-110 units from the eye, for a tick at the empty-hands 4x; after a
put-away the hands also crossed the near plane on their way to rest. In a
modern switch the player asked for, the native empty hands are now hidden at
the eye from the drop to the next draw and until they settle after a
put-away (flag in `RenderState::fp_switch[9]`); throws keep their own. The
hidden phase publishes the rise's start pose.
