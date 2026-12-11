# D23AZ - Struggle points review and V2 cut

2026-12-11. Status: Done (user-accepted 2026-12-11). Job:
[D23AZ](../jobs/campaign-performance.md#d23az---struggle-points-review-and-v2-cut).
Closes the D23AU family: D23AV (note [636](636-d23av-casings-and-rocket-smoke.md)),
D23AW ([637](637-d23aw-view-composition-off-the-clock.md)), D23AX
([638](638-d23ax-sprite-rounds-at-180hz.md)), D23AY
([639](639-d23ay-miner-69er-and-obey-or-die-level-code.md)).

## The survey again

The D23AU survey (`fight.py` in every campaign level: rest, a spawned fight
of the level's own enemy types, the aftermath; then HOG HEAVEN's spot with
each weapon) on the build with D23AV-D23AX in, desktop, private offscreen
runs at 180 Hz. Billed cycles an update, busy (the frame minus the VSync
wait) / the view composition; before is D23AU (note
[635](635-d23au-visual-struggle-points.md)). Budget: 1.118M an update (CPU
SPEED 150%).

| Level | Rest | Fight | Aftermath |
|---|---|---|---|
| TIME TO KILL | 461k/154k -> 315k/23k | 437k/125k -> 292k/19k | 512k/161k -> 316k/23k |
| DUKE HILL | 662k/251k -> 437k/22k | 785k/272k -> 479k/22k | 762k/246k -> 518k/29k |
| MINER 69ER | 633k/241k -> 423k/29k | 761k/272k -> 523k/24k | 731k/268k -> 497k/37k |
| GOLD AND GUNS | 260k/80k -> 205k/21k | 476k/132k -> 366k/22k | 363k/107k -> 332k/28k |
| OBEY OR DIE | 348k/168k -> 216k/30k | 677k/161k -> 282k/25k | 762k/189k -> 309k/37k |
| FAMILY JEWELS | 806k/490k -> 338k/22k | 856k/476k -> 349k/18k | 875k/528k -> 351k/23k |
| RESISTANCE IS FEUDAL | 390k/153k -> 274k/30k | 461k/137k -> 286k/24k | 573k/232k -> 331k/31k |
| HOLY TERROR | 330k/98k -> 274k/21k | 536k/180k -> 301k/18k | 588k/222k -> 253k/23k |
| PIG FACTORY | 568k/349k -> 260k/22k | 584k/290k -> 270k/15k | 840k/400k -> 319k/18k |
| LET THE GAMES BEGIN | 339k/231k -> 129k/21k | 583k/295k -> 266k/20k | 489k/271k -> 221k/25k |
| BLOOD BATHS | 351k/126k -> 248k/23k | 405k/103k -> 277k/19k | 400k/130k -> 257k/24k |

HOG HEAVEN's spot (wall jets), each weapon fired:

| Weapon | Before | After |
|---|---|---|
| none (rest) | 523k/74k | 460k/22k |
| 2 | 580k/62k | 456k/18k |
| 3 | 540k/62k | 485k/19k |
| 4 | 521k/60k | 438k/22k |
| 5 | 528k/60k | 469k/17k |
| 7 | - | 666k/27k |
| 8 flamethrower | 899k/180k | 813k/139k |
| 0 | - | 605k/20k |

The busiest scene in the campaign survey went from 875k (78% of the frame)
to 523k (47%). Fights in fight-heavy levels gain 200k-500k of headroom for
crowds. No run had a slow update except the flamethrower at the wall jets
(below). Fights differ run to run (spawned enemies play out differently), so
compare the composition column first; the busy column is a guide.

## What is left (decided)

| Item | Cost | Decision |
|---|---|---|
| Flamethrower at HOG HEAVEN's wall jets: 3-field updates (5 in 40 updates here, 10-11 in the D23AW runs before and after) | world update 764k: the jets' and the stream's flames (gameplay sweeps and damage) plus the flamethrower's billed draw (107k) | **V2**: gameplay; only an exact host-side port of the flame sweep (`0x8006dd2c`, billed at the original's measure) could cut host time, not emulated cycles. |
| The flamethrower draw `0x8003cca4` stays billed (flame damage inside it) | 105k-140k while firing | **V2**: split the damage loop from the draw (an exact port that bills only the damage part). Needs its own write audit. |
| Camera update `0x8003ade4` stays billed (enemy AI reads what it writes) | 24k-38k | Final: gameplay. |
| MINER 69ER and OBEY OR DIE level code (D23AY) | 139k-224k | Final: gameplay (enemy movement, sight, rounds). |
| D23AW check: one run of checks where the drawn output differed (trigger not identified) | - | **Release, open**: the playtest watches for a one-frame drawing glitch; investigate if seen. |
| Sprite and streak kinds not filmed (D23AX) | - | **Release, open**: the playtest covers fireballs and energy blasts. |
| Flipbook sprites and light flicker change once an update | - | Final: the art (D23AU). |

Nothing new was proposed for release. The two V2 items are filed as D23BB
(flame sweep on the host) and D23BC (flamethrower damage apart from its
draw). The open release items moved to D23BA, the second search.

## Limits

Desktop only; the field laptop and the TV PC were not measured. User
playtest at 180 Hz for D23AV-D23AX is open.
