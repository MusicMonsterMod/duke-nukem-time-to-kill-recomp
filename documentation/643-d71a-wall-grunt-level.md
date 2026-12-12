# D71A - The wall-humping grunt at EDuke32's level

2026-12-12. Status: Done (user-accepted 2026-12-12). Job:
[D71A](../jobs/controls.md#d71a---wall-humping-grunt-louder-eduke32-level).
Modernized only; Vanilla never asks the wall press (D71).

## Measured before (private offscreen runs; lab `recomp/analysis/d71a`, local)

The grunt is `0x200c`, played by D71 through the positional call
`0x8006b73c(0x200c, Duke+4, 0x800, 0)`.

- Sound table entry (copied into the sound object at `+0x64..+0x73`):
  `03 01 28 00 00 40 40 1f 00 00 04 00 01 40 ff 23`, volume `+0x6a` = 8000
  (the SPU maximum is `0x3fff`).
- The listener (`0x800da710`, angle `0x800da720`) is Duke's head, about 200
  units above the sound's anchor `Duke+4`, not the camera; the falloff is
  computed from that offset (`0x8006904c`).
- SPU voice volumes at a plain wall, LEVEL 2 start and the DUKE HILL shelf
  corridor: the grunt's voice reaches `0x12BF` on the louder side, the same as
  the pistol's main voice (sample `0x040A0`). So the difference is in the
  samples.
- Samples decoded from SPU RAM at their KEYON address and pitch, A-weighted
  loudest 100 ms: grunt `0x1ED10` -21.3 dB, pistol `0x040A0` -11.6 dB: the
  grunt is **9.7 dB** under the pistol at the same voice volume. In the LEVEL 2
  host mix (quiet start, floor -47.6 dB A) it measured 8.4 dB under.
- At the DUKE HILL test spot the level ambience sits only about 3 dB under
  the grunt in the host mix, which is why it can sound distant.

EDuke32 (`DUKE3D.GRP`, local copy, VOCs decoded): Duke 3D's wall press says
`DUKE_SEARCH` = `PAIN87.VOC` (`definesound DUKE_SEARCH pain87.VOC 0 0 2 4 0`),
and the player's own sounds play at full volume, so their levels are the
samples' own. A-weighted loudest 100 ms: PAIN87 -15.9 dB, PISTOL -12.1 dB:
the grunt is **3.8 dB** under the pistol.

## Change

`recomp/src/ttk/wall_press.inc`: the wall grunt plays at twice its table
volume (8000 to 16000, +6.0 dB, which closes the 9.7 - 3.8 = 5.9 dB gap). As
D12C does for the kick thud, only the playing sound's own copy (`+0x6a`, which
the update ramps the voice to) is scaled, capped at `0x3fff`: the table entry
and every other use of `0x200c` are unchanged. `duke_sound`
(`steroids_beat.inc`) now hands back the call's return (the sound object in
its low 24 bits). `DNTTK_WALL_GRUNT_GAIN=1..4` is a lab A/B; the debug
`mantle_fire.wall_press.grunt_volume` reports the last grunt's volume.

## Measured after

Real E presses at the DUKE HILL shelf corridor's side shelving (the D71
`side-e` setup), 4 presses each: 4 of 4 grunts in both runs; the grunt's voice
`0x12BF` with gain 1 (volume 8000) and `0x257F` with the default (16000):
+6.0 dB. The `sfx 0x200c` console audition still plays the table volume.

## Not changed

The grunt, like the pistol and Duke's other sounds at `Duke+4`, is panned by
the original: the anchor sits almost straight under the listener, so the small
horizontal offset decides the side (left voice `0x580`-`0xAE6` against right
`0x12BF` in the runs above, 5-10 dB apart). EDuke32 plays the player's own
sounds centered. Left as the original does it; a centered grunt would be a
separate change if the raised level still does not sound like Duke.
