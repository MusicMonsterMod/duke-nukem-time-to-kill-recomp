# D19AI2 - A complete SOUND TEST: the game's pitch, every sound, held page keys

Job: [D19AI2](../jobs/menus-ui.md#d19ai2---a-complete-sound-test).
Builds on [D19AI](630-d19ai-sound-test.md) (the page) and
[D19AI1](658-d19ai1-sound-test-sources.md) (its sections and host voice).
Modernized only; Vanilla keeps the original menus.

Labels: CODE (read in the executable or an overlay), MEASURED (run here).

## Why the choir was hard to find

HOLY TERROR's nave choir is the level's ambient loop `16003` (LEVEL GROUP
22: 2D, loops, note 7, volume 8000). In the nave its SPU voice plays at pitch
`0x100` (MEASURED: `spu_voices`, Duke placed in the nave with `goto 8`). None
of the three sound calls the trace hooks (`0x8006bbd8`, `0x8006b270`,
`0x8006b73c`) started it there: the ambient is keyed by another entry with
the id from level data, at the default pitch (below).

The page computed every sound's rate as 44100 * 2^((note - 64) / 12) Hz
(note 630). That is right only near note 40. For note 7 it gives about 1,640
Hz (SPU pitch `0x98`), nine semitones low. The LEVEL section plays through
the game's own call, so a LEVEL row sounded right but showed the wrong SECS.
The OTHERS section's host voice used the formula. On the title, or in any
level other than HOLY TERROR, the choir is an OTHERS row, and it played too
low and too slow to recognize.

## The game's pitch (CODE)

The voice setup `0x80068690` programs the SPU pitch register directly
(`0x800bb2cc(voice, pitch)`, a plain store to the voice's +4) with

    pitch = (note + value) * 23

where `note` is the sound entry's byte 2 and `value` the signed pitch byte at
the sound object's +0x3e (`0x80068738`). The value `0x40`, which every entry
but `0x8006b73c` stores (`0x8006b270`, `0x8006bbd8`, `0x8006b430`,
`0x8006b574`, `0x8006ba34`), means value 4 plus a random fine step 0-7
(`rand % 8`, `0x800bb64c`). So the pitch is linear in the note, not in
semitones: 0x1000 plays 44,100 Hz, note 40 plays `0x3F4`-`0x3FB` (about
10.9 kHz; D12C measured `0x3F4`-`0x3F8` for `2007`) and note 7 plays
`0xFD`-`0x104`, which matches the nave's `0x100`.

`0x8006b73c(id, position, volume, value)` stores its fourth argument as the
value. `0x8006b05c(handle, delta)` -> `0x8006a614` bends a playing sound
(+0x66 += delta, pitch = note * 23 again, or * 10 for sample 0x16).

## The sounds the code plays at its own pitch

A static pass over the executable and the 25 level overlays (`LEVELnn.OVR`,
loaded at `0x800ca968`) found 52 calls of `0x8006b73c`. Those with a
constant id give this table (`test_pitches` in `game_menu.cpp`; level -1 is
the main code):

| Id | Where | Value | Also at the default |
| --- | --- | --- | --- |
| `100f` | main | -10 | yes |
| `1016` | main (and levels 28, 29) | -18 | yes |
| `101e` | main | -20, -23 | no |
| `6003`, `6005` | main | -15 | `6005` yes |
| `6004` | main | -10 | no |
| `6009` | main | +15 | no |
| `600f`, `7002` | main | -8 | `7002` yes |
| `7003` | main | -8, -7 | no |
| `d009` | main | -5 | no |
| `15006` | main | -10 | no |
| `6001` | main | -4 to +3, random | no |
| `100c` | main | -7 to 0, random | no |
| `9004` | main (and levels 5, 9) | 51 to 60, from the game's state | no |
| `2000`, `2001` | main (footsteps, `0x80048378`) | -4 to +3, random | yes |
| `7008` | level 0 / level 6 | +10 / +5 | yes |
| `c001` | level 1 | -10 | no |
| `100b` | levels 5, 9 | +12 | yes |
| `7001` | level 6 | -12 | no |

The other calls compute the id (or the value from a quantity the pass does
not follow); they are left out.

## The page

- **Pitch.** Every row's rate and SECS come from the linear pitch (the
  default's random step averaged). The page plays a sound at the code's own
  value where the code never plays the id at the default; a varying value is
  drawn as the code draws it. A LEVEL sound played at a value of its own goes
  through the host voice, its sample read from SPU RAM (the game's call would
  give the default). OTHERS always plays through the host voice, now at
  `(note + value) * 23`. The hint names the value: PITCH -20 OR -23, PITCH -4
  TO +3, or ALSO PITCH -18 when the default is kept.
- **A sound the game plays once at a time.** In the nave the game's call
  refuses `16003`, which is already looping there; the page then plays the
  same sample from SPU RAM at the same pitch through the host voice.
- **Every sound.** A disc sound is one sample at one note: a level that plays
  a shared sample at another note has a sound of its own (332 samples, 372
  sounds on the disc). OTHERS lists every sound the loaded bank does not
  play, under the first level that has it: 238 at TIME TO KILL (199 before),
  256 at HOLY TERROR. The hint gives where it plays: ONLY HERE / ONLY THERE,
  IN n LEVELS or IN EVERY LEVEL. The page holds 791 sounds at TIME TO KILL.
- **Page Up / Page Down held.** A system key repeat of either key is one
  more page (`note_menu_repeat`, `pc_input.cpp`), as the arrows step at
  D19AJ's speed. The pad has no page keys.

## Evidence (MEASURED, offscreen, `recomp/analysis/d19ai2/`, local)

- `trace2.py`: in the nave the choir's voice plays at `0x100` (four reads
  over 4 s); no traced sound call starts it.
- `lab.py`: in the nave, LEVEL `16003` (refused by the game's call) plays
  through the host voice at `0x103`; LEVEL `101e` (note 40) at `0x1CC` =
  (40 - 20) * 23. At TIME TO KILL, OTHERS lists HOLY TERROR's `16003`, and
  four plays give `0x101`, `0x100`, `0xFF` and `0xFE`.
- `hold.py` (Xvfb with the desktop's 500 ms / 33 Hz repeat, XTest keys): Page
  Down held 2 s runs OTHERS from row 0 to its end (237); Page Up held 1 s
  climbs 18 pages (126 rows); one tap moves one page (7 rows).
- D19AI1's lab again: every section plays and stops; Escape with a line
  playing stops it; play resumes. Native suite 17 of 17; local unit tests
  pass.

## Limits

- Not heard offscreen (dummy audio): the pitch values are the evidence;
  listening is the playtest.
- Where each sound plays is given by level, not room. Names stay those of
  D19AI; the static pass named no new callers.
- The pitch table is static: calls that compute the id are left out, and a
  value the code computes from the game's state (`9004`) is drawn at random
  in its range. Pitch bends of a playing sound (`0x8006b05c`) are not
  reproduced.
