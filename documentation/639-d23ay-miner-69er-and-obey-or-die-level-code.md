# D23AY - Level code in MINER 69ER and OBEY OR DIE (report)

2026-12-11. Status: Done (user-accepted 2026-12-11). Job:
[D23AY](../jobs/campaign-performance.md#d23ay---level-specific-code-in-miner-69er-and-obey-or-die-report).
Follows D23AU (note [635](635-d23au-visual-struggle-points.md)), which saw
these two levels' overlay code (above `0x800c0000`) among the billed costs
without naming it.

Method: the D23AU guest-cycle call profiler (`PSX_FNTRACE_S3_CYCLE=1`, its
rest and fight runs), the call ring's arguments for the hot routines (which
objects they run for), the objects' fields read live, and the EXE's code for
the routines below (read only; lab `recomp/analysis/d23ay/`, local).

## MINER 69ER: enemy thinking and movement traces

`0x800cb4e0` is the level's enemy think, called by the world update
`0x80025ac8` (return `0x80025c04`) once an update for each of five type 50
enemies (the spawn list's Necro), at rest 6k-14k units from Duke. Billed
cycles an update at rest (D23AU `L2-idle`):

| Routine | Cycles | What |
|---|---|---|
| `0x800cb4e0` (all) | 139k | the five thinks |
| `0x80080ed0` -> `0x80080c20` | 57k | movement collision: clears the touch flags in `+0x290`, takes the model's box through `+0x40`, traces from the enemy's position to two feeler points (`+0x184`, `+0x194`) with `0x800809d8` (15 an update), storing the hit at `+0x174` and reacting through `0x80080b90` |
| `0x800809d8` -> `0x80060980`, `0x8005d358` | 56k | the wall segment trace and floor query under each feeler |
| `0x80059004` | 27k | the room/object query the AI runs each update |
| `0x800598f0`, `0x800a7988`, `0x8005cd4c`, `0x800a84dc`, `0x800a8094` | 35k | targeting, sight and room bookkeeping |

`0x80080ed0` is also called from the EXE's enemy AI (`0x8006639c`, under
`0x80065454`). **Gameplay:** the traces decide where the enemies move. They
stay billed.

## OBEY OR DIE: enemy sight and enemy rounds

At rest the level code `0x800cc414` costs 22k. In a fight (D23AU `L5-fight`
and `L5-after`, the level's own types spawned) it rose to 171k-224k and
the projectile pool's handler to 135k-141k:

| Routine | Fight | After | What |
|---|---|---|---|
| `0x800cc414` (all) | 171k | 224k | the level's enemy think |
| `0x800a5aa8` -> `0x800a5958` -> `0x8006d980` | | 136k | line of sight from the enemy to Duke (`0x800d7198`) through the round segment query, 3 an update |
| `0x8006d328` -> `0x80076984` -> `0x80076330` | | 112k | the segment query's actor tests: 56 actor hit tests an update (native since D17BF12, billed at the original's measure) |
| `0x8006f7a4` (pool handler) | 141k | 135k | the enemies' rounds (kind 29): move `0x8006ed5c`, sweep `0x8006dd2c` with the same segment query and wall trace, actor tests `0x8006e2c0` |

The sight calls come from type 622 enemies (2 placed in the level); the
EXE's enemy sight routine `0x800a87cc` calls `0x800a5aa8` too. **Gameplay:**
sight decides whether they fire, the rounds hit. They stay billed.

## Does either level struggle?

No. With D23AW the composition no longer bills (OBEY OR DIE 160k-190k,
MINER 69ER 240k-270k before), and the measured fights leave a wide margin
(1.118M cycles an update at CPU SPEED 150%); the D23AZ survey has the
numbers. Neither level showed a slow update in D23AU or since.

## Proposals (for D23AZ)

Nothing cosmetic was found, so nothing for release. Possible V2 work, only
if crowds (the horde tier) make these levels struggle: an exact native port
of the feeler trace `0x800809d8` and wall segment trace `0x80060980`
(billed at their original measure: it saves host time, not emulated
cycles, as D17BF12 did for the hit test). Emulated cycles of gameplay stay
as they are (CPU SPEED 150%).
