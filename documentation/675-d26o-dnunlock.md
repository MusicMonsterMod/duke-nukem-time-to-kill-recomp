# D26O - dnunlock: all locks toggled

2026-12-23. Status: Done, user-accepted 2026-12-23. Modernized; Vanilla unchanged. Job:
[D26O](../jobs/menus-ui.md#d26o---dnunlock-all-locks-toggled). Cheats:
[note 38](38-debug-cheats.md).

Evidence labels: **R** read from code (EDuke32's source, or the level overlays
on the owned disc); **M** measured in private offscreen runs.

## Duke 3D's cheat (R)

EDuke32 `cheats.cpp`: `dnunlock` clears the lock bit of every locked sector for
good, operates every door sector, and shows quote 100, ALL LOCKS TOGGLED. A
second use operates the doors again.

## Locks in Time to Kill (R)

Locks are not data. Each level's overlay has a use handler that switches on the
object's slot in the level object table (`0x800d2550`) and starts what that slot
opens. `unlock_rules.h` records what those handlers say for the 11 levels with
locks: 93 doors, and the locks and switches that open them. The other levels
(BLOOD BATHS, the bosses, the challenge stages) have none; the cheat shows its
message there and changes nothing.

## What a use does

`unlock_all` (`unlock.inc`):

1. Sets each lock and switch as its handler leaves it: state, second model,
   progress bits (`0x800dd878`). Once; a later use finds nothing to set.
2. Runs the level's special devices: TIME TO KILL's train, DUKE HILL's vault,
   the GOLD AND GUNS lamps, the FAMILY JEWELS wheel, HOLY TERROR's levers and
   platform, PIG FACTORY's wheels, valve and arm, LET THE GAMES BEGIN's
   shutters.
3. Seats the energy crystals in the exit machine with the game's own routine.
4. Runs the doors with the game's own controllers (class 32 swing, 43 slide).

| Doors at that moment | Effect |
| --- | --- |
| any shut | the shut ones open |
| none shut, some moving | none run |
| all open | all shut |

This differs from EDuke32, which toggles each door on its own: a door Duke had
already opened would shut. Here the first use always opens the whole level.

**PIG FACTORY.** The two wheels are set turned: the level's own update then
drains room 61 and fills room 40, and with the arm turned and the crystals
seated the portal lights.

**Items (D60).** Crystals and jewels end in their devices, found bit clear and
used marker set, so no cheat gives them back. Keys Duke holds stay his.

**Left alone:** plain and kick doors, lifts, the secret switch in TIME TO KILL,
security monitors, water-only wheels and every level exit.

**Refused** while a use is running (an item is going into a lock), and wherever
the other cheats are refused.

## Evidence (M)

| Check | Result |
| --- | --- |
| 11 levels, three uses each | all 93 doors open, shut, open; no object on the active list twice |
| does state 1 mean open? (collision boxes at both ends of the swing, against the room portals and the other leaf) | shut at state 0 for every door on a portal and every meeting pair; DUKE HILL's 30 and LET THE GAMES BEGIN's 15 and 16 start open, at state 1 |
| screenshots, before and after | GOLD AND GUNS elevator and mine gates, DUKE HILL cell and hallway: shut, then open |
| BLOOD BATHS and level 21 (no locks) | message only, no object changed |
| PIG FACTORY, `goto room 61`, step into the portal | level ended, statistics page |
| TIME TO KILL, OBEY OR DIE, PIG FACTORY | portal lit after one use |
| `dnkeys`, `dnunlock`, `dnkeys` (OBEY OR DIE, FAMILY JEWELS) | key kept; crystals and jewels used, not given back |
| a crystal in Duke's hand | seated, hand empty |
| four quick uses on DUKE HILL | doors all at one end |
| HOLY TERROR with one lever already pulled | platform moves its one remaining step |
| save after a use, shut the doors, load | doors open, states and items as saved |
| Vanilla | typed: nothing; console: refused, no object changed |

Native: `ttk-unlock-test` (tables and door rules; portable, so CI runs it).
`ttk-controls-test` does not link, as before this job (note 504), and was not run.

## Limits

- The locks stay solved; only the doors toggle.
- OBEY OR DIE's power slot and PIG FACTORY's wall socket hold a crystal rather
  than a lock state. Using one afterwards may shut its door again.
- DUKE HILL's and RESISTANCE IS FEUDAL's gate switches cycle several doors;
  used after the cheat they run the other way around.
- A door shut by a second use has no lock left to use. Type the cheat again.
