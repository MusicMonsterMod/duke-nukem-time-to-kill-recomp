# D24W6 - A small power supply: every download, Windows and Proton

2026-12-28. Not accepted yet. Follows note 703. Labels: measured (offscreen runs of the real game, private settings and cards), read
(from code, logs or vendor documents), inferred. Same laptop as note 703, on the small supply; no Windows laptop was available. Other test games
ran during every measurement, so only the arms of one table can be compared with each other. Lab files are local.

## Answer

The brake needs processor and graphics chip to peak together. Of what was tried, only a lower processor clock stops it. The game
can ask for that itself on Linux, in all downloads. On Windows it asks for the nearest thing there (EcoQoS), which is untested on a laptop that
brakes. A Windows program under Proton cannot reach any of it; a Steam launch option can.

## What stops the brake

Level 3, 240 pictures, settings alternated in one running game.

| Run | Setting | Seconds | Brakes | Processor / graphics W | Game frames | New pictures |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | balanced | 6 | 7 | 42.7 / 36 | 54.7 | 206 |
| 1 | power-saver profile | 6 | 0 | 16.9 / 29.9 | 60.0 | 240 |
| 1 | efficiency cores only | 6 | 8 | 31.6 / 39.1 | 53.5 | 209 |
| 1 | 120 pictures | 6 | 3 | 38.6 / 38.6 | 60.2 | 119 |
| 1 | 60 pictures | 6 | 5 | 25.8 / 27.2 | 60.0 | 60 |
| 2 | POWER SAVER row off | 16 | 13 | 45.9 / 34.2 | 60 | 233 |
| 2 | POWER SAVER row on | 16 | 1 | 23.3 / 27.1 | 60 | 230 |
| 3 | row off, computer overloaded | 27 | 38 | 35.1 / 38.7 | 51.5 | 168 |
| 3 | row on, computer overloaded | 27 | 0 | 26.8 / 30.0 | 48.2 | 169 |

- Efficiency cores did not help. Fewer pictures braked less often, not never. Neither became a setting.
- Run 3 had about ten other games beside it. There the row stopped the brakes but not the shortage: game frames were not better with it.

## The game's own waste

- Linux: no thread spins. At 240 pictures the main thread takes 30% of a core, three redraw workers about 20% each, a render thread 17% (measured).
- Windows: the pacer sleeps in whole milliseconds and spins the rest of every wait (read). While POWER SAVER is on it sleeps on the
  high-resolution timer instead, and learns how late that timer wakes. The waits alone, 240 a second, on a busy computer (measured):

| System | Spinning | Sleeping | Waits over 0.3 ms late, spinning | sleeping |
| --- | ---: | ---: | ---: | ---: |
| Linux | 5.3% of a core | 5.0-5.1% | 2.7-5.1% | 2.9-5.6% |
| Windows program, Proton 11 | 28-30% | 6.7-7.5% | 6-12% | 13-23% |
| Windows program, Proton 10 | 24-26% | 10-11% | 13-16% | 25-26% |
| Windows program, Proton 11, repeat with fewer programs beside it | 27-31% | 6-8% | 3-12% | 7-15% |

  Sleeping makes more waits late, also in the repeat. So Windows spins by default, as in the first alpha, and sleeps only while POWER SAVER
  is on (D24W4, note 711). `PSX_PACER_SPIN=1` always spins, `0` always sleeps. Real Windows was not measured.
- The same comparison inside the whole game under Proton gave no answer: the computer was too loaded to reach 60 game frames, so nothing waited.
- No waste was found on the title and pause pages that was safe to remove. The pause page takes the main thread 60% of a core at 240 (busy
  computer); not looked into further.

## Changes

- **ADVANCED > PERFORMANCE > POWER SAVER**, off by default, takes effect at once, kept per computer (`host-power.json`), not per profile.
  `run.py --power-saver on|off` still sets it, also for Vanilla.
- `power_request.cpp`, the small platform layer. Linux: holds the power-saver profile over D-Bus; the service gives the old one back when the
  game ends. Killed with SIGKILL, the profile was back to balanced (measured). Windows: EcoQoS for this process only, gone when it ends. Elsewhere: nothing.
  The launcher no longer needs `powerprofilesctl`. The Flatpak files allow the two service names.
- `power_saver.cpp`: times a fixed piece of arithmetic at each game update, which works on every system. 700 MHz or less counts as braked. Against
  the processor's own signal: 9 of 10 readings inside a brake were seen; of 1,361 outside one, 0.15% read as braked (measured).
- After three slow seconds with a braked processor the game says once per session that POWER SAVER can help. It never turns it on by itself: a
  computer that does not brake only loses by it.

## Windows and Proton

- EcoQoS (read, Microsoft): no administrator rights; Windows 11 picks the most efficient clock, Windows 10 only on battery. Microsoft does
  not mean it for foreground work, so it may cost too much speed.
- Windows' power mode was left alone: it belongs to the whole system and would stay changed after a crash. The manual says how to set it by hand.
- Proton 9, 10 and 11 (measured): the power calls are missing, fail, or are accepted and ignored; D-Bus is out of reach, since Unix sockets fail.
- In the whole Windows program under Proton 11, the braked clock was logged (335-392 MHz), the notice came after the third slow second, and the row
  answered that Proton cannot pass it on (measured).
- Steam launch option `powerprofilesctl launch -p power-saver %command%`: with Steam's library settings and its container around Proton 11
  the profile was held and given back (measured). Not yet run from the Steam client itself.

## Checks

Menu row by keys: fits, takes effect at once, saved in `host-power.json`, on again at the next start (measured). Vanilla: a new game runs at 60 game
frames, with the profile held when the setting is on. The Windows build of this source installs and plays level 1 under Proton 11, on a private display.
Unit tests: 583 passed, 6 skipped. Native tests of input, controls, pacing and the power saver notice passed.

## Not settled

- Only a Windows laptop that brakes can show whether EcoQoS stops it and still holds 60 game frames, how late the Windows timer wakes, and whether the
  clock reading sees the brake there.
- The Flatpak holding the profile on a real desktop.
