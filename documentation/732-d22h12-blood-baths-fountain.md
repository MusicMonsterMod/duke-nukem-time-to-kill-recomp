# 732 - D22H12: dry space under BLOOD BATHS' fountain, and the shot to the surface

2027-01-01. User accepted 2027-01-01. Modernized, both renderers; Vanilla keeps the original.

## Report

From a save in BLOOD BATHS (level 12, room 23, 16239 9604 -32558): no water under the fountain in the big pool, and a step into the
water beside it throws Duke up to the surface.

## Cause

1. The fountain stands on four feet on the pool's floor. The space between them (x 14336 to 18432, z -34816 to -30720, height
   9088 to 10112) is open to the pool on all sides. The room's four water boxes only go round it. An original defect in
   the level data, the kind D17BD and D22H2 fixed in PIG FACTORY.
2. The land handler puts a Duke who stands or walks into water in the surface swim (`0x80056370`: state 4, animation 122)
   however deep he is. That state lifts him to the surface: from 9570 to 7370 in under a second. It applies in every level.

## Change

- `hidden_level_look.cpp`, `water_holes`: the water query `0x8005b85c` for a point in the space is asked at the nearest point of the
  water box beside it (the D22H2 method). Everything that asks sees the water. The level's data is not changed.
- `swim.inc`, `swim_deep_entry`: a surface swim 1024 or more under its surface becomes the underwater swim (state 5, animation 127)
  where Duke is, before its first update lifts him. In every level.

## Other levels

All 21 levels with a memory dump scanned for floor cells in water rooms that are open to a water box and have none:

| Place | Result |
| --- | --- |
| LEVEL 6 room 20, pit at x 27648, z 7168 | Same defect: the water ends at 11904, the floor is at 13056 and lower. Filled the same way |
| Level 7 room 7, two alcoves at z 56320 | Teleporters off a pool that is drained at the start: left |
| Level 7 room 17 | Falls down a grated shaft: left |
| Level 5 room 51 | Columns of slime at the vats: left |

## Evidence

Private runs from a copy of the save, before and after:

- Before: dry; forward, back, left and right all end at the surface (7363 to 7371).
- After: the save loads into the underwater swim at the same spot; each way out stays at its depth (8922 to 9860); up to the
  surface, a dive and the way back in under the fountain work.
- With `DNTTK_FLOODED_ROOM=0` (the space dry again) a step into the water becomes the underwater swim at that depth.

`DNTTK_FLOODED_ROOM=0` (developer) turns the filled spaces off.
