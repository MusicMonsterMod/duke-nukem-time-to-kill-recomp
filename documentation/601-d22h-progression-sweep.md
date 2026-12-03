# D22H - Progression items and objectives per level

Job: [D22H](../jobs/campaign-performance.md#d22h---progression-items-and-objectives-per-level).
Matrix: [note 330](330-d22e-campaign-matrix.md) (Prog column, row note 14).
Status: Done (user-accepted 2026-12-03). Date: 2026-12-02/03, dev build (`build-local`, `953dd0d`, executable
`5353c8de7dbca5f1f358d2f24174d79ae154cfbfea568dcf97e6f5b2bcc42d6c`). No game
code changed.

## Result

Every mission item the twelve non-boss levels can give was obtained by play
mechanics in a lab run (walked over, taken from its holder with E, or dropped
by the enemy carrying it) except one: the lab did not reach the PIG FACTORY
Valve Room Key (see Limits). Every lock
whose item was obtained took it and fired its targets. The level exit then
fired by play and handed off to the game's own next level in:

| Level | Exit by play after the progression (first / third person) |
| --- | --- |
| 0 TIME TO KILL | yes / yes: portal pad, statistics, level 1 |
| 1 DUKE HILL | yes / yes: lift to the exit, statistics, level 2 |
| 2 MINER 69ER | yes / yes: level 3 |
| 3 GOLD AND GUNS | yes / yes: three switches, gate, exit, level 27 |
| 5 OBEY OR DIE | yes / yes: crystals, portal pad, level 6 |
| 6 FAMILY JEWELS | yes / yes: room 27, level 7 |
| 7 RESISTANCE IS FEUDAL | yes / yes: room 32, level 8 |
| 8 HOLY TERROR | yes / yes: level 28 |
| 9 PIG FACTORY | no: the portal needs the Valve Room Key path (Limits) |
| 10 HOG HEAVEN | yes / yes: room 43, level 11 |
| 11 LET THE GAMES BEGIN | yes / yes: level 12 |
| 12 BLOOD BATHS | yes / yes: level 29 |

No progression defect was found. Two follow-ups are filed:
[D22H1](../jobs/campaign-performance.md#d22h1---duke-hill-paper-device-does-not-take-the-papers),
the DUKE HILL device that takes the three papers (it did not complete; the
exit does not need it), and
[D22H2](../jobs/campaign-performance.md#d22h2---pig-factory-valve-room-key-path-and-obey-or-die-warehouse-lock),
the gates the lab could not complete: PIG FACTORY's Valve Room Key, its lock
and the portal, and OBEY OR DIE's warehouse lock.

## Items, locks and gates per level

Mission items are the game's own names (note 114). Slots are the level object
table `0x800d2550`; a lock's state is its `+0x35`; "fired" lists the objects
its targets changed. Used items keep D60's used marker (`0x4000`).

| Level | Item: how it was obtained | Used at | Gate result |
| --- | --- | --- | --- |
| 0 | Subway Security Key: carried by a pig cop (row 50) that flees; killed, key dropped and walked over | card reader slot 42 (type 478) | doors slots 31-32 (type 582) open |
| 0 | Transport Room ID: carried by row 18 (type 26), flees; killed, dropped, walked over | card reader slot 43 | doors slots 33-34 open |
| 0 | Red, blue, green crystals: E at holders 14, 18, 37 | receptacles 7, 8, 5 (states 1, 3, 2) | portal opens (exit case 2) |
| 1 | Skeleton Key: walked over (row 308) | lock slot 6 (type 545) | doors slots 2-3 (type 421) open |
| 1 | Scrap of Paper, Old Note, Torn Paper: walked over (rows 461-463) | device slot 7 (type 546) | not completed: D22H1 |
| 2 | Skeleton Key (item 6): walked over (row 218) | lock slot 10 (type 430) | doors slots 8-9 (type 539) open; four type 337 objects move about 3,500 units |
| 2 | Skeleton Key (item 7) | - | phantom name, no giver in the game (note 517, D08A48) |
| 3 | none (the named Skeleton Key is a phantom, note 517) | - | - |
| 5 | Warehouse Key: walked over behind a door in room 8 (one run) | lock slot 20 (type 832, wants item 6, read) | not exercised in a run that held the key |
| 5 | Crystals: E at holders 12-14, or the red one at its object (slot 2) | device slot 1 (type 728) takes the red one and gives it back; receptacles 7, 11, 10 | portal opens |
| 6 | Skeleton Key (item 7): walked over (row 91) | lock slot 5 or 27 (type 736, the two sides of one door) | doors slots 6-7 (type 739) open |
| 6 | Skeleton Key (item 8) | - | phantom name (note 517) |
| 6 | Family Jewels 14, 15, 16: walked over (rows 166-168) | jewel wheel slot 22 (type 857), one jewel per press | wheel state 3; doors slots 20-21 (type 739) open |
| 7 | Gantry Key, Valve Key: carried by two pig cops (rows 4, 5) that flee; killed, dropped, walked over | Gantry Key: lock slot 14 (type 827); Valve Key: lock slot 25 (type 971) | lock 14: doors slots 10, 12 (type 883) open; lock 25: objects slots 21-24 move |
| 9 | Lab Key: walked over (row 161) | lock slot 18 (type 1002) | doors slots 16-17 (type 980) open |
| 9 | Crystals: E at holders 2-4 | socket slot 14 (type 1003) takes any one and gives it back (slot 10 state follows) | - |
| 9 | Valve Room Key (row 150) | lock slot 22 | not reached by the lab |
| 10 | Two Skeleton Keys: walked over (rows 328, 331) | lock slot 19 takes item 7, slot 20 item 6 (type 864) | objects slots 22 and 21 (type 496) open |
| 11 | Skeleton Key: walked over (row 374) | lock slot 17 (type 961) | doors slots 13-14 (type 958) open |
| 8, 12 | none | - | exits fire through their objects (D22F) |

## Objectives the exits wait on (read from the overlays)

- **0, 5, 9** call `0x80094a38(2)`: exit state 1 opens the portal. Duke
  standing on an object of type 179 (`player+0x17c`, `0x8009501c`) then calls
  `0x80094a38(3)`. Taking a crystal back out of a receptacle with the portal
  open closes it again (`0x80091e98`).
  - Level 0: the three receptacles filled.
  - Level 5 (`LEVEL05 0x800cd80c`): slot 7 red (state 1), slot 11 green (2),
    slot 10 blue (3).
  - Level 9 (`LEVEL09 0x800cd188`): holders slot 2 = 1, slot 4 = 2, slot 3 = 3
    (where the crystals start) and slot 7 = 1. Slot 7 (type 976) has no case
    of its own; another object's targets must set it.
- **1** (`LEVEL01`): no progress test in the exit object's own case (slot 12,
  reached on the lift, slot 11). Progress bit 4 is set when table objects 8
  and 9 (the two gatling turrets, type 540, explosives only) are destroyed:
  `0x80097418` raises event = the destroyed object's table slot through
  `0x800910f0` into `0x800dd898`. Bits 1 and 8 follow rooms 32 and 39.
- **3** (`LEVEL03 0x800cc388`): switches slots 5, 8, 9 (type 669) each toggle
  bit 1, 2 or 4 of `0x800dd878`; a second press turns the switch back off
  (why D22F's double-E pass never opened it). Gate slot 28 fires its targets
  at `& 7 == 7`; exit object slot 4 (type 772) ends the level.

## Method

Offscreen (`SDL_VIDEODRIVER=offscreen`), one fresh game per level, private
copies of the d10b fixture cards and the Modernized profile, player saves and
profile hash-checked unchanged after every run. Lab scripts are local in
`recomp/analysis/d22h/` (`census.py`, `chain.py`, `objectives.py`, `l3.py`,
`l5.py`, `l9.py` and probes).

1. **Census** on arrival: placement rows (`*0x800de720`) of the mission pickup
   types (note 114 dispatcher map), rows whose contents (`+0x2c`) are one, and
   every table object with its type flags; item locks are the types with
   `0x01000000` and none of `0x08000000`, `0x00400000`, `0x00800000` (note 133).
2. **Items** (`dnkroz` and `dnweapons` only; no key or item cheat): kill the
   carriers (they flee; followed with `goto` and the RPG), find the drop (a new
   object, not a placement row) and walk over it; walk over placed pickups
   (standing on the pickup's own floor, turning with `goto face`, opening doors
   on the way with E); E at crystal holders.
3. **Locks**: E at each item lock from up to eight places around it, walking
   in and facing it; record the item used, the lock state and every table
   object whose state or position changed.
4. **Objectives**: E once at every other table object (a second press would
   undo a switch), a slower second round for the objects that showed no
   change, then every room, until the exit state `0x800c5684` is set; then
   the portal pad if it is a portal level, the statistics screen and
   CONTINUE.
5. Levels 1, 3, 5 and 9 also ran the destroy step or an ordered sequence read
   from the exit code.

## Limits

- Lab runs, not play: Duke was moved with `goto` and was invincible. Doors
  and routes between areas were not walked in order; D22O's playthrough
  covers that.
- **PIG FACTORY**: the Valve Room Key (row 150, room 25) was not reached (Duke
  stops about 1,300 units short in two runs), so lock 22 and the portal
  condition (slot 7) were not exercised; crystals taken out of holders 2-4 were
  not accepted back from any of eight positions. Not a known defect; on the
  D22O checklist.
- **OBEY OR DIE**: the Warehouse Key was picked up in one first-person run (from
  the far side of the room 8 door); its lock (slot 20) was not used with it.
- One view per item in places: the jewel wheel and lock 25 (RESISTANCE IS
  FEUDAL) were used in first person, the Gantry Key lock and LET THE GAMES
  BEGIN's lock in third person; the other view reached the level exit
  without them (rooms and objects visited by `goto`).
- Lab artifacts found and handled, not game results: enemy actors live in the
  Expansion 1 pool (D17BF6, `0x9f...`), not main RAM; test-input mouse turns
  arrived late and unevenly in these runs, so the lab turned Duke with `goto
  face`; a `goto` during a take or use animation loses the item in hand; E
  pressed at a filled receptacle takes the crystal back out (the original's
  behavior). One run's game closed without a crash line while the NVIDIA user
  driver (580.196.07, installed 2026-12-03 01:03) did not match the loaded
  kernel module (580.178.04); the retry passed that point.
