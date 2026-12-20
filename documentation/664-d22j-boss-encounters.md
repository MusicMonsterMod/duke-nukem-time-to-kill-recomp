# D22J - Boss encounters

Job: [D22J](../jobs/campaign-performance.md#d22j---boss-encounters).
Matrix: [note 330](330-d22e-campaign-matrix.md) (Boss column, row note 18).
Date: 2026-12-20, dev build (`build-local`) at `b026597`.
Status: Done, user-accepted 2026-12-20.

## Result

The campaign has three boss encounters, one per boss level, and no boss fight
inside any other level. Each boss was fought from full health with aimed fire
in Modernized, first and third person, and killed; its death fired the level's
own end, the level-end page opened and CONTINUE reached the game's next level
(THE REAPER to OBEY OR DIE, WING'ED DEATH to PIG FACTORY, MOLOCH to the
ending). No failure was found, so no follow-up job was filed.

| Level | Boss | Health | First person | Third person | Next |
| --- | --- | ---: | --- | --- | --- |
| 27 THE REAPER | type 61 | 20000 | A win, 101-110 s | A win, 36 s; A win with Duke mortal, 37 s | OBEY OR DIE (5) |
| 28 WING'ED DEATH | type 901 | 22500 | A win, 118 s (one earlier run stopped at half health, below) | A win, 128 s | PIG FACTORY (9) |
| 29 MOLOCH THE GATEKEEPER | type 62 | 25000 | A win, 123 s; U win (D20L playtest) | A win, 113 s | the ending (game mode 2) |

A = automated, offscreen; U = the user's play.

## Which encounters exist

- The boss levels are 27-29 (E1L5-E3L5). Each places exactly one spawner row,
  the boss (`*0x800de720` row 0, enemies left 1, placed 1); the `spawn enemy`
  list of each offers only its boss type.
- The boss health bar is drawn by the game's composition (`0x80026a6c`, through
  `0x8002bc18`) only in levels 27-30 while `*(*0x800de720 + 4)` lives (note
  645). Level 30 is the cut fourth boss (note 560), not reachable in the
  campaign.
- No boss type is placed in any other level (D22I, note 412), and the boss
  exits are the only level ends keyed to a kill (note 620: enemies left <= 0,
  then the exit call 3).

## Method

`recomp/tools/local/boss_lab.py` (tracked). Each fight is its own private
offscreen game through `atlas` (private profile copy with the player's own
aiming settings, AUTO AIM HITSCAN and weapon aim `view`; empty private cards;
the player's saves and profile hashed unchanged by `atlas.Guard`).

- `level force #N`, `dnstuff`; god mode unless `--mortal`.
- The camera is turned onto the boss's aim point (`+0xEC`) with real mouse
  counts. Degrees per count are measured at the start of each fight (one small
  turn each way): the controls' own `mouse_deg` reports the base rate, before
  the profile's sensitivity, and aiming with it overshot four times and
  diverged.
- The mouse button fires; weapons in a fixed order (shotgun, gatling, RPG,
  energy weapon, Desert Eagle, flamethrower, buffalo rifle), 12 s each, ammo
  refilled with `dnstuff` before each draw. No write to the boss.
- Duke stays put. If 10 s pass with no damage he is placed 2500 units from the
  boss facing it (`goto`, in the air for WING'ED DEATH), counted in the report:
  0-3 per fight. The bosses roam their arenas and a lab that never walks would
  otherwise wait for them.
- After the kill: exit state `0x800c5684` >= 6, the level-end page
  (`vista_lab.end`), CONTINUE, then the next level in play or, after MOLOCH,
  game mode leaving play.

## Damage per weapon (god-mode fights, 12-13 s of fire each)

| Weapon | THE REAPER | WING'ED DEATH | MOLOCH |
| --- | --- | --- | --- |
| RPG | 12000-14000 | 1200-10800 | 12000-12900 |
| Gatling | 4600-5100 | 100-6400 | 3000-5500 |
| Desert Eagle | 1900 | 45-2000 | 2000-2100 |
| Shotgun | 660-880 | 0-3100 | 440-3700 |
| Buffalo rifle | 750 | 110-1250 | 1250 |
| Flamethrower | **0** | **0** | 1600-1900 |
| Energy weapon | **0** | **0** | **0** |

WING'ED DEATH's spread is range: it flies the arena and the low rows are
passes fought at 18000-28000 units.

### The energy weapon and the flamethrower do not hurt these bosses

Checked as a possible recomp fault (D22D once broke the energy weapon), and
found to be the game's own rules:

- Every boss is in its room's targetable list (20 of 20 samples each), the set
  both the original acquisition `0x800587C8` and the D22D lock read.
- View aiming: the beams lock onto the boss (THE REAPER 96 of 96 beams,
  WING'ED DEATH 77 of 84, MOLOCH 48 of 96), and the original acquisition chose
  the same actor (`ttk-view-beam ... original=` the boss). No damage.
- Weapon aiming `original` (none of the D22D code runs: 0 `ttk-view-beam`
  lines): the game's acquisition locks THE REAPER (67 beams) and WING'ED
  DEATH (83); still no damage. MOLOCH got no original lock from that spot.
- The beam updater `0x800733C8` reaches the type handler
  (`0x800C5ECC[actor +0x16]`, call at `0x80073848`) only after its wall test
  (`0x80076984`) and its in-between test from Duke's eye (`0x80060980`,
  `$s6`); for the bosses no damage results either way.
- Flamethrower from 700 and 1000 units, view and original aiming: THE REAPER
  and WING'ED DEATH untouched, MOLOCH damaged (504 in one burst).

Evidence label: the recomp's original-aiming path (A). A DuckStation check
of the original was not run; the user's play can confirm.

## The bosses fight back

`--mortal`, Duke standing still and never dodging:

| Run | THE REAPER | WING'ED DEATH | MOLOCH |
| --- | --- | --- | --- |
| First person, all weapons | Duke died at 21 s | died at 30 s | died at 30 s |
| Third person, all weapons | **won** in 37 s, Duke at 65 health | died at 27 s | died at 37 s |

A third pass with the RPG and gatling only (20 s each): THE REAPER fell to
5186 in third person before Duke died at 50 s; MOLOCH to 21096 and 22133. In
WING'ED DEATH Duke died within 4 s in both views: he starts in a narrow
corridor with the boss 29000-32000 units away behind walls, and the lab's
first rocket burst against the wall in front of him (a lab artifact, not the
boss).

So each boss's attacks reach and hurt Duke in both views. Winning without
moving is not the measure; difficulty and feel are the user's playtest.

## Playtest fix: no sound effects after dying to THE REAPER

Reported in the playtest: after Duke died fighting THE REAPER, the music
played on but no sound effect played again (death, CONTINUE, all later play
in the level).

Cause, an original bug that our death scene (D42) exposes. The sound system
keeps its sound nodes in one pool (`*0x800c39bc`, `*0x800c39c0` nodes of
0x78 bytes): the playing ones on a doubly linked list (`0x800da5b8`, +0
next, +4 previous), the free ones on a singly linked list (`0x800da5b0`). +8
is a node's state; the free (`0x800685ec`) clears it, and a stop by handle
(`0x8006af44`) stops only a node whose state is not 0.

- The sound update's per-node step (`0x80069acc`) runs a fading sound's
  fade (`0x80068d84`), which frees the node when the fade ends
  (`0x80068f9c`, `0x80068fb4`), then writes back the state it read on entry
  (`0x80069b68`: `sh flags & 0xcfff, 8(node)`). The freed node sits on the
  free list looking live.
- THE REAPER's level code keeps its arena loop's handle (`0x800cbfb4`) and,
  on each state change (`0x800cb0e8` on), stops it and plays the next loop.
  When Duke dies, the loop (id 0x11000) fades out and ends. Under our death
  scene the boss keeps changing state while Duke lies there, and its stop
  finds the freed node live and frees it again. `0x8009ba6c` unlinks it
  through its stale previous link, which joins the playing list to the free
  list, and the free list's head links to itself.
- From then on the update walks free nodes as playing sounds, and no new
  sound gets a voice until the level is loaded again. The CD music is not on
  the list.

MEASURED (lab `recomp/analysis/d22j/`, local; private offscreen games, music
volume 0 so the output tap carries only sound effects):

- The stray state appears on every death in the arena: the free list's head
  is the boss loop, state 0x8103, right after the death.
- The double free showed up on the boss's next play (`0x8006b270`, return
  `0x800cb1c0`) in about 1 death of 4-6, by the boss's timing. Then 0 sound
  effects after CONTINUE (no voice keyed, the list running into free nodes).

Fix (Modernized, `recomp/src/ttk/sound_nodes.inc`): at every frame flip
(`0x8001fcbc`, which the main loop calls right after the sound update,
`0x80023524`), each node on the free list gets the free state again, as
`0x800685ec` left it. Nothing reads a free node's state except a stale stop,
which now finds the node stopped. Vanilla keeps the original's behavior. The
developer switch `DNTTK_SOUND_LIST_CHECK=1` checks at each flip that the two
lists share the pool, and prints both lists once if they do not.

Verified (MEASURED, dev build): 16 deaths in the arena with the fix and
CONTINUE, then 8 more on the clean build (3 of them killed by THE REAPER
itself). The repair cleared the stray state on every death, the developer
check never found the lists broken, and every run that came back into play
had its sound effects (9-15 voices, as before the death). Two runs of the 8
and three of the 16 stayed in the pause menu: the lab's 50 ms Escape tap did
not close it. One more run never died: the boss did not kill the standing
lab Duke within 120 s. Before the fix, the same route lost every sound
effect in about 1 death of 4-6.

## Playtest (2026-12-20)

The user fought all three bosses in this build: every fight worked, and the
sound fix above held after a death to THE REAPER. Observation only, no
change: WING'ED DEATH is very easy, which matches the original's own
balance rather than anything of ours. Rebalancing is not wanted.

## Notes

- One first-person WING'ED DEATH run stopped at 11739 of 22500 after the
  300 s limit: the boss stayed 18000-28000 units out, circling, and the lab's
  repositions kept landing behind it. The rerun won in 118 s. Not a control
  fault: the aim converged (median error 0.2-1.0 degrees) whenever the boss
  was in range.
- The enemies-left count `0x800d253c` ends at 0, -1 or -2 after a boss
  kill (RPG splash landing on the dying boss); the exit tests <= 0 and the
  statistics page reads 1 OF 1. Harmless.
- THE REAPER's and MOLOCH's arenas had no sky before D17CE; the lab's shots
  show the lent sky and the D17CE1 horizon.

## Not covered

- The ending after MOLOCH beyond its start is D22M.
- 847 and 848 (not bosses) stay with D22I1.
