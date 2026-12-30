# D41AH - Lamp halos hidden by the floor in front of them

2026-12-30. Status: Done, user-accepted. Builds on D41L (the prop glows), D17BX and D57X (depth-tested glows).

## Report

LEVEL 0, room 31, first person: walking toward the edge of the upper grate, the flame and halo of
the caged lamp on the level below (D41Z) showed as a bright dot on the solid floor.

## Cause (measured, read from code)

The host's lamp glows (`prop_glows`, `near_clip.cpp`) kept painter order: translucent, no depth
test. The world sorts a face by its farthest corner. A large floor face whose far corner lies
beyond the lamp is painted before the lamp's halo, so the halo landed on the floor. It affects
every lamp kind below or behind a large face, not this lamp alone. The lamp's own model was
hidden correctly: it is depth-tested.

## Change

Every lamp glow now tests the scene's depth without writing it, at the slot it had
(`glow_reach`). A glow is light in the air, not a sheet: its depth is taken half its size nearer
the eye (64 units for a flat glow), so the lamp's own faces and the wall behind it do not cut
it. The change can only hide parts of a glow, never add any. Glows that tested the depth already
(window shafts, drill pit) are unchanged. Vanilla and Classic draw no such glows.
Developer: `DNTTK_GLOW_DEPTH=0` is the old painter order.

## Evidence (private offscreen runs on a copy of the save, the switch off and on)

| Walk of 24 small steps toward the edge | Off | On |
| --- | --- | --- |
| Steps with the lamp's dot on the floor, of the 16 with the lamp hidden | 6 | 0 |
| Lamp-colored pixels in the last two steps, the lamp in full view | 112, 109 | 112, 109 |

Close views, off and on side by side: barricade lamp, entrance globe, table lamp, hanging lamp,
ring chandelier, street lamp, atomic health. No cut or missing glow seen.

## Limits

- A floor closer above a lamp than half the halo's size (about 150 units) does not hide it.
- D41S's halos at shots in flight (LIVE SHADOWS OFF) keep painter order and may show the same
  fault: no short test reached them, so they were left alone.
- Seen in both settings, not looked into: a spawned barricade's lamp box and a spawned fire
  barrel's fire come and go from picture to picture.
