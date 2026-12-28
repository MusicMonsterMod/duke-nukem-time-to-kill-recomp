# Build and run

## Source checkout

The implementation is now tracked under `recomp/`. Clone with
`git clone --recurse-submodules https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp.git`,
or run `git submodule update --init --recursive` in an existing clone.
The pinned framework and UI are dependencies, not missing unpublished title code.
The build automatically applies `recomp/patches/time-to-kill-accepted-source.patch`.
Historical incremental patches are archived and not applied.

No retail game data, generated game code, binaries, player saves or research are
in the repository. Put your owned disc under `game/`; all content there except
README.md is ignored. The launcher needs a successful local build first.
Optional extracted Duke fonts/inventory packs are not distributed; the existing
conditional CMake asset steps use them only when supplied locally. They are not
required inputs to the base native build. Do not infer that a source-only clone
contains those optional visual assets from the accepted local playtest.


## Prerequisites

Linux: C/C++ compiler (tested GCC 13.3), CMake 3.20+, Python 3.11+, Ninja, pkg-config, and the development libraries required by SDL3/OpenGL on the host. This machine already had the required system libraries; no system packages were changed.

Windows: use a native x64 C/C++ toolchain supported by upstream (MSYS2 MinGW64 or the upstream portable toolchain), CMake, Python, and Ninja in the same shell environment. Windows execution has not been tested here. Do not mix an MSVC build directory with MinGW tools.

The local Python environment was created at the workspace root:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r recomp/requirements-local.txt
```

On Windows use `.venv\Scripts\python.exe`. Capstone is optional executable-analysis tooling; Ninja is used by the build.

## Rebuild from original inputs

The first run of `run.py` or `build.py` creates `game/` (with a README) if it is missing. Drop your owned USA SLUS-00583 dump there, then from the workspace root:

```bash
.venv/bin/python recomp/tools/local/build.py --jobs 4
```

`--image` is optional. If omitted, the tools search `game/` (then leftover `Duke Nukem*` folders) for a valid USA SLUS-00583 MODE2/2352 dump. A `.cue` is preferred when you pass `--image` yourself. A Europe/PAL (`SLES-01515`) disc or an unknown USA hash prints `error: no valid USA SLUS-00583 dump found` plus the accepted SHA-256 values and stops.

The wrapper:

1. Builds the read-only sector checker using CMake.
2. Checks image/executable identity and sector integrity. CloneCD `.ccd`/`.sub` are validated when present.
3. Creates a byte-identical BIN copy, CUE, boot executable, and import receipt in ignored `disc/`.
4. Builds `psxrecomp-game` and `psxrecomp-bios` from pinned source.
5. Generates game C and the bundled OpenBIOS backend through the upstream CLI with `game.local.toml`.
6. Configures and builds the `local-dev` CMake preset.

All subprocesses use argument arrays. Paths with spaces are supported. No shell-specific expansion is required by the Python wrapper. Failed commands stop the pipeline.

Existing prepared data must match before reuse. The importer rejects different prepared image/CUE/executable content rather than replacing it. Original inputs remain untouched. The local profile is separate from upstream `game.toml` and does not inherit its netplay fingerprint claim.

## Incremental compile

From `recomp/`, with Ninja on PATH:

```bash
cmake --preset local-dev
cmake --build --preset local-dev --parallel 4
```

The preset uses RelWithDebInfo, debug tools, OpenGL, no Vulkan, no netplay, and no launcher UI. It links generated game code when the generated dispatch marker exists. If generation is missing, upstream can instead build a setup host; inspect configure output before calling a successful link a playable build.

Expected local binary:

```
recomp/build-local/Duke_Nukem__Time_to_Kill_Recompiled
```

Windows appends `.exe`. The Linux candidate is approximately 131 MiB including debug information.

## Dev builds and optimized builds (D62)

Dev sessions on the desktop play the normal build above: after a small edit
`cmake --build build-local` recompiles one file and relinks in seconds (link
3.6 s; `modern_controls.cpp`, the slowest file, about 42 s). The optimized
LTO+PGO build ([note 554](554-d23ah-lto-pgo-build.md)) costs about 9 minutes
for `optimized_build.py use` (its single LTO link alone about 6.5 minutes) and
about 75 minutes for a full `pgo` retrain, so it is made only when the user
asks:

- at the end of a day of jobs, or when the user wants it installed on the desktop;
- before copying a build to the field laptop or the TV PC (they always run
  LTO+PGO, never the normal build);
- for releases;
- for performance measurements and frame-rate reports (say which build was
  measured; laptop and the TV PC figures come from LTO+PGO).

`use` reuses the last training (`-fprofile-partial-training`); retrain with
`pgo` after large source changes. Install with `optimized_build.py install
--from pgo`; `install --restore` relinks the normal executable from
build-local's objects (seconds, always current source). `run.py` prints which
one a launch runs: `build: normal (dev build, -O3)` or `build: optimized
LTO+PGO @<commit>, built <time>` (from `build-local/optimized-installed.json`,
counted only while the executable is the installed one).

## Run the candidate

Convenient wrapper from workspace root: `python3 recomp/tools/local/run.py`. The first invocation creates `game/` even for `--settings`. Ordinary launch uses `recomp/saves/local-play` for writable state. If `recomp/disc/time-to-kill.cue` is missing, the wrapper searches `game/` and imports a known USA dump without touching the original files. The explicit command below is useful for reproducing the initial probes.

From `recomp/`:

```bash
build-local/Duke_Nukem__Time_to_Kill_Recompiled --game game.local.toml --disc disc/time-to-kill.cue --no-launcher --debug-port 9123 --memcard-dir saves/local-dev
```

Use `--headless` for diagnostic runs without a visible window/audio. `--renderer software` selects the software renderer for comparison. Headless mode is not an audio or window-system test.

**Path behavior observed:** the runtime resolves a relative writable-state path under its executable directory. Thus `--memcard-dir saves/local-dev` becomes `recomp/build-local/saves/local-dev`, not `recomp/saves/local-dev`. Use an absolute path when isolation must be explicit. Always use separate cards for experimental settings and baseline playtests.

## Diagnostic requests

The local helper sends one request per connection; the pinned server closes the connection after its response. Debug service is on loopback.

```bash
python3 tools/local/debug_client.py '{"cmd":"frame"}'
python3 tools/local/debug_client.py '{"cmd":"bios_info"}'
python3 tools/local/debug_client.py '{"cmd":"dispatch_stats"}'
python3 tools/local/debug_client.py '{"cmd":"autocompile_status"}'
python3 tools/local/debug_client.py '{"cmd":"overlay_loader_status"}'
python3 tools/local/debug_client.py '{"cmd":"quit"}'
```

`get_frame` requires a frame argument and retrieves a recorded frame. Use `frame` for the current counter. There is no `get_state` command in this pinned server. Supported command definitions live in `psxrecomp/runtime/src/debug_server.c`; current upstream web documentation can differ.

Screenshots should go to ignored `analysis/` using an absolute path. For example pass `{"cmd":"screenshot_file","path":"/absolute/path/recomp/analysis/local-smoke/frame.png"}`. The output is a canonical framebuffer capture, not proof of presented-window behavior.

## Native movie code

The build wrapper first applies the reviewed runtime fixes in `recomp/patches/`.
On an existing checkout, `python3 tools/local/apply_runtime_patches.py` performs
the same idempotent check. A conflicting runtime revision fails rather than
discarding edits. The [CD seek fix](14-gameplay-voice-seek.md) explains the current patch.

The ordinary local build ends with `tools/local/build_level_pictures.py` (D08G10):
the built game photographs its 21 levels for LEVEL SELECT (private offscreen
launches side by side, about a minute and a half) into
`build-local/ttk-levels.pack`. It runs only when the pack is missing or its spots
changed; `--force` takes them again and `build.py --skip-level-pictures` leaves
them out (the page then shows names only). The pack is retail-derived: local only.

The ordinary local build now also runs `tools/local/build_movie_overlay.py`,
which needs GCC and compiles this revision's MOVIE.OVR from the prepared disc.
To rebuild that stage alone from `recomp/`:

```bash
python3 tools/local/build_movie_overlay.py
```

Keep `build-local/cache/` alongside the executable. Deleting it falls back to
interpretation and can reintroduce slow movies/audio starvation. The shard's
cache folder is keyed by `game.local.toml` (including its hook list), so the
`local-dev` preset (`ttk-movie-shard` target) and `run.py` both re-check it
with `--if-ready --quiet` on every build and launch; the session log reports
`ttk-fmv: native movie decoder active` or a WARNING
([59-fmv-shard-namespace.md](59-fmv-shard-namespace.md)).
`build.py --skip-movie-overlay` is available for diagnostics. See [movie measurements](13-fmv-fidelity-pass.md).

## OpenBIOS backend

The pinned framework includes a tracked OpenBIOS image and profile. The generator built its backend successfully; the first runtime probe reported the expected SHA-256 and matching loaded wordsum. No retail BIOS was needed for this build.

That result establishes the selected backend, not universal OpenBIOS compatibility. If later behavior fails, compare with a separately supplied compatible retail BIOS using the pinned framework's documented generation path; do not download an unverified BIOS or infer a fix from another game's settings.


## Persistent launch profiles

`python3 recomp/tools/local/run.py --settings` opens the terminal selector and
returns without launching. Ordinary `run.py` always launches Modernized;
`--vanilla` launches Vanilla for that run only and is never saved (D33,
[note 158](158-d33-default-profile.md)).
Modernized offers a guarded first-map movement/camera preview; weapon aiming stays original.
`--renderer` now persists per profile. See [profile behavior and recovery](17-player-profiles.md).

## PC action input (D04)

Modernized uses the native action module when launched through `run.py`.
`--settings` choice 6 edits bindings; `--bind ACTION=INPUT` saves and returns.
`--show-bindings` lists the map. Schema 1 profiles migrate to schema 2 with a
backup. See [input contexts, testing and limits](19-pc-action-input.md).

Native SDL checks can be built separately without running a game:

```sh
cmake --build recomp/build-local --target ttk-input-test ttk-driver-notice-test --parallel 4
xvfb-run -a recomp/build-local/ttk-input-test
recomp/build-local/ttk-driver-notice-test   # D24L: no display needed
```

The reviewed runtime patches form an ordered stack. The applicator validates
already-installed overlapping fixes on temporary source copies, preserving live
local edits. Normal build/import steps and the movie-cache check remain unchanged.


## Modernized movement and camera (D05/D06)

Modernized uses camera-relative WASD and an independent mouse orbit in verified
first-map normal locomotion states. `--settings` choice 7 edits camera selection,
sensitivity and Y inversion; `--camera original` keeps the original camera with
Modernized input. Append `--show-settings` to save without launching. Schema 3
backs up and migrates existing profiles, retaining bindings and renderer choices.
See [contracts, guards and remaining playtests](20-modern-movement-camera.md).

The owned-data guard harness target is `ttk-controls-test`. It takes the prepared
executable and the exact overlay fixture saved by an isolated SDL controls route.
These checks complement gameplay review; they do not certify terrain collision.

## Weapon aiming preview (D07)

`--settings` choice 8 or `--weapon-aim view|original` selects Modernized weapon
behavior at launch. Append `--show-settings` to save without launching. Schema 4
backs up and migrates earlier preferences without discarding their bindings,
renderer or camera settings. Vanilla always uses original aiming. The
[coverage note](21-modern-weapon-aiming.md) describes supported projectile paths
and explicit beam/hitscan gaps. `ttk-aim-test EXE` checks the real adapter against
controlled collision fixtures; it is not a retail-map playtest.

## D07 follow-up preferences

The current Schema 5 launcher adds independent assistance, crosshair and red-dot
controls. `--settings` choice 9 edits these for Modernized. For example:

```sh
python3 recomp/tools/local/run.py --weapon-aim view --aim-assist original-lock --crosshair on --red-dot off --show-settings
```

This saves preferences without starting a game. Assistance is experimental and
limited to the supported weapon paths; Vanilla remains original. See the current
[manual](../GAME_MANUAL.md) and [follow-up contracts](24-d07-controls-and-aim-options.md),
which supersede the older preview descriptions above.


## Fonts, icons and UI art (D24A)

No Duke Nukem 3D art and nothing under `research/` is used. The normal CMake
build makes, beside the executable:

- `ttk-fonts.pack` / `ttk-fonts.json`: Time to Kill's own fonts (TTK Big and
  Medium Italic from `/DATA/FONTS.RAW`, the system 8x8 font from `SLUS_005.83`),
  extracted from the prepared disc (`recomp/disc/`) by
  `tools/local/build_ttk_fonts.py`.
- `ttk-inv-icons.pack`: the HUD item icons from the same disc file, plus the
  project's own selection frame (`recomp/assets/ui/item-frame.png`), by
  `tools/local/build_ttk_inv_icons.py`.
- `ttk-inv-digits.pack`: the switcher digits from the tracked CC0 3x5 Microfont
  (`recomp/assets/ui/fonts/microfont/`), by `tools/local/build_ttk_inv_digits.py`.

All are deterministic, use only Python's standard library, and are rebuilt when
their inputs change. The disc-derived packs are retail-derived build output:
never commit or distribute them. Without a prepared disc, the runtime uses its
generic host font and the switcher shows no icons. Keep the packs beside the
executable when copying a local build.

## Jetpack scheme (D08R, D08Q16)

`run.py --jetpack eduke32|classic` saves the Modernized jetpack scheme
(OPTIONS > GAMEPLAY > JETPACK, live; schema 91 turned `modern` into `eduke32`).
Append `--show-settings` to save without launching. EDuke32 is the default
flight; Classic keeps the modern controls with the original burst physics. Vanilla ignores it. See
[57-jetpack-controls.md](57-jetpack-controls.md).

## Resolution and display (D13)

Profile schema 14 saves presentation per profile. `--internal-scale 1..4`
renders the 3D scene at that multiple of the PSX resolution (OpenGL; the
software renderer always runs at 1x). `--display windowed|borderless|exclusive`,
`--window-width 0|640..7680` (0 fits the display) and `--output-filter
linear|nearest` only change how the finished image is shown. `--settings`
choice R edits all four. Append `--show-settings` to save without launching:

```sh
python3 recomp/tools/local/run.py --internal-scale 3 --display borderless --show-settings
```

The launcher passes these as runtime CLI flags from the reviewed patch
`time-to-kill-zzzzzzzz-presentation-cli.patch`; they override
`build-local/settings.toml`. The same patch makes **F11** the only default
fullscreen key (Alt+Enter and Ctrl+F are no longer bound), fixes modifier
matching for rebound hotkeys and makes `exclusive` a real exclusive mode under SDL3. Modernized
defaults to 4x, Vanilla to 1x. Both open windowed by default. At exit the
runtime reports the window state (windowed or fullscreen, borderless or
exclusive, width) and `run.py` saves it to the played profile (schema 15). See [67-d13-resolution-display.md](67-d13-resolution-display.md).

## Widescreen (D14)

Profile schema 18 adds the Modernized `widescreen` choice: `off`, `16:9`
(default), `16:10`, `21:9` or `auto` (follows the window from 4:3 to 21:9).
`run.py --widescreen VALUE` saves it (`--settings` choice W); the launcher
passes `DNTTK_WIDESCREEN` (always `off` for Vanilla) and the preloaded
`dnttk.presentation.widescreen` plugin selects the aspect. `game.local.toml`
`[widescreen] gte_game_mode = true` is inert at 4:3. Regenerated hooks
`0x8008BA30` and `0x8001FC44` anchor the HUD. See
[76-d14-widescreen-first-pass.md](76-d14-widescreen-first-pass.md).

Note (2026-10-01): `build.py` currently stops in `apply_runtime_patches.py` on
`time-to-kill-stopped-window.patch`. To regenerate after a hook-list change,
run the remaining steps from `recomp/` with `PSXRECOMP_GAME` and
`PSXRECOMP_BIOS` pointing at `build-recompiler/`: `psxrecomp/psxrecomp_cli.py
generate --config game.local.toml --project-root . --disc disc/time-to-kill.cue`,
then `cmake --preset local-dev`, `cmake --build --preset local-dev` and
`tools/local/build_movie_overlay.py`.

## Draw distance (D17P)

Profile schema 24 adds the Modernized `draw_distance` choice: `extended`
(default; render-only far limits doubled, portal rectangles 2 native pixels
wider, exact PGXP NCLIP signs when precision is Corrected) or `original`.
`run.py --draw-distance VALUE` saves it (`--settings` choice D); the launcher
passes `DNTTK_DRAW_DISTANCE` (always `original` for Vanilla). Three hooks
(`0x8006276C`, `0x80062B48`, `0x8002FFEC`) were added to `game.local.toml` and
regenerated (see the D14 note above). Framework headers hashed into the codegen
tag (`runtime/codegen_hash_sources.cmake`, including `cpu_state.h`) must not
change for title features: a new tag rejects every existing savestate. See
[note 97](97-d17p-distant-bands.md).
D17AQ: `extended` now uses the 0xffff maximum, open sky over outdoor walls
and dormant distant enemies; six hooks (`0x80099164`, `0x80099530`,
`0x80025944`, `0x800632B8`, `0x8006CEFC`, `0x800374CC`) were added to `game.local.toml` and
regenerated (codegen hash unchanged). Developer A/B: `DNTTK_OPEN_SKY=0`,
`DNTTK_ENEMY_REACH=0`. See
[note 335](335-d17aq-draw-reach-report.md).
D17AR4: the portal margin (`DNTTK_PORTAL_MARGIN`), open upper edge
(`DNTTK_OPEN_PORTAL_TOP`) and open-sky list (`DNTTK_OPEN_SKY`) are the Classic
renderer's; Polymorph's host pass selects rooms itself (including the open
upper edge) and ignores them. `DNTTK_HOST_VIS_AUDIT=1` (developer) reports
where Classic's rectangles would reach past the host's. See
[note 344](344-d17ar4-portal-patches.md).

## World subdivision (D17N)

With Modernized texture precision `corrected`, world polygons with exact
projections skip the original screen-space subdivision and are drawn whole.
Two hooks (`0x800114EC`, `0x8001160C`) were added to `game.local.toml` and
regenerated (see the D14 note above). `DNTTK_WORLD_SUBDIVISION=1` (developer)
keeps the original subdivision. See [note 98](98-d17n-world-subdivision.md).

## Fire while swimming (D08O1)

Two hooks (`0x800455BC`, the swim state handler, and `0x80055E80`, the next
player-update step) were added to `game.local.toml` and regenerated (see the
D14 note above). `build.py` currently stops on a stale `build-tools` CMake
cache from the old workspace path; regenerate with `psxrecomp_cli.py
generate` and build with `cmake --build --preset local-dev`. See
[note 107](107-d08o1-swim-fire.md).

## Kick impact (D12C)

One hook (`0x800A979C`, the damage sphere; only the original kick's call is
used) was added to `game.local.toml` and regenerated with
`psxrecomp_cli.py generate` (see the D14 note above); codegen hash unchanged.
The native test binaries are `EXCLUDE_FROM_ALL`: build them by target
(`cmake --build --preset local-dev --target ttk-controls-test ...`) before
running them. See [note 131](131-d12c-kick-impact.md).

## Controller rumble (D09C)

Three hooks (`0x8001E840`, `0x8001E8A4`, `0x8001E97C`, the original's vibration
calls) were added to `game.local.toml` and regenerated with
`psxrecomp_cli.py generate`; codegen hash unchanged. The mixer's test is
`ttk-rumble-test`. See [note 694](694-d09c-controller-rumble.md).

## Loading screens (D17U)

One hook (`0x80025554`, the loading-screen logo draw) was added to
`game.local.toml` and regenerated with `psxrecomp_cli.py generate`; one
generated line, codegen hash unchanged. See
[note 141](141-d17u-loading-screens.md).

## Jump bounce undo (D08Z2)

One hook (`0x8006BBD8`, the non-positional sound call; only the bounce's
contact sound, ra `0x80055a10`, is used) was added to `game.local.toml` and
regenerated with `psxrecomp_cli.py generate`; one generated line, codegen hash
unchanged. See [note 135](135-d08z2-mantle-upper-body.md).

## Modern dynamite (D08A12)

Three hooks (`0x8004DEA4`, the held-throwable handler; `0x8006D594`, the
sparks; `0x8006B270`, the positional sound start; only the dynamite case's
calls are used) were added to `game.local.toml` and regenerated with
`psxrecomp_cli.py generate`; one generated line each, codegen hash unchanged.
`run.py --dynamite modern|original` (schema 32). See
[note 138](138-d08a12-modern-dynamite.md).

## More enemy slots (D17BF3)

One hook (`0x8009934C`, the spawner setup at level load) was added to
`game.local.toml` and regenerated with `psxrecomp_cli.py generate` (see the
D14 note above); one generated line, codegen hash unchanged. Developer:
`DNTTK_ENEMY_SLOTS=0..16` (default 8), `DNTTK_ROUND_RANGE=original`,
`DNTTK_FAR_WAKE=0`, console `farhits on|off|default|probe`. See
[note 564](564-d17bf1-far-hits.md).

## Enemy pool in mod memory (D17BF6)

Two hooks (`0x8002B8BC`, the bump allocator, and `0x8002B834`, after the
level load's skeleton loop) were added to `game.local.toml` and regenerated
with `psxrecomp_cli.py generate`; one generated line each, codegen hash
unchanged. Framework: `psx_mod_alloc_guest_memory_pinned` (Expansion 1's top,
`PIN1` savestate tail; test `runtime/tests/test_mod_memory_pinned.py`).
Developer: `DNTTK_ENEMY_POOL=0` (the D17BF3 heap pool), `DNTTK_ENEMY_SLOTS=N`
(the level's own count + N, at most 64; default: every spawner row plus 6).
See [note 579](579-d17bf6-enemy-pool-in-mod-memory.md).

## Far wakes from blasts and flames (D17BF4)

Two hooks (`0x800A9BF8`, the radius damage; `0x800A9EE0`, the flame damage)
were added to `game.local.toml` and regenerated with `psxrecomp_cli.py
generate` (see the D14 note above); one generated line each, codegen hash
unchanged. Developer: `DNTTK_FAR_TRACE=1`, console `farhits hold N`. See
[note 577](577-d17bf4-far-wakes.md).

## Steroids independent of damage (D08A13)

One hook (`0x800A40A8`, Duke's damage handler) was added to
`game.local.toml` and regenerated with `psxrecomp_cli.py generate` (see the
D14 note above); one generated line, codegen hash unchanged.
`DNTTK_STEROID_SHIELD=original` keeps the original steroid shield
(diagnostics). See [note 127](127-d08a4-portable-steroids.md#d08a13---steroids-independent-of-damage).

## Weapon forward while swimming (D08O2)

One hook (`0x800411B8`, the last call before the player update picks Duke's
model build) was added to `game.local.toml` and regenerated the same way. See
[note 118](118-d08o2-swim-weapon-forward.md).

## Natural swim-fire pose (D08O2A)

One hook (`0x800B42EC`, the matrix composition Duke's model builds use for
each joint) was added to `game.local.toml` and regenerated the same way. It
has its own lightweight callback because the routine is shared by every
model. See [note 119](119-d08o2a-natural-swim-fire-pose.md).

## Climbing down chains and poles (D08J5)

One hook (`0x8003964C`, the bone lookup the pole/chain down probe calls) was
added to `game.local.toml` and regenerated the same way (one generated line;
codegen hash unchanged). Like D08O2A it has its own lightweight callback: only
the probe's call (return address `0x8007d7fc`) goes further. See
[note 125](125-d08j5-chain-descent.md).

## Portable steroids (D08A4)

One hook (`0x8006B73C`, the sound routine) was added to `game.local.toml` and
regenerated the same way (one generated line; codegen hash unchanged). Its own
callback goes further only for the pickup tail's call (return address
`0x800828d8`). Profile schema 29 adds the Modernized `steroids` choice:
`portable` (default) or `original`; `run.py --steroids VALUE` saves it
(`--settings` choice S) and the launcher passes `DNTTK_STEROIDS` (always
`original` for Vanilla). See [note 127](127-d08a4-portable-steroids.md).

## Frame rate (D17)

Profile schema 21 adds the Modernized `frame_rate` choice: `display`, `30`,
`60` (default, the original presentation), `120`, `144`, `165`, `180`, `240`
or `unlimited`. `run.py --frame-rate VALUE` saves it (`--settings` choice F);
the launcher passes `DNTTK_FRAME_RATE` (always `60` for Vanilla) and the
preloaded `dnttk.presentation.frame_rate` plugin selects replay presentation.
Above 60, in-between images are redrawn by forked worker processes (Linux);
the runtime patch is `time-to-kill-zzzzzzzzzz-render-replay.patch`. Six hooks
were added to `game.local.toml` and regenerated (see the D14 note above for
the regeneration commands). Debug commands: `render_replay` (cadence, workers,
plugin counters) and `replay_dump path=BASE`. Player launches also set
`PSX_FORENSICS=0` (the runtime's always-on forensic rings and per-frame VRAM
readback off); `--diagnostics` or an explicit `PSX_FORENSICS=1` keeps them.
The runtime patch is regenerated from its baseline copies by
`recomp/analysis/d17-high-refresh/genpatch.py`. See
[80-d17-high-refresh-audit.md](80-d17-high-refresh-audit.md).

Memory owner tracing (D23BD, Linux, developer): `run.py --trace-allocations`
preloads `recomp/tools/local/alloc_trace.c` (built on demand into
`build-local/alloc_trace.so`) and logs every allocation of 4 MiB or more, and
each block of 64 KiB or more in a second that allocates over 64 MiB, with its
call stack, the GL driver's included, to `build-local/logs/alloc-*.log` (the
newest five kept). The game is unchanged. `python3
recomp/tools/local/alloc_trace_report.py [--after S --before S]` resolves the
stacks and names the game function behind a driver allocation. Its times are
the monotonic seconds of the session log's `[TTK memory] ... at <s>` minute
lines; a `[TTK memory] malloc grew ...` line marks a minute that rose by over
256 MB.

## Jump style (D08Z)

Profile schema 20 adds the Modernized `jump` choice: `assisted` (default, the
original lip launch and fixed arc) or `manual` (jump on the press, edge grace,
air steering, quicker standing takeoff). `run.py --jump VALUE` saves it
(`--settings` choice J); the launcher passes `DNTTK_JUMP` (always `assisted`
for Vanilla). See [78-d08z-manual-jump.md](78-d08z-manual-jump.md).

## Jump wall contact (D08Z1)

Profile schema 30 adds the Modernized `jump_walls` choice: `slide` (default,
EDuke32 style: a wall or ceiling only removes the motion into it) or `original`
(the original bounce 107). `run.py --jump-walls VALUE` saves it (`--settings`
choice K); the launcher passes `DNTTK_JUMP_WALLS` (always `original` for
Vanilla). No new hook or generated code: a second plugin at the existing
`0x8003EBF4` entry. See [134-d08z1-jump-wall-slide.md](134-d08z1-jump-wall-slide.md).

## Steroids countdown box (D08A8)

One hook (`0x8002E850`, the view composition's call after the status bar) was
added to `game.local.toml` and regenerated the same way (one generated line;
codegen hash unchanged). Its own callback only restores the steroids running
bit for its composition call (return address `0x800265d4`). See
[note 127](127-d08a4-portable-steroids.md).

## Silent Modern Shift (D27A)

One hook (`0x800412A4`, the player update) was added to `game.local.toml` and
regenerated the same way (one generated line; codegen hash `0x8bab543c`
unchanged). Its own callback acts only for Duke. `DNTTK_RUN_CLICK=original`
keeps the original walk/run click in Modernized (diagnostics). See
[note 130](130-d27a-silent-shift.md).

## One walk/run pace in water (D08AA)

One hook (`0x80066E34`, a shared rotation; only the swim tail's call, ra
`0x80046ec8`, is used) was added to `game.local.toml` and regenerated with
`psxrecomp_cli.py generate`; one generated line, codegen hash unchanged
(savestates load). See [note 156](156-d08aa-unified-pace.md).

## SWIMMING option (D08AB)

`run.py --swimming modern|original` (schema 33; `DNTTK_SWIMMING`, live from
OPTIONS > MODERNIZED). `original` turns off the D08AA pace paths and restores
the pre-D08AA water speeds; no new hooks. See
[note 157](157-d08ab-swimming-option.md).

## Options layout (D19N)

Two hooks (`0x80082F64`, the memory card's settings pack; `0x80089920`, GAME
SPEED's apply, used at the end of the card's unpack) were added to
`game.local.toml` and regenerated with `psxrecomp_cli.py generate`; codegen
hash unchanged. See [note 166](166-d19n-options-layout.md).

## Startup memory card check (D19K)

One hook (`0x8008B454`, the text call; only states 1 and 2's CHECKING
strings are used) was added to `game.local.toml` and regenerated with
`psxrecomp_cli.py generate`; codegen hash unchanged. See
[note 169](169-d19k-load-game.md).

## Death scene hooks (D42)

Two hooks (`0x80042BE8` and `0x80042D04`, Duke's death updates) were added to
`game.local.toml` and regenerated with `psxrecomp_cli.py generate` (see the
D14 note above); two generated lines, codegen hash unchanged, savestates load.
See [note 373](373-d42-death-scene.md).

## Earthquakes (D44A)

Profile schema 68 adds the Modernized `earthquakes` choice: `on` (default) or
`off`. `run.py --earthquakes VALUE` saves it (`--settings` choice Z); the
launcher passes `DNTTK_EARTHQUAKES` (always `off` for Vanilla). One hook
(`0x80028A2C`, the native blast shake request) was added to `game.local.toml`
and regenerated with `psxrecomp_cli.py generate` (see the D14 note above); one
generated line, codegen hash unchanged, savestates load. Diagnostics:
`DNTTK_QUAKE_TRACE=1` logs starts and each shaken image; the debug command
`render_replay` reports `plugin.quake`. See
[note 397](397-d44a-earthquakes.md).

## Shadow edges (D41F1)

Profile schema 73 adds the Modernized `shadow_edges` choice: `smooth` (default,
exact edges from the occluding triangles) or `simple` (one shadow-map texel).
`run.py --shadow-edges VALUE` saves it; the launcher passes
`DNTTK_SHADOW_EDGES` (always `simple` for Vanilla, which has no shadows). The
title hands it to every renderer with `psx_mod_gpu_set_shadow_edges`.
Developer switches: `PSX_SHADOW_EXACT=0` (never the exact test),
`PSX_SHADOW_XMAX` (exact tests per pixel, 0-16, default 2),
`PSX_SHADOW_PROF=1` (logs each renderer's GPU scene time every 240 frames when
the debug `frame_perf` timers are off), `PSX_SHADOW_TUNE`, `PSX_SHADOW_TILE`,
`PSX_SHADOW_NOX=1` or `PSX_SHADER_STRIP=exact|shadows|lights` (that layer
compiled out of the textured shader, for cost A/B), `PSX_SHADER_REFERENCE=1`
(with the console `light shadows reference`: the exact test at every pixel),
`PSX_SHADOW_XMARGIN="units fraction"` (exact-test self-hit margin, default
`1.5 0.0005`), `PSX_SHADOW_Q="skip exact - allowance"` (cost thresholds),
`PSX_SHADOW_DUMP=<dir>` (ids and edge flags of the first maps as PPM),
`PSX_WIDE_MARGINS=0` (full-width widescreen mirror), `PSX_GPU_PHASES=1` (GPU
timestamps per redraw phase, logged every 5 s) and `PSX_ALLOW_PTRACE=1` (lets
`eu-stack` or `gdb -p` attach to the game). `PSX_SHADOW_PROF=1` also logs each
renderer's map renders, redraws, batches and primitives every 5 s.
See [note 439](439-d41f-shadows.md) section 5.

## Security monitors (D53)

Profile schema 72 adds the Modernized `security_monitors` choice: `duke3d`
(default) or `ttk`. `run.py --security-monitors VALUE` saves it; the launcher
passes `DNTTK_SECURITY_MONITORS` (always `ttk` for Vanilla). The build makes
`ttk-security-monitor.pack` next to the executable from
`recomp/assets/ui/security-monitor` (`tools/local/build_ttk_security_monitor.py`,
every build, no disc input). No new hooks and no regeneration: the TV swap sits
in the near-clip object entry `0x80010000`. Framework edit: the GL present pass
draws the camera frame (`ttk_security_overlay_piece`). Developer switches:
`DNTTK_SECURITY_PACK` (pack path), `DNTTK_SECURITY_LIGHT="strength radius"`
(screen light, default `0.9 1800`), `DNTTK_KEYPAD_GLOW` (keypad self-lit
level, 64..255, default 255), `DNTTK_POWER_LIGHT` (power sign light, `1.8 1200`),
`DNTTK_SCREEN_LEVEL` (TV screen self-lit level, 64..251, default 230), `DNTTK_SECURITY_BOUNDS=0` (no TV bounds, A/B), `DNTTK_SECURITY_TRACE=1`. See
[note 432](432-d53-security-monitors.md).

## Dynamic lights (D41A)

Profile schema 71 adds the Modernized `dynamic_lights` choice: `on` (default)
or `off`. `run.py --dynamic-lights VALUE` saves it (`--settings` choice I); the
launcher passes `DNTTK_LIGHTS` (always `off` for Vanilla). No new hooks: the
sources use the existing entries `0x8006B73C`, `0x8006B270`, `0x80028A2C` and
`0x800412A4`, so no regeneration. Framework edits (host vertex world
positions, light lists in the replay stream, the GL textured shader) are in
`recomp/patches/time-to-kill-accepted-source.patch`; after adding globals to
the GPU sources, rerun `runtime/src/render_copy/gen_names.py` on the object
directory (`build-local/CMakeFiles/psx-runtime.dir/psxrecomp/runtime/src`) or
the render-thread copies fail to link. Developer: `DNTTK_LIGHT_TRACE=1` logs
light sources, `DNTTK_LIGHT_AMBIENT=<percent>` scales the original color of
lit surfaces. See [note 413](413-d41-lighting-case-study.md).
D41H: models take smoothed per-corner normals (console `light smooth
on|off|default` for a session comparison; developer `DNTTK_SMOOTH_LIGHT=0`,
`DNTTK_SMOOTH_CREASE=<degrees>`, `DNTTK_SMOOTH_TRACE=1`). The framework call
`psx_mod_gpu_host_vertex_world_normal` is a new render-copy global, so
`gen_names.py` was rerun.

## Crystal puzzles in any order (D22H7)

One hook (`0x80092DFC`, TIME TO KILL's crystal placement lines, called by the
generic crystal holder) was added to `game.local.toml` and regenerated with
`psxrecomp_cli.py generate` (see the D14 note above); one generated line,
codegen hash unchanged, savestates load. Developer: `DNTTK_CRYSTAL_ORDER=0`
off, `DNTTK_CRYSTAL_TRACE=1` logs retypes, portal opens and lines. See
[note 611](611-d22h7-crystals-any-order.md).
