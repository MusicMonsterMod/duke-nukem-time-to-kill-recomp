# D17CB - Atlas sweep for enemies created early into a hazard

2026-12-15. Status: Done, user-accepted 2026-12-15 (no near miss listed;
the D17CA detector stays to catch any case in play, logged in the session
log `build-local/logs/session-*.log` as `[TTK reach hazard]`). Builds on D17CA (the
`reach_keep_list` and the reach-hazard detector, `enemy_reach.inc`), D17AQ
(dormant enemies) and D61 (level atlas and `goto`, note 559).

Evidence labels: **S** static disassembly of the level overlays and the
executable (owned disc, local), **M** measured in a private offscreen run.

## Question

EXTENDED draw distance creates spawner enemies out to the extended mesh limit
(65535) and keeps them dormant; the original creates them only inside its fog
radius (25552-28072 by level). In TIME TO KILL the ticket booth's train ran
over pig cops that only EXTENDED had created (D17CA). Which other level
situations put an enemy that EXTENDED creates early in the path of something
that moves or hurts?

## Result

Across the 21 selectable levels, **the TIME TO KILL train is the only set
piece that hurt an enemy**, and D17CA already keeps those spawners at the
original reach. Four other movers pass 2700-3100 units from enemies that
existed, dormant, during the lab run, and left them untouched. No spawner
entry was added. The private review page lists every situation with a
picture, the enemies near it and a ready `goto` line; the user picks any to
keep at the original reach anyway.

| Level | Mover | Enemies near its path | In the lab |
| --- | --- | --- | --- |
| 0 TIME TO KILL | subway train (type 77, class 31) | rows 62-64 pig cops (script-held) | 63 and 64 killed; already listed (D17CA) |
| 0 TIME TO KILL | sliding wardrobe (type 5, class 43), room 8 | row 2 civilian, 1609 | untouched |
| 1 DUKE HILL | overlay vehicle (type 435, class 39), rooms 46-48 | row 51 pig cop, 3095 | untouched |
| 1 DUKE HILL | moving block (type 617, class 43), room 31 | row 27 pig cop, 2723 | untouched |
| 3 GOLD AND GUNS | overlay vehicle (type 435, class 44), rooms 1-3 | rows 28, 29 pig cops, about 2800 | untouched |

Spawners held for a level script (row flags `0x10010`) other than the
train's: TIME TO KILL rows 3, 4 (room 30), 11-14 (room 56), 57-59 (room 61),
DUKE HILL rows 16, 37 (room 67). No mover passes near them.

## Method

1. **Static scan (S)** `recomp/analysis/d17cb/ovr_scan.py` (local): every
   overlay function's calls and constant arguments.
   - `0x80091c88(_, N, CLASS, STATE)` starts level object N (table
     `0x800d2550`): class byte `+0x15`, the active list (head `0x800c5694`,
     list routine `0x8001c6dc`), state `+0x35`.
   - The key panel `0x80092a84(player, event, object, slot, N1, N2)` opens
     objects N1 and N2 as class 32 on use (event 3) when the item in slot is
     held. The TIME TO KILL booth's panel is how the train starts.
   - `sb CLASS,0x15(object)` stores with the object loaded from the table.
   - `0x80091828(node, target, mode)` wakes the spawner row linked to AI
     node `node` (table `*0x800d2548`, 32 bytes, `+0xe` the row): clears row
     flags `0x10010`. Called by levels 0-2 only.
   - The executable itself starts one object (`0x80097830`, a destroyed type
     262 opens table 18); the class handler table `*0x800dd850` gives each
     class's controller, overlay or executable.
   - Classes: 32 (`0x80093444`) is the door, which moves no object; 43
     (`0x80093bcc`) relinks its object as it moves (lifts, platforms, the
     wardrobe); 45 unlinks; the overlays add their own (the train's class 31
     `0x800cc870`).
   101 (object, class) pairs in levels 0-3 and 5-11. Level 12, the challenge
   stages and the boss levels start none.
2. **Developer command** `goto setpiece N CLASS` (`goto.inc`, Modernized,
   developer): starts level object N the way `0x80091c88` does, with no key,
   switch or level state checked first. The log line names the object, type,
   position and old class.
3. **Set-piece lab (M)** `recomp/analysis/d17cb/sweep.py --setpieces`
   (local): offscreen, a private settings copy at EXTENDED, first person,
   60 Hz, empty cards, `DNTTK_REACH_KEEP=0`, god mode. For each pair: reload
   the level, `goto` the nearest atlas standing point past the original
   radius plus 3000 (26499-31700 units in the cases above), wait 4 s for
   EXTENDED to create the far enemies, start the set piece and watch 15 s.
   Every 45 frames it reads all room objects (2 MB RAM) and every spawner row
   with its actor: movers with their paths, row flag changes, deaths, and the
   D17CA detector's `[TTK reach hazard]` lines.
4. **Room tour (M)** `sweep.py` (no flag): every room of the 21 levels with
   `goto room R quiet`, 1 s each, the same sampling (803 arrivals of 920
   rooms). Catches movers that run on their own and anything the detector
   sees.
5. **Leads** `leads.py`: a spawner is near a mover when its spawn point is
   within the mover's prop radius (model `+2`, 9573 for the train) plus 1536
   of the sampled path. A hit is a death past the original radius or a
   health drop the detector confirms. `page.py`, `shots.py` and
   `build_page.py` make the situations, the pictures and the page.

Validation: with the keep list off, `goto setpiece 1 31` in TIME TO KILL,
Duke 31488 units away, reproduced D17CA exactly. The train ran to its crash,
rows 62-64 woke (`0x10010` -> 0), rows 63 and 64 died (`0x40000404`), and
the detector reported spawners 63 and 64 with their list lines. A rerun of the
four near cases recorded the live rows. Every enemy near each path existed,
dormant, while its set piece ran.

False leads removed (M):

- BLOOD BATHS: eleven rows read 8000 health, then 3750 or 2000, far from
  Duke. A probe (`probe12.py`) shows a Necro is created with 8000 and a pig
  cop with 3750. The reading was an actor slot changing hands at a cap
  replacement, not damage. The detector, which tracks each actor, counted
  0 hits.
- GOLD AND GUNS row 43, type 1044 (the vest pig), died 1950 units from
  Duke: it blows itself up by design (note 412), inside the original radius.
- Enemies' drops (spawner contents) and gibs falling where they died.

E at each level-object-table entry (`sweep.py --use`) did not start the
train from any distance: the booth's panel needs the subway key first. The
gates are why the sweep starts set pieces directly.

## Limits

- Set pieces started some other way than these calls (for example data the
  executable reads) are not covered. The overlays' own controllers can move
  objects they find by type, as the train's crash debris does.
- Hazards that harm only a moving enemy (lava, fire) and chains that need
  earlier steps were not simulated. The lab started each set piece from its
  current state with Duke at one far point.
- The cap (20 live enemies at EXTENDED) decides which far enemies exist; a
  different Duke position can make others exist.
- The pictures are offscreen lab shots at each review point (llvmpipe).
- The D17CA detector keeps watching in play and logs a ready list line for
  any new case.
