# D19AI - SOUND TEST

Status: Done, user-accepted 2026-12-10. Modernized only; Vanilla
keeps the original menus.

SOUND TEST is a page of ours (`recomp/src/ttk/game_menu.cpp`, `Page::SoundTest`)
that lists every sound of the bank the game has loaded and plays each one
through the game's own sound call. The approved design is the private
artifact "D19AI - Sound test, playable menu"; its local sources are in
`recomp/analysis/d19ai/menu-sim/`.

## Way in

OPTIONS > SOUND > the last row, **SOUND TEST**, its value a 20x13 speaker icon
in the KEY BINDINGS device-icon style (`dev-speaker`, underlined in the row's
blue under the cursor). CONFIRM or a click opens the page; RETURN goes back to
SOUND with the SOUND TEST row selected. The SOUND page's slider drafts are kept
(as KEY BINDINGS keeps CONTROLS'), and the test plays at the confirmed levels.

## The list

The sound table (pointer `0x800c39c4`, read by `0x80068b20`): 29 groups of
(count, entries) from `+0xc`, 16-byte entries. A sound id is
`group << 12 | index`.

| Entry byte | Meaning |
| --- | --- |
| 0, 1 | VAB program and tone |
| 2 | the note played. Corrected by D19AI2 ([note 661](661-d19ai2-complete-sound-test.md)): the game's SPU pitch is linear, (note + 4) * 23 plus a random 0-7 at the default (note 40 about 10.9 kHz); the semitone formula first used here was right only near note 40 |
| 4 | flags; `0x80` switched off in this level, `4` one instance |
| 6-7 | volume, of 16383 |
| 12 | 1 for a 2D sound |
| 13-14 | a positional sound's hearing distance (8186, 16372 or 32744) |

The bank load (`0x8006a3ac`) lays the level's samples out in SPU RAM from
`0x1010` and keeps each one's address at `0x800da730 + 4 * k`,
`k = program * 16 + tone` (140 words; the voice setup `0x80067f30` reads them).
The next word ends the sample. A sample's length is its blocks * 28 / rate; it
loops when the flags byte of its first block with an end flag (bit 0) also has
the repeat bit (bit 1). The VAB header is not kept in RAM.

Checked against the design's table for TIME TO KILL (from the disc's
`SND.DAT`): all 136 enabled sounds match in rate, length (to 0.005 s), loop,
volume and 2D / 3D. Two entries have byte 12 values other than 0 or 1 (`6001`:
2, `A00D`: `0x40`); they count as positional and show no distance.

Columns: ID (hex), NAME (only where the code that plays the sound is traced: 11
ids in groups 0-7 and 28, which every level shares; the menu font has no
underscore, so words are spaced), SECS, VOL (% of 16383), FLAGS (L loops, 3
positional, X off). Sorted by ID the list has group headings (MENU, GROUP n,
LEVEL GROUP n from 8, GADGETS for 28). The two-line hint gives the group and
place, program and tone, rate, LOOPS, and 2D or 3D with its hearing distance;
for an off sound, SWITCHED OFF IN THIS LEVEL. Off sounds are listed dimmed and
play nothing (the menu click only).

## Playing

The page calls the original non-positional sound call `0x8006bbd8(id)` from
the menu tick (on our saved stack, as the menu click does), so the SOUND
EFFECTS slider and MASTER VOLUME apply as in play. The call returns a handle
(object | session byte << 24). A new play first stops the page's last sound
with `0x8006af44(handle)`, but only while that object is still busy (`+8`)
with the same sound id (`+0x5c`), so a finished sound's reused object is never
stopped. Leaving the page (RETURN, or any other way) stops it the same way.
The meter beside the playing row shows while the object is busy and, for a
one-shot, until its sample's length has run.

## Keys

| Input | Action |
| --- | --- |
| Up / Down, wheel | select / scroll a row a notch (the selection stays under the pointer) |
| Left / Right | the group's first sound, then the group before / the next group (sorted by NAME or SECS: a page) |
| Space, Enter, click a row | play (again); the prompt shows Space |
| V, pad Square / X | STOP |
| S, pad Circle / B, click a column | SORT: ID, NAME, SECS |
| Page Up / Page Down / Home / End | a page, the ends |
| Escape, right click, pad Triangle / Y | RETURN |

The pad keeps the menus' own RETURN button (Triangle / Y), so SORT is on Circle
/ B rather than the design's Y. On the keyboard's prompts PLAY and SORT show
the new Space and S keys (pad pieces `space`, `key-s`, drawn by
`tools/local/draw_pc_prompt_icons.py`); the pads show their own buttons.

## Evidence

Offscreen labs (`recomp/analysis/d19ai/lab/`, local): pause > OPTIONS >
SOUND > SOUND TEST by keys on TIME TO KILL: 141 sounds, 153 rows; Space plays
(one SPU key-on); a one-shot's meter ends with it; the loop `1009` still plays
after 2.5 s until V stops it; sorting keeps the selection; Page Down, Right,
End; Escape returns to SOUND on SOUND TEST; resume to play. Lab 2: the title's
SOUND TEST, mouse row click plays, column click sorts, the scroll arrow
scrolls, and Escape with a loop playing stops it.

## Limits

- D19AI1 ([note 658](658-d19ai1-sound-test-sources.md)) adds the sections
  MUSIC, MOVIES, VOICE, RECOMP and OTHERS (every other level's bank, from the
  disc) and takes the list to seven rows.
- The page lists the bank in memory: the level's (or the title's). Design B (a
  LEVEL selector on the title that loads another level's bank) and a recording
  fingerprint in the hint stay open.
- Sound is not heard in the offscreen lab (dummy audio driver); playback is
  shown by the SPU key-on / key-off events. Listening is the playtest.
