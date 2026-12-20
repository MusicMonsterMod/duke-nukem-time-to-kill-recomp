# D45 - MINER 69ER drill pit: Hellmouth light, heat, events and sound

2026-12-20. **Done, user-accepted 2026-12-20** on the real display. Job:
[D45](../jobs/campaign-performance.md#d45---miner-69er-drill-section-drama).

MINER 69ER's drill pit (level 2, room 38) read as one brown mass: no lamps in
the room or its neighbors, the giant drill a dark lump on dark rock. After a
design artifact (research across games and films, three in-engine light
prototypes, painted concepts and a menu), the user chose prototype B
("Hellmouth": a molten cutter against cold rock) with the recommended
effects, an arrival blast on the east wall, drill surges, a big blast sound
and a klaxon, and asked for the open shaft (the way on: Duke crosses the pit
on the monkey bars and drops down it) to draw the eye. No breakthrough event:
the shaft is always open.

Private runs only: lab `recomp/analysis/d45/` (local; offscreen with a
private settings copy, the atlas `goto` and the developer vista camera for
exact framing). The player's saves, cards and settings are hash-checked
before and after every run (unchanged).

## What is there (MEASURED)

- Room 38: x -28672..-18432, z 16384..30720 (10 x 14 cells), floor 6144,
  roof -1280. The entrance ledge comes in from room 36 at the north end (z
  30720, x -24576..-22528, floor 4096). The shaft to room 11 is a floor
  portal at the south end (x -24576..-22528, z 17408..19456, y 7168).
- The drill: a cutter head (type 336: 76 vertices, model y -2023..2023, its
  lower half down in the churned rock) and its column (type 424) turning
  together at (-23562, 5145, 22502); four cutter lobes (type 337, 26
  vertices) orbiting about 3000 out with their undersides on the floor; five
  gantry beams (type 754, 1024 x 128 x 6144, the monkey bars) at y 2115, all
  yaw 0; eight wall lamps (type 760, a 920 disc) that glowed and lit nothing.
- The head, column and lobes are drawn by the game's own routine: moving
  models reach the host path (and so the prop glows) only when they cross
  the near plane. The static beams and wall lamps are host-drawn every
  image. A wall lamp's record turns it by more than its yaw (+0x24 holds a
  second angle); a beam's by its yaw only.
- Player updates run 30 a second (measured: 315 in 10.4 s).

## The rule (drill_pit.inc)

A room holding the cutter head's model is a drill pit (found by its data, so
any copy in any level counts). At every lamp load the rule adds lamps (not
written by `lamp save`, as the club rule's) and, in RELIT, turns the pit's
own light down to 10% (`relit_room_target`, "drill pit"; 35% in the first
build):

| Role | Place | Color | Radius, strength | Level |
| --- | --- | --- | --- | --- |
| key | under the head (head + 855) | 1.00 0.22 0.04 | 6000, 2.6 | heat x (0.86 + breathing) |
| churn x2 | either side of the cut | 1.00 0.30 0.05 | 2600, 0.9 | heat x flicker |
| crown | over the head (head - 2600) | 1.00 0.38 0.10 | 4800, 1.3 | heat (the head's top faces away from the key) |
| alarm | high on the column (head - 3945) | 1.00 0.08 0.05 | 3000, 1.1 | a turning beacon while an event runs, else dark |
| flash | the blast, high on the east wall | 1.00 0.55 0.20 | 7000, 3.0 | the blast's flash |
| shaft | 200 into the shaft | 0.35 0.95 1.00 | 3600, 1.2 | a slow breath |

The role lamps' levels come from `drill_lamp_value` (live) and the bake's
channels (`lamp_style_mean` and `lamp_style_swing` per role), so the flares
and the alarm light the baked walls too. Live lamps for models are the 12
nearest Duke; the cutter's own (key, churn, crown) rank first, and the alarm
and flash take no place while dark (without this, with Duke on the ledge,
the key lost its place and the head went gray).

The alarm and the flash have a mean of 0 for the bake: where a surface or a
model has no channel left for them, they are held dark. With any other mean,
a model the blast leaves on the east wall (lit from the floors' bake, right
beside the flash lamp) stayed bright for good after the arrival (found by
A/B: gone with the flash lamp at 0, with the bake off, with models on the
live lamps, and with no arrival). The alarm sits at prototype B's height with
a 3000 reach (under the gantry it lit a translucent sheet by the column).

## Second pass (the user's first look)

After the first look the user asked for a darker room with the drill as the
focal point, wall lamps that really give light (in every level that uses
them, not only the pit), no color jump on the drill over the shaft, and a
sound design pass (below). Done:

- **The room.** RELIT ambient 35% -> 10%; the key 2.0 -> 2.6 and the crown
  0.75 -> 1.3, so the drill carries the room and the walls sit in shadow.
- **The wall lamps** (type 760, model 1480, 25 vertices) are a prop lamp of
  their own, found by model in any level (`prop_lights.cpp`
  `wall_globe_light`; the atlas places 14, all in MINER 69ER: rooms 19, 29
  and 38): a short, hot teal pool on the wall, 150 out from the lamp's face
  (its yaw: model -z faces the room; measured against the walls of all 14),
  1800 reach, strength 3.5, steady, dark once broken, `lamp props off` turns
  them off with the other prop lamps, a lamp the level file binds keeps that
  lamp alone. The first build's rims (the rule's, 500 into the room, 4600
  reach, 0.8) washed whole walls flat and read as no lamp; tried in the lab
  (A/B at 0 and at 12): wide or strong, the walls light evenly and no pool
  forms. Developer: `DNTTK_PROP_LIGHT_WALL_GLOBE="r g b strength radius"`.
- **Models over a drop** (`lamp_bake_map.cpp lamp_bake_floor`, every model
  in the game): a model is lit from the floor under it (D41P). Over the shaft
  mouth that floor was the shaft's bottom, lit by the cyan shaft lamp, so a
  cutter lobe turned cyan whole as it crossed. A floor more than 2048 under
  the point now gives way to the nearest floor within that drop, searched
  ring by ring out to 1536; none: the floor straight down, as before.
  Developer A/B: `DNTTK_FLOOR_DROP=0`. Measured: eight frames of a lobe
  crossing the mouth, off and on (off: cyan in three; on: none).

## Sound design

The drill's own sound is the level's `D000` (volume 15000, placed at the
drill; heard with `sfx list` everywhere in the level), `D002` plays near the
room 34 approach. The user's shortlist (`D000`, `D001`, `D006`, `D009`,
`1006`, `1013`, `C000`, `F000`, `10004`, `12003`, `12005`, `12006`, `17003`,
`17006`, `1700D`, `18001`, `11000`, `11002`; the C to 11 groups from other
levels' banks) was decoded from the owned disc (a local lab port of the
SOUND TEST's bank reader and SPU ADPCM, at the game's pitch: note 661) into a
private mixer page (distance slider from the room 34 landmark, 15500 units
from the head, to the cutter; per layer volume, pitch, full range and
reach; "Copy mix"). The user then had it rebuilt in the format of the user's
ambience mixers: five scenes along the route, layers looped or played now
and then with volume, pan, muffle (lowpass) and pitch, and mixed it.

## The approach ambience (drill_ambience.cpp)

The user's mix (2026-12-20, the page's Copy mix) plays in the game as a host
mix added in `ttk_audio_mix`:

- Scenes and layers (26) as mixed: the landmark (17003, 1700D, 18001 now and
  then), the mineshaft corridor (D000 far off, 17003, 1700D, 18001, D009,
  7008), the ledge room (D000, D006, 17003, 1700D, 18001, 7008), the pit
  (D000, D006, 1700D, 17003, 18001, 17006, 7008), after the chute (D000,
  1700D, 17003, 18001), all muffled and panned as set.
- Sounds: decoded once from the owned disc's banks with the SOUND TEST's
  reader (`sound_test::disc_bank_sounds`, levels 2, 9 and 10; 36 ms
  measured), at their default pitch (note + 4) * 23 as the page plays them;
  beds loop their loop body from a random point.
- The page's graph per layer: lowpass at 20000 * 0.03^muffle Hz (RBJ, Q 1 dB as
  Web Audio's), the layer volume, an equal-power pan, master 0.8; a now and
  then hit plays at 0.7 to 1 of the volume every every_s * (0.5 to 1.5) s.
  Scaled by the effects volume.
- Where (drill_events.inc, each player update): room 34 grows the landmark
  scene over the last 4500 units to the landmark (-32234, 35375); rooms 35,
  36 and 38 hold the corridor, ledge and pit scenes; rooms 11 (the chute), 64
  and 28 (the tunnel) the after scene, which in room 28 fades with z to
  nothing at 3072, before the tremor ends at 2048 (earthquake.inc). Elsewhere
  silent. Scene weights slew over 1.5 s (crossfades).
- The game's own drill hum 0xD000 (placed at the drill, positional, heard
  faintly across the whole level) is silenced in the level while the
  ambience runs (its node's volume +0x6a scaled to 0, given back with
  `lamp drill off` or in Vanilla), so the drill is heard only through the mix:
  fading in on the approach, gone after the tunnel.
- Pause and menus fade it out in 50 ms and hold it; a load restarts it (from
  silence, crossfading in). Modernized only.

Measured (offscreen route lab `recomp/analysis/d45/snd/route.py`, trace):
room 34 near the landmark 1.0; the corridor, pit and tunnel north in their
scenes; the tunnel 0.87 at z 12000, 0.38 at 7000, 0 at 1000; 0xD000 at volume 0
along the route and elsewhere, 15000 again with `lamp drill off`.
`tests/local/night_vision_audio_native.cpp` checks the decoder, the crossfade,
Modernized only, the effects mute, the pause fade and the load restart.

## The glows (prop_lights.cpp drill_glows)

Carried by the pit's static props (kind `prop_light_drill_anchor`: the
gantry beams and wall lamps; the moving drill never reaches the glow path):

- The first gantry beam drawn in an image draws the heat round the head, in
  world terms taken into its model space: eight low glows round the cut
  (outside the head: its own faces hid one at its middle), four haze sheets
  on the floor, hot points jumping round each lobe's rim where it meets the
  rock (the lobes' records read as they move), sixteen embers rising and
  cooling, the alarm's four red lamps and two turning beams round the
  column, and grit falling from the roof while an event shakes the pit. All
  late-painted and depth-tested; a glow coming near the eye (camera +0x14)
  fades out before its texture fills the view.
- The beam over the shaft draws the shaft's light column (the haze beam
  texture turned over: bright and narrow at the hole, widening and fading up
  to the bars), a glow in the hole and motes rising slowly.
- The beam nearest the blast draws its flare while the flash lasts.

`near_clip.cpp` now gives a prop's glows 96 places (was 48).

## The events (drill_events.inc)

Run from Duke's player update (0x800412a4), Modernized only:

- Arrival: as Duke enters the pit room or its ledge approach, once a level
  and again after a load. The game's own explosion fire (effect type 5,
  0x8009cd74 with the dynamite's timing entry 0x800c57b4) three times along
  the charge, four spark bursts (0x8006d594), the game's blast sounds 0x6001
  and 0x6002 pitched down (0x8006b73c, -5 and -3 steps), the level's boom 0xD007,
  a 40-tic earthquake (EARTHQUAKES on), the flash (decaying over about 0.55
  s), grit, an 11 s alarm beacon and the cutter flaring.
- Surges: every 20 to 32 s while Duke is in the pit: a 2.7 s swell of the
  cutter's heat (to 1.8), sparks at the lobes every tic, the level's
  mechanical loop 0x1013 at the cutter for the swell, the beacon for 4.5 s.
- Always while Duke is within 16000 of the head: a spark burst at a lobe's
  outer edge every 3 to 6 tics.

The effects expire on their own (measured: the three fire records are gone
within 4 s). Duke takes no damage from them: his health falls the same with
the rule off (the pit itself hurts him).

## The sounds (the game's own)

The first and second builds synthesized a boom, a grind and (first build
only) a klaxon in our own mixer. After the user's sound-test survey all three
are gone (`drill_audio.cpp` removed): both events play level 2's own sounds
through the game's positional sound routine 0x8006b73c (a0 id, a1 position,
a2 0x800, a3 pitch 0), so the effects volume, the distance falloff, pause and
loads are the game's. The pitch argument is stored as a signed byte at the
sound node's +0x3e (0x8006b860) and read by the voice start (the call before 0x8006876c): SPU pitch (note + a3) * 23, 0x40
being the default (note + 4) * 23. With a3 0 both sounds play at their bare
note: 0xD007 at 2476 Hz (the SOUND TEST's default 3467 Hz), 0x1013 at 9905
Hz (10896); the user approved them as they sound in the game. The artifact's
clips are rendered at these rates:

- blast: 0xD007 (note 10, 3.76 s one-shot, volume 14000, positional) under
  0x6001 and 0x6002 pitched down.
- surge: 0x1013 (note 40, 0.49 s loop, volume 9000, positional) at the drill
  head. The call returns the sound's handle; when the 2.7 s swell ends (or the
  events turn off) the loop is stopped with the game's stop 0x8006af44 (as
  the Gatling's loop, D08Z8), only while the handle's node in the sound list
  (low 24 bits; +0x5c id, +8 state) still holds 0x1013. A load or a new level
  forgets the handle (the game frees its sounds itself).

Measured (offscreen, `sfx list`): after `lamp drill blast`, 0xD007, 0x6001 and
0x6002 at the charge; during `lamp drill surge`, 0x1013 at the head; after
the surge, no 0x1013.

Noted for later from the same survey (no use yet): explosions 0x6000 (level
4's 2.24 s version; level 2's own is a 0.06 s tick), 0x17007, 0xA000, 0x12008
and 0x100B; the bell tone 0x7008 is in the artifact's mixer for the planned
approach ambience.

## Console and developer switches

`lamp drill` (state), `lamp drill off|on` (session: reloads the lamps
without or with the rule; glows and events follow), `lamp drill blast`,
`lamp drill surge`. Developer: `DNTTK_DRILL=0` (start off),
`DNTTK_DRILL_AMBIENT=<percent>`,
`DNTTK_DRILL_PARTS=lamps,glows,events,ambience` (A/B), `DNTTK_DRILL_NO_ARRIVAL=1`,
`DNTTK_DRILL_AMBIENCE=<percent>` (the ambience's level, 100 default),
`DNTTK_DRILL_TRACE=1` (also the ambience's room and weights).

## Verification

- Build: `build-local`. Local tests: 353 passed (2 skipped); the native audio
  test passes with the new D45 check.
- Offscreen frames (lab `recomp/analysis/d45/`): the lit pit from the ledge,
  high corner, side and floor; the blast sequence; a surge; the shaft. Rule
  off (`DNTTK_DRILL=0`) matches the original look.
- Vanilla: every part is gated by the Modernized profile (the events, the
  sounds and the glows check it; the lamps need LIGHTING ENHANCED or RELIT,
  which Vanilla does not run).

## Limits (accepted)

- The user accepted the look, the events, the sounds and the ambience's
  level on the real display; the ambience plays at the page's levels one to
  one (`DNTTK_DRILL_AMBIENCE` scales it).
- The wall lamps' pools showed square edges on room 29's large wall in
  offscreen frames (llvmpipe); not reported on the real display.
- Heat glows are drawn by the first gantry beam in an image: a view with no
  pit beam on screen (looking straight down at the floor by the drill) shows
  the lamps' light without the drawn heat.
