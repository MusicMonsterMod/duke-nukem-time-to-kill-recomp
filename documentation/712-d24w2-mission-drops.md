# D24W2 - Mission items an enemy carried can always be reached

2026-12-28. Waiting for user acceptance. Labels: measured (offscreen runs of the real game with private settings and cards), read (from
the game's code), emulated (the original drop code run outside the game on memory images), inferred. Code:
`recomp/src/ttk/mission_drops.inc`, rules in `mission_drop_rules.h`. Modernized only.

## Answer

A tester reported that the second key card of the first level never appeared. The report itself is not reproduced and its cause is not
proven. Three weak points were found, all in the original game's own code; the first was
made to happen in play. One general rule covers them.

1. The card is never created. Dropped items come from 32 free objects. With 32 uncollected drops on the ground the next one is not
   created, nothing reports it and nothing tries again (read, measured).
2. The card falls out of reach. A carrier that dies over a shaft drops it to the bottom (emulated).
3. The card lies behind or against a closed door or another object, because drops ignore objects (read). A card put there cannot be
   taken (measured); no kill in the tests left one there by itself.

## Who carries mission items

Measured in the memory of levels 0-3 and 5-12: four enemies, no container.

| Level | Row | Type | Item | Stands at |
| --- | --- | --- | --- | --- |
| 0 TIME TO KILL | 50 | 57 | 153 Subway Security Key | 18412, -6868, 30741 (rooms 17/77) |
| 0 TIME TO KILL | 18 | 26 | 154 Transport Room ID, the second card | 40092, -6662, 49224 (room 25) |
| 7 RESISTANCE IS FEUDAL | 4 | 57 | 153 | 496, -3245, 25275 (room 4) |
| 7 RESISTANCE IS FEUDAL | 5 | 57 | 154 | -628, 9638, 55640 (room 7) |

34 enemies of level 0 are of type 26 and only row 18 has the card. It runs from Duke: seen in rooms 25, 28, 29, 30 and 32.

## The drop path (read)

- The creation copies the item from the row (`+0x2c`) to the actor (`+0x36`). Removing and creating an enemy again keeps it.
- Every death routine calls the drop `0x80096b98`; for the four carriers' class that is the first thing `0x80063f0c` does. It tests only
  that the item is above 0: no chance, no "already have it", no weapon.
- It calls CreateObject `0x80095a74`, which returns 0 when the free list `0x800ddafc` is empty. `0x80096b98` then just returns.
- A drop that ends without a floor under it is freed (`0x800814d4`). None of the emulated places did this.
- The death writes the place of death and the dead flag (4) into the row (`0x800964e4`).
- Level 0 has 41 enemies and 7 containers with an item, so 32 left lying is possible but takes a player who collects almost nothing.

## Bullet kills of the second card's carrier (measured)

Pistol, shotgun and gatling; near (under 3,000), middle, far (9,000-15,500: the longest line of fire to its place); awake, and asleep as
a stand-in woken by the killing round; at its place and at the edges of the room; with and without a save and load after the kill.
"Shipped" is the player's setting. "Few slots" turns off the enlarged pool so the carrier stays a stand-in. "Off" turns off the pool,
stand-ins, far reach, far wake and the native hit test, pose and controller. "New" is the shipped setting with this fix.

| Setup | Weapon | Carrier | Runs | Died (near/middle/far) | after a save and load / at the edge | Card created | Taken |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Shipped | pistol | awake | 28 | 22 (7/6/9) | 14 / 10 | 22 | 22 |
| Shipped | shotgun | awake | 16 | 10 (3/4/3) | 5 / 3 | 10 | 10 |
| Few slots | gatling | asleep | 27 | 27 (8/11/8) | 14 / 15 | 27 | 27 |
| Few slots | gatling | awake | 21 | 17 (7/5/5) | 8 / 5 | 17 | 17 |
| Few slots | pistol | asleep | 12 | 12 (5/4/3) | 6 / 7 | 12 | 12 |
| Few slots | pistol | awake | 12 | 10 (2/3/5) | 4 / 3 | 10 | 9 |
| Few slots | shotgun | asleep | 11 | 11 (2/5/4) | 6 / 6 | 11 | 11 |
| Few slots | shotgun | awake | 29 | 27 (7/10/10) | 11 / 13 | 27 | 27 |
| Off | gatling | awake | 12 | 11 (2/4/5) | 5 / 5 | 11 | 11 |
| Off | pistol | awake | 12 | 11 (2/6/3) | 5 / 5 | 11 | 11 |
| Off | shotgun | awake | 12 | 11 (2/4/5) | 6 / 5 | 11 | 11 |
| New | gatling | awake | 24 | 20 (3/8/9) | 11 / 6 | 20 | 20 |
| New | shotgun | awake | 16 | 16 (1/8/7) | 8 / 8 | 16 | 16 |
| All | | | 232 | 205 | | 205 | 204 |

Every one of the 205 deaths created the card, with our enemy features on and off, and the fix never acted. One card could not be taken:
the test had put its carrier on the far side of a closed door (next section). The last 40 "Few slots" runs are on the new build.

In the runs without a death the shots missed the fleeing carrier. Not covered: a line of fire beyond the original wake range (28,072 in
this level), which the rooms around the carrier do not have; kicks, barrels and other enemies' fire.

## Where a card comes to rest (emulated)

- Level 0, about 45,000 places of death in every room on a 256 grid: 43,242 rest 60 above the floor they fell to. The others slide down
  slopes. Deep ones: room 31 (its floor is at 4096, some 10,000 below the walkway) and room 72.
- Level 7, 17,915 places on a 384 grid: the opening of rooms 4 and 17 lets a card fall some 20,000 down to room 16. Row 4 stands in
  room 4.
- Rooms 17 and 77 are fine. The earlier observation that a card there lies 260 under the floor (note 579, D64) was a misreading: the
  floor is at -6144 and the card at -6204 lies 60 above it. `goto` keeps Duke 500-770 away from two such
  spots, but he walks there from three sides and takes the card (6 of 6, measured). Duke's own position is about 500 above the floor he stands on.

- Objects do not count for a drop. Room 25 ends at the two doors (type 582, x 37351) that this very card opens. A card at x 37459, just
  before them, cannot be touched: Duke stops 341 away and 256 is needed (measured). In 15 kills right in front of the doors every card
  fell where the carrier was shot, on Duke's side; 2 of the 15 corpses slid through the closed doors (measured). The carrier was not
  seen nearer to them than about 1,090 by itself.

## The rule

Once a second, every dead enemy row that carried a walk-over mission item is compared with the objects in the level:

- Duke holds it, has used it, has laid it into a machine, or has it in his hand: nothing. Nothing used is ever given back (D60).
- No such object for two checks: dropped again where the carrier died, by the game's own creation and fall. Lost once more: laid where
  Duke stands on the ground. Only while a lock of the level that wants the item is still shut, so a save without the used marker (made
  in Vanilla) does not get a used card back.
- At rest more than 2,048 below the place of death for 20 checks: moved to where Duke stands on the ground.
- At rest, and Duke within 1,536 of it on each axis for 12 checks in all without getting it: moved to where Duke stands.
- No free object: the ordinary dropped pickup farthest from Duke is removed to make room. Mission items, crystals and items the level
  placed are never removed.

It looks at the state and not at the kill, so a save made after the loss recovers. There is no per-level table.

## Checks (measured)

| Case | Before | After |
| --- | --- | --- |
| 32 pickups lying, carrier shot | no card | card at the place of death, taken by walking over it |
| That state saved by the old build, loaded in the new one | no card | card back within seconds |
| Card moved to the pit floor of room 31 | stays there | brought to Duke within 28 s |
| Card against the closed doors, or behind them, Duke in front | stays there | taken after about 12 s close by, both cases |
| Used marker set, card gone; also with `dnkeys` typed | - | nothing, stays used |
| No marker, lock already open | - | nothing; with the lock shut again the card comes back |
| Level 7, rows 4 and 5, ordinary kills | card | card, the rule does not act |
| Level 7, rows 4 and 5, no free object at the kill | no card | card back as soon as an object is free, taken |
| Vanilla: starts, loads, runs | - | the rule never runs |

Native: `ttk-controls-test` with all level files, 192 groups pass (new group: D24W2).

## Limits

- Not proven to be the reported case. The logs do not say what was dropped or how many items were lying about.
- Only enemies are covered, not a container that holds a mission item; no level has one.
- A living carrier that runs away is not brought back.
- A card Duke can see but has not taken also comes to him after 12 seconds close by.
- A card behind an object is not pointed out: Duke has to look for it near by.
