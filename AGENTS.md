# Agent instructions

Duke Nukem: Time to Kill PC recompilation (owned US SLUS-00583).
GitHub: https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp

## What this tree is

This GitHub repo holds the implementation under `recomp/`, plus the manual, job board, documentation and agent rules. Title source, patches, tools, tests and build definitions are tracked. `recomp/psxrecomp` and `recomp/recomp-ui` are pinned upstream submodules; our framework changes are tracked in `recomp/patches/time-to-kill-accepted-source.patch`.
Original media under `game/`, research, generated game code, builds, captures, player saves/cards and extracted retail assets stay local. Only `game/README.md` is tracked under `game/`.

## Git and GitHub

- Use only the MusicMonsterMod account on this repository.
- Implement and test selected work, then present it for user approval. Acceptance alone does not authorize the documentation/commit/push closeout: wait for the user to explicitly instruct it. Do not automatically commit or push.
- When authorized, commit authored implementation changes as well as documentation. Never restore a blanket ignore of `recomp/`. After framework edits, run `python3 recomp/tools/local/export_runtime_patch.py` and verify the patch against the pinned clean dependency.
- When authorized, commit and push as MusicMonsterMod. Do not attribute work to any other GitHub user.
- Never commit retail media, GRP/ISO/BIN dumps, BIOS, memory cards, `research/`, generated game code, build output, extracted retail assets, or anything under `game/` except `game/README.md`.
- "Generated game code" means the recompiler's output (`recomp/generated/`) and anything that reproduces the game. Small exact ports of individual game routines written for a job (`recomp/src/ttk/native_pose.cpp`, `native_hit.inc`: the kind of matching rebuild a decompilation makes, useless without the owned disc) are tracked title code. Keep them narrow and purpose-built. User decision, 2026-11-29 (D17BF12).

## Game work

- Modernized is the default profile. Vanilla stays available, unchanged in play, with `run.py --vanilla` (one launch, not saved).
- Modern controls mean independent movement, camera, and weapon aiming, not keyboard remapping alone.
- Job board: `MODERNIZATION_JOBS.md` (vision, job table, rules); job descriptions and work logs in `jobs/<category>.md`, the dated session log in `jobs/log-YYYY-MM.md`; check with `python3 scripts/ci/check_jobs.py`. Status evidence: `documentation/00-status.md` and `documentation/09-handoff.md`.
- Level geometry follows the game's own standards: room vertices on its grid (1024 units across, 128 in height, room origins on the grid), its world-piece format (GT3/GT4 tiles, one texture tile per grid cell, painted vertex colors) and its level-design conventions. Fixes and changes to level geometry stay within them; no off-grid or free-form host geometry in a level. Read the level geometry guide first: `documentation/617-d17br-level-geometry-guide.md` (D17BR: format, measured conventions, fix checklist). User rule, 2026-12-05 (D17BQ).
- Level endings follow the level-end standard in `documentation/622-d36q-level-end-kinds.md`: two kinds, as in Duke 3D (the nuke button, the end-of-level sector). Every end plays the time slip (D36Q); a teleporter exit flares first (D36P), an area exit slips at once. The kind follows from how the level actually ends, never a per-level table or level number, so later and custom levels end correctly. User rule, 2026-12-06 (D36Q; owned framework D36R).
- No Linux-only code: the game must be portable by anyone, consoles included. Use SDL3, standard C/C++ and OpenGL; keep any system-specific call behind a small platform layer with a working equivalent elsewhere, never a feature that exists on one system only. User rule, 2026-12-25 (D24M).
- Release simplicity is fixed: download, put the disc image in `game/` beside it, run. No tools to install and no commands. User rule, 2026-12-25 (D24; `documentation/704-d24-release-design.md`).
- For new custom meshes or mesh/material art revisions, read the accepted style guide `documentation/265-native-mesh-art-style.md` first. Use D08A28 revision 5 as the reference for angular geometry, effective texel density, UV mapping and painted materials; validate in game, not only Blender.
- Duke's nuke symbol, wherever it is drawn (game, menus, icons, banners, thumbnails): bright (yellow) blades straight up, lower left and lower right; dark gaps upper left, upper right and straight down; a bright hub inside a dark ring. On a yellow disc the black blades therefore point upper left, upper right and down, never one black blade straight up. A dark symbol on a light ground follows the dark parts. The loading logo is the reference: `recomp/assets/models/loading_logo/build_logo.py`. User rule, 2027-01-01.
- For first-person body/arms, weapon/item presentation, interactions, clipping or quick-kick visual work, read the accepted D36 audit `documentation/257-d36-first-person-presentation-audit.md` first. Preserve its evidence labels, ownership boundaries and regression requirements. D36G-L are report-only implementation proposals until explicitly selected.
- For future first-person arm reports, start with the accepted D36H5 design in `documentation/305-d36h5-contact-arm-rig.md` and the repair guide in `documentation/306-d36h5-interaction-arm-coverage.md`. Identify the actual presentation owner and current slot contents; preserve failing private saves. D36H6 retains unverified broader coverage.
- When the user reports performance problems, promptly check the computer's state as well as gameplay logs: Timeshift/rsync and other backups, updates, CPU load, disk I/O pressure, memory/swap and relevant system events. Correlate historical activity with the reported session; a later idle machine does not establish conditions during the slowdown. Do not assume a game regression or change code before investigating host contention. Distinguish confirmed slowdowns, suspected causes and reproducibility; background activity alone does not prove causation. User instruction, 2026-10-24; see the handoff's slot 12 mantle report.
- `$continue-duke-recomp` (Codex) or `/continue-duke-recomp` (Claude Code) lists jobs and waits for a choice. Listing does not start a job.
- Do not mark a job In progress, edit gameplay code, build, or launch the game just to show the list.
- Never hand-edit generated recompilation C, overwrite original media, or use the player's memory cards.
- If the player's game is open when work needs to build, test or launch, close it (debug `quit` on port 9123, or end the process) and continue. The user gave standing permission on 2026-10-01. Never touch their saves or memory cards.
- During selected coding work, agents may launch the game as needed for testing without asking again. Prefer background/offscreen diagnostic runs with private settings and test save/card copies. Use a foreground window only when visual verification genuinely requires it. The user gave standing permission on 2026-10-04.
- Menu work owns the screen (Modernized): any change to a menu or menu-like screen (prompts, hover, keys, pointer) makes it one of our own pages in `recomp/src/ttk/game_menu.cpp`, drawn by us and reading our input, as the pause, death, title and statistics pages are. Never patch the original's drawing or pad read in place: our pages are what removed the original menus' input latency. Vanilla keeps the original screens. User rule, 2026-12-10 (D19Z12).
- Inventory cheats never give back a mission item already used at its lock (Modernized; user rule 2026-11-20, D60): `dnstuff`, `dnkeys` and `dnitems` keep used items used, so the mission inventory's USED marker and level devices (the FAMILY JEWELS wheel) stay consistent. Keep this in any future cheat or inventory work.
- Dev sessions on the desktop build and test the normal `build-local` (seconds per edit). Do not run the LTO+PGO build (`optimized_build.py`) during jobs or closeouts unless the user asks; it is for end of day, field laptop and the TV PC copies, releases and performance measurements. Closeout replies offer it in one line. User rule 2026-11-26, D62; see `documentation/04-build-and-run.md`.
- After a selected job, give a launch command such as `python3 recomp/tools/local/run.py` from this workspace.

## Writing

Use ASCII hyphen-minus `-` only. Do not use Unicode em dashes (U+2014) or en dashes (U+2013).

Write US English everywhere: menus, in-game text, notices, console replies, launcher output, documentation, job files, code comments, test names and messages, commit messages, and replies to the user (color, center, behavior, canceled, gray, `-ize`; not `colour`, `centre`, `behaviour`, `cancelled`, `grey`, `-ise`). Names that a profile, save, script or player types (environment variables, settings keys, console commands and aliases, file names) keep their spelling unless a rename is agreed with migration. `scripts/ci/check_spelling.py` (run by `scripts/ci/check_repo.py` and CI) rejects British spellings in prose, comments and strings; add a genuine exception (a kept alias, a quotation, history) to `scripts/ci/spelling-allow.txt`. User rule, 2026-12-02, D69 (note 595).

Never quote the user anywhere tracked or pushed: job logs, notes, status/handoff, the job table, code comments and commit messages. Write `User accepted.` for acceptance, paraphrase reports and decisions in neutral technical wording, and leave out session framing such as working autonomously. Never name the user's machines; they are the desktop, the field laptop and the TV PC. `scripts/ci/check_repo.py` rejects attributed user quotes, and private host names when a local list exists (`~/.config/dnttk/private-names`). User rule, 2026-11-29.

## Private paths

Never write the local account name or an expanded personal home directory into
tracked documentation, Markdown, reports, logs, asset metadata or examples.
Use repository-relative paths for workspace files, `~/` for home-relative
references, and `$HOME` in shell commands. Redact copied diagnostic output before
saving it. For other machines use `<redacted>` as the username placeholder.
Run `python3 scripts/ci/check_repo.py` before an authorized commit; fix privacy
failures without recording the offending username in the fix or its notes.
Give launch commands from the workspace root: `python3 recomp/tools/local/run.py`.
