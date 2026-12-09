# D17BY - a prop's base faces lie on what it stands on

2026-12-09. **Done, user-accepted 2026-12-09**. Job:
[D17BY](../jobs/graphics.md#d17by---level-2-bird-cage-floor-flickers-room-26).

## Report

MINER 69ER (level index 2) room 26, `NAME 2 -4599 -282 42590 213`: the
bottom of the canary's bird cage, standing on a crate, flickers.

## Identification (MEASURED)

Private offscreen lab (`recomp/analysis/d17by/cage.py`, local), first
person, Duke at the reported point (`goto ... air`).

- A near-clip primitive trace (`DNTTK_PRIMITIVE_TRACE`) at the view: the
  cage is a static prop (caller 0x80032288, mesh `0x801298a8`, instance
  `0x801cd824`, 50 vertices, 62 faces), on a crate that is another static
  prop (mesh `0x80122b5c`, 8 vertices).
- The cage's floor is a hexagon of four opaque triangles on vertices
  21-26. Fitting the crate's six faces in view space, those six vertices
  lie 0.1 unit from the crate's top plane: the floor sits exactly on it.
- Both props take the same 2-unit contact allowance (D17D, D17AL), so the
  two surfaces tied and the depth test picked by rounding as the view
  moved. A sweep of 12 views two mouse steps apart: the floor shows as the
  cage's dark plate in some, as the crate's wood in the others.
- The D17BI flat-prop rule (note 522) covers a prop that is entirely flat
  (magazines on a desk); the cage is not flat, so it did not apply. The
  original's ordering table paints the cage after the crate.

## Fix

`recomp/src/ttk/near_clip.cpp`: `object()` marks, for a scene mesh that is
not an actor, Duke's body or a flat prop, the vertices on the mesh's bottom
plane (the largest model y, exact integers; at least three: `base_vertices`).
A face whose corners are all marked is a base face (`Poly::base`) and takes
the flat-prop decal allowance (4 units instead of 2): it wins over the
prop or world surface the prop stands on by 2 units, and anything nearer
still hides it. Scene-depth packets (D17AL) apply the same rule through the
matched corner indices, so a prop's depth is the same on both paths. Only
depth moves; screen corners, UVs and ordering are unchanged, so nothing
floats. No per-level data. Faces on the bottom plane that point down are
back faces and culled as before. Classic shares the near path; Vanilla
never reaches it.

Developer: `DNTTK_PROP_BASE_CONTACT=0` restores the plain prop rule.

## Evidence

- The reported view, 12 views two mouse steps apart: off, the floor
  changes between plate and wood; on, the plate holds in every view
  (`research/before-after/D17BY/level2-room26-cage-*`).
- Every level's start view (26 levels, `ldiff.py`), off against on: under
  0.5% of pixels differ on 21 levels. Levels 3, 5, 12 and 26 (1-2.6%)
  differ in the held weapon's idle sway and level 12's animated floor,
  which change between captures (level 3 rerun: every difference inside
  the weapon's screen area). Level 23 showed 23% once, a challenge stage's
  blue spawn effect caught mid-cast; rerun, 0.1%. No surface appears or
  disappears.
- `python3 -m unittest discover -s recomp/tests/local`: 336 tests OK.

## Limits

- Accepted on the user's look in game.
- A prop whose real floor is raised above its own bottom plane (feet or
  legs lower than the floor) is not covered: its floor is not a base face.
  None is known to flicker.
