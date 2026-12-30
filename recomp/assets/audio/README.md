# Audio credits and asset provenance

## Night vision activation cue

`night-vision-on.wav` is the user-selected D08A25 option A, 0.24 seconds,
mono 44.1 kHz 16-bit PCM. It is a modified camera-flash recording, not audio
extracted from Duke 3D. The Duke 3D video was used only as a timing/pitch reference.

Source: [Old camera flash](https://pixabay.com/sound-effects/technology-old-camera-flash-6800/),
MichelleGrobler (Freesound), distributed through freesound_community on Pixabay.
The source listing states free for use under the
[Pixabay Content License](https://pixabay.com/service/license-summary/),
checked 2026-10-25. This modified effect is included as part of the game.

Edits: reverse the source's 0.10-1.40 second tonal body, compress it to
0.222 seconds with Rubber Band at pitch ratio 0.5, filter 650-6500 Hz,
apply a falling envelope and fades, and mix a short source flash transient.
Audition A is normalized to -21 dBFS RMS. The selected audition is converted
from 48 kHz to 44.1 kHz by FFmpeg for the runtime's existing mix rate.
No further pitch, timing or gain changes are made in the game at full volume.
Source/selection hashes and parameters are in `night-vision-on.json`.
The local reproducible audition script and original input remain under
`research/d08a25-nightvision-audio/`; neither retail nor source recordings
are needed to build. The standard-library embed tool uses this licensed WAV.

## Bio Mask equip/removal cue

`bio-mask-toggle.wav` is a 0.55-second edited cue from
[Gas Decompression](https://pixabay.com/sound-effects/film-special-effects-gas-decompression-329819/)
by CreatorsHome, under the [Pixabay Content License](https://pixabay.com/service/license-summary/)
(source and license checked 2026-10-25). The user supplied the MP3 and requested
this sound on mask activation/removal, authorizing edits as appropriate.

The edit retains the initial gas burst and decay, removes the nearly silent
remainder, filters 100-7000 Hz, and applies 3 ms / 35 ms edge fades. Gain targets
-21 dBFS RMS subject to a -6 dBFS peak ceiling; the transient makes the ceiling
binding (actual RMS -26.89 dBFS). No pitch or speed change. Mono 44.1 kHz 16-bit
PCM matches the runtime mixer. Endpoints are zero. This modified effect is
embedded as part of the game, not distributed as standalone stock audio.

`bio-mask-toggle.json` records hashes and parameters. Reproduce with:

```sh
python3 recomp/tools/local/prepare_bio_mask_audio.py /path/to/creatorshome-gas-decompression-329819.mp3 recomp/assets/audio/bio-mask-toggle.wav
```

The normal build uses the tracked edited WAV and the standard-library embed
script; it needs neither FFmpeg nor the original recording. No retail sound is
included. Successful activation and removal (automatic or manual) play
one cue; depletion, failed use, pause, restoring an active mask in gas, and held repeats do not. Restoring an
active mask in clean air removes it after the exit grace, with a removal cue.

## Belfry bell toll

`bell-toll.wav` is a 6.4-second edited toll from
[Creepy Bell Fx](https://pixabay.com/sound-effects/film-special-effects-creepy-bell-fx-246592/)
by IdoBerg, under the [Pixabay Content License](https://pixabay.com/service/license-summary/)
(source and license checked 2026-12-20). The user supplied the MP3 and asked for
it as the sound of a shot belfry bell (D74), tidied to sit in the game.

The source is 3.5 s of stereo whose channels are anti-correlated (a mono fold
loses about 5 dB and thins the body) and whose ring is cut off at about
-23 dB. The edit keeps the right channel, trims the lead-in to 4 ms before the
strike, removes rumble below 55 Hz, and continues the ring past the cut: the
48 strongest partials of the last 1.2 s, each with its own measured decay, are
fitted to the last half second and carried on for 3 s with a noise layer
shaped like the fit's residual, crossfaded over 120 ms. A 0.6 s raised-cosine
release ends it; peak -3 dBFS with TPDF dither. No pitch or speed change in
the file: the game plays it at three pitches by resampling (the three belfry
bells sound C, D sharp and F, the opening interval of "Grabbag", see the
notices below for the theme; one bell alone keeps the toll's own F). Mono
44.1 kHz 16-bit PCM matches the runtime mixer. Endpoints are zero. This
modified effect is embedded as part of the game, not distributed as standalone
stock audio.

`bell-toll.json` records hashes, the measured partials and levels. Reproduce
with (FFmpeg and NumPy; deterministic, fixed seeds):

```sh
python3 recomp/tools/local/prepare_bell_audio.py /path/to/idoberg-creepy-bell-fx-246592.mp3 recomp/assets/audio/bell-toll.wav
```

The short metal pings under each strike are synthesized at run time
(`recomp/src/ttk/bell_audio.cpp`); no recording is used for them. Note 667
has the bells' behavior.

## Playable piano

### Grabbag notices

The piano performance (and any later cue built on the theme) interpolates
"Grabbag" by Lee Jackson, played by Music Monster; no MIDI or recording of
the theme was used. This is a free, non-commercial fan work. The composer's
requested notices:

> Grabbag (Duke Nukem Theme) - composed by Lee Jackson
> Copyright ©1995 Lee Jackson. All rights reserved.
>
> Duke Nukem is © 1999-2011 Gearbox Software, LLC. All rights reserved.
> Duke Nukem, the Duke Nukem nuclear symbol, Duke Nukem Forever, Gearbox
> Software and the Gearbox logo are registered trademarks of Gearbox
> Software, LLC in the U.S. and/or other countries and used here under
> license.


Piano performance and supplied recording: **Music Monster**. The short
performance interpolates "Grabbag" by **Lee Jackson**; this credit identifies
Music Monster as the performer, not the composer of the underlying theme. The current source
(D38A) is the audio track of the user's MIDI-keyboard re-recording
`research/music/pianobag-final.mp4`, replacing the D38 `pianobag.wav` take.

`piano.wav` keeps that performance's notes, timing and pitch. The finishing
pass folds to mono, removes subsonic rumble (50 Hz, 24 dB/oct), trims 2 dB of
250-Hz mud, lifts presence (+5 dB at 2.8 kHz, +3 dB shelf at 5 kHz), applies
gentle 2:1 compression above -24 dB, resamples to 44.1 kHz with soxr, and adds
a deterministic damped small-room response 15 dB under the dry signal. The
leading silence is trimmed to 5 ms; the recording's cut-off tail rings out
350 ms and ends in a 700 ms raised-cosine release. Loudness matches the
accepted D38 asset (-23.3 LUFS) under a -6 dBFS peak ceiling, with TPDF dither.
Final duration is 6.515 seconds (287318 frames), peak -9.59 dBFS and RMS
-23.92 dBFS. `piano.json` records source/output hashes and measurements.
Reproduce from the local source with:

```sh
python3 recomp/tools/local/prepare_piano_audio.py research/music/pianobag-final.mp4 recomp/assets/audio/piano.wav
```

The ordinary build embeds the finished WAV; it needs neither the original
recording, NumPy, FFmpeg, a MIDI renderer nor a soundfont. Playback starts on successful
Modernized piano use, follows effects/master volume, and fades with distance
from the piano. See [D38/D38A](../../../documentation/315-d38-playable-piano.md).

## Streamer mode's INTRO song

`streamer/intro-song.mp2` plays in the INTRO in place of the disc's licensed song
while STREAMER MODE is on (D76). It is an edit of
[F Standard Stoner Metal Track](https://freesound.org/people/soundfinder7/sounds/853609/)
by **soundfinder7**, CC0 1.0 (source and license checked 2026-12-30).

Edits: the opening drone shortened, two phrases removed, slowed 1.4 percent, tone
and level, and a new ending whose last hit lands on the movie's last shot (136.40 s)
and rings on over black to 142.0 s. MP2 at 224 kbit/s, 44.1 kHz stereo, for the MPEG
decoder the game already has. `streamer/intro-song.json` records the hashes and the
conversion.

The game reads the folder as data (it is not embedded): `intro-song.mp2` starts with
the movie, whose picture goes black at 138.4 s and stays black until the song
has ended (139 s without a song or with a shorter one). `intro-song.txt` is its credit
on the last page of CREDITS, ASCII, up to two lines. Without the song file
the INTRO is silent in streamer mode. A replacement needs a license that lets it be
part of a free download, and the same command:

```sh
ffmpeg -i song.wav -af apad=pad_dur=0.03 -ac 2 -ar 44100 -c:a libtwolame -b:a 224k -f mp2 -map_metadata -1 intro-song.mp2
```
