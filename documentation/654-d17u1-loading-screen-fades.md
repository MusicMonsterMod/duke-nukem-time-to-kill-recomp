# D17U1 - Fades into and out of the loading screens

Job: [D17U1](../jobs/graphics.md#d17u1---fades-into-and-out-of-the-loading-screens).
Builds on [D17U](141-d17u-loading-screens.md) (the loading screen's draw and
its three callers), [D20L](645-d20l-level-end-vistas.md) (the level-end page)
and the present tint of D39B ([note 370](370-d39-screen-flash-framework.md)).
Status: Done, user-accepted 2026-12-16 after a playtest on the real display.

## Where the loading screen appears (survey, 2026-12-16)

Offscreen, private profile and blank private cards, present shots about every
70 ms with the game mode and the loading-image count (D17U's capture counter).
Mean brightness of each shot (0-255) shows the cuts.

| Path | Original presentation | Cuts |
| --- | --- | --- |
| Intro (after the opening movie) | DUKE NUKEM / TIME TO KILL in orange over the backdrop, the bare backdrop, the red title, then the spinning logo (letterboxed) under the red title for about 6 s, then the attract demo with PRESS ENTER | backdrop -> logo (a hard cut, with one frame of a smaller picture before it); logo -> demo (hard cut) |
| NEW GAME (title, SELECT AN EPISODE, CHOOSE DIFFICULTY LEVEL over the demo) | the menu over the demo, a few black frames (mode 0 -> 1), the logo, the level | menu -> black -> logo (hard cuts); logo -> level |
| Level end, CONTINUE (D20L page over the vista) | the page, black at once (D20L's phase 2) for about 0.5 s while the original statistics run unseen, the logo, the next level | page -> black -> logo (hard cuts); logo -> level |
| Pause or death screen, RESTART LEVEL; challenge REPLAY LEVEL / GIVE UP | the page, black frames, the logo, the level | page -> black -> logo; logo -> level |
| Console `level` (developer) | play, the logo, the level | play -> logo; logo -> level |
| LOAD GAME (any page) | a savestate restore: no loading screen | none |
| MAIN MENU / QUIT TO MENU | the original's game-over picture (mode 3), then the title: no loading screen | not in this job |

Levels load behind the logo; the level itself starts on its own fade (the
original's), so its cut stays, as the job asked.

## The rule

Modernized, Polymorph, host time (the same at any display rate; the game, its
CD reads and its pace are untouched). Vanilla and Classic keep every
original cut.

1. **Into a loading screen:** the last picture before the cut holds and fades
   to black in 250 ms (smoothstep); the screen under it switches unseen.
   Black holds until the loading screen's first image, which fades up in
   300 ms.
2. **Out of a loading screen** into anything but a level (the intro's attract
   demo): the same, the last loading picture held and faded out, the demo
   fading up.
3. **Out of a loading screen into a level:** the cut stays.
4. With no picture kept (a cut from unpaused play, as the console's `level`),
   the cut goes to black at once and the loading screen fades up.

Black, not a cross-fade: the loading screen is a resting point between two
unrelated pictures, as in Quake and Half-Life, and a fade through black needs
no second live picture.

## How

- **Held picture (framework).** `psx_mod_set_present_hold` (OpenGL): asked on
  every present just before the band shear and the tint, with the tint's slot
  (-3 a blank present). It returns 1 to keep the present's whole window (the
  picture, the HUD overlays and the menu layer) in one texture, or 2 to draw
  that copy instead of the live picture. While a held picture shows, the tint
  covers the whole window (the held picture's own letterbox can differ from
  the live one's). Exported in the runtime patch.
- **When a picture is kept** (`screen_fade_hold`): only where a cut can come
  next: the title's screens (mode 0), a page over a paused game, a loading
  screen and the level-end page. Never in unpaused play (measured: no copy in
  6 s of play), so play pays nothing.
- **Cuts.** A loading image (the logo draw `0x80025554` from one of its three
  callers) after another screen was composed; a composition in mode 0 within
  250 ms of a loading image (the demo after the intro's logo); the game mode
  switching between 0 and 1 on a present after a kept picture (NEW GAME, the
  title's level choice); and our own actions: CONTINUE on the level-end page,
  RESTART LEVEL (pause and death), the challenge stages' REPLAY LEVEL and
  GIVE UP. A stop in drawing during a load is not a cut (no other screen was
  composed in between).
- **Fade-in.** At the first loading image after the cut, or a composition in
  another game mode; after 1.5 s of black with neither, whatever shows fades
  up.
- **D20L.** CONTINUE starts the cut before the page leaves, so the page and
  vista are the held picture. The vista's own black (phase 2, also SAVE GAME's)
  now ramps up over the same 250 ms instead of appearing at once.
- Code: `recomp/src/ttk/screen_flash.cpp` (`screen_fade_*`),
  `frame_replay.cpp` (tint, hold, hooks), `game_menu.cpp` (the owned cuts).
  Developer trace `DNTTK_FADE_TRACE=1`; debug `render_replay` ->
  `loading.fade` (`phase`, `last`, `cuts`, `held`, `fade_ins`, `timeouts`,
  `keeps`).

## Evidence (offscreen, the desktop GPU, rate 120 profile copy)

Mean brightness per shot, about 70 ms apart (`o` fade-out, `i` fade-in):

| Path | Before | After |
| --- | --- | --- |
| CONTINUE | 39 (page) -> 0 -> 0 -> 17 -> 24 (logo) | 39 -> 25 o -> 6 o -> 0 -> 0 -> 1 i -> 6 i -> 14 i -> 21 i -> 24 |
| NEW GAME | 22 (menu) -> 0 -> 25 (logo) | 22 -> 9 o -> 7 o -> 1 -> 1 i -> 8 i -> 16 i -> 23 i -> 25 |
| Pause RESTART LEVEL | 23 (page) -> 21 -> 0 -> 15 (logo) | 23 -> 7 o -> 1 o -> 1 i -> 6 i -> 14 i -> 21 i -> 24 |
| Intro logo -> demo | 25 (logo) -> 13 (demo) | 25 -> 23 o -> 10 o -> 0 -> 3 i -> 9 i -> 13 |
| Intro backdrop -> logo | 22 -> 25 | 22 -> 19 o -> 16 o -> 10 o -> 0 -> 5 i -> 13 i -> 20 i -> 25 |

The trace shows one cut and one fade-in per path; loading time is unchanged
(the guest is untouched, only presents change).

## Limits

- Death RESTART LEVEL and the challenge stages' REPLAY / GIVE UP were not
  reached offscreen (the lab's test hit did not kill Duke); they use the same
  cut call as pause RESTART LEVEL.
- The intro's other cuts (orange title -> bare backdrop -> red title) are
  not loading screens and are left to the intro sequence review. D18F now
  keeps them unseen: black from the copyright card until the loading screen
  fades up ([note 657](657-d18f-owned-movies-and-cards.md)).
- Judged offscreen only; the user judges the feel on their display.
