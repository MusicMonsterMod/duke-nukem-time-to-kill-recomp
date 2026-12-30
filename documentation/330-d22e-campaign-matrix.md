# D22E - Campaign matrix and evidence baseline

Status: Done (user-accepted 2026-10-30; documentation only). Parent: D22. This note
is the D22 campaign matrix. D22F-D22O fill it in; each fills only its own
columns and records failures as separate jobs. No game runs, builds or code
changes were made for this baseline. Every cell is taken from an existing job,
note or user report, cited below, or is marked unverified.

## Evidence labels

| Label | Meaning |
| --- | --- |
| **U** | User playtest report (date and job cited) |
| **A** | Automated or offscreen run by an agent (job/note cited) |
| **I** | Inferred from code/data research; no run of that behavior |
| **-** | Unverified |
| n/a | Does not apply to this level |

A cell describes only what its source proves. A load-only arrival does not
prove a level can be completed. Scripted firing in a level does not prove
enemies take damage.

## Level identity and order

Level numbers are the console's internal indices (`level N`, `0x800be570`;
overlay file id `0x1ad + index`, [note 101](101-d26a-level-select.md)).
They are not the campaign's numbering. D26D established the campaign
numbering from the game's own next-level routine ([note
628](628-d26d-level-numbering.md)): episode codes E1L1 (index 0) to E3L5, the
bosses E1L5, E2L5 and E3L5 (indices 27, 28, 29); `goto N` takes the index
for an index. The
rows below follow index order. Known facts about the flow (I, [note
179](179-d20b-statistics-screen.md)):

- The statistics screen's exit picks the next level with `0x80027fc0`. A found
  challenge item leads to its challenge stage. Level 29 leads to the ending.
- Levels 27-29 are boss levels: no secrets row, and the boss checks use the
  enemy count ([note 183](183-d20e-statistics-research.md)).
- CHALLENGE FOUND is shown only for levels 0, 2, 5, 7, 9 and 11.
- The campaign ending plays VICTRY, then KILT on difficulty 3, then CREDIT
  (`0x80028178..0x8002819c`, [note 281](281-d18-fmv-reliability.md)).

Out of campaign scope (D22N): challenge stages 21-26, two-player arenas
15-20, and unused or test levels 4, 13, 14, 30 and 31.

## Shared baseline (applies to every row unless a row says otherwise)

- **Load (A, D26A 2026-10-04):** `level N` reached normal play in every one of
  the 21 selectable levels. Each had its own overlay resident (byte-equal to
  the disc apart from the scratch tail), the matching tag and health 100.
  Arrival was checked for a few seconds only.
- **Modernized controls (A + U, D22B 2026-10-04/05):** the control lease
  authenticates all 21 levels against the disc-derived rule. There were zero
  identity refusals in 60 s of scripted walk, run, strafe, turn, jump and fire
  per level. The user accepted D22B after a game-wide `level N` playtest. D22C
  fixed control mode carrying over after the console (U, 2026-10-05).
- **Native code (I + A, D23F, [note 105](105-d23f-fast-timing.md)):** level
  overlay code runs as compiled overlay libraries. The interpreter took about
  5% of the emulation thread on the one measured route (fast timing, slot 9,
  150%). D22G (A, 2026-12-20) measured every level along the campaign chain
  (row note 17).
- **Saves (A, D19Q/D20/D26A/D20B):** SAVE GAME / LOAD GAME savestates work as
  a system. D26A saved in level 1, traveled to level 5 and loaded back into
  level 1 with controls active. D20B saved the level-complete statistics
  screen for level 0, and its load continued to level 1. In Modernized, no
  game save is written to the memory card ([note 179](179-d20b-statistics-screen.md)).
  D22K (A, 2026-12-20) audited the round-trips per level (row note 16).
- **Movies (I + A, D18, [note 281](281-d18-fmv-reliability.md)):** the disc
  has eight movies, all on the startup route or the campaign ending. No level
  has its own FMV, so per-level movie cells cover in-engine scripted sequences
  only. Startup movies play (A). VICTRY, CREDIT and KILT played fully from a
  private table fixture (A); since D18F the recomp plays them itself, and the
  ending route from level 29 plays VICTRY, KILT and CREDIT once each with
  sound and returns to the title (A, D22L); the user reached it by play after
  MOLOCH (U, D20L). D18's research is accepted; note 281 leaves listening
  checks on a real audio device open.
- **Statistics handoff (A + U):** D20B (user-accepted) showed level 0, ended
  with end code 4, going through the statistics screen to level 1. D22A (U,
  2026-10-04) took level 0's portal by play into level 1. No other level's
  natural exit is recorded.

## Matrix

Column key: **Load** (arrival), **Handoff** (natural exit to the correct next
level), **Prog** (progression items and gates), **Enemies**, **Weapons**,
**Boss**, **Saves** (per-level round-trip), **Scripted** (in-engine sequences),
**Native** (per-level counters), **Played** (completed by play, start to exit).

| Idx | Name | Load | Handoff | Prog | Enemies | Weapons | Boss | Saves | Scripted | Native | Played |
| ---: | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | TIME TO KILL | A new game + select, 1st/3rd (13) | U (portal, D22A); A (D20B); A endlevel (13); A real exit by play, portal (14) | A items, locks, portal 1st/3rd (14) | A (12) | A 14/14 (12) | n/a | A (D20B); A all routes, 1st/3rd (16) | A 3 cameras, portal exit (15) | A 0 misses; 0.8k interp/field, overlay 18% (17) | U (1) |
| 1 | DUKE HILL | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit by play, lift exit (14) | A key, lock, exit 1st/3rd; papers D22H1 (14) | A; 540 explosives only, original (U) (12) | A 14/14 (12) | n/a | A (D26A); A all routes, 1st/3rd (16) | A area exit (15) | A 0 misses; 1.4k interp/field, overlay 48% (17) | U (3) |
| 2 | MINER 69ER | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, room 50 (13) | A key, lock, exit 1st/3rd (14) | A; 847 untested (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A area exit (13, 15) | A 0 misses; 1.5k interp/field, overlay 50% (17) | U |
| 3 | GOLD AND GUNS | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit by play, exit object 4 (14) | A switches, gate, exit 1st/3rd (14) | A; 605 turret cannot be harmed, original (U); 44 flyer: see level 7 (12) | A 14/14 (12) | n/a | U load (5); A all routes, 1st/3rd (16) | A area exit (15) | A 0 misses; 0.6k interp/field, overlay 2% (17) | U |
| 5 | OBEY OR DIE | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit by play, portal (14) | A crystals, portal 1st/3rd; key once, lock D22H2 (14) | A (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A 3 cameras, portal exit (15) | A 0 misses; 1.0k interp/field, overlay 31% (17) | U |
| 6 | FAMILY JEWELS | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, room 27 (13) | A key, jewels, wheel, exit 1st/3rd (14) | A (12) | A 14/14 (12) | n/a | U load (5); A all routes, 1st/3rd (16) | A area exit (15) | A 0 misses; 0.9k interp/field, overlay 33% (17) | U (7) |
| 7 | RESISTANCE IS FEUDAL | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, room 32 (13) | A carried keys, locks, exit 1st/3rd (14) | A; 44 flyer U (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A area exit (15) | A 0 misses; 0.6k interp/field, overlay 3% (17) | U |
| 8 | HOLY TERROR | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, object 11 (13) | A none; exit 1st/3rd (14) | A (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A teleporter exit (15) | A 0 misses; 0.6k interp/field, overlay 3% (17) | U |
| 9 | PIG FACTORY | A new game + select, 1st/3rd (13) | A endlevel (13); real exit gated, D22H2 (14) | A Lab Key, lock, crystals; Valve Room Key and portal D22H2 (14) | A (12) | A 14/14 (12) | n/a | U load (5); A all routes, 1st/3rd (16) | A 3 cameras; portal exit U (15) | A 0 misses; 1.1k interp/field, overlay 35% (17) | U |
| 10 | HOG HEAVEN | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, room 43 (13) | A keys, locks, exit 1st/3rd (14) | A (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A area exit (15) | A 0 misses; 0.8k interp/field, overlay 22% (17) | U (9) |
| 11 | LET THE GAMES BEGIN | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, object 20 (13) | A key, lock, exit 1st/3rd (14) | A; 44 flyer: see level 7 (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A teleporter exit (15) | A 0 misses; 0.6k interp/field, overlay 4% (17) | U (10) |
| 12 | BLOOD BATHS | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, object 9 (13) | A none; exit 1st/3rd (14) | A; 848 untested (12) | A 14/14 (12) | n/a | A all routes, 1st/3rd (16) | A 8 teleporters, teleporter exit (15) | A 0 misses; 1.4k interp/field, overlay 46% (17) | U |
| 27 | THE REAPER | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, boss kill (18) | n/a | boss damaged A (12) | A 7 weapons vs the boss; energy weapon none, flamethrower none on 27/28, original rules (18) | A win 1st/3rd, mortal win 3rd; next OBEY OR DIE (18) | A all routes, 1st/3rd (16) | A boss kill exit (15) | A 0 misses; 0.8k interp/field, overlay 17% (17) | U |
| 28 | WING'ED DEATH | A new game + select, 1st/3rd (13) | A endlevel (13); A real exit, boss kill (18) | n/a | boss damaged A (12) | A 7 weapons vs the boss; energy weapon none, flamethrower none on 27/28, original rules (18) | A win 1st/3rd; next PIG FACTORY (18) | A all routes, 1st/3rd (16) | A boss kill exit (15) | A 0 misses; 0.7k interp/field, overlay 16% (17) | U |
| 29 | MOLOCH THE GATEKEEPER | A new game + select, 1st/3rd (13) | A endlevel to the title (13); A boss kill, CONTINUE, the ending, the title by play, 1st/3rd (19) | n/a | boss damaged A (12) | A 7 weapons vs the boss; energy weapon none, original rules (18) | A win 1st/3rd, U win (D20L); next the ending (18) | A all routes, 1st/3rd; no statistics save after the final level (16) | A 4 teleporters, boss kill exit (15) | A 0 misses; 0.8k interp/field, overlay 23% (17) | U |
| - | Ending (VICTRY, KILT, CREDIT) | n/a | A the title by itself, then a fresh new game; Vanilla A (19) | n/a | n/a | n/a | n/a | n/a | A ending route, U (11, 15, 19) | A movie library native (17) | U |

**Played**, 2026-12-30 (D22O): the user confirmed every level and the whole campaign in order, played several times. No per-run dates or builds were recorded.

In every row, Load stands on the shared D26A/D22B baseline. The **Prog** "I
items" cells use the mission items the game itself names for each level
([note 114](114-d08a5-mission-tracking.md)), listed below. Levels 8, 12 and the
boss levels name no mission items, so D22H still has to check their gates
(switches, doors, scripted triggers) another way.

### Row notes

1. Level 0: the user's first-map pass inserted the security card and entered
   the next area (early project status). D26F's level crystals were
   user-accepted in level 0 (2026-10-07, [note 117](117-d26f-crystals.md)).
   D22A's portal exit was played from a mid-level save, not from the level's
   start.
2. Levels 0 and 1: D22D's energy weapon locked onto and damaged enemy types 3
   and 4 (A, [note 152](152-d22d-energy-beam.md)). No other weapon or enemy
   type has a per-level record. D22B's scripted fire was in every level, but
   it does not show that enemies take damage.
3. Level 1: D22A's arrival had movement, aim, fire, pause and view checks (A,
   user accepted it as playable, 2026-10-04). Its exit was not recorded.
4. Level 2: D29 recorded the bank-vault notes as a legibility problem, not a
   blocker (D29 canceled 2026-10-30, covered by the D08A5 mission inventory).
5. The user loads private saves in these levels (renderer jobs D17W level 3,
   D17X/D17AN level 6, handoff slot 5 LEVEL09). That shows the saves load. It
   does not audit their state.
6. Level 6: one debug-spawned Family Jewel was picked up live, and a spawned
   skeleton key set item 6 (A, note 114).
7. Level 6: Family Jewels played through (U, 2026-10-29, paraphrased speech
   to text, D17AM3/AM4 playtest). Whether the level's exit was reached is not
   recorded. D22O should confirm it.
8. Level 9: armed dodge rolls good (U, D22B playtest 2026-10-05). D23D notes
   a minor slowdown in the strip-club area.
9. Level 10: first-person height and costume kick good in the Roman/HOG HEAVEN
   era (U, D22B playtest).
10. Level 11: played at length with nothing wrong (U, 2026-10-29). D22C fixed
    the Legacy-controls start (U, 2026-10-05).
11. Ending movies: full playback from a private movie-table fixture (A, D18).
    The natural route through level 29's completion, and the difficulty-3 KILT
    condition, are unverified.
12. D22I (A, 2026-11-07/08, [note 412](412-d22i-enemies-weapons.md)):
    offscreen sweep, first person, view aim, AUTO AIM off. Every placed
    hostile type not named in the cell spawned and took damage (bosses
    included); all but the bosses were also killed in at least one level
    (type 1044 dies by itself). All 14 weapons damaged an enemy in every
    non-boss level, and every placed weapon and ammo pickup appears. Type 540 takes only
    explosive damage, the original design (U, 2026-11-08); 605 (a turret) cannot be harmed and must be deactivated, also the original (U); the flyers (44) die in play with the
    Desert Eagle via AUTO AIM HITSCAN (U, 2026-11-08); 847 and 848 could not be
    placed by the spawn tool then; D22I1 (2026-12-25) places both
    ([note 702](702-d22i1-spawn-places.md)). D22I accepted 2026-11-08.
13. D22F (A, 2026-12-02, [note 600](600-d22f-load-handoff-sweep.md)): every
    campaign level loaded from a new game and from `level N`, in first and third
    person, with its overlay byte-equal to the disc (level 0: two data bytes),
    health 100 and Modernized movement; `endlevel`, the statistics screen and
    CONTINUE reached the next level of the game's own table (`0x80027fc0`) on
    both routes; the six challenge detours went in and back out. The real exit
    was fired in levels 2, 6, 7 and 10 (room) and 8, 11 and 12 (object
    interaction) and handed off correctly; levels 0, 1, 3, 5 and 9 gate their
    exit on objectives (D22H, D22O).

14. D22H (A, 2026-12-03, [note 601](601-d22h-progression-sweep.md)): offscreen,
    no key or item cheat. Every named mission item obtained by play mechanics
    (walked over, taken from holders, dropped by the enemies that carry the
    TIME TO KILL and RESISTANCE IS FEUDAL keys) except PIG FACTORY's Valve Room
    Key; each lock took its item and fired its targets; exits fired by play
    after the progression and handed off correctly in 11 non-boss levels, first
    and third person. Level 2 item 7, level 6 item 8 and level 3's key are
    phantom names (note 517). Open: D22H1 (DUKE HILL paper device), D22H2 (PIG
    FACTORY Valve Room Key path and portal, OBEY OR DIE warehouse lock).

15. D22L (A, 2026-12-18, [note 659](659-d22l-scripted-sequences.md)): the
    only sequences that take Duke's camera or controls are the security
    cameras (levels 0, 5, 9), the teleport beam, the portal exit (0, 5, 9),
    the level ends and the ending movies; no level has its own movie. All nine
    cameras watched and stepped back with control returned (E stepped back
    only after D22L's fix); every level end fired once and handed off (level
    end lab, 13 of 15; 2 and 9 by their recorded real exits); the ending's
    VICTRY, KILT and CREDIT played once with sound, then the title. A black
    box over VICTRY's first second (the level end's fade held to its timeout
    over the movie) is fixed: a movie's first picture ends any fade under it.

16. D22K (A, 2026-12-20, [note 662](662-d22k-save-load-round-trips.md)):
    in every campaign level, first and third person, a mid-level pause SAVE
    GAME loaded back by F7 (debug load), pause LOAD GAME and F9 after travel to
    another level restored level, health, mission items, weapons and ammo,
    held item, selected weapon, position and Modernized movement (lease
    active in first person); the statistics-screen save loaded back onto the
    statistics screen and its CONTINUE carried the same state as a direct
    CONTINUE (14 levels; MOLOCH has no statistics save, the ending follows).
    LOAD GAME from the title and the death list resumed play. No lost state
    or failed load.
17. D22G (A, 2026-12-20, [note 663](663-d22g-native-coverage.md)): one
    campaign chain from a new game, measured per level in three phases: the
    load, 12 s of scripted play and the `endlevel` exit. The main EXE ran
    compiled in every level with no dispatch miss, interpreter abort or
    guard yield. The interpreter ran 37k-90k instructions/s in play (under
    0.2% of guest work): runtime-installed kernel code, the game's
    self-patched EXE pages and the level's own overlay code (no level overlay
    has a compiled library; 2-50% of interpreted instructions by level).
    MOVIE.OVR ran its compiled library in the ending. This is one route per
    level, not exhaustive coverage. No problem traced to interpretation.
18. D22J (A, 2026-12-20, [note 664](664-d22j-boss-encounters.md)): the
    three boss levels hold one boss each and no other level has a boss
    fight. Each boss was killed from full health by aimed mouse fire in
    Modernized (`tools/local/boss_lab.py`), first and third person; the
    kill fired the level's own end, the level-end page opened and CONTINUE
    reached OBEY OR DIE, PIG FACTORY and the ending. With Duke mortal the
    bosses' attacks killed a standing lab Duke in 20-50 s (one mortal win,
    THE REAPER, third person). The energy weapon hurts no boss and the
    flamethrower hurts only MOLOCH: the game's own rules, measured with
    original aiming too. MOLOCH was also beaten in the user's D20L playtest.
19. D22M (A, 2026-12-21, [note 670](670-d22m-end-game-flow.md)): the end
    of the campaign by play in Modernized, first and third person: MOLOCH
    killed by aimed fire, the level-end page, CONTINUE, VICTRY, KILT on the
    hardest difficulty, CREDIT played out (220 s) or skipped, the title by
    itself (PRESS START), each clip once through the recomp's player; a new
    game from that title started in TIME TO KILL with health, weapons, ammo,
    items and upgrades as at the first new game, W walked and the first-person
    lease was active. Vanilla's ending (`endlevel`, the original player)
    reached the original title and its new game started fresh. The ending
    grants nothing (I: `0x80028124` plays the movies and sets the title mode,
    no unlock). The god mode word outlives a new game, as in the original.

The user also reported medieval-era play (first-person height and kick good,
D22B; D23C moat/Necro slowdown). The level index for those reports was not
recorded, so they are not placed in a row.

### Mission items per level (I, note 114)

| Idx | Items the game names |
| ---: | --- |
| 0 | Subway Security Key, Transport Room ID, Red/Blue/Green Energy Crystal |
| 1 | Skeleton Key, Scrap of Paper, Old Note, Torn Paper |
| 2 | two Skeleton Keys |
| 3 | Skeleton Key |
| 5 | Warehouse Key, three crystals |
| 6 | two Skeleton Keys, three Family Jewels |
| 7 | Gantry Key, Valve Key |
| 9 | Lab Key, Valve Room Key, three crystals |
| 10 | two Skeleton Keys |
| 11 | Skeleton Key |
| 8, 12, 27-29 | none named |

## Extra modes (D22N scope)

| Mode | Status |
| --- | --- |
| Challenge stages 21-26 | Load A (D26A); entry from levels 0, 2, 5, 7, 9, 11 and return to the next level A (D22F, note 600); statistics-screen variants drawn by rewriting the level index (A, D20B); no music (D18E Todo); completion unverified |
| Two-player split-screen | D34B/D34C closed for now; not part of campaign acceptance |
| Two-player arenas 15-20 | Not reachable by level select; untested |
| Character and difficulty pages | Title pages re-implemented (D19J, user-accepted); difficulty effects on the campaign unverified |

## Known open issues that touch campaign play

None is a known progression blocker. D17AO (slot-11 ceiling hole, level 6)
is Deferred as an authored level gap. D18C (crackle at construction signs and
the train ledge) and D23D (level 9 slowdown) are Todo and do not block
progress. Note 281 leaves D18 listening checks open.

## What the sub-jobs fill

| Job | Columns |
| --- | --- |
| D22F | Load from a new-game route, Handoff for every level |
| D22G | Native |
| D22H | Prog (gates, switches and the item-less levels too) |
| D22I | Enemies, Weapons |
| D22J | Boss (27-29 and any boss fights inside other levels) |
| D22K | Saves |
| D22L | Scripted |
| D22M | Level 29 Handoff and the Ending row |
| D22N | Extra modes table |
| D22O | Played, with a user checklist; closes D22 |

## Gaps this baseline found

- No level other than level 0 has a recorded natural exit.
- No boss fight has any evidence. D22J (note 664) has since filled the Boss column.
- Enemy and weapon evidence existed only for levels 0 and 1, and only for the
  energy weapon. D22I (note 412) has since filled both columns.
- No per-level native counters existed. D22G (note 663) has since filled the Native column.
- Campaign order is still unknown until D26D. D22F and D22O need it to check
  "correct next level", so D26D should be done before or alongside them.
