# D36P: teleporters and level exits

Reference for every teleporter and level exit in the game: where each one is,
what the game does when Duke uses it, and what the Modernized first-person
view shows today. Written for D36P (first-person time-machine exit); useful to
any job that touches teleports, exits, the camera during scripted moments or
the level flow (D22J-D22O).

Evidence labels: **[C]** confirmed from the executable and the level overlays,
**[M]** measured in an offscreen lab run, **[I]** inferred. Slot N means level
object table `0x800d2550 + 4*N`. Lab scripts are local
(`recomp/analysis/d36p/`: `capture.py`, `portal.py`, `pads.py`, `probe4.py`);
runs used private card copies with the player's files hash-checked.

## Summary

- A teleporter pad is any placed object the level's own code registers as a
  pad: class 48 (`+0x15 = 0x30`), a pad record at `+0x10`, state in `+0x35`.
  Campaign, boss, arena and challenge pads are type 179; True Grit's are type
  719. Type 179 has no behavior of its own: each level's code decides what a
  pad does [C].
- 35 pads in 15 level indices: 6 level exits on pads, 6 challenge-stage exits,
  23 in-level teleporters (table below) [M].
- Three ways out of a level: the **beam-out exit** (call 3, most levels), the
  **portal exit** (call 2: TIME TO KILL, OBEY OR DIE, PIG FACTORY) and the
  **challenge exit** (any pad after every enemy is dead) [C].
- Modernized first person today: the beam-out exit and in-level teleports stay
  in first person but none of the beam shows from the eye; the portal exit
  drops out of first person (reason `orbit`) the moment the game turns its
  camera to the portal [M].

## Exit state and the beam

Exit state byte `0x800c5684`, ticked every frame by `0x80094730` (table
`0x8001734c`); timers count about 1000 per second [C].

| Call `0x80094a38(n)` | Who | Effect |
| --- | --- | --- |
| 1 | level start, crystal taken back | state 0, portal object from `0x800942fc`, portal point `0x800dd838`, end code 1 |
| 2 | levels 0, 5, 9 when their objective is met | state 1, opens the portal (`0x800945ec`: resource `0x100c`, looping hum `0x8001`, about 1 s ramp) |
| 3 | every other exit (rooms, objects, pads, boss kills, challenge pads) | state 6: Duke to class 5 (`0x80042f90`: input and fire locked), camera `+0x80` bit 0 cleared (stops following, still looks at Duke), continues counter `+0x279` += 1; if the object under Duke (`+0x17c`) is type 179, the beam-out starts |

State 1 waits for Duke on the portal pad, then starts the beam, copies Duke's
pivot to `0x800dd808` with the portal point and points camera `+0x4c` at it
(a fixed camera that turns to watch the portal), state 2; when the beam ends,
state 7 with 2000 ms. State 6 goes straight to state 7 with 5000 ms (measured
5.0 s to the statistics screen; note 600's "about 4 s" is short). States 3-5
have no writer [C].

**The beam** (`0x80099614(actor, dir)`, record ring at `0x800dd9f0`, updater
`0x800996f4`) [C]: sound `0x700a` at Duke, sparks, two blue type-24 glows, two
ends separating to 1201 units in about 0.7 s with a white-to-blue line, a
white type-23 flash about 600 units up, Duke's light `+0x1b` to 0xff and Duke
hidden (flag `0x40`) on the way out, or shown at full light on the way in, then
the glow fades. About 1 s each way. Bit `0x20000000` on `player+0` is set while
it runs; Duke's update skips control and the animation runner meanwhile.

No exit or teleport path writes a palette or screen flash [C].

## Every teleporter pad

| Level | Slot (room) | Role | Destination or condition |
| --- | --- | --- | --- |
| 0 TIME TO KILL | 15 (27) | portal exit | portal open after the three receptacles are filled |
| 5 OBEY OR DIE | 9 (31) | portal exit | portal open after red, green, blue crystals in slots 7, 11, 10 |
| 9 PIG FACTORY | 1 (61) | portal exit | portal open after holders 2, 4, 3 and slot 7 (note 601) |
| 8 HOLY TERROR | 11 (45) | beam-out exit | level routine `0x800cb2a4` tests `+0x17c` against slot 11 |
| 11 LET THE GAMES BEGIN | 20 (38) | beam-out exit | `0x800cc440`, slot 20 |
| 12 BLOOD BATHS | 9 (11) | beam-out exit | `0x800cdbb8`, slot 9 |
| 12 BLOOD BATHS | 1 (42), 2 (53), 7 (37), 8 (19) | in-level, one-way | to slot 12 (type 964, room 6); once three of the four have been used, the fourth is retargeted to slot 15 (room 13) |
| 12 BLOOD BATHS | 3, 4, 5, 6 (room 6) | in-level, one-way | to slots 10 (room 44), 11 (room 1), 13 (room 0), 14 (room 7) |
| 21-26 challenge stages | 1 (rooms 9, 7, 31, 8, 3, 16) | challenge exit | any type-179 pad once enemies-left `0x800d253c` <= 0 (`0x8009501c`) |
| 29 MOLOCH THE GATEKEEPER | 1-4 (room 6) | in-level, two-way | 1 and 2 swap, 3 and 4 swap; the exit is the boss kill |
| 20 two-player arena | 1 (4), 2 (7), 3 (0) | in-level, two-way ring | 1 to 2, 2 to 3, 3 to 1 (BASEOVR, level 20 only) |
| 4 True Grit (hidden) | 10-17 (rooms 6, 9, 17, 38, 27, 26, 31, 14), type 719 | in-level, two-way | 10 to 11, 11 to 13, 12 to 15, 13 to 17, 14 to 16, 15 to 10, 16 to 14, 17 to 12 |

Pad positions are in the lab's `pads.json`. Levels 1-3, 6, 7, 10, 15-19, 27 and
28 have no pads [M]. LEVEL07 carries pad code with no caller (dead) [C].

**In-level pads** [C]: the overlay registers them at load (`pair(pad, dest,
oneway)`: LEVEL12 `0x800cd560`, LEVEL04 and BASEOVR `0x800ca96c`, LEVEL29
`0x800cbc34`) with the class-48 handler (LEVEL12 `0x800cd5f8`). A pad fires
when Duke's `+0x17c` is the pad and the destination is idle: beam out, then
Duke is moved (one-way: to the destination's floor and starts a fall; two-way:
standing on the partner pad), then beam in. The first teleport of a level plays
a random voice line (136-139). No camera writes; Duke stays class 2. About 2 s
from stepping on to control [I].

## Exits without a pad

| Level | Exit | Kind |
| --- | --- | --- |
| 1 DUKE HILL | object slot 12 (after the lift) | beam-out (call 3, no pad: no beam) |
| 2 MINER 69ER | room 50 | call 3 |
| 3 GOLD AND GUNS | object slot 4 (type 772) after the three switches | call 3 |
| 6 FAMILY JEWELS | room 27 | call 3 |
| 7 RESISTANCE IS FEUDAL | room 32 | call 3 |
| 10 HOG HEAVEN | room 43 | call 3 |
| 27 THE REAPER, 28 WING'ED DEATH, 29 MOLOCH | boss kill (enemies left <= 0) | call 3 (beam only if Duke stands on a pad) |

Other ways Duke is moved [C]: the continue respawn (class 25, instant, re-entry
row) and the two-player respawn. Placement rows with bit `0x20000000` make a
class-6 enemy beam in on creation; none seen in levels 0 and 7.

## First person today (Modernized, measured)

| Case | View | What shows |
| --- | --- | --- |
| Beam-out exit (BLOOD BATHS pad 9, MINER 69ER room 50; 60 and AUTO frame rate) | first person held (`active`, then `input-suspended`, blend 1.0) to `world-change` at the statistics screen | none of the beam (it is centered on the eye); weapon and arms stay drawn; a still view for about 5 s |
| Portal exit (TIME TO KILL, reached by play) | first person releases (`orbit`) 0.1 s after the game points camera `+0x4c` at the portal; the game's fixed camera shows the beam and the portal collapse | the third-person switch |
| In-level teleport (BLOOD BATHS pad 3) | first person held | no beam; a cut to the destination at about 0.9 s, then the fall |

Why the portal releases [C]: `pivot()` in `modern_controls.cpp` requires
camera `+0x4c` to be Duke's pivot (`player+0x7bc`); the game repoints it at
`0x800dd808`, `orbit_begin` invalidates the orbit and first person is released
with `Orbit` (`Original` without the independent camera).

## Design (locked 2026-12-06)

Chosen with the user through the D36P design artifact (Duke 3D reference,
measured timings, Photon mockups). Modernized only; Vanilla unchanged; no menu
option.

- **One short teleport for every trigger**, Duke 3D feel: the departure pad
  flares, Duke is moved at the flash peak, a blue streak and sparks cross the
  view on arrival, control is back in about 0.3 s (the game takes 1.6 s, Duke
  locked). Duke keeps control (Duke 3D never locks input). The game's beam
  sound plays at departure and arrival.
- **Arrival and lockout as the game does them:** one-way pads drop Duke into
  the destination room, two-way pads land him on the partner pad; the step-off
  rule before a pad sends him back stays.
- **Third person:** the same timing, the game's column and rings sped up.
- **Exits until D20L (option 2):** frames 1-2 of the teleport, a short white
  hold while the level's looping sounds fade, then the statistics screen fades
  up out of the white (about 0.7 s, replacing the 5 s hold; TimeSplitters 2 is
  the model). D20L may later replace the white with its own background.
- **Portals:** keep their own look while open (hum, glow); touching one plays
  the short teleport and option 2, in first person throughout (the eye stays
  on Duke when the game repoints camera `+0x4c`).
- **Pads read as live:** every registered pad shimmers in Duke 3D's rhythm
  (4 frames of 67 ms: the disc rising, flashing toward white on the third
  and easing off, its rim, metal frame, light and glow pulsing with it) and casts blue light
  through the dynamic lights; pads that cannot be used yet (challenge pads
  with enemies left, portal pads before the portal opens) stay dim, then flare
  when they become usable. Both disc models (the standard disc and PIG
  FACTORY's smaller submerged one) are covered.
- **Framework:** anything that sends Duke somewhere is a trigger (Duke 3D's
  sector principle): pad, object or area. Every trigger fires the same
  teleport through the game's beam routine and exit call; each trigger kind
  brings its own look with three states (unusable, usable, firing). True
  Grit's teleporters get a flame look when that level is developed (between
  the first and second releases); not part of D36P.
- **Not changed:** enemies that beam in (class 6 placement rows) stay as the
  game has them.

Duke 3D reference (EDuke32 source and `GAME.CON`): the player moves in the
same tic; a beam sprite plays at both ends for 0.4 s (4 frames of 3 tics at 30
tics a second); one sound at both ends; no screen flash; a 13-tic re-use
lockout; the pad tile animates 4 frames at 67 ms.

## Implementation (2026-12-06)

Modernized only; every path checks `input_modernized()` (Vanilla keeps the
game's beam, hold and pads). Title code unless noted.

- **Beam** (`src/ttk/teleport.inc`, entry hooks `0x80099614` and `0x800996f4`
  added to `game.local.toml`; regenerated, codegen hash `0xebce51ea`
  unchanged). For Duke only: departure runs the column (rec+8 / rec+0x18) and
  the glow fade (+0x1b) `tp_speed` = 8 times as fast; arrival lets the first
  update run (the beam sound at Duke, sparks, the two blue glows, which fade on
  their own) and then ends the beam (bits `0x20000000`, `0x10000`, `0x40`
  cleared, +0x1b to the type's light). Measured on BLOOD BATHS pad 3: Duke
  locked 0.27 s (1.6 s before), control back on arrival.
- **Flash** (`src/ttk/screen_flash.cpp` `teleport_flash_depart/arrive/exit`,
  drawn by `present_tint` in `frame_replay.cpp`): host time, so it is the same
  at any display rate; rises to 0.88 over 60 ms, falls away over 260 ms on
  arrival; an exit holds 0.97 white until the game leaves play, then fades over
  320 ms on the statistics screen. It follows SCREEN FLASHES.
- **Exit** (`teleport_frame`, main loop `0x8002e850` from `0x800265d4`): when
  the exit state becomes 7 the countdown `0x800dd820` is cut to 330 ms
  (statistics 0.43 s after the exit, 5.0 s before). Pad-less exits start the
  flash there.
- **Blank presents** (framework, `gpu_gl_renderer.c`, exported patch): the
  game blanks the display between a level and its statistics; that present now
  asks the tint with slot -3, and `present_tint` answers only with the
  teleport flash (no black frame inside the white hold).
- **Portal exits** (`pivot()` in `modern_controls.cpp`): the game's look target
  `0x800dd808` is accepted while the exit state is 2 or 7 and first person is
  selected, so first person holds (lab: no `orbit` release on TIME TO KILL).
- **Pads** (`src/ttk/teleport_pads.h`: `teleport_pad_usable`, the shimmer):
  a pad (type 179; any level, any model) is usable on portal levels once the
  portal opens, on challenge stages once enemies left (a half, read as `lh`)
  is 0, for in-level pads (class 48) while idle, otherwise while no exit runs.
  Usable pads cast a blue light that shimmers in Duke 3D's 4 x 67 ms rhythm
  and carry a glow over the disc (`prop_lights.cpp`: kind
  `prop_light_teleporter`, `scan_pads`; the drawn pad found in the draw's
  registers in `near_clip.cpp`); their own light byte (+0x1b, the metal frame)
  pulses with it. Unusable pads give no light and no glow, and their light
  byte drops to a sixth of the level's value.

Limits of this build:

- First build: the disc did not dim on an unusable pad (neither the light
  byte nor the model's colors reach it). Resolved by the palettes ("Owning the
  pad" above).
- The mockups' streak and spark overlay are not drawn (no overlay image API);
  the arrival shows the game's own sparks and blue glows under the falling flash.
- Vanilla was checked by code (every path gated), not by a run: the lab's
  console set-up (`level`, `goto`) is Modernized only.
- With the Classic renderer the timing applies without the flash (the tint is Polymorph's).
- True Grit's triggers (type 719) are not pads here (their look comes later).

## Owning the pad (deep dive, 2026-12-06)

Measured in the lab (model and VRAM read through the debug port: `read_ram`,
`vram_peek`; scripts `padmodel.py`, `padrender.py`, `padown.py`, local) and
read from the renderer (`gpu_gl_renderer.c` fragment shader, `lit_col`).

**The model.** Every pad (type 179) is one model shape: 41 vertices, 36
faces, y from -15 (top) to 86 (base; up is -y), x and z within 822 of its
center. The level's own type table gives it (type 179, model index 612 in the
levels read); the copies in different levels differ only in where their
textures sit in VRAM.

| Faces | Record | What | Texture |
| --- | --- | --- | --- |
| 0-23 | 0x2c (flat textured quads) | the octagonal metal frame: outer walls, rim top | 4-bit, two palettes: the metal gray (6fbe in challenge 1) and the dark inner (6ffe) |
| 24-35 | 0x24 (flat textured triangles), face flag 2 | the disc: a fan of 12 around vertex 40 (its center), first-listed corner the center | 4-bit 32x32 disc (u 160-191, v 149-180 on page 0x43f in challenge 1; u 32-63, v 24-55 in PIG FACTORY) |

The disc's palette is the same 16 colors in every level: indices 0-6 and 10
the cyan-white glow (`0xffff` to `0xfe2a`, `0xf587`), 7-9 and 11-15 the dark
rim (`0xc9f0` to `0x9484`), every entry with the STP bit. The texel counts per
index are identical in every level read: one art asset.

**How it is drawn and lit (why the light byte barely moved it).** The static
prop loop (`0x80032288`, the object in s2) calls the model draw; Polymorph
emits each face itself (`near_clip.cpp` `object()`). A face's color is the
draw context's: +0x54 for plain faces, which carries the object's light byte
(+0x1b), and +0x5c for faces with flag 2, a constant. The disc has flag 2, so
the object's light never reaches it. In the shader a lit texel is
`texel x (vertex color x ambient + baked light + dynamic lights) x 2`, and a
bright, saturated texel of a light-fixture model keeps its unlit look (D41D,
D41AC). The added light terms do not depend on the vertex color, and the disc
texels are near white: the disc stays bright whatever the light byte, the
model tone or the emitter mark says. Its look is its palette.

**The levers (all title code; Modernized, Polymorph).**

| Lever | Reaches | Where |
| --- | --- | --- |
| Disc palette from the second texture bank | the disc's colors, any 16-color ramp, switched per draw (animation, states) | `teleport_pads.h` palettes at y 482, x 256-335; `near_clip.cpp` sets the face's palette to the bank |
| Disc UVs | the disc's texture turned, scrolled or scaled per draw | `near_clip.cpp` (the spin: corners turned about the fan's center) |
| Object light byte +0x1b | the frame's brightness (its plain faces) | `teleport.inc` `teleport_pads_frame` |
| Prop light and glow | blue light on the room and a glow over the disc | `prop_lights.cpp` (kind `prop_light_teleporter`) |
| Frame palettes (6fbe, 6ffe) | the frame's colors (trim glow, tint), same way as the disc | not used yet: the same bank swap, keyed on the frame faces' palettes |
| A replacement model | new geometry and textures (a different pad, a True Grit flame) | the D57B stand-swap route (`prop_mesh_swap`): not used yet |

**What is built.**

- Our palettes: four shimmer frames in Duke 3D's rhythm (67 ms each, the
  third the flash: the glow whitens toward white; the dark rim moves toward
  the glow's cyan blue with the beat, 0, 0.26, 1, 0.42)
  and an off palette (dark smoked glass, the pattern faint in navy).
- A usable pad's disc cycles the shimmer frames; an unusable one shows the
  off palette; a pad turning usable in play holds the flash frame for 450 ms
  (the unlock flare), with its light and glow 2.6 times as bright, then
  shimmers. Its frame follows through the light byte.
- One beat for the whole pad (`teleport_pad_beat`, 0, 0.26, 1, 0.42 over
  the four frames), all chosen at the draw on the draw clock: the disc's
  palette, its rim, the metal frame and the blue light and glow. The frame
  pulses through its own palettes: its 24 quads use two gray 4-bit ramps
  that are the same in every level (A, 20 faces, listed first; B, 4 faces),
  and ours (x 336-463, y 482, one pair per frame) lift and cool them toward
  blue with the beat; a small vertex color gain (up to 1.5) adds to it. The
  shader multiplies the texel by all the light, so the palettes move the
  frame where the light byte and vertex color barely did. The light byte
  now keeps the level's value while usable (near dark while not).
- Why: the first version pulsed the frame through the light byte, written
  on the game thread; it reached the screen about one 67 ms step after the
  disc's palette and moved only the ambient part of the frame's light, so
  the disc read faster than the frame and the rim not at all. Measured after
  (challenge 1, mean brightness): frame 53, 60, 82, 66 and the disc's rim
  56, 64, 83, 70, peaking on the disc's flash.
- The look (chosen 2026-12-06 from four studies: frame, leak, halo, disc):
  **leak with the wide halo**. Only the disc pulses; its light spills onto
  the frame and the floor as a ring lying on the pad, and a wide soft halo
  sits over the disc. The ring is a flat additive glow quad (`prop_lights.cpp`,
  `pad_pool`: half width 1050, at the disc's height) on its own texture
  (`prop_pad_ring`, u 160 of the prop-light page: faint over the disc,
  brightest at the disc's edge, 0.61 of the half width = 641 units, fading
  to nothing at the border), following the beat from about a third between
  beats to full on the flash, drawn one ordering slot nearer than the pad's
  nearest face (`PropGlow::on_prop`, as D56B's coin glows), so it lies over
  the pad's own faces while props standing in front still hide it (a fixed
  push of 48 slots, tried first, drew it over TIME TO KILL's crystal
  receptacles). The frame's vertex
  colors also take up to 2.2 times the beat, graded by each vertex's
  nearness to the disc's edge (radius and height). The frame palettes stay
  for the `frame` study only.
- What the studies showed: the pad's own dynamic light does not reach its
  frame (a strong light low over the disc left the frame at 52-54 through
  the beat, the same as disc only), so a natural spill has to be drawn.
  Grading whole faces by distance did not read as a spill (nearly every
  frame face touches the disc's edge), and the round halo texture as a pool
  washed out the disc: hence the ring.
- Console (session): `pad style leak|frame|halo|disc` switches the look for
  comparison; `pad hold 0..3|off` holds one shimmer step (developer stills).
  Lab note: the lab's screenshots trail the game by over a second, so stills
  are sorted by the disc's brightness from a running burst, one launch per
  look (`DNTTK_PAD_STYLE`).
- Console (session): `pad` (state), `pad look ours|original` (A/B with the
  retail disc), `pad spin <degrees a second>` (0 by default).

## Later: area exits dip to black (D36Q)

Since D36Q every level end plays the time slip instead of option 2's white
hold: teleporter exits flare first, exits with no departure beam (the "Exits
without a pad" table) slip at once. The kind is read from the beam, never
per level: note 622 (level-end standard).

## Limits

- The beam-out exits of BLOOD BATHS and MINER 69ER were reached with `goto`
  beside the exit and a walk on, not by full play; the portal exit was reached
  by play (D22H objectives lab). OBEY OR DIE and PIG FACTORY's portal exits
  were not captured (same code path as TIME TO KILL [C]).
- PIG FACTORY's portal pad is a smaller disc at the bottom of the flooded
  pit in room 61 (first sweep shots looked at the floor above it).
- The pad sweep put Duke on each pad with `goto x y z`, which does not set the
  object under Duke, so it inventories pads; it does not fire them.
- Boss and challenge exits were not played.
