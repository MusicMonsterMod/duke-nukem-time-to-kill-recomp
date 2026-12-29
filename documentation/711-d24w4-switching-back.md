# D24W4 - Hitches after switching back to the game

2026-12-28. Not accepted yet. Labels: measured, read (from code or vendor documents), inferred. Other test games ran during every measurement
unless a row says otherwise. Lab files are local.

## Answer

The cause of the report (Windows 11, borderless, 240 pictures, about 20 seconds after every switch) **is not known**. It did not happen on Linux
or under Proton, where the reporter does not see it either, and no Windows 11 computer was available. The game had one thing that really took that
long to recover, but only at UNLIMITED. It is fixed, everything else that is learned over time is now started again on return, and the session log
now says what the seconds after a return were like. The next log from the reporter decides.

## What happens on switching away and back

Read from code. The game keeps running and sounding; it only lets go of the mouse and keys. Nothing about timing was started again.

| What the game learns over time | Time to recover before | Now |
| --- | --- | --- |
| UNLIMITED's picture rate, lowered in a slow spell, one step at a time | about 12 s (measured) | 0.5 s (measured) |
| Sound buffer, low but not empty: refills about 5 ms a second | about 20 s for 100 ms (read) | filled 0.4 s after the return if under 60% (test) |
| How late the system's timer wakes; new in D24W6, only used while sleeping to the end of a wait | over 1,000 waits, 4 s and more (test) | forgotten on return (test) |
| When the display starts a picture: a quarter of the way per measured one | 8 or more measured pictures (test) | the first one counts whole (test) |
| Game clock: catches up at most 200 ms, then starts anew | under 1 s (measured) | unchanged |
| The world's delay between pictures: the last 128 updates | about 4 s (read) | unchanged: starting it again made pictures repeat (measured) |

The sound buffer's 20 seconds match the report's number. That is a coincidence of numbers until a log shows it, and it would be heard, not seen.
The report was at 240, where UNLIMITED's rule does not run, so that fix does not explain it.

## What Windows does

Read, Microsoft:

- Windows 11 may ignore a program's timer resolution while its window is minimized, fully covered or otherwise neither visible nor audible
  ([SetProcessInformation](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-setprocessinformation),
  [timeBeginPeriod](https://learn.microsoft.com/en-us/windows/win32/api/timeapi/nf-timeapi-timebeginperiod)). Windows 10 does not.
- It gives a program in front the highest quality of service and others less; a program that is heard keeps the highest
  ([Quality of Service](https://learn.microsoft.com/en-us/windows/win32/procthread/quality-of-service)). The game stays audible, so this
  explains the report poorly unless its sound was off.
- A borderless game alone on the screen gets the display directly; with something above it Windows composes the picture again
  ([fullscreen optimizations](https://devblogs.microsoft.com/directx/demystifying-full-screen-optimizations/),
  [flip model](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/for-best-performance--use-dxgi-flip-model)). The game cannot see
  or steer that switch. It is the likeliest place left (inferred): it differs between Windows versions and is absent in Proton.

## Changes

- `switch_back.cpp`: follows the window's events (focus, minimized, covered, hidden) and on return starts the things in the table again. Modernized
  only; Vanilla never reaches it.
- `power_request.cpp`: on return Windows is asked for full speed and exact timers again; away, the choice goes back to Windows. With POWER SAVER on,
  full speed is not asked for. Windows 10, which does not know the timer part, gets the rest. **Not tried on real Windows**; Wine is not asked.
- Pacing on Windows (D24W6's open decision): spinning is the default again, sleeping only while POWER SAVER is on (numbers in note 708).
- Session log: `[TTK window]` when the window leaves (with the second before), when it returns, and for 30 seconds of play after that,
  at most 20 returns a session.
- Test input word `away`: the window seems to be behind another one.

## Measured

| Run | Result |
| --- | --- |
| Linux, 240, whole program stopped for 0.4 s and 3 s, computer reserved | 227-229 pictures/s without the change and 210-212 with it in the first half second, about 240 after; game 59 at once |
| Linux, UNLIMITED, timers 15.6 ms coarse for 5 s | without the change 100 pictures/s on return, 151 after 12 s; with it 194 after 0.5 s |
| Linux desktop at 240, minimized and unfocused, before the change | one run slow for 14 s after a return, one slow in turns also without a switch, one fine: not reproduced |
| The same with the change | no difference between before, away and back (155-209 pictures/s, computer busy) |
| Windows program, Proton 11, desktop at 240 borderless, with the change | 192-200 pictures/s in the first two seconds, game 59-62, no sound lost |
| Vanilla | starts, plays, saves and loads at 60; no `[TTK window]` lines |

## For the reporter

Windows 11, borderless, FRAME RATE 240, the same settings as when it happened.

1. Play one minute. Switch to another program for 10 seconds, come back, play 40 seconds without opening a menu. Three times. Note when hitches start and end.
2. Once more with OPTIONS > DISPLAY > VERTICAL SYNC OFF, and once with the EXCLUSIVE fullscreen choice instead of BORDERLESS.
3. Quit normally and send the newest `session-*.log` from `%LOCALAPPDATA%\duke-ttk-recomp\logs`, with the noted times.

What the `[TTK window] +N s` lines then say:

| The log shows | It means |
| --- | --- |
| timer many ms late, game under 60 | Windows holds the program's timers or processor back |
| game 60, few pictures, swaps that waited long | the display driver or Windows' composition holds the pictures |
| sound far under 180 ms, or ran dry | the hitches are in the sound |
| game 60, pictures near 240, few gaps, and still hitches seen | after the game: composition, variable refresh, or the monitor |

`[TTK stall]` and `[TTK hitch]` lines in the same seconds name the part of the game that was held up.

## Checks

Native tests on a simulated clock: `ttk-switch-back-test`, `ttk-power-saver-test`; more cases in `ttk-input-test`, `test_present_grid.py` and
`test_frame_pacing.c`.
