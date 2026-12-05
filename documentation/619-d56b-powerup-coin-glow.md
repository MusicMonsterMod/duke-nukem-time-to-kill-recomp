# D56B - Power-up coins give light

Status: Done (user-accepted 2026-12-05). Job board: D56B. Builds on D56
([note 442](442-d56-necro-atomic-lights.md)) and the D57N atomic halo
([note 552](552-d57n-lava-glow-upright.md)).

The three power-up coins (invulnerability, invisibility, Double Duke) gave no
light, and each carried a halo that spun with the coin and collapsed to a
thin streak every half-turn. Of four mocked-up looks (light only; light with
the halo kept; the game's halo turned to face the camera; our own soft glow)
the user chose the last: each coin now lights its surroundings in its own
color, the game's halo is no longer drawn and a soft round glow in the coin's
color sits round it, the same from every angle.

## Findings

| Item | How the game holds it |
| --- | --- |
| Coins | Types 1047 invulnerability, 1045 invisibility, 1046 Double Duke (pickup dispatcher `0x80081a48`, note 132). Objects of kind `+0x14` = 1, not 4 like the atomic health; the spin is `+0x1c`. |
| Model | One record a type, 34 vertices: an octagonal disc (radius 152, 36 thick: 8 rim quads, 16 face triangles; vertex 0 `(0, 0, 18)`) and the halo, 8 flat textured quads in the coin's own plane (vertices 18-33, z 2, radius 159 to about 350; the last vertex `(-159, 0, 2)`), quads 9-16 of the 16-quad group. The three records share the shape; only the textures differ. |
| Which coin | The level's own model table: type table `*0x800d2660` (28 bytes a type, bit 2 of the flags: has a model, model index at `+16`) into `*0x800ddb18`. Guest memory, so a redraw worker reads the same answer. |

CONFIRMED in the offscreen lab (`recomp/analysis/d56b/`, local, private card
copies, card hashes unchanged): coins spawned with `spawn invulnerability`,
`spawn invisibility` and `spawn double duke` on LEVEL 5; the halo's
behavior seen frame by frame, and with its vertices collapsed in lab RAM the
coin draws without it.

## Implementation

- `prop_lights.cpp`: `powerup_of(mesh)` (the shape, then the model table)
  and a new kind `prop_light_powerup`, so the coins are light fixtures for
  D41AC (their bright texels keep their glow in RELIT). The D56 pickup scan
  takes the three types as kind 1 objects (`pickup_kind_ok`), each a light
  at the coin's center: invulnerability 1.00 0.80 0.25, invisibility 0.55
  0.42 1.00, Double Duke 1.00 0.38 0.52 (the D36M power-up tints), strength
  1.2, radius 1700, the D56 1.4 s throb. Taken (unlinked), the light goes at
  once. The prop scan skips the coins (kind 1 would otherwise give them a
  second, candle light).
- The glow: the D57N camera-facing billboard (white halo texture) at the
  coin's center, 760 across, level 110, tinted to the coin's color,
  breathing with its light. Like every translucent face in Polymorph it is
  painted in ordering-slot order without depth; it takes the slot just
  nearer than its coin's nearest face (`Frame::glow_slot`, as D53's TV
  ring), so it is painted after the whole coin.
- `near_clip.cpp`: a coin's faces with every corner on vertices 18-33 (the
  halo ring) are not drawn (`prop_light_skip_face`) where the glow is drawn:
  a Polymorph scene, Modernized, PROP LIGHTS on.
- Console `lamp coins off|on` (session): off draws the game's own halo again
  and no glow; it rides in `RenderState`, so the redraw workers follow it.
  `lamp pickups off|on` covers the coins' light with the atomic health's.
- Developer: `DNTTK_PROP_LIGHT_INVULNERABILITY`, `_INVISIBILITY`,
  `_DOUBLE_DUKE` ("r g b strength radius"), `DNTTK_POWERUP_HALO` ("size
  level"), `DNTTK_PROP_PUBLISH_TRACE=1` (the published prop lights every 2 s,
  nearest first).

Vanilla and Classic unchanged: the scan and the extras are Modernized,
Polymorph only, and the face skip needs the extras on.

## Evidence

- 180 Hz (offscreen, desktop GPU, the three coins in view on the LEVEL 5
  plaza): 179-180 presents a second; GPU clock-weighted, three 10 s windows
  each, ENHANCED 23.7% off against 24.4% on, RELIT 26.3% off against 26.7%
  on: within the spread of the single windows (19 to 31).
- One coin on the dark LEVEL 5 street, `lamp pickups off` against on: the
  asphalt beside the invisibility coin +20 red, +16 green, +32 blue at
  strength 0.85 and +26, +21, +41 at 1.2 (kept).
- `lamp coins off` at 180 Hz brings the spinning halo back in the presented
  frames (the workers follow); on, the round glow at every spin phase.
- Duke taking the coins: coins, glows and lights gone at once.
- Matched shots (local, `research/before-after/D56B/`): `coins-before.png`,
  `coins-after.png`, and the same mid-spin (`-turning`), RELIT.
- Unit tests (329, 2 skipped) pass.

## Follow-up: the blinking rim face (2026-12-05)

The user reported part of the coin flickering at its top left when stepping
toward and away from it, with videos (LEVEL 6 room 1, Double Duke; LEVEL 9
room 48, invulnerability). Frame by frame: when the coin is near edge-on, a
dark speckled rectangle (one rim face, in the rim's own dark gold texture)
blinks in the glowing coin.

Cause: the glow quad was painted at its own ordering slot, the coin's center
(bias -1). Coin faces in nearer slots were painted after it and showed
unglowed against the glowing rest of the coin; as Duke stepped, faces at the
coin's top end crossed that slot. Fix: the glow takes the slot just nearer
than the coin's nearest face, so it is always painted after the whole coin.

How it was found. The offscreen lab first never reproduced it: every run
used a fixed 180 or 60 frame rate. The user's FRAME RATE AUTO plus their
movement (crosshair toward the coin's top, one slow step forward and back
at the landmark) reproduces it offscreen on nearly every edge-on pass. A
primitive trace (`DNTTK_PRIMITIVE_TRACE_MESH`) showed the worker's emitted
coin outline whole in every draw (no face dropped, culling matching the view
geometry), and A/B runs showed the patches with the glow at full size and
level 0 removed them, with plane depth or scene depth off they stayed.
Wrong guesses, reverted: a depth-writing glow (translucent faces never
write depth), the D17BA open-model rule, the coin's light inside it, a wall
cutting the coin. After the fix, the same runs on LEVEL 9 and LEVEL 6 show
no patch.

## Limits

- Prop lights share a budget of 6 nearest; the rest fade by their distance to
  the 7th over 4000 units (D41E). Several coins with lamps close by (as the
  lab's row of four pickups by the plaza lamps) light weakly; one coin alone
  lights fully.
- The glow sits at the coin's center, about 130 above the floor, so its lower
  half is under the floor (as the atomic health's).
- A frame that falls back to the original renderer on budget draws the coin
  without halo or glow.
- Not checked: the real display, the field laptop, Vanilla launched (gated),
  placed coins in the campaign levels (spawned ones use the game's own
  creator).
