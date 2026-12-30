# D10H10 - Buffalo Rifle and Crossbow fire at once after the press

2026-12-29/30. Status: implemented, waiting for the user's playtest. Earlier
notes: [390](390-d10h4-shot-on-press.md) (WEAPON FEEL),
[391](391-d10h6-duke3d-cadence.md) (held fire),
[425](425-d10h9-stream-weapon-press.md) (streams).

A tester felt a clear delay between pressing fire and the Buffalo Rifle's shot.

## Cause (measured)

The delay is the original's own raise animation. It is the same in Vanilla,
MODERN and RETRO, and the same on Linux and in the Windows program.

- WEAPON FEEL RETRO left the rifle and the Crossbow at the original timing,
  because Duke 3D has no such weapon. They use the shotgun's tracks: rest 20,
  raise 24 (80 units), fire 25 (30 + 30), about 11 units per game update.
  From the press the round took 11-12 updates, about 350 ms, where the Combat
  Shotgun under RETRO takes 2-3.
- It reads as input lag because nothing moves. First person holds the rifle
  in its own fixed pose, so the raise is not visible: the picture stays still
  until the muzzle flash, 380-430 ms after the press.
- A one-frame click while the rifle was being lowered was lost every time.

The rifle's shot counter does count: `+0x3b2` and the ammunition both change on
each shot (the job text said otherwise). The signal used here is the gun call
`0x8003c500` with the player in a0, which works for every weapon and program.

## Change

All in `recomp/src/ttk/weapon_feel.inc`; RETRO only.

- `weapon_feel_tracks` lists weapons 6 and 3 with raise 24 and fire 25, so they
  get D10H4's latch and boost: the round leaves on the update after the one that
  sees the press.
- **No faster rate.** The shotgun's boost lets quick clicks cut into the time
  between shots. These two may not: `weapon_feel_action` names the action
  track (27 rifle, 28 Crossbow), and `weapon_feel_cycled` holds the boost back
  until the original's clock has run a whole held cycle since the last shot
  (fire track plus action: 350 and 300 units). The action always plays in full.
- The boost stops exactly at the fire key. More would eat into the action.
- A press during the lowering runs the lowering out, then raises.
- Held fire does not turn on RETRO's CPU SPEED boost for these two: that serves
  the paced guns, and this rate is the original's.

One trap: the original calls the upper advancer `0x80059db0` in a loop
(`0x8005a588`), again with what each finished key leaves over. Adding up its
deltas counts those units twice. The first version did, and clicking came out
29 updates apart against 31-32 held. Only the first call of an update counts
now, and the unit test runs the same loop.

The Crossbow is two lines, both starting `case 3:`. Without them it keeps the
original timing; its half of the unit test goes with them.

## Results

Press to shot in game updates (33 ms each), first person, 4-frame click, median
(least-most). "Up" is the gun still raised after a shot. Under MODERN the two
Flamethrowers and the Energy Weapon need a longer press; theirs is 40 frames.
Vanilla updates less often here, so its counts are lower: see the milliseconds
below.

| Weapon | RETRO alpha.3: rest / up / running | RETRO now: rest / up / running | MODERN: rest, before / now | Vanilla: rest | Windows alpha.3 under Wine, RETRO: rest / running |
| --- | --- | --- | --- | --- | --- |
| Desert Eagle | 2 (1-3) / 3 (2-3) / 2 (2-3) | 2 (2-3) / 2.5 (2-3) / 2 (2-3) | 6 (6-7) / 6 | 4 (3-5) | 2 / 2 |
| Combat Shotgun | 2 (2-3) / 2 / 2 | 2 / 2 (2-3) / 2 | 11 (11-12) / 11 (11-12) | 7 (6-8) | 2 / 2 (2-3) |
| Buffalo Rifle | 11 / 4 (4-5) / 11 (11-12) | 2 (2-3) / 2 (2-3) / 3 (2-3) | 11 (11-12) / 11 (11-12) | 8 (7-9) | 11 (11-12) / 11 (11-12) |
| Crossbow | 11 (11-12) / 4 (4-5) / 11 (11-12) | 2 (2-3) / 2 / 2 (2-3) | 11 (11-12) / 11 (11-12) | 8 (7-9) | 11 (11-12) / 11 |
| Gatling | 1 (1-2) / 2 (2-3) / 2 (1-3) | 2 (1-3) / 2 / 2 (1-3) | 8 (8-9) / 8 (8-9) | - | 2 (1-3) / 1 (1-2) |
| Laser Gatling | 1 (1-3) / - / 2 (1-3) | 1 (1-2) / - / 2 (1-2) | 9 (8-9) / 9 (8-10) | - | 2 (1-3) / 2 (1-2) |
| RPG | 3 (2-3) / 2 / 2 (1-2) | 2 (1-3) / 2 (2-3) / 2 (1-2) | 6 (6-7) / 6 | - | 2 (2-3) / 2 (1-2) |
| RPG upgraded | 2 (2-3) / - / 2 (1-2) | 2 (1-2) / - / 3 (2-3) | 6 (5-7) / 6 (6-7) | - | 2 / 2 (1-3) |
| Freezer | 2 (2-3) / 2 / 2 | 2 (1-2) / 2 (2-3) / 2 (1-3) | 9 (8-10) / 9 (8-10) | - | 2 (1-2) / 2 (1-3) |
| Flamethrower | 3 / 2 (2-3) / 3 | 3 / 2 / 4 (3-4) | 13 / 13 (13-14) | - | 3 (3-4) / 3 |
| Flamethrower upgraded | 3 (3-4) / - / 4 (3-4) | 3 (3-4) / - / 3 (3-4) | 13 / 13 (12-14) | - | 3 / 3 (3-4) |
| Energy Weapon | 2 (2-3) / 1 (1-2) / 2 (2-3) | 2 / 1 / 2 (2-3) | 9 (9-10) / 9 (8-9) | - | 2 (2-3) / 2 |

| Buffalo Rifle, RETRO, first person | alpha.3 | Now | Combat Shotgun |
| --- | --- | --- | --- |
| Press to shot from rest | 350 ms (11-12 updates) | 33-67 ms (2-3) | 33-50 ms (2-3) |
| Press to muzzle flash on the picture | 383-433 ms | 67-117 ms | 67-117 ms |
| Press to shot, gun still up | 100-133 ms | 33-67 ms | 33-67 ms |
| One-frame click while lowering, shots lost | 6 of 6 | 0 of 6 | |
| Fire held, updates between shots | 31.43 | 31.43 | 24.56 |
| Fastest clicking, updates between shots | 31.43 | 32 | 21 |
| Cocking (pump) motion, updates | 26 | 26 | 19 |
| Damage of a round, ammunition | 1875, 1 | 1875, 1 | 375 a pellet, 1 |

The Crossbow: shot from rest 350 to 33-67 ms, held 26.88 updates before and now,
clicked at best 27.12, action 21 updates, 1750 a hit, 1 bolt. Its first person
raise is visible, so it felt less dead than the rifle.

Vanilla fires both, and its shotgun, about 370 ms after the press; Vanilla,
MODERN and the other weapons are unchanged. The gun's sound is called on the
update of the shot, and the cocking sound follows after the same time as before.
The change costs the hook less than 0.2 microseconds a call (within the noise).

## Method

Function trace of the gun call and of the upper-body callback `0x8004e840`; the
press falls on a known game frame at varying phases of the update. Pictures are
bursts of every presented frame, matched to the present ring. Trials with an
unknown press frame (the computer stalled) were repeated before their result was
read. Unit test: `ttk-controls-test`, group D10H10, both weapons: rest, up,
lowering, held, and clicks every 2 to 44 updates.

## Open

- The feel, by the user, also on Windows or Proton.
- Seen, not changed: under RETRO the Combat Shotgun can be clicked faster than
  held fire (a click every 7 frames: 21 updates between shots, held 24-25).
