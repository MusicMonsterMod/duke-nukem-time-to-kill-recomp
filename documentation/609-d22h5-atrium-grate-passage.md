# D22H5 - PIG FACTORY atrium grate: the opening shows, the shaft wall is closed

2026-12-03. Done (user-accepted 2026-12-03). Job:
[D22H5](../jobs/campaign-performance.md#d22h5---pig-factory-atrium-ceiling-panels-and-floor-gap).

## The report

In PIG FACTORY (level 9) the secret room with the surprise item is reached
through a grate in the main atrium's ceiling: shooting it lets Duke fly
through with the jetpack, but the ceiling still looked intact. From the
private UI slot 12, a gap in the floor showed behind Duke near the secret.

## Lab

Private copy of UI slot 12 (runtime slot 11) as it was at the report (the
D22H2 lab's copy; the player's slot 12 has since been overwritten with an
OBEY OR DIE start). Lab `recomp/analysis/d22h5/` (local), offscreen,
`views.py` (goto, look, shots), `faces.py` (world faces near the grates),
`ray.py` (`light shadows ray`), `props.py` (room object lists), `m9f.py`.

## What is there (MEASURED)

- **The grate.** Object row 317, type 973 (1 hit point, type flags
  `0x89002`), at (53248, -14932, 37889), turned 90 degrees on x: a horizontal
  2048 x 1024 slab (model 1865, two slatted panels and a rim) closing the
  opening in the atrium (room 24) ceiling at y -14848, x 52224..54272,
  z 37888..38912. Shot, it takes bit 2 in `+0x00` and leaves the room lists,
  as D54 measured for breaking props: the original no longer draws it and the
  way is open. The same type closes the flooded shaft's doorways (rows 142,
  143) and two more spots (rows 326, 331).
- **Above it.** The opening leads into a 512-deep shaft of the secret room
  (room 48): walls at z 37888 (texture 1854), z 38912 and x 54272 (1853),
  the room's floor at y -15360 round it, its lamp-lit ceiling at y -17408.
- **The fourth shaft wall is missing** in the level data (x 52224,
  z 37888..38912, y -15360..-14848): from the secret room that slit opens onto
  the empty space above the atrium's sloped ceiling. This is the floor gap.
- **Why the ceiling looked intact: our own cap (D66C).** The D66C roof-gap
  filler (`sky_borrow.cpp`, note in the D66C work log) took the atrium's
  opening for a flat gap of two missing tiles (it was recorded as a twin of
  the room 26 barn roof) and filled it with two double-sided copies of the
  ceiling grate tile beside it (texture 731), a mod-memory piece drawn with
  room 24. The original grate was hidden under that cap before the shot, and
  the cap stayed after it, so the ceiling never changed and the shaft was
  covered from both sides. The `PRIMITIVE_TRACE` and the cap trace showed the
  piece (`0x9f014db0`, 8 corners, two tiles of entry 731, flag `0x200`).

## Changes (Modernized, Polymorph)

1. **Gaps that are passages are never capped** (`sky_borrow.cpp`,
   `find_shafts`). Every room's face edges are kept with their room; a gap
   (a roof ring or a flat tile ring) whose rim is also an edge of another
   room's face opens into that room and is left open, as the original has it.
   Level 9: room 24's opening (rim shared with room 48) is now left open;
   room 26's barn roof gap shares no edge and stays capped. The cap trace
   (`DNTTK_SKY_SHAFT_TRACE=1`) prints `gap rim shared with room N: a passage,
   left open`.
2. **The missing shaft wall** (`near_clip.cpp`, `pit_wall_add`): in level 9
   room 48's piece, the quad on the piece's own four corners at x 52224 is
   drawn with the shaft's wall texture (entry 1853) and the corners' painted
   colors, turned to face the eye (seen from either side). Only this spot; a
   drawn face only (no collision added). Developer: `DNTTK_PIT_WALL=0`.

Vanilla and the Classic renderer are unchanged (the caps and the wall are
built and drawn only in Modernized Polymorph).

## Evidence (offscreen, private copy)

| View | Before | After |
| --- | --- | --- |
| Fresh level 9, atrium looking up | a copied ceiling tile over the opening | the original's slatted two-panel grate |
| Slot 12 (grate shot), atrium looking up | the same copied tile (looked intact) | open: the secret room's lamp-lit interior |
| Slot 12, secret room looking into the shaft | copied tile at the shaft's bottom; slit on the x 52224 side | shaft open down into the atrium; wall closes the slit |

Shots (local): `recomp/analysis/d22h5/fresh-ab.png`, `new-ab.png`,
`gap-ab.png`. Unit tests: 318 OK (2 skipped). Level 9 cap log after the change: room 26 `tile gap filled`,
room 24 `gap rim shared with room 48: a passage, left open`.

## Limits

- The grate was not shot live in the lab: the shot state is the user's own
  save, and the fresh level shows the unshot grate. The user's check on the
  real display (shoot it from the atrium, fly up, look back) is the acceptance.
- The added wall has no collision. The original's missing wall has none
  either; the slit is 512 high above the shaft's side and was not entered in
  the lab.
- The passage test applies to every cap. A sweep of levels 0-3, 5-12 and
  21-29 with the cap trace: caps are built on levels 3 and 9 only; level 3
  keeps its one cap (the GOLD AND GUNS cavern roof, D17BP), level 9 keeps
  room 26, and the only gap left open as a passage is level 9 room 24.
