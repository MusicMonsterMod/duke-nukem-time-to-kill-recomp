# D22H1 - DUKE HILL's vault takes the papers; the mission list marks them USED

Job: [D22H1](../jobs/campaign-performance.md#d22h1---duke-hill-paper-device-does-not-take-the-papers).
Follows [note 601](601-d22h-progression-sweep.md) (D22H) and
[note 137](137-d08a19-used-mission-items.md) (D08A19, the USED marker).

## Result

The device works. DUKE HILL's bank vault (level object slot 7, type 546,
`LEVEL01` case `0x800cce10`) takes the Scrap of Paper, Old Note and Torn
Paper (items 14-16) and opens, in Modernized first and third person, from
about 400 units in front of it. The defect was in the host's mission list:
the papers were never marked USED.

- The D22H lab's failure was its placement: `goto object 7` left Duke about
  830 units from the vault, where the game's finder (`+0x174`) finds nothing.
  Stepping in, E starts the use (interaction mode 2, stage 5, animation 270)
  and about two seconds later the game clears all three found bits in one
  frame (`0x0001` -> `0x0000` together). The vault opens.
- Duke never holds a paper: `+0x3b8` stays 0 (weapon put away, nothing in
  hand) through the whole use. D08A19's tracker only marked the item in
  Duke's hand (`+0x3b8 = 1`, `+0x3b9 = item`, the animation 47 path every
  key, card, crystal and jewel lock uses), so no paper got the marker.
- The list (D08A48) shows an item when the level can still give it or its
  flags say found or used. After the vault, a paper whose pickup was gone
  and that had neither bit disappeared from the list; a paper whose pickup
  was still lying in the level (given by a cheat) showed NOT FOUND YET.
  Picked up by play, all three would have disappeared.

## Change

`recomp/src/ttk/mission_used_rules.h` (new, pure): an item counts as used when
its found bit clears while Duke holds it, as before, or when it clears while a
use runs (`+0x27d` nonzero) and no FAMILY JEWEL lend (D60, lend bits
`0x0c00`) is active. A pickup or a use given back still drops the marker.
`shortcuts.inc` `mission_used_track` keeps the previous flags per item, reset
on a level change or savestate load, so a restored or new level never counts
as a use. Modernized only (the hook returns before `select_weapon` in
Vanilla). The D60 order bits (`0x3000`) also land on the papers, as on every
used item 14-16; only the wheel reads them.

## Evidence

Offscreen private runs, player files hash-checked unchanged; scripts local in
`recomp/analysis/d22h1/`.

| Check | Result |
| --- | --- |
| Native `ttk-controls-test` | 172 PASS, new group D08A19/D22H1 (in hand, vault's three at once, other item in hand, never found, cleared outside a use, jewel lend, stays used, found again) and D60 unchanged |
| Private copy of the user's UI slot 10 (all three papers held), first person | E at about 400 units: vault opens; flags `0x5000 0x6000 0x7000`; list shows Skeleton Key FOUND and three ticked papers, 4/4 |
| Same, third person | same flags, list and open vault |
| DUKE HILL from a new game by play (D22H chain) | Skeleton Key lock takes the key, USED `0x4000` (held path unchanged) |
| FAMILY JEWELS from a new game by play (D22H chain) | key lock: item 7 USED; the wheel takes all three jewels (state 3), each USED with places 1, 2, 3 (`0x5000 0x6000 0x7000`); D60 unchanged |

User accepted after the real-display playtest (2026-12-03). Not verified: a run with all three papers
picked up by play and then used at the vault (the flags are the same as from
the cheat; only the list's givable test differs, and USED items are listed
either way).
