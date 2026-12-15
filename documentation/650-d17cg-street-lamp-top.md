# D17CG - The LA street lamp post's top

2026-12-15. Status: Needs playtest. Builds on D57I (the post's sodium light,
note 540) and D66A (the valve wheel's capped list).

Evidence labels: **M** measured in a private offscreen run (private profile
copy, empty private cards, the player's files hashed before and after).

## Cause (M)

The post is prop type 160 (model 424 on levels 0, 5 and 9): 26 vertices, a
pole, an arm out over the road and a cobra head. Its polygon list (17
textured quads, 6 textured triangles) has no face on top: the pole's cap
(vertices 12, 13, 16, 17), the arm's top (16-19) and the head's top (18, 19,
24, 25) were never modeled, as the original third-person camera never looks
down on them. From the jetpack or a vista the arm read as two thin rails with
the inside open. Not a texture or UV fault: there is no face.

## Change

`recomp/src/ttk/hidden_level_look.cpp` (`street_lamp_cap`, beside D66A's
wheel): once the post's model is loaded (found by type 160, its vertex
signature and its list layout), the list is copied to mod memory with three
quads appended on the model's own vertices, wound to face up, and the mesh
points at the copy. Textures are the post's own: the pole's olive metal (face
5's page and CLUT, an 8-texel square as dense as the pole's sides), the arm's
gray band mapped as its underside (face 2) on the arm's and head's tops. No
new vertices. A savestate's copy is taken back by its layout. `near_clip.cpp`
and `prop_lights.cpp` (`mesh_header`, D57I's post finder) accept the copy.
Modernized only; Vanilla unchanged. Developer: `DNTTK_LAMP_CAP=0`.

## Results (M)

- Log per level 0, 5, 9: `the street lamp post's top closed (type 160, model
  424, D17CG)`; the sodium light still finds 6, 5 and 6 posts.
- Views from above (vista, level 0): the arm and head are solid painted
  metal, no inside. Street level: the post unchanged.
- A savestate saved with the cap and loaded in a new process: the cap stays.
- Before/after: `research/before-after/d17cg/` (local).

## Limits

- Judged offscreen; 21:9 and the real display are the user's check.
- The savestate take-back path (a copy at an address the new process did not
  allocate) was not reached in the lab: both processes allocated the same
  address. It mirrors D66A's, which was.
