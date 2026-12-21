# D74 - Belfry bells toll when shot

2026-12-21. **Done, user-accepted 2026-12-21.** Job:
[D74](../jobs/weapons-combat.md#d74---belfry-bells-toll-when-shot).

HOLY TERROR's belfry (level 8, room 59) hangs three bronze bells in a row,
and room 42 a fourth. In the original a round that meets one makes the
game's usual impact (a 25% ricochet for the pistol, Gatling and rifle) and
the bell stays still. In Modernized a struck bell now tolls, the toll swells
rather than restarts under a Gatling burst, each strike adds a short metal
ping, and the bell swings on its headstock with its clapper trailing. The
design was chosen in a private study page (safeguards, five ring models,
weapon rules, other games' bells, the motif); this note records what was
built and measured. Vanilla never runs it.

Private runs only: lab `recomp/analysis/bells/` (local; offscreen, a private
copy of the player's save slot 12, the atlas `goto` and cheats for weapons).
The player's saves and cards are only read through copies.

## What is there (MEASURED)

- Bell: prop type 148, one 46-vertex model with its wooden headstock: the
  bell body (octagonal, radius 426 at its shoulder y -281, 560 at -122, 694
  at 640, 888 at the lip y 828) under a beam along model x (|x| 1020, |z|
  213, y -638..-275). Type flags 0x9002, class 0, health 1: rounds hit it
  and it never breaks. Yaw -1024, so the beam runs along world z.
- Clapper: prop type 486, 24 vertices (y -576..576), 196 units below the
  bell's origin, its own yaw (model x along world x).
- Room 59 bells at y -8029, z -5120, x -68591, -65527 and -62416; the room
  42 bell at (-76800, -12203, -5120). Found by their models (first and last
  vertices and the count), never by level or room.
- Rounds: the sweep 0x8006dd2c (a0 the round: +0x14 the last position, +4
  the new one, +2 the room, +0 the hit-test word, +0x30 the kind) asks the
  segment query 0x8006d980, which returns the object met. For a bell it is
  the model's box: the reported hit point is the box face, not the bell.
- The bell draws through the kind-1 object draw 0x80031d10, which loads one
  transform at 0x800292a0 (return 0x80031dec): rows of the rotation, then the
  world translation (the bell's position) at +0x14.
- The energy weapon never enters the round sweep; the Laser Gatling's bolts
  (kind 27) do.

## What it does

### Strikes (`belfry_bells.cpp`)

At the round sweep's entry, a round whose segment passes within 1500 units
of a bell is asked again through the game's own query
(`round_segment_query`, weapon_aim.cpp: the same shooter, hit-test word and
room seed, query-only, stack and scratch restored). The object met is the
bell or its clapper exactly when the round itself will hit it.

| Kind | Weapon | Strength | Ping |
| --- | --- | --- | --- |
| 0 | Desert Eagle | 0.9 | light |
| 1 | shotgun (one blast counts once) | 0.9 | light |
| 6 | buffalo rifle | 1.0 | light |
| 7 | Gatling, a round | 0.35 | light |
| 16 / 17 / 18 | knife / axe / crossbow bolt | 0.7 / 0.9 / 0.6 | heavy |
| 8 / 28 | RPG, incendiary RPG (direct hit) | 1.0 | none |
| others | energy weapon, Laser Gatling, freezer, flames, bombs, blasts | silent | - |

A round whose line meets the wooden headstock before the bell's body (a
line test in the bell's frame against the shapes above) knocks on wood: only
the game's impact. A clapper hit counts as the bell. The same round is
counted once. Enemies get no new reaction.

### Ring state and voices (`bell_audio.cpp`)

One ring per bell: energy E decays with a 1.5 s time constant. A strike adds
its strength when the restrike gate is open (no toll sounding, or 0.7 s since
the last toll) and starts a toll at gain min(1, E); with the gate shut it adds
a quarter and no toll. Two tolls a bell at most: a third chokes the oldest
over 0.3 s. Each strike also pings (gain (0.35 s + 0.1) x 0.75, four a bell
at most); a rocket does not ping. Sixteen voices in all; a toll may take the
oldest ping's voice, a ping never steals.

The toll is `bell-toll.wav` (audio README), resampled per bell: the room 59
bells, in order along their row from its low end, sound C, D sharp and F (-5,
-2, 0 semitones), the opening interval of "Grabbag"; a bell alone keeps F.
Pings are synthesized: light, partials 1410-4310 Hz with 25-90 ms decays;
heavy (blades), 700-1856 Hz with 50-160 ms decays; a 1.5 ms click; +-4%
pitch.

Positional: full level within 1536 units, then 1/d, fading out between 12000
and 18000; panned on the view's right axis (the camera matrix's first row),
never past 60%. The SOUND effects slider scales it. A pause holds every voice
(20 ms slew); a load, a new level or Vanilla fades them out over 150 ms. It
mixes on the emulation thread beside the SPU (`ttk_audio_mix`).

### Swing

Each bell is a damped pendulum about its headstock's axle (model y -456):
period 2.2 s, damping 0.9/s, capped at 10 degrees; a strike pushes it along
the round's travel (0.25 rad/s per unit of strength, a rocket 0.6). The
clapper is its own pendulum (period 1.4 s, damping 1.6/s) pulled toward the
bell's angle, hanging from its top (model y -576) which the bell carries, so
it trails a beat behind. A Desert Eagle hit swings the bell about 3 degrees.

At the 0x800292a0 entry inside the bell's or clapper's draw (before the
frame replay records the transform), the draw's copy of the matrix turns
about the axle through the pivot: W = R W0, t' = R (t - A) + A + shift. The
object, its box and every round test are untouched. The pose steps once a
game frame (counter 0x800bcba4, four substeps) and travels to the redraw
workers in the render state (`BellView`), so in-between images interpolate
the posed matrices.

## Evidence

- Desert Eagle, shotgun (one strike a blast), Gatling (15 rounds in 1.5 s:
  3 tolls, 12 gated, pings capped), knife, axe, buffalo rifle, crossbow
  (three bolts: one toll, two gated), RPG direct hit (no ping): each
  registered on the bell it hit, with its strength. Laser Gatling: 10 bolts
  near a bell, silent. Energy weapon: no round sweep, silent.
- Pitches: bell 1 (x -68591) -5, bell 2 -2, bell 3 0, room 42 bell 0.
- Pan: the struck bell dead ahead of Duke centered; the camera row checked
  against the facing.
- Level: in the game's mix (host tap), one Desert Eagle shot at about 1500
  units: the shot's loudest 100 ms -16.4 dBFS, the toll about at the shot's
  level, a few dB over the level's ambience. The user accepted
  this level in game (developer `DNTTK_BELL_GAIN` stays for tuning).
- Swing: before/after shots of the middle bell; at the auto frame rate 30
  images over 3 s follow one smooth 2.2 s swing (lip x 120, 116, 126, 120 px)
  with no flicker to the rest pose.
- Vanilla (`--vanilla`): no scan, no strike, no pose.
- Native test `ttk-audio-test`: exact toll PCM, gate, choke, Gatling caps,
  energy decay, pitch, distance and pan, effects mute, Vanilla, pause hold,
  load fade.

## Limits

- Headstock knocks are decided by a line test against measured shapes; no
  lab shot reached the beam (from the floor every line meets the bell's
  mouth first).
- Blasts never toll, as chosen, even a pipe bomb under a bell.
- Bells elsewhere with the same models ring the same way; none are known
  outside HOLY TERROR.

Developer: `DNTTK_BELLS=0` off, `DNTTK_BELL_SWING=0` no swing,
`DNTTK_BELL_GAIN=<factor>` level, `DNTTK_BELL_TRACE=1` strikes, scans and
draws (`=2` every round sweep too).
