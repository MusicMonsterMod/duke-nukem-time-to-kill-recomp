# D22M - End-game flow: final level, ending and return to title

Job: [D22M](../jobs/campaign-performance.md#d22m---end-game-flow-final-level-ending-and-return-to-title).
Matrix: [note 330](330-d22e-campaign-matrix.md) (level 29's Handoff and the
Ending row, row note 19).
Date: 2026-12-21, dev build (`build-local`) at `06fda57`. No game change.

## Result

The end of the campaign runs through to its normal conclusion in Modernized
with no hang, first and third person: MOLOCH THE GATEKEEPER killed by aimed
fire, the level's own end, the level-end page, CONTINUE, the ending's movies
(VICTRY, KILT on the hardest difficulty, CREDIT played out or skipped), the
title by itself (PRESS START) and a new game from that title that starts
fresh in TIME TO KILL with working controls. The original grants nothing for
finishing the game. Vanilla's ending also returns to the title and its new
game starts fresh. No defect was found, so no follow-up job was filed.

| Run | View | MOLOCH | Ending | Title (no key after CREDIT) | New game after it |
| --- | --- | --- | --- | --- | --- |
| Modernized, hardest difficulty | first | A win, 108 s | VICTRY, KILT, CREDIT (Escape after 20 s) | A, 62 s after CONTINUE | A fresh, W walks, lease active |
| Modernized, CREDIT played out | first | A win, 86 s | VICTRY, CREDIT (220 s) | A, 255 s | A fresh, W walks, lease active |
| Modernized, CREDIT played out | third | A win, 95 s | VICTRY, CREDIT (220 s) | A, 255 s | A fresh (below), W walks |
| Modernized | third | A win, 132 s | VICTRY, CREDIT (Escape after 10 s) | A, 45 s | A fresh, W walks |
| Modernized | first | A win, 105 s | VICTRY, CREDIT (Escape after 10 s) | A, 45 s | A fresh, W walks, lease active |
| Vanilla, `endlevel` | first | - | the original player (guest MDEC) | A, the original's title at 254 s | A fresh, the pad's Up walks |
| Earlier | - | U win (D20L playtest) | U ending, then PRESS START (D20L) | U | - |
| User playtest 2026-12-21, hardest difficulty | first | U win | U VICTRY, KILT, CREDIT | U | U a new game, played on |

A = automated, offscreen; U = the user's play. Every Modernized ending played
each clip once through the recomp's own player (0 emulated MDEC decodes), and
no run logged a dispatch miss, freeze dump or DMA fault.

## What the ending does (I)

The statistics screen's exit (`0x80028124`) checks the level index
(`0x800be570`): on 29 it plays VICTRY (`0x800aab18`), KILT (`0x800aac08`)
when the difficulty `0x800c3d7c` is 3, CREDIT (`0x800aabb8`), then sets game
mode 0, the title (`0x8001bb70`, `a0` 0). Each movie entry only loads
MOVIE.OVR and plays its clip. There is no write of an unlock, completion flag
or memory card save on this path, and the level index is not advanced: the
original grants no post-game reward. (Challenge stages are reached from the
campaign's own levels, D22F; KILT can be replayed by the pad cheat's movie
selector, note 560, which is not tied to finishing the game.)

## Method

`recomp/tools/local/ending_lab.py` (tracked; private profile copy, empty
private cards, offscreen; player files hash-checked by `atlas.Guard`):

1. A new game from the title by keys; Duke's state on arrival in TIME TO KILL
   is the reference.
2. `level force #29`; god mode and `dnstuff`; MOLOCH killed with the D22J
   boss lab's aimed mouse fire (`boss_lab.Fight`); god mode off again.
   `--kilt` writes difficulty 3 first (a RAM fixture).
3. The level's own end, the level-end page, Enter at CONTINUE.
4. Each movie as the recomp's player reports it, CREDIT played out
   (`--credit-skip 0`) or skipped by Escape; then no key until the game
   reaches the title by itself.
5. A new game from that title by keys; Duke's record compared with the
   reference: health, weapons, ammo, gadgets and mission items with the held
   weapon (`+0x2c4..+0x3c0`), the challenge and upgrade bytes
   (`+0x85e..+0x85f`) and the god mode word. Bytes that move by themselves in
   a quiet second (the level timer `+0x398`, the facing vector) are masked.
   Then W (Vanilla: the pad's Up) for 1.2 s, and the first-person controls
   lease.

Vanilla uses the console's `endlevel` (the lab's aiming is Modernized's) and
Cross on the original statistics screen until the guest's MDEC starts.

## Observations

- **Cheat state outlives a new game, as in the original.** The god mode word
  `0x800c3cc6` is not reset by a new game (the original's difficulty handler
  starts it; the word is the game's own). With god mode on, the D08Q4 rule
  also keeps the jetpack Duke was given (god mode grants it). Shown without
  the ending too: `dnstuff` and `dnkroz`, quit to the main menu, NEW GAME:
  god mode and the jetpack remain, every weapon, ammo and other item is
  reset; without `dnkroz` nothing remains. Not a D22M defect; noted for
  cheat work.
- **`player+0x858`, the energy weapon's lock list.** One third-person run
  arrived in the new game with `+0x858` = `0x800cf234`. It is the head of the
  list the acquisition (`0x800587c8`) builds from the shared list pool
  (`0x800ce418`, 1024 nodes of 12 bytes, built once at startup by
  `0x8001c5cc` from `0x8001b528`, never per level). The list stays until the
  next acquisition frees it (`0x8001c83c`) and is read only right after it is
  built (`0x80073220`), so a leftover lock is a few held nodes, not a dangling
  pointer. It did not recur in four probes (energy weapon at MOLOCH from
  2,100 units, at a spawned pig cop, then a level change). Not compared by
  the lab.
- **The title's level index** read 0, 2 or 6 after the ending: the title
  shows a level behind its pages. A new game from it started at index 0 every
  time.

## Matrix

Level 29's Handoff: A, the level-end page's CONTINUE starts the ending, first
and third person (D22J, D22M); U (D20L). Ending row: A ending route to the
title by play, first and third person, CREDIT played out and skipped, KILT on
the hardest difficulty, then a fresh new game (D22M); Vanilla A (D22M); U
(D20L).
