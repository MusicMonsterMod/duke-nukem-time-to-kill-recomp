# D19AI1 - SOUND TEST: music, movies, Duke's lines, our own cues and the other levels

Job: [D19AI1](../jobs/menus-ui.md#d19ai1---sound-test-music-voice-lines-and-our-own-audio).
Builds on [D19AI](630-d19ai-sound-test.md) (the page), [D18B](287-d18b-concurrent-music.md)
(the second music bus), [D18F](657-d18f-owned-movies-and-cards.md) (the movies),
[note 560](560-d61a-cut-content-hunt.md) (Duke's lines and the banks) and
[D61B](561-d61b-hidden-levels.md) (the bank format). Modernized only; Vanilla
keeps the original menus.

## What the page left out

D19AI listed the bank the level has loaded: the sound table at `0x800c39c4`
and its samples in SPU RAM, 141 sounds in TIME TO KILL. A search of the game
for every other source of sound (executable tables, the disc's files and the
recomp's own assets):

| Source | Where | How many |
| --- | --- | --- |
| Music | `/SOUND/MUSIC1.IDF`, XA file 1, channels 1-5 (6-8 are digital silence); table of (channel, start, end) at `0x800c26b8` | 5 tracks, 82-133 s |
| Movies' sound | each STR clip's XA, file 1 channel 1; table of (frames, start) at `0x800c6764` | 8 clips, 6-220 s |
| Duke's lines | `/SOUND/DISM01-30.IDF`, `/SOUND2/DISM31-50.IDF`; table of (flags, channel, start, end) at `0x800c0dac` | 396 lines (132 with no caller found, note 560) |
| Other levels' banks | each level folder's `SND.DAT` (`/Dn/DBnn/`): the sound table, then a VAB | 332 distinct samples on the disc; 199 not in TIME TO KILL's bank |
| The recomp's own cues | `assets/audio/` (night vision on / off, the bio mask, the saloon piano) | 3 |

Positions in the three tables are LBA minus the disc base `0x800d7178` (23).
Every XA source is 37.8 kHz stereo, 4-bit (one sector of a channel in eight:
2016 frames, 0.0533 s); every movie runs 15 frames a second at ten sectors a
frame (measured on the disc: all eight clips, sound on file 1 channel 1).

Not on the page: the D36Q time slip is silent (its sound is to be chosen with
this page); the menu move sound (D19AJ's host voice) is the level bank's
`0001`, already listed; the hidden levels' sound pack (D61B) is the shipped
levels' samples, listed with them.

## Sections

The page has six sections, a row of names under the title: **LEVEL** (D19AI,
unchanged), **MUSIC**, **MOVIES**, **VOICE**, **RECOMP** and **OTHERS**. Tab
(Shift+Tab back), the pad's R1 / L1 (Xbox RB / LB, Switch R / L) or a click on
a name changes the section; the key pieces are drawn at the row's ends (new
`key-tab` pad piece, `draw_pc_prompt_icons.py`). Each section is its own list,
sorted by ID with its group headings, NAME or SECS. Leaving a section, the
page or the menu stops what plays.

| Section | ID | NAME | Headings | Hint |
| --- | --- | --- | --- | --- |
| LEVEL | sound id (hex) | traced names | MENU, GROUP n, LEVEL GROUP n, GADGETS | as D19AI |
| MUSIC | track 1-5 | TRACK n | none | channel; loops; MUSIC level |
| MOVIES | clip 1-8 | the clip's name (LOGO ... 3DRLOGO) | none | frames; the movie player's level |
| VOICE | line 1-396 | the one level that plays it, or NO CALLER FOUND | its file, DISM01-50 | file, channel, line; who plays it; REPEATS; SPEECH level |
| RECOMP | cue 1-3 | NIGHT VISION, BIO MASK, PIANO | none | 44.1 kHz mono; SOUND EFFECTS level |
| OTHERS | sound id (hex) in its level | traced names | the level's name | group, sound; rate, loop, 2D / 3D; SOUND EFFECTS level |

VOICE's files are the 50 distinct start positions of the table in disc order
(each line starts at the first sector of its file; DISM01-50 lie in that
order). Who plays a line is note 560's static pass (`voice_callers` in
`game_menu.cpp`: the main code, one level's overlay, or no caller found;
static, so a missed jump table could still reach a line). FLAGS: L loops, 3
positional, X off, R a line that may play again (flag bit 1).

OTHERS lists, for every level 0-31 in order, each enabled entry whose sample's
bytes appear there first on the disc, leaving out the samples of the bank the
game has loaded (hashed from SPU RAM when the page opens): at TIME TO KILL,
199 sounds under 23 level headings. The banks are read once a session from
the disc image (`sound_test::disc_bank_sounds`, a small ISO 9660 walk).

## How each plays

The level's sounds play through the game's own call (D19AI). The game's
calls cannot play the rest from a menu without disturbing a game in progress
(Duke's line player mutes and seeks the one CD stream the paused game owns;
another bank would replace the level's in SPU RAM), so they play through one
host voice (`src/ttk/sound_test_audio.cpp`), one sound at a time, on its own
SDL 3 audio stream (a second logical device on the default output; SDL mixes
it with the game's in real time). The menu tick decodes up to 8 s ahead into
the stream and sets its gain from the sliders each tick, so the levels stay
live and nothing the game does behind the page reaches it: the title's
vistas load a level every 20 s (D19AM), and a load fast-forwards the emulated
machine with its sound held (turbo), resynchronizes its audio clock (D50A)
or stalls the emulation thread. The first build mixed this voice into the
game's own mix, clocked by the emulated machine, and a vista load behind the
page made a playing track glitch or stop (reported in the playtest):

- **XA** (music, movies, lines): the owned disc's sectors read and decoded by
  the runtime's own XA decoder with private predictors (`cdrom_host_xa_read`,
  as D18B's music bus and D18F's movies), at the CD input volume the game
  sets for that source: the MUSIC slider (`0x800c39e4`), the SPEECH slider
  (`0x800c39e8`) or the movie player's fixed `0x2ccc` (`0x8006ade8`); then
  MASTER VOLUME (the SPU main volume is left out: this voice is not part of
  the SPU's output); MONO folds as the music bus does (`0x800c39ec`, applied as the
  sound is decoded, so up to 8 s late). Tracks loop, as the game's do.
- **Other banks**: the sample's SPU ADPCM decoded with the framework SPU's
  block decoder and Gaussian interpolation at the entry's note (44100 *
  2^((note - 64) / 12) Hz), the game's flat envelope (ADSR `00ff` / `5fc0`,
  D19AJ), its repeat flags honored, at the game's voice volume (the entry's
  volume times SOUND EFFECTS, `sound_volume`), then MASTER VOLUME. A 3D
  sound plays centered, as the level's do on this page.
- **Our cues**: their PCM at SOUND EFFECTS and MASTER VOLUME, as in game.

Nothing of the emulated machine changes: no CD command, no SPU voice, no
guest memory write. The voice stops on V, a new play, a section change or
the end of its source; leaving the page also closes its stream.

The level's bank can change under an open page (the title's vistas load
other levels' banks). The page watches the bank's identity (the table's
place and group counts, the 140 sample addresses) each tick; when it has
changed and held for 30 fields, the lists are read again, the selection and
the playing sound kept by identity (section, group, id).

## Keys

D19AI's keys, plus:

| Input | Action |
| --- | --- |
| Tab / Shift+Tab | the next / previous section |
| pad R1 / L1 (RB / LB, R / L) | the next / previous section |
| click a section name | that section |

Left / Right move a group in the sections with headings, a page in the
others. Lab only: the test-input word `section=next|prev` (the script's Tab
is the map's, D70).

## Evidence

Offscreen lab (`recomp/analysis/d19ai1/`, local), TIME TO KILL, pause >
OPTIONS > SOUND > SOUND TEST: 752 sounds (141 level, 5 tracks, 8 movies, 396
lines, 3 cues, 199 other-bank sounds; 446 rows in VOICE with its 50 file
headings). Each section: one start of the host voice; 2 s of play mixed
(music and INTRO 98,490 frames from 42 XA sectors; line 2 84,672 frames, its
whole 1.92 s; the bio mask cue; DUKE HILL's `1005`, its 0.41 s); V stops it
(no frame mixed after); Escape with a line playing stops it within one mix
call (1,470 frames). Section wrap both ways, sorting and Left in OTHERS. Lab
2 (the title, the same 141-sound bank, no native music: drive state 0):
every section by a click on its name, a track played (98,490 frames in 2 s),
the STOP prompt clicked (nothing mixed after).

Lab 3 (the playtest report's route): the title, `DNTTK_TITLE_VISTA_SECONDS=4`,
track 1 playing for 90 s through 6 vista level loads: the stream never ran
dry (7.8 to 8.2 s queued in every half-second sample; output at 44,100
frames a second), the bank re-read 5 times; V empties the stream; leaving
the page closes it.

## The title's sound under the page

Opened from the main menu (game mode 0), the page fades the title's own
sound out over 400 ms and back in over 400 ms when it closes. On the title
that sound is the vista level's voices (D19AM); there is no CD music there.
The fade is a host gain in the SPU mix, `spu_set_page_gain` (framework,
`runtime/src/spu.c`). It is a second glide, apart from the voice gain that
D19AM and vista mode use, so the two never fight. It covers the voices and
their reverb send, as the voice gain does. The voices in `spu_set_page_keep`'s
mask are summed apart at full level: those are the voices the page's own
LEVEL sound keyed on. The menu reads them from the SPU's key-on latch around
the game's play call, or from the newly active voices if the latch names
more than two. The mask clears when that sound ends or the page closes. At
gain 1 the mix is byte-identical to before. In a level (pause menu) the
page leaves the game's sound alone. Vanilla never opens the page.

Lab 4 (title, SPU output peak sampled every 50 ms): title menu mean 1,400;
over the 400 ms after opening it falls to 0. On the page with nothing
playing the peak stays under 70 (the reverb tail). TIME TO KILL's sound
1009 played from LEVEL keeps full level (mean 10,400, its voice kept). After
leaving, the title's sound is back at mean 1,400 within the first second
and holds.

## Limits

- Not heard offscreen (dummy audio driver): the frames mixed and sectors
  decoded are the evidence; listening and levels are the playtest.
- In a paused game the native music is held; the title plays none (drive
  state 0, lab 2), so a test track is heard alone in both places.
- The VOICE callers and the OTHERS dedupe are static: a line or sample a
  missed code path reaches is listed as no caller found or under the first
  level that has it.
