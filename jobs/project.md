# Time to Kill jobs - Release and project

Job descriptions and work logs for D01, D02, D24, D25, D30-D34, D58 and later
project jobs, R01, PRIV01. Status and dependencies are on [the job
board](../MODERNIZATION_JOBS.md); the dated session log is in the
`log-YYYY-MM.md` files beside this one. Moved verbatim from the board on
2026-11-10 (D58), one section per job in ID order.

## Jobs

### D01 — Establish the Vanilla regression route

Create a repeatable route from boot and FMV through first-level combat, inventory, security-card insertion and the newly accessible area, then save/load and window close. Record build identity, settings, input steps, expected behavior and timings. Preserve test memory cards separately from the player's cards. Include the voice/music transition and diagnostics from the previous bugs.

**Acceptance:** another session can repeat the route from documented starting conditions; current results and known gaps are recorded. Include both observed user feedback and reproducible checks without treating either as full-campaign proof.

### D02 — Persistent Vanilla / Modernized profiles

Introduce versioned, persistent settings with explicit defaults and a minimal usable mode selector. Separate original gameplay behavior from optional presentation settings. Keep Vanilla as the initial default until the modern preset is playable; label incomplete Modernized features honestly. Document when changes take effect.

**Acceptance:** selection survives restart; restoring each preset works; malformed or older settings recover sensibly; switching back restores Vanilla behavior and preserves user customizations predictably. No advertised toggle silently does nothing.

### D24 — Linux / Windows player build and disc import

Create reproducible player builds with a simple launch flow, settings/save locations and clear owned-disc import errors. Verify Windows independently rather than extrapolating from Linux. Package permitted runtime components; keep original disc assets and personal saves out of redistributable artifacts.

**Acceptance:** a clean installation on each claimed platform imports the supported disc, launches, saves/loads and closes successfully. Document dependencies, licenses, build identity and known limitations in the player instructions.

**Work log**

- 2026-12-28: Release candidate 8 (version 0.3.6), built in a separate copy: Linux BUILD `d2ee7ae528b27d0d`, Windows BUILD
  `2c4be2878b2a2e60`. Four downloads: AppImage 49,752,568 bytes, Flatpak 40,780,888, `.tar.gz` 55,183,796, Windows `.zip`
  85,406,314. Made by one command in 19 min 31 s with the tour of all 21 levels, which passed. Contents checks without findings; one
  first start each passed (the zip under Wine); 589 Python tests ran and passed, 4 skipped.
- Merge gate, speed: **failed** on both earlier candidates that had a full timed run. The first final build cost 2.1 percent more processor time over all scenes at 60
  and 3.7 at 240, with the pause menu, lava and movie over the limit. The next one was 2.1 percent below the last commit at 60 and 1.8
  above it at 240, but lava (5.8) and movie (8.1) stayed over the limit at 240, and at 60 fewer new pictures were shown.
  Candidate 7 was rejected before its full run: single pictures were held for 0.3 to 0.45 s at 60 under power saver.
  Candidate 8: 0.6 percent over the last commit at 60 and 3.0 at 240 over all scenes. **Failed** by the limits: at 240 lava 6.8 and movie 8.3 percent, more late
  frames; at 60 a frame tail about 1 ms longer in three scenes. The user accepted a cost of about 3 percent; the limits were not moved.
- Functional checks repeated on candidate 8 (saves, loads, redraws, pictures, clean systems, Windows 11, Proton): passed, but for one BLOOD BATHS restart run that failed under load and passed on repeat, and a wrong message for a truncated disc image. More of them passed on
  earlier candidates; the misses that remained there are named under D24L and D24N.
- Old faults of the current game found and fixed: a permanent freeze (D23AW2), lost list entries
  (D22K2), D22K1, D23AW1, and a hidden program that ran on when the game was quit soon after a level's first load.
- How to make a release: note 705. Design and gate results: note 704. Known limits for players are a list of their own.
- Building again from a commit gives other files unless the time stamp of
  the build is fixed (D24Q).
- 2026-12-28: v0.1.0-alpha.1 (Linux BUILD `e3e5e5fb614b91d6`, Windows BUILD `ad7e108babc7fe85`): the same source with the final version number, all four downloads made and checked in 19 min 46 s.
  The user played candidate 8 from the AppImage, 20 restarts of BLOOD BATHS included, without a fault. The source, the release tools and the
  framework patch are merged into this tree. No download is published; before that they are made once more from the commit.

### D24A - Public clone gives the full experience (assets out of research/)

**Accepted 2026-10-07** (the user found it working significantly better). **No Duke Nukem 3D art remains** ([note 112](documentation/112-d24a-open-assets.md)). The user confirms the look; the fresh-clone test is re-run after commit. Route (a) chosen, all Duke 3D art removed.
Art direction (2026-10-06): the user will hand-make original, openly licensed
icons in the TTK style for mission items, keys/key cards and steroids. The disc
has no 2D art for those. Fonts, digits, buttons and HUD sprites remain disc-derived.
User: the project goes fully open, so the Duke fonts must be removed and
replaced with 1:1 analogs. Font picker built; waiting for the user's
font/palette choices per use (see work log).

**User request, 2026-10-06.** The font assets and similar files move into a
proper directory, out of `research/`, so the whole project can be published
online for anyone to download and play.

**Evidence (2026-10-06 fresh-clone test).** A clean `git clone
--recurse-submodules` of `main` (5f9e705), plus an owned USA disc in `game/`,
built with `build.py` (exit 0). All 69 generated files were byte-identical to
the working copy, as were `recomp/src` and the patched framework. Jetpack,
fire, landing, fuel and Vanilla checks gave the same results as the working
build. Missing from the fresh build (present only in the ignored
`recomp/assets/` of the working copy, built from local `research/`):
- `ttk-inv-icons.pack` (+ provenance): D08A3 inventory icons, extracted from
  the TTK disc's `/DATA/FONTS.RAW` by `build_ttk_inv_icons.py`.
  `build.py` never runs that step.
- `ttk-inv-digits.pack` (+ provenance): the D08A2 green inventory digits and
  %, from Duke Nukem 3D art tiles under `research/inv/font/`.
- `fonts/Messages` (+ provenance): the D19A Duke message font, from Duke Nukem
  3D / Atomic Edition tiles under `research/`. Without it the generic host
  font is used.

**Scope.**
1. Disc-derived assets: `build.py` extracts `ttk-inv-icons` from the user's
   own disc (`/DATA/FONTS.RAW`) automatically and deterministically. The output
   is ignored build/asset output, never committed, and gets a clear error if
   the disc lacks it.
2. Fonts and digits: move every build input out of `research/` into a proper,
   documented project location that the build consumes. **Licensing
   constraint:** the current glyphs and digits are Duke Nukem 3D art, and
   AGENTS.md forbids committing extracted retail assets. Decide (with the
   user) before committing any of them:
   - (a) derive equivalents from the TTK disc at build time (TTK's own fonts
     in `FONTS.RAW`), so every owner gets them;
   - (b) an original, freely licensed font/digit set made for this project and
     tracked in the repo;
   - (c) an optional "supply your own Duke Nukem 3D files" import with a
     documented path, falling back to (a) or (b).
   Do not publish Duke 3D-derived art without a license that permits it.
3. `check_repo.py` and the docs updated so the build never reads `research/`,
   and the README states exactly what a clone plus a disc gives.
4. Re-run the fresh-clone test (empty folder, README steps only, owned disc)
   and confirm that fonts, icons and digits are present and match the
   accepted look.

**Acceptance:** a fresh clone, plus the README steps and an owned USA disc,
produces a build with the message font, inventory icons and digits (by the
chosen route) and no dependency on `research/`. No retail or third-party art
is committed without a permitting license. The user confirms the look.

### D24B - Savestate menu (F7) dressed in the TTK fonts and disc art

**Accepted (2026-10-06); built to the approved mockup** ([note 113](documentation/113-d24b-savestate-menu.md)). The user asked to
dress up the save screen while the fonts were open. Asked which
screen; the user chose the recomp savestate slots (F7).

Proposal: the font picker's "Savestate menu (F7) redesign - mockup".
- Header: "SAVE STATES" in TTK Big Italic gold.
- Slot cards: thumbnail; slot title and level name in TTK Medium Italic gold
  (blue when selected); date and level line in System 8x8.
- Prompts: the disc's button sprites with Medium Italic labels.
- Backdrop: dark steel with the disc's radiation emblem.
- Text drawn at 1x with the navy shadow.
The panel is the framework's `psx_savestate_menu.c` (640x480). The plan is a
game-specific render hook (the framework panel stays the fallback, and Vanilla
gets the same look or keeps the original, to be decided), plus reading the level
index from each savestate for its name.

**Acceptance:** F7 shows the approved design with correct slot data, load/save
and navigation unchanged; the fallback works without the font pack.

### D24C - TTK-font exclamation mark and `>` console prompt

**Done (user-accepted, 2026-10-08).** User: cheats such as dnstuff print
"giving everything!", but the font has no exclamation mark; fake one from the
I character and the period, and make the console prompt character a `>`
rather than a `|`. Two small, related font jobs done together at the user's request.

- The TTK Big and Medium Italic fonts have no `!`, so it fell back to the 8x8
  system font. `build_ttk_fonts.py` now draws one from each font's own `I` and
  `.`: the I's top as the stem, tapered towards the bottom (Big 3 px, Medium
  2 px) and closed with the I's own bottom edge moved up the slant; a clear row;
  then the period minus its top rows (Big 2, Medium 1) on the baseline. Every
  set built from those fonts (messages, headings, console, savestate panel
  titles and slots) gets it.
- The console prompt and the echoed command lines use `>` (a native Medium
  Italic glyph) instead of `]`, which the font lacked and fell back to a
  thin system-font glyph that read as `|`.

**Acceptance:** `dnstuff` shows GIVING EVERYTHING! with an exclamation mark in the
message font; the console prompt and command echoes start with `>`.

### D24D - `<` and `>` in messages use the system-font fallback

**Done (user-accepted, 2026-10-20).** Originally Todo. User report, 2026-10-08:** in the message "original movement <state>"
the `<` and `>` use the fallback font although the TTK fonts have those
characters. The message font set (built by `build_ttk_fonts.py`) appears to
lack `<`/`>` even though the TTK fonts include them (the console already uses
the native Medium Italic `>`, D24C). Find which set and style the message uses,
map both glyphs from the disc fonts, and check every other character that
still falls back.

**Acceptance:** the reported message shows `<` and `>` in the TTK font; no
other message-font fallback for characters the disc fonts have; the user
confirms.

**Work log, 2026-10-20 (Needs playtest).** `<` and `>` were already native in
every italic set. The message is `ORIGINAL MOVEMENT (%s)`, and its parentheses
were the system-font glyphs, because the disc fonts have no `(` or `)`.
`build_ttk_fonts.py` now builds `(` and `)` from each font's own `O` (the side
strokes, with half the top and bottom bars following the slant). A scan of our
UI strings found no other italic-set fallback in use except `%` (D24E). Font
tests pass. An offscreen console echo `(PAREN) 50%` draws them in the TTK
font. Only the font pack changed; executable `bbfaf117...` is unchanged. See
[note 165](documentation/165-d24d-d24e-font-glyphs.md). Awaiting the user's
check.

### D24E - TTK-font percent sign from period and slash

**Done (user-accepted, 2026-10-20).** Originally Todo. User request, 2026-10-08:** fake the percent sign the same way as the
exclamation mark, from a period, a forward slash and a period (`./.`) with
the first period raised to the top; needed especially for messages such as
"medkit 39%" shown at the top when using an item.

The TTK Big and Medium Italic fonts have `.` and `/` but no `%`, so `%` falls
back to the system font (`MEDKIT %u%%`, `recomp/src/ttk/shortcuts.inc`). Build
it in `recomp/tools/local/build_ttk_fonts.py` next to D24C's `exclamation()`:
the font's own `/`, a period near the top-left on the slant and one on the
baseline at the right, sized for each font. Preview it in the local font picker
first. Every set built from these fonts (messages, headings, console, savestate
panel) gets it.

**Acceptance:** MEDKIT 39% (and any other `%` message) shows the built `%` in
the message font; Big and Medium both have it; it reads as a percent sign at
1x and 2x; font tests pass; the user confirms.

**Work log, 2026-10-20 (Needs playtest).** `percent()` in
`build_ttk_fonts.py` draws `./.` from each font's own `/` and two periods
(trimmed as for `!`). One sits at the top left, the other on the baseline at
the right, each one clear pixel from the slash. Big and Medium both have it,
and previews at 1x and 2x read as `%`. An offscreen `dnstuff` + M run shows
MEDKIT 100% with the built glyph. Font tests pass (new
`test_parentheses_and_percent_from_own_font`). See
[note 165](documentation/165-d24d-d24e-font-glyphs.md). Awaiting the user's
check.

### D24F - RecompLauncher listing

**Status: Todo (backlog; release track, user request 2026-12-04). Dependencies: D24 (the first working build and binaries).**
Source: user request, 2026-12-04. Release work: nothing starts before D24
gives a working player build and release binaries.

Get the game listed on RecompLauncher (https://recomplauncher.com/), a free,
open-source launcher that installs and updates PC recomps from their GitHub
releases on Windows, Linux (Steam Deck) and macOS. As read 2026-12-04: a
`recomplauncher.json` manifest (`format` 1; launch inputs, settings,
preparation and verification of the player's own copy) ships inside each
release (the AppImage root or the top of the zip, never only in the repo);
portable builds, never an installer, one file per system named with system
and processor (for example `...-v1.2.0-Windows-x64.zip`,
`...-Linux-x64.AppImage`, and a `.tar.*` beside the AppImage); pre-releases
are betas; writes only to the install and data folders
(`RECOMPLAUNCHER_DATA`), no self-update when `RECOMPLAUNCHER=1`; no game
files shipped, the disc checked with its `iso9660` / ids checks.
Submission at https://recomplauncher.com/submit, developer guide
https://recomplauncher.com/sdk-files/guide.md, developer account (hand
approved) to claim the page.

Work: read the full guide and ADD-SUPPORT.md again at the time (they may
change); release naming and packaging from D24; the manifest with the disc
import (D24) as its preparation and the owned SLUS-00583 disc as its check;
data paths and settings under the launcher's folders; submit and claim the
page; the "Get it on RecompLauncher" badge (press kit,
https://recomplauncher.com/press) in the GitHub README beside the existing
badges. Acceptance: a fresh install through RecompLauncher on Linux and
Windows imports the owned disc and plays; an update installs from a new
release; the README badge links to the listing.

### D24G - Quiver Launcher listing

**Status: Todo (backlog; release track, user request 2026-12-04). Dependencies: D24 (the first working build and binaries).**
Source: user request, 2026-12-04. Release work: nothing starts before D24
gives a working player build and release binaries.

Get the game listed on Quiver Launcher (https://quiverlauncher.com/), a free,
open-source launcher (source: github.com/tgeorgiadis/quiver-launcher) for
recompilations and source ports on Windows, macOS, Linux (AppImage or
Flatpak) and Android, installing each app from its developers' own releases;
players supply their own game copy. As read 2026-12-04 its submission page
(https://quiverlauncher.com/submit) did not render as text, so the
requirements are unknown.

Work: research the submission process and any manifest or packaging rules
(the page in a browser, the launcher's repository, its catalog entries for
other recomps); package to match, reusing D24F's release files where they
fit; submit; add Quiver's badge to the GitHub README if it offers one (else
a plain listing badge in the style of the existing ones). Acceptance: a
fresh install through Quiver imports the owned disc and plays; updates
follow our releases; the README links to the listing.

### D24H - Flatpak on FlatPark

**Status: Todo (needs a public release). Dependencies: D24L.** User decision 2026-12-30: FlatPark in place of Flathub; no Flathub submission.

The Flatpak itself exists and is one of the downloads (D24L). A FlatPark entry fetches the `.tar.gz` of a public release when it is installed; its files are ready
in `recomp/packaging/flatpark/` and filled in by `recomp/packaging/linux/build_packages.py`.

Work: read FlatPark's current rules, fill the entry from the first public release, submit it, and add its badge or link to the README.

Acceptance: installed from FlatPark on a clean Linux, the game asks for the disc, sets itself up, plays and saves, and takes an update to the next release.
Nothing is submitted without the user's word.

### D24I - Program and game code split

**Status: Done (user-accepted 2026-12-30). Dependencies: D24.** Design: [note 704](../documentation/704-d24-release-design.md).

Scope: the program ships complete, as one optimized object; the disc's own code is compiled on the player's PC and linked with it into one executable.

**Work log**

- 2026-12-26: The library form was dropped. In the trials it cost 4 to 10 percent of the emulation thread's time, and variables that
  belong to a thread cannot cross a library border on every system. Now our program ships as one optimized object (`program.o`); the
  player's computer compiles the generated C to `game-code.o` and links the two into one executable. Both halves carry a key; another
  key or another disc leads back to the setup.
- An update with the same key links again and compiles nothing: about 0.4 s for the link, 13 s for the whole start on a busy
  computer. Another key means a new compile, 158 s there (earlier candidate).
- 2026-12-27: Most of the speed loss at the pause menu came from the split. Taken: the recording flag on a cache line of its own, plain loads
  and stores when nobody listens, a short interrupt check, polygon corners made in place, and new training with the pause menu and
  crowds in the route. Six other patches gained nothing and were left out. The review by reading found no missed interrupt,
  wrong memory access or changed picture.
- Our Linux build repeats itself but for the build time in one file and the checksum that follows from it: 787 of 791 files were the
  same (earlier candidate). Windows not checked.
- Candidate 8: three functions of the Linux program and two of the Windows program run without training counts, all in the choice
  of and the wait for redraws. Their cost was not measured apart.

### D24J - First-start setup from the game folder

**Status: Done (user-accepted 2026-12-30). Dependencies: D24I.** Design: [note 704](../documentation/704-d24-release-design.md).

Scope: find the disc in `game/` beside the download (or a picker), check it, make the game library, fonts and art with a packed compiler, show progress, survive a wrong disc, a full drive and an interruption.

**Work log**

- 2026-12-26 to 2026-12-28: Built. The setup finds the disc (beside the download, in the data folder, the last disc used, or a picker), checks it by SHA-256,
  generates and compiles the game code with a packed GCC 13.4 (Linux) or clang (Windows), makes the packs and links the game.
  Every step can be interrupted; whole parts are used again, and only what changed or was damaged is made again.
- The setup window has a look of its own (scorched metal, steel and orange letters). The user approved its design; the job is not accepted.
- Setup time on a quiet computer with candidate 8: not measured. Earlier candidate: 182 s on four processor cores, 177 of them compiling.
- Not made at setup: the LEVEL SELECT pictures (D24O).
- A wrong disc on a finished download: candidate 8 refuses a dummy with the right message and a truncated image with the wrong one (`disc_lab.peek_volume` gives nothing when the size is no multiple of 2,352; follow-up).

### D24K - Standalone paths and launcher

**Status: Done (user-accepted 2026-12-30). Dependencies: D24.** Design: [note 704](../documentation/704-d24-release-design.md).

Scope: read-only program files apart from a per-user data folder; settings, saves, cache and logs without the source tree.

**Work log**

- 2026-12-26 to 2026-12-28: Built. Program files are read-only; settings, saves, the game's executable, cache and logs live in the per-user data folder. One lock
  covers setup and game. A failure shows a page. The player's program opens no debug port.
- Savestates and memory cards of the last commit load (earlier candidates; and candidate 8). Savestates made in the release do **not** open in the last commit.

### D24L - Linux downloads

**Status: Done (user-accepted 2026-12-30). Dependencies: D24I, D24J, D24K.** Design: [note 704](../documentation/704-d24-release-design.md).

Scope: AppImage, .tar.gz and Flatpak file with the Duke icon, built on an older Linux; clean-system player tests; contents check.

**Work log**

- 2026-12-26 to 2026-12-28: AppImage, `.tar.gz` and Flatpak from one release folder, for glibc 2.35 and newer. The first contents check missed 98 percent of
  random 64-byte pieces of the disc; the new one missed none of 20,604. Planted pieces of the disc were refused.
- Whole first starts passed with an earlier candidate: all three on a real NVIDIA card, AppImage on Ubuntu 22.04 and Fedora 43, `.tar.gz` on Ubuntu 22.04
  and Debian 12, the Flatpak in a small test desktop with an update. Candidate 8 passed one start each on this computer; and whole first starts on the NVIDIA card (all three), Ubuntu 22.04 (AppImage) and the test desktop (Flatpak).
- Not tested: a normal desktop (double-click, software center, dialogs, fullscreen), controllers, AMD and Intel graphics.

### D24M - Portable redraw workers

**Status: Done (user-accepted 2026-12-30). Dependencies: D17.** Design: [note 704](../documentation/704-d24-release-design.md).

Scope: the in-between pictures without fork(): helper threads with their own machine state, for Windows and consoles; no loss of speed or picture on Linux.

**Work log**

- 2026-12-26: The in-between pictures are made by threads with their own machine state; `fork()` stays for comparison only. 340,480 redraws in all 30 levels
  and both views equaled those of a forked worker. The thread checker named a redraw thread in none of its reports.
- 2026-12-27: Two faults of the new threads fixed: a stopped thread kept 43 MB, and a job looked too old when the whole game had stood still.
- 2026-12-28: Pictures repeated at 60: a redraw queued right at its present was not waited for, and finished pictures nobody had seen were
  passed over once the waiting time was used up. Both faults are older; the threads made them frequent. Fixed for the fixed rates; unlimited keeps the old choice
  (D23BE). Developer build under power saver, with the first fix alone and then with both: movie 3.47 to 0.45 repeats a
  second, longest gap 300 to 37 ms. Optimized candidate 8, one game open: movie 0.29
  and street 0.17 repeats a second under power saver (last commit 0.99 and 1.69), longest gap 35 and 68 ms.
- "No loss of speed" is not shown: 3.0 percent more processor time at 240 (speed row under D24).

### D24N - Windows build and test machine

**Status: Done (user-accepted 2026-12-30). Dependencies: D24I, D24J, D24K, D24M.** Design: [note 704](../documentation/704-d24-release-design.md).

Scope: a portable zip with one program to start, cross-built from Linux, tested in a Windows 11 Vagrant machine.

**Work log**

- 2026-12-26 to 2026-12-28: The zip is cross-built with llvm-mingw and needs no install and no administrator rights. Fixed on the way: files held by an antivirus, keyboard
  focus after the setup, command windows during it, refused helper starts under Proton, minutes of black picture under Wine, the
  security camera's picture after a load, the window icon, and a freeze watch that could itself freeze the game.
- Earlier candidate `31f8305ecdfdd3bc`: Windows 11 virtual machine 28 of 31 checks, then 13 of 13 on the same installation; Proton 11.0 22 of 23 and real
  keys 18 of 18; Proton 10.0 17 of 17; Wine 9.0 17 of 17 and 18 of 18. The misses in the virtual machine: sound switched off by the test itself, a changed
  health value after the load (Duke was hit), and a real one: a settings change was not stored while another program held the file (D24P).
  The Proton miss was a scripted key; its cause was not found, and real keys work.
- Candidate 8 passed one first start under Wine. Windows 11 virtual machine 29 of 31, Proton 11.0 22 of 23, Wine 9.0 16 of 17, real keys 18 of 18 on both; every miss came from the test setup.
- The user played an earlier candidate under Wine 9.0 and Proton 11.0. Slow moments under Proton were gone once nothing else ran on the computer.
- Open: pauses of about half a second as level 1 appears (Proton, Wine, busy computer). Quiet computer, candidate 8: 11 of 12 starts under Proton 11.0 and 12 of 12 on Linux without a gap over about 31 ms; one start had three of up to 171 ms while the processor ran at 800 MHz.
- **Not tested:** controllers, Windows 10, Windows on a real graphics card, speed under Windows.

### D24O - LEVEL SELECT pictures for new players

**Status: Todo (first after the alpha). Dependencies: D24J, D08G10.**

`build_level_pictures.py` starts the game several times (about a minute and a half), so the first start leaves it out and the page
  shows names only. Idea from the split work: the game keeps a picture of each level the player visits. D08G10 made the page for source builds; its pictures show the game and may not ship.

### D24P - Settings and best times are written again when a file was held

**Status: Todo (after the first alpha). Dependencies: D24N.**

A write is tried for 0.2 s and then given up. Seen once in Windows 11 with a stand-in that holds files for 0.4 s. By reading, the camera
  settings, a new best time and the window size share the pattern; the best time is lost for good. Keep an "unsaved" mark, try again about once a second and at quit, one
  helper for all four files. Linux is not affected.

### D24Q - Repeatable builds

**Status: Todo (after the first alpha). Dependencies: D24I.**

Two builds of one source differ only through `__TIME__` in `crash_trace.c` and the checksum after it.

### D24R - Software renderer without a graphics driver

**Status: Todo (needs the user's decision). Dependencies: D24L, D17BG.**

At the title in Ubuntu 22.04 on four processors: about 1 game frame a second with software OpenGL, 59 with our software renderer. It changes the look, and the
  user chose a notice in D17BG, so this needs a new decision. The player's own choice always wins.

### D24S - Last small copied tables come from the disc

**Status: Todo (after the first alpha). Dependencies: D24J.**

`enemy_reach.inc`, `title_vista.inc`, `gadget_hud.inc`, `water_pocket.cpp`.

### D24T - Small leftovers of the release checks

**Status: Todo (after the first alpha). Dependencies: D24M.**

The full run of `ttk-controls-test` stops at an older check. `s_place_state` passes through a placeholder value (only processors with two cores and more than two threads).
  `gpu.c` near line 1970 reads the live frame number in a picture (other games only).

### D24U - Test round on systems nobody has tried

**Status: Todo (with the first alpha). Dependencies: D24L, D24N.**

Controllers, Windows 10, Windows on a real graphics card, AMD and Intel graphics, AMD processors, a normal Linux desktop, sleep and wake. D19F3 covers the
  Xbox pad's prompts only; D25 is the acceptance of the whole release. macOS has no download and is not part of this row.

First results (2026-12-28, D24W): Windows 10 and 11 on real NVIDIA cards, an AMD processor and Sony controllers work. Still open: AMD and Intel
graphics, Xbox pads, a normal Linux desktop, sleep and wake.

### D24V - Updates from inside the game

**Status: In progress (added 2026-12-28). Dependencies: D24K, D24L, D24N.** Design of the downloads: [note 704](../documentation/704-d24-release-design.md).

The player learns of a new release in the game and installs it there, instead of fetching a file by hand. The source is this
repository's GitHub releases, nothing else.

Scope:

- **Look for a newer version.** Ask GitHub's public release list, at most once a day, off the game thread. Alphas are pre-releases,
  which GitHub's "latest" link leaves out, so read the list and compare versions (`0.1.0-alpha.2` is newer than `0.1.0-alpha.1`,
  `0.1.0` newer than both). No connection, a slow one or an error is silent and never delays the start.
- **Ask first.** A page of our own on the title screen: the new version, what changed, the size; UPDATE, LATER, SKIP THIS VERSION.
  Nothing is downloaded without a yes. A setting turns the check off, and the first start says that it exists. Nothing
  about the player is sent.
- **Install safely.** Download beside the old one, compare with the release's checksum, and replace only a whole, correct file. Decide
  whether the releases also get a signature: a checksum from the same page does not protect against a
  changed release. An interrupted update leaves the old version working.
- **Every download in its own way.** AppImage: replace the file, also when its folder cannot be written (then say so and open the
  release page). Windows: a running program cannot replace itself, so the start program swaps the folder at the next start and leaves `game/`
  alone. `.tar.gz`: the same. Flatpak: the store updates it and its sandbox has no network, so only the store's way there.
- **Keep the player's things.** Saves, settings and the disc stay. Copy the saves before the first start of a new version: savestates
  of a newer build do not open in an older one. If the new version needs the long setup again, say so before the download.
- No system-specific code outside the platform layer.

Acceptance: on Linux (AppImage, `.tar.gz`) and Windows an older release finds, installs and starts a newer one from a test release
list, with saves and settings kept; pulled network, full disk, wrong checksum and a stop halfway all leave a working game; with the setting
off there is no connection at all.

Work log 2026-12-30: step 1, "look and tell", is built. It is off while
`recomp/src/ttk/update_channel.h` holds no address or public key: no menu row, no connection.

- The file: text, version, date, download page and up to 8 lines of what is new, with an Ed25519 signature
  (Monocypher 4.0.2, vendored, checks it). `update_rules.h` holds the format and the version order. Words it does
  not know are skipped, so step 2 can add the downloads for later games.
- The fetch (`update_fetch.cpp`, the platform layer): Windows' own WinHTTP and the system's libcurl elsewhere, both opened at run time, so
  nothing is linked, shipped or installed and the system's certificates are used. https only, 16 KiB, 12 seconds, on its own thread.
- The choices and the last look are in `updates.txt` in the player's config folder, the last good file in `update-news.txt` beside it. The
  profile is unchanged. Only a download's launcher (`player.py`) names the version and the folder, so developer launches never ask. A Flatpak gets neither.
- Making the file: `recomp/tools/release/update_file.py` (new-key, public, make, check). What is new is written once, in `update_news.h`; a test fails
  when its version is not `recomp/VERSION`, so every release has to write it.
- Tests: `tests/local/test_update_check.py`, `tests/local/update_rules_native.cpp`, and a game lab against a local server.

Work log 2026-12-30: installing with one press, for the AppImage and the .tar.gz. Windows is prepared and has a switch of its own.

- Switches in `update_channel.h`: `channel_install` (Linux) and `channel_install_windows`. False: UPDATE opens the page, as in step 1.
- The signed file has one `file` line a download: size, unpacked size, SHA-256, game code key, address (`update_file.py make --download`).
- The game (`update_install.cpp`) downloads one new file, checks its size and SHA-256 and leaves a note. It touches nothing installed.
- The launcher (`tools/local/updater.py`) starts the new version from beside the old one. When it has shown its title screen it gets the old
  one's place with one rename: the AppImage itself, or `app-now.txt`, which tells `launcher.c` the program folder. Stopped at any point, the
  next start finishes it or goes back. A new version on trial shows no error page; it ends, and the old one says why.
- An archive unpacked by hand over an updated folder is what starts: `app-now.txt` names the BUILD it came after.
- `duke-ttk` / `duke-ttk.exe` itself is never replaced by an update.
- Windows: WinHTTP linked openly; the finished file goes through IAttachmentExecute (`update_save.cpp`), and its mark is copied to the
  unpacked files. Not proven on real Windows.
- Tests: `test_updater.py` (stopped before every change of a file, then stopped again; a full drive at every step), `test_update_check.py`, and
  `tools/release/update_test.py` with two finished downloads.
- The start program `duke-ttk.exe` is one identical file in every release (version 1.0, no time stamp, SHA-256 fixed in `build_windows.py`).

Work log 2026-12-31: installing with one press, tried on real Windows 11 with Defender on and real packages.

- The launcher opens its page while the game is still in front, and the game gives it the keyboard before it closes
  (`DNTTK_UPDATE_PAGE`, `update::handed_over`). The page gives it on to the new version's first window. The page asks
  for the keyboard again until it has it: one request can come before the permission.
- No time limit while the new version's process lives. A temporary refusal (Windows errors 5, 32, 33, 731, a folder that
  is not opened, exit code 75 of the new launcher) is tried again for up to 15 minutes. The page explains it and has CANCEL.
- A new version that starts too late, after the old one went back, ends without a window and changes nothing.
- WinHTTP calls a connection that broke in the middle a normal end. `update_fetch.cpp` now compares with Content-Length.
- `tools/release/update_test_windows.py` runs the cases of `update_test.py` inside Windows and adds `front`, `full`,
  `held`, `held-game` and `canceled`.
- `duke-ttk.exe` and `launcher.c` are unchanged.
- `channel_install_windows` is on. Passed on Windows 11 with real packages: the update itself (saves, cards and disc folder identical, the old save
  loads), CANCEL, a lost connection, a cut-short, damaged or missing download, a wrong signature, a full disk, a read-only folder, stopped at
  three points, a new version that crashes, a second copy, a version that needs a new setup, and both programs held back for minutes.
  A download with the Mark of the Web, started by double-click, meets SmartScreen once at the very first start and not again after the update.
- Not tested: a hold by a real antivirus program with this build (it was simulated), Smart App Control on, the real https address, a real graphics card.
- Antivirus, with the download on a fresh Windows 11 and Defender's normal settings (cloud, sample submission and block at first sight on), twice:
  no detection; only SmartScreen's page at the first start. Setup with a disc was not part of that run. The README has steps for Avast and Defender.
- `PSX_PLAYER_BUILD` (runtime option, on for the downloads): no code of the framework's developer tools that runs command lines, and the debug port
  opens only with `--debug-port`.

### D24V1 - Updates under Proton

**Status: Todo (backlog; added 2027-01-01). Dependencies: D24V.**

Found on 2027-01-01 with the Windows download of v0.1.0-alpha.6 under Proton, which was offered v0.1.0-beta.1 by the public version file. UPDATE downloads the file, then the page says WINDOWS OR YOUR ANTIVIRUS DID NOT
ACCEPT THE FILE. The log: `saving the download: the service, 0x80040154`, class not registered: there is no attachment service (IAttachmentExecute, `update_save.cpp`) in that Proton. Nothing is changed
and OPEN DOWNLOAD PAGE works, so the player can still update by hand. v0.1.0-beta.1 has the same code. On Windows 11 the service is there and the update is proven (D24V).

**Acceptance:** under Proton, UPDATE installs the new version with saves and settings kept, or the page opens the download page at once and says why in true words. On real Windows nothing changes: a file that Windows refuses
is still refused, and only a missing service under Wine or Proton counts as missing. Tried with the public download under Proton and on Windows 11.

### D24W - First Windows test reports

**Status: Done (user-accepted 2026-12-30). Dependencies: D24N.** Parent of D24W1-D24W6.

Three reports on the Windows zip of v0.1.0-alpha.1: Windows 11 (RTX 4090, Ryzen 7 9800X3D), Windows 10 (RTX 3090, i7-10700K) and Proton
(RTX 5070, Core Ultra 7 255HX). The report sheet stays local (`research/duke-on-windows-tests.txt`), as do the Proton session's logs, settings and saves
(`research/alpha1-reports/`). Testers are not named here before they are credited.

Worked in all three: unpacking and starting, setup (38 seconds to about 4 minutes), saving and coming back, controllers (a DualShock 4 and
a "DualShock 5" were named). The Windows 11 system held 240 pictures a second at 4K.

Not worked on here:

- FRAME RATE of 300 and more stutters, and so does a mouse polling above 4 kHz (Windows 11 report). Accepted as limits; list them in
  [note 706](../documentation/706-d24-known-limits.md) at the closeout.
- Windows Defender warns about the unsigned program or scans it first. Already in note 706.
- Wish: a free camera on the map. It exists (F, follow mode, D70A), so it only needs to be easier to find. The other wish, automatic
  mantling, is D24W5.

**Working through it in one go (user decision, 2026-12-28).** Selecting D24W selects all five children, worked on side by side by several
agents. The fixes make v0.1.0-alpha.2.

- One lead owns the board, the notes, the merge and the final tests. Each child gets one agent with its own work tree, build folder, debug port, settings and
  test cards. Agents do not commit and do not edit the board.
- Start D24W1, D24W2, D24W3 and D24W5 together. D24W4 starts when D24W1's stall log exists, because it uses it.
- Speed measurements (D24W1, D24W4) need a quiet computer: nobody else builds or plays while one runs, so keep them short and announce them. Check the power
  supply and the processor speed before each one.
- D24W1 names its cause from a measurement before anything is changed. D24W2 goes ahead with D64's lab when the tester's save is not here.
- Merge one child at a time, in the order D24W2, D24W3, D24W5, D24W1, D24W4, then one build and one run of the usual tests on the result. Vanilla gets a
  launch check only. Do not repeat a test that passed on unchanged code.
- What needs a person or a tester's computer (the feel of D24W5, the picture on real Windows for D24W1 and D24W4) becomes Needs playtest with a short list, not a
  guess.
- When everything is merged, set `recomp/VERSION` to 0.1.0-alpha.2 and offer the user the release build (note 705). The build of the downloads, commits, pushes and publishing each
  wait for the user's word.

Acceptance: each child is fixed, or closed with its reason, or waits only for a named check by a person; note 706 carries what stays; the fixes are in v0.1.0-alpha.2.

Work log 2026-12-28: all seven children are merged and in v0.1.0-alpha.2, with the SOURCE play style (D08AK). A separate review of the merge found two faults, both fixed: the quick end of the Windows program (D24W7) did not wait for a save still being written, and SOURCE kept its landing state through a climb. 604 Python tests pass on the merged source. What is left needs players and testers; each child names it.

### D24W1 - Half-second stalls on Windows and Proton

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W.** Related: D23BH, D23BG, D23AQ.

The Proton session's log has 19 seconds with a sound underrun in about 22 minutes of play. In those seconds the game ran at 24 to 51 updates
instead of 60 and the picture at 79 to 195 instead of 240, so game, picture and sound stopped together, for up to about half a second. A Linux
log of the same release has none in about 6 minutes; that is short, and the power supply of the two sessions is not known to be the same.

Reported or logged places in level 1 (`NAME 0 x y z facing`):

- `5674 -6648 37950 84` (room 18), at the train button: 31 updates a second in the log.
- `24331 -6648 82437 75` (room 51): the stall is logged close by, at 23941 -6638 82527.
- `18173 -6654 127283 34` (room 42): two stalls while standing still.
- The Windows 10 report has one strong lag spike in the corridor opposite the night vision goggles, toward the sentry gun, near
  `37449 -6391 108405 276` (room 38). It did not come back on a second run, and there is no log of it yet.
- The Proton report also has the level-end picture holding a little longer than on Linux.

Causes are open. Look first at what happens once and then never again in a session (new code captured, first use of a sound, picture or shader, a file written),
because stalls that do not repeat fit that. Then the whole-image copies for the in-between pictures: `restored from written pages 0.0%` in the log means
that Windows copies everything (D23BH). Rule out the processor braking on a USB-C supply (D23AQ); the Windows log cannot show it.

Method: make the game log the part that took the time in any stall over 100 ms, then play the listed places on Proton on a
full power supply, first run and second run, with FRAME RATE 60 and 240, against the same route on Linux.

Acceptance: the cause is named from a measurement; the level 1 route on Proton has no sound underrun after the level has started; Linux speed and Vanilla unchanged.

Work log 2026-12-28 ([note 713](../documentation/713-d24w1-stalls.md)): **the half-second stalls are not explained and not fixed.** A separate freeze of 7 seconds after a start was located in the tester's dump: the renderer asked OpenGL for its state while NVIDIA's driver thread was busy. It no longer asks while drawing. The session log now names the part that took the time in every stall (`[TTK stall]`). Proton at 60: no stall and no underrun; at 240: 2 stalls and 1 underrun a route for both the old and the new program, one run each. Not run on real Windows. Needs: the logs folder of the next session of each tester.

Work log 2026-12-28, from a played session of v0.1.0-alpha.2 under Proton: **the cause of the Proton stalls is the braked processor** (D23AQ, note 703). With the desktop's
balanced profile every second with a sound underrun was logged with the processor down to about 390 MHz. The game's notice came at the third one. The user then chose the power-saver
profile and reported the stalls gone. The older session's log could not show the brake, so for its 19 seconds this is the likely cause, not a proven one. Still open: the one lag spike of
the Windows 10 report, on a desktop computer, and the confirmation of the start freeze.

One stall of another kind is in that session after the switch: 428 ms at 22:43:40 in level 1, room 31 (`63628 -5625 53882`), once, without a sound gap. 347 ms of it were drawing, with the
processor at work for only 20 ms, so the game waited for the graphics driver. Not looked into yet.

### D24W2 - Second key card missing in level 1

**Status: Monitoring (2026-12-28). Dependencies: D24W, D64.** Related: D22K, D17BF6.

On Windows 10 the player could not get the second key card in level 1. A second run was normal. The player may still have a save of
the broken state. It can block the level, so it matters even when rare.

An older lead: D64 was closed on a user report without measuring again. In its lab a card dropped near the east end of rooms 17 and 77 came to rest about
260 units under the floor, out of sight and reach. The place in this report is not known.

Method: ask for the tester's `logs` and `saves` folders and where the second card was expected. On a private copy of the save, find the card: still with its carrier, carrier
never woken or gone, dropped out of reach, or already counted as taken. Without the save, run D64's lab scripts again (`recomp/analysis/d17bf6/drop.py`, local) over
all places where the carrier can die.

Acceptance: the cause is known and fixed so that a card always ends where it can be reached; or, with no save and a clean lab run, Monitoring.

Work log 2026-12-28 ([note 712](../documentation/712-d24w2-mission-drops.md)): not reproduced; the carrier dropped its card in 205 of 205 deaths, near and far, with shotgun, pistol and gatling gun. One original fault can lose it: with 32 uncollected drops in the level the game creates no further one. Fixed in general (Modernized): a dead carrier's item that Duke never had is dropped again, or laid where he stands when he was close for 12 seconds without getting it. States saved after the loss recover. That this was the tester's case is not proven. Open question to the tester: were most dropped items left lying?

### D24W3 - First-person view through the ceiling in the crate room

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W, D11B.** Related: D11D.

In first person the view went through the ceiling in level 1's crate room, on the way between the dark doorway and the boxes (Windows 11, 4K at 240). The user knows
of something like it there but could not repeat it on Proton. The exact spot, and whether Duke stood on a box or jumped, are not known.

Method: do not hunt by hand. Find the room, then place Duke by script on the doorway, the floor and every box, standing, crouched, jumping and mantling, looking
all around, and report each picture where the eye is above the ceiling or a ceiling face is missing. Test in-between pictures too: the report came from 240.
It is not known to be a Windows fault, so start on Linux.

Acceptance: the spot is found and fixed and the same sweep is clean; third person and Vanilla unchanged. If the sweep finds nothing, ask the tester for a landmark line, then Monitoring.

Work log 2026-12-28 ([note 714](../documentation/714-d24w3-first-person-eye-clear.md)): the eye went up to 330 units into the wall over the dark doorway when Duke climbed the crates inside it, and close under the ceiling on the upper crates. It is now held 64 units clear of walls, ceilings and lintels in every level. Crate room: 0 of 502,159 pictures at fault, 75 of 235,448 before; all rooms of level 1: 0 of 307,900. That this is the reported spot is inferred.

### D24W4 - Hitches after switching back in borderless

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W, D24W1.**

On Windows 11 in borderless the game hitched for about 20 seconds after each switch back to it. The Windows 10 and Proton reports had no such trouble. The log of
that session would show whether the game or only the picture falls behind.

Method: after D24W1, whose stall log helps here. Switch away and back on Windows at 240 and see how the game catches up: picture pacing, the sound buffer and the in-between
picture workers. Virtual machine results do not count for speed (no graphics card).

Acceptance: smooth within a second of coming back, confirmed by the tester; or the cause is outside the game and note 706 says so.

Work log 2026-12-28 ([note 711](../documentation/711-d24w4-switching-back.md)): not reproduced, cause not proven. On return the sound buffer, the learned timer lateness, the display phase and Windows' quality of service now start afresh, and UNLIMITED finds its rate in 0.5 s instead of 12. The log's `[TTK window]` lines say what the next step is. Needs: the Windows 11 tester switches away and back a few times and sends the logs folder.

### D24W5 - Automatic mantling as an option

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W, D08AH10.** Related: D08T1, D08AH8, D08AH9.

A tester asked for automatic mantling. Half of it exists since D08AH10: OPTIONS > GAMEPLAY > CUSTOMIZE STYLE > GRAB: AUTO catches a ladder
or ledge in the air when the player pushes toward it. Mantles from the ground always need E. The user wants automatic mantling as an option, not
as the default.

Scope: a choice that also mantles from the ground when the player keeps pushing into a ledge or crate Duke can climb, with a short hold
so that brushing past or taking cover does not climb. Reuse the tests that E uses. Decide whether it is a third choice of GRAB or its own row, and give it a name and help text
that a new player finds. HOLD KEY stays the default in every style, and saved settings do not change.

Acceptance: with the option on, level 1's crates and ledges are climbed with the direction alone; no climb when running along a wall, backing away,
fighting beside a crate, pushing a block or riding a lift; keyboard and controller, first and third person; with it off, nothing changes; Vanilla unchanged.

Work log 2026-12-28 ([note 707](../documentation/707-d24w5-automatic-mantling.md)): GRAB has a third choice, AUTO CLIMB; HOLD KEY stays the default in MODERN and CLASSIC. The direction alone, held for 0.2 seconds, climbs what E climbs (314 of 321 spots gave the same answer, 6 of the other 7 on a repeat). No climb while running along, backing off, fighting, crouching or on a lift. One case is by design: running along a ledge straight into another one climbs that.

### D24W6 - Play well on a small USB-C supply

**Status: Done (user-accepted 2026-12-30). Dependencies: D23AQ, D24W.** Related: D24W1.

On a USB-C supply smaller than its own adapter a gaming laptop can brake its processor to about 400 MHz when processor and graphics chip peak
together ([note 703](../documentation/703-d23aq-struggle-points.md)). Holding power saver cures it on Linux through `run.py` only. The Windows program, also under Proton, has nothing like it.

Method: find and remove processor work of ours that does nothing (waiting in a loop, workers that spin); then a request for lower peaks that each system offers to an ordinary
program, given back at the end; under Proton, the launch option if nothing else reaches.

Acceptance: fewer brakes and slow seconds measured on the same scene and supply, on Linux and with the Windows program under Proton; no loss of smoothness or input delay on a full supply; Vanilla unchanged.

Work log 2026-12-28 ([note 708](../documentation/708-d24w6-small-power-supply.md)): OPTIONS > ADVANCED > PERFORMANCE > POWER SAVER, off by default. Linux: 13 brakes in 16 seconds without it, 1 with it, game at 60 either way. Windows asks for a lower clock in its own way; that has not run on real Windows. Under Proton the row cannot reach the system and says so; the manual has the Steam launch option.

### D24W7 - Windows program crashes while it ends

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W.** Related: D24W1.

One tester's setup log has three of four sessions ending in a crash (0xC0000005 twice, 0xC0000409 once), after the saves and settings were written. The player then
reads that the game stopped by itself, and a crash dump of about 28 MB is left behind.

Work log 2026-12-28: the crash is inside the C library's end of the program; which part is not known. The Windows program now writes everything itself, waits for a save still
being written, and ends without that step. Under Proton three of three closed windows ended in 0.1 s with a clean report. Older tests ended the game by a debug
command and so never saw this. Not run on real Windows.

Acceptance: a tester quits several times, by the menu and by the window, and never sees the message.

### D24W8 - Stutter with very fast mice

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W.** Note: [717](../documentation/717-d24w8-fast-mice.md). Known limit: [note 706](../documentation/706-d24-known-limits.md).

The Windows 11 report has stutter with a mouse polling above 4 kHz. Cause not measured. First suspect: every report is handled as an event of its own.

Method: send 1000, 4000 and 8000 synthetic reports a second and measure what each costs; then join the reports between two pictures into one movement, without losing any of it. Log the highest
report rate of a session.

Acceptance: 8000 reports a second cost no more than 1000 within the noise; the view turns by exactly the same angle for the same movement; confirmed by the tester.

Work log 2026-12-29: cause measured. The late view copied only the first 128 reports waiting in the queue; at 8000 a second more wait, so the newest movement was missing and the view stood still, then
jumped. No report was lost and none cost much, so they are not joined: every waiting report is now used, in order. Pictures standing still at 8000 a second and 240 pictures: 26 to 27 percent before,
3.7 after in the Windows program under Proton; 25.9 to 0.3 under Linux. View angles are the same as before at 125 to 1000 reports. A session's log ends with the highest report rate. Left: under Proton
8000 reports still cost pictures (149 instead of 223 a second), in Wine and SDL's reading thread. Real Windows 11 and a real fast mouse are not tested.

### D24W9 - Program files missing at the first start

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W, D24J.**

A fourth tester could not finish the setup of v0.1.0-alpha.2 on Windows. The disc check, the packs and the recompiler ran; the first compile ended with 3221225781 (0xC0000135, DLL not
found). Windows showed errors for `libc++.dll`, `libLLVM-23.dll` and `libclang-cpp.dll`, and our page only named a C file.

Cause: the three files are in the .zip, byte for byte those of alpha 1, which set up on two Windows computers, and alpha 2 sets up under Proton. They were gone from the unpacked folder. Why is not
known: an incomplete unpacking, or an antivirus program that took them away.

Acceptance: a setup with lost or cut-off program files stops before any work with a page that names them and says what to do; the tester's setup finishes after unpacking again, or the reason is known.

Work log 2026-12-29: the packer writes `app/files.json`, the name and size of every program file. The setup compares it before it starts and again after a failed step, writes all lost names to
`setup.log` and shows the page FILES OF THIS PROGRAM ARE MISSING. A finished game still starts without its compiler. The Windows README says the same. Tests: lost, cut off, lost during a
setup, and the alpha 2 .zip with the three files removed. Not run on real Windows. Downloads made before this change have no list and behave as before. The tester has steps for unpacking
again; the answer is open.

Second report, 2026-12-29: after unpacking again all files were there and the compiler started, but it could not open `mingw32-common.cfg` (Permission denied). TRY AGAIN finished the setup, so the
refusal was temporary; an antivirus program is the likely cause, not proven.

Work log 2026-12-29, second part (user decision: expect an antivirus program to hold files, wait, and go on): every step of the setup now waits up to about three minutes for a held file, says so in the
window and goes on by itself; after that a page explains it and TRY AGAIN continues. Tested with stand-ins and with the Windows program under Wine while another process held compiler files. Note:
[719](../documentation/719-d24w9-antivirus-and-setup.md). v0.1.0-alpha.3 was built from
51ba66e: contents checks and first starts of all four downloads, all 21 levels, CI passed. On Windows 11 in the virtual machine, with Defender scanning, the setup finished without a wait; with a library held
before the start and the settings file held during the compile it waited and finished. Left: other antivirus programs. It stays a private alpha until that gap is closed (user decision).

Tester report 2026-12-29 on v0.1.0-alpha.3: Windows 10 with Defender and Malwarebytes, unpacked with Windows; setup in 2 minutes without a wait or a stop. The first other antivirus program with this
version. Not known: whether its background scanning was on (the free version only scans on request), so the gap is smaller, not closed.

### D24X - Training in parts for the optimized build

**Status: Todo (after v0.1.0-alpha.2; added 2026-12-28). Dependencies: D24N, D62.** Guide: [note 705](../documentation/705-d24-release-guide.md).

A release reuses the training counts there are and takes about 20 minutes. New counts take about 2 hours for both systems, all or nothing. User wish: divide the
training, so that a change to the movement only needs the movement trained again.

What is there already (read from the tools): the build names the functions that lost their counts; `pgo_train.py` can play parts of its route (`--views`, `--levels`,
`--crowd-levels`, `--classic-levels`, `--vanilla-levels`); GCC keeps its counts per source file and LLVM per function, and `llvm-profdata` can pick functions by name.

To do:

- Name the parts by what they play: movement, first person, drawing at 240, fights, menus, Classic, Vanilla, game code. Give each a route of a few minutes, and a movement route that
  jumps, climbs, swims and uses every play style (today's route only walks).
- From the list of lost functions, choose the parts to play; replace only the counts of the changed files or functions and keep the rest.
- Check the weights first: the compiler judges what is hot against the sum of all counts, so a part played for longer or shorter than before must be scaled.
- The counting build is needed each time (7 minutes for Linux, 5 for Windows, measured): see whether only the changed files can be built with counters.

Acceptance: after a change to the movement code alone, new counts for both systems in 30 minutes or less, unattended; the `speed` test is no slower than with whole
training; the release tool says which parts are worth training.

### D24Y - Smart App Control on Windows 11

**Status: Done (user-accepted 2026-12-30). Dependencies: D24W, D24J.**

Report, 2026-12-29: on a Windows 11 PC with only Microsoft Defender, v0.1.0-alpha.3 needed Smart App Control turned off first. After that the setup took 1 min 30 s and all eight steps of the test
sheet passed. Not known: what was blocked first (the start of `duke-ttk.exe`, a library, the compiler, or the finished game) and the exact message.

Why it matters: a player should not have to lower the protection of the whole PC to play. A web search found no way to allow a single program or folder; D24Y1 has to confirm that.

Read from the code: nothing in the download is signed ([note 706](../documentation/706-d24-known-limits.md)). The setup starts a packed Python and compiler, links a game program on the player's PC and
runs it. That program is new on every PC, so signing the download alone may not be enough. `BLOCKED` in `recomp/tools/local/setup_engine.py` knows Windows error 4551 and shows a page, but only when
the finished game is started for its check.

Boundaries: only ways Microsoft supports. No trick to slip past Smart App Control, no change to Windows settings by our program, and no registry edits as advice. Buying a certificate, opening an account,
or sending files to Microsoft or a signing service needs the user's decision first.

Direction (user decision, 2026-12-29): the main result is a friendly README that tells the player what to do (D24Y5). The players expected here already use emulators such as DuckStation and download
recompilations from GitHub, so clear steps should cover most of it. Signing is parked: it is probably out of reach, and no time goes into it unless the user asks. First learn how comparable projects word
their README and what they do (D24Y6).

Order: D24Y6, D24Y1 and D24Y2 side by side, kept short; then D24Y5, the README. D24Y4 is parked and is not started with the others; D24Y3 is canceled. One owner for the virtual machine at a time.

Acceptance: one note says what is blocked and why, says what comparable projects do, compares the ways out with evidence, cost and limits, and recommends one; instructions alone are a valid result. The user then chooses what gets built for v0.1.0-alpha.4.

Work log 2026-12-30: [note 724](../documentation/724-d24y-smart-app-control.md) has the findings, the measured blocks, what other projects do and the ways out. Result: clear instructions (README, the download's guide and the setup's own pages).
Signing (D24Y3) is canceled; another setup design (D24Y4) stays parked.

### D24Y1 - What Smart App Control allows

**Status: Done 2026-12-30. Dependencies: D24Y.**

Answer from Microsoft's own documents, with links and dates, and mark what only comes from forums:

- What is checked: programs, libraries, scripts, packed Python modules (`.pyd`), files without the mark of a download. Which signatures count, and what reputation from the cloud does for an unsigned file.
- How a program compiled on the PC is treated, and what Microsoft tells developers and open source projects to do.
- The states (evaluation, on, off), which PCs have it on, and whether one program can be allowed.
- Turning it on again: Microsoft's help page is reported to say that recent updates allow it without a new installation, while some people report a gray switch. Which Windows versions?
- How it differs from the SmartScreen page with "Run anyway", and from Defender.

Acceptance: every question answered with a source, or listed as open for D24Y2 to measure.

Work log 2026-12-30: answered from Microsoft's documents, with links, in [note 724](../documentation/724-d24y-smart-app-control.md). No single program or folder can be allowed.

### D24Y2 - Which of our files it blocks

**Status: Done 2026-12-30. Dependencies: D24Y.**

Use the Windows 11 virtual machine of D24W9. Its Smart App Control state is unknown; take a snapshot before changing anything, and see whether it can be truly on there, not only evaluating.

- Run the finished v0.1.0-alpha.3 .zip, marked as a download, from unpacking to the first level. Write down the first block, the exact window or error code and what our setup shows.
- Read the code integrity events of Windows for each block: file, reason, signature level. Go on past each block where that is possible (evaluation state), to get the whole list and not only the first file.
- Cover `duke-ttk.exe`, the packed Python and its modules, the compiler and its libraries, the linked game and its libraries.
- Compare with it off: the same .zip has to pass, or the cause is something else.

Acceptance: a list of every file with allowed or blocked, the reason and the event; or a plain statement of why it could not be reproduced and what a tester's PC would have to show.

Work log 2026-12-30: measured on Windows 11 25H2 with Smart App Control on, alpha.3: five rounds stopped 1, 0, 2, 2 and 2 of 24 files. `duke-ttk.exe` was among them four times, `libwinpthread-1.dll` three times. The answer for
the same file changes. With it off or evaluating nothing was stopped. [Note 724](../documentation/724-d24y-smart-app-control.md).

### D24Y3 - Signing the download

**Status: Canceled (user decision 2026-12-30: the downloads stay unsigned). Dependencies: D24Y, D24Y6, D24Y1.**

Compare, with sources and current prices: signing services for open source projects, Microsoft's own signing service, ordinary certificates and the Microsoft Store. For each: who can get it (private
person, country, project rules), cost a year, what identity it shows in public, whether the build has to run on their servers, and whether Smart App Control and SmartScreen accept it from the first day.

Also: which of our files need it (the libraries and Python modules too?), which already carry a signature upstream, how it fits `recomp/tools/release/release.py`, and whether a game recompilation is
accepted at all.

Acceptance: a table and one recommendation. Nothing is bought, applied for or uploaded without the user's decision.

### D24Y4 - A setup without a new unsigned program

**Status: Todo (parked; only if the user asks; added 2026-12-29). Dependencies: D24Y, D24Y6, D24Y1, D24Y2.**

The question: can the player's own disc become a running game without a new unsigned program or library on the PC? The game's code cannot be in the download, signed or not.

Look at, with evidence for each: what D24Y1 says about code made on the PC; a signed program that runs the game's code from the disc at run time, as emulators do (the framework's interpreter and its
other backends: what works today, measured speed against the compiled game); and any way Microsoft offers for programs built locally. Say plainly if none is good enough.

Rules: the design has to be one Microsoft supports, not a way around the check. Release simplicity stays as it is (download, disc image, run). The compiled game stays the normal way where it is allowed.

Acceptance: each design with a small test or a reason why not, its speed, the work it needs, and a recommendation. No change to the player build in this job.

### D24Y5 - What the player is told

**Status: Done (user-accepted 2026-12-30). Dependencies: D24Y, D24Y1, D24Y2.**

The page WINDOWS DID NOT LET THE GAME START tells the player to allow the folder in Smart App Control, an antivirus program or a rule of the PC. For Smart App Control that advice is probably wrong. The
Windows README, the known limits and the test sheet do not mention it.

- The README first, written for a player who knows emulators but not this program: the steps from the download to the first picture, each Windows message with its exact words and what to press, and what to
  do about Smart App Control. Short, with the common case first. The GitHub README, `README-windows.txt` and the test sheet say the same.
- Tell Smart App Control apart from an antivirus program where Windows lets us (error 4551, its state), and show the page at every step that can be blocked, not only the last.
- If our own program cannot start at all, no page of ours can help: the README and the test sheet have to explain it before the first start.
- Say honestly what turning it off means: less protection for the whole PC, and whether it can be turned on again (D24Y1). Never tell a player that it is harmless.

Acceptance: each blocked step leads to text that is true and says what to do, tested with stand-ins and in the virtual machine; README, known limits and test sheet agree.

Work log 2026-12-30: README, the Windows guide in the download and the known limits say the same. The setup tells Smart App Control, an antivirus program and a rule of the computer apart at every step it runs, and keeps finished work.
In 30 test cases the true cause was named 0 times before and 30 times now; finished work was kept 4 times before and 30 times now (stand-ins). Not covered: the two libraries for the original's movie and geometry
routines, which the game only loads.

### D24Y6 - What comparable projects do

**Status: Done 2026-12-30. Dependencies: D24Y.**

How do other developers who bring retro games to Windows handle Smart App Control, SmartScreen and antivirus programs? Read their repositories, release pages, READMEs, build workflows and issues:

- The Duke Nukem: Zero Hour recompilation first, and any overclocked or enhanced version of it (find the exact project and author; do not assume).
- Other N64 recompilations (Zelda 64: Recompiled and those built on the same tools), Xbox 360 ones (Unleashed Recompiled and others), and PlayStation ones, those on our own framework included.
- Ports from decompilations (Ship of Harkinian and similar), and source ports and emulators with many Windows players (EDuke32, DuckStation and similar).

For each: are the Windows files signed, and by whom; is it an installer, a .zip or a launcher; is anything compiled or generated on the player's PC, or is the game's code in the download; what the README
or FAQ tells players about Windows warnings; what players report in the issues about Smart App Control or an antivirus program, and how the developer answered.

Separate what was read from what is guessed, with links. A project whose download holds the recompiled game code avoids our problem in a way we do not use, so say where a comparison ends. Look for ideas
for an easier first start too, which the same tester report asked for. No issues, comments or messages to other projects.

Go past reading (user decision, 2026-12-29): clone the repositories and study their packaging, build workflows and first-start code, and try the released Windows downloads in the Windows 11 virtual machine,
with Smart App Control on where D24Y2 gets it on. Note for each what Windows shows, what is blocked and how many steps a player needs to the first picture; run our own .zip the same way beside them.

- Clones and downloads go in a folder outside this repository (`~/.cache/dnttk-peers/`), each in its own; nothing from them is committed or copied into our code. Note the license before an idea is taken over.
- Programs from others run only in the virtual machine, from a snapshot that is restored afterwards, never on the desktop. Downloads come from each project's own release page.
- No game images are downloaded. A project that needs one is tried as far as it goes without it.

The aim is the average: our first start should be about as easy, and our handling of Windows warnings about as good, as is usual for such projects. It does not have to beat them.

Acceptance: a table of at least ten projects with links and dates, at least four of them tried on Windows beside ours (or the reason why not), what most of them do, where we are below that average, what fits our rules, and a recommendation on whether D24Y3 and D24Y4 are worth doing.

Work log 2026-12-30: 23 projects read and eight tried on Windows. None signs its main program. Their READMEs lead with a short section for players, which ours lacked and now has. Signing is not usual and not recommended now.

### D24Z - Work for v0.1.0-alpha.4

**Status: Done (user-accepted 2026-12-30). Dependencies: D24Y, D09G, D10H10, D19AO, D17CN.**

The jobs for the next private alpha, so that they can be worked on side by side:

- [D24Y](#d24y---smart-app-control-on-windows-11): Smart App Control: a friendly README is the goal (D24Y5), after a look at what other projects do (D24Y6). Signing (D24Y3) and a new setup design (D24Y4) are parked.
- [D09G](controls.md#d09g---always-run-option-for-the-keyboard): the always run option.
- [D10H10](controls.md#d10h10---buffalo-rifle-fires-late-after-the-press): the Buffalo Rifle's delay, then every weapon.
- [D19AO](menus-ui.md#d19ao---left-stick-too-sensitive-in-the-menus): the left stick in the menus.
- [D17CN](graphics.md#d17cn---curb-strip-missing-under-one-alley-wall-panel): the alley wall.

Review of the second report on v0.1.0-alpha.3 (Windows 10, RTX 3090, i9-10900K, Defender and Malwarebytes, Xbox 360 controller). All eight steps passed. Each point and where it goes:

| Point | What happens with it |
|---|---|
| Unpacked with Windows; the warning's Run anyway worked | As described in the README; nothing to do |
| Setup in 2 minutes, no stall and no wait, with Malwarebytes on the PC | Noted in D24W9. Whether Malwarebytes scanned in the background or only on request is not known: ask |
| Opening movie 60 frames a second, the game 230 to 240 | Check here that 60 is what the movie is meant to show |
| Switching windows, saves, the views | Passed |
| Left stick too sensitive in the menus | D19AO |
| Buffalo Rifle fires late | D10H10 |
| A piece of texture off in the first alley | D17CN |

Rules for working side by side: private copies and ports, one owner for each source file at a time (`pc_input.cpp` is shared by D09G and D10H10, the menu code by D09G and D19AO), one owner for the Windows
virtual machine, and one merge with the full tests at the end.

Acceptance: each job above has its own result, the open check in the table is answered, and v0.1.0-alpha.4 is built and checked. It stays private until the user says otherwise.

Work log 2026-12-30: all four fixes and the texts of D24Y5 are in one tree. The open check: the opening movie has 15 pictures a second, shown at the game's 60, so a counter of 60 is right. Results on 2026-12-30: 627 Python tests with no failure (3 skipped) and 32 of 33 native programs pass; `ttk-scene-test` needs a crash dump that is no longer kept. The four downloads of v0.1.0-alpha.4 are built; contents checks and all starts pass (the Windows one under Wine and on Windows 11), and the tour of 21 levels passed on the build before the last setup fix. Against alpha.3: saves load both ways, eight scenes show the same pictures, and settings differ only by the new `always_run` and `version`, which that row of the long tests still reports as a failure. Not run: `drawing-loads` (its helper module `pst` is not in the repository), the freeze repeat, the one-hour run, and processor time against alpha.3. Nothing is published.
Still open and only a tester can answer: whether Malwarebytes scanned in the background.

### D24AA - Guards after a failed update

**Status: Needs playtest (2026-12-30; v0.1.0-alpha.5). Dependencies: D24K, D24W.**

A tester on Windows 11 updated to v0.1.0-alpha.4 and got a black screen, very slow intro movies and a page that did not react. Removing the data
folder helped. No logs were left, nobody else had it, and it was not reproduced. The cause is unknown; what follows makes such a start safer and the next report readable.

- Memory cards: a card file that was there but could not be opened was replaced by a blank one (measured with v0.1.0-alpha.4's code). A new card is
  now made only when there is no file, in a way that cannot overwrite one. A file that is held is tried again for a second, then left alone, and the game says so.
  A card is written beside the old one and then takes its place, so a full disk or an end in the middle keeps the old card.
- `duke-ttk --setup-again`, and SET UP AGAIN on the page after a game that stopped by itself: everything is made again from the disc and the
  settings start fresh. Saves, logs, the player's mods and movies stay; the old settings are in `config-before`.
- `setup.log` names the old and new version, what an update kept and what it made. The session log starts with version, system, display and
  graphics settings, and has the graphics card, a disc image or native routine that could not be read or loaded, and why Enter has to wait on the title page.

- An update checks the contents of everything it keeps. A damaged native routine with the right size and time passed as good, made the update
  fail and then every later start as well (measured on v0.1.0-alpha.4). A part that fails is no longer taken for good at the next start.
- Files marked read-only in the program's folder are made writable before an update and after a bad end; before, the update stopped at them.

Not reproduced on Linux: updates from v0.1.0-alpha.1 and alpha.3, setups killed at five points, damaged packs, settings, saves and 14 kinds of
damaged memory cards all opened the title at full speed or showed a page. Movies are as fast without the native routines.
Not tested: Windows itself, other display settings carried over, v0.1.0-alpha.2.

Tests: `ttk-memcard-test`, five in `test_first_start.py`.

### D24AB - Downloads count in the README

**Status: Todo (backlog; added 2027-01-01, user request). Dependencies: D24.**

GitHub counts every download of a release file but shows the number only through its public API. A badge in the README's row can show the total of all releases.

**Acceptance:** the badge matches the look of the others, shows the total of the files players download (not `SHA256SUMS`, if the badge service can leave it out) and links to the releases. It waits a few days after the release, until the
number says something; the user decides when it goes in. The count is of downloads, not of people, and our own checks are in it.

### D25 — Modernized edition release acceptance

Run the documented campaign and regression checks against both presets in a frozen candidate build. Reconcile manual, settings, supported platforms and feature claims. Choose release scope explicitly; optional first-person or HD packs need their own completed acceptance work to be advertised.

**Acceptance:** no known release-blocking progression, input, save or playback issue in the claimed scope; comparison evidence shows Vanilla preserved and Modernized usable; reproducible build and player instructions are complete. Record remaining issues visibly.

### D30 - List the project on recomp.board (`.recomp.json`)

**Done 2026-10-18. Opened the same day at the user's request.** Project visibility, not
gameplay. No game code, build or launch is involved.

[recomp.board](https://recomp.fyi/) ("who's recompiling what") lists game
recompilation, decomp and source-port projects. Route A: a `.recomp.json`
at the repository root owns the project's row; the board reads it daily
(the file, never anything else, and never writes to the repo), and whoever
can commit there is the proof of ownership. Format and field list:
[recomp.fyi/add.html](https://recomp.fyi/add.html), schema
`https://recomp.fyi/schema/v1.json`.

**Current state (checked 2026-10-18).** The board's daily scan already
found this repository and lists it, **unclaimed** ("Claimed: no"):

- Table row `duke-nukem-time-to-kill-musicmonstermod`: PS1, recomp; Runs on,
  Toolchain, Status and Version empty; last commit 2026-10-09 (stale).
- Game page [recomp.fyi/game/duke-nukem-time-to-kill-ps1](https://recomp.fyi/game/duke-nukem-time-to-kill-ps1):
  Maintainer empty; Description taken from the GitHub repository
  description; **Works from: "SLUS-00583 (USA), SLES-01515 (Europe)" - wrong**,
  the scan misread the README's warning that PAL SLES-01515 does *not* work;
  Started 2026-09-27; MIT; C++.
- A second, unrelated row on the same page: `alexbeavs-ps1-ports/duke-nukem-time-to-kill-recomp`
  (Psxrecomp, Windows/Linux/macOS, v0.3.6, GPL-3.0, also unclaimed). Not
  ours; leave it alone.

**How claiming works.** A committed `.recomp.json` on the default branch
claims the row: it loses the unclaimed mark, only the file (or a form from
the owning GitHub account) can edit it, and the periodic scan stops touching
it. The file is re-read daily, so editing it keeps the row current. Deleting
it releases the claim (the row keeps status, targets, method and toolchain;
the rest is cleared). The alternative, Route B, is a GitHub issue form on
[neurocontrarian/recomp-board](https://github.com/neurocontrarian/recomp-board)
sent from the MusicMonsterMod account, but it snapshots status and notes on
the day it is sent; the file is the better fit for a moving project. The
game page offers a starter file (choose project and status, Copy the file);
for our row it is only:

```json
{
  "$schema": "https://recomp.fyi/schema/v1.json",
  "game": "Duke Nukem: Time to Kill",
  "wikidata": "Q2666099",
  "system": "PS1",
  "type": "recomp"
}
```

**Work:**

1. Re-fetch the starter file, the field list and the schema
   (`https://recomp.fyi/schema/v1.json`, `additionalProperties: false`, so
   only listed fields and `x-` extensions) before writing; they may change.
2. Write `.recomp.json` at the repository root from the starter, under
   8 KB, ASCII hyphen-minus only, and fill what the scan left empty or got
   wrong. Proposed content, for the user to approve:
   - keep `game`, `wikidata` "Q2666099", `system` "PS1", `type` "recomp";
   - `original`: **only** `{ "region": "USA", "serial": "SLUS-00583" }`, to
     replace the wrong Europe entry; a `sha1` only if the user wants it and
     it is computed locally from their own dump (never a file, link or
     mention of an ISO/ROM or where to get one, or the whole file is refused);
   - `toolchain` "Psxrecomp" (the pinned `recomp/psxrecomp` upstream);
   - `status` "in-progress" (not "playable" until a full-campaign pass is
     established, D22);
   - `targets` ["Linux"]; add "Windows" only once D24 delivers it;
   - `project` name (for example "Duke Nukem: Time to Kill Recompiled"; user
     choice), `approach` one line (static recompilation of the PS1
     executable and overlays; faithful Vanilla plus an optional Modernized
     profile), `maintainers` MusicMonsterMod with `https://github.com/MusicMonsterMod`;
   - `links`: game manual and job board in this repo; optional `help`
     (for example controller support, Windows build) and `notes`
     (600 characters max).
3. Validate the file against the schema locally (for example the `jsonschema`
   package in `.venv`), run `scripts/ci/check_repo.py`, and check
   `.gitignore` does not exclude it.
4. With the user's closeout authorization, commit and push as
   MusicMonsterMod to `main`. Optionally submit the manifest form so the row
   updates at once instead of at the next daily read.
5. Optional: mention the listing in `README.md`.

**Acceptance:** the user approves the file content; it is committed and
pushed as MusicMonsterMod (only when the user authorizes the closeout); the
board row and game page show **claimed**, the maintainer, our status,
toolchain and targets, and Works from shows only SLUS-00583 (USA). Keep the
file current when status or targets change (for example after D22, D24 or
D25).

### D31 - Eye-catching README (hero banner, icon, social preview, art credits)

**Todo, design locked (2026-10-20). Opened 2026-10-20 at the user's request;
reworked the same day to an own-assets approach (the user preferred a fully
legitimate route).** Project presentation, not gameplay. No game code changes.

**Locked design (user, 2026-10-20: the design is final, and the job stays in
the backlog).** Concept version 7 of the artifact below is the
approved README; a saved copy is
`research/artwork/readme-drafts/readme-concept-7.html`. It fixes:

- Hero: our LA capture with Duke facing the camera firing, the "KaBoom"
  explosion behind him, Anton "DUKE NUKEM: TIME TO KILL" / gold
  "RECOMPILED" (weathered: hard chisel bevel, flat faces, grungy pitting,
  dents and rust, concept 9) / tagline;
  `readme-hero.jpg` cut from `hero16-grit.png` at
  (0,62)-(1707,773), 1600x666; `social-preview.jpg` 1280x640.
- Icon: the in-engine Photon portrait (`ttk-recomp-icon.psd`,
  `icon-ingame-*.png`) for the README; the game executable and window use
  it through D32.
- Vanilla vs Modernized comparison and table; screenshots (third person LA,
  Wild West, first person at the Time-Space Warp, first person Wild West
  street); the "First person: gadgets and power-ups" set (`shots/fp-*.jpg`:
  steroids, `[ / ]` switcher, Double Duke, invincibility plus Double Duke,
  night vision, mission items); the eras strip with Rome and Dark Ages
  brightened and captioned as such; quick start, credits and disclaimer.

**Asset rules (user decision 2026-10-20):**

- Commit no commercial key art: no poster, no edits of it, no Wikipedia logo
  (its page says the trademark exception does not extend to reuse), no
  advert slogans. They stay in `research/artwork/` for reference only.
- Name the game in plain text in our own type; never imitate the official logo.
- Screenshots: a few of our own captures from this build, captioned with the
  feature they show; no FMV frames, box art or menu art; compressed, modest
  resolution. Link videos rather than hosting them.
- Extras only when public domain or open license (U.S. government photos,
  SIL OFL fonts), always credited.
- Disclaimer: unofficial, not affiliated (Gearbox, 3D Realms, n-Space, GT
  Interactive, Sony); images removed on a rights holder's request.
- Icon: our own in-engine portrait composited in Photon (user, 2026-10-20:
  so the project can safely claim the icon as its own). The poster-cut icon is
  retired to `research/`. Duke's character and likeness remain the trademark
  owner's, as in every screenshot; the composite itself is our work.

**Concept 2 (2026-10-20).** Private artifact
https://claude.ai/artifact/GodtFaGHo1o8mztw3hhs1a (version 2): GitHub-dark
README mock, the rules, the asset kit and open questions. Local only (all
under ignored `research/` and `recomp/analysis/`):

- `research/artwork/d31-photon/`: `build_hero.py` and `ph.py` (headless
  Photon build: our capture, HUD removed by content-aware fill, the "KaBoom"
  explosion masked behind Duke with a linear-dodge glow, shading, live Anton
  type with gradient/stroke/glow), `ttk-recomp-hero.psd` (layered master),
  `readme-hero.jpg` (1600x666, 164 KB), `social-preview.jpg` (1280x640),
  `icon-poster-kept.jpg` (retired), `build_icon.py` and `ttk-recomp-icon.psd`
  (in-engine icon: low-angle capture cut out with `layer.removeBackground`
  and `layer.mask.apply`, fire rim light, two "KaBoom" bursts, clouds-filter
  sky, smoke, vignette), `icon-ingame-1024/512/256/128/64/32.png`, `shots/` (1280x720
  gameplay set, `vanilla-vs-modernized.jpg`, `eras.jpg` costume strip).
- `research/artwork/stock/`: public-domain photos with `sources.txt`
  ("KaBoom" Flickr 8248032542, U.S. Marine Corps; USAF 080620-F-9876D-295,
  Staff Sgt. Patrick Dixon, unused).
- `research/artwork/fonts-ofl/`: Anton and Black Ops One with their OFL
  texts (also copied to `~/.local/share/fonts` so Photon can use them).
- `recomp/analysis/d31-readme/`: capture lab (`shot.py`, `ctl.py`,
  `survey.py`, private profile, card and savestate copies, port 9371).
  Offscreen real GPU, `screenshot` gives the 4x internal render (2728x960,
  scale to 16:9); `present_shot` is only the 1024x576 window. Facing-camera
  portraits: `run_shot.py` (private launcher copy) honors
  `D31_WEAPON_AIM=none` so Modernized stops turning Duke with the camera;
  `front(off, pitch)` orbits to his front; Fire (bound to Q) shoots toward
  the lens. Levels via debug `level N`, `cheat=dnkroz` for the shoot.

**Work:**

1. Design approved (concept 7); no further picks needed.
2. Export the locked banner, social preview, screenshots and icon sizes
   (1024 master, 512/256/64) as they stand in concept 7.
3. Commit only final exports to `.github/readme/` (about 1.3 MB total),
   with an explicit allowlist for that folder in `scripts/ci/check_repo.py`;
   masters and sources stay under `research/`.
4. Rewrite the README top: banner, one-line pitch, badges, nav row,
   no-game-data note, Vanilla vs Modernized comparison and table, a few
   captioned screenshots, the eras strip, quick start, credits (images,
   explosion photo, Anton OFL, icon) and the disclaimer.
5. The user uploads the social preview in GitHub Settings.
6. Check rendering on github.com in light and dark and at phone width.

**Open questions:** final asset folder (`.github/readme/` proposed); a short
Modernized GIF or a link to a user video. Settled: hero frame (the LA shot),
icon role (README now, executable and window in D32).

**Acceptance:** the user approves the images and README text; it renders
well on GitHub in light and dark and on a phone; every image is our capture
or public domain/open license and credited;
`scripts/ci/check_repo.py` passes.

**Concept 10 (2026-11-24).** User: the README had got ahead of
the concept (its frame rates used the old scale and it lacked the README's
badges at the top). Republished to the same
artifact (version 10): the README's three live badges (CI, recomp.board,
PlayPorted) and listing links; frame rates on the D23AG scale (AUTO one new
picture per refresh up to 240, the rate holds in play, D23AO) instead of
"120 primary target" and `--frame-rate 120`; quick start is plain `run.py`
(no F10 note, mouse capture is automatic) plus the optional LTO+PGO build;
GRAPHICS grades, LIGHTING ENHANCED/RELIT, first-person arms, controller,
quick kick and console in the comparison table; a LIGHTING ORIGINAL/RELIT
same-frame pair; full README credits. Captures retaken in the player build
(LTO+PGO) on the real display at 1920x1080 borderless (the user allowed the
monitor; offscreen SDL presents only 1024x576 and Polymorph's picture is not
in the internal `screenshot`), GRAPHICS ULTRA, from copies of the user's 12
savestates in a private card folder (`recomp/analysis/d31-readme/v10/`,
port 9371; the player's saves hashed before and after: unchanged). Exports in
`research/artwork/d31-concept10/img/` (about 2.1 MB). D32 icon proposal in the
same page: full portrait at 256/128/64, a head crop at 48/32/24/16
(`research/artwork/d32-icon/`). Artifact version 11 adds the review below.

**User review of concept 10 (2026-11-24), parked until D61.** The user asked
for notes on what to improve, set it aside and moved to the level atlas. The README stays as it is. For the
next pass:

- Hero banner, redo: the "RECOMPILED" lettering does not read as Duke; texture
  the type to resemble the original Duke Nukem logo and the Time to Kill logo
  (our own type, never the official logo). The capture is outdated: today's
  build lights that street (the lamp casts light, the atomic health glows);
  reshoot it in the current build.
- Badges: bring back platform (Linux) and disc (SLUS-00583) beside CI,
  recomp.board and PlayPorted; say on the README that Windows comes later.
- Screenshots: the concept 2-9 set was preferred; build on it. Restore the
  eras strip (Duke's four outfits). Drop the Wild West mine shot (Duke floats in
  mid-air). Show more first person, like the earlier gadgets and power-ups set.
- Every screenshot with the HUD boxes in a minimal style, without outlines.
  The manual has no such HUD option today, so this may need a setting first.
- Wording: ENHANCED is for older (legacy) hardware, not "for laptops";
  "graphics card", not "graphics chip"; mantling is our own work (never in
  EDuke32 or Duke 3D), listed apart from the EDuke32-style keys. Fixed in the
  artifact.
- Shoot it with the level atlas (D61): put Duke at any spot to frame shots
  instead of working from savestates.

**Concept 11 (2026-12-11): README rewritten, banner D chosen.** Reshoot in
the current build with the D61 `goto` and free look, from a frozen copy of
build-local under its own executable name, private settings and cards, port
9381, SDL offscreen on the real GPU (1024x576 presents; GRAPHICS ULTRA,
LIGHTING RELIT, HUD BORDERLESS). Lab scripts in
`recomp/analysis/d31-readme/v11/` (`lab.py`, `cam.py` steers the Free Look
offset to Duke's front, `portraits.py`, `tour.py`, `hero2.py`); masters,
lettering and page builder in `research/artwork/d31-v11/`.

- README: GitHub's standard light page, no dark styling. Banner, badges
  (CI, platform Linux, disc SLUS-00583, recomp.board, PlayPorted), a one-line
  pitch, "The story so far" (controls, first person, third-person camera, high
  frame rates, the Polymorph renderer, lighting, traversal with crouching, the
  Tab level map, our menus, the hidden levels and cut content, extras),
  pictures (RELIT lava pit in first person, first and third person pairs, the
  four outfits as headshots), the Vanilla/Modernized table, the Linux build
  with an optional LTO+PGO section (the first release ships it; suited to
  older hardware, same game and math), repository contents, credits and the
  disclaimer. Windows is named as later work.
- Banner: Duke fires toward the lens in the LA street at night (camera 2000,
  shoulder left, free look 0.2 rad off his front); the muzzle flash lights the
  pavement. Lettering in the level-title style (D43): TTK Big Italic, spacing
  -1, drop shadow, tall game pixels (5x7 for RECOMPILED, 2x3 for the rest);
  Gold (CLUT 225), Console steel for the name, Medium Italic in Stats beige
  for the tagline. Options A-C (Anton and Black Ops One chisel treatments)
  were reviewed in the concept artifact and set aside.
- Asset rule narrowed (user decision 2026-12-11): README images may show the
  game's own lettering and art as captured or composed images. The repository
  still never tracks extracted asset files (font sheets, glyph data, disc
  packs) or the official logo; the disclaimer and removal-on-request stay.
  `scripts/ci/check_repo.py` limits `.github/readme/` to .jpg/.png/.gif/.svg under
  400 KB.
- Committed images: `.github/readme/` (12 files, about 1.2 MB): `banner.jpg`
  1600x640, `social-preview.jpg` 1280x640 (to upload in the repository
  settings), `light-lava.jpg`, `fp-1/2.jpg`, `tp-1/2.jpg` (1024x576) and
  `duke-la/west/medieval/rome.jpg` (320x320), and `original-art.gif`
  (764x222, 48 frames at 60 ms): eight original ammo counters (Crossbow,
  Desert Eagle, Energy Weapon, Laser Gatling and Freezer animated; Shotgun,
  RPG, Dynamite) over eight original item icons, at 4x.

User accepted 2026-12-11. Done. Follow-ups outside the job: the social
preview is uploaded in the repository settings by hand; D32 keeps the icon.

### D32 - Game icon from the D31 in-engine portrait

**Done (user-accepted 2026-12-11). Opened 2026-10-20 at the user's request** (a separate job that uses
the in-engine icon to replace `psxrecomp.ico` and similar files). Depends on the locked D31 icon design
(`research/artwork/d31-photon/ttk-recomp-icon.psd`, `icon-ingame-*.png`).

**Today:** `recomp/assets/psxrecomp.ico` (6 sizes up to 256x256),
`psxrecomp.png` and `psxrecomp.svg` are the framework's default pad icon.
`recomp/CMakeLists.txt` passes `APP_ICON .../assets/psxrecomp.ico`;
`psxrecomp_add_game_runtime` (`recomp/psxrecomp/runtime/runtime.cmake`)
embeds it on Windows through an `.rc` and stages `psxrecomp.png` beside the
executable (`assets/psxrecomp.png`), which `psx_window_icon.cpp` loads for
`SDL_SetWindowIcon` on Linux, Windows and macOS. The recomp-ui launcher
reads the host's `window_icon_path` (`recomp-ui/src/recomp_launcher.h`).

**Work:**

1. From the 1024 master, export a multi-size `.ico` (16, 24, 32, 48, 64,
   128, 256; PNG-compressed 256) and a 256 or 512 PNG; consider a tighter
   head crop for 16-48 px so the face reads, per D31's note.
2. Replace `recomp/assets/psxrecomp.ico` and `psxrecomp.png` in our tree
   (keep the file names, or rename and update `APP_ICON`); the framework's
   own copy in the `recomp/psxrecomp` submodule stays untouched. Decide the
   `.svg` (drop it or replace it with a PNG-based fallback; a raster
   portrait has no honest SVG form).
3. Check Linux desktop integration if any (`.desktop`/AppImage icon) and the
   recomp-ui launcher window.
4. Build; confirm the window/taskbar icon on Linux, and the embedded PE icon
   on a Windows build when one is available.
5. Credit the icon (our capture and Photon composite, public-domain
   "KaBoom" photo) where D31 credits it.

**Acceptance:** the game window, taskbar and launcher show the new icon at
small and large sizes, the Windows executable embeds it, the icon files are
committed only as our own exports (no poster-derived art), and
`scripts/ci/check_repo.py` passes.

**Work log, 2026-12-11.**

- Exports: `research/artwork/d32-icon/build_icons.py` (local, beside the
  masters) builds the set from the D31 portrait. 128 and 256 px are the
  full portrait (`icon-ingame-1024.png`); 48 and 64 px are the
  head-and-shoulders crop of the 2026-11-24 proposal (`head-crop-460.png`,
  64 px by the user's choice after review); 16, 24 and 32 px use the
  tighter head crop (`head-crop-300.png`) so the face and sunglasses read in a
  taskbar or title bar, with a light unsharp mask below 64 px.
- `recomp/assets/psxrecomp.ico`: seven PNG-compressed entries (16, 24, 32,
  48, 64, 128, 256; 229 KB, was 370 KB). `recomp/assets/psxrecomp.png`:
  the 256 px portrait. File names kept, so `APP_ICON` in
  `recomp/CMakeLists.txt` and the framework's PNG staging are unchanged; the
  framework's own copy in the `recomp/psxrecomp` submodule is untouched.
- `recomp/assets/psxrecomp.svg` removed: nothing in the build or runtime reads
  it, and a raster portrait has no honest vector form.
- No `.desktop` file or AppImage exists in the tree yet; the Linux desktop
  entry comes with the Flatpak job (D24), which uses this icon.
- README: the icon sits beside the title (`.github/readme/icon.png`, the
  head-and-shoulders crop at 128 px drawn at 64), reviewed first as concept
  12 of the D31 README artifact; the credits name the icon: our capture
  composited with the public-domain "KaBoom" photo (U.S. Marine Corps).
- Evidence: the D31 lab's frozen executable, run on a private Xvfb display
  with the X11 video driver (private settings, cards and port 9381), sets
  `_NET_WM_ICON` on the game window to 256x256; the pixels read back with
  `xprop` match the new `psxrecomp.png` exactly (maximum difference 0), and
  differ from the old pad icon. The launcher window reads the same file
  (`psx_window_icon_path`, `main.cpp`). The new PNG is also in
  `recomp/build-local/assets/`, where the next build stages it anyway.

User accepted 2026-12-11. Done. The Windows executable's embedded icon is
checked with the first Windows build (D24). The window icon is the single 256 px image, so the desktop scales it
for small sizes; the head crops apply where the `.ico` is used (Windows).

### D32A - Game icon: Duke's head at every size

**Done (user-accepted 2026-12-21). Opened 2026-12-21 at the user's request.** The D32 window
icon (`recomp/assets/psxrecomp.png`, the one image SDL hands the window
manager as `_NET_WM_ICON`) was the 256 px full portrait, so a desktop panel
that scales it to 24-32 px showed a tiny figure. The user found the 16-64 px
head crops read well and asked for the head at every size.

**Work log, 2026-12-21.**

- `research/artwork/d32-icon/build_icons.py` (local): 128 and 256 px now use
  the head-and-shoulders crop (`head-crop-460.png`) that 48 and 64 px use;
  16-32 px keep the tight head crop. The 16-64 px entries are bit-identical
  to D32's. `psxrecomp.png` is the 256 px head crop; `psxrecomp.ico` holds the
  same seven sizes (219 KB).
- Framework (`runtime.cmake`, exported into the accepted patch, applies to the
  pinned checkout): the icon PNG was staged beside the executable by a
  `POST_BUILD` step, so an icon-only change never reached `build-local`
  until the next relink. It is now a file dependency (single-config
  generators with the executable in the binary directory; others keep the
  `POST_BUILD` copy), and touching the PNG restages it.
- Evidence: `build-local` on a private Xvfb display (X11 driver, private
  settings and cards, port 9387): the game window's `_NET_WM_ICON` is 256x256
  and matches the new `psxrecomp.png` exactly (maximum difference 0; 253 against
  the old portrait).
- Remaining: the user's panel bar on the real desktop. A `.desktop` entry
  still comes with D24 (Flatpak), which should install the PNG set into
  `hicolor` so each size is picked as drawn.

User accepted 2026-12-21. Done. The optimized builds (`build-lto`,
`build-pgo`) restage the new icon on their next build; the Windows executable
embeds the new `.ico` with the next Windows build (D24).

### D33 - Review: Modernized by default, Vanilla behind a flag

**Done (user-accepted 2026-10-20).** Opened 2026-10-20 at the user's request
(Modernized as the default profile, `--vanilla` as the special flag; no action
at the time); selected the
same day. Decided (user): plain launch always Modernized; `--vanilla` one
launch, not saved; `--mode` removed; in-game PROFILE row removed; a saved
Vanilla moves to Modernized once with a notice. Implemented and verified, see
[note 158](documentation/158-d33-default-profile.md); executable
`fa415f5e183167b3b8a64b54959a9d3333f247a823527c7451553e2445d3dff2`.

**Found when opening (read only, not yet verified by a run):**

- `recomp/tools/local/player_profiles.py` `defaults()` already sets
  `active: modernized`, so a new settings file starts Modernized; an
  unreadable file restores Modernized defaults. The version 0 migration
  falls back to `vanilla` when the old file has no mode.
- `run.py --mode vanilla|modernized` selects **and remembers** the profile,
  so one `--mode vanilla` launch keeps later plain launches in Vanilla. There
  is no `--vanilla` / `--modernized` flag.
- Wording still frames Modernized as optional: `AGENTS.md` ("Vanilla stays
  available. Modernized is an optional profile."), the
  `continue-duke-recomp` skills (Claude Code and Codex), `GAME_MANUAL.md`
  (`--mode` examples, line ~380), `README.md` and `documentation/` notes.

**Review questions:**

1. Should a plain launch always mean Modernized, or the remembered profile
   (today's behavior)? Should `--vanilla` be one-shot (not saved) or
   saved like `--mode`?
2. Keep `--mode` as an alias, deprecate it, or remove it; does a matching
   `--modernized` exist for symmetry?
3. The `--settings` menu and the in-game/recomp-ui launcher: which profile
   they open on and how Vanilla is picked there.
4. Existing players whose saved `active` is `vanilla`: leave it, or move
   them to Modernized once with a notice.
5. Version 0 migration default (`vanilla` today).
6. Tests and diagnostics that assume `--mode` (`tests/local`, analysis
   scripts, the debug ports, `DNTTK_*` env passing) and CI.
7. Docs and rules: AGENTS.md and the skills' "Modernized is optional"
   wording needs the user's approval to change; Vanilla must still be fully
   available and untouched in behavior.

**Acceptance:** the user approves the decided behavior; launcher, profiles,
tests and docs agree with it; Vanilla remains reachable and unchanged in
play; `scripts/ci/check_repo.py` and the launcher tests pass.

### D34 - Multiplayer investigation: modern split-screen, online play and self-hosting

**Done (research accepted 2026-10-20).** Follow-ups D34A-D34G
stay proposed in note 167 for a later session. Opened 2026-10-20 at the
user's request. Research and planning only: no gameplay, engine, framework or
build change. Research note:
[note 167](documentation/167-d34-multiplayer-research.md). Shareable page:
[TTK Multiplayer Research (D34)](https://claude.ai/code/artifact/07cd1540-1c0c-43ef-8d1b-d4b5428ba81f).

**Problem (user playtest 2026-10-20, first time in two-player):** TWO
PLAYER, MESA, Red Duke and Blue Duke, START: the loading spinner stops while
music plays; Enter opens a pause/options screen; the split screen flickers on
the left and right; after RESUME the controls are the original legacy scheme
and the frame rate is about 30-60 instead of 120. Leaving goes through the
original results screen and back out through the two-player setup pages. The
whole flow is disconnected from the modern experience.

**Vision:** keep the original local two-player game, modernized (controllers,
independent movement / camera / aim per player, our renderer, smooth
pacing), and build towards online play where each player has a full-screen
view on their own machine, with self-hosted matches (LAN, direct IP, a
self-hostable server), no central service or accounts. More than two players
only if the engine allows it.

**Scope:**

1. How the original two-player mode works (simulation, players, input,
   cameras, viewports, rendering, arenas, characters, rules) and why it
   bypasses the modern input, rendering and frame rate.
2. Modern local split-screen options.
3. Online feasibility: architecture, replication or synchronization,
   prediction, latency, combat, match lifecycle, timing changes, player
   count.
4. Hosting, connectivity, security and trust model.
5. Technology comparison (including the framework's own netplay libraries).
6. A phased roadmap and the smallest proof of concept.

**Deliverables:** this job entry and note 167 (sections 0-12), with
verified findings, hypotheses and recommendations kept apart and source
references.

**Key findings (see the note for evidence):**

- One shared simulation with two players (`0x800d7198`, stride `0x8a4`) and
  two cameras (`0x800d6eb0`, stride `0xb0`). The composition `0x80026164`
  draws one player's view per game frame and alternates (`0x800d2654`).
  Verified from the executable.
- Our build has `MAX_PLAYERS 1` (no pad on port 2). Modern controls are bound
  to player 1. The arenas (levels 15-20) are outside the control identity
  guard. D17 replay captures gameplay only for one player
  (`frame_replay.cpp:867`). Together these explain the legacy controls and
  the frame rate. The frozen spinner and the flicker are probably the same
  family (hypotheses to prove in Phase A).
- psxrecomp already ships MIT-licensed input-sync netplay (`recomp-net`,
  `retcomm-rbengine`: delay-sync, rollback, LAN, direct IP, ICE, digests). It
  is disabled in our build and has no encryption.
- Recommendation: deterministic input-synchronized play of the game's own
  two-player mode, with per-peer presentation through D17 replay (own view
  full screen). Modern controls become a synced per-tick intent record. Use a
  self-hostable input relay and authenticated encryption for internet
  matches. More than two players is not feasible on this route without major
  engine work.
- Proposed follow-ups D34A-D34G (not yet on the board): discovery runs, two
  input seats, modern split-screen, determinism and LAN prototype, online
  gameplay, hosting and security, expansion study.

**Acceptance:** the user reviews note 167 and either accepts it or asks for
changes. Then the user chooses which follow-up jobs to open. No
implementation starts under D34.

**Decided (user, 2026-10-20):** online and LAN play are full screen, each
player's own view on their own machine, never split screen. Split screen is
for local play only.

### D34B - Classic split-screen with two controllers

**Closed for now (user request 2026-10-27; physical-controller acceptance deferred to D09).** Opened 2026-10-20 at the user's request: make split-screen
multiplayer work the old-school way with two controllers, nothing fancier yet.
The local, no-frills first step of
[note 167](documentation/167-d34-multiplayer-research.md) phase B1. Modern
split-screen (per-player modern controls, high refresh per viewport) stays
in the proposed D34C; online and LAN play (full screen per player) stay in
D34D onwards.

**Problem (user playtest 2026-10-20, causes in note 167 section 2):**
player 2 has no input (`MAX_PLAYERS 1`: no pad on port 2); the loading
spinner appears to freeze while the arena already runs; Enter opens a pause
screen; the split screen flickers left and right; the frame rate is about
30-60; exit walks back through the setup pages.

**Scope:**

1. Two input seats: build with `MAX_PLAYERS 2`; each SDL controller drives
   its own PS1 port with the original controls. Keyboard and mouse may be
   player 1 with one controller as player 2, or two controllers; decide the
   routing and document it.
2. CHOOSE CHARACTER read from each player's own pad, as the original does
   (replacing D19J's one-keyboard workaround in two-player only).
3. In a two-player match the modern layer steps aside cleanly: original
   controls for both players, original presentation (no stale replay or
   loading image), widescreen off or a correct 4:3 picture, no flicker
   caused by our presentation.
4. Start, pause (either player), results screen and exit return cleanly to
   our menus.
5. Check first whether `MAX_PLAYERS 2` changes the savestate format; if it
   would reject existing savestates, stop and ask the user before going on.

**Out of scope:** per-player modern controls, high refresh in two-player,
gamepad modern controls (D09), online or LAN play.

**Acceptance:** two controllers play a full two-player match (character
choice, arena, kills, respawn, time or kill limit, results, exit) with no
frozen loading image and no flicker from our presentation. Single-player
Modernized and Vanilla unchanged (regression checks as for other jobs);
existing savestates still load, or the user approved the change. The user
playtests on the real display.

**Work log (2026-10-27, Needs playtest).** Two independent SDL pad seats and
character choices, native 4:3 split presentation, single-player replay/capture
isolation, and results Quit to main menu implemented. Old one-seat SIO snapshots
load without migration; missing P2 starts neutral. Build, SIO compatibility,
input, controls and aim tests pass. Private virtual SDL routes cover both split
orientations, movement isolation, kill/respawn, pause from either pad, save/load
and a natural five-minute match. Campaign Modernized/Vanilla smoke checks pass.
Physical controllers and real-display acceptance remain; no pre-change visual
A/B or broad arena coverage claimed. See [note 288](documentation/288-d34b-classic-split-screen.md).
No commit/push or acceptance closeout performed.

**Work log (2026-10-27, Closed for now at user request).** User reports stuck
Red Duke / Blue Duke selection and explicitly requests no code changes and
closeout. Retain the existing implementation; carry physical-controller
selection, full-match and real-display acceptance into D09. Cause undiagnosed;
no claim of full acceptance. Existing authored implementation/tests and docs
are authorized for commit/push as MusicMonsterMod. No next job started.

### D34C - Modern local split-screen controls and presentation

**Status: Closed for now (2026-10-28).** Current original-style two-player
baseline and ownership foundation accepted; modern gameplay/presentation below
remain deferred, not Done. See [note 291](documentation/291-d34c-local-multiplayer-foundation.md).
Dependencies:
D09 and D09A (Done), retained D34B implementation. This opens the existing D34C
proposal from [note 167](documentation/167-d34-multiplayer-research.md), using
accepted D09A as the input-seat foundation. User confirms the current mode works
but is fundamental; the next step is modernization, not another seat-routing job.

**Scope and implementation order:**

1. Audit current single-player ownership in input/actions, movement, cameras,
   weapon aiming, traversal, HUD and replay. Reverify arena identity and active
   player/camera addresses against the owned executable and runtime. Old research
   assumptions are a starting point, not proof that current hooks cover arenas.
2. Give each player independent movement, camera and weapon-aim state. Keyboard/
   mouse P1 uses camera-relative movement and mouse look; gamepad P2 uses left
   stick movement and right stick look/aim. Support two gamepads with the same
   per-player independence. Start with third person, including camera collision
   and recenter; do not call keyboard remapping alone modern controls. Scope
   first-person presentation separately after the third-person foundation works.
3. Extend applicable Modernized actions to both actors without sharing toggles,
   weapon selection, aim targets, camera settings or traversal leases. Keep
   original match scoring, arena rules, spawning, damage and time/kill limits.
   Retain an explicit classic local mode and unchanged Vanilla/single-player play.
4. Modernize presentation per viewport: independent camera/render history,
   correctly owned HUD/reticle and aspect handling, clean loading/pause/results
   transitions, and both horizontal and vertical layouts. Target 120 Hz player
   presentation using measured frame budgets; report simulation cadence and each
   viewport's actual updates separately. A 60 Hz fallback must be explicit and
   measured, not presented as 120 Hz acceptance.
5. Preserve clear seat assignment/confirmation, device-loss handling, mouse
   capture/focus behavior, save/load, rematch and exit. Existing textual device
   labels can support this job; full live prompt-icon switching stays in D19F1
   and is not a prerequisite for the control implementation.

**Acceptance:** both players simultaneously move, look and fire independently;
one player's camera/actions never steer the other. Verify keyboard/mouse plus
physical gamepad and two physical gamepads, including disconnect/reconnect and
focus changes. Play complete matches through kills, death/respawn, results,
rematch and exit; test private save/load and both split orientations. Cover all
six original arenas for hook eligibility and basic play, with representative
collision/traversal/aim routes. Capture full-display evidence and measure both
viewports at 60/120 presentation, including busy combat, with no frozen loading
image or presentation-induced flicker. Regress accepted campaign controls,
classic split-screen and Vanilla. Record unsupported cases and performance
limits explicitly; require user acceptance before Done.

**Out of scope:** online/LAN play, servers, more than two players, new arenas,
new match rules and a first-person body/weapon art overhaul. Those remain separate
jobs. No gameplay edits, build or game launch authorized merely by opening this
entry; implement only after the user selects D34C.

### D34D - Two-player plays as Modernized

**Status: V2 (post-release; user request 2026-12-12; not now).** Dependencies: D34C, D22N.


A two-player game today plays as Vanilla: the original controls, camera and
presentation, even in a Modernized session (D34B). D34C laid the
foundation for modern split-screen and deferred the rest. Make two-player
play like the Modernized game: independent movement, camera and aiming for
each player, the Modernized views and presentation in each viewport, and
the Modernized fixes that apply. Plan it with D22N's multiplayer direction.

### D58 - Split the job board into category files

**Status: Done (user-accepted 2026-11-10).** Dependencies: none.

`MODERNIZATION_JOBS.md` reached the 2 MiB per-file limit of
`scripts/ci/check_repo.py` (a guard against binaries such as disc dumps).
About 730 KB is the dated session log, about 1.2 MB job descriptions and work
logs (D08 alone about 430 KB), about 70 KB the job table. User: split it per
category. Scope:

- `MODERNIZATION_JOBS.md` keeps the vision, the full job table (every ID and
  status, each row linking to its category file) and the working rules.
- `jobs/<category>.md` holds the job descriptions and their work logs,
  moved verbatim. Proposed categories (confirm with the user first):
  controls (D03-D10, D27, D28), first-person (D11, D12, D35, D36, D47, D48),
  weapons and combat (D39, D44, D49-D51), graphics (D13-D17, D40, D46, D52,
  D53), lighting (D41 and children, D54-D57), menus and UI (D19-D21, D26,
  D29, D42, D43), campaign and performance (D18, D22, D23, D37, D45), release
  and project (D01, D02, D24, D25, D30-D34). Consider D08 traversal on its own.
- The dated session log goes to `jobs/log-YYYY-MM.md` per month; fold in
  `documentation/jobs-history-2026-09.md` and `jobs-history-2026-10-01.md`.
- Update the `continue-duke-recomp` skill (Claude and Codex copies),
  AGENTS.md and README pointers. Links from `documentation/` notes to the
  board stay valid.
- A check script: every table ID has exactly one description, no text lost
  (content compared before and after), every file under the limit.

Acceptance: the board and the category files read as before, the skill lists
jobs from the table, `check_repo.py` passes, user review.

#### 2026-11-10 - Split done (Needs review)

Categories confirmed by the user: the ticket's list with D08 split into
`traversal` (D08 without D08A) and `items` (D08A and its children), D14 in
first person, D38 in weapons, D50 in performance. The user also chose to move
the 2026-09-25 to 09-27 work log out of the working rules into the September
log, and to keep undated intake sections with their category file.

- `MODERNIZATION_JOBS.md` (116 KB, was 2.09 MB) keeps the title, a list of
  the category and log files, the vision, the job table and the working rules
  with the work log format. Every table ID links to its category file, at the
  anchor of its description where one exists (509 of 547).
- `jobs/<category>.md`: 10 files, 31-309 KB. Each holds its intake sections
  (`## Background` or the original `##` intake headings) and then `## Jobs`,
  one block per job in ID order (D17, D17A ... D17Z, D17AA ...). A job with
  several blocks keeps its description first, then the others in board order
  (`D08G9 update`, `D08K9 follow-up`). Blocks are verbatim; the `## D17AA`
  description became `### D17AA`.
- `jobs/log-2026-09.md`, `log-2026-10.md`, `log-2026-11.md` (154, 507 and
  249 KB): every dated `##` entry from the top and bottom of the board plus
  both history files (now deleted), newest first. Job descriptions that sat
  inside dated intake entries moved to their category file; the rest of each
  entry stayed in the log. Work-log subheadings such as `### D07C
  implementation - 2026-09-27` stayed in the log.
- Dropped: the empty headings `Foundation and controls`, `Graphics and
  playback`, `Player features and release work`, three intake headings with
  no text left after their jobs moved, and the two "session log moved" stubs.
- 21 jobs had a description but no table row (D38, D35I1, D36H4-H7, D36J1-J5,
  D36K1, D14D, D19V, D19W, D09B, D17AB-AD, D08A31, PRIV01). They now have rows
  with the status and dependencies from their description. D19W (separate
  keyboard and gamepad bindings pages) is Todo and was missing from job
  listings because of this.
- 38 table rows have no description of their own (for example D17AM1-AM4,
  D39A-G, D44A-C): their work is described under the parent job or only in
  the session log. They link to the category file without an anchor.
- 17 anchor links in `documentation/` notes pointed into the old board; they
  now point to the category files. Plain links to `MODERNIZATION_JOBS.md`
  stay valid.
- New `scripts/ci/check_jobs.py`: unique table IDs, every row linked to the
  file of its category and to an existing anchor, every description with a
  row and in exactly one file (the right one), only dated entries in the logs,
  every file under 2 MiB. `--against REV` compares with the single-file board
  and history files at REV: every non-blank old line must still be present,
  apart from a fixed list of dropped headings and stubs.
- Updated the `continue-duke-recomp` skill (Claude and Codex copies; the
  Codex copy is local, outside the repo), AGENTS.md, README.md and the board's
  working rules: descriptions and work logs go to the category file, new
  dated entries to the top of the month's log file, and a new job family
  needs a category in `check_jobs.py`.

Evidence: `check_jobs.py --against HEAD` (HEAD 4019fce) reports two lines
only, both edited on purpose: the D58 status line and the board's intro
sentence that pointed to "the job's work log below". Of 639 added non-blank lines, 547
are the linked table rows, the rest the file headers and this status.
`check_repo.py` passes.

### D59 - Native test suite links and passes again

**Status: Done (user-accepted 2026-11-19).** Dependencies: none.

User request: restore `ttk-controls-test` and `ttk-near-test` linking
(`g_psx_rw_lean_suspend`, `gpu_vram_peek`). The two native tests had stopped
linking as gameplay and runtime code grew new external symbols that the test
stubs did not provide (noted as pre-existing in the D08J6G and D14G1 logs).
Scope: make every native `ttk-*-test` target build again and run the ones
that can run locally; where a test fails because a later accepted job changed
the behavior on purpose, update the expectation to the accepted behavior, never
the code to the old test. No gameplay, renderer or framework changes.

Acceptance: `ttk-controls-test` and `ttk-near-test` link and pass; the other
native targets build; failures that remain are listed with their cause.

#### 2026-11-19 - Linking restored, whole native suite passing (Needs review)

Missing symbols (no framework edits; test-side stubs that model the runtime):

- Both tests: `g_psx_rw_lean_suspend`, `psx_mod_write_words` and
  `psx_mod_read_words` (D23AK words API, `memory.c`). The stubs follow the
  runtime with `PSX_RW_LEAN` off, the default: writes go word by word and
  return 0, reads return 0 so callers fall back to single-word reads.
- `ttk-near-test`: `ttk::live_frame_redraw_only()` (false, a live frame).
- `ttk-controls-test`: `psx_host_physical_cores` (4), and no-op
  `ttk::input_test_no_water`, `mission_keycard_colours`,
  `mission_jewel_colours`, `replay_load_bake`. `gpu_vram_peek` already had a
  stub from D08J6G.

`ttk-controls-test` then linked but stopped at three expectations that
predate accepted jobs (the D08J6G log described it as an overlay identity
failure; with the original fixture it was the D14 HUD assert):

- D20J: while the status bar draws, the air box (layout pair 6) moves into the
  right column at the jetpack's x and `0x8001fc44` restores it. The D14 HUD
  checks now expect that move (4:3 and 16:9) and still require every other
  pair unchanged and the full layout restored.
- D14G1: swimming has its own leg rule. The D36J5 shared leg admission now
  reads the live action: underwater (mode 5) legs must be hidden at the eye,
  surface (mode 4) legs may be shown or hidden (pose-dependent thigh
  clearance), each with its own invariants; other actions are unchanged.
  Underwater thrust follows the view's target pitch (host pitch from the
  debug JSON, original +-900 clamp), not the caller's stack pitch.
- D23W: a walk switched to the run gait (76/78) by the step probe jumps with
  the standing preparation 96. The 76/78 cases now run with Shift held
  (original running selection kept) and a new D23W case checks the walk.

Other native targets found broken and fixed in the same pass:
`ttk-aim-test` (no `psx_mod_replay_active` stub), `ttk-xa-test` (`cdrom.c`
now registers its trace buffers through `psx_obs_register`, stubbed), and
`ttk-live-env-test` (`live_env.cpp` owns the SDL3 draw clock since D23N1; the
target now defines `PSX_SDL3` and links SDL3 like its siblings).

Evidence (desktop, build-local, run commands in
[10-tooling](../documentation/10-tooling.md#running-the-whole-native-suite)):
all 15 native targets build. PASS: `ttk-controls-test` (exit 0, 154 groups,
original LEVEL00 fixture `analysis/pc-input/d08-camera-final/`),
`ttk-near-test`, `ttk-input-test`, `ttk-flash-test`, `ttk-aim-test`,
`ttk-sky-test`, `ttk-gas-test`, `ttk-music-test`, `ttk-loading-test`,
`ttk-xa-test`, `ttk-live-env-test`, `ttk-audio-test`, `ttk-font-test`,
`ttk-inventory-test`. Not run: `ttk-scene-test` (needs a captured exit RAM).
The `d08p-turret` LEVEL00 fixture is Modernized-patched and fails the first
Vanilla check by design; use an original one. No game executable change, so
no playtest is needed.

### D59A - Native controls test runs to the end again

**Status: Done (user-accepted 2026-11-27; user
request 2026-11-27 to add the check, found in D08A54). Dependencies: D59.**

`ttk-controls-test` (not built in CI; run as in D59 with the owned EXE, the
level-0 guard fixture and the extracted overlays) did not link after D08A51:
`hhg_look.inc` calls `gpu_write_gp0`. D08A54 added a no-op stub, and the test
now links but aborts at `modern_controls_native.cpp:2190`
(`Assertion '!ttk::movement_ready()' failed`), the same with the D08A54 order
reverted, so a later accepted job changed what that case expects (or the test
state no longer models it). Everything after it, including the weapon-group
cases (D08A54's new slot-6 order), does not run. Scope as D59: find which
accepted change moved the behavior and update the expectation to the
accepted behavior, never the code to the old test; then run the remaining
cases and fix or list what fails. Consider also building the native targets in
CI where they can run without retail data.

**Acceptance:** `ttk-controls-test` runs to the end and passes, including the
D08A54 slot-6 cases; other native targets build; any remaining failures listed
with their cause.

#### 2026-11-27 - Controls test passes to the end; whole native suite green (Needs review)

Test-only changes (no gameplay, renderer or framework edits; no game
executable change, so no playtest):

- Line 2190 (D22B all-levels group, runs only with the overlay directory as
  the fourth argument): the test expected the hidden level indices 4, 13, 14
  and 30 to be refused. D61 (accepted 2026-11-25) deliberately authenticates
  them (and BASEOVR, index 31) in `control_guards.inc` so level force and goto
  keep the modern controls there. The group now requires them accepted, a
  flipped last body word to refuse each, and tags outside the table (0x1d,
  0x20, 0) to fail closed.
- Line 2965 (D08A29 two-handed running loop, the first stop without the
  overlay arguments): the weapon before the Pump Shotgun (10) is Dynamite (14)
  under D08A54's slot-6 order Pipe Bomb, Holy Hand Grenade, Dynamite; the row
  still had the old order's grenade (13).
- `ttk-sky-test`, `ttk-gas-test`, `ttk-loading-test` crashed (SIGSEGV) at
  start-up since D23AH: `TTK_REGISTER` runs the hook registration from a
  global constructor before the test's file-scope `std::map` stub exists
  (static initialization order). Their hook tables are now function-local
  statics built on first use. The hooks under test are unchanged.

Evidence (desktop, build-local): `ttk-controls-test` exit 0 with all four
arguments (167 PASS groups, including the D08A54 slot-6 cases and D22B with the
hidden levels), and exit 0 with two and three arguments. All 15 native targets
build and pass: controls, near, input, flash, aim, sky, gas, music, loading,
xa, live-env, audio, font, inventory, and `ttk-scene-test` against the local
`psx_cps_exit_ram.bin` capture (50-node release case). Commands in
[10-tooling](../documentation/10-tooling.md#running-the-whole-native-suite),
now with the overlay arguments and the scene capture, plus a note on stub
tables and `TTK_REGISTER`.

Not done: CI still does not build the native targets. They live in the game's
`CMakeLists.txt`, which needs the generated recompilation code and SDL3, and
most need the owned EXE or extracted overlays; a CI build of the data-free
ones (input, flash, near, live-env, audio, xa) would need a standalone test
CMake project. Proposed as a follow-up job, not started.

### D59B - Native test suite links and passes again (third round)

**Status: Done (2026-12-16, closed with D36N1; filed the same day, found in D36N1). Dependencies: D59A.**

The native test programs are not built in CI and have drifted again since
D59A (also noted in the 2026-12-15 session log). Found in D36N1:

- `ttk-controls-test` did not link: no stubs for D18E's `costume_copy` /
  `costume_copy_end`, D20L's vista functions (`vista_set`, `vista_get`,
  `vista_active`, `vista_picture_quiet`, `vista_picture_quiet_replay`,
  `vista_hold`) and `psx_get_cycle_count`; and it aborted at the D63A1 ammo
  HUD box draw (`0x8008b678`) in the stubbed dispatcher. D36N1 added those
  stubs, and the run now reaches 76 groups (D36N included) and stops in the
  D63 switch group (`phase("hidden") && Sv("pose",4)>400`), the same on the
  HEAD sources without D36N1.
- `ttk-near-test` does not link; the 2026-12-15 log also lists `ttk-aim-test`,
  `ttk-input-test` and `ttk-console-syntax-test` (stale console expectations).

Scope as D59 and D59A: find which accepted change moved each expectation and
update the test to the accepted behavior, never the code to the old test; add
stubs that model the runtime's defaults; then consider building the native
targets in CI where they can run without retail data.

**Acceptance:** every runnable native test links and passes to the end; any
remaining failure listed with its cause.

#### 2026-12-16 - The whole native suite passes; four tests in CI (Done)

Test and build changes only; no gameplay change except four console help
texts shortened to fit one console row.

- **Link stubs** (models of the runtime's defaults): `ttk-controls-test`
  (D18E `costume_copy`, D20L vista functions, `psx_get_cycle_count`, the D63A1
  ammo HUD box draw `0x8008b678` in the dispatcher), `ttk-input-test`
  (`psx_mod_read_byte`, `level_end_vista_on`, `death_list_live`),
  `ttk-near-test` (`costume_copy`), `ttk-aim-test` (`vista_active`),
  `ttk-inventory-test` (`vista_mode_quiet`).
- **Expectations brought up to accepted jobs** (the code kept, the test
  moved): D36U, hidden after a drop the hand shows the rise's start pose
  (y 400, not 430), and on the Shotgun clip 21 holds the support hand on the
  fore-end (only the right chain compares with the plain swing); D63C, a swap
  early in the drop waits hidden a beat before the RPG rises; D35I6/I7, the
  unarmed arms lower 120 units plus the shoulder clearance (two groups);
  D36T, the ground legs set back 48 units or more, to 192, by the hips'
  clearance; D08Z13, a blocked standing jump under a 383-unit top becomes the
  walking jump 98, held off the face (no horizontal speed) until the feet
  clear, then released; D26P, `dnmonsters` takes hostile-flagged types of a
  class other than 8 (the synthetic types gained the flag); D20L, `goto`
  completes `end`, `list` and `open`.
- **Help rows:** the console test keeps every help row under 96 characters;
  `level`, `sfx`, `pad` and `dnscotty` were over and are shortened.
- **CI:** `recomp/tests/native/portable_tests.cmake` defines the tests that
  need no SDL3, generated code or retail data (flash, automap, console syntax,
  XA) once, for the main build and a standalone project
  (`recomp/tests/native/CMakeLists.txt`); CI builds it and runs `ctest`. The
  others need SDL3 (fetched from source by the main build), the disc or
  extracted data, and stay local ([10-tooling](../documentation/10-tooling.md),
  Running the whole native suite).
- **Result:** all 17 native tests pass locally, `ttk-controls-test` 181
  groups to the end and `ttk-scene-test` on the captured exit RAM; the
  standalone project 4 of 4.

### PRIV01 - Remove local usernames from repository content

**Status: Done (user-accepted; closeout, commit and push authorized 2026-10-27).**
Scope: scrub personal home paths from all tracked content, including reports
and embedded asset metadata; update Codex, Claude and Cursor guidance; enforce
portable paths in repository hygiene checks. Acceptance: no local username
matches in tracked working-tree bytes, valid reports/assets, and a passing
privacy guard. User chose to retain existing Git history after reviewing the
limited privacy risk of a local username; no history rewrite is requested.


**Latest closeout (2026-10-26): D36H2 is Done. User accepted both Buffalo grip fixes and explicitly authorized lock-in/closeout. [Note 277](documentation/277-d36h2-buffalo-grip.md). No next job started.**

**Latest closeout (2026-10-26): D07G is Done. User accepted crosshair readability and authorized lock-in/closeout. [Note 276](documentation/276-d07g-crosshair-scaling.md). No next job started.**

**Latest closeout (2026-10-26): D35J5 is Done. User accepted frozen first-person blue vision and explicitly authorized lock-in/closeout. [Note 275](documentation/275-d35j5-frozen-first-person.md) retains verification limits. No next job started.**

### R01 - DisruptorRecomp architecture and modernization reference research

Research-only job selected 2026-10-04. Inspect a pinned, read-only upstream
checkout under ignored `research/`; compare geometry precision, gap handling,
perspective textures, sky, interpolation, input latency, CPU scheduling,
widescreen and supporting systems with current TTK. No source import, gameplay
edit, build, launch or replacement of accepted D17/D17B/D17O work.

Acceptance: record acquisition/revisions and ignore verification; produce a
source/function-cited architecture review with applicability classifications,
backlog mapping, licensing/provenance and ranked bounded experiments; recommend
whether to retain the checkout and identify the top three experiments.

Work log (2026-10-04, In progress): verified `/research/` ignore rule before
cloning; existing psxrecomp working-tree modifications are preserved.

Work log (2026-10-04, Done): completed the [source-cited comparative review](documentation/93-disruptor-reference-research.md)
at Disruptor revision `408f214d3109dbc6cbdded7edd128cbf8de6466a` and framework
`193a60b805e1eaa853129d6ccf63022440d4b143`. Retained the clean reference under
ignored `research/DisruptorRecomp`; verified real-file/nested ignore behavior
and no tracked research files. Findings distinguish image blending from TTK
worker redraws, gap-covering rims from culling/depth repairs, panorama sky from
TTK sky meshes, and guest overclock from host execution cost. Top experiments:
primitive/provenance census, optional D15 geometry/texture precision, then
bounded timing-overhead attribution. Recorded license text discrepancy before
any future source adaptation. No code import, build, launch, gameplay/renderer
change, media/save/card/preferences write or new implementation job. Existing
framework modifications preserved. Research acceptance met by static review;
upstream performance claims were not independently benchmarked.

User direction (2026-10-04): retain Disruptor as research only. Learn techniques
and write purpose-built TTK implementations; no 1:1 copying or mechanical
translation of third-party source. This direction does not start an experiment.

### D61 - Level atlas and teleport entry point for agents

**Status: Done (2026-11-25, user accepted). Dependencies: D26E, D08A43 (Done).**
User, 2026-11-21, after the D53D savestates loaded at the right place but
without weapons: a helper that lets an agent see every part of every
level and teleport right to it, owned by the project and needing no human
interaction, with possibilities the user expected but could not yet name.
Starting points: the developer
`warp` (D08A43) keeps the given height (in D53D it put Duke inside LEVEL09's
platform); `level N` loads leave the D53D states without weapons; the room
table, prop lists and floor probes already read by the labs. Scope to be
agreed with the user before any code.

**Scope agreed 2026-11-24** (plan page: a private artifact on the user's
account). User: the most exciting part is discovering forgotten or cut
content, the user's top interest; the obvious effect is that an agent can go
anywhere and inspect any part of the game live. Stages:

1. Atlas survey: an offscreen run loads each selectable level and saves,
   from live RAM, every room's box, floors, portals, objects, locks, enemy
   spawners and lights as `research/atlas/levelNN.json` plus a top-down SVG
   (local: derived from retail data); the generator is tracked as
   `recomp/tools/local/atlas.py`. Safe standing points per room from the floor
   probe. Cut-content flags: rooms no portal path reaches, objects outside
   every room, items without locks and locks without items, spawners nothing
   triggers, object types placed nowhere, names never shown.
2. `goto <level> room|object|landmark [quiet]`: floor-snapped, headroom
   checked, cell and facing set; Modernized only, Vanilla unchanged. Arrival
   in a new level is a normal pistol start (user Q1: a normal
   pistol start); within the current level Duke keeps his inventory; D60
   used-items rule kept. The weaponless `level N` arrival is traced and fixed
   at the source. `quiet` (Q3, agent's recommendation accepted) makes enemies
   ignore Duke for a few seconds; otherwise the level is left as it is.
3. Named landmarks: a tracked coordinates-and-names file
   (`recomp/assets/atlas/landmarks.txt`).
4. Room tour and contact sheets: proof on GOLD AND GUNS only (Q2, agent's
   recommendation accepted); the other levels filed later as D61A.

No free camera (Q4: declined). Cut-content leads on file: level indices 4 and 13
(`XXX`), 14 (animation test), 15-20 (two-player arenas) and 30-31 (note 101;
note 185 calls index 4 "the Reaper", to be settled); the GOLD AND GUNS
skeleton key with no item or lock (note 517). Each find is checked on the
original game (DuckStation portable copy), labeled by evidence and searched
online before it is called undocumented.


Work log, 2026-11-25 (built; [note 559](../documentation/559-d61-level-atlas.md)):

- `goto` (`recomp/src/ttk/goto.inc`; `level_travel`/`level_current` in
  `level_select.cpp`; `atlas_segment_query` in `weapon_aim.cpp`): room, object,
  point, landmark, `here`, `rooms`, `face`, `quiet`. Floors from the game's
  segment query: the lowest surface with 0x500 headroom, stepping through
  solid above a room's real ceiling. Solid props lift the floor. Facing is the
  longest clear view. Another level is entered with level select's travel.
  Modernized only; developer `level force N` for the skipped indices.
- Landmarks `recomp/assets/atlas/landmarks.txt`: 10 checked in game. Walking
  after arrival was checked at the LEVEL09 platform, the LEVEL05 monitors and
  the lava walkway.
- `recomp/tools/local/atlas.py` + `level_atlas.py`: capture, build, survey,
  tour, shot, models. It boots offscreen on empty cards and hashes the
  player's files around every run.
- Evidence:
  - All 21 levels and 11 hidden indices captured and built.
  - GOLD AND GUNS tour: 69/72 rooms in 327 s. Hidden tours: 45/48, 48/49,
    5/5 and 16/16.
  - Pistol start: 200 ammo and health 100 from a new game, after a savestate
    load, and through `level 5`. The D53D weaponless arrival did not
    reproduce, and a warning is logged if it ever does.
  - Props: level 0 types 6 and 166 lift the floor 149 and 468.
  - The `quiet` timer measured at 1730 about 2 s after arrival.
- Tests: `recomp/tests/local/test_level_atlas.py` (6 tests). Manual: "Go
  anywhere (testing, Modernized)".
- Cut content (note 559):
  - Every hidden index loads.
  - True Grit (4) and Modern 4 (13) have full room atlases. Their unique
    types: 18 object types in True Grit, 3 creature types in Modern 4.
  - The levels themselves are known online (Duke4.net prototype-differences
    thread), so the room atlas, the type lists and the per-level
    unused-model photographs are what is new.
  - GOLD AND GUNS loads a large mounted gun (540/541) and the Skeleton Key
    model without placing them. Nothing is checked on the original yet.
- Limits:
  - Hazard floors (lava) are not avoided, and a goto inside a secret area
    counts it as found.
  - `quiet` does not stop an enemy already at Duke, so tours run in god mode.
  - Not checked in the user's own play.

- 2026-11-25, user report: after `goto room 17` Duke appeared without a body
  and his gun sounded faint. Agent-made saves (UI slot 5, the D53D monitor
  saves) lost his body too. Cause: goto and warp wrote the cell but left Duke
  in his old room's actor list (`+0x4C`). Fixed with the game's actor relink
  `0x80095D9C` in goto, warp and the new `goto fix` (note 559). Verified on a
  private copy of UI slot 5 and on goto, travel and warp: listed in his own
  room, pistol drawn after a 180 turn. Sound not checked by ear.

- 2026-11-25: room flag `0x4` marks secret areas (GOLD AND GUNS rooms 13, 37
  and 47 matched the game's message; TIME TO KILL's 7 match its HUD). That
  gives 53 in the campaign. `atlas.py secrets` photographed 47; 6 are crawl
  spaces. Findings page updated with photos of the secrets and the hidden
  levels. Correction: the True Grit "statue" in room 48 was Duke himself,
  drawn translucent by `quiet`.

- 2026-11-25, the user approved building it in. `goto ...
  safe`: the game's invincibility timer (`+0x8A0`) for 20 s, like its pickup,
  with `quiet` in either order. GOLD AND GUNS room 53 lava without god mode:
  dead within a second without it, full health for 20 s with it. Manual and
  note 559 updated.

- 2026-11-25, user report: a goto out of water (GOLD AND GUNS room 10 to
  room 8) left Duke swimming on land, unsteerable, until he drowned. The
  cached water depth `+0x838` re-armed mode 5 (`0x80054CC8`). Fixed in goto
  and warp: the land mode, water fields and air are reset, then the game's
  airborne start drops him onto the floor (note 559). Verified: land mode,
  walked 796 units, air full after 10 s, and swimming still works.

- 2026-11-25, user: the help was hard to follow. `goto help` is now
  examples, one per line. `goto N` goes to a level's start (hidden too).
  `face N`, `quiet` and `safe` go anywhere in the line, errors suggest
  examples, and `levels` lists the hidden levels. The console review is filed
  as D26L.

- 2026-11-25, user report (TIME TO KILL): the club music kept playing after
  `goto room 17`. Same class as the water bug: goto skipped the game's
  room-transition handler `0x8006C138` (ambient zones, level cues). goto and
  warp now end as the game's respawn does: `0x8006C138(0, room)` and the music
  reset `0x8003C240` (note 559). Verified: the club loop stops and room 17's
  ambience starts. Water, relink and safe regressions pass.

- 2026-11-25, user report: Modernized controls and first person did not work
  in True Grit. The level overlay guards listed only the 21 selectable levels.
  `level_overlay_guards.py` now also derives the five hidden indices (4, 13,
  14, 30, 31) from the owned disc, and `--check` matches 26. Verified first
  person and Modernized walking in 4, 13, 14 and 31 (note 559).

- 2026-11-25, user accepted. Done.

### D61A - Cut-content hunt: every level toured, finds checked on the original

**Status: Done (2026-11-26, user accepted). Dependencies: D61.**
Run `atlas.py tour` and `atlas.py models` on every level and hidden index.
Spawn the creature types only the hidden levels place (538, 543, 121, 621),
where their levels load them. Check each lead on the original game (the
DuckStation portable copy). Search online for each, including The Cutting Room
Floor in a browser. Write up what is new as its own note, with evidence labels.

Work log:

- 2026-11-26, selected by the user (an artifact for the finds
  welcomed). [Note 560](../documentation/560-d61a-cut-content-hunt.md):
  - Voice: the line table `0x800c0dac` (396 lines, positions LBA - 23); 132
    lines no code references (about 324 s), machine-transcribed; local
    listening page.
  - Sound: each `SND.DAT` decoded (table and VAB). Modern 4, the animation
    test, the empty room and the sound test have no gadget group `0x1c`
    (jetpack, pickups); True Grit plays one placeholder; 14 Modern 4 ids play a
    0.07 s blip; six orphan samples; 30 hidden-only samples; local pairs page.
  - Commando Duke: Modern 4's Duke is models 489-506, the two-player arenas'
    COMMANDO DUKE.
  - Boss 4: string 235 in index 30's name slot; the boss folders' never-loaded
    overlay holds the quadruped brain `qped.c`.
  - Models: `atlas.py models` on levels 0-14; the Holy Hand Grenade's meshes
    are the same in all 26 levels captured with `DNTTK_HHG_LOOK=0`.
  - Creatures: the dancers 538/543 seen; 121 (class 12) and 621 not seen (the
    console spawn makes inert objects).
  - Original game: DuckStation portable copy and its GDB stub; the gadget group
    (0 in 13 and 14, 11 in 0 and 4) and Commando Duke's models read in RAM; the
    player's DuckStation files unchanged.
  - Online: Mortimer's prototype thread and TCRF already cover the hidden
    levels' content, the Commando outfit, the prototype Boss 4 and the cheats.
  - Tours: the 11 shipped levels D61 had not toured, contact sheets under
    `research/atlas/tour/`.
  - D61B filed. No game code changed.
  Not done: original-game listening, creatures 121 and 621 (carried by D61B).
- 2026-11-26, user accepted after reviewing the gallery. Done.

### D61B - Stabilize the hidden levels

**Status: Done (2026-11-26, user accepted; filed 2026-11-26 by D61A; the user's idea: stabilize the cut
levels; selected 2026-11-26). Dependencies: D61A.**
D61A ([note 560](../documentation/560-d61a-cut-content-hunt.md)) found why the
hidden levels sound and behave unfinished. Modernized only; Vanilla, the
shipped levels and the disc stay unchanged; nothing derived from the disc is
committed.

1. **Gadget sounds.** Modern 4 (13), the animation test (14), the empty room
   (30) and the sound test (31) have no sound group `0x1c`, so the jetpack's
   open, close and thrust (`0x1c007`, `0x1c001/3/5`) and Duke's gadget and
   damage sounds never start. True Grit (4) has the group, but all 11 entries
   play one 0.18 s placeholder. Give these levels the shipped group: the
   samples come from a shipped level's `SND.DAT` on the player's disc, put in
   free SPU RAM (Modern 4's bank is about 140 KB smaller than a campaign
   bank), with table entries and VAB tones added in RAM at level load.
2. **Placeholder blips.** Modern 4 plays one 0.07 s sample for 14 ids (the
   menu group 0000-0003, 101f, 2006, 3009, 4008, 5008, 600c-600f, 7008,
   700a); the animation test 8, the sound test 2. Map each to the shipped
   sound of the same id where one exists; keep the hidden levels' own variants
   (note 560 section 2).
3. **Then, one at a time with the user:** True Grit's missing textures; Modern
   4's dormant creature 121 (spawner 17, room 47, AI class 12) and an exit;
   whatever playing them shows.

**Acceptance:** in each hidden level the jetpack sounds as in a shipped level
and no placeholder blip remains for an id that ships, by the user's ear;
shipped levels, savestates and Vanilla unchanged.

Work log, 2026-11-26 (plan): selected with the brief that many textures are
missing but some of it looks intentional (such as the zoo map); keep what the
levels are and in this iteration only fix or patch clearly broken elements:
missing skyboxes or model textures, then glitchy sounds and so on. The D61 tour sheets of 4, 13, 14 and 31 were reviewed room
by room and each finding sorted Fix / Keep / Ask, written up as a private
artifact for the user's read (local copy `research/d61b/plan/`, untracked):

- **Keep:** the green developer grid of the animation test and sound test,
  the empty room's void, True Grit's dim brick and prop set, Commando Duke,
  the dancers, and every level's own sound variants.
- **Fix (seen):** True Grit rooms 28, 34 and 41-46 draw purple-white garbage
  on floor and water faces (a texture page the level does not load); Modern 4's
  street sky (rooms 0-6, 9) is a flat magenta band; the club bar front (room
  12) and a block in room 17 are untextured magenta; the held Holy Hand
  Grenade draws magenta in Modern 4 (the D08A47 rewrite's CLUTs, ours); plus
  items 1-2 above (sounds).
- **Ask:** True Grit room 27's flat green polygon over the channel; Modern 4
  room 44, gray on every face. Not defects: tour shots with the camera inside a
  wall (True Grit room 18).
- **Order:** 1 sounds for all five levels as one load-time system; 2 the
  grenade; 3 sky and textures, each checked on the original (DuckStation copy)
  before fixing (a spot the original draws correctly is a renderer bug, fixed
  game-wide); 4 the Ask items, creatures 121 and 621 and an exit, one at a time.
- Not checked yet on the original: the garbage faces, the magenta sky and
  pieces. No code changed; waiting on the user's read of the plan.
- Follow-up the same day: the user pointed at the bridge area and totem poles
  with missing textures. Room 27's green polygon is the bridge's underside
  (seen from rooms 25-27), now Fix; room 27's ceiling past it has the striped
  garbage too. The totem poles were not found: the 705 posts (rooms 18, 30,
  38) look textured from the front and `goto object` stands point-blank. The
  one-view-per-room review missed items, so phase 3 starts with a renderer
  sweep of every face and model drawn without a loaded texture page or CLUT;
  missing art with no source on the disc is painted in Photon (user
  2026-11-26).

Work log, 2026-11-26 (implementation): the user's decisions on the plan: True
Grit room 27 with the same look and feel as normal water, Modern 4 room 44 normal
apart from its water, a sky borrowed from a modern level, the surfacing scuba
breath filed for later (D61C), and the order proposed in the artifact. Done, all Modernized only ([note 561](../documentation/561-d61b-hidden-levels.md)):

1. **Sounds**: `hidden_level_sound.cpp` writes a shipped level's gadget group,
   menu group and the ids the hidden level disables (TIME TO KILL for 13, 14,
   30, 31; DUKE HILL for 4) into the sound table at `0x8006a3ac`, sizes into
   the VH and samples into SPU RAM (`spu_ram_poke`, framework). The "placeholder
   blips" of note 560 were disabled entries (silent). New hook
   `0x8006A3AC` (one generated line, codegen hash unchanged). Verified by
   requests and SPU key-ons in 4, 13, 14 and 31; not heard.
2. **Grenade**: `hhg_look.inc` keeps the original held grenade where the pickup
   loads untextured (CLUT 0xffff: Modern 4, the animation test).
3. **Skies**: `sky_borrow.cpp` restore mode: True Grit draws Duke Hill's sky,
   Modern 4 TIME TO KILL's (relocated in the second texture bank).
   **Models**: `hidden_level_look.cpp` textures the totem wings (our painting),
   Modern 4's bar fronts and props (TIME TO KILL twins) and room 15's crates
   (the level's own crate). **Water**: 64x64 prototype frames narrowed to their
   caustic tile, zero frames hold the last good one.
4. Not started: the creatures, exits (one at a time with the user).

Tests: `test_hidden_level_packs.py` (synthetic banks; disc packs skip in CI);
local suite 284 OK (2 skipped). `ttk-sky-test` segfaults before main
(pre-existing init order, D23AH). Before/after shots in
`research/before-after/D61B/`. Limits: sounds not heard; skies, models and
water not checked on the original; room 44's water not located; offscreen
llvmpipe.

Work log, 2026-11-26 (totem head): the user: the totem head should look like
one of the Draks, colored to match the totem pole (the wings were fine).
The head's 20 faces had taken the wing
painting; they now take the lizard guardian's own head profile and scales
from True Grit's VRAM, recolored into the totem's gold ramp, UVs projected
from the disc's vertices (`build_ttk_look.py` mode 2, explicit UVs). Checked
first: neither the totem's geometry nor its texture is a Drak's (no mesh or
recolored texture match in any level). In game: 20 faces on the new block,
8 on the wings, teeth and crest unchanged.

Work log, 2026-11-26 (sky): the user: shipped skies never have clouds
rotating in the center, only at the edges, GOLD AND GUNS being the
exception. Checked on DUKE HILL's own sky; a restored sky (True Grit, Modern 4)
now leaves out the D17AO1 cloud deck, so the bands ring the horizon under the
plain backdrop. GOLD AND GUNS keeps the deck.

Work log, 2026-11-26 (totem collision): the user reported Duke could not walk
under the totems' wings.
The poles collided as the whole mesh's bounds (wings included). Each now has
its own collision header with a box round the plinth; `goto` under a wing now
stands there (before: pushed out). The draw is unchanged.

Work log, 2026-11-26 (playtest fixes): the user's playtest: the totems were
completely absent and, at the pause menu, a loud constant beep like a sine wave
played. Read from the running game: voice 0 looping inside the first
added sample at `0x653A0` (the menu sound `0x0`), its bytes not the pack's. The
game's VB upload writes whole DMA blocks past the VB's end; the samples are now
written again at Duke's first update after the bank load. The totems vanished
because their collision header lived in mod memory, which the draw refuses; the
plinth box now goes into the mesh's own bounds (radius kept). Verified: all
added samples intact in 4, 13, 14, 31, no voice left at the pause menu; totems
drawn; `goto` under a wing stands.

Work log, 2026-11-26 (totem collision rebuilt): the user asked for a brand-new
accurate collision box. Four boxes from the pole's own hexagonal geometry (core and
points, base and column), wings and head left clear. Duke now stops 541-593
from the center (disc 699-899); the rest of the gap is his own collision
radius (about 370), as at every prop. A tighter-than-geometry fit for this
pole is the user's call.

Work log, 2026-11-26 (titles): the user asked for the real level titles in
place of XXX. Modernized's level card, pause title, save names and console now
read TRUE GRIT (4), MODERN 4 (13) and BOSS 4 (30, the game's own unused string)
through `hidden_titles.h`; no guest data changes (a first try at repointing the
game's strings broke the level select's and menu's code guards; replaced).
Vanilla keeps XXX.

**Acceptance (unchanged):** the jetpack sounds as in a shipped level, by the
user's ear; plus the user's look at the skies, totems, Modern 4 props and water.

2026-12-01 / D61C-X / V2:
Scope and decisions: the user moved the hidden-level follow-ups (D61C-X, Modern 4 and True Grit) to the version after the first release; they lean on level design. They are **V2** in the board's Post-release (V2) table, kept and not canceled. D61, D61A and D61B stay Done.
Remaining limitations / next action: none for the release; resume by selecting one by ID.

### D61C - The surfacing breath, a scuba remnant

**Status: Todo (filed 2026-11-26 by D61B; the user: when Duke surfaces
he makes a breath sound like Duke 3D's scuba gear, likely a remnant of a scuba
framework; worth bringing back some time, not now). Dependencies: D61B.**

In Modern 4, surfacing plays a breath like Duke 3D's scuba gear. Note 560 lists
the inventory string `SCUBA TABS` (105) with no pickup type found, and D08N (a
Duke 3D scuba item) was canceled as out of scope. Research first: which sound
id the surfacing plays in Modern 4 (`DNTTK_SOUND_TRACE`) and in a shipped level,
its sample in each bank, and any scuba code path (oxygen, item flags) in the
executable; then whether a scuba item could return in Modernized, for the user
to decide.

### D61D - True Grit's stone circles

**Status: Todo (backlog; user request 2026-11-26, while testing D61B: improve the
look and feel of True Grit's stone circles; they are hard to walk over, so the
collision needs review, and they should look like those of Duke 3D's The Abyss,
which the level strongly evokes). Dependencies: D61B.**

Where: True Grit, Duke at 69484 2574 -47094 facing 350 (`goto 4 at 69484 2574
-47094 350`). Lead, not checked: the circles are likely the ring props D61B's
sweep found, a type 719 center with eight type 715 stones round it, placed in
rooms 6, 9, 14, 17, 26, 27, 31 and 38 (room 26's center at 70144 3072 -45568);
note 561's sweep shot them from inside walls and saw nothing drawn, so their
look and collision need a proper look first.

1. **Collision.** Read the props' box lists and the room floor round them;
   make the stones walkable (step over or onto them) as their size suggests,
   with the D61B totem method (boxes from the real geometry; Duke's own radius
   is about 370).
2. **Look.** Restyle them after the stone circles of Duke 3D's "The Abyss"
   (research the reference with sources, judge on the real display); keep
   True Grit's palette and the level's own textures where they fit, new art in
   Photon where not. Modernized only; Vanilla unchanged.

Review, 2026-11-26 (the user's True Grit review): the circles are the level's
teleporters (they work, but look wrong: only an off-center white square on the
ground; and they are very hard to walk into, so Duke has to jump in).
Investigated: each circle is a type 719 center (flags `0x1002`; the white
square) with type 715 stones round it (flags `0x9002`, solid: the snag), in
rooms 6, 9, 14, 17, 26, 27, 31 and 38; the centers hold level objects 10-17 in
order, and jumping on one cycles Duke round them (a tour of the map); room 27's
ledge circle (14) and room 31's (16) work as a two-way pair. Look: a flame
rising from each circle, as in Duke 3D's The Abyss (the user made an EDuke32
savestate there named STONECIRCLE for reference); Photon and Blender available.
Also: map the teleport links (which center sends where, and why the tour is
cyclic) and make walking into a circle trigger it.

**Acceptance:** Duke walks over and among the stones without snagging, walking
into a circle teleports him, and the user finds the circles look the part.

### D61E - Modern 4's alley dumpster moves

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: this dumpster should be movable (level 13 room 7, Duke at 3137 -9715 15111 facing 186).

Investigated: the dumpster is type 165, the same object as TIME TO KILL's
pushable alley dumpster (level 0 room 7 at 2582 -9728 13829, yaw 2048; Modern
4's at 2871 -9728 13829, yaw 2048: room 7 is a copy of level 0's alley). Its
type flags (`0x081090e2`) carry the pushable bit `0x08000000` and the climbable
bits. push.inc (D08T, note 64) notes that the levels enable pushing where a
pushable stands (`player+0x48`), and D08T5's ladder limit authenticates the
first map's overlay; Modern 4's overlay (`LEVEL13.OVR`) probably never sets it.
Find what level 0's overlay does and give Modern 4 the same, Modernized only.

**Acceptance:** Duke pushes and pulls the dumpster as in TIME TO KILL.

### D61F - Modern 4's room 8 woman

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: the woman in room 8 is completely static, and harming her makes
the audio glitch badly; animate her as in TIME TO KILL and stop the noise, by
the easiest route (Duke at 10484 -11774 7673 facing 188 is in the room).

Investigated: she is spawner type 167, the non-hostile class 8 (note 560's
club-dancer class), at 10223 -11271 9187; TIME TO KILL has the same type in its
room 8 (10278 -11271 7473), animated. The three pig cops nearby are type 57
spawners (normal). Not traced yet: why she is static here (her animation set
in Modern 4's files, or her brain) and what the audio glitch is; Modern 4 has
no level sound groups (note 560), so her voice and hurt ids may be missing or
land on D61B's added samples. Trace both with `DNTTK_SOUND_TRACE` and RAM, then
give her TIME TO KILL's animation and voice lines (from the player's disc),
Modernized only.

**Acceptance:** she moves as in TIME TO KILL, and harming her plays her own
sounds with no glitch.

### D61G - Modern 4's flicker and blood

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: many parts of this map flicker, and blood does not work either;
it just flickers on the ground.

Not investigated beyond the report: start with the blood decal's texture in
Modern 4 (an unresolved CLUT `0xffff` face, D61B's marker, would sample the
frame buffer), then the flickering surfaces (z-fighting or untextured faces),
on the real display (offscreen llvmpipe artifacts, memory). Modernized only.

**Acceptance:** blood shows as in shipped levels and the map's surfaces stop
flickering, by the user's eye.

### D61H - Modern 4's room 8 window frame

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: this window is clipped into the ground; remove it or fix it on
the building properly (level 13 room 8, Duke at 10484 -11774 7673 facing 188).

Investigated: the frame is type 196 (model 471) at 9208 -11564 7440, yaw 2048.
TIME TO KILL places the same type in its room 8 at 7609 -11564 7440 (same y,
x 1599 further west, on its building). Modern 4's room differs, so the frame
stands in the floor. Move it onto the building (as level 0 places it) or remove
it, Modernized only.

**Acceptance:** no window frame stands in the floor.

### D61I - Modern 4's cut-off ladder

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: this ladder is cut off half way (level 13 room 7, Duke at 10513
-9724 14226 facing 252).

Investigated: the ladder is type 46 (model 70) at 9226 -9225 13774, yaw 1024;
TIME TO KILL's same ladder stands at 9225 -10239 13769. Modern 4's is 1014
lower, so half of it is under the alley floor. Raise it to level 0's height
(its climbing panel moves with it), Modernized only.

**Acceptance:** the ladder is whole and climbable to its top.

### D61J - Modern 4's missing platform ladder

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: this platform cannot be reached without a ladder; add the
ladder as it exists in TIME TO KILL (level 13 room
7, Duke at 3575 -13816 13786 facing 14).

Investigated: TIME TO KILL's room 7 has two type 46 ladders, at 4105 -12299
13769 (yaw 1024, up to this platform) and 9225 -10239 13769; Modern 4 has only
the second (D61I). Add the first as a placed object at level 0's position (a
spawned or relinked type 46 with its climbing panel), Modernized only.

**Acceptance:** Duke climbs from the alley to the platform as in TIME TO KILL.

### D61K - Modern 4's lone fence

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: remove this lone piece of fence (level 13 room 0, Duke at -2793 -9603 14791
facing 17).

Investigated: the fence is type 159 (model 423, flags `0x190c2`) at -3231
-9418 13710, yaw 3755, standing on the radiation mat; TIME TO KILL places the
same type at the same spot, where it belongs with the rest of that street.
Remove it (unlink or hide it and its collision) in Modern 4 only, Modernized.

**Acceptance:** the fence is gone and nothing blocks where it stood.

### D61L - Modern 4's floating crate

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: this object should be on the ground (level 13 room 15, Duke at -18 -9720
26400 facing 306).

Investigated: the big crate is type 596 (model 1103; D61B gave it the level's
crate texture) at -1543 -9427 27421; its box bottom is about 205 above the
floor, while the type 602 crates round the room sit at -9216 on it. Lower it to
the floor (position and collision), Modernized only.

**Acceptance:** the crate rests on the floor.

### D61M - Modern 4's paper scraps

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: these are probably old newspapers or paper scraps; use existing
textures if any, otherwise make them in Photon, so they look the part (level 13 room 0,
Duke at -4047 -9600 12417 facing 309, looking down).

Investigated: the scraps are type 162 (model 426), placed three times (rooms 0,
4, 7; -4331 -9240 12687). The model has 13 flat, untextured faces (types
0x20/0x28), and so has TIME TO KILL's copy (it loads it, places none): no
texture exists on the disc. Texturing them means FT3/FT4 records (16 bytes, not
8), so a rebuilt mesh; the draw path accepts meshes only in main RAM (note 561),
so the rebuilt mesh needs an accepted home first. Art: newspaper and paper scrap
textures painted in Photon, in the game's style.

**Acceptance:** the scraps read as old newspapers on the street.

### D61N - Modern 4's rocket

**Status: Todo (backlog; user request 2026-11-26, while testing D61B; investigated, not started). Dependencies: D61B.**

User report: the rocket's fins here have no texture, only white; retexture
them to look spectacular, from existing textures first, otherwise in Photon
(level 13 room 46, Duke at -41814 2559 64874 facing 355).

Investigated: room 46 holds four type 598 objects (model 1105, about 3000 units
tall) at -46745/-46695/-42347/-42369 1440 68972-73397, ahead of that spot. The
model has no textured faces at all, only flat F3/F4 polygons, so the fins and
the rest are untextured (Mortimer's prototype notes mention "a missile ready to
be launched" in Modern 4). As D61M: textured faces need a rebuilt mesh with an
accepted home. Look for metal, panel and warning textures in Modern 4's and
other levels' sets first; paint the rest in Photon; judge on the real display.

**Acceptance:** the rocket is fully textured and looks the part.

### D61O - True Grit's green arrow markers

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

User report: remove the unusual green arrow under the crosshair in this view
(level 4 room 1, Duke at 16811 -4294 -3353 facing 267; the review's
first spot, 12933 -4418 -3066, has no floor).

Investigated: the arrow is type 725 at 16896 -3731 -3584, at the end of a row of
13 type 724 objects along x 16899 (z -13818 to -511, then along z 2560 to x
20996), all flags `0x1002`, floating at y -3731 to -3994: very likely a
developer route marker left in the prototype. Confirm what 724 draws, then hide
725 (and 724 if it is the same kind of marker) in True Grit, Modernized only.

**Acceptance:** no green arrows (or other route markers) remain in room 1.

### D61P - True Grit's lava pit

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

User report: the lava on the ground does not read as lava; use GOLD AND GUNS'
lava texture and glow here, as the spot is clearly meant as a jump puzzle over
a lava pit (level 4 room 14, Duke at -7246 6656 -19928 facing 81).

Investigated (shot): the pit floor plays the lava sound but draws as a dull
floor. Next: which surface it is (a water-renderer material, note 561, or world
faces with a lava texture or animation), then GOLD AND GUNS' lava: its texture
(D57N, note 552, upright lava glow; D41 lava lights) and how it glows. Give the
pit that look, a working hurt if the game has one for lava here, and the glow,
Modernized only.

**Acceptance:** the pit looks and glows like GOLD AND GUNS' lava, and the jump
over it reads as a lava crossing.

### D61Q - True Grit's relics and locks

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

User report: the level needs mission items to give it flow and continuity
(the stone shield in room 14 at 4118 6671 -22663, the relics in rooms 38 and 11,
the key slot in room 38, the locks by the doors in rooms 18 and 30, the red hand
print in room 1 at 20740 2568 -3849, which plays a voice line).

Investigated:
- **Relics**: types 702 (room 14, 4914 6573 -22437, the stone shield), 703
  (room 38, 73528 -339 -3796) and 704 (room 11, 66799 -6483 -37048), each on a
  type 714 pedestal; flags `0x2010901a` (the same bit set as shot-breakable
  props, not a pickup's). The review's three ancient artifacts.
- **Locks** (item-lock flag `0x01000000`, note 517): 717 (room 38 key slot,
  level object 9), 718 (room 30, object 8) and 709 (the hand print, room 1, no
  object index). TIME TO KILL's locks are types 478 and 180-182.
- **The lock code** is in `LEVEL04.OVR` (`0x800cadfc`): on the lock's slot byte
  (`+0x34`) 7, 9 or 8 it calls `0x80092a84(object, 6|7|8, 2|3|5, 1|4|6)`. The
  last two are level objects: the carved door posts (type 705) of room 18
  (objects 1, 2), room 38 (3, 4) and room 30 (5, 6). So each lock opens a pair
  of door posts; slot 7, room 18's door, has **no lock placed**. When the call
  returns 0, Duke says line 140 ("Time to see who's in charge and kick their
  ass!", DISM18, used only by this level, note 560).
- The disc's string 244 is `STONE KEY`; Mortimer's prototype notes: in the Jul 7
  build "one key reading STONE KEY ... found on stone altars" (online, note 560).

Still open: what `0x80092a84`'s second argument (6, 7, 8) is (most likely the
inventory item each lock wants), what the hand print does, and whether the
relics were the keys. Write up the design (which relic opens which door) for the
user before D61R builds it.

**Acceptance:** a short write-up of the lock, door and relic system with the
proposed mission-item flow, for the user's choice.

### D61R - True Grit's mission items

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

The build after D61Q: the relics become mission items (picked up, shown in the
mission inventory, used at a lock with the D59/D60 rules: a used item stays
used), each lock takes its relic and opens its door posts (room 18's lock, slot
7, placed where the review's door is, 45011 1536 -17434), and the hand print
does what D61Q finds. Modernized only.

**Acceptance:** without cheats, Duke can collect the relics and open True Grit's
doors in order.

### D61S - True Grit's see-through gaps

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

The review's gaps:
- room 15 (36747 2234 -3563 facing 251): cracks show the sky, so the wall
  reads paper thin; patch them, or keep a touch of sky some other way (the
  user's preference if one fits);
- room 27 (34350 -512 -41557 facing 74): a hole in the rock face shows the sky;
- room 27 (30237 -508 -41468 facing 10): an opening shows the sky too low, black
  below its horizon (seen); patch with the surrounding brick, and a ladder down
  the small drop so Duke can climb back;
- room 27 (30057 -505 -41520 facing 152): a split in the rock shows the water.

Approach: world faces added as in D17BP's roof caps (note 550, the level's own
textures), Modernized only.

**Acceptance:** none of these openings shows the outside or the water, and Duke
can climb back up the small drop.

### D61T - True Grit's holes and invisible walls

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

User report: holes in the wall let Duke clip out of bounds, and the area has
an invisible wall dead ahead; this may be one example of many, so search for
and fix them all (room 38 at 73401 -247 -7646; room 39 at 80510 -171 -7093 facing
176). The route into room 39 is a run jump through a wall from 75231 -189
-9354 facing 3 that lands behind the big door.

Approach: survey every room's wall edges for gaps (edges used by one face, as
sky_borrow's shaft finder does) and for collision without a drawn face (the
level's collision against its mesh), list them with shots, then patch holes and
remove or match invisible walls, keeping the intended route behind the door
until D61R opens it. Modernized only.

**Acceptance:** a list of holes and invisible walls found and fixed; Duke cannot
leave the map in room 38.

### D61U - True Grit's river end

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

User report: the end of the river is glitchy, a hard cut-off at the water's
edge; entering it soft-locks the game with Duke unable to move, clipped into a
pool just below the ridge; the intent is unclear (room 27, Duke at 31536 3268 -46755 facing 275;
reached by jumping off the ridge into the river).

Approach: reproduce with the player's own route, trace why Duke is stuck (water
volume edge, the swim code at a missing wall, the pool below), find what the
river was meant to join (room links, the pool's room), and make it safe:
either a proper link or a closed edge. Modernized only.

**Acceptance:** Duke can swim to the river's end and back without getting stuck.

### D61V - True Grit's Ancient Aliens look

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

User request: the map's rendition should take the feel of Ancient Aliens,
the Doom megawad whose aesthetic the user rates highly (the relic ledge over the river, room 11 at 66914 -6397 -36655 facing 196; the
level's likeness to Duke 3D's The Abyss throughout).

Research first, with sources: Ancient Aliens (the Doom megawad) and The Abyss,
their palettes, light and set pieces; then a short art plan for True Grit
(where its own textures already fit, what to paint in Photon or model in
Blender: the stone circles' flames (D61D), relic light, lava (D61P)), for the
user's choice before building.

**Acceptance:** an art plan with references the user accepts.

### D61W - True Grit's level flow

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

The review's later spots, for a future level-flow pass (not built in that
session):
- the mystery door (room 18, 47528 1625 -22352 facing 339), maybe the far side
  of the locked door at 45011 1536 -17434;
- the two-way stone circle up to a ledge (room 27, 28088 -5634 -44739; from room
  31 at 47989 2565 -65927), reachable now only with cheats; perhaps where the
  room 30 lock's door (45724 -507 -55245, room 31 at 48678 -540 -58573) leads;
- the end of the line (room 33, 47232 -403 -79698): the level's likely end,
  where an exit (the game's own level end) would go.
Depends on D61Q/D61R. Modernized only.

**Acceptance:** True Grit can be played from start to an exit without cheats.

### D61X - True Grit's prototype leftovers survey

**Status: Todo (backlog; user's True Grit review 2026-11-26; investigated, not started). Dependencies: D61B.**

Many review items are prototype leftovers (route markers, a lock with no slot,
an unplaced lock). Sweep the level's 118 objects by type against what the game
draws and does, and list anything else that looks like a developer marker or an
unfinished hookup, for the user to sort.

**Acceptance:** a list of leftovers with shots and a keep/remove suggestion each.

### D62 - Dev builds first, optimized build on request

**Status: Done (2026-11-26, user accepted). Dependencies: D23AH.** The user,
2026-11-26: the D08Z11 jump change took about 10-15 minutes, mostly the
optimized build; keep the optimized build for the end of the day or for special
exports for the field laptop. Closeout recommendations may add a one-line offer
of an optimized build, and old executables are deleted.

**Acceptance:** on the desktop, jobs build and the user plays the normal
`build-local` build; LTO+PGO is built only when the user asks, offered in one
line at each closeout; the field laptop and the TV PC keep LTO+PGO; the launcher
says which build runs.

Work log, 2026-11-26: measured on the desktop (16 threads) from the ninja logs
and build stamps: a one-file edit in build-local compiles in 3-42 s and links in
3.6 s; `optimized_build.py use` took 558 s, 395 s of it the single LTO link;
a full `pgo` retrain is about 75 min (note 554). No rule asked for LTO+PGO at
every closeout; the habit grew after D23AH. Done:

- Policy in [04-build-and-run](../documentation/04-build-and-run.md#dev-builds-and-optimized-builds-d62),
  `AGENTS.md`, note 554 section 6 and both continue-duke-recomp skills (the
  closeout's one-line optimized-build offer).
- `optimized_build.py install` writes `build-local/optimized-installed.json`
  (kind, commit, built, executable size and mtime); `install --restore` deletes
  the stamp and the installed copy and relinks build-local (7.9 s measured),
  since ninja treats a copied executable as newer than its inputs and the old
  saved `.normal` could predate the source.
- `run.py` prints `build: normal (dev build, -O3)` or `build: optimized
  LTO+PGO @<commit>, built <time>` (stamp counted only while size and mtime
  match); `recomp/tests/local/test_optimized_build_label.py` (5 tests).
- Checked: restore, install `--from pgo` (label `optimized LTO+PGO @a6ae154`)
  and restore again. The desktop now runs the normal build of the current
  source. 34 old named executables in build-local removed (about 16 GB; two
  were hard links whose other name lies outside the repository).

Remaining: the user's review of the new workflow over the next sessions.

Work log, 2026-11-26: closed out (user accepted). Done.

### D66 - Level 9 playtest bug batch

**Status: Done (user-accepted 2026-11-30; from the user's level 9 playtest notes; D66A, D66C-D66F, D66B canceled).
Dependencies: none.** One job with sub-jobs D66A-D66F. User, 2026-11-29: selecting
the job works through all its sub-jobs.
Selecting D66 means working through every sub-job in order in one session (each
investigated, fixed, tested and logged on its own entry), then presenting the
batch for one playtest. A sub-job that turns out large or blocked is reported
and parked with its reason; the rest go on. Positions are the in-game landmark
lines (`NAME level x y z facing`); spawn or `goto` there on a private run.
Order: D66F first (a possible regression from today's work), then A, C, D, E
(D66B canceled).

Research at intake (about a minute each, nothing built or run):

### D66A - Blue-dot ring behind the wheels

**Status: Done (user-accepted 2026-11-30).** User: a glitchy artifact behind the wheel, like
blue dots in a circle, in level 9 room 53 at 69614 -5633 38837 facing 86, and
the same artifact behind the wheel in room 40 at 60740 -5242 6125
facing 164.

- Intake: nothing on the board matches. Two places, so likely one cause (the
  wheel's model, its texture or how it is drawn), classified game-wide or
  level-specific first (memory: fix the system, not the level, D57O).
- Check Polymorph and Classic, and the real display (offscreen llvmpipe runs
  show their own artifacts, D17BG).

Work log, 2026-11-29 (diagnosis, no code change). Same lab (`survey.py`,
`specks.py`, `trace40.py`). The artifact reproduces at both wheels: short
one-pixel pink and blue strokes in a rough ring inside the wheel's hexagon,
over the pipe behind it (objects at both spots: type 1001 at eye height, type
888 below it).
- Present in Polymorph, Classic and the native path (`DNTTK_NEAR_CLIP=0`), at
  internal scale 1, 2 and 4 (the player uses 4), with original and corrected
  geometry and texture precision, and with dynamic lights off. Also in the
  2026-11-26 build. Not a regression, not upscaling, not lighting.
- It blinks: at scale 1 it is in every other shot; in steady runs it stays for
  several shots and then goes, with the idle sway.
- A primitive trace of a frame with it narrows the covering faces to the
  wheel's quad (mesh `0x80127628`, UVs u 208-225, v 48-71), the pipe behind
  it (`0x80145474`), the far wall and a semi-transparent mesh; naming the one
  that draws the strokes needs a main-thread trace of a matching frame.
- Next: that trace, then the classification (a texel at the wheel texture's
  edge, a seam between the wheel and pipe, or the original's own drawing) and
  the fix, which would be per texture or game-wide accordingly.

Work log, 2026-11-30 (fixed; the user identified a missing texture). Lab
`wheelscan.py`: the wheel is type 1001, model 482 (24 vertices, 17 textured
faces). In level 9 faces 0-5 load CLUT `0xffff` on page `0x20` with local UVs
on a missing 16x32 box, the D61B marker: they draw the frame buffer, which
changes every frame (the blinking ring). Level 0 ships the same model whole:
faces 0-2 on page `0x2a` (u 0-23, v 104-127, CLUT `0x1d79`), faces 3-5 on page
`0x38` (u 128-139, v 160-191, CLUT `0x3838`), in a UV layout of their own.
- Fix (the D61B look pack, `build_ttk_look.py` level 9): the two donor blocks
  and CLUTs copied from level 0's raw images into free VRAM of level 9 (blocks
  at (786,140) 6x24 and (537,132) 3x32 words, CLUTs (880,0) and (880,1); the
  builder checks the zeros and overlaps), and the faces take the donor's own
  UVs moved onto the blocks (new explicit-UV donor entries, pack mode 2). The
  game logs `level 9: 29 faces textured` (23 before).
- After: the speck count at both wheels 0 in 11 of 12 shots (the twelfth an
  enemy's fireball); the six faces show the wheel's yellow and gray.
- Retail-derived pack: build output only, never committed (`ttk-look.pack`).
- 2026-11-30, after the user's look: a red tint was tried and dropped. The
  real fault is the shape: the six faces are the hub, a hexagonal tube
  (vertices 12-23, z 2 to 77) open at both ends, seen through the wheel's
  open texture as a lone rim. Fix (`hidden_level_look.cpp`, `wheel_cap`): once
  the hub is textured, its two end hexagons are closed (8 quads, both
  windings) with the wheel's own striped texture, its UVs fitted from the
  front face's six corners so the stripes continue over the hub; model 482's
  polygon list is copied to mod memory with the caps appended (the end word,
  `0x000100ff` in RAM, kept as found). The game logs `the valve wheel's hub
  closed`. Before/after: the rim lines gone, the inner circle filled.
  Developer: `DNTTK_WHEEL_CAP=0`.
- Playtest of that build: parts of the wheel flickered and no yellow center
  showed. Causes: near_clip host-draws a model only from game RAM (or a known
  copy), so the wheel with its list in mod memory went to the native draw
  (`wheel_list_owns` now names it); both windings put two coplanar copies on
  the same pixels; the far end sits inside the pipe; and the front face's
  mapping is open at the hub. Now: one cap, the end behind the front face,
  one way round, with the rim's yellow stripes (face 9's texture). Six shots
  at each wheel: the striped center steady, no flicker.

### D66B - Quick kick cannot break the room 65 object

**Status: Canceled (2026-11-29; the user canceled it, as shooting the object
is fine).** User: the quick kick cannot break this.
Level 9 room 65 at 69080 -500 45685 facing 2.

- Intake: kicks break crates and bags elsewhere (D36 kick feedback, the
  breakable-box tests in traversal). First establish whether the object is
  breakable in the original at all (Vanilla's standing Boot kick, other
  weapons), then whether the quick kick's hit reaches it.

### D66C - Room 26 ceiling hole shows the sky

**Status: Done (user-accepted 2026-11-30).** User: a hole in the ceiling shows the sky
and needs fixing. Level 9 room 26 at 65922 -9715 41063 facing 4.

- Intake: earlier holes of this kind were D17AO (slot 11 ceiling) and D17BL
  (the gap seen while climbing); a hole can be a real gap in the original's
  geometry (D17AO) or a culling or near-clip loss in ours. Compare with
  Vanilla and Classic first.

Work log, 2026-11-29 (diagnosis, no code change). Same lab (`survey.py`,
`trace26.py`). A rectangle of night sky between two roof beams of the barn
roof, visible standing in first person and plainly when looking up.
- The same gap in Polymorph and Classic, with `DNTTK_NEAR_CLIP=0` (native) and
  with `DNTTK_UNIFIED_GEOMETRY=0`: no world face is there to draw, as in D17AO
  (slot 11 ceiling, also an authored gap). The original's fixed camera
  probably never looks up into it; the independent first-person view does.
- No mechanism in the tree adds world faces. Options for the user: leave it as
  authored; a level-specific fill for this spot (a new textured, bake-lit roof
  quad between the beams: new world geometry, its own small job); or a
  game-wide gap-sealing rule (larger, and riskier where gaps are meant).

Work log, 2026-11-30 (fixed; game-wide roof cap rule). Lab `survey.py` with
`DNTTK_SKY_SHAFT_TRACE=1`. The gap is a flat ring of six unshared edges in
room 26 at y -11264 (x 65536-66560, z 41984-44032): two missing 1024x1024
roof tiles. The D17BP roof caps (note 550) close a ring round one missing grid
point and ran only on painted-sky levels.
- Fix (`sky_borrow.cpp`, `host_visibility.inc`): a flat, on-grid ring of
  missing whole tiles is filled tile by tile with a copy of the roof tile
  across its edge, moved one tile over (its texture entry, corner order and
  painted colors; double-sided), as one more cap piece of the room. The caps
  run on painted-sky levels as before and on a short caps-only list (level 9,
  `cap_levels`); they draw wherever the cap table names the level. The scan
  also filled the same two-tile gap in room 24 (the twin barn). Corrected by D22H5
  (note 609): room 24's gap is the opening of the shootable grate into the
  secret room 48, not a barn roof; gaps whose rim is shared with another room
  are now left open.
- After: looking up and ahead in room 26 the roof is planked across, in line
  with its neighbors. Polymorph only (Classic keeps the original).
  `DNTTK_ROOF_CAPS=0` A/B.

### D66D - Room 21 object will not grab

**Status: Done (user-accepted 2026-11-29).** User: this looks meant to be grabbed and
moved with the right mouse button, but the grab refuses. Level 9 room 21 at 44641
-9725 35006 facing 357.

- Intake: Modernized grabs pushables with held right mouse or Alt (manual,
  pushing objects). Find whether the object is a pushable in the game's data
  (and pushable in Vanilla), or only looks like one; then why the grab
  refuses (touch range, facing, weapon stow, room rules).

Work log, 2026-11-29 (fixed, game-wide). Lab `grab.py`. The object is level
object type 979 at (44545, -9735, 36211): a filing-cabinet wall section whose
type flags (0x081890e2) carry the pushable bit, on a floor with the grab bit;
pushing it opens a hidden passage with a chute.
- Touching it shows HOLD RMB TO GRAB and the grab starts (the pistol stows,
  grab 121), but W and S never moved it: the D08T mover refused every step.
  The original's own push (`DNTTK_PUSH=original`) moves it about 1,100 units,
  so the level means it to move.
- Cause: `push_step_clear` demands headroom of the block's height minus 32 at
  every sample. The block is 1,026 high and stands 130 into an 896 ceiling
  (the room query 0x8007765c is floor minus ceiling, no cap), so no step was
  ever clear. Fix (push.inc): the headroom needed is the block's height, or the
  smaller headroom of the same sample where the block stands and at its
  authored placement, so it moves under the ceiling it was placed under and
  can always come back; a lower ceiling or lintel than both still stops it.
- After: pushes 15 steps until a wall stops it (the sweep), pulls back 95
  steps; with a full push Duke follows into the chute. The level 0 alley
  dumpster grabs, pushes and pulls as before.
- Diagnostics: `DNTTK_PUSH_TRACE` lines now name the refusing check (`why=`
  1-9, with the step, headroom and box height); test input gained `mouse2`
  (the right button, the default Grab; `mouse3` is the middle button, which
  is why earlier lab grabs did nothing).

### D66E - Quicker weapon return after mantles and climbs

**Status: Done (user-accepted 2026-11-30).** User: with the better weapon animations and
transitions, the return of the sidearm or the weapon in use after mantling and
similar moves should be much quicker; it now feels very long beside the modern
weapon animations.

- Intake: the return path comes from D08J (automatic weapon transitions),
  D08J7B (weapon up on landing, shorter pull-up), D08J8 (no fire gaps after
  climbs, mantles and doors) and the D63 transition rebuild. Measure the
  current gap from the end of each traversal to a raised weapon, and shorten
  the wait itself; never speed up an animation (memory: no sped-up
  animations).

Work log, 2026-11-29 (Modernized only). Lab `mantle.py`: Shotgun or Eagle
drawn, W+E onto the level 0 alley dumpster (climb 139, pull-up 140), no fire,
180 Hz, first person; time from the climb's end to the weapon raised and
fireable.
- Before: with the Shotgun the E stow's return waited for the movement lease
  (previous mode 8 clears only when Duke moves), then a 6-frame settle, a
  Circle tap and the draw. Standing still the weapon never came back; a step
  4 s later brought it up 600 ms after the step.
- Change (climb_fire.inc, pc_input.cpp): a weapon E stowed for the climb
  (`input_restore_owned`) joins the D08J7B queue that held fire already used,
  so the original's weapon request draws it on the first ground frame (or in
  the pull-up) at the D08J7B draw rate; the landing restore is canceled once
  served (`input_restore_served`). No animation runs faster than before. A/B:
  `DNTTK_MANTLE_RESTORE=0`; the mantle status gains `restore_queues`.
- After: Shotgun raised 328-356 ms after the climb ends standing still (3 of
  3), 333 ms walking on. The Eagle (D08Z8 sidearm mantle, never stowed) is
  unchanged: fireable about 370 ms after, with the existing short redraw, the
  same with the switch off.
- Limits: the ladder, chain and wall tops (190, 196, 206) and the water exit
  (142) are not in this queue (they are outside the mantle clips; whether the
  original serves a queued request through them is unverified); third person
  not measured.

Work log, 2026-11-30 (rework after the playtest; user-accepted). The user
asked for a seamless swap: Gatling to sidearm as the mantle starts, sidearm to
Gatling the moment the trigger is let go, with the drop and rise shown. Lab
`mantle2.py`/`mantle3.py`/`film.py`/`film2.py` (Gatling, level 0 alley
dumpster, 180 Hz, first person; a harness fault found on the way: an empty
test-input line reads as uncaptured input and froze the return).
- Start (`sidearm_mantle.inc`): with SIDEARM RETURN AUTO a two-handed gun
  (weapons 5-11) asks the original whether E mantles, as the Desert Eagle
  already did (D08Z8 loan), and the sidearm takes over as the climb starts
  (its draw from the first frame; the gun's loop sound stopped). E to climb
  317 -> about 100 ms, E to the sidearm ready 383 -> 132-166 ms, no empty
  hands. The Eagle's own mantle keeps its pose through the climb (it was put
  away and redrawn after it): idle again 33-66 ms after landing.
- Climbs without the loan (`climb_fire.inc`): E's stow draws the sidearm at
  once inside the climb (`trav_auto_ready`).
- Return (`climb_fire.inc`): no movement lease (it opened only when Duke
  moved), every player update, the moment fire is let go (was 750 ms), from
  the sidearm's idle, fire or aim pose (put on its idle so the holster starts
  at once); the empty hands between the drop and the next draw are skipped
  (the weapon's draw track, learned from the original's draws). Release to
  the drop 60-95 ms, the gun ready 430-460 ms; filmstrip: the sidearm drops
  out, the gun rises, no stray frame, no stray round.
- SIDEARM RETURN AUTO is the default for new settings (game menu, profiles;
  old profiles keep their choice). Developer A/B: `DNTTK_MANTLE_RESTORE=0`,
  `DNTTK_SIDEARM_DIRECT=1` (no put-away). Tests updated for the new rule.
- Limits: ladder, chain and wall tops and the water exit keep their own
  paths; third person not timed; a weapon's draw track is known only after
  the original has drawn it once (seeded: Eagle, Shotgun, Gatling).

### D66F - Duke's weapons take room light differently since earlier today

**Status: Done (user-accepted 2026-11-30).** User: something seems to have
changed in how Duke responds to lighting; his weapons do not pick up the
environmental lighting quite as they did earlier the same day.

- Intake: 2026-11-29's changes were performance work: D17BF9 (normalize
  compiled body), D17BF10 (native skeleton pose), D17BF11 (blend cache),
  D17BF12 (native hit test, uncommitted), plus D65 (crossbow grip). The
  lighting code (D41C Duke in the light, D41P models lit from the bake, D41H
  smooth light on models) hooks none of the routines the native pose or hit
  test now run without the dispatcher (checked: only comments and a shader
  hash name them).
- First compare the player's settings with the lab profile (memory: settings
  before build), then bisect on matched shots in first and third person with
  each day's A/B switch: `DNTTK_NATIVE_POSE=0`, `DNTTK_NATIVE_HIT=0`,
  `DNTTK_BLEND_CACHE=0`, `DNTTK_NORMALISE_EQUIV=0`, and builds before and after
  D65. If none changes the picture, check an earlier build from before today.

Work log, 2026-11-29 (not reproduced; no code change). Lab: `recomp/analysis/d66/`
(`fprobe.py`, `cmp.py`; local only), private copies of the player's profile and
the D10G apartment cards, offscreen on the real GPU at 180 Hz, first person,
Eagle drawn, matched shots at the four level 9 report spots (rooms 53, 40, 26,
21), three shots a spot.
- Settings: the player's profile against the 2026-11-28 23:09 copy changed only
  AUTO AIM, camera distance, shoulder and WEAPON SWITCH; no lighting option.
- Session logs: the reported session (18:37-19:12, the D17BF12 build) was the
  day's first on level 9; the earlier sessions played levels 0, 5, 6 and 8,
  whose lamps differ. The bake and lamp lines of the level 9 session are normal.
- Code: the day's commits touched the lighting files only in D17BF6 (pool
  enemies take light) and D67 (comments).
- A/B switches: `DNTTK_NATIVE_POSE=0`, `DNTTK_BLEND_CACHE=0`,
  `DNTTK_NORMALISE_EQUIV=0`, `DNTTK_NATIVE_HIT=0` and all four together. Every
  run falls into one of two idle-sway variants per spot, independent of the
  switches; within a variant the weapon box differs by 0.3-3.6 of 255 (mean
  absolute), the weapon's mean color by up to about 4. Room 53's red frames
  are an enemy fireball hit, not light.
- The 2026-11-26 LTO+PGO build (before all of 2026-11-28/29's work): room 26,
  where the pose matches, gives the same weapon color within noise
  (75.8/51.2/27.3 against 76.8/51.9/27.3). At room 40 the newer build raises
  the pistol against the wheel (pose, not light).
- Remaining: a concrete spot (landmark line), weapon and view, or a screenshot
  of the difference, would let the comparison target it.

Work log, 2026-11-30 (fixed; user-accepted). The user narrowed it down: Duke
is lit right in third person, but his first-person model does not take the
room's colored light as it used to. Five landmarks (`lprobe.py`).
- Regression confirmed: level 0 room 77, the 2026-11-26 build lights the
  first-person shotgun a strong red (box 99/23/22), the current build 56/21/20.
- Cause (`near_clip.cpp`): Duke's first-person model is drawn in its own
  enlarged view space (piece origins 2000-2500 units from the eye), and the
  host world positions that feed the light were taken from it directly: for
  the light the gun stood 2000 units ahead, under the floor (no floor bake,
  the lamps out of reach). Fix: for the light only (screen and depth
  unchanged) the model's view offsets are scaled so each piece's origin is at
  arm's length (260 units; `viewmodel_light_scale`, A/B
  `DNTTK_VIEWMODEL_LIGHT_AT=0`). Room 77 then 113/24/23, matching the old
  build in the other rooms too.
- The interim boosts (a Duke-only fill light, sheen, lifted paint, a Duke
  surface mark in the renderer) were removed: first-person Duke takes exactly
  the third-person lighting. No framework change remains.

### D67 - Public repository wording: no user quotes, no machine names

**Status: Done (user-accepted 2026-11-29).** The repository is public. Job
logs, notes, status/handoff, the job table and code comments quoted the user
directly (acceptances, closeout instructions, reports, session instructions)
and named the user's machines.

- Swept 514 tracked files: about 3,900 direct quotes removed. Acceptance now
  reads `User accepted.`; reports, decisions and standing rules are
  paraphrased in neutral technical wording; session framing about autonomous
  work is gone. Non-user quotes (menu labels, console replies, game text, save
  names, external sources) are kept.
- Machine host names replaced by role names (the desktop, the field laptop,
  the TV PC), also in source comments, three framework comments (patch
  re-exported; a pristine pinned checkout plus the patch matched all 105
  files) and note 558, now `558-d53h-security-monitors-tv-pc.md`.
- Rules: `AGENTS.md` (Writing) and the continue-duke-recomp skill forbid user
  quotes, autonomy framing and machine names, commit messages included.
- Guard: `scripts/ci/check_repo.py` rejects attributed user quotes (`User:`,
  `(user: ...)`, `accepted <date>:`, `Note N (` followed by a quote, quoted
  closeout phrases) and, when an untracked local list exists
  (`~/.config/dnttk/private-names` or `DNTTK_PRIVATE_NAMES`), private machine
  names.
- Not changed: Git history. Earlier commit messages and file versions keep
  the old wording; a history rewrite was offered and not selected.
- Evidence: whole-file multi-line quote scan clean; dev build OK; Python 294
  OK (2 skipped); CI runtime tests OK; `check_jobs.py` and `check_repo.py` OK.

### D68 - Ctrl+C clears the console

**Status: Done (user-accepted 2026-11-30). Dependencies: none.** The user asked
for Ctrl+C in the backtick console to clear the command line instead of
copying, with copy kept on the other shortcuts.

Work log, 2026-11-29. Framework (`main.cpp`, the console key handler): plain
Ctrl+C clears the command line and any selection, as a terminal abandons a
line; Ctrl+Shift+C and Ctrl+Insert still copy the selection, else the line.
Shift+Insert stays paste (with Ctrl+V, Ctrl+Shift+V and right-click), as it is
in desktop text fields and in the console's own help; making it copy instead
is a one-line change if wanted. The console's `help` paste line and the
manual (console keys) say so. Framework patch exported; a pristine pinned
checkout plus the patch matched all 90 changed files. Not exercised live (the
test input cannot type into the console); the player's check is the test.

### D69 - US English spelling sweep

**Status: Done (user-accepted 2026-12-02; [note 595](../documentation/595-d69-us-english.md)). Dependencies: none.** Intake
2026-12-02. All project text uses US English: it is the common language of
the players and the game's country of origin. The user noticed British
spellings, for example COLOURED in the GAMEPLAY > SCREEN FLASHES description.

Scope: every player-facing string first (menu labels, values and
descriptions, prompts, notices and toasts, console help and replies, launcher
and `run.py` output), then the repository (README, GAME_MANUAL, documentation,
job board and job files, code comments, test names and messages). Typical
pairs: color / color, behavior / behavior, center / center, gray / gray,
organize / organize, -ise / -ize verbs, traveled / traveled, meter / meter.

Rules: change wording only, never behavior. Identifiers, environment
variables, profile keys, console command names and saved setting values stay
as they are unless a rename is separately agreed with migration (for example
`centre` or `colour` in a key a profile stores); list any such candidates
instead of renaming them. Text drawn with the game's own font must still fit
its row and the two description lines (check the changed menu rows in game).
Leave original game text from the disc, quotations of other works and
third-party names untouched. Dated logs record history: correct spelling in
them, never their content.

Acceptance: a searchable list of the British spellings found and what each
became; menus checked in game where text changed; `check_jobs.py`,
`check_repo.py` and the unit tests pass. Optionally a small guard in
`scripts/ci/check_repo.py` for common British spellings in player-facing
strings, if the user wants one.

Work log, 2026-12-02. Implemented; Needs playtest (user review). A
token-for-token converter (explicit British to US word list, no blanket -ise
rule, so advertise, surprise, cancellation and analyses stay) ran over every
tracked text file: Markdown prose outside code spans, fences, URLs, paths and
link targets (heading anchors converted with their headings, link fragments
checked before and after: no new broken link), and comments and string
literals in code. Anything with an underscore or camelCase is an identifier and
stayed; a keep list covers aliases, data keys, environment values and
historical lines. Framework: only the lines the accepted patch adds, patch
exported and verified on a clean pinned checkout (105 files identical, 83
spelling-only lines). 3133 words in 444 files.

Player-facing changes: the console `level` reply (Traveling to), the level
select refusal (unrecognized game code), `light` usage and `lamp` help (color;
the `lamp colour` alias keeps its name), `run.py` cancel and help text, and
stderr diagnostics. No menu row changed: D19AE had already rewritten
`COLOURED`. `performance_audit.py` accepts both spellings of the travel reply;
the console syntax test mask is one character shorter.

Evidence: dev build; Python unit tests OK (2 skipped); native tests aim,
console syntax, controls (owned EXE and guard fixture), font, gas, inventory,
loading, music, scene and sky pass; check_jobs and check_repo pass. Live,
offscreen with a private profile and fresh cards: `level 3` replied
`Traveling to 3 GOLD AND GUNS...` and arrived; `light` and `lamp` help show
the new text.

Kept and listed as rename candidates in note 595: `DNTTK_JEWEL_COLOURS`,
`DNTTK_KEYCARD_COLOURS`, `DNTTK_NORMALISE_EQUIV`, the value
`DNTTK_AIM_CROSSHAIR_ENEMY=centre`, the `lamp colour` alias, file names
(`jewel_colours.inc`, `keycard_colours.inc`, notes 318, 500, 501), the
`colour_of` items key and code identifiers. The optional check_repo guard is
not added; it waits for the user's choice.

Work log, 2026-12-02 (closeout). User accepted. The rule is now enforced:
`scripts/ci/check_spelling.py` reads every tracked text file (prose outside
code spans, fences, URLs and paths; comments and strings in code; the lines
the framework patch adds) and reports British words with the US spelling.
`check_repo.py` runs it, so CI's hygiene job and the local pre-commit check
both fail on a new British spelling. Kept names and history are listed in
`scripts/ci/spelling-allow.txt`. `recomp/tests/local/test_us_spelling.py`
pins the word forms, the contexts and the whole-repository pass. AGENTS.md,
the continue skill and the Cursor writing rule state the rule, including US
English in replies to the user.


### D70 - Level map on Tab (automap)

**Status: Done (user-accepted 2026-12-04; closed out; [note 612](../documentation/612-d70-automap.md)). Dependencies: D61 (level atlas, note 559).**
A Modernized level map on Tab (reserved for a future game action, GAME_MANUAL),
modeled on Duke Nukem 3D's automap in EDuke32: the first press shows a line
(wireframe) map of the level around Duke, the next press a filled map with
the floors painted in their textures, the next closes it. Duke 3D does room
over room by showing the layer Duke is on (upstairs, downstairs, underwater)
through its sector and portal structure; Time to Kill should do the same with
its own rooms. The map reveals as the player explores, and a `dnshowmap`
cheat (Duke 3D's name) reveals the whole level at once.

Research first, report before code:

- Whether the data supports it. Time to Kill is a polygon world, not Build's
  2D sectors, but D61 already reads every room's box, floors, portals,
  objects and locks from live RAM and draws top-down SVGs
  (`recomp/tools/local/level_atlas.py`, note 559). Find what gives clean map
  lines (floor polygon outlines, room boxes, portal edges, the host world
  geometry the Polymorph renderer draws) and the floor textures for the
  filled view.
- Room over room: how to pick the layer to show from Duke's room, floor
  height and portals, including water and stacked rooms.
- Revealing: which rooms count as seen (entered, or drawn on screen), how the
  reveal state is kept per level and in saves and savestates, and that
  `dnshowmap` follows the cheat rules (D60).
- Whether the original game has any map of its own to reuse or respect.

Then a private design artifact showing how the map would look (both modes,
player arrow, revealed and hidden parts, a stacked-room case) on real atlas
data from one or two levels, for the user to approve before implementation.

Acceptance: the research and the design are approved; then Tab cycles off,
line map and filled map in every campaign level, the layer follows Duke
through stacked rooms, unexplored parts stay hidden until seen, `dnshowmap`
reveals the whole level, at the player's frame rate; Vanilla unchanged.

Design by the user (2026-12-04), which replaces the design-artifact step: Tab
once shows the lines over the live view with Duke's own sprite at the center
in place of the crosshair; Tab again the full colored, textured map in which
Duke keeps playing (GTA 1 and 2 style) and the 3D view is not shown; Tab a
third time closes it; Escape at either map closes it and the next Tab brings
that map back; Minus and Equals zoom. Deep research on EDuke32's map and a
wide survey of maps in true 3D games first. No per-level map data: any level
in the game's room format, custom maps included, must get its map the way
Duke 3D's does from any map's sectors (user advice, 2026-12-04).

Work log:

- 2026-12-04: research (note 612): EDuke32's overhead map read in its source
  (modes, Escape memory, zoom rate, lines, reveal, the player tile, no 3D view
  in the full map) and a survey of 3D-game maps (UZDoom's textured and
  overlay maps and stacked-floor rule, layer maps, GTA's top-down view).
  Built: `automap_build.cpp` builds floors and Duke 3D lines (wall, ledge,
  step, frontier) from the room meshes in RAM at every level start on a
  worker thread (2.3-11.5 ms, all 21 selectable levels; nothing per level is
  stored); `automap.cpp` samples Duke once a game frame and interpolates at
  each present, keeps EDuke32's explored rooms (Duke's room and its open
  portals' rooms), the save sidecar line, `dnshowmap` and the full map's
  frame that keeps only bucket 0 (the HUD) at the status bar's link-up
  `0x8001fc44`; the presenter's `gl_draw_automap` (framework) draws the floors
  as the primitive shader samples VRAM, seen from above with the story cut
  1600 over Duke's floor and depth-cued lower floors, antialiased lines and
  Duke's original top-down sprite (`draw_automap_duke.py`, four walk frames);
  `pc_input.cpp` takes Tab, Escape and the HUD keys as zoom (EDuke32's rate).
  Evidence (note 612): synthetic builder test; every selectable level; the
  map not mirrored against the 3D view; a three-story PIG FACTORY stack
  shows one story at a time; real X key events for Tab, Escape and zoom;
  exploring, save and load of the explored rooms, `dnshowmap`, a death with
  the full map up; 240 of 240 presents moved the map in 4 s; on the real
  display at 180 Hz 181 map presents a second, GPU 28% off, 29% lines, 14%
  full map; Vanilla unchanged. Limits: no gamepad button, no follow/scroll
  toggle, objects not drawn, Classic not run. Next: the user's play on the
  real display.
- 2026-12-04: Playtest report: brief flashes of the 3D view under the full
  map while moving. Reproduced on the real display at 180 Hz with a
  developer probe (`DNTTK_AUTOMAP_PROBE`, framework: counts picture pixels
  that are not the clear color in the middle band and saves the frames). Four
  causes, all fixed. (1) Ordering slot 0, which the full map keeps for the
  HUD, also holds anything nearer than 32 units (the floor under Duke, a wall
  brushed past, muzzle flashes, smoke, blood); a packet dump showed every
  HUD piece (status boxes, ammo icon and its texture load, item box, pickup
  messages) on texture page 15, so that slot now keeps only page-15 textured
  polygons and non-drawing commands. Cutting by draw order first dropped the
  ammo icon, which is drawn before the status bar routine `0x8008ba30`.
  (2) The full-map request compared millisecond stamps from the presenter and
  the game thread unsigned, so a stamp 1 ms ahead read as stale and the game
  drew one frame with its world; the same for the HUD-kept stamp; both
  signed now. (3) The picture trails the game by a few frames: opening, the
  previous map stays up until six game frames have dropped the world (about
  0.2 s), and the presenter's composite also checks an 8x6 grid of the
  picture each present and covers a picture that still shows the world.
  (4) Closing, the fading map is laid over the whole picture, since the world
  returns at once. Real display, 180 Hz, walking with turns, strafes, jumps
  and fire plus four open/close cycles: two flashes before; after, 0 leaks in
  4860 full-map presents over two runs, and no presents covered. The HUD
  flicker the user saw in one test run was the stale-stamp fallback hiding the
  HUD; gone with (2). Lab: Tab, Escape and resume, items, pickup message and
  ammo icon kept; unit tests, job and repository checks pass; framework patch
  re-exported and applies to the pinned clean commit.
- 2026-12-04: The user played the map with the Classic renderer and with
  Polymorph; both work. The Classic limit is cleared. Still Needs playtest
  (the user's notes to come).
- 2026-12-04: User accepted: the map is complete and fully playable. Done,
  closed out. The remaining limits stay as they are (no gamepad button,
  objects not drawn, hidden while paused); follow mode is D70A and a
  pre-rendered Duke sprite is D70B.

### D70A - Automap follow mode (F)

**Status: Done (user-accepted 2026-12-04; closed out; [note 612](../documentation/612-d70-automap.md)). Dependencies: D70.**
Source: the user's playtest notes on 2026-12-04, during D70.

User, 2026-12-04: with the automap faithful to EDuke32, follow mode is the
next step: F in the map should work, look and feel exactly as in Duke 3D,
with its message at the top of the screen (FOLLOW MODE ON / FOLLOW MODE
OFF). Research (EDuke32 source, brief): `gamefunc_Map_Follow_Mode` toggles
`ud.scrollmode` while a map is up (`game.cpp:4744-4755`), storing Duke's
position and angle as the map's; in scroll mode Duke's movement and turning
input moves and turns the map (`ud.folfvel/folsvel/folavel`,
`player.cpp:3476-3487`, applied in `screens.cpp:1107-1118`) and Duke stands
still; the message is quote 83 plus `scrollmode` (check the quote text and
which message each state shows). Work: the toggle, the free map, Duke held
still, the message in the game's own quote style, reset rules (Tab, Escape,
level start) as EDuke32. Acceptance: side by side with EDuke32, the same
behavior and messages.

Work log:

- 2026-12-04: implemented (note 612, D70A section). EDuke32's source read
  for the toggle, the input it takes, the per-frame scroll and turn, the
  hidden player marker, the quotes (83 FOLLOW MODE OFF, 84 FOLLOW MODE ON,
  shown as `83 + scrollmode`, so the first F reads FOLLOW MODE ON) and the
  reset rules (Escape clears it; Tab and level changes keep it).
  `pc_input.cpp`: F (fixed, outside the bindable keys) with a map up toggles,
  with the centered notice; in scroll mode `action_down` withholds the
  movement and turn actions from every reader, the frame's movement and look
  are zeroed and the look total is held (the camera stays), and the movement,
  turn keys and look motion go to the map; the test word `f`.
  `automap.cpp`: the free map starts at Duke's view position and facing and
  moves in real time at Duke's run pace (2930 units a second, half walking;
  EDuke32's per-frame scroll equals Duke's own speed at 60 frames a second),
  turning at an eighth of the camera's key and mouse turn; no Duke sprite in
  scroll mode; a new level starts it on Duke; console `automap follow`,
  `DNTTK_AUTOMAP_SCROLL` and the state line's `scroll` fields. No framework
  change. Evidence, offscreen on levels 0 and 1 (private settings copy and
  cards; the player's files unchanged): each check in note 612 as intended
  (Duke and camera hold, map moves 1465 / 2932 units a second walking /
  running, 9 degrees for a 1 s turn key, messages, Escape / Tab / level
  rules, screenshots of both maps). `ttk-input-test` has a D70A group; unit
  tests 321 OK. The pre-existing `ttk-controls-test` link failure (no
  `input_automap_toggle_reveal` stub since D70) got the stub; that test
  still stops at an older fixture assertion (line 655) on the clean tree
  too. Limits: a level change keeps the mode but recenters (EDuke32 keeps
  the old level's coordinates); EDuke32's scroll speed grows with its frame
  rate, ours is fixed in real time. Next: the user's side-by-side play.
- 2026-12-04: User accepted: follow mode works. Done, closed out.

### D70B - Automap Duke sprite: pre-rendered 90s look

**Status: Done (user-accepted 2026-12-05; closed out). Dependencies: D70.**
Source: the user's playtest notes on 2026-12-04, during D70.

User, 2026-12-04: the cartoon top-down Duke made for D70 is a good stand-in
but does not fit Duke Nukem's look; the ideal is EDuke32's player tile: a
pre-rendered sprite with a 90s Silicon Graphics feel. Idea: pose the game's
real Duke model and render him from above, which raises the costumes
(sprites per costume, or only the regular outfit, the end-game version of the
stand-in). Treat the result as original, transformative art, as earlier
icons made from screenshots were (described as an original TTK-style
piece); confirm the approach with the user before publishing.
Work: options artifact (a render of the posed model; a painted pre-render
look), four walk frames like D70's, a decision on costumes. Acceptance: new
frames in `assets/ui/automap/` and the include, the user's pick in game.

Work log, 2026-12-05 (In progress, concept 1):
- Reference (local only): EDuke32's APLAYERTOP tiles 1400-1403 are 31 px
  wide and 38-48 px tall, seen from above with a slight perspective: a round
  blond head, armored shoulders, the gun forward, the legs peeking behind on
  alternate frames; drawn with `APLAYERTOP + ((totalclock >> 4) & 3)` while
  moving (`screens.cpp`).
- Concept 1 (`recomp/analysis/d70b`, local): `ttk_anim.py blender-export`
  of Duke's model (hierarchy 1) with animations 10, 72, 74, 76. The walk is
  two half-cycle clips, 72 (left leg leads) then 74 (right leg leads), 150
  ticks each; 76 / 78 are the run. Pose: legs and chest from 72 / 74, the
  right arm from animation 10 (aim), the left arm in its rest pose (forward);
  a simple original low-poly pistol parented to the right hand (`j07_r15`).
  Cycles, smooth shading, linear texels, Standard view transform, a key and a
  rim light; perspective camera (70 mm, 1600 units) tilted 15 degrees behind
  vertical, so the torso hides the leading leg and the trailing leg shows on
  the stride frames. Frames: 72 at tick 54, 72 at 145, 74 at 72, 74 at 145.
  `spriteize.py`: box filter to 64x64, premultiplied over near-black and keyed
  at alpha 96 (hard edges, a dark fringe), a little contrast and saturation,
  one 48-color median-cut palette for the four frames, no dither.
- The figure fills the 64x64 canvas from pistol to trailing foot (about
  30 x 58 px); shown on the map at 1.35x the stand-in's draw size so the
  shoulders match. A soft-halo variant is shown too.
- Private review artifact: concept on the D70 full map (animated), the four
  frames, stand-in against concept, how a frame is made. Waiting on the
  user's review: the look, halo, draw size, costumes. Nothing in the game or
  the repository's assets changed yet.
- Review, 2026-12-05: the user chose concept 1 with the soft halo. The
  jeans looked gray-green in the page's map mock-up only: the animated GIF
  held 256 colors for the whole scene and the grass took them (1242 blue
  pixels in the full-color still, 0 in the GIF). The mock-ups are full-color
  animated PNGs now; the sprite frames were never affected.

Work log, 2026-12-05 (Needs playtest), note 612 (D70B section):
- In game, replacing the D70 stand-in: `tools/local/render_automap_duke.py`
  (new; the cartoon generator `draw_automap_duke.py` is retired) exports the
  rig with `ttk_anim.py`, renders in Blender (`automap_duke_blender.py`, the
  concept's pose, pistol, lights and camera) and finishes the frames: 80x80
  canvas with the figure at 64 texels (a clear border, so the halo is never
  cut), 48 shared colors, hard keyed edges, the soft halo baked in. Frame 0
  is the crossing pose (standing still); the cycle runs crossing, right
  stride, crossing, left stride. A second run writes identical bytes.
- `automap.cpp`: the sprite's square is 1519 units (1.35 times the stand-in's
  scale for the larger canvas), clamped to 8.4-27 percent of the picture's
  half height.
- Evidence: the PNGs and `automap_duke_art.inc` match (`test_ui_art`);
  offscreen on the real GPU with a private profile and cards: the lines map
  and the full map show the standing frame, zooming in enlarges it, walking
  cycles the four frames; screenshots in `recomp/analysis/d70b/game/shots`
  (local).
- Not yet: costumes (one render per outfit with the same setup); whether the
  retail-derived frames are committed as an original TTK-style piece waits on
  the user.
- In-game look, 2026-12-05: the user found the sprite soft against the map's
  nearest-sampled floors. The framework drew it with linear filtering; it now
  samples nearest (`gpu_gl_renderer.c`, runtime patch re-exported and checked
  against the pinned framework). Same views re-shot: crisp texels like the
  floors and the artifact's frames.

- Revision, 2026-12-05, after the user's look: the legs reach out less (the
  user compared EDuke32's tile, where only the feet peek out) and the jeans
  are a bolder blue. `automap_duke_blender.py` blends the leg bones from the
  crossing pose toward the walk at 40 percent (a sweep of stride and tilt
  against EDuke32's tiles chose 40 percent at 15 degrees);
  `render_automap_duke.py` lifts blue-leaning pixels (saturation 1.6, 12
  percent lighter). Regenerated, rebuilt and re-shot in game
  (`recomp/analysis/d70b/v1_vs_v2.png`, local); the artifact shows both.

- Second revision, 2026-12-05: in the first revision the user saw Duke's
  left leg missing. The blend pulled every frame toward one crossing pose
  with the right foot behind, so only the right foot ever trailed (measured
  foot positions). Now the stride shrinks about its middle (each frame
  blended toward the mean of itself and the same step on the other leg) at
  70 percent, frames a quarter cycle apart (ticks 151, 226, 0, 75): the
  standing frame is compact and each boot trails once. Regenerated, rebuilt,
  re-shot in game (`recomp/analysis/d70b/v1_v2_v3.png`, local); the artifact
  shows all three builds.

- Third pass, 2026-12-05: the user found the legs oddly close together. Each
  hip now turns 7 degrees outward about Duke's forward axis after the walk
  pose (feet about 11 texels apart, was 4; 4 / 7 / 10 degrees studied), so
  each trailing boot shows on its own side. Regenerated, rebuilt, re-shot
  (`recomp/analysis/d70b/v3_v4.png`, local); the artifact shows four builds.

- The user chose the third pass (the wider stance); it is the build in game.

Work log, 2026-12-05 (Needs playtest), every costume, [note 614](../documentation/614-d70b-automap-sprite-method.md):
- The method is locked (the user accepted the look) and specified in note 614
  as a recipe for new characters: model, pose (walk 72 / 74 at 70 percent
  about the middle, hips 7 degrees out, aim 10, frames at ticks 151, 226, 0,
  75), camera, lights, finish, canvas, and the decision log.
- Costumes: Duke is hierarchy 1 in every level group, DB00-DB31 in `/D0`-`/D3`
  (`ttk_anim.py` read only `/D0` before; fixed). Five costumes: modern (DB00),
  Old West (DB01), medieval (DB06), Roman (DB10), Commando (DB13, the hidden
  Modern 4). `render_automap_duke.py` renders all five with the same settings
  (`--costume` for one) into `duke-COSTUME-N.png`; the modern sheet is byte
  for byte the accepted one. The Blender side now finds bones by animation
  joint id (the costumes order joints differently).
- Each level's costume is built from the disc: the tool hashes every group's
  Duke meshes and matches them to the five (`costumes.json`,
  `k_duke_costume_of_level`): modern 0, 5, 9, 14-26, 29-31; Old West 1-4, 27;
  medieval 6-8, 28; Roman 10-12; Commando 13, as note 560 found. The
  automap picks the sheet by level (`automap.cpp`; one sprite generation per
  costume, so the texture swaps).
- Evidence: `test_ui_art` (the include matches the PNGs and the table; every
  frame framed; walk frames differ; every level has a known costume, eras
  checked); in game (offscreen, real GPU, private profile and cards) levels 0,
  1, 6, 10 and 13 (`goto 13`) each show their costume standing and walking
  (`recomp/analysis/d70b/ingame_costumes.png`, local). The artifact shows
  every costume.

Closeout, 2026-12-05: User accepted. Done.

### D70C - Automap story follows Duke in flight

**Status: Done (user-accepted 2026-12-05; closed out). Dependencies: D70.**
Source: the user's play on 2026-12-05 (the user's savestate slot 6): with the
full map open, Duke flew the jetpack up and forward into the tunnel ahead;
the tunnel's floor did not appear on the map until he landed on it.

Work: while Duke is airborne (jetpack, long falls and jumps), the map shows
the story he is over or nearest, so a floor he flies into appears at once.
The exact rule is part of the job: for example the highest floor face of the
built map under Duke's position and below his feet, held with some hysteresis
so the map does not flicker over stairs, ledges or gaps, and returning to the
game's own support height once he lands.

Research, 2026-12-05 (CODE, MEASURED; no implementation):
- The story cut (`automap.cpp`) is Duke's cached support height
  `player+0x1c8` minus 1600 units, smoothed; floors above the cut are clipped.
  The fallback to Duke's own height applies only when the support is more
  than 8000 units from him.
- `+0x1c8` is the support height cached at landing (the floor attach code,
  notes on D08Q / D08Y). Measured on a fresh game with the jetpack (private
  profile and cards, `dninventory`, `act=jetpack`, Space): on the ground y
  -9731, support -9216; jetpack lit and rising to y -15968, the support stayed
  -9216 throughout. So in flight the cut stays 1600 units over the takeoff
  floor and a higher floor is clipped until he lands, which is what the user
  saw.
- Explored rooms come from Duke's room `player+0x2e` and its open portals.
  In that run Duke rose straight up (room 2 throughout); whether `+0x2e`
  updates while flying forward into another room is still to be checked.
- Test plan: the user's slot 6 scene (a copy, never the player's own files),
  or a spawned jetpack with `dnkroz` for fuel; the map open in the full view
  while flying up and forward into a raised tunnel; walking and jumping on
  stairs must not change the story; Vanilla unchanged.

Acceptance: flying into the raised tunnel shows its floor on the map before
landing; walking, stairs, lifts and ordinary jumps show the map as now.

Work log, 2026-12-05 (Needs playtest): implemented
([note 612](../documentation/612-d70-automap.md#d70c---the-story-follows-duke-in-flight)).
- `automap_floor_under` (`automap_build.cpp`): the highest floor of the
  built map under a point and not above a height; covered by
  `ttk-automap-test` on the synthetic level.
- `story_ground` (`automap.cpp`): while Duke's feet are more than 128 from
  the cached support, the floor under him is the story when it is more than
  a stair over the support, or once he is a whole story under it; held
  350 ms over gaps, ended by a new support (landing); its room is marked
  explored. The cut target is never under his feet, so a floor below his
  feet shows from a tunnel mouth.
- Room `+0x2e` does update in flight (room 47 to 58 entering the tunnel).
- Evidence (offscreen, real GPU, private profile, cards and slot copies;
  `recomp/analysis/d70c`, local): on the reported scene (level 0, the
  user's slot 6 copy) the tunnel shows from the mouth and through the flight
  (story -8192, support -6144), matched before/after shots in
  `research/before-after/d70c`; fuel out over the tunnel lands with no jump
  in the story; running off the 2048 edge switches to the lower floor just
  before landing; 78 samples of standing, running and backward jumps and
  138 of walking, running and jumping on the level 0 spiral stairs gave 0
  flight starts (jumps rise at most 1068); lines mode shows the tunnel;
  Vanilla refuses the map. 322 local tests pass.
- Limits: no lift was found in a spawnable spot; by construction the rule
  cannot fire while Duke stands on his support.

Closed out, 2026-12-05: User accepted. Done.


### D70D - Automap Duke always faces up

**Status: Done (user-accepted 2026-12-05). Dependencies: D70B.**
Source: the user's side-by-side comparison with EDuke32 on 2026-12-05. In
Duke 3D only the map moves and the player's sprite always faces up; here,
when the view turned, Duke's sprite turned a moment later toward the new
direction, and the turned sprite showed stair-stepped edges.

Work: draw Duke's own sprite on the automap (lines and full map) unturned,
facing screen up at all times, while the map keeps turning with the view.
Follow mode (no Duke drawn) and Vanilla (no map) are unchanged.

Acceptance: turning with the mouse, keys or stick while a map is up turns
only the map; Duke's sprite never rotates.

Work log, 2026-12-05 (Needs playtest):
- Cause (CODE): `automap.cpp` drew the sprite at Duke's body heading
  (`player+0x1c`) minus the view's yaw. With the modern camera the view
  turns at once and the body follows it late, so the sprite turned after
  each view turn; the rotated nearest-texel sprite stair-stepped.
- EDuke32 (CODE, `research/eduke32/source/duke3d/src/screens.cpp:592-597`):
  `G_DrawOverheadMap` sets `daang = 0` for the viewed player, so Duke 3D
  never turns him.
- Change: `duke_angle` is 0; the heading sample is removed. The presenter's
  rotation stays general (identity at 0).
- Evidence (offscreen, the real GPU, private profile and cards;
  `recomp/analysis/d70d`, local): full map, zoomed, right arrow held 0.35 s
  three times and walking while turning. Before: the sprite tilts mid-turn
  and while walking and turning; after: upright in every shot while the
  map turns. Matched crops in `research/before-after/d70d` (local).
- Limits: judged offscreen; the feel of turning with the mouse at 180 Hz is
  for the playtest.

Accepted, 2026-12-05: User accepted. Done.

### D70E - Automap follow mode mouse turn at display rate

**Status: Done (user-accepted 2026-12-05). Dependencies: D70A.**
Source: the user's play on 2026-12-05: in follow mode (F) turning the free
map with the mouse showed a slight dip in smoothness, not seen when the map
follows Duke.

Work: the free map's mouse turn is drawn at the display rate like the
camera's, with no held or doubled presents while the mouse moves.

Acceptance: a steady mouse turn in follow mode turns the map by an even
step at every present at 180 Hz; keys, stick, scroll movement and the
following map unchanged; Vanilla unchanged (no map).

Work log, 2026-12-05 (Needs playtest):
- Cause (CODE, MEASURED): follow mode turned the map only by the counts
  `input_frame` had collected (`automap_turn_counts`), and mouse motion
  reaches them only with the runtime's event pump, once per guest field.
  At 180 Hz two of three presents drew the same turn and the third jumped.
  The following map uses `late_view`, whose `input_live_look` peeks the OS
  queue at the present, so it never showed this.
- Change: `input_automap_pending_turn_counts` (`pc_input.cpp`) returns the
  motion delivered but not yet taken (the pump's unconsumed counts and the
  peeked queue, honoring `DNTTK_LATE_PEEK`); `automap.cpp` draws the free
  map's turn with it added. Only the taken counts are committed, so nothing
  counts twice. The `automap` console line gains `mouse N held N max D`
  (presents of a mouse turn, those that repeated the last turn, the largest
  step in degrees).
- Test hook: steer word `mousems=N` pushes real motion events of N counts
  each millisecond from a side thread (`documentation/10-tooling.md`).
- Evidence (offscreen, the real GPU, 180 Hz, private profile, cards and slot
  copy; `recomp/analysis/d70d/mouse.py`, local): full map, follow mode,
  `mousems=3` for 3 s. With `DNTTK_LATE_PEEK=0` (the old path): 361 of 541
  presents held (66.7%), largest step 1.13 degrees. With the change: 0 of
  540 held, largest step 0.27 degrees; 179.6 presents/s.
- Limits: measured with synthetic 1 kHz events; the feel with the real
  mouse at 180 Hz is for the playtest.

Accepted, 2026-12-05: User accepted. Done.

### D70F - Automap Duke sized by height as in Duke 3D

**Status: Done (user-accepted 2026-12-05). Dependencies: D70B.**
Source: the user's side-by-side comparison with EDuke32 on 2026-12-05. In
Duke 3D the player's map sprite grows in a jump, shrinks crouched and is at
its largest on the jetpack; here it kept one size.

Work: research EDuke32's rule and give the automap Duke the same sizes.

Acceptance: crouching shrinks Duke on the map, a jump grows him and he
returns on landing, the jetpack grows him up to a cap; standing, walking
and the zoom behave as before; follow mode and Vanilla unchanged.

Work log, 2026-12-05 (Needs playtest):
- EDuke32 (CODE, `research/eduke32/source/duke3d/src`): `screens.cpp`
  `G_DrawOverheadMap` draws the player at scale `zoom * (yrepeat +
  max(0, truefz - pos.z) >> 8)`, clamped to 22000..131072. With yrepeat 36
  (`premap.cpp`), the standing eye `floorzoffset` 40 << 8, the crouch's
  2816 a tic against the floor's halving (eye settles 18 << 8 up), the jump
  impulse and gravity 256 (`player.cpp`, simulated): crouched 0.71 of
  standing, a jump peaks at 1.76, and the jetpack climbs to the cap, 2.25
  of standing at the default zoom 768. The cap, not the jump height, is the
  jetpack's size.
- Change (`automap.cpp`): the sample records the crouch (animations 176,
  178-184, `crouch.inc`); at the present the crouch is eased (Duke 3D halves
  the gap a tic, 48 ms) and Duke's eye over the floor under him is Duke's
  797-unit standing eye (`earthquake.inc`), times 0.45 crouched, plus his
  feet's height over that floor (D70C's story floor in flight). The size is
  the D70B standing size times `(36 + 40 * eye / 797) / 76`, kept within
  EDuke32's cap and floor scaled to the default zoom (or the standing size
  where the D70B limits already pass them). The `automap` console line
  shows `size` and `crouch`.
- Evidence (offscreen, the real GPU, private profile, cards and slot copy;
  `recomp/analysis/d70d/size.py`, local): level 0 start: standing 1.00,
  crouched 0.711 (eased), back to 1.00 standing up, a standing jump peaking
  at 1.705 and back to 1.00 on landing, the jetpack climb to y -15993 over
  support -9216 gives 5.14, drawn at the cap (2.25). Slot 6 copy: the same
  standing and crouch, a jump 1.53, a jetpack under a low ceiling 1.49.
  Crops in `research/before-after/d70f` (local).
- Limits: as in Duke 3D, deep water or a high ladder also grows him (height
  over the floor under him).
- Follow-up, same day (the user's review): Duke's legs kept walking on the
  jetpack. EDuke32 (`screens.cpp`) plays the walk frames only while `xvel >
  16 && on_ground`, else the first frame (`APLAYERTOP`), so they hold in a
  jump too. `automap.cpp` now walks the frames only while Duke's feet are
  less than 128 over the floor under him (crouched they sit lower). Measured
  (`recomp/analysis/d70d/frames.py`, local; level 0): walking frames 0-2;
  a running jump frame 0 throughout while over 200 up; the jetpack flying
  about 7000 units forward frame 0 throughout. The `automap` line shows
  `frame`.

Accepted, 2026-12-05: User accepted. Done.

### D70G - Automap Duke lit by the game's light

**Status: Done (user-accepted 2026-12-05). Dependencies: D70B.**
Source: the user's side-by-side comparison with EDuke32 on 2026-12-05. In
Duke 3D the player's map sprite darkens and brightens with the area he is
in; the TIME TO KILL automap Duke is always fully lit.

Work: give the automap Duke a simple response to the game's own lighting at
almost no cost (Duke 3D's is one shade value per sector). Not the relit
lighting (D41): no light gathering for the sprite. The approach is
researched first and discussed with the user before implementation.

Acceptance: the map Duke is darker in dark areas and lit in bright ones,
following the game's own light; no measurable cost; follow mode and
Vanilla unchanged.

Research, 2026-12-05 (CODE, MEASURED):
- EDuke32: `actors.cpp` eases the player sprite's `shade` toward his
  sector's floor shade (the ceiling shade under a parallax sky) with
  `logapproach` (half the gap a tic, `build.h`); `screens.cpp`
  `G_DrawOverheadMap` draws the map sprite with that shade.
- TIME TO KILL: Duke's model draw starts from the native brightness byte
  `player+0x1b` (notes 247, 413; the first-person weapon and bio-mask use it),
  128 his painted colors. Measured while running: level 0 outdoors 146-187,
  81 in shade; the slot 6 copy 147 down to 35 turning into the dark; level 6
  50-67, 180 under a lamp; level 10 35-135. It varies smoothly along his path
  (finer than a sector), gray only (no gas tint), and includes no relit (D41)
  light.
- The user chose: darken only (capped at 1.0), no minimum, both map modes.

Work log, 2026-12-05 (Needs playtest):
- `automap.cpp`: the sample reads `player+0x1b` / 128 capped at 1; the
  present eases it with a 48 ms constant (EDuke32's halving a tic at 30 Hz)
  into `duke_light`; the `automap` line shows `light`.
- Framework (`ttk_automap.h` `duke_light`; `gpu_gl_renderer.c` sprite
  shader `u_light`): the sprite's color times the light. Runtime patch
  exported; it applies cleanly to the pinned framework.
- Evidence (offscreen, the real GPU, private profile, cards and slot copy;
  `recomp/analysis/d70d/lightshots.py`, local): level 0 start byte 165,
  light 1.0; level 6 byte 67, 0.52; level 10 byte 39, 0.31; in both the full
  map and lines mode. Running through level 6's lamp: 0.52, 0.82, 0.97, 1.0,
  then 0.55, 0.40, 0.39 leaving it, without steps. Crops in
  `research/before-after/d70g` (local).
- Limits: the game's light on Duke and the map floor's vertex colors are
  separate; at the level 10 start the floor is drawn brighter than Duke
  (0.31). Judged offscreen; the look is for the playtest.

Accepted, 2026-12-05: User accepted. Done.

### D70H - Idle automap Duke holds his size

**Status: Done (user-accepted 2026-12-05). Dependencies: D70F.**
Source: the user's play on 2026-12-05: standing idle with the map up, Duke's
sprite swelled in and out by about a pixel.

Acceptance: an idle Duke's map sprite holds one size; crouch, jumps and the
jetpack size as in D70F.

Work log, 2026-12-05 (Needs playtest):
- Cause (MEASURED, `recomp/analysis/d70d/idle.py`, local; level 0 start,
  6 s idle): Duke's origin y breathes between -9731 and -9713 (support
  -9216), so his feet reach up to about 10 over the floor and D70F's size
  counted it: 1.000 to 1.007 (8 distinct values). Frame, light and crouch
  stayed constant.
- Change (`automap.cpp`): the height over the floor counts past a 64-unit
  band. Duke 3D's standing eye does not move, so its size never breathes.
- Evidence (offscreen, real GPU, private profile, cards and slot copy): idle
  size 1.000 in every sample while y still breathes; crouched 0.711; a
  standing jump peaks at 1.663 (was 1.705; Duke 3D 1.76); the jetpack still
  reaches the cap; walking frames 0-2, jump and jetpack frame 0.

Accepted, 2026-12-05: User accepted. Done.

### D70I - Automap level name at the message size

**Status: Done (user-accepted 2026-12-05). Dependencies: D70.**
Source: the user's play on 2026-12-05 (1920x1080): the level name at the bottom
left of the full map was much larger than the message at the top of the
screen (FOLLOW MODE ON and the pickup messages); the user asked for a smaller
size matching the message.

Work log, 2026-12-05 (Needs playtest):
- Cause (CODE): the caption (TTK Medium Italic, the LEVEL STATS fonts, 11
  lines) was drawn at 0.75 of the game's screen pixels, height / 240 * 0.75:
  3.375x at 1080. The top message (TTK Big Italic, 17 lines) is drawn at a
  whole scale, half the overlay's (`(height / 480) / 2`, at least 1x): 1x at
  1080.
- Change (`gpu_gl_renderer.c`, runtime patch exported and checked against
  the pinned framework): the caption is drawn at 1.5 times the message's
  whole scale, so its letters stand as tall as the message's at any window
  size (1.5x at 1080). Its place is unchanged.
- Considered and dropped in the same session: keeping LEVEL STATS on the full
  map with the caption over them. EDuke32 hides its stats there
  (`screens.cpp`: `ud.overhead_on != 2`), and the user chose to keep that.
- Evidence (offscreen, real GPU, private profile, cards and slot copy;
  `recomp/analysis/d70d/caption.py`, local): with FOLLOW MODE ON at the top,
  the caption's letters match the message's height (about 13 pixels each at
  576 lines); before/after crops in `research/before-after/d70i` (local).

Accepted, 2026-12-05: User accepted. Done.

### D70J - Full automap appears at once

**Status: Done (user-accepted 2026-12-16; closed out; [note 612](../documentation/612-d70-automap.md#d70j---the-full-map-appears-at-once)). Dependency: D70 (note 612).**
Modernized, Polymorph; Vanilla unchanged.

Report (2026-12-10, paraphrased): the automap works well, and the full map
is right once it is up. Only its arrival is noticed: pressing Tab twice to
reach the full textured map, the map pops in after a short moment instead of
being there on the press. EDuke32's full map is there at once. The full map
needs no other change.

Scope, investigate before code:

1. Measure the delay on the real display at the player's frame rate (180
   Hz): presents from the second Tab to the first full-map image, and
   whether anything else shows in between (the line map, the game view, an
   empty frame). Offscreen timing first, then a real-display check.
2. Find its cause. Candidates from D70's build (note 612): the full map
   waits for the next game frame's link-up at the status bar (`0x8001fc44`,
   30 per second) that keeps only bucket 0; the floors' textures or
   geometry are uploaded or built on the first open; the mode change waits
   on the input or game update rather than the present. EDuke32's map as
   the reference for "instant".
3. If the game allows it, make the full map appear on the next present
   after the press (for example: build and upload ahead, at level load or
   while the line map is up; switch the draw at the present rather than the
   game frame). Same picture as now once up; no new fade or animation.
4. If the delay comes from the game itself and cannot be removed cleanly,
   report the cause and the measured delay, and accept it as a known
   limitation (the map works as it is).

Acceptance: the full map appears on the press (no visible pop) on the real
display at 180 Hz, unchanged once up, or a documented cause showing why it
cannot be made instant, accepted as a limitation.

Work log:

- 2026-12-16: Measured offscreen with a developer trace
  (`DNTTK_AUTOMAP_TRACE=1`): after the second Tab the line map stayed up
  200 ms, then the full map faded in from 52% to full by 250 ms, the same in
  each of three opens. The cause was D70's own wait for six world-free game
  frames (for the redraw pipeline) and the fade restarting at 35% on a mode
  change, not the game: the picture was already world-free on the first
  full-map present. Fix: play redraw jobs take the full-map flag as it is
  when submitted for their present (`render_state_automap_live`; the forked
  workers cannot read live input), `full_wanted` also holds for 250 ms after
  the mode turns full (the first job is submitted before the presenter's
  stamp), and the presenter shows the full map from the press with no fade
  restart from the line map; the D70 grid check covers any picture that
  still shows the world. After: full map on the first present at 60 and at
  180 presents a second; the picture under it is world-free within 0-2
  presents at 60 and 2-3 presents (11-17 ms) at 180, covered meanwhile;
  walking and turning at 180 with D70's leak probe, four opens: 0 world
  leaks in 720 full-map presents. Closing and the line map's fades
  unchanged. Unit tests (349), job and repository checks pass; framework
  patch (trace only) re-exported, applies to the pinned clean commit.
  Limits: the HUD is hidden for those 2-3 covered presents at 180; Vanilla
  is gated out in code (`modernized()`), not run. Next: the user's look on
  the real display at 180 Hz.
- 2026-12-16: User accepted: the full map appears at once on the real
  display. Done, closed out.

### D70K - Lava on the level map

**Status: V2 (post-release). Dependencies: D70.**

The full level map (second Tab) draws the stone floor under a lava pool, so the pool looks like safe ground. It should show the lava.

- Place: `NAME 11 67441 -1906 -33473 157` (LET THE GAMES BEGIN, level 11, room 36, at 67441 -1906 -33473, facing 157). Console: `goto 11 at 67441 -1906 -33473 157`.
- **2026-12-31:** Asked for by the user; seen in the current build at that place, with lava all around Duke's block and only stone on the map.

**To do:** draw a pool's lava over its floor on the full map, and decide whether the line map marks its edge. Look at water and other liquids in the same way. Check every level with lava.

### D61Y - goto end: Duke next to each level's exit

**Status: Done (user-accepted 2026-12-07). Dependencies: D61 (level atlas and `goto`, note 559), D36Q (level-end kinds, note 622).**

An addition to the level atlas: one command that brings Duke right up to the
level's ending area without ending the level, so the exit can be played and
tested by hand. Example: `level 2; goto end` instead of
`level 2; goto 83566 12806 -9948 84` (MINER 69ER).

Scope:

- One end point per level that has an exit, from the exit list in note 620
  ("Every teleporter pad", "Exits without a pad"): the teleporter or portal
  pad, the exit room or object (FAMILY JEWELS room 27, MINER 69ER room 50,
  DUKE HILL's lever, GOLD AND GUNS after the switches, RESISTANCE IS FEUDAL
  room 32, HOG HEAVEN room 43), the challenge stages' pads, the boss arenas.
- A standing point just outside the trigger, facing it, on the same safe-point
  rules as the atlas (never inside the exit room's trigger, never on a pad).
  Stored with the atlas landmarks (`recomp/assets/atlas/landmarks.txt` or an
  `end` entry per level), coordinates only.
- `goto end` in the console, `goto end` listed in `goto help` and the console
  syntax; a level without an exit (or whose exit needs objectives first, such
  as the portal levels) says so in the reply.
- Check each end point by hand-walking the last steps in the lab: the exit
  fires (and D36Q's transition plays) only after Duke moves in.
- Developer flag `goto end open` (debugging only, Modernized): also sets the
  level's exit prerequisites first, so the exit works when Duke walks in.
  Per level, from the level's own state: GOLD AND GUNS' guns and switches
  off, MINER 69ER's guns disabled and elevator running, the portal levels'
  receptacles filled and portal open, the challenge stages' enemies cleared.
  Research which flags each level's overlay reads. It never gives back a
  mission item already used (D60 rule) and gives no item the level does not
  give; plain `goto end` never changes level state.

**2026-12-07 - built (Needs playtest).**

- `goto end [open] [quiet] [safe]` (goto.inc) reads the landmark `end-N` for
  the current level; landmarks may now be `NAME L none # note`, answered with
  the note and left out of `goto landmarks`. `goto end open` clears the
  challenge stages' enemies-left count (0x800d253c); other levels reply that
  their conditions are not known yet. Listed in `goto help`, GAME_MANUAL and
  note 559.
- End points (`recomp/assets/atlas/landmarks.txt`, D61Y block), found by an
  offscreen search around each exit (`recomp/analysis/d61y/ends.py`, then
  `ends_rooms.py` from the neighboring rooms): standing there does not end
  the level, walking forward does. Walked: 3 (with E at the exit switch), 7,
  8, 10, 11, 12, 21-26 (after clearing the enemies). Placed before the portal
  pad: 0, 5, 9 (the portal needs the receptacles). MINER 69ER: the job's own
  example point is safe to stand on but walking in did not end the level in
  8 s (its own conditions). No point yet: DUKE HILL (exit switch object) and
  FAMILY JEWELS (room 27; the neighbor room is far below it). Bosses 27-29:
  `none`, the level ends when the boss dies.
- In-game check (`recomp/analysis/d61y/goto_end.py`): HOLY TERROR, CHALLENGE
  STAGE 1 with `open` and HOG HEAVEN end 1.8-3.2 s after walking; MINER 69ER
  and THE REAPER reply as above.
- Remaining: `goto end open` for the portal levels, GOLD AND GUNS and MINER
  69ER (research their overlay flags); points for DUKE HILL and FAMILY
  JEWELS.

**2026-12-07 - accepted.** User accepted. Done.

### D72 - No Ctrl+C disc reinsert

**Status: Done (user-accepted 2026-12-09). Filed 2026-12-08. Dependencies:
none.** The framework's keyboard shortcut Ctrl+C forced a disc reinsert (the shell opens
and closes, as a disc change does). Ctrl and C are both crouch keys in the
game's keymap, so pressing both in play fired it and cut the music. A one-disc
game has no use for a keyboard disc eject: remove the shortcut completely.

Work log, 2026-12-08. Framework (`main.cpp`, the SDL key handler): the upstream
debug branch `Ctrl+C -> debug_force_cd_reinsert()` (with its "CD reinsert"
notice) is gone. The runtime's own disc paths are unchanged: the F1 runtime
menu's disc change and reinsert items and the disc-swap path still call the
reinsert routine. The console's D68 Ctrl+C (clear the command line) is a
separate handler and stays. A source guard in `test_pc_input.py`
(`NoDiscEjectShortcutTest`) keeps the branch out. Framework patch exported; a
clean worktree of the pinned framework plus the patch matched the working
runtime tree. Build, local suites (336 tests), the framework's CD lid tests and
`check_repo.py` pass; the binary no longer holds the notice string. Not
exercised by a real key press (the test input feeds the game's keys, not SDL
events); the player's crouch with Ctrl and C held is the test.

Work log, 2026-12-09. The user confirmed that crouching with Ctrl and C no
longer cuts the music. User accepted. Done.

### D73 - Sound fades: a general fade-out for game sounds

**Status: Done (user-accepted 2026-12-14). Dependencies: none; first user D20L.**

A way to fade game sounds out gracefully instead of cutting them, usable by
any feature and by level design (an elevator's crank once it arrives, a
machine whose job is done). Asked for during the D20L playtest, where an
elevator's crank kept looping under the level-end screen: it should carry on
a few seconds, as if the elevator were still going down, then fade.

Built (`recomp/src/ttk/sound_fade.inc`, Modernized): the fade drives the
volume the game's sound update ramps each playing sound to (the sound list
`0x800da5b8`, `+0x6a`; note 473), in game time, from each sound's own level
to silence, and holds it there. `sound_fade_all(delay, length)` takes every
sound, playing and new, until the next level or a clear; `sound_fade_id(id,
length)` takes the sounds of one id playing now. Music and Duke's spoken
lines are not in that list and never fade. Console: `sfx list` (the playing
sounds with their ids, for finding one), `sfx fade all|ID [MS]`, `sfx fade
off`. The level end over a vista uses it: 2 s, then a 3 s fade. Checked
offscreen on HOLY TERROR's level end (sound volumes sampled: full until 2 s,
silent by 5.5 s).

**Next:** a level-design hook (a level's script or atlas entry naming the
sound and the moment), once custom level work (D36R) needs it.

**Acceptance:** the level-end fade sounds right to the user; `sfx fade`
fades a chosen sound in play.

Work log 2026-12-13 (second D20L playtest): the level end's fade now starts
as the page opens and runs 2.5 s (no 2 s hold), so DUKE HILL's lift
machinery fades with the screen.

### D75 - RetroAchievements

**Status: V2 (post-release; user request 2026-12-25; not now). Dependencies: none.**
Reference: <https://retroachievements.org/game/11400>. Find out whether this game can support RetroAchievements.
**2026-12-30:** researched and planned, nothing built. The answer is yes, with conditions: casual mode with the existing set, and one
real unlock proven first ([note 727](../documentation/727-d75-retroachievements-plan.md)). Building stays after the first release.

To answer: does the site accept a recompiled PC version at all, and under which rules (client approval,
hardcore mode, save states, cheats); can its client library read our game memory as the achievement set expects, and is
the set made for our disc version; which Modernized features (console, cheats, save anywhere, changed movement)
would have to be off, or make a run count as softcore; login, privacy and offline play; license fit.

**2026-12-30, design complete:** note 727 is final and links the mock-up; its art and scripts are local. The build starts with step 1 only, one
real unlock, which needs a test account and the user's word to sign in. Nothing about the set is hardcoded.

**Acceptance:** the "Done when" list of note 727.
No account, login or contact with the site without the user's word.

### D76 - Streamer mode

**Status: Done (user-accepted 2026-12-30, for the next build).** User accepted.

OPTIONS > SOUND > STREAMER MODE (`streamer_mode`, `DNTTK_STREAMER_MODE`,
`--streamer-mode`; off by default; Vanilla unchanged). The movie player never
decodes the INTRO's XA sectors while it is on; `intro-song.mp2` from
`recomp/assets/audio/streamer/` plays instead (silence without the file), a CC0 song
edited to the movie (142.0 s, last hit at 136.40 s; sources and license in
`recomp/assets/audio/README.md`). Its credit (`intro-song.txt`) is on the last CREDITS
page. The picture ends at frame 2084: frames 2077 to 2088 are fully black and the
licensed song's card starts at 2089. The black stays until the song has ended (139.0 s
without the file); a key ends both. The player goes back over the 481 samples an MP2
decodes late. The file is 4.0 MB (224 kbit/s): `check_repo.py` allows exactly this
file, by path and SHA-256, over its 2 MiB limit.
SOUND TEST lists the INTRO's sound as switched off.
The setup window carries a two-line notice beside CANCEL.
The page that asks for a new setup now keeps its window for the setup, so on
Windows the setup and the game after `--setup-again` should open with the keyboard.
Open: a Windows check of the keyboard focus.

### D79 - Mod system

**Status: V2 (post-release; user request 2027-01-01). Dependencies: none.**

Let people add to the game and change it without touching the source. Design, findings and sources:
[note 733](../documentation/733-d79-mod-system-plan.md). Each stage is useful alone; the suggestion is to commit to D79A-D79C only.

Fixed for every stage: a mod is a zip or a folder in `mods/` beside `game/`; the mod at the top of the list wins; the disc is never changed; Vanilla
ignores mods; no native code from a mod; portable code only; no tools and no commands for the player.

**Acceptance:** the stages chosen by the user are done.

**2027-01-01:** researched (other games, this code, two checking passes) and mocked up. Nothing built.

### D79A - Mods folder, MODS page and install

**Status: V2 (post-release; user request 2027-01-01). Dependencies: D79.**

- `mods/` beside the download's `game/`; the Flatpak needs its own answer.
- **First:** `refresh_resources` in `recomp/tools/local/player.py` drops what a player puts in the framework's `mods/packages` at an update or SET UP AGAIN. Fix it or keep player mods out of that folder, with a test.
- MODS page in `game_menu.cpp`: list, switch, order, preview, author, looks only or changes play; usable with a controller.
- Drop a file on the window, or put it in the folder: the same result. Changes start with the next launch.
- A broken mod is skipped and named. Size, path and picture checks before anything is opened. A start without mods after a crash.
- Replace movies and the five music tracks.

**Acceptance:** a person who has never used a mod installs a music mod without help, updates the game and still has it.

### D79B - Textures and sounds by name

**Status: V2 (post-release; user request 2027-01-01). Dependencies: D79A.**

- Names for world textures first, then sounds and voices; the sound test's list is the start of the catalog. The naming is versioned and fixed before the first public pack.
- EXPORT writes the player's own pictures and sounds to a folder with those names. They stay on that computer.
- One replacement picture, recolored by the game's palettes, with an optional picture for one palette.
- Filtering, mipmaps, soft cutout edges and a memory budget; measured on the field laptop.
- A sample mod with our own art and a one-page guide.

**Acceptance:** one level has a texture pack that runs well on the field laptop.

### D79C - Text files that change play

**Status: V2 (post-release; user request 2027-01-01). Dependencies: D79B.**

- One text file a level: props, pickups, enemies the level already loads, lamps. Placement shares work with D17BF8D2.
- A collected pickup stays collected after a load. Added objects share 32 slots with dropped items.
- Health and damage as named values applied in host code; writing the guarded weapon table turns the Modernized controls off.
- Weapon and prop models up to 255 vertices, with grip, size and muzzle offsets. Plants are props, so better trees come here; wind sway is a small extra.
- Saves and savestates record the mods that change play and ask when one is missing. Mod memory is reserved at a fixed size on every start.

**Acceptance:** two mods change the same level and both work.

### D79D - The flashlight and the parts it needs

**Status: V2 (post-release; user request 2027-01-01). Dependencies: D79C.**

A flashlight built into the game, off by default. It brings what later items need: a cone light in the renderer, a few spare keys for mods, an item slot outside the
original's full list, a battery and saved values. Night vision is the pattern to copy. L is free in the key list; F is read while the map is open.

**Acceptance:** a mod changes the flashlight's color, reach, angle, battery and sound without our help.

### D79E - Scripts

**Status: V2 (post-release; user request 2027-01-01). Dependencies: D79D.**

Luau is the suggestion, not a decision. A trial comes first: one script in the game, its cost measured, and attempts to break out of it; console support checked.
Scripts run once per game update on the game thread, never in redraw workers; lasting values live in a table kept with the save; time and memory are limited for each mod.

**Acceptance:** a script cannot crash the game or reach anything outside it.

### D79F - Maps and new creatures

**Status: V2 (post-release; user request 2027-01-01). Dependencies: D79C, D36R.**

Most of the level format can be read; nothing here writes it. First one room on the game's grid with its own collision in a hidden level slot, within the level
geometry rules (note 617), ending by D36R's framework. Then decide on an editor, probably Blender. New creatures start as variants of a ground
shooter; enemies from other levels are D17BF8F and D17BF8G.

**Acceptance:** Duke enters the test room, fights in it and leaves through an exit.
