# D24W1 - Stalls on Windows and Proton: a log that names them, and one cause removed

2026-12-28. Not accepted yet. Labels: measured, read (from code), inferred. The computer was shared with up to eleven other test games in every
measurement; it held the power-saver profile, so note 703's brake is not in these numbers.

**Later the same day:** a played session of v0.1.0-alpha.2 under Proton named the cause of the half-second stalls there. Until the player chose the power-saver profile, all three seconds with a
sound underrun had the processor braked to about 390 MHz (note 703); after it, about 13 minutes had no brake and no underrun. Where the text below calls these stalls unexplained, this is the answer for that laptop.

## Answer

- The 7-second freeze shortly after a start (one Windows tester): the place is measured, and removed. The game asked OpenGL what it had set last. NVIDIA's
  driver runs on a thread of its own on Windows and answers only when that thread has done all its queued work, so the game waited 2.3 seconds a picture.
- The half-second stalls in play are **not explained**. They did not come back under Proton at the reported places. The new log names the part
  that took the time in the next session that has one.

## The freeze at the start

- The tester's freeze dump holds the game thread's stack. Alpha 1's program was linked again here with a symbol map (one byte differs) and the stack read with it:
  present, message and crosshair drawing, the first `glGetIntegerv(GL_BLEND_SRC_RGB)`, then NVIDIA's driver waiting for its own thread (measured).
- Why that thread was so far behind is inferred: it was building shaders for the render threads that had just started.
- Who asked (read): each message, crosshair and counter drawn, up to about 16 questions a present; the lamps' shadow maps, 15 at each redraw that needs a new map.
- A small OpenGL program on this computer, driver thread on (measured, two repeats): with the questions 1.2-1.5 ms a picture went into them and the longest
  took 31 and 41 ms to hand over; without them 1.1 and 5.7 ms. With the driver thread off, its default on Linux and Proton, the questions cost nothing: this
  change is for Windows and cannot explain the Proton stalls. It has not run on real Windows.
- Change: `gpu_gl_renderer.c` keeps what it set itself (`s_set`) and asks nothing while it draws. Compared with OpenGL's own answers 8,000
  times in a level 1 run on Linux: none wrong (measured; the check is taken out again).

## The stall log (`stall_log.c`, Modernized)

    [TTK stall] 17:39:17, 1684 ms: the game's own update 1650 ms, drawing 33 ms; the processor worked on it for 1635 ms; other threads: ...; level 0 room 18, Duke 5674 -6641 37950, view first, field 2642

- One line for each time of 100 ms or more from one emulated picture to the next, at most 20 a minute and 600 a session. Slow `[TTK hitch]` lines end with the same parts for their second.
- Processor time far below the length: the thread waited or was not given a processor. "a thread that only sleeps 20 ms woke after N ms": the whole program stood still.
- The game thread must not sleep, wait or write a file outside a bracket (`psx_stall_enter`, `PsxStallPart`), or that time reads as the game's own update.
- Cost: 39 ns a bracket (measured, unit test).

## Also changed, no proven cause

`freeze_heartbeat.c` (Windows only) wrote its watch file ten times a second, each rename flushed to the disk. It now writes once a second and at each change of
its verdict, without the flush (read; under Proton the write never took over 23 ms).

## Proton, level 1 route (240 pictures, four reported places, 41 s)

Each run is one drive over the four places with 5-12 other test games beside it, so only the 60-picture rows and the Linux rows are clean.

| Program | Pictures | Runs | Stalls of 100 ms or more | Sound underruns |
| --- | ---: | ---: | ---: | ---: |
| Proton 11, before | 60 | 1 | 0 | 0 |
| Proton 11, after | 60 | 1 | 0 | 0 |
| Proton 11, before | 240 | 1 | 0 | 4 |
| Proton 11, after | 240 | 2 | 0 and 2 (longest 131 ms) | 18 and 25 |
| Proton 11, driver thread on, before | 240 | 2 | 15 and 23 | 54 and 55 |
| Proton 11, driver thread on, after | 240 | 2 | 11 and 3 | 54 and 27 |
| Linux, before | 240 | 4 | 0 | 0 |
| Linux, after | 240 | 4 | 0 | 0, 2, 0, 0 |

- Linux drew 227-238 pictures a second before and 228-237 after, on average over the route: unchanged. Proton reached 80-160.
- "Before" on Proton is this build with the stall log but without the OpenGL and watch-file changes; on Linux it is the main folder's build of the same morning.
- **The Proton rows are not a safe comparison (found 2026-12-29).** The installed setup puts its own program back when a test swaps another one in, and its log shows that in most of these starts:
  "before" and "after" may have been the same program. Compare Windows programs only as two whole installations.
- No row shows a gain from this change under Proton, and the 240 rows are too disturbed to compare. **At 240 the route was not free of underruns.** A quiet run is missing.
- Under Proton at 240 the time went into many parts at once (the game's update about 0.45 s of each second, then copies for in-between pictures and the swap), not into one long wait.

A hidden X display draws in software (llvmpipe) under Proton and shows hundreds of false stalls. Such a run needs a real window; check `renderer` in
`config/gpu-probe.json` first.

## Open

- The half-second stalls: wait for `[TTK stall]` lines from a real session.
- A crash at quit on Windows (tester's `setup.log`: 0xC0000005 twice, 0xC0000409 once in four sessions). The 28 MB "fatal" dumps are written by it, after play, so they cannot
  stall play. The player reads "The game stopped by itself". Not looked into further; Proton quits with 0.
