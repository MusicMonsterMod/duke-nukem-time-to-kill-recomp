# D24W9 - Antivirus programs and the setup

Date: 2026-12-29. For v0.1.0-alpha.3.

## What was seen

One Windows tester, v0.1.0-alpha.2, two different stops:

1. `libc++.dll`, `libLLVM-23.dll` and `libclang-cpp.dll` were not found (exit 0xC0000135). The .zip holds them, and they were there after unpacking again.
2. Then clang ran but could not open `mingw32-common.cfg`: "Permission denied", four seconds into the first compile. TRY AGAIN, with nothing else changed, finished the setup.

So the second refusal was temporary. An antivirus program that checks new files is the likely cause of both; neither is proven, and which program the computer has is not known. LLVM reports a file that
another program has open (sharing violation) with the same words as a real refusal, so the log cannot tell them apart.

## Why our setup meets this

The download brings about 140 MB of new, unsigned compiler libraries, starts up to one compiler per processor thread within seconds of unpacking, and makes a program nobody has seen before. Scanners
open each new file, some for longer than a moment. Before, a refused start or read was given about four seconds or none.

## What the setup does now

| Obstacle | Answer |
| --- | --- |
| A program file is gone or cut off (`app/files.json`) | A page names it at once; no waiting |
| A file of the compiler or the program cannot be read | Each is read once before the work starts, one after the other, so a scanner is done with them early; a held one is waited for |
| A tool cannot start, cannot load a library or says "Permission denied" | The same step again, for about three minutes, in every step: pictures, recompiler, compile, join, link, movie player |
| Our own files are held while they are moved or written | 120 seconds instead of 20 during a setup |
| Still held after that | The page ANOTHER PROGRAM BLOCKS THE SETUP. What is finished stays, and TRY AGAIN goes on from there |

While it waits the window says so, CANCEL works, and `setup.log` has one line for the start and one for the end of the wait. Windows no longer shows its own error dialogs for our tools, which stopped
the setup until someone answered them. The setup never asks for an exception in the antivirus program before it has waited, and never changes one.

Code: `game_code.Holds`, `game_code.was_held`, `setup_engine.Setup.free_files`, `told`, `held` and `incomplete`.

## Tests

- Stand-ins: each step held 20 times in a row, held for good, canceled while waiting, a library that cannot be read, files lost before and during a setup.
- The Windows program under Wine, with another process holding `mingw32-common.cfg` for 35 seconds before the start and `x86_64-w64-windows-gnu.cfg` for 40 seconds during the compile, shared with nobody:
  waited both times and finished, no page.
- Windows 11 (virtual machine), the finished v0.1.0-alpha.3 .zip marked as a download, Microsoft Defender scanning (it blocked the standard test file): unpacked with every file in place, setup finished in
  about 3 minutes with no wait and no detection.
- The same machine, `libLLVM-23.dll` held before the start: the wait message, on by itself when it was free. `mingw32-common.cfg` held for 45 seconds during the compile: the tester's message word for
  word in the log, waited 49 seconds, finished, and the game started.
- Not tested: other antivirus programs, Windows 10 with one, a scanner that removes files.

Earlier runs in this virtual machine say nothing about antivirus programs: it comes with all of drive C: excluded from Defender. That exclusion is removed now.

## What Windows 11 answers (measured with clang-23.exe)

| The file is | Library | Settings file (.cfg) |
| --- | --- | --- |
| open in another program, shared with nobody | exit 0xC0000043 | "Permission denied", exit 1 |
| refused by its access rights | exit 0xC0000022 | not measured |
| not there | exit 0xC0000135 | not measured |

So the tester's first stop (0xC0000135) means that the libraries were really gone from the folder, not only held; waiting cannot help there, and the page names them. The second is what a held file gives.

## When a tester reports it

Ask for `setup.log`, the name of the antivirus program, its history for the `duke-ttk-recomp` folder, and what unpacked the .zip. Files that go missing: unpack again into a new folder. Never single
DLL files from a website.
