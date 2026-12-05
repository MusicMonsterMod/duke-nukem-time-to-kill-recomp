# 613 - D19AJ arrow navigation at EDuke32 speed

Status: Done (user-accepted 2026-12-05). Modernized only; Vanilla keeps the original's menus.
Job: [D19AJ](../jobs/menus-ui.md#d19aj---arrow-navigation-at-eduke32-speed).
Builds on [note 592](592-d19b-menu-response.md) (D19B, repeat and tap
handling) and [note 607](607-d19z8-menu-layer.md) (D19Z8, the menu layer).
Labels: CODE (read in source), MEASURED (run here).

## The complaint

After D19Z8 a menu step reached the screen on the next present, but stepping
through a list with the arrows still felt heavy next to EDuke32, which runs
through its lists as fast as the keys repeat, its move sound rattling.

## How EDuke32 does it (CODE, local tree `research/eduke32`)

- **Keys.** `CONTROL_GetUserInput` (`source/mact/src/control.cpp`) reports a
  direction while `KB_KeyDown[sc_DownArrow]` is set; the menu takes it and
  `CONTROL_ClearUserInput` clears the key ("for keyboard keys we want the OS
  repeat rate, so just clear them"). `sdlayer.cpp` sets the key again on every
  `SDL_KEYDOWN`, system repeats included. So a held arrow steps once per
  system key repeat (on a stock desktop 500 ms, then 33 a second) and every tap
  steps once, in the next frame.
- **Pad.** The system does not repeat pads: `USERINPUTDELAY` 500 ms, then
  `USERINPUTFASTDELAY` 60 ms.
- **Sound.** Every step calls `S_PlaySound(KICK_HIT)` (`menus.cpp`).
  `S_GetSlot` (`sounds.cpp`) gives each call a new instance of the sound, up to
  `MAXSOUNDINSTANCES` 8; when all are busy it stops the one furthest along. Fast
  steps therefore stack, and a held key is a continuous rattle.

## How ours did it (CODE, MEASURED)

- Held arrows ignored the system's repeats and used D19B's own repeat: 350 ms,
  then one step every 100 ms, and never two steps in one drawn page image.
- On the title pages (main menu, DIFFICULTY, TWO PLAYER) a step waited in
  `title_cmds` for the frontend tick, 10 a second (D19J).
- The move sound is the original's call `0x8006bbd8(1)`, which only runs in
  the guest's menu tick, so its sounds started on a 10 Hz (title) or 30 Hz
  (pause) grid, and the pause pages kept one sound per tick (`pending_sound`).
- The original's call has a one-instance rule (descriptor byte 4 bit 2: skip
  when the same sound is still playing), but sound 1 (descriptor
  `00 01 14 00 02 40 28 23 ...`) does not set it; an SPU key-on trace showed
  fast taps stacking voices. The thud is about 250 ms (15 fields, key-on to
  end), sample at SPU `0x12f0`, pitch about `0x22c` with a small random
  jitter, ADSR `00ff` / `5fc0`.
- Lab (title, X key events, the desktop's 500 ms / 33 Hz repeat): a 3 s hold
  gave **10** steps; EDuke32 about 84.

## What changed (title code)

1. **Keyboard repeat.** `pc_input.cpp` counts a system key repeat of an arrow
   key (`note_menu_repeat`, `MenuKeys::*_reps`); the menu takes each as one
   more step. A key already held when a page opened does not repeat into it.
   Slider steps from key repeats do not accelerate (EDuke32's sliders do
   not; 33 plain steps a second cross a 0-100 slider in about the old
   accelerated time); the d-pad keeps the x5 after 1.2 s.
2. **Pad repeat.** EDuke32's 500 ms, then 60 ms, on SDL's clock. D19B's
   one-step-per-image rule is gone (the menu layer shows each step).
3. **Title steps at once.** An Up / Down on the main menu, DIFFICULTY or TWO
   PLAYER with nothing queued ahead changes the original's cursor at once
   (`title_command`), as the other pages do.
4. **The move sound as host voices** (`menu_click.cpp`). Each step starts its
   own voice at once in the title PCM mix (`ttk_audio_mix`): up to 8, the one
   furthest along stolen, as in EDuke32. The voice is the original's:
   - Learned once from a silent call of the original's own (`click_learn`:
     the effects slider set to 1 for that call, so the voice's volume is 0):
     the start address, pitch and ADSR it keys (`kon_latch`, voice
     registers). The sample's first 32 bytes are kept; when they change in SPU
     RAM the voice is learned again and the step uses the guest call meanwhile.
   - Volume by the original's formula (`0x80068018`): descriptor level (+6,
     `0x2328`) times the SOUND effects slider / `0x3fff`, read at each step;
     nothing plays when the sound system is down or the slider is at 0, as in
     the original.
   - Rendered with the framework SPU's own math: ADPCM decode, Gaussian
     interpolation, ADSR (Beetle's envelope), voice and main volume. The
     voice ends at the sample's END block.
   - `DNTTK_MENU_CLICK=guest` (developer A/B) keeps the old guest call.
   Confirm, back and the other sounds keep the guest call.

## Evidence (MEASURED, `recomp/analysis/d19aj`, local)

Lab: Xvfb `:78` started with `-ardelay 500 -arinterval 30` (the desktop's
`xset r rate 500 33`), keys by XTest, the same scripts for both games.
EDuke32 r10669 (private copy, `-nologo -nm`, a CON module muting every sound
but KICK_HIT) recorded from a null audio sink; ours at internal scale 1 with
private profile and cards, audio from the runtime's host tap.

| Scenario | EDuke32 | Ours before | Ours after |
| --- | --- | --- | --- |
| One tap | 1 step, 1 sound | 1, 1 | 1, 1 |
| Hold 3 s | about 84 (press + system repeats) | 10 | 84 steps, 84 voices (title and pause) |
| 30 taps, 50 ms apart | 30 | 30 | 30, 30 voices |
| 18 taps, 83 ms apart | 18 | 18 | 18, 18 voices |

D-pad (virtual Xbox pad, offscreen): tap 1 step, 1 s hold 10 (500 ms, then
60 ms), 3 s hold 43, 12 quick taps 12. SOUND slider: a 1 s key hold 18 steps;
holds stop at the ends. Host voice against a guest-played thud
(`DNTTK_MENU_CLICK=guest`, pause list, one tap each): the same peak (10188),
correlation 0.997-0.9999 over the attack and body, drifting later by the
original's random pitch draw (about 1 percent). The D19Z10 hover lab repeated:
0 sounds over 48 hover selection changes, keys, pad, clicks and back as before.

Voice start times logged in the game (pause list): the hold's first repeat
501 ms after the press, then a median of 33 ms between steps (reads at the
field rate). Audio envelopes (`cmp_pause.png`) show the same shape as EDuke32:
a thud, half a second, then a continuous rattle while held; each fast tap its
own attack.

## Limits

- The pitch jitter of the original's call is not reproduced: every host voice
  uses the learned pitch (one draw of the jitter, under 1 percent).
- Reverb is not applied to the host voices; the original keys this voice
  without it (MEASURED at the learning call: reverb bit 0, reverb off).
- Off the desktop, a held key follows that system's own repeat settings, as
  EDuke32 does.
