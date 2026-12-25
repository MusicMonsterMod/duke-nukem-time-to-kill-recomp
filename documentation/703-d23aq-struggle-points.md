# D23AQ - Struggle points: the game keeps up, the computer braked

2026-12-25. User accepted. Labels: measured (offscreen runs of the real game, private settings and cards), logged (the player's own session
logs), inferred. Everything was measured on the current computer: a gaming laptop (20 processor cores, no SMT) on a USB-C supply of
about 100 W, where its own adapter is rated 245 W. Lab: `recomp/analysis/d23aq/` (local). The field laptop was not available.

## Answer

The game does not fall behind in any place tested on this computer. The slow seconds the lab recorded came with the computer
braking its own processor: the external PROCHOT signal (MSR 0x1B1 bit 2) takes the cores to about 400 MHz, for under 50 ms as a rule
and sometimes for close to a second. Holding the desktop's power-saver profile while the game runs stops it.

## The game's own cost

| Test | Result (measured) |
| --- | --- |
| Every room `goto` reaches, 23 levels, turning; plus rest, turn, run and fire, fight | 1,991 phases, 1,899 of them rooms: none under 58 game frames a second |
| Processor time of 63,581 updates (budget 33.3 ms) | median 11.9, 99 of 100 under 17.9 ms |
| Updates over budget | 4: three `goto` arrivals (88, 223, 360 ms) are over 50 ms, one of 37.5 ms in level 12 |

That census ran at SIMPLE graphics and 60 pictures, four games at once, with power saver held, so the processor was at about half its clock and never
braked. At the player's settings (240 pictures, 4x), level 3 whole and the spots of levels 5 and 7 cost 7-10 ms an update.

## The brake

- Logged: 20 sessions of December 24-25 hold 72 slow seconds in about 2,470 logged ones, most with an audio underrun, some with
  Duke standing still. The logs of that build carry no clock, so tying them to the brake is inferred.
- Measured, level 3 alone for 4.6 minutes: 162 brakes. The two long ones made the slow seconds (27.7-43.1 game frames). Apart from the level load, every
  update over 50 ms was braked. Package 22-29 W and 56-62 C: neither hot nor near the processor's own limits.
- It comes in spells. One unchanged scene had 0-3 brakes in most 20-second slices, then 22-24. A nearly full battery looked like the
  trigger, but the player's sessions do not bear that out (3.9 slow seconds per 10 minutes full, 4.6 charging).
- No synthetic load (processor only, graphics only, both) set it off in 13-15 s each.
- Inferred: the laptop's firmware protects a supply smaller than its own when processor and graphics chip peak together. Either
  one held down stops it. The signal's source is not readable, and the original adapter was not at hand.

## What stops it

One game, settings alternated, same scene, during bad spells. GPU clock limits and percentages are tests, not proposals.

| Setting | Seconds | Brakes | Late updates (over 45 ms) | New pictures | CPU / GPU W |
| --- | ---: | ---: | ---: | ---: | ---: |
| balanced, three runs | 248 | 308 | 60 in 188 s | 232-236 | 24-27 / 27-33 |
| power saver, three runs | 248 | 1 | 1 in 188 s | 240 | 12-14 / 23-24 |
| processor capped at 65% | 60 | 18 | - | 237 | 16 / 29 |
| processor capped at 50% | 60 | 0 | - | 239 | 15 / 28 |
| graphics clock capped at 1200 MHz, two runs | 128 | 0 | 8 in 68 s | 233-239 | 27-32 / 17-18 |

The capped graphics clock had one dip to 55.5 without a brake. It did not return in a repeat and is unexplained.

`nvidia-powerd` (Dynamic Boost) was left off: it moves more power to the graphics chip, and the game uses under a third of that chip.

## Changes

- `recomp/tools/local/host_power.py` and `run.py --power-saver on|off`: hold power saver through `powerprofilesctl` for as long as the
  launcher lives, then give the profile back, also after a kill. Kept per computer in `recomp/config/host-power.json` (local), off by
  default, on for the current computer. It applies to either profile and changes nothing in the game.
- Session log (`[TTK hitch]`, Modernized): a line whose costliest update took 20 ms or more says so with the processor's clock, and adds
  `(the computer braked its processor)` at 800 MHz or less. The clock is read after the update, so a brake that has just ended can be
  missed. Slow seconds have their own 300-line budget; three long sessions had spent the shared one.

## Graphics shortage

- A weak chip costs pictures, not game speed: at 210 MHz (top 3090) the game held 60 with 171 new pictures of 240.
- Another program taking the whole chip does stop the game: 36-38 game frames, with waits of about 3 s, next to a synthetic load at
  100%. At 27-39% nothing changed. Not acted on.

## Checks

Unit tests 418 passed. Vanilla before and after: 18 of 18 memory, video memory and picture captures identical (slots 0 and 1). Launcher
switch run end to end: power saver while the game ran, balanced after. Player files unchanged.

## Play session with power saver on

Logged: 13 minutes in first person, no braked line. Two slow seconds: a level load, and one of 38.9 game frames with an audio
underrun. User accepted.

## Not settled

- One slow second in the accepted play session (below): no heavy update and no brake, unexplained.
- The field laptop: its limit is a 15 W processor, a different case, and its nine level 3 spots and slots 8 and 9 (notes 513, 465) were not remeasured.
- What raises the signal. The original adapter is the clean test; a newer BIOS exists, but no change note mentions this fault.
- Stalls of 0.09-0.36 s of processor time at three `goto` arrivals (level 5 room 64, level 8 rooms 18 and 26). Walking in was not tested.
