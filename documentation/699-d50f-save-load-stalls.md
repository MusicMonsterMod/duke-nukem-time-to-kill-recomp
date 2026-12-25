# 699 - D50F: saving and loading without the stalls, clear notices

2026-12-25. User accepted. Notices are Modernized only; the load and save
timing changes serve both profiles.

## Measured

Private offscreen game, copies of real saves, Duke walking, custom graphics,
one game at a time. Four saves and four loads per run. "Stop" is time between
two images over 8.5 ms, within 1.9 s after the key. An image lasts 4.2 ms at
240 Hz and 5.6 ms at 180 Hz.

| Run | Before: stops per load, ms | After: stops per load, ms |
|---|---|---|
| TIME TO KILL, 240 Hz | 79, 87, 91, 80 (mean 84) | 40, 43, 41, 53 (mean 44) |
| HOG HEAVEN, 180 Hz | 88, 81, 112, 82 (mean 91) | 58, 39, 44, 49 (mean 48) |

| Part | Before | After |
|---|---|---|
| Load: file read and inflate | 22-27 ms stop | beside the game, no stop (16-39 ms) |
| Load: first image of the loaded scene | 39-51 ms | 39-49 ms (unchanged) |
| Load: about 1.6 s later | 14-20 ms stop | none |
| First save of a session, on the game thread | 9.4-10.6 ms | 4.9-5.4 ms |
| Longest image over the saves | 13-15 ms | 7-9 ms |

The longest single stop of a load is therefore not shorter: it is the scene
change. No run had an audio underrun. Loading from the pause state after a menu
save took 78-90 ms before the first image (105 ms before, one run).

## Causes and changes

- **Load** (`savestate.c`, `boot_state_unpack_file`): the emulation thread read
  the file twice and inflated it. A helper thread now does it while play goes
  on; the safe point only applies it (2-5 ms). A save asked for before the load
  lands first, and a save to the same slot discards what was read. Netplay
  loads keep the direct path.
- **1.6 s later** (`level_lights.inc`): the neon scan ran 45 ticks after every
  load and forked the redraw workers again. After a savestate load it runs at
  the next tick, and the workers are forked again only if the set changed. A
  load into another level still does it.
- **First save**: the buffer is allocated and touched at startup, and kept out
  of the workers' forks (12 MB).
- **Notices** (`ttk_savestate_notice`): GAME SAVED - SLOT NN, THE GAME COULD NOT
  BE SAVED TO SLOT NN, GAME LOADED - SLOT NN, SLOT NN COULD NOT BE LOADED; 3 s,
  failures 6 s, sent when the file is complete. SAVE GAME, LOAD GAME and the
  statistics page use their own line and no toast. Vanilla keeps the
  framework's text.

## Older faults fixed on the way

- **Picture stopped after a load during the intro.** With redraw-only live
  frames the game's own image is never captured; a movie or blank present
  dropped the last capture and `gl_renderer_rp_tick` then refused every present
  until a menu drew live frames. Redraws need no capture, so it presents them.
  Before: 0 images a second on both builds. After: six test loads out of six kept
  presenting.
- **Damaged save.** Sections were applied one by one until the damage was
  reached, so the refused load had already replaced part of the running game
  (black picture seen). The whole file is now checked first, required sections
  included, and the game is left untouched.

## Fidelity and checks

- Written files read back and compared with the capture: identical, 4 of 4 in
  HOG HEAVEN and 6 of 6 in TIME TO KILL.
- Nine loads over seven slots and three levels: the same count of sign faces and
  glowing props as the old build in each.
- Read-only folder: F6 and SAVE GAME report the failure, the old file is
  unchanged, no temporary file stays. File cut in half, 400 bytes damaged, file
  deleted, F6 then F9 at once, F9 twice, save and load staged together: correct
  result and notice each time.
- `level_end_lab.py --levels 1 --save` passes, and now keeps a picture of the
  statistics page after a save.
- Vanilla: save and load work, with its own notice.
- The player's files are unchanged (hashes).

## Limits

- Offscreen measurements on one machine.
- The session behind the original report was not reproduced: the later logs hold
  no failed save.
- Not built or run on Windows. Netplay loads were not run.
- Opening SAVE GAME takes about 116 ms to its first image, as before.
