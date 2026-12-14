# D20L2 - Challenge stage rewards, and the FAILED screen on black

Status: investigation done (2026-12-14); the FAILED screen is Todo. Job:
[D20L2](../jobs/menus-ui.md#d20l2---failed-challenge-stage-statistics-over-a-vista).

## The report

The user let E2C1 time out to see whether a failed stage withholds the Laser
Gatling, and still had it in the next level. A second run from another new
game, timed out with enemies left, ended without it. The question: does
clearing the enemies grant the reward even without reaching the exit, and is
that the original's behavior? Both failed runs ended on the original
statistics screen over black (FAILED).

## How a stage rewards (CODE, owned executable and LEVEL23.OVR)

- **One byte.** `player+0x85f` is `0x800d79f7`. It is both the challenge
  stages' done bits (bit `level - 21`, the page's COMPLETED / FAILED) and the
  weapon upgrade mask: completing a stage is the upgrade (D08G3, note 38).
- **Writers.** Only three instructions in the executable store to it:
  `0x8003fe2c` clears it in the per-level player setup `0x8003fd98` (skipped
  when the level started is a challenge stage, one player); `0x80083268`
  copies it back from the level-start inventory snapshot (`0x800dd038`, restore
  `0x800831cc`, used on restart); `0x800950dc` sets the stage's bit. No level
  overlay writes it.
- **The grant.** `0x8009501c`, every frame on a stage: once the enemies-left
  count (`0x800d253c`) is 0, the stage flags word (`0x800dd878`) gets bit 4
  (the exit opens, ALL ENEMIES DESTROYED); then, only while Duke stands on the
  exit pad (his `+0x17c` object of type `0xb3`), it sets flag bit 1, makes the
  exit call (`0x80094a38`, 3) and sets the stage's done bit.
- **The exit.** `0x800950f0`, on leaving the stage by any route: it restores
  the unlimited-ammo flag, clears the upgrade bit on the stage's record and,
  when the done bit is set, owns the base weapon and selects it; otherwise it
  selects the weapon Duke came with and takes the stage record away (unless
  flags bit 2).
- **The stage's setup** (LEVEL23.OVR `0x800cb628`): 2400 frames on the timer,
  unlimited ammo on, record 28 given (`0x8003f20c`) with the upgrade bit, base
  slot 7 kept for the exit; flags bit 2 when Duke already owned record 28.

So the reward is the exit pad, nothing else. Timing out never sets the bit,
whatever was killed.

## Measured (private offscreen labs, the user's UI slots 10 and 12 copied to `research/savestates/d08j13/`, local)

| Run | Done byte | Base Gatling | Next level |
| --- | --- | --- | --- |
| UI slot 10 copy, all ten brains killed (health set to 1, shot) | `0x0`, flags `0x4` | unowned | - |
| Same, timer out, GIVE UP, FAILED, CONTINUE | `0x0` | unowned | E2L1 without it |
| Enemies-left count written 0 (no kills) | `0x0` | unowned | - |
| New game, E2C1 ended at the pad | `0x4`, flags `0x5` | owned `0x9` in E2L2 | with it |
| Then main menu, new game | `0x0` | unowned | E2C1 again starts clean |
| UI slot 12 as saved | `0x4` already, flags `0x6` | owned `0x9`, 400 rounds | - |

UI slot 12 differs from slot 10 in Duke's block only by the base Gatling
(owned, upgraded, 400 rounds) and the done bit. Its flags bit 2 says record
28 was already owned when the stage began: that game had already won E2C1
before this attempt (a replay reached with `level e2c1`), so the reward was
there before the timeout. Once won, the bit is the upgrade for the rest of
that game, and failing a later replay does not take it back: the original's
design, not a loss of state.

Not run: Vanilla through its own fail page. The grant is in the original's
code (`0x8009501c`), which Modernized leaves alone; Modernized changes only
the page that sends GIVE UP's event (`0xfe`, the original's).

## The FAILED screen on black

A stage whose time runs out never reaches the exit countdown that D20L holds
for its vista. The REPLAY LEVEL / GIVE UP page (D42, ours) opens over play;
GIVE UP sends the original's `0xfe`, and the game runs its statistics mode
(game mode 2) on black: CHALLENGE STAGE N, FAILED, CONTINUE / SAVE GAME (lab:
mean brightness 2.5-5.8 after GIVE UP, 41 on the page before it). REPLAY
LEVEL never shows the statistics.

Sweep of the other routes in Modernized, one player: completed levels and
stages end over their vistas (D20L, D20L1, `level_end_lab.py`), console
`endlevel` too (D20L1), SAVE GAME from the page opens over the live vista;
the pause MAIN MENU and death QUIT TO MENU go to the title over the attract
demo, not to the statistics. So the failed stage is the one remaining
one-player route to the statistics on black. Two players (split screen,
D34B/C) keep the original statistics and are not covered.

## Proposed (D20L2)

GIVE UP on a stage, in Modernized: keep the level running as D20L's hold
does (Duke unseen and untouchable, the stage timer still), cut to one of the
stage's D20L1 vista spots and open our statistics page over it, reading
FAILED. CONTINUE then sends the original's `0xfe` and passes the original
statistics unseen (as D20L's CONTINUE does with -1); SAVE GAME over the vista
as D20L. Vanilla unchanged.
