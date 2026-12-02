# D22F - Level load and level-to-level handoff sweep

Job: [D22F](../jobs/campaign-performance.md#d22f---level-load-and-level-to-level-handoff-sweep).
Matrix: [note 330](330-d22e-campaign-matrix.md) (Load and Handoff columns, row
note 13). Date: 2026-12-02, dev build (`build-local`) at `ffa8649`.

## Result

No load or handoff failure was found, so no follow-up job was filed.

| Check | Result |
| --- | --- |
| Load, new-game route (first person) and level select (third person) | 15 of 15 campaign levels |
| `endlevel`, statistics screen, CONTINUE, expected next level | 14 of 14 on both routes; level 29 reaches the title |
| Challenge detours (in and back out) | 6 of 6 |
| Real exit fired, end sequence, correct next level | 7 of 12 non-boss levels |

## The game's level order

The statistics screen's exit (`0x80028124`) sets `index = next(index, 0)`
(`0x80027fc0`, jump table `0x800135c4` in the EXE). Decoded from the owned
executable:

| Level | Next | With the challenge item (`0x800d79f6` set) |
| --- | --- | --- |
| 0 TIME TO KILL | 1 | 21 |
| 1 DUKE HILL | 2 | - |
| 2 MINER 69ER | 3 | 22 |
| 3 GOLD AND GUNS | 27 THE REAPER | - |
| 27 THE REAPER | 5 | - |
| 5 OBEY OR DIE | 6 | 23 |
| 6 FAMILY JEWELS | 7 | - |
| 7 RESISTANCE IS FEUDAL | 8 | 24 |
| 8 HOLY TERROR | 28 WING'ED DEATH | - |
| 28 WING'ED DEATH | 9 | - |
| 9 PIG FACTORY | 10 | 25 |
| 10 HOG HEAVEN | 11 | - |
| 11 LET THE GAMES BEGIN | 12 | 26 |
| 12 BLOOD BATHS | 29 MOLOCH | - |
| 21-26 (challenge stages) | 1, 3, 6, 8, 10, 12 | - |

Level 29 goes to the ending and the two-player arenas (15-20) to the title
(`0x80028124`). The table also answers D26D's "authoritative order" question
for the campaign.

## Method

Offscreen (`SDL_VIDEODRIVER=offscreen`), private copies of the d10b fixture
cards, Modernized profile copy, player saves and profile hash-checked before
and after every run. Lab scripts are local in `recomp/analysis/d22f/`
(`lab.py`, `sweep.py`, `exits.py`, `exits2.py`, `gen_report.py`).

- **Chain (first person):** new game from the title (Enter until gameplay,
  22 s), then for each level `endlevel`, the statistics screen, Enter on
  CONTINUE, arrival, through level 29.
- **Select (third person):** `level N` for each campaign level in a second
  session, then the same `endlevel` handoff.
- **Each arrival:** mode 1 phase 2 end code 1 with the expected index; the
  resident overlay compared byte for byte with the disc file (minus the
  16-byte scratch tail); health; W held 1.5 s with the lease sampled while held
  (first person: lease `active`, FP effective; third person: FP off) and Duke's
  displacement (1,114-1,181 units in every level); the run log scanned for
  dispatch misses, fallbacks, refusals and freeze dumps (none); a screenshot.
- **Challenge:** `level N`, write 1 to `0x800d79f6`, `endlevel`, CONTINUE:
  arrival in the stage; then `endlevel` in the stage: arrival in the next
  campaign level.

Level 0's overlay differs from the disc in two data bytes (`0x800cc57c`,
`0x800cc580`) on both routes: variables the level writes, not code.

## Real exits

`endlevel` writes end code 4 directly. A level's own exit goes through more:

1. The main loop calls the per-level routine `0x800c5580[index]` (a table of
   constants in the EXE) every frame with the player (`0x80025d04`).
2. That routine, or an object-message handler it owns, calls `0x80094a38`
   with 3 (levels 1-3, 6-8, 10-12, 27-29) or 2 (levels 0, 5, 9) when Duke
   meets the exit condition. Each campaign overlay has exactly one such call.
3. `0x80094a38(3)` sets the exit state `0x800c5684` to 6 and counts the
   completion (player +0x279); case 2 sets 1 and starts `0x800945ec`.
4. The main loop's exit sequence runs (about 4 s), writes end code 4 and the
   statistics screen follows.

Two passes looked for each exit with Duke invincible (`dnkroz`, `goto ...
safe quiet`): every room of the level (`goto room R`, 1.3 s each), then, with
`dnkeys` and `dnitems`, beside every placed object (`goto object N`, E pressed
twice, a step forward). The exit state read 7 when found.

| Level | Exit fired by | Statistics after | Next level |
| --- | --- | --- | --- |
| 2 MINER 69ER | room 50 | 3.9 s | 3, correct |
| 6 FAMILY JEWELS | room 27 | 3.8 s | 7, correct |
| 7 RESISTANCE IS FEUDAL | room 32 | 3.8 s | 8, correct |
| 10 HOG HEAVEN | room 43 | 3.8 s | 11, correct |
| 8 HOLY TERROR | object 11 (room 45) | 4.5 s | 28, correct |
| 11 LET THE GAMES BEGIN | object 20 (room 38) | 4.6 s | 12, correct |
| 12 BLOOD BATHS | object 9 (room 11, the exit teleporter) | 4.5 s | 29, correct |

Levels 0, 1, 3, 5 and 9 did not start their exit in either pass. Their exit
cases test level progress first; GOLD AND GUNS' exit object, for example,
needs `0x800dd878 & 7 == 7` (three progress flags) before message 3 opens it,
and DUKE HILL's checks the object's own state byte (+0x35). These were not
forced: reaching them is D22H (progression) and D22O (play). The boss levels'
exits are the boss defeat (D22J).

## Limits

- Load and handoff only: no level was completed by play.
- Arrivals were watched for a few seconds each.
- After level 29's statistics screen the game was at the title within the
  25 s of Enter taps; those taps can skip the ending movies, so the ending is
  still D22M's.
- The challenge stages were entered and left with `endlevel`; playing them is
  D22N.
