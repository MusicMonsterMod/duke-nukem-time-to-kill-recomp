# D22K - Save and load round-trips per level

Job: [D22K](../jobs/campaign-performance.md#d22k---save-and-load-round-trips-per-level).
Matrix: [note 330](330-d22e-campaign-matrix.md) (Saves column, row note 16).
Date: 2026-12-19/20, dev build (`build-local`) at `a61a211`.

## Result

No lost state and no failed load was found in any campaign level, so no
follow-up job was filed. Every save the player can make in Modernized came
back with the level, health, mission items, weapons and ammo, the held item,
the selected weapon, position and working Modernized controls; the
statistics-screen save carried the same state into the next level as a
straight CONTINUE.

| Check | First person | Third person |
| --- | --- | --- |
| Mid-level SAVE GAME (pause menu), then loaded by F7 (debug load), LOAD GAME (pause menu) and F9 | 15 of 15 levels | 15 of 15 levels (PIG FACTORY and MOLOCH with god mode, below) |
| Statistics SAVE GAME, CONTINUE (arrival A); load it, the statistics screen again, CONTINUE (arrival B); A and B carry the same state | 14 of 14 | 14 of 14 |
| MOLOCH's statistics screen | CONTINUE only: no SAVE GAME after the final level, by design (`stats_can_save()`, `level() < 29`); the ending follows | same |
| LOAD GAME from the title's main menu and from the death list (OBEY OR DIE) | 11 of 12 title loads (the miss: the lab's held Enter, below), 2 of 2 death-list loads | - |

## Method

Offscreen (`SDL_VIDEODRIVER=offscreen`), private copies of the D10B fixture
cards; the savestates of each run live under its private card folder. Player
saves and profile were hash-checked unchanged after every run. Lab scripts are
local in `recomp/analysis/d22k/` (`klab.py`, `sweep.py`, `routes.py`,
`titleloop.py`, `gen.py`).

First person ran as one campaign from a new game: each level was reached by
the previous level's statistics CONTINUE (levels 5 and up were rerun from
`level force #N` after a lab fault, below). Third person used `level force #N`
for each level. Per level:

1. **State.** `dnstuff`, `dnhealth`, `dnitems`, the pistol, a few shots, a hit
   through Duke's own damage handler (`hurt=1,2499`), a walk and a turn, so
   health, ammo, items and position all differ from the level start.
2. **SAVE GAME** from the pause menu into slot 9 (UI numbering), the way a
   player does it. The reference state is read on the paused SAVE GAME page,
   the moment the savestate captures.
3. **Travel away** with `level force #N` to another level, then **load**:
   - the debug port's savestate load (what F7 does),
   - pause menu LOAD GAME (YES on its prompt), the slot resumes play at once
     (D19Q's `resume 1`),
   - F9 quick load (the last slot used),
   each after a further hit and a walk, so a load that did not happen shows.
4. **Compare** after each load: level index, health (read the instant the load
   lands), mission items (`player+0x354+4*i`, items 6-16), the weapon record
   (owned flags and ammo, `player+0x2c4..+0x3c0`), the held item
   (`+0x3b8`), the selected weapon and upgrades (`+0x856..+0x85f`), the
   challenge flag (`0x800d79f6`), control scheme, position (within 64 units),
   then W held 1.2 s: Duke must move at least 500 units (or S from a wall) and,
   in first person, the control lease must report `active`.
5. **Completion:** `endlevel`; statistics screen SAVE GAME into slot 10;
   CONTINUE to the next level of the game's own table (arrival A, compared and
   walked); load slot 10 (the statistics screen comes back, same state as at
   the save); CONTINUE again (arrival B). A and B must agree on health, items,
   weapons, held item and scheme.

## Per level

Movement is the distance W moved Duke after the load, in game units.

| Idx | Level | Mid-level save, 3 loads (1st / 3rd) | Statistics save and load, carry (1st / 3rd) |
| ---: | --- | --- | --- |
| 0 | TIME TO KILL | ok / ok | ok / ok |
| 1 | DUKE HILL | ok / ok | ok / ok |
| 2 | MINER 69ER | ok / ok | ok / ok |
| 3 | GOLD AND GUNS | ok / ok | ok / ok |
| 27 | THE REAPER | ok / ok | ok / ok |
| 5 | OBEY OR DIE | ok / ok | ok / ok |
| 6 | FAMILY JEWELS | ok / ok | ok / ok |
| 7 | RESISTANCE IS FEUDAL | ok / ok | ok / ok |
| 8 | HOLY TERROR | ok / ok | ok / ok |
| 28 | WING'ED DEATH | ok / ok (a) | ok / ok |
| 9 | PIG FACTORY | ok (b) / ok (b, c) | ok / ok |
| 10 | HOG HEAVEN | ok / ok | ok / ok |
| 11 | LET THE GAMES BEGIN | ok / ok | ok / ok |
| 12 | BLOOD BATHS | ok / ok | ok / ok |
| 29 | MOLOCH THE GATEKEEPER | ok / ok (c) | n/a (no statistics SAVE GAME) |

(a) From the first save spot W moved Duke 197 units and S 466 after every
load, in both views. The same spot with no load at all gave the same 197 and
466: the arena's geometry, not the controls. From a second spot every load
moved him 658 with the lease active.
(b) At the level start Duke is under heavy fire: after the menu and F9
loads the position was already knocked back 265-459 units by the time it was
read, while the F7 load, read the same way, matched. Run in room 25 (`goto
room 25`) instead.
(c) Third person, the start areas killed Duke within seconds of each load
(health and position restored exactly at the load, then lost to fire, and
death drops carried steroids, D08A14); retaken with `dnkroz` (PIG FACTORY also
in room 25), so health was not a meaningful check there.

## Observations

- **F9 and Duke's facing.** In captured play Duke's body follows the view
  (`face_view()`, `modern_controls.cpp`), and a load reseeds the view from the
  restored camera, so after F9 the heading came back within one game unit
  (2254 against 2253, 0.09 degrees) of the save, three of three. The uncaptured
  lab let the body and the view part (a standing mouse turn does not turn the
  body there), and the F9 path then turned the body to the view; that is not a
  state a player can reach.
- **Death and steroids.** A load that drops Duke back into heavy fire can kill
  him within a second; death then clears carried steroids, as D08A14 designs.
  The load itself restored them.
- **A dead Duke has no SAVE GAME** on the pause list (D42); several lab misses
  were that.

## Lab notes for later save labs

- `DNTTK_TEST_INPUT` re-presses a held key every frame. A real keyboard's held
  keys are cleared when our menu hands control back (`menu_owns_keys()`,
  `pc_input.cpp`), but the test file's are not: an Enter held longer than about
  3 fields on RESUME or on a load reaches play as Start and pauses again. Use
  holds of 30-50 ms on the last key of a menu.
- `hurt=` acts once per change of word: the same word twice is one hit.
- `dnstuff` does not refill health; `dnhealth` does. `dnkroz` refills every
  update.
- Health and position move under enemy fire between a load and a later read:
  read them the instant the load lands (generation increment).
- `player+0x398` is a running timer, `+0x3bc..+0x3c3` Duke's facing vector:
  leave both out of inventory compares.
- `level N` takes episode codes since D26D; the index form is
  `level force #N`.

## Limits

- Offscreen, keyboard by test input; no gamepad. No Vanilla memory-card saves
  (Vanilla is unchanged by design; this job covers the Modernized saves).
- One save spot per level and view; state was set with cheats, not by playing
  to that point. Objectives are covered through the mission items and the
  savestate's whole-machine restore; no level's objective sequence was
  played across a load.
- Challenge stages and two-player are D22N's.
