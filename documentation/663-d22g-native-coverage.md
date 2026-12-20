# D22G - Per-level native and interpreted coverage

Status: **Done, user-accepted 2026-12-20**. It fills the campaign matrix's Native column
([note 330](330-d22e-campaign-matrix.md)). Build: `build-local` at `d06d617`
plus the `dirty_ram_regions` debug command below. This was measurement only:
no gameplay code changed.

## Route

There is one offscreen run of the D22F campaign chain
([note 600](600-d22f-load-handoff-sweep.md)). It starts with a new game from
the title, in first person, at 60 Hz, with `dnkroz` on. It then goes through
every campaign level in campaign order (0, 1, 2, 3, 27, 5, 6, 7, 8, 28, 9, 10,
11, 12, 29) and into the ending. Each level has three measured phases:

- **Load**: from CONTINUE on the previous level's statistics screen (level 0:
  from the title's new game) to 2.5 s after gameplay resumes.
- **Play**: the same scripted moves in every level for 12 s: walk, turn,
  strafe, fire and back.
- **Exit**: `endlevel`, the level-end time slip, the statistics page (our
  page 15) and CONTINUE.

After MOLOCH's statistics screen, the run measured a further 200 s of the
ending movies.

The run used private card copies, a private port and profile, the offscreen
SDL driver and dummy audio. The player's saves and cards were hash-checked
before and after, and were unchanged.

**Host:** the desktop was busy with a separate video render (six ffmpeg
processes, load average 30-44 on 16 threads). The counters below count guest
work (instructions, dispatches) and are normalized per guest field, so host
load does not change them. The wall-time shares (last section) were taken
under that contention and are indicative only. The idle-host figures are in
[note 355](355-d23g-step3-overlay-interpreter.md).

## Counters

| Counter (debug port) | What it counts |
| --- | --- |
| `dispatch_stats.static_hits` | Dispatch-loop entries into compiled main-EXE (and BIOS) functions. Direct calls between compiled functions are not dispatches and are not counted: almost all game code runs that way. |
| `dispatch_stats.miss_total` | Targets with no compiled function and no runnable RAM code (`psx_unknown_dispatch`): a real coverage hole. |
| `dirty_ram_stats.insns_run` | Instructions run by the dirty-RAM interpreter: runtime-installed kernel code, the game's self-patched EXE pages, and level overlays with no compiled library. |
| `dirty_ram_regions` (new) | The interpreter's whole PC table summed by address range: kernel/BIOS low RAM `< 0x10000`, main EXE `0x10000-0xCA968`, level overlay window `0xCA968-0xCE0AC` (the largest `LEVELxx.OVR`), other. |
| `overlay_loader_status.dispatch_native` / `dispatch_interp_fallback` | Entries into overlay code that ran a compiled library / fell back to the interpreter. |
| `native_function_calls` | Calls taken by trusted native bodies (D17BF10: pose, hit, crowd and sight routines). |
| `text_native_blocked`, `text_diverged_pages`, `text_exact_mismatches` | Dirty-code checks: compiled-body entries refused because their text changed, diverged text pages, and failed exact compares. |

The PC table does not hold branch delay slots (counted only in `insns_run`)
or blocks that an interrupt longjmp leaves part-way. In play this is 17-20%
of interpreted instructions: the "unattributed" share below. The precise
slicer stepped no instructions anywhere on this route
(`dirty_ram_regions.precise_insns` = 0).

## Per level

The main EXE runs as compiled code in every level. Interpreted figures are
guest instructions per field. 60 fields/s gives 37k-90k instructions/s in
play, against roughly 50 million guest instructions/s, so under 0.2% of guest
work. Misses are summed over load, play and exit. The overlay dispatch and
dirty-text figures are for the play phase.

| Idx | Name | Interp insns/field (load / play / exit) | Play interp split: kernel / EXE / overlay / unattributed | Overlay dispatch native / interp | Trusted native calls | Misses | Text blocked / diverged pages / exact mismatches |
| ---: | --- | --- | --- | --- | ---: | ---: | --- |
| 0 | TIME TO KILL | 3.9k (boot + new game) / 793 / 770 | 52% / 11% / 18% / 19% | 0 / 215,638 | 7,530 | 0 | 6,307 / 1 / 3,790 |
| 1 | DUKE HILL | 1.3k / 1.4k / 1.3k | 29% / 5% / 48% / 18% | 0 / 277,708 | 10,898 | 0 | 7,435 / 1 / 4,240 |
| 2 | MINER 69ER | 1.3k / 1.5k / 744 | 28% / 5% / 50% / 17% | 0 / 262,022 | 21,094 | 0 | 8,534 / 1 / 4,240 |
| 3 | GOLD AND GUNS | 1.0k / 619 / 535 | 66% / 12% / 2% / 20% | 0 / 139,576 | 3,204 | 0 | 5,739 / 1 / 4,260 |
| 27 | THE REAPER | 1.1k / 760 / 738 | 54% / 10% / 17% / 19% | 0 / 146,827 | 6,300 | 0 | 6,571 / 1 / 4,240 |
| 5 | OBEY OR DIE | 1.1k / 984 / 681 | 42% / 9% / 31% / 18% | 0 / 166,447 | 7,792 | 0 | 7,691 / 1 / 4,240 |
| 6 | FAMILY JEWELS | 1.1k / 930 / 807 | 41% / 8% / 33% / 18% | 0 / 202,376 | 8,748 | 0 | 14,502 / 1 / 4,248 |
| 7 | RESISTANCE IS FEUDAL | 1.1k / 634 / 1.1k | 65% / 12% / 3% / 20% | 0 / 139,696 | 8,416 | 0 | 6,194 / 1 / 4,240 |
| 8 | HOLY TERROR | 1.0k / 630 / 518 | 65% / 12% / 3% / 20% | 0 / 139,354 | 4,093 | 0 | 5,985 / 1 / 4,240 |
| 28 | WING'ED DEATH | 1.0k / 746 / 718 | 55% / 10% / 16% / 20% | 0 / 180,687 | 3,197 | 0 | 7,386 / 1 / 4,240 |
| 9 | PIG FACTORY | 1.2k / 1.1k / 821 | 39% / 8% / 35% / 18% | 0 / 214,309 | 8,808 | 0 | 8,256 / 1 / 4,240 |
| 10 | HOG HEAVEN | 1.1k / 810 / 686 | 51% / 9% / 22% / 18% | 0 / 147,984 | 5,533 | 0 | 5,737 / 1 / 4,240 |
| 11 | LET THE GAMES BEGIN | 1.0k / 633 / 597 | 65% / 11% / 4% / 20% | 0 / 139,365 | 3,094 | 0 | 6,930 / 1 / 4,240 |
| 12 | BLOOD BATHS | 1.3k / 1.4k / 1.3k | 30% / 6% / 46% / 18% | 0 / 221,338 | 4,384 | 0 | 9,462 / 1 / 6,918 |
| 29 | MOLOCH THE GATEKEEPER | 1.1k / 831 / 729 | 49% / 9% / 23% / 19% | 0 / 146,338 | 11,117 | 0 | 6,214 / 1 / 4,250 |
| - | Ending (200 s) | 325 | 79% kernel, overlay 0 | 1 / 667,469 | - | 0 | - |

Other results, in every phase of every level: interpreter aborts 0, guard
yields 0, and the unknown-dispatch log empty at the end of the run. Every
`LEVELxx.OVR` in RAM matched the disc after arrival, except level 0's known
two-byte scratch difference (note 600). Static dispatch-loop hits ran at 73-77
per field in play in every level.

## What runs natively and what is interpreted

- **Native:** the main EXE (compiled, with dispatch-loop hits in every phase
  and no misses), the trusted native bodies (D17BF10, called in every level),
  and MOVIE.OVR's compiled library in the ending (`dispatch_native` 1 there,
  one entry into the movie player). Since D17BF9/D17BF10 `native_pose.cpp`
  calls the normalize core `0x800b3d9c` itself, so the cached library for
  that routine is no longer entered in play. D23G step 3 counted it at 6k-25k
  calls/s; here `dispatch_native` is 0 in play.
- **Interpreted, by design:**
  - Kernel and BIOS code that the BIOS installs in low RAM at run time (CLAUDE.md rule 18). It is the largest share in most levels, led by the B0 call vector at `0x800000b0` and the interrupt handler at `0x80002818`.
  - The game's self-patched EXE pages around `0x800b4478` (one diverged text page in every level; 5-12% of interpreted instructions).
  - Each level's own overlay code (2-50%, from 187 distinct overlay PCs at level 0 to 796 by level 29). No level overlay has a compiled library: the overlay cache holds only MOVIE.OVR and the math routine (D23G step 3, note 355).
- **Level overlay share follows the level:** DUKE HILL, MINER 69ER and BLOOD
  BATHS run the most overlay code (46-50% of their interpreted instructions,
  about 1.4k instructions per field). GOLD AND GUNS, RESISTANCE IS FEUDAL,
  HOLY TERROR and LET THE GAMES BEGIN run almost none (2-4%).

## Wall time (indicative, host under load)

`phase_profile` over each play window gave an interpreter share of 2.9-4.9%
and a static (compiled) share of 63-87% of the emulation thread. D23G step 3
measured 0.9-3.1% interpreter share on an idle host. The higher figure here
is consistent with the contention, but it is not separated from it.

## Problems traced to interpretation

None. There were no dispatch misses, interpreter aborts or guard yields on
the route. Interpreted work stays under 0.2% of guest instructions in every
level, and its thread share is the one D23G step 3 already judged too small
to win back. No D23G item or new job follows. The interpreted kernel and
self-patched pages are the faithful rule-18 path, not a coverage gap.

## Limits

- One scripted route per level: arrival at the level start, 12 s of the same
  moves, and an `endlevel` exit. Level areas the route does not reach (later
  rooms, bosses fighting, every enemy type) may run overlay code not seen
  here. This is not exhaustive dynamic coverage.
- Natural exits (portal, lift, end sector) were not played in this run. D22F
  covers them for handoff.
- First person, Modernized, difficulty from a new game, 60 Hz. Third person
  and Vanilla were not measured.
- The challenge stages (21-26) are outside the campaign matrix (D22N, V2).
  D23G step 3's interpreter rates already cover them.

## Tooling

- New debug command `dirty_ram_regions` (framework, in the accepted runtime
  patch). Example: `{"cmd":"dirty_ram_regions","edges":"0x10000,0xCA968,0xCE0AC"}`
  returns `insns_run`, `precise_insns` and, for each address range, `insns`,
  `hits`, `entries` (dispatches from native code), distinct `pcs` and the top
  four PCs. It sums the whole PC table on the server. `dirty_ram_stats`'
  per-PC list stops at its 32 KB reply (about 350 entries), so a sum of that
  list undercounted by a third at load.
- `g_precise_insns_run` counts the precise slicer's steps, which no PC entry
  carries.
- Lab (local, `recomp/analysis/d22g/`): `cov.py` (the chain with phase
  snapshots; `STEPS`, `PLAY_S` and `END_WAIT` environment variables) and
  `summarize.py` (tables from `cov.json`). It reuses the D22F lab.
  Statistics-screen pitfall for later labs: the statistics screen is our page
  15 (D19Z12), so wait for the owned page in `render_replay.game_menu`, not
  for game mode 2. Then put the cursor on CONTINUE (item 0) and press Enter.
