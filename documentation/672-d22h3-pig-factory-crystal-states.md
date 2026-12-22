# D22H3 - PIG FACTORY: the crystals' states in the mission inventory

2026-12-22. Status: Done, user-accepted 2026-12-22 (D22H3 and D22H3A). Modernized only; Vanilla unchanged. Job:
[D22H3](../jobs/campaign-performance.md#d22h3---pig-factory-crystal-ux).
Builds on D08A5/D08A19 (mission inventory, USED marker), D22H2
([note 603](603-d22h2-pig-factory-obey-or-die.md)) and D22H7 (any-order
crystals, `crystal_order.inc`).

Evidence labels: **R** read from the game (notes 603, 611, D22H7 scans);
**M** measured in private offscreen runs (D22H7 card copies, player files
hash-checked); **U** unit tests.

## The problem

In PIG FACTORY the three energy crystals start seated in the time machine's
portal holders (slots 2, 4, 3). One is enough: take it out, put it in the wall
socket (slot 14, type 1003) to get the card, take it back out and return it to
its holder (R). The mission inventory showed the two never taken as NOT FOUND
YET, the crystal in the socket as USED (the D08A19 tick) though it must come
back, and a run finished as designed ended on MISSION ITEMS 3 OF 5.

## The design (the user's choice: package A, honest states)

Research (Resident Evil 2 (2019) seen items and check marks, Doom's locked
lines, Half-Life 2's battery gates, Metroid Prime's totems and others) led to
a design that tells the truth about where each crystal is and adds no guidance:
no waypoints, glow, objectives or new world lines beyond one notice.

| Where the crystal is | Strip mark | Card status (font set) |
| --- | --- | --- |
| In the machine, not seen yet | dim silhouette | NOT FOUND YET (7) |
| In the machine, seen | full icon, tick | IN THE MACHINE (12, gold) |
| In Duke's hands | full icon | FOUND (8) |
| In the wall socket (or a start holder) | full icon, socket mark | IN A SOCKET (16, Console steel) |
| Back in the machine | full icon, tick | IN THE MACHINE |

- **Seen:** when Duke comes within 2048 units across and 1536 up or down of
  any portal holder, every crystal in the portal holders that was never taken
  is marked seen (U, M).
- **Socket mark:** `recomp/assets/ui/items/mark-socket.png`, an 8x8 up arrow
  (take it out) on the Console steel ramp (steps 1, 3, 5, 8, 11: `#0c0c18` to
  `#bcdcfc`), chosen by the user from a gallery of twelve candidates. Pack kind
  6 in `ttk-mission-items.pack`, drawn 2x in the tick's corner.
- **Count:** crystals seen in the machine count toward found/total, in the
  strip and in the level-end statistics: a run finished as designed reads
  MISSION ITEMS 5 OF 5 (M).
- **Enter** on a crystal Duke does not hold says IN THE MACHINE, IN THE WALL
  SOCKET or IN A SOCKET instead of ALREADY USED; NOT FOUND YET before it is
  seen (M).
- **E or Enter at an empty portal holder** with no crystal in hand says THE
  MACHINE NEEDS A CRYSTAL (M). The original stays silent there.

## Implementation

- `crystal_order_rules.h` (`ttk::crystal_rules`): `mission_view`, `counts`,
  `near_holder`, `unseen`, `mission_notice`, `empty_holder_notice`,
  `wall_socket_type`. Pure functions, tested in `modern_controls_native.cpp`
  (`test_crystal_state_rules`).
- Flag bits in the item's mission halfword (player+0x354+4*item): bit 0 is the
  game's found bit; 0x4000 the D08A19 USED marker; **0x2000 seen**, written to
  guest RAM so saves and savestates keep it; **0x1000** only in the strip's
  copy (in a socket), never written to the game. No marker touches bit 0.
- `crystal_order.inc`: `crystal_seen_update` (each tick, before the exit-state
  return), `crystal_where` (exit holders, then the object table for type 1003),
  `crystal_mission_view`, `crystal_mission_notice`, and the empty-holder notice
  in the any-order action. The rules follow the level's exit holder set
  (D22H7), not a level number: TIME TO KILL and OBEY OR DIE crystals placed in
  their receptacles read IN THE MACHINE too.
- `inventory_hud.cpp`: `in_machine`/`in_socket` states, the socket mark, the
  card statuses, `mission_tally` and `listed` count the seen bit.
- `cheats.inc`: `dnstuff`/`dnkeys`/`dnitems` keep seen and used crystals where
  they are (D60's rule).
- Font set 16 `mission_socket` (system font, `#bcdcfc`), `max_sets` 24.
- `DNTTK_CRYSTAL_STATES=0` turns the states off; `DNTTK_CRYSTAL_TRACE=1` logs
  `[TTK crystal states]`.

## Evidence

- `recomp/analysis/d22h3/lab.py` (local), played from the D22H7 fixture (red
  held, green and blue in holders 4 and 3): first person 15/15, third person
  15/15 (M). Unseen far from the machine, seen near it, every Enter notice,
  the wall socket and back, the empty-holder line, `dnitems` and a savestate
  round trip keep the markers, the portal opens, the pad ends the level and
  HOG HEAVEN loads; statistics MISSION ITEMS 5 OF 5.
- Vanilla: no seen markers, no notice at the empty holder (4/4, M).
- D22H7 suite rerun: TIME TO KILL 46/47, OBEY OR DIE 44/45, PIG FACTORY 27/28.
  Each failure is the suite's old pad step, which waits for a screen mode that
  the current level-end page no longer sets; the logs show every level end.
- Unit tests: 354 pass (2 skipped); mission pack, UI art and font pack tests
  cover the new mark and set 17.
- Before/after shots: `research/before-after/D22H3/` (local).

## Limits

The native controls test binary does not link in this tree for reasons outside
this job (belfry and drill ambience symbols missing from its source list). The
two crystal rule groups pass when compiled with the rules header alone.
Confirmed in the user's playtest, 2026-12-22. User accepted.

## D22H3A: MISSION PICKUPS

Sub-ticket from the D22H3 playtest. When Duke acquires a mission item, the
mission inventory strip opens on it for 2.5 seconds with its card, as the
gadget switcher shows itself when a pickup or a depleted gadget selects
another gadget. Modernized only; on by default.

- Detection (`shortcuts.inc`, `mission_pickup_announce`, in the per-frame
  inventory feedback): the found bit, bit 0 of player+0x354+4*i for items
  6..16. Only a pickup, a crystal taken from a holder or socket, or a cheat
  turns it on. A new level, a level reset and a savestate load restore flags
  wholesale, so a change of the level word (0x800be570) or of the savestate
  load count takes a new baseline without an announce. Several items at once
  (`dnitems`) show the highest.
- Display (`inventory_hud.cpp`, `mission_announce`): applied at the next
  `mission_update`, which moves the browse cursor to the item's slot and opens
  the strip as a Comma/Period press does (gadget switcher closed). An item the
  level's list does not show opens nothing.
- Option: OPTIONS > GAMEPLAY > MISSION PICKUPS (ON / OFF), settings key
  `mission_pickups`, profile schema 90 (older profiles migrate to on),
  `run.py --mission-pickups on|off`, `DNTTK_MISSION_PICKUPS` read live through
  `ttk_live_env`. Vanilla launches with `off` and the hook also requires
  Modernized input.
- Lab (`recomp/analysis/d22h3/pickups.py`, local; private card copies, player
  files hash-checked; the option set through the lab profile so the launcher
  path is exercised): on, the strip opens on the green crystal Duke takes, and
  stays closed on the savestate load, standing idle, and placing a crystal,
  and closes again afterwards; off, it never opens. 6/6. The lab must keep its
  input live (steering) while it watches, or the HUD's live-input gate hides
  the strip.
- Unit tests: 355 pass (2 skipped), including `MissionPickupsTest`
  (migration, launcher flag, environment, Vanilla, validation).

Confirmed in the user's playtest, 2026-12-22. User accepted.
