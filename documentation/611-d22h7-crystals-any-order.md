# D22H7 - the crystal puzzles take the crystals in any order

Status: **Done** (user-accepted 2026-12-04, after play in all three levels). Modernized only; Vanilla keeps the
original rule. Work log:
[jobs/campaign-performance.md](../jobs/campaign-performance.md#d22h7---crystal-puzzles-take-the-crystals-in-any-order).

## Request

TIME TO KILL, OBEY OR DIE and PIG FACTORY share one crystal puzzle: three
energy crystals go into three receptacles and the time portal opens. As D60
did for the FAMILY JEWELS wheel (note 516), any crystal should go into any
receptacle in any order, with the right colors shown where each one sits.

## The original (read from the main executable and the overlays)

Every crystal holder and receptacle in the three levels is the main
executable's generic holder: handler `0x80092e98`, kind 17. Its own type names
the one crystal it takes:

| Holder type | Crystal | Item | Hand word | State stored (`+0x35`) | Crystal type |
| --- | --- | --- | --- | --- | --- |
| 180 | red | 11 (`player+0x380`) | `0x0b01` | 1 | 176 |
| 181 | blue | 12 (`+0x384`) | `0x0c01` | 3 | 177 |
| 182 | green | 13 (`+0x388`) | `0x0d01` | 2 | 178 |

Modes: 0 (can use) accepts only that crystal's found bit or that crystal in
hand; 2 answers it; 1 stores the state from the hand and, in level 0 first,
calls `0x80092dfc`; 3 seats the crystal object the state names
(`0x80092d78(level, state - 1)` gives its table slot) 194 above the holder.
The take (`0x80091cec`) gives the crystal named by the holder's state back,
calls the holder's mode 3 and closes an open portal (`0x80094a38(1)`). The
three holder types share one type row (`02901001 06000011 ...`) and one mesh
(`0x8012e284` in level 0), so a holder's type is its rule and nothing else.

Each level's overlay tests its exit holders every frame and calls
`0x80094a38(2)`, which opens the portal once (exit state `0x800c5684` 0 -> 1):

| Level | Test | Exit holders (slot: type) | Start holders (slot: type, crystal) |
| --- | --- | --- | --- |
| 0 TIME TO KILL | `LEVEL00 0x800cc0e0` | 7: 180, 5: 182, 8: 181 at 1, 2, 3 | 14: 180 red, 37: 180 green, 18: 181 blue |
| 5 OBEY OR DIE | `LEVEL05 0x800cd80c` | 7: 180, 11: 182, 10: 181 at 1, 2, 3 | 12: 180 red, 13: 182 green, 14: 181 blue |
| 9 PIG FACTORY | `LEVEL09 0x800cd188` | 2: 180, 4: 182, 3: 181 at 1, 2, 3, and slot 7 at 1 | the same holders |

So each receptacle takes one color. In TIME TO KILL start holder 37 is type
180 (red's) but holds the green crystal, so green taken from it never went
back. PIG FACTORY's slot 7 (type 976) is set by the valve
chain (D22H2); its socket (slot 14, type 1003, overlay handler) already takes
any crystal and gives it back.

`0x80092dfc` (level 0 only) makes Duke speak: line 10 when no receptacle holds
its own crystal yet, line 185 when two do. It is called only by the holder's
mode 1 (`0x80093008`), before the new state is stored.

## Design

`recomp/src/ttk/crystal_order.inc` (in `modern_controls.cpp` after
`crystal_slots.inc`), rules in `crystal_order_rules.h`:

1. **Any crystal, any holder.** At the action press (`0x80051890` entry,
   fresh Cross, no use running, levels 0/5/9), the game's own finder runs; on
   an empty generic holder the host picks the crystal Duke uses and sets the
   holder's type to the one that takes it. The choice: the crystal in Duke's
   hand; else the holder's own if found (so play that never needed another
   order is unchanged); else red, green, blue (D08A43's device order).
   Everything after that is the original with the real crystal: line-up, use
   animation, store, seat, take. Colors, the hand, the mission flags and
   D08A19's USED marker stay true. D08A18's Enter on a browsed crystal
   retypes the same way (`crystal_holder_usable` in `mission_use`).
2. **Exit.** Each player update, once every exit holder of the level holds a
   different crystal (PIG FACTORY: and slot 7 is 1) and the portal is closed,
   the game's own `0x80094a38(2)` runs, as the overlay does for its one
   arrangement. The original take closes it when a crystal comes out.
3. **Duke's lines.** An entry hook on `0x80092dfc` (added to
   `game.local.toml`; one generated line, codegen hash `0xebce51ea`
   unchanged) counts filled receptacles instead of receptacles holding their
   own crystal; in the original's fixed order the two are the same. It says
   the line through the original say (`0x8006cad8`) and passes level 1 so the
   original returns at once; if the call cannot run, the original counts.

The retyped holders live in guest RAM, so savestates carry them; Modernized's
SAVE GAME, LOAD GAME and quick saves are savestate slots (D20). The
original's memory-card save was not exercised: whether it keeps a holder's
type is not known.
The take, the seat and the host's exit test read only the stored states, and
an empty holder is retyped again at the next press, so a holder back at its
original type after such a load would still work. Developer switches:
`DNTTK_CRYSTAL_ORDER=0` off, `DNTTK_CRYSTAL_TRACE=1` log. Lab-only:
`ttk_input` reports `mission_browsed` (the item the open mission inventory
shows), so the lab can choose a crystal by Enter.

## Evidence

Lab `recomp/analysis/d22h7/suite.py` (local): offscreen Modernized runs on
private card copies, by play: `goto` to a holder, E (or the mission
inventory's **,** / **.** and Enter), the game's own take, use, seat and
portal; player files hash-checked unchanged. Each case starts from a
savestate made at the level's start (a booted run cannot load states), and
PIG FACTORY from a private copy of a D22H2 save taken after the valve chain
(slot 7 set, red found, green and blue still in their holders). Every
placement checks the holder's state and type, the crystal object seated in
it (194 above), the crystal's USED marker and an empty hand; every
arrangement checks the portal closed after one and two crystals and open
after three.

| Case | Checks |
| --- | --- |
| TIME TO KILL, first person: the six arrangements of red, green, blue in receptacles 7, 5, 8, each in another insertion order; a savestate saved and loaded between the second and third crystal; one crystal taken back out (portal closes, crystal found again, USED gone) and put back (opens); Duke's lines 10 / none / 185 | 122/123; the miss was the lab's first pad step (below) |
| OBEY OR DIE, first person: the same in receptacles 7, 11, 10 | 116/117; the same pad step |
| Pad from a scrambled arrangement (green 5, red 8, blue 7; green 11, red 10, blue 7), walking onto it as the D22H labs did | 28/28 and 27/27: statistics, CONTINUE, LEVEL01 / LEVEL06 load, overlays equal to the disc |
| PIG FACTORY, first person: blue into the socket by Enter and back; the six arrangements of the crystals in holders 2, 4, 3, each crystal chosen by Enter; take-out, put-back; the pad | 103/103; HOG HEAVEN loads, `LEVEL10.OVR` equal to the disc, statistics MISSION ITEMS 5 OF 5 |
| Choice (level 0): with red and green, E at blue's receptacle 8 puts red in; Enter on green at red's receptacle 7 puts green in; blue into green's 5; portal | 14/14 |
| Start holders (level 0): green into red's start holder 14 and red into green's start holder 37 (green never went back in the original), green into blue's 18, blue into 14, then all three from those holders into the receptacles; portal | 31/31 |
| Savestate during the use (red in Duke's hand, holder already retyped): the use finishes live, after a load in the same process, and after a load in a new process | 12/12 |
| Vanilla (same level-start state; Cross on the pad): green's receptacle 5 refuses red three times, red's receptacle 7 takes it, no D22H7 log line | 4/4 |
| Third person: TIME TO KILL arrangements 0, 3, 5 with the pad; OBEY OR DIE 2, 5 with the pad; PIG FACTORY 1, 4 with the pad | 66/66, 45/45, 43/43 |

611 of 613 checks passed; the two misses were the first pad method (`goto`
onto the pad without walking), replaced, and the same arrangements then
ended both levels. Shots: `recomp/analysis/d22h7/shots/` and
`research/before-after/D22H7/` (local): PIG FACTORY's front holder (red's)
with the blue crystal and a blue glow, green and red in the others.

Native: `ttk-controls-test` group D22H7 (holder types and states, the
choice, all six arrangements and the original's one, partial and repeated
fills, PIG FACTORY's extra slot, the level-0 lines), 178 groups pass; the
other native suites pass (`ttk-input-test` gained the `mission_browsed`
stub); Python 318 OK (2 skipped).

## Limits

- The lab played offscreen; the user then played all three levels on the real display.
- Each crystal reached by `goto`; the levels' walking routes and enemies
  were not played (dnkroz on).
- The original's memory-card save was not exercised (above).
- OBEY OR DIE's red-crystal device (slot 1, type 728) and PIG FACTORY's
  socket already took any crystal; they are unchanged.
- D22H3 (PIG FACTORY's readable goal) is separate: the mission list and
  statistics wording are not changed here.

## Player check

Any of the three levels: take the crystals from their holders with **E** and
put them into the receptacles in any order (**E** in front of an empty one;
**,** / **.** then **Enter** to choose which). The portal opens when all three
are in. Vanilla (`run.py --vanilla`) keeps one color per receptacle.

```sh
python3 recomp/tools/local/run.py
```
