# D17CH - OBEY OR DIE: the counter desk's see-through back

2026-12-20. Status: Done, user-accepted 2026-12-20. Polymorph, Modernized. Job:
[D17CH](../jobs/graphics.md#d17ch---obey-or-die-desk-back-see-through-room-12).
Builds on D17BA's open-model rule ([note 366](366-d17ba-open-models.md)).

Evidence labels: **M** measured in a private offscreen run (private profile
copy, empty cards; the player's files hashed before and after by the lab);
**R** read from the game's data in a RAM dump.

## Classification

- **A prop model, not level geometry (R).** Room 12 of OBEY OR DIE (origin
  5120, -11264, -2048; 2 x 3 cells) has only floor, ceiling and wall faces.
  The desk is placed object type 196 at (5441, -9516, -1288), yaw 56, renderer
  kind 1, mesh `0x80126e28`.
- **The model (R).** 12 corners, 18 FT3 faces, 600 wide, 600 tall, 340 deep.
  The customer side (local -z, toward room 17) is a top strip (y -300..-195)
  and a kick strip (265..300), with a recessed panel on the back plane
  (z +170) between them. That panel is single-sided and faces the customer.
  The sides are double-sided; the top and the recess floor are single-sided.
  The clerk side (local +z, toward room 12) has **no face**: from there you
  see the panel's culled back, so the desk is an empty frame, and the floor
  and the chair behind it show through.
- **Why D17BA did not cover it.** Its rule gives a back side to an open
  model's faces whose back faces the model's center (inner walls). This
  panel's back faces away from the center: it is the model's outside, which
  the rule leaves alone, as it should for flat panels and signs.
- **The original (M).** With the fix off (`DNTTK_MODEL_BACKS=0`, the original
  cull) the desk is see-through from room 12 and solid from room 17, as
  reported. It is original art. The PS1 GPU culls the same way.
- **Where the model appears (M).** A live probe of every campaign level and
  Modern 4 for the corner checksum: four copies each on TIME TO KILL, OBEY OR
  DIE, PIG FACTORY and Modern 4 (rooms 8, 12 and 13), none elsewhere. The
  copies have the same corners but their own textures and face order.

## Change

`recomp/src/ttk/near_clip.cpp`, in D17BA's `open_model_faces_of`: a short
list of backless models, keyed by corner count and the FNV-1a checksum of
their corner positions (the desk: 12, `0x631564e5`). For a listed model, a
single-sided face in a side wall of the model's box (an x or z plane at the
box's minimum or maximum, every corner on it) whose front turns inward also
gets its back side, drawn with its own texture, color and depth. On the desk
that is the recessed panel, so the clerk side is closed with the desk's own
dark texture, matching its sides. The top, the base and the strips are
unchanged. No new geometry and no level data touched.

Developer switch `DNTTK_MODEL_BACKS=0` keeps the original cull (it also
needs `DNTTK_OPEN_MODELS` on, the default). Counters `open_models.backs`
(meshes, faces) in the near-clip JSON; the trace event is D17BA's
`open_back`. Classic does not run unified geometry and Vanilla never reaches
this code: both are unchanged.

## Evidence (M)

Lab `recomp/analysis/d17ch/lab.py` (local), offscreen, before
(`DNTTK_MODEL_BACKS=0`) and after:

| View | Before | After |
| --- | --- | --- |
| Room 12 landmark, first person | empty frame, floor and chair visible through it | closed dark back |
| Room 12, second angle (6400, -700, facing 240) | open | closed |
| Room 12, third person | the red kick strip and floor show through | closed |
| Room 17 landmark, first and third person | solid | unchanged |
| Room 13 desks, both, from their customer side | solid | unchanged |

The room 8 and 13 desks stand with their backs against a wall. In TIME TO
KILL and PIG FACTORY the room 12 view at the same spot shows no desk; the
shots there are identical before and after. Shots are in
`research/before-after/D17CH/` (local).

Tests: `python3 -m unittest discover -s recomp/tests/local` (353 tests, 2
skipped) passes.

## Round 2: TIME TO KILL's texture and the wall flicker

The user found the OBEY OR DIE desk painted plain black, while TIME TO KILL's
copy of the same model (seen from room 75 there) has a textured surface. The
user also reported, with a video and a save state at the desk's customer side,
a triangle at the desk's lower left that flickers while stepping back and forth.

**Texture (R, M).** The OBEY OR DIE body faces (6-17: sides, top, recessed
panel) use a near-black tile (page 0x3a u c0-cf v 90-9f, CLUT 0x17b8). It is
the level's own art, not part of this change. TIME TO KILL's copy uses a
textured gray tile (page 0x28 u a0-af v 70-7f, CLUT 0x0339), which the
room's light colors red. OBEY OR DIE now takes that tile through D61B's look
pack (`build_ttk_look.py`, level 5 entry; `hidden_level_look.cpp` applies
it). The donor block (4 x 16 words) and its CLUT are copied into free VRAM
at (714, 8) and (816, 44). Both spots are zero in DB05's raw images and in a
live VRAM dump taken 10 s into the level, and clear of the gadget HUD
(x 960 and up). The 12 faces take TIME TO KILL's own UVs, moved onto the
copy. The red strips keep the level's texture. All four copies of the desk on
the level get the new look. `DNTTK_HIDDEN_LOOK=0` turns the look pack off.

**Wall flicker (not reproduced).** In the user's video, frames 575-578, the
room's west wall draws over the inside of the desk's left side panel for one
or two frames. The desk is turned 56/4096 (about 5 degrees), which puts its
left corners 7 and 37 units from that wall. The flicker was not reproduced in the lab: about 1,100
frames of SDL offscreen bursts (one at a forced 180 Hz), the user's save
state replayed (S and W, 1 s each), and two 60 fps recordings on Xvfb
(687 and 1088 frames). The near-clip fallback and scene-depth counters stayed at zero.
At the user's choice, a bounded fix is applied without a reproduction: the
desk's faces take 32 units of contact depth from either side (host faces
and native scene-depth packets, `prop_contact_shift`) and two slots of
lead in painter order. This is the D17AC payphone rule widened to this model.
Developer switch `DNTTK_DESK_CONTACT=0`. In third person Duke, standing at
the desk (its collision box stops him 340 units off its front), still draws
in front of it.

## Limitations

- The back shows the panel's texture mirrored, as the sides do.
- The wall flicker never reproduced in the lab. The user's playtest on the
  real display confirmed it gone with the contact allowance, so its exact
  cause (draw order or depth) is not established.
- An offline scan of every level's props for other inward-facing side panels
  (`hull.py`, scratch) found about 25 meshes, but the ones checked were floor
  decals and similar, not this defect. So the fix stays a list of named
  models, not a general rule. Add a model to the list when one is reported.
