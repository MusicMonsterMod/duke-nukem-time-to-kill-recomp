# D26D - Level numbering from the game's own progression

Status: **Needs playtest** (2026-12-08). Parent: D26A ([note 101](101-d26a-level-select.md)).

The D26A console numbered levels by the game's internal index (`0x800be570`):
0-3, 5-12, 21-29, with gaps and the bosses at 27-29. "Level 12 has this bug"
could mean the twelfth level played or index 12. D26D numbers every level by
the order the campaign plays it, taken from the game's own next-level routine,
and shows it as Duke 3D style episode codes (E1L4), the layout the user chose
(option E of the five drawn, a private design canvas). The index stays
addressable as `#N`. Hidden levels open only with `level force #N`.

## The authority: the next-level routine (owned SLUS-00583, code)

The statistics screen's exit (`0x80028124`) sets `index = next(index, 0)`.
`next` is `0x80027fc0`: indices 29 and up (`sltiu 0x1d`) return `index + 1`;
below that a 29-entry jump table at `0x800135c4` picks the case. Disassembled
from the owned executable (capstone), with the challenge item flag
`0x800d79f6`:

| Index | Next | With the challenge item |
| ---: | ---: | ---: |
| 0 | 1 | 21 |
| 2 | 3 | 22 |
| 3 | 27 | - |
| 5 | 6 | 23 |
| 7 | 8 | 24 |
| 8 | 28 | - |
| 9 | 10 | 25 |
| 11 | 12 | 26 |
| 12 | 29 | - |
| 21-26 | 1, 3, 6, 8, 10, 12 | - |
| 27, 28 | 5, 9 | - |
| every other index 0-28 | index + 1 | - |

29's next is 30, past the levels: the statistics exit plays the ending there
([note 600](600-d22f-load-handoff-sweep.md), D22F, verified the whole chain in
play).

## The numbering

A new game starts at index 0; following `next` until the level whose next is
past the levels gives the campaign. The challenge stages are the levels whose
`next` with the challenge item differs, in the order their levels come.

Each boss closes an episode, so the codes follow from the order: episode e,
level l is `E<e>L<l>`; a challenge stage is `E<e>C<k>`, the k-th found in
episode e. The play-order number (1-15, the guide's) and `cN` still parse.

| Code | Played | Index | Name | Era | Kind |
| --- | ---: | ---: | --- | --- | --- |
| E1L1 | 1 | 0 | TIME TO KILL | Present day | campaign |
| E1L2 | 2 | 1 | DUKE HILL | Old West | campaign |
| E1L3 | 3 | 2 | MINER 69ER | Old West | campaign |
| E1L4 | 4 | 3 | GOLD AND GUNS | Old West | campaign |
| E1L5 | 5 | 27 | THE REAPER | - | boss |
| E2L1 | 6 | 5 | OBEY OR DIE | Present day | campaign |
| E2L2 | 7 | 6 | FAMILY JEWELS | Medieval | campaign |
| E2L3 | 8 | 7 | RESISTANCE IS FEUDAL | Medieval | campaign |
| E2L4 | 9 | 8 | HOLY TERROR | Medieval | campaign |
| E2L5 | 10 | 28 | WING'ED DEATH | - | boss |
| E3L1 | 11 | 9 | PIG FACTORY | Present day | campaign |
| E3L2 | 12 | 10 | HOG HEAVEN | Ancient Rome | campaign |
| E3L3 | 13 | 11 | LET THE GAMES BEGIN | Ancient Rome | campaign |
| E3L4 | 14 | 12 | BLOOD BATHS | Ancient Rome | campaign |
| E3L5 | 15 | 29 | MOLOCH THE GATEKEEPER | - | boss (then the ending) |
| E1C1 | c1 | 21 | CHALLENGE STAGE 1 | | from E1L1, back to E1L2 |
| E1C2 | c2 | 22 | CHALLENGE STAGE 2 | | from E1L3, back to E1L4 |
| E2C1 | c3 | 23 | CHALLENGE STAGE 3 | | from E2L1, back to E2L2 |
| E2C2 | c4 | 24 | CHALLENGE STAGE 4 | | from E2L3, back to E2L4 |
| E3C1 | c5 | 25 | CHALLENGE STAGE 5 | | from E3L1, back to E3L2 |
| E3C2 | c6 | 26 | CHALLENGE STAGE 6 | | from E3L3, back to E3L4 |
| #4 | 4 | TRUE GRIT | | hidden: cut level |
| #13 | 13 | MODERN 4 | | hidden: cut level |
| #30 | 30 | BOSS 4 | | hidden: cut level |
| #14, #31 | 14, 31 | animation test, sound test | | hidden: test maps |
| #15-#20 | 15-20 | two-player arenas | | hidden: arenas |

Names are the game's own (`0x800c3d2c`, D26A) and D61B's titles for the hidden
levels. Eras are the savestate panel's `level_era`. Boss levels are 27-29 as
in D20E ([note 183](183-d20e-statistics-research.md): no secrets row, boss
checks on the enemy count).

**Cross-check with the guide (web, 2026-12-08).** Seth Paul's GameFAQs FAQ
(faqs/3834, read from the archive.org copy of 2010-06-15; local copy
`research/d26d/gamefaqs-3834-2010.txt`) numbers its walkthrough "Level 1 -
Time to Kill" to "Level 15 - Moloch the Gatekeeper" in the same order, with
the bosses at 5, 10 and 15, and its challenge stages 1-6 come from levels 1, 3,
6, 9 (labeled "Resistance is Feudal", which is its level 8: a slip in the
guide; the game's table sends 24 from index 7, RESISTANCE IS FEUDAL), 11 and
13. Its cheat (Down x9, Up) is the title menu's level select, which "lets you
go to ANY level, including bosses and challenge stages", the 21 levels D26A
lists.

## Console

- `levels`, laid out as the design canvas draws it: a header line per episode
  (`EPISODE 1   OLD WEST`, the era of the episode's second level), its levels
  three to a row under it (`E1L4 GOLD AND GUNS`, bosses tagged `boss`), the
  episode's challenge stages last (`E1C1 E1C2 challenge`), a blank row between
  blocks; then the hidden levels as `#N NAME` rows (CUT LEVELS, TEST MAPS,
  2-PLAYER ARENAS). `*` marks the current level. Rows start with a tab (an
  empty label cell, so the cells color as entries) and cells end in three
  spaces, which widens the elastic columns; a line of one space draws as a
  blank row (an empty line has no height) and does not split a tabbed block.
- Colors: `EPISODE 1` heading white, the era a new console color, ember
  orange `#ff9f5a` (`Syn::era`; added to the local font picker as Console
  ember), `boss` gold and `challenge` cyan, codes green, names violet.
- `level` and `goto` each have one job (the user's decision): `level` takes
  the episode codes only (`level e1l4`, `level e1c1`) and refuses a number,
  `c1` or `#3`; `goto` takes the game's internal index only (`goto 3`,
  `goto 3 room 12`, `goto 3 at X Y Z`) and answers a code or `#N` with a hint
  pointing at `level`. `goto list` shows the index grid D26L4 built (era rows
  PRESENT DAY, OLD WEST, MEDIEVAL, ANCIENT ROME, BOSSES, CHALLENGE STAGES,
  then the hidden rows), `*` on the current level.
- Hidden levels open only with `level force #N` (any index 0-31, the `#`
  required), in either profile, so they are never opened by accident; `goto N`
  on a hidden index says so. Inside a hidden level `goto room R` works.
- Landmarks (`recomp/assets/atlas/landmarks.txt`) keep the index as their
  data; `goto landmarks`, `goto here` and `goto rooms` show the index.
- The savestate panel's slot line reads `LEVEL E1L4  OLD WEST` (sidecars still
  store the index). `lamp` listings show the code.
- Tools that drive the console (`atlas.py`, `pgo_train.py`,
  `performance_audit.py`) send `level force #N`, which travels to any index.

## dnscotty (Duke 3D's level warp)

Compared with EDuke32 (`source/duke3d/src/cheats.cpp`, `osdcmds.cpp`):
`scotty###` reads the first digit as the episode and the next two as the
level, both from 1; it fires on the third digit; a number that names no map
does nothing and says nothing; the warp is a level restart (`MODE_RESTART`);
it is taken on the death screen too. The console's `changelevel E L` is the
same cheat in a game.

Here (`cheat_codes.h` `scotty_number` and `CheatTyping`, `cheats.inc`
`scotty_travel`, `pc_input.cpp`): `dnscotty` then three digits, typed in play
(digits are fed once a code is being typed) or entered in the console. Levels
01-05 are `eXlY`, 06 and 07 the episode's challenge stages (`eXc1`, `eXc2`),
looked up through `level_parse`, so no hidden index is reachable. The travel is
`level_travel` (D26A's path); on the death scene the game menu's death hook
takes the cheat (`death_cheat_take` returns 2), `level_travel` skips the
dying check only there (`dead_ok`), the death screen stays held off and its
prompt down while the level ends. Silent on a bad number, as Duke 3D; a
refused travel (pause menu, two players) is logged only. Modernized only, as
every typed cheat; Vanilla unchanged.

## Implementation

`recomp/src/ttk/level_select.cpp`: `game_next` is an exact port of
`0x80027fc0` for the statistics exit's call (second argument 0). It is used
only after two SHA-256 guards hold, over the routine (`0x80027fc0`, 0x164
bytes) and its jump table (`0x800135c4`, 0x74 bytes); otherwise labels fall
back to `#N` and `level` takes no code (`level force #N` and `goto N` still work). The order is built once from the
port (`order()`), which also splits it into episodes at the boss levels;
`level_label` and `level_parse` (`level_select.h`) are the shared label and
parser. The console highlighter colors leading level codes and a trailing
`#N`. No hook, generated code or hashed header changed;
travel itself is D26A's unchanged path.

## Earlier reports re-mapped

| Report | Said | Index | Now |
| --- | --- | ---: | --- |
| D22C (Legacy controls on arrival) | Level 11 | 11 | E3L3 LET THE GAMES BEGIN |
| D23C (moat slowdown with Necros) | Level 6 | 6 | E2L2 FAMILY JEWELS |
| D23D (strip-club area slowdown) | Level 9 | 9 | E3L1 PIG FACTORY |
| D08T2 (pushable blocks) | first medieval level | 6 | E2L2 FAMILY JEWELS |

Notes and job logs written before D26D use the index (`level N` in them is now
`goto N`); D22E's campaign matrix ([note 330](330-d22e-campaign-matrix.md))
is indexed the same way.

## Evidence

See the D26D work log in `jobs/menus-ui.md`.
