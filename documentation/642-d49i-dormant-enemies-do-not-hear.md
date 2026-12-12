# D49I - Dormant enemies do not hear Duke's shots

2026-12-12. Status: Done (user-accepted 2026-12-12), with the delayed voice. Job:
[D49I](../jobs/weapons-combat.md#d49i---desert-eagle-shots-sometimes-play-a-drak-sound).
Modernized extended draw distance only; Vanilla and DRAW DISTANCE ORIGINAL
are unchanged.

## The sound

The Drak sound heard on some Desert Eagle shots is the enemies' "heard you"
voice, not a gun sound. It is original game code:

- Every noise (a round's impact, `0x80072338` after the impact sound at
  `0x80072328`; Duke's landings and the other 11 callers of `0x800a62f4`)
  walks the active list `*0x800c5694` (`0x8001c9f4` for the first entry, then
  `0x8001ca4c` from `0x800a64a8`, return `0x800a64b0`; node `+4` next, `+8`
  actor).
- An actor whose type can hear (type table `*0x800d2660`, word bit 0), with
  `+0x290` bit 0, state `+0x2a1` not 6 and `+0x2b0` 0, is asked
  `0x800a61f4`: within its state's radius (table `0x800c5ef4`, 20-byte
  entries) a random roll against the noise's loudness (`0x3fff` for rounds).
  There is no line-of-sight test.
- One that hears plays its type's voice once, `0x800a5668`: types `0x1a`,
  `0x5f`, `0x74`, `0x27a` play `0x5001`, types `0x39`, `0x27b`, `0x414` play
  `0x4001`, through `0x8006b270(id, actor + 4, 0x800)` (return `0x800a5720`),
  only while `+0x290` bit 1 is clear; then `+0x290 |= 2`, a timer `+0x296`,
  the noise's position `+0x2bc..+0x2c4` and, for Duke's noises, a mood byte
  `+0x2a0`.
- The sibling voices: `0x800a5580` plays `0x5000` / `0x4000` (the sight
  alert, from the AI at `0x800a88e4`), `0x800a5730` plays `0x5004` /
  `0x4004` (looping, handle kept at `+0x25c`).

Vanilla, MINER 69ER from the level's start, the first Desert Eagle shot
(Cross): four Draks (`0x5001`) and four pig cops (`0x4001`) call out in the
same tick, 8,000 to 17,000 units away through rock. Jump landings do the
same. The user chose to keep this original behavior.

## What we added to it

D17AQ (note [335](335-d17aq-draw-reach-report.md), `enemy_reach.inc`) keeps spawned enemies past the
original radius alive but dormant (their class controller is skipped each
frame), and D17BF3 keeps the ones over the level's own fighting count
waiting the same way (note [564](564-d17bf1-far-hits.md)). The original has neither: it removes enemies past its
radius and never has more than its cap. Both kinds stay on the active list,
so they heard every noise. Modernized MINER 69ER, the same first shot: five
Drak voices, three of them dormant enemies 18,000 to 33,000 units away
(actors in the Expansion 1 enemy pool, `0x9f10xxxx`).

## Fix

`enemy_reach.inc`, existing hooks only (codegen hash unchanged):

- Entry of `0x8001ca4c` with return `0x800a64b0` (`reach_noise_step`): the
  cursor is moved past every following node whose actor is dormant, so the
  loop never asks them.
- The first entry comes from `0x8001c9f4`, which is not hooked. If it is
  dormant, its voice is refused at the entry of `0x8006b270` (return
  `0x800a5720`, a0 = -1: the routine bails on a negative id), and at the
  loop's next step its `+0x290` bit 1, `+0x296`, `+0x2a0` and
  `+0x2bc..+0x2c4` are put back from the copy `reach_tick` takes of every
  dormant enemy each tick (skipped after a savestate load until the next
  tick).

Awake enemies, and dormant ones once woken (hurt, or Duke inside the
original radius), hear as in the original.

Debug JSON: `ttk_input` ... `enemies.noise` = `unheard` (dormant listeners
passed over), `restored` (first entries put back), `voices_refused`.

## Refinement: the voice a moment after the shot

The original plays the heard voice in the same update as the noise, so with
a gunshot it reads as part of the gun. In Modernized the voice is held
(`reach_noise_voice` refuses the call and queues it) and played from the
player update (`heard_voice_update`, after the steroids beat) after 280-520
ms of game time (frame step `0x800d21fc`, 300 units a second, so a pause
holds it), varied per enemy by a host-side generator, through the same call
`0x8006b270(id, actor + 4, 0x800)` on a private stack, from the enemy's
position then. It is dropped if the enemy changed type, died (`+0x32`,
`+0` bits 1-2) or went dormant, and on a savestate load. The hearing state
is set at once as before. Developer `DNTTK_HEARD_DELAY=0` (at once), `=MS`
or `=MIN-MAX`. Debug JSON adds `heard_delayed`, `heard_played`,
`heard_dropped`. MINER 69ER, Desert Eagle: voices at 332, 365, 432, 501 and
501 ms after the gunshot.

## Evidence

Lab `recomp/analysis/d49i/lab.py` (local; private apartment card copies,
offscreen, 60 Hz, `DNTTK_SOUND_TRACE=1`, which now prints `a1` and reads
positions of actors in the Expansion 1 pool):

| Run (MINER 69ER, level start) | Voices on the first shot | Farthest |
| --- | --- | --- |
| Vanilla, Desert Eagle | 4 x `0x5001`, 4 x `0x4001` | about 17,000 |
| Modernized before, Desert Eagle | 5 x `0x5001` (3 dormant) | about 33,000 |
| Modernized after, Desert Eagle | 2 x `0x5001`, 3 x `0x4001` | 16,582 (radius 27,120) |
| Modernized after, shotgun | 2 x `0x5001`, 3 x `0x4001` | 16,179 |

After: 39 shots, all 39 gunshot sounds (`0x1005`), 1,200 dormant listeners
passed over (31 dormant enemies), 40 first entries put back. GOLD AND GUNS,
DUKE HILL and TIME TO KILL from their starts: no enemy voices on 39 shots
(no enemy within hearing).

## Limits

- Enemies inside the original radius still call out when they hear a shot,
  through walls, as in the original (user choice).
- Note 630 reads descriptor byte 12 as 2D / positional; the sound routines
  (`0x80067000`-`0x8006c000`) never read the object's copy of it (`+0x70`),
  so that reading is unconfirmed. The voices are positional calls either way.
