# D18F - The recomp's own movies and cards

Job: [D18F](../jobs/campaign-performance.md#d18f---recomp-owned-fmv-playback-and-replacementmod-foundation).
Status: Needs playtest (2026-12-17). Builds on [D18](281-d18-fmv-reliability.md)
(the movie inventory and routes), [D19Z12](../jobs/menus-ui.md) (our game
over page), [D19Z8](../jobs/menus-ui.md) (the menu layer), [D20L](645-d20l-level-end-vistas.md)
and [D17U1](654-d17u1-loading-screen-fades.md) (fades).

## Why

Every movie and full-screen picture was played by the PlayStation's own code
in the emulated CPU: the movie overlay's software VLC, the emulated MDEC, the
emulated CD streaming XA sound through the emulated SPU. That made them slow
to skip (a startup that ignored Escape until PRESS START), impossible to
replace, and tied to the PlayStation's screen modes (the intro squeezed to
half height). This job moves them to the host: decoded, timed, mixed and
drawn by the recomp, with the game left only waiting for fields to pass, and
gives each one a replacement slot.

## Every place the game shows a movie or a full-screen picture (owned SLUS-00583)

A full sweep: `jal` cross-references in the executable for the movie player,
its eight wrappers, the still decoder and the still screen; then every Mode 2
Form 1 sector of the disc for the same call words (overlays included). The
only call outside the executable (LBA 85015) is a chance match inside
`INTROA.STR`'s picture data.

| What | Code | Shown |
| --- | --- | --- |
| Movie player | `0x800aaea8(a0 clip, a1 skip)`, returns 0 played, 1 skipped, -1 error | from the eight wrappers only |
| Wrappers | `0x800aa9d8 + 0x50 n`: load MOVIE.OVR (`0x800aad0c 0x1ac`), screen mode (`0x800aad7c` 0xb 15-bit, 0x4b 24-bit), play, `0x800204a0(0x18)`, `0x8001fab4` | below |
| Clip table | `0x800c6764`: `{frames, sector}` per clip, from the disc base `0x800d7178` (23) | |
| Startup | `0x8001b528`: INTRO `0x8001b59c`, GTLOGO `0x8001b5a4`, RTOPEN `0x8001b60c` (only with four pad states held), 3DRLOGO `0x8001b614`, LOGO `0x8001b61c`, the copyright card `0x8001b3d4(2)` at `0x8001b624` | every launch |
| Copyright card | `0x8001b3d4(file)`: allocate 64 KB (`0x8002b8bc`), `0x800204a0(0x1c)`, load the file (`0x8001c02c`), decode (`0x800aac58` -> `0x800ab55c`, 512 x 240), display on, then hold: a button counts after 600 units, 2400 units (8 s) at most; counters `0x800bcba4` and `0x800c0bd0` advance each pass; `0x8002b9f4(1)` | every launch |
| Ending | `0x80028120`: on level 29 (`0x800bc570 == 0x1d`): VICTRY, KILT when the difficulty `0x800c3d7c` is 3, CREDIT | after MOLOCH |
| Game over screen (mode 3) | init `0x800281e8`: one of seven FAIL cards, never repeated until all are shown (used table `0x800d2680`), file `0x164 + n` into `0x800d2690`; tick `0x80028318`: decode it (`0x800aac58` from `0x80028374`); `0x800283a0`: the wait and CONTINUE (our page since D19Z12) | quit to menu, give up, game over |
| Replay selector | `0x800c3d80` (1 INTRO, 2 VICTRY, 3 CREDIT, 4 KILT), set by the four movie pad cheats (`0x80083b30`, `0x80083b5c`; note 560), played by mode 3 (`0x80028404` - `0x80028434`) | cheats |

Disc media (`/MOV`, `/DATA`):

| Clip | Frames (table) | Size | Notes |
| --- | --- | --- | --- |
| INTRO | 2160 | 320 x 240 | 24-bit, shown in a 480-line interlaced mode at rows 120-359 |
| GTLOGO | 120 | 320 x 192 | |
| 3DRLOGO | 150 | 320 x 240 | 24-bit |
| LOGO | 150 | 320 x 240 | the n-Space logo; 24-bit |
| VICTRY | 500 | 320 x 240 | |
| KILT | 95 | 320 x 240 | "Duke Wallace" |
| CREDIT | 3300 | 320 x 240 | 220 s |
| RTOPEN | (startup, held buttons) | 320 x 240 | |

All are STR at double speed (150 sectors a second, 15 frames a second), MDEC
bitstream version 2 only, sound XA file 1 channel 1, 37.8 kHz stereo. The `B`
files (640 x 192) are not in the table. The stills are BS version 2, 512 x
240: COPY.BS (LBA 23832, the copyright card), FAIL00-06.BS (23877, 23886,
23895, 23905, 23913, 23923, 23933: the pig cop parodies: Tutankhamun, Abu
Simbel, the Lincoln Memorial, the Mona Lisa, a Rockwell self-portrait, dinner
with Duke's head, Mount Rushmore), and WARNING.BS (23979, an anti-piracy
notice no code path was found to show).

## The decoder (`src/ttk/movie_codec.cpp`, `movie_str.cpp`)

- The VLC as the game's (MOVIE.OVR `0x800cb07c`): MPEG-1 table B.14's 111
  codes with the PSX escape (6-bit run, 10-bit level), "10" the end of block,
  bits MSB first from 16-bit little-endian words; DC 10-bit signed.
- The rest exactly as the runtime's Beetle-faithful MDEC
  (`psxrecomp/runtime/src/mdec.c`): the dequantize rounding, the IDCT with
  its 9-bit wrap, the reduced-precision color conversion, with the tables the
  game uploads (MOVIE.OVR `0x800cb4bc` quantizer, `0x800cb540` IDCT matrix:
  the standard PsyQ ones).
- `StrDemux` assembles frames by number, chunk and size; audio sectors go to
  the runtime's own XA decoder (`cdrom_host_xa_read`), 2016 frames a sector at
  37.8 kHz, exactly 2352 at 44.1 kHz.
- Speed: about 1.5 ms a frame on the desktop.

**Proof of equivalence.** `tools/local/movie_lab.py`: `decode` decodes every
frame of the eight clips and the nine stills from the owned disc (10,776
frames, none malformed) and hashes each picture (SHA-256 of the 15-bit and of
the 24-bit picture); `original` runs the game with its own player
(`DNTTK_MOVIES=original`) and grabs the display area every quarter second;
`compare` looks for every grab among the decoded pictures at every row a
picture can sit, 15-bit and 24-bit. Result (`research/d18f-movie-lab/baseline`):
272 of 350 grabs match a decoded picture bit for bit: every grab of every
movie and of the copyright card (GTLOGO 63, INTRO 113, 3DRLOGO 31, LOGO 35,
COPY 30). The 78 others are the title screens (mode 0) and one boot frame.
This also measured how the original shows them: INTRO in a 320 x 480 24-bit
interlaced display with its 240 rows at rows 120-359, GTLOGO 15-bit, the
logos 24-bit, COPY 15-bit.

## The player (`src/ttk/movie_player.cpp`)

Modernized, OpenGL presenter, identity checked (the player, its wrappers, the
copyright card, the game over card and the still decoder entry, SHA-256),
three native entries (`dirty_ram_register_native_function`):

- **`0x800aaea8`, every movie.** On entry it makes the original's first calls
  (`0x8006ac84(0x3fff)`, `0x8006ade8`, `0x8001fab4`: SPU master and CD volume,
  the display), pushes a marked frame below the caller's (return address,
  magic, clip and skip flag, milliseconds played) and returns into the game's
  VSync (`0x800aee6c`) with the return address `0x800aaea8`: every field the
  game re-enters the player, which reads ahead on the disc image (half a
  second), decodes the newest due frame and hands it to the presenter. A frame
  is due when its last sector would have arrived (sector / 150 s, the
  original's clock); the clock is the game's (`psx_cycle_count`). When the
  clip's frame count has been shown, or a skip key is pressed, it fades out,
  clears what the original's teardown clears (`0x800aae84`: `0x800e1f74`,
  `0x800e1f78`, `0x800e1f7c`, `0x800e1f80`) and returns the original's result
  (0 played, 1 skipped). No MOVIE.OVR code, MDEC, CD streaming or SPU XA work
  runs in the emulated machine (`fmv_state` MDEC decodes stay 0).
- **`0x8001b3d4(2)`, the copyright card.** The original's allocation, its
  `0x800204a0(0x1c)` and the display on, then the card from the disc (no file
  load, no guest decode), held 8 s with fades; the first skip key ends it. Its
  two counters advance once a field (the original: once a pass of its loop,
  normally a field; the random numbers they feed are not tied to it).
- **`0x800aac58` from `0x8002837c`, the game over card.** The card the game
  chose and loaded is decoded on the host from the game's own buffer
  (`0x800d2690`), identified by its first sector against the disc's seven,
  and drawn by the presenter with a quarter-second fade; it goes when the
  game leaves mode 3. Our game over page (D19Z12) draws CONTINUE on the menu
  layer while the card is ours, so it is over the card.

Sound: the XA PCM is mixed into the host mix (`ttk_audio_mix`) at the CD
input volume the game set (`0x1F801DB0`) and the SPU main volume, faded with
the picture; its clock is the game's (768 cycles an output frame), so a
dropped output burst resynchronizes.

Presenter: `gpu_gl_renderer.c gl_draw_movie` asks `ttk_movie_view` on every
present: black over the window, then the picture in the 4:3 area (linear
filtering), over the game's picture and the loading logo, under the menu
layer and the HUD overlays. Being asked is how the player knows it can draw;
until then (or with another renderer) the game's own player runs.

Presentation choices (Modernized):

- Every clip at its disc frame's shape in the 4:3 area: 320 wide frames fill
  the width, their rows centered in 240 (GTLOGO letterboxed, as before).
- The INTRO at 16:9, fitted to the whole window (follow-up, same day). Its
  320 x 240 frames hold a wide picture: the original shows it as a
  half-height band (about 8:3, too flat), a 4:3 fill stretches it tall. The
  user judged it a 16:9 production, and the frames read correctly at 16:9.
  `TtkMovieView.aspect` (16/9 for the disc INTRO; a replacement's own w/h)
  makes the presenter draw the largest box of that shape that fits the
  window, centered: a 16:9 window is filled, 4:3 and 16:10 windows get bars
  above and below, 21:9 at the sides. Measured offscreen at frame 121
  (lit area of the presented shot): 4:3 1024x768 -> rows 96-672; 16:10
  1024x640 -> rows 32-608; 16:9 1024x576 -> full; 21:9 1024x438 -> columns
  122-901; each 1.778. GTLOGO, 3DRLOGO and LOGO in a 16:9 window stay in the
  4:3 area (columns 128-896), `aspect` 0. Replacement movies and pictures use
  their own shape against the window the same way (before: inside the 4:3
  area).
- From the copyright card into the first loading screen, one fade
  (follow-up, same day). Before: after the card faded to black, the title's
  own first frames showed at full brightness (the orange DUKE NUKEM / TIME TO
  KILL over the backdrop for about 2 frames, then the red title and logo with
  a scrap of the previous display in a corner), then D17U1's loading cut
  held that picture, faded it to black and up again: three pops in about
  0.4 s (note 654 left these intro cuts to the intro review). Now the card's
  end calls `screen_fade_startup_black` (`screen_flash.cpp`): the fade state
  starts already black with nothing held, compositions and `ready` do not
  end it, only the loading screen's first image (or 6 s); the fade-up
  (300 ms) starts 250 ms after that image, because its first presents come
  in the fallback layout (`present_ring`: two `canonical` presents, then
  `wide`). Measured offscreen, presented shots about every 70 ms (lab copy,
  1024 x 768 window): the card fades out, black for 1.0-1.7 s, the loading
  screen fades up once and every shot of the fade is the settled wide
  picture; same with the card skipped by Enter. Escape spam reached the
  main menu at 14.4 s (`spam-owned5`; before 12.6-14.4 s): presents only,
  the guest is untouched. `render_replay` -> `loading.fade.startup_blacks`
  counts it. Before/after strips: `research/before-after/d18f/
  copy-to-loading-before.png`, `-after.png`.
- The same black after every movie the game plays (follow-up): the end of
  CREDIT into the title's load had the same pops. `play_native` starts the
  hold at each clip's end; our next movie, card or still cancels it on its
  first picture (`screen_fade_startup_cancel` in `publish`, since the tint is
  drawn over the movie layer). Measured: ending route (`ending-fade`, dense,
  Escape 20 s into CREDIT): CREDIT, black 0.6 s, the loading screen fades up
  once (mean 0 -> 6.8 -> 19.9 -> 26.5). Startup with the INTRO skipped:
  GTLOGO, 3DRLOGO, LOGO and COPY each shown at full brightness mid-clip (the
  hold between clips gives way).
- Console review (follow-up): `movies` lists the eight clips (startup order,
  then the ending, then RTOPEN: 133 s, startup with four buttons held) with
  their length, shape and use; `movie NAME [16:9|4:3]` plays one at the
  title or with the game paused, over everything (`TtkMovieView.top`: drawn
  after the tint, before the developer console), the game's mix muted, the
  menu's keys held (`game_menu_input`) and its cursor hidden. A shape given
  sets the clip's `clip_aspect` for the session, so the game's own playback
  uses it too; the user reviews each clip on the real display and the
  table's defaults follow (CREDIT stays 4:3). The console takes any shape
  1.0-3.5 wide (`8:3`, `2.35`, `2.39:1`, `16:9`, `4:3`).
- **The wide clips' true shape (follow-up).** At 16:9 VICTRY and KILT still
  looked tall, so their shape was measured from objects that must be round,
  in the stored 320 x 240 frames (true shape = 4/3 x height / width of a
  circle): VICTRY's main headlight, the bike nearly head-on (frames 185,
  190): 13-13.5 x 25-26 px -> 2.56-2.57:1 (angled frames 195-210:
  2.1-2.8); the INTRO's music credit (frame 2100) copyright sign, 6-8 x 16
  px -> 2.7-3.5:1 (too small to settle it alone; its typeface is
  condensed); the time portal (frames 760-770) is cut by the frame, so only
  >= 1.9:1. And the original's own presentation: the INTRO is shown as an
  8:3 band (320 across, 240 of 480 lines). So INTRO, VICTRY and KILT are
  wide cinema frames squeezed anamorphically into 320 x 240; the default
  is now 8:3 (2.67:1) for all three (the original stretched VICTRY and KILT
  to 4:3 in a 240-line mode). Shape parsing checked standalone (4:3, 16:9,
  8:3, 2.35, 2.39:1, 16:10, 21:9, 1.85 read; wide, 0.5, 4 refused).
- **A savestate loaded over a movie (fix).** The user loaded a gameplay save
  from the F7 menu while the INTRO played: the player kept the INTRO (the
  loaded game is not inside the movie call, so nothing ended it), its black
  cover hid the game, `movie` said one was playing, and a later `movie
  KILT` was taken but never started. Now each composition after a load
  closes a game clip started before it (`stale_closes`; the guest composes
  no frames inside a movie or the startup card, whose own resume path is
  unchanged) and ends a startup black hold; a preview waits for a game clip
  to end instead of dropping the request, and a request not taken up in
  3 s is dropped (so the menu's keys are never held for nothing).
  Repro (`stale` lab, private card copy): a gameplay save, a fresh launch,
  the save loaded at INTRO frame 63: the game shows at once (on 0, one
  stale close, mode 1), Escape pauses, `movie kilt` plays KILT at 8:3, and
  the pause page is back after it. Checked offscreen:
  VICTRY 16:9 fills a 16:9 window, KILT 4:3 sits in the 4:3 area
  (columns 128-896), the Enter that ends a preview leaves the title as it
  was. `ttk_media` reports `preview` and `previews`.
- **Pictures from the console.** `pictures` lists COPY and FAIL00-06;
  `picture NAME` shows one through the same preview path (request
  100 + index, `start_still`, a 0.3 s fade in, held until a key after
  0.3 s, a 0.2 s fade out, the game's sound muted). Checked offscreen,
  paused in level 1: FAIL03 and COPY shown at 512 x 240 in the 4:3 area,
  a second request refused while one shows, Escape and Enter each end it
  and the pause page is back unchanged.
- Full 24-bit color for every clip (the original showed GTLOGO and the card
  in 15-bit).
- Fades: a movie fades in over 0.2 s, out over 0.2 s at its end and 0.12 s on
  a skip; the copyright card 0.3 s in and out; the game over card 0.25 s in.

Skip keys: Enter, Escape, Space, keypad Enter, any mouse button, the pad's
Start, Cross (South) and Circle (East), from the input events
(`input_set_skip_handlers`) and the held keys (DNTTK_TEST_INPUT). Each press
skips one clip.

Also in this job (Modernized):

- Escape on PRESS START opens the main menu as Enter does (Escape on the main
  menu still does nothing), so a repeated Escape stops on the main menu.
- On the game over card, Enter, Escape or a click continues after half a
  second instead of after CONTINUE shows (300 fields).

Replacements: `<exe>/media/<NAME>.mpg` (MPEG-1 video, MP2 sound, decoded by
pl_mpeg, MIT, `third_party/pl_mpeg`) for a clip, `<NAME>.png` for the
copyright card or a game over card (`COPY`, `FAIL00`-`FAIL06`), shown at
their own shape; `DNTTK_MEDIA_DIR` names another folder. A replacement keeps
the clip's place, skip and fades; its own clock and length.

`DNTTK_MOVIES=original` keeps the game's own player for a launch; Vanilla
never registers the entries.

Savestates: the marked frame holds the clip and the time played, so a state
saved during a movie or the card resumes it where it was (the disc read and
the audio restart there).

## Evidence

All offscreen on the desktop (the lab's private profile and cards,
`research/d18f-movie-lab/<run>`; the dev build).

- **Decoder:** 10,776 frames of the eight clips and the nine stills, none
  malformed; 272 of 272 movie and card grabs of the original player match
  bit for bit (above). Native test `ttk-media-test` (8 synthetic groups:
  header, VLC round trip, gray levels, macroblock order, chroma, malformed
  input, rounding, demux) in the portable suite.
- **Startup, no keys** (`survey-natural` vs `survey-natural-original`,
  sampled twice a second): INTRO 144.5 s (original 145.6), GTLOGO 8.3 (8.1),
  3DRLOGO 10.2 (11.0), LOGO 10.3 (10.2), the copyright card 8.7 (8.3) to the
  title's loading screen; the title page at 187.4 s (original 187.9). 2,580
  frames shown, 0 decode errors, 0 emulated MDEC decodes (original 2,581).
- **Escape pressed repeatedly** (`spam-owned2`, `-owned3`, `-owned4` vs
  `spam-original2`, the same build): each press skips one clip (INTRO 4.3 s,
  GTLOGO 5.6, 3DRLOGO 6.2, LOGO 6.8, COPY 7.4), the title's loading screen at
  8.0-8.5 s, the main menu over it at 12.6-14.4 s, where it stays. With the
  game's own player: the title at 11.5 s, the main menu at 17.3 s. Before this
  job Escape stopped at PRESS ENTER.
- **Enter at 20 s** (`survey-owned1` vs `survey-before`): the INTRO is skipped,
  the rest play; the title at about 59 s in both.
- **Game over card** (`card-owned1`, `card-owned3`, `card-original`): the
  game's random cards (FAIL02, FAIL03, FAIL05) host-drawn with 0 guest
  decodes; Escape leaves at 2.3 s; CONTINUE is drawn over our card at 6 s and
  Enter on it returns to the title, as with the original player.
- **Ending, hardest difficulty** (`ending-owned2`): from level 29 `endlevel`,
  VICTRY 500 frames, KILT 95, CREDIT 3,300 (220 s) all played to their end,
  then the title by itself; 0 decode errors, 0 MDEC decodes. Skipping
  (`ending-owned1`) works the same.
- **Movie cheat replay** (`replay-kilt`, selector 4 in mode 3): KILT played to
  its end, then the title.
- **Savestate** (`resume2`): saved at INTRO frame 98, loaded 4 s later: the
  clip resumed at frame 113 and played on (frame 158 3 s later); Escape then
  skipped to GTLOGO. The debug quit during a movie exits cleanly (code 0).
- **Replacements** (`replacement`): a generated 640 x 360 MPEG-1 test movie
  with a tone in place of LOGO (letterboxed, mixed, its own length) and a
  640 x 480 PNG test card in place of COPY. Broken files (`fallback`: random
  bytes as GTLOGO.mpg, a text file as COPY.png): the disc's clip and card play
  instead, logged.
- **Vanilla**: the entries are never registered (no player log, 0 plays); the
  emulated MDEC plays the movies as before. `DNTTK_MOVIES=original` likewise.
- **A/V timing** (`survey-owned1`): the picture leads the sound by 38-44 ms on
  average (0 to 83 ms) on the lab's audio clock; real-device listening is
  part of the playtest.
- **The cut from the level end** (`cut-owned`, about 10 shots a second): the
  statistics fade to black, black, VICTRY fades in; no stray frame seen (the
  D20L playtest saw a brief glitch there with the original player; a
  single-field flash below the sampling stays for the playtest).
- Found and fixed during the runs: the half-second read-ahead ran past a
  clip's end into the next file on the disc (LOGO is followed by LOGOB, 640 x
  192, numbered from frame 1): its frames were queued as LOGO's (4 decode
  errors) and its sound could join LOGO's fade. Reading now stops at the
  clip's last frame and frame numbers must rise.

## Limits

- The startup counters advance once a field; the original advanced them once
  a pass of its loop.
- A savestate made during a movie in Modernized and loaded in Vanilla (or with
  `DNTTK_MOVIES=original`) enters the original player with our frame on the
  stack: not supported.
- Replacement movies must be MPEG-1 with MP2 sound (pl_mpeg); stills PNG.
- Listening tests on the desktop's real audio device and the real display are
  the playtest.
