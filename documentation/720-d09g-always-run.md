# D09G - Always run option for the keyboard

2026-12-29. Labels: measured (offscreen runs of the real game, private settings and cards), read (from code), judgment.

## Cause (read)

`autorun` in `pc_input.cpp` began off at every launch, only Caps Lock switched it, and nothing in the menus named it. A
new player held Shift all the time. The same value also decided the walk of STICK RUN HOLD on the gamepad.

## As built (Modernized)

- **ALWAYS RUN** in OPTIONS > GAMEPLAY, under CUSTOMIZE STYLE (`always_run` on or off, `DNTTK_ALWAYS_RUN`, schema 101). On
  by default for new and existing profiles. On: W runs, W with Shift walks. Off: the other way round, as before.
- `key_run` is what the keys do now. It takes the option at launch and whenever the option's value changes; Caps Lock
  flips it for the session. Nothing writes it back, so the next launch starts from the saved option.
- `autorun` is now Caps Lock alone and only STICK RUN HOLD reads it, so the new default does not reach the gamepad.
- `input_running` stays the one rule, so jumps, wading, swimming, crouch walking, the jetpack, the turn keys (faster while
  running) and the map's scrolling follow. Play styles do not own the option, like STICK RUN.
- Moving along a ledge or bar read the Shift key itself. It now asks `input_running` for the keys, so Shift is the slow way
  there too while ALWAYS RUN is on. The stick keeps its own rule.
- `RUN MODE ON` / `RUN MODE OFF` still say what Duke now does. With a gamepad on STICK RUN HOLD in use they speak of that pad.

| In a session | What the keys do |
| --- | --- |
| Caps Lock, then the option changed in the menu | The new value counts; Caps Lock flips from there |
| Caps Lock, then the menu opened and nothing changed | Caps Lock's choice stays |
| Savestate load, level change, death | Caps Lock's choice stays: it belongs to the session, not to the game |
| Next launch | The saved option |

Legacy (and so CLASSIC), split screen and Vanilla use the original's pad bit and never reach this rule.

## Measured

Units a second of game time (60 input frames), five fresh starts each, third and first person alike. Before is v0.1.0-alpha.3.

| Keys | Land, shallow water, wading, jetpack | Surface | Underwater | Crouched |
| --- | --- | --- | --- | --- |
| W, before | 625 | 631 | 607 | 595 |
| W, after | 2940 | 3045 | 2920 | 2790 |
| W + Shift, before | 2940 | 3045 | 2920 | 2790 |
| W + Shift, after | 625 | 631 | 607 | 595 |

Caps Lock swaps the two rows in both builds. With ALWAYS RUN off the paces on land are those of before. STICK RUN ALWAYS,
TOGGLE and HOLD with a simulated pad (30, 50, 60 and 100% push, L3, Caps Lock; land, wading, surface) are the same in both
builds, with ALWAYS RUN on in the new one. Six launches in a row, each ended with Caps Lock pressed, started from the
saved option every time, on and off. The look-up costs about 0.6 microseconds an update.

Not measured in the running game: moving along a ledge (native test with the owned code: 750 and 600), death.

## Tools

`atlas.py` and `pgo_train.py` set the option off in their private profiles: their scripts walk on `w` and run on `w shift`. A
lab that wants the default passes `controls=dict(always_run='on')`. The test input word `caps` presses Caps Lock.
