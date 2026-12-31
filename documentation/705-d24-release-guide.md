# D24 - Release guide

Date: 2026-12-27. How to make a release, in the order it is done. All commands are given from the workspace
root. The script publishes nothing; the last step is always a person's.

## The everyday release

1. Put the new version into `recomp/VERSION` and write what is new in `recomp/src/ttk/update_news.h` (WHAT'S NEW and the update page show it).
2. Make it:

   ```sh
   .venv/bin/python recomp/tools/release/release.py --tour
   ```

   Leave out `--tour` when only a text or a texture changed. (Any Python 3.12 with numpy, Pillow and ninja will do.)
3. Play it. The downloads are in `~/.cache/dnttk-build/downloads`. The owner's own playtest is the main
   acceptance; the checks only make sure that there is something to play.
4. Publish the four files (`Duke-Nukem-Time-to-Kill-Recompiled-vVERSION-Linux-x64.AppImage`, `.flatpak`, `.tar.gz` and
   `...-Windows-x64.zip`) and `SHA256SUMS` by hand, then note it on this computer:

   ```sh
   .venv/bin/python recomp/tools/release/release.py published
   ```

   The next release is compared with this one.

5. Last, tell the players (D24V). First `recomp/tools/release/update_test.py --old THE-VERSION-BEFORE --new THE-NEW-ONE ...` with test builds
   of both has to say PASSED. On a Windows computer kept for tests, as a normal user, `update_test_windows.py` does the same (its first
   lines say how; `sign` runs on the build computer). Then make the signed file from exactly the files that were published, and upload it to the address in
   `recomp/src/ttk/update_channel.h`. From then on every game is told:

   ```sh
   python3 recomp/tools/release/update_file.py make --page PAGE --key KEYFILE --out update.txt \
       --download appimage FILE URL RELEASE --download tar FILE URL RELEASE
   ```

   The key files are never in this repository. `duke-ttk.exe` is one identical file in every release; the build stops if it changed.

In short: everyday run, tour if wanted, play it, release, tell the players.

## What the everyday run does

| Step | Skipped when | Time |
| --- | --- | --- |
| Generate the game code | the recompiler and what it reads are the same | seconds |
| Build for Linux, optimized with the existing training counts | the programs are those of this source | 1.4 min, whole |
| Build for Windows, the same | the same | 1.4 min, whole |
| Pack both folders | never | seconds |
| Three Linux downloads with the contents check, and beside it the Windows .zip with its own | never | 4.6 min |
| One start each: AppImage then .tar.gz, beside them the Flatpak; the .zip under Wine as soon as it is packed | Wine: when it is not installed | 8.5 min; Wine 5.3, beside them |
| `--tour`: every level | unless asked for | 4 min |

The times are of a desktop with nothing else to do. The whole ways, measured from the command to the finished downloads:

| What | Time |
| --- | --- |
| A changed texture: nothing is built, no tour | 13 min |
| Both programs built anew, with the tour | 20 min |
| The same with new training counts | about 2 hours more, before the 20 min (below) |

With other builds and games beside it a run with both builds took 31 minutes, one with a changed picture 21 to 27.

A start is a player's first evening in short: empty data folder, setup from the disc, a level, walking, a save, quit,
a second start without setup, the save loaded. The .tar.gz also gets a short start in Vanilla: a level, a save
loaded, 20 seconds of play, a clean end. That is all the release checks of Vanilla; the long tests are of Modernized
only. The Windows start opens a window on the desktop for some minutes.
Without Wine the record says "not possible": try the .zip on a Windows computer.

Two things happen in every run, whatever is chosen. The contents check looks for the game's own data in every
download. And the programs are built from the present source: each build leaves a stamp with the hashes of its
source, its compiler, its training counts and its results, and nothing is packed when one of them differs.

## Which tests are worth it

```sh
.venv/bin/python recomp/tools/release/release.py check
```

says what changed since the last release, what it suggests and whether a build is needed. It changes nothing. The
suggestion is only that: every run may skip the tour and the long tests. By hand the script asks once about the long
tests; `--skip-long-tests` leaves the question out, `--long-tests` answers it with yes.

| Changed | Suggested tests | New training |
| --- | --- | --- |
| Texts, textures, sounds, lights, documents | nothing more | no |
| Setup scripts, start program, packaging | long tests `packages`, `systems` | no |
| Menus and other parts of the program | the tour | no |
| Threads, drawing, timing, memory, interrupts, savestates, build files | all long tests | only when the run names functions "built without their training counts" that run at every picture, and `speed` shows a loss |
| The recompiler, seeds, or what the game code includes | all long tests | recommended: every player's setup compiles the game with these counts |
| Another version of GCC or llvm-mingw | all long tests | needed: the counts of one compiler mean nothing to another |

An everyday release needs neither training nor long tests. The script never trains and never refuses for lack of it.

## The tour

Two games visit the 21 campaign levels and challenge stages. In each: does it load, do updates and pictures keep
coming for ten seconds, does Duke walk. `~/.cache/dnttk-build/tour/level-tour.png` shows one picture of each level
with its name, `level-tour.txt` has a line for each. The pictures are of the retail game and stay on this computer.

## The long tests

They work on the finished downloads, at once or some other night:

```sh
.venv/bin/python recomp/tools/release/release.py test
.venv/bin/python recomp/tools/release/release.py test --tests freeze,soak
```

| Name | What | Minutes |
| --- | --- | --- |
| `packages` | the same files again, byte for byte; planted pieces of the disc are found | 15 |
| `systems` | first starts on Ubuntu, Fedora and in the Flatpak sandbox, a Flatpak update (after `packages`) | 75, estimate |
| `saves` | savestates and settings of the last release still work | 10, estimate |
| `drawing` | drawing threads against exact copies, loads, the pause page | 35 |
| `pictures` | memory and pictures, frame for frame, against the last release | 45 |
| `freeze` | three games repeat the steps of old freezes on a busy computer | 60 |
| `soak` | all levels again and again: loads, saves, enemies, movies, memory | 60 |
| `speed` | processor time and late frames against the last release | not timed as a whole |

A failure does not stop the others. The logs and `SUMMARY.txt` are in `~/.cache/dnttk-build/tests/runs/DATE-TIME`;
the results also go into `release.json`. `saves`, `pictures`, part of `drawing` and `speed` compare with the last
release and say "not possible" until `published` was given once. The computer may be used during all but `speed`.
`freeze` keeps the state of every thread of a frozen game in its log folder. The first run also makes the
savestates it needs, once. They come from the game and stay on this computer.

## When something fails

A picture the packs cannot use stops the first start within seconds, and the message names the file and the reason. Some
pictures carry more than pixels: `assets/sky/la-skyline.png` has exactly 16 colors and a text field with the order of its faces,
which most image editors drop. `draw_ttk_skyline.py` makes it.


The script stops, names the step and the reason, and gives the log. Put it right and give the same command: it goes on
from the failed step while the source is the same. After a change of the source it begins again, but builds only
what the change needs. `--again` starts over. The finished downloads of the run before stay until new ones are ready.

"Built without their training counts" is not a failure: a change moved the branches of a function that was
trained. It works as before and may be a little slower. The test `speed` shows whether that matters. After
many such changes, or another compiler, train again (below).

"Corrupted profile info" stopped the build of 0.1.0-alpha.2: a small function had changed so that its old counts no longer added up. `-fprofile-correction`
smooths such counts and leaves the others as they are.

"Does not match the source used to generate cache": the Windows build folder was made from a copy of the source in another place. Move its folders
`recompiler`, `recompiler-host` and `program-pgo` aside; the counts lie beside them and stay.

A new hook goes to the end of its registration function. The compiler numbers the unnamed functions there in order,
so one in the middle takes the counts from all that follow, and not always with a warning.

## What lies beside the downloads

`release.json`: version, commit and whether there were uncommitted changes, hashes of the source, the programs and the
downloads, every check with passed, skipped, not possible or FAILED, the times. `SHA256SUMS`: for the players.

## The first time on a computer

Needed: podman, CMake, about 10 GB, the disc as `.cue` and `.bin` in `game/`, and for the Windows start Wine. In
`~/.cache/dnttk-build` (or `--work`) the script expects these; `paths.json` there can name other places,
`{"llvm_mingw": "FOLDER"}`:

| Name | Default | What |
| --- | --- | --- |
| `linux_build` | `linux/build` | the Linux build with its training counts |
| `linux_toolchain` | `linux/toolchain` | the packed compiler: `pack_toolchain.py --output` in the build image |
| `linux_python` | `linux/python` | python-build-standalone 3.12, `install_only_stripped`, unpacked |
| `windows_build` | `windows/build` | the Windows build with its training counts |
| `windows_toolchain` | `windows/toolchain` | `pack_toolchain_windows.py` |
| `windows_python` | `windows/python` | Python for Windows, embeddable, unpacked |
| `windows_deps` | `windows/deps` | the sources of SDL3 and libchdr |
| `llvm_mingw` | `windows/llvm-mingw` | llvm-mingw 20261215, for this computer |
| `packages_cache` | `packages-cache` | made by itself; the Flatpak SDK takes 5 GB |

Training counts belong to one source and one compiler. To make new ones: `build_program.sh ... train` and
`build_windows.py ... train`, play them with `recomp/tools/local/pgo_train.py --release` (Windows: `--wine`), then put the
counts into the build folder (Linux) or `build_windows.py ... merge` them. Start the Linux build in an empty folder, and
delete its objects before the next run, or the list of lost counts is not whole. The next run sees new counts and builds.

The route: every level in both views, the Classic renderer, Vanilla, and in both views at 240 pictures a second a fight
with 24 enemies and the pause menu. `--views`, `--levels`, `--crowd-levels`, `--classic-levels` and `--vanilla-levels`
divide it, so that two games can play parts of it side by side, each with its own `--data` and `--port`; their counts add up.

Measured, most of it with two games side by side on one desktop: the counting build for Linux 7 min and its route 13 min
(fights, Classic, Vanilla) plus 25 min (both views, side by side); for Windows 5 min and, under Wine, 33 min plus 33 min for
nine of the levels. Together about 2 hours, Linux first and then Windows. Nobody has to watch it.

## For the one who changes the tools

`recomp/tools/release/`: `release.py` (the run), `release_state.py` (which file belongs to what, stamps, suggestions),
`level_tour.py`, `long_tests.py`, `gate/` (the rows of the merge gate of note 704). A new file belongs to the program
until `release_state.py` says otherwise, and after every build the build system's own list of inputs is compared
with it. `packaging/linux/make_downloads.py` still has all its steps:

| Step | Kind | Measured | In the everyday run |
| --- | --- | --- | --- |
| `build` | packing, with the contents check | 6 min | yes |
| `again` | test: the same bytes | 7 min | long test `packages` |
| `trial` | test: planted pieces are found | 3.5 to 6.5 min | long test `packages` |
| `appimage` | test: Ubuntu, Fedora | not timed alone; one start 5 to 19 min without a graphics card | long test `systems`; everyday on this computer |
| `tar` | test: Ubuntu | one start, as above | the same |
| `flatpak` | test: sandbox, dialogs, two starts, update | 8 to 13 min | yes, without the update |

Side by side: the two contents checks (1.8 GB of memory each), then the three lanes of starts. The tests `again` and `trial`
follow one another. The builds use every job they are given, so they run alone.
