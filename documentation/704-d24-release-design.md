# D24 - Release design

Date: 2026-12-25, updated 2026-12-28. Status: built, and merged into this tree on 2026-12-28 as version 0.1.0-alpha.1.
The final timed run failed by the limits of this note at 60 and at 240; the user accepted a processor cost of about 3
percent. No download is published yet. How a release is made: [note 705](705-d24-release-guide.md). Known limits for
players: [note 706](706-d24-known-limits.md).

## What the player does

1. Put the download in a folder. 2. Put the disc image in `game/` beside it. 3. Run it.

The first start sets the game up once, with a progress bar. No compiler to install, no Python, no command line. The wait
exists because the download has no game code: it is made from the player's disc. It can be stopped and goes on at the
next start. Without a disc in `game/` the program opens a page with a file picker. In the Flatpak the player picks the image
file or its folder, or puts the image into the Flatpak's own data folder; a `.cue` alone is explained there, because the
sandbox sees only what was chosen.

## Decisions

- **The first alpha has four downloads (user decision, 2026-12-26):** the Linux program folder (`.tar.gz`), the
  AppImage, the Flatpak and the portable Windows zip. All four come from the same merged source and are
  optimized (LTO+PGO). Each must pass its own clean-system first start before it counts as finished.
- The program ships complete, as one object that is already optimized (`program.o`). The generated game C is never shipped. The
  first start generates it from the player's disc, compiles it with a packed compiler to `game-code.o`, and **links both into
  one executable in the player's data folder**. There is no library and no table between the two: a library cost 4 to 10
  percent of the game's processor time in the trials of 2026-12-26. An update of the program with the same game code key links again and
  compiles nothing.
- Because both halves are linked by name, a system that cannot compile or load code (a console) can link the same two parts
  before shipping. Not tried.
- Read-only program files are separate from the data folder: `$XDG_DATA_HOME/duke-ttk-recomp` (default
  `~/.local/share/duke-ttk-recomp`), for the Flatpak `~/.var/app/io.github.musicmonstermod.DukeTTKRecomp/data/duke-ttk-recomp`,
  on Windows `%LOCALAPPDATA%\duke-ttk-recomp`. The executable that runs lies in the data folder too. Replacing or deleting the
  download never touches saves or settings.
- Disc search order: `game/` beside the download (`dirname "$APPIMAGE"` for an AppImage), the data folder,
  the last disc used, then the picker.
- Our own renders and captures (icon, map Duke, README images) may ship. Disc files, packs extracted from
  the disc and generated game code may not. OpenBIOS only, never a retail BIOS.
- The window title is `Duke Nukem: Time to Kill - Recompiled` everywhere a player sees it (window, taskbar,
  application menu, .exe properties); never "Local Development". User request, 2026-12-25.
- Every released build is the optimized one (LTO and PGO), the alpha included (user decision, 2026-12-25). The training is done
  once by us; its counts ship in the download and the player's compiler uses them for the game code. Players train nothing. The
  counts say which parts of the program run most; they do not change what the game does.
- macOS is a later target, for a contributor with a Mac; the design must not close it off. Read from code, not
  tried: shaders are GLSL 3.30 with newer OpenGL features optional (macOS stops at 4.1), and the movie decoder
  has a NEON path. Open: ARM memory ordering between threads, a packed ARM compiler, signing and
  loading a library made on the player's Mac, Retina window sizes. Apple has deprecated OpenGL.
- App ID: `io.github.musicmonstermod.DukeTTKRecomp`, permanent (user decision, 2026-12-26).
- Age rating: 18, as the original (user decision, 2026-12-26). Store data must give an adult rating.
- Saloon piano and belfry bells: settled, they ship. The piano is MusicMonsterMod's own performance by ear; the
  bells are tuned to the intervals of the theme's first three notes. The credits in `README.md` go into every download.
- No Linux-only code. The redraw workers are the one large case (D24M).
- One scripted, repeatable release pipeline (user decision, 2026-12-27). The everyday run builds what changed, packs
  all four downloads, checks their contents and starts each once. The long tests are optional: the script may
  suggest them, the owner decides. Two steps are never skipped: the contents check, and programs built from the
  present source.
- Vanilla is checked by one short run: it starts, a game loads and plays (user decision, 2026-12-27). It is only the
  flag for the game in its original state; test time goes to Modernized.
- The long tests are optional and the owner decides (user decision, 2026-12-27). The contents check and "the programs are
  built from the present source" are never skipped.
- The setup window has its own look in the game's colors, with free fonts (Anton and Barlow Condensed, OFL 1.1), because nothing
  from the disc can be shown before it is read. Its design and the window icon were approved by the user on 2026-12-27.
- LEVEL SELECT (a cheat page) shows names without pictures for new players in the alpha. The pictures are taken by playing
  all levels, which would add about a minute and a half to the first start. First job after the alpha (D24O).

## Measured

Numbers without a build name are of candidate 8 (Linux BUILD `d2ee7ae528b27d0d`, Windows BUILD `2c4be2878b2a2e60`). Numbers of
earlier builds are named as such and are not claims about candidate 8.

| Download, version 0.3.6 | Bytes |
|---|---|
| AppImage | 49,752,568 |
| Flatpak | 40,780,888 |
| `.tar.gz` | 55,183,796 |
| Windows `.zip` | 85,406,314 |

- Making it: both programs built anew, all four packed, checked and started once, with the level tour: 19 min 31 s. A
  changed texture without a build: 13 min (measured on an earlier candidate).
- First start on a quiet computer: not measured with candidate 8. On a busy computer: Windows 11 virtual machine 274 and 356 s, Proton 11.0 197 s, Wine 9.0 163 s. Earlier builds: 182 s on four processor cores under Linux
  (2026-12-26, alone); 186 s in the Windows 11 virtual machine (2026-12-27, with other work running).
- Data kept after the setup: about 150 MB (earlier build). Free space to have: 450 MB on Linux, 500 MB on Windows, as the
  packed README files say.
- Processor time and frame pacing against the last commit: see the gate table below.
- Speed under Windows itself on a real graphics card: not measured. Under Proton 11.0 on Linux, level 1 at 60: 59.8 to 59.9 pictures a
  second, longest gap 26 ms, 12 starts.

Version 0.1.0-alpha.1, Linux BUILD `e3e5e5fb614b91d6`, Windows BUILD `ad7e108babc7fe85`, is candidate 8 with a new version number: the Linux program is the same
byte for byte. AppImage 49,752,568 bytes, Flatpak 40,783,488, `.tar.gz` 55,183,761, Windows `.zip` 85,406,348, made in 19 min 46 s.
Contents checks, one first start each and the tour of 21 levels passed. A 0.3.6 data folder opens without a new setup and keeps its saves.

## Work found by the code survey

Done:

- The first start makes all disc packs (fonts, icons, sky, walls, costume, sound, look, HHG, animations), and the movie and
  geometry routines. Exception: the LEVEL SELECT pictures (above).
- The code guard in `fmv_poll.c` is a checksum now, the palettes of `teleport_pads.h` and `sky_borrow.h` are read from the disc,
  and the 329 faces of `hog_forecourt_faces.inc` come from the disc at setup.
- `codegen_setup.c` and `.h` are removed. Nothing uses them any more.
- Python is packed and runs the setup and the launcher. Replacing it stays open (consoles have none).

Open: small copied values remain in `enemy_reach.inc`, `title_vista.inc`, `gadget_hud.inc` and `water_pocket.cpp` (D24S).
FlatPark needs a public release first. Flathub is not prepared (D24H).

## Merge gate

Set 2026-12-25, before the results were in. The parts are merged and tested in a separate copy; the playable
tree and its build stay as they are until the user has played the merged build and approved it. A miss is
reported as a miss, and the limits are not moved afterward.

| Check | Pass |
|---|---|
| Baseline | The last commit, built optimized (LTO and PGO), same machine, settings and scenes |
| Speed | Emulation-thread load within 3 percent of the baseline at the same picture rate, busy scenes included |
| Frame pacing | Slow-frame counts and worst frame times no worse than run-to-run variation of the baseline |
| Picture | Replayed frames identical to the baseline for the same input; every difference explained |
| Threads | Thread checker clean in our code, or each report explained; long run with level changes and loads |
| Saves | Saves and memory cards from the baseline load in the merged build |
| Vanilla | Unchanged in play |
| First start | Clean system, no tools installed, no network; also cancel, full disk, wrong disc, path with spaces |
| Contents | No game code, disc data, private paths or development window title in any download |
| Suites | Python, native and framework tests, `check_jobs.py`, `check_repo.py` |

How the gate measures, fixed 2026-12-26 from baseline runs against itself, before any merged build was judged:

- Baseline: a clean optimized build of 6555806. An earlier one held some release changes and is not used.
- Speed: both builds run in the same seconds, one of them stopped. Only pairs within 5 percent of the same picture
  rate count; a fall in picture rate is judged separately. The whole 95 percent interval must lie within 3 percent;
  otherwise the scene is "not shown", which is not a pass.
- Picture: compared at the original rate with accurate timing, after the notices that follow wall-clock time.
  Vanilla must be identical. In Modernized the baseline does not repeat itself exactly in the lava and water scenes
  (up to 4 and 1 levels of 255); only that measured spread is allowed, and only there.
- Redraws at high rates do not repeat picture for picture even in the baseline, so they are covered by the
  fork-against-thread comparison and the build's own checks, which must stay in the merged build.
- Redraw row, tightened 2026-12-26 before any merged build: it fails on one altered word in 1 of 200 streams and on
  one stale memory page in 1 of 50 restores, also in the 24-enemy scene. It cannot see stale processor state, which
  the fork-against-thread comparison has to cover.
- The speed row also fails when all scenes together exceed 3 percent, even if single scenes are undecided.
- Not covered: controllers, Windows 10, Windows on a real graphics card, AMD and Intel graphics, macOS, real sleep of a
  computer, the Flatpak in a normal desktop's own installation, long play by a person. The full list for testers is in the
  known limits ([note 706](706-d24-known-limits.md)).

### Results

The limits above were not moved. A row that failed is written as failed. "Earlier" names the candidate a result belongs to:
R5 = Linux `4595f27cc7c09ae6` / Windows zip `db789545...`; R6 = `2e66d2f79489e4ad` / `31f8305ecdfdd3bc`;
R7 = `8b0cfa6ca6bd95ce` / `07ece61f09e2533a`; R8 = candidate 8.

| Check | Candidate 8 | Earlier |
|---|---|---|
| Speed, 60 pictures a second | **Failed** (all scenes 1.006, crowd left out: the last commit showed 44 new pictures a second there, the candidate 60). Not shown inside the limit: lava 1.024, movie 1.017 | **R5 failed** (all scenes 1.021; pause menu 1.060, lava 1.043). **R6 failed** (all scenes 0.979; lava undecided) |
| Speed, 240 | **Failed** (all scenes 1.030). Over the limit or not shown inside it: street 1.034, town 1.037, library 1.031, lava 1.068, crowd 1.031, movie 1.083 | **R5 failed** (all scenes 1.037). **R6 failed** (all scenes 1.018; lava 1.058, movie 1.081) |
| Frame pacing | **Failed**: at 60 a longer frame tail in town, water and lava (about 1 ms); at 240 late frames in town, library, lava and movie (all scenes in play 9.7 to 17.7 a minute, longest gap 16 to 20 ms). One game open at 60: passed, 20 windows without a gap of 100 ms; repeats a second, last commit to candidate: street 1.69 to 0.17, movie 0.99 to 0.29 (power saver); street 1.36 to 0.21, movie 1.79 to 0.14 (balanced) | **R6 failed**: at 60, fewer new pictures in street and library and a longer frame tail in town; at 240, late frames in street. **R7 rejected**: single pictures held for 0.3 to 0.45 s at 60 under power saver |
| Picture | Passed: street, town, library, crowd and blasts identical, water and lava at most 1 level of 255; the arena differs on purpose (D22K1, below) | R5 passed: street, town, library, crowd and blasts identical, water and lava at most 1 level of 255. The arena differs on purpose (D22K1, below) |
| Redraws | Passed: 0.06 percent of streams altered (last commit 0.01), no restored picture differs | R5 passed |
| Threads | 4 long pauses passed. 60 BLOOD BATHS restarts: **failed once** with other tests running (the 17th restart never began, the game played on), then passed 60 of 60 on the quiet computer. Likely a lost scripted key tap, not proven. Random saves and loads and the memory laps were not repeated | Thread checker: every report explained, no fault at default settings, before R5. R6: 60 restarts, 120 random saves and loads, 12 long pauses, memory level at 1297 to 1319 MB |
| Saves | Passed: 10 old saves, a new one, both memory cards | R5 passed: saves and both memory cards of the last commit load. R6 passed for saves |
| Vanilla | Passed: starts, a game loads and plays | - |
| First start | Passed once each: AppImage, `.tar.gz` and Flatpak on Linux, zip under Wine. AppImage on Ubuntu 22.04 and the Flatpak in a small test desktop passed. Windows 11 virtual machine 29 of 31 (sound switched off for the run; a script error on the SmartScreen page), Proton 11.0 22 of 23 and Wine 9.0 16 of 17 (software-drawn test display), both 18 of 18 with real keys. Fedora and Debian not repeated | R6 passed on Ubuntu 22.04, Fedora 43 and Debian 12, and as a Flatpak in a small test desktop. Windows 11 virtual machine 28 of 31, then 13 of 13 on the same installation |
| Contents | Passed: 0 findings in all four downloads | - |
| Suites | 589 Python tests ran and passed, 4 skipped. In this tree: 591 ran, 588 passed, 3 skipped; native, framework and clean-clone tests passed | - |

Ratios are processor time of the emulation thread, release against the last commit; 1.03 is the limit.

What the rows do not say:

- **The Vanilla row was narrowed after it was set.** It asked for "unchanged in play". By the user's decision of
  2026-12-27 it is a short start now. Before that, the thread work alone was compared with the last commit in 16 Vanilla
  scenes: all 192 dumps were the same, one run each. A longer Vanilla comparison in the arena was not shown and was dropped.
- **The arena.** When Vanilla opens a state saved in Modernized in levels 22, 23, 24 or 26, the last commit drew Duke garbled;
  the release draws the normal one, and play then takes another course. Vanilla's own saves are the same.
- **Cancel, full disk, wrong disc, path with spaces.** An interrupted setup and a full disk are covered by tests, and a folder with a space and
  non-ASCII letters by the Windows 11 virtual machine. No record names a run with a wrong disc on a finished
  download. On candidate 8 a small dummy was refused with the right message; a truncated image was refused with the wrong one (it is called the wrong format instead of incomplete). Known issue, for the next version.
- Training counts: in candidate 8 the last change cost three functions of the Linux program and two of the Windows program
  their counts. They choose and wait for the redraws and run at every picture. What that costs was not measured apart.

### Old faults found on the way

All of these are in the last commit too, unless noted. The merged source fixes them.

| Fault | What a player could meet |
|---|---|
| An interrupt inside a stretch where the emulated clock stands | The game stops for good. Rare; how often it comes in ordinary play is not known |
| Flight zone lists of flyers and swimmers never freed (the original's flaw; extended enemy reach met it at every restart) | "OUT OF LIST ENTRIES" after many restarts of levels 2, 3, 7, 11 and 12; on BLOOD BATHS after 13 in the test |
| Pointers into added memory after a savestate load (D22K1) | The game stops, or shows wrong data |
| Classic: a new drawing list over the one still being read (D23AW1) | The menu font turns to noise |
| A redraw queued right at its present was not waited for; finished pictures were ignored once the waiting time was used up | Repeated pictures at 60. The threaded redraws made it more frequent |
| Quitting soon after a level's first load | The hidden program ran on until its light bake was done |
| Windows: the freeze watch could itself freeze the game | A stop for good after a very slow stretch. Shown with a small program, not on the freeze that was seen |

Savestates: old ones open in the release. **States saved in the release do not open in the last commit.** Copy the saves
before trying the new build.
