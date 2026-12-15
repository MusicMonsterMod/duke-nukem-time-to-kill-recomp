# D63A2 - Weapons flicker on the challenge stages

2026-12-15. Status: Needs playtest. Builds on D61B (the look pack for models a
level loads untextured, note 561) and D63A (the eye-view RPG, note 576).

Evidence labels: **M** measured in a private offscreen run (private profile
copy, empty private cards, the player's files hashed before and after).

## Cause

- **M** On CHALLENGE STAGE 6 (level 26) the armed RPG mesh (model 124, also
  the Incendiary RPG's) has two faces, the rear ends of both tubes (vertices
  4-7 and 20-23), with CLUT `0xffff` on page `0x20`: the loader's mark for a
  texture the level's set lacks, as D61B found in the hidden levels. Page
  `0x20` is VRAM x 0, y 0, the frame buffer, so the tube ends showed whatever
  had just been drawn there: lilac or magenta patches that change every frame.
  Not depth. On the campaign levels the same faces read page `0x2b`
  (u 116-139, v 60-72, CLUT `0x2a6c`).
- **M** A RAM scan of every weapon mesh (the slot table `0x800c4590`, mesh
  index at `+0xe`, the RPG's fold meshes 1080-1085 and its armed mesh 124) on
  levels 0-12 and 21-29: no campaign or boss level has such a face. Stages 1,
  2, 5 and 6 (21, 22, 25, 26) have 47, stage 3 (23) has 39, stage 4 (24) none:

  | Model | Faces | Block |
  | --- | --- | --- |
  | 117 (Crossbow) | 24 | A |
  | 116 | 12 + 2 | A, B |
  | 125 | 1 | B |
  | 124 (RPG, armed) | 2 | C |
  | 167, 195, 974 | 2, 1, 3 | C (not on stage 3) |

  Every such face is a twin (same vertex indices) of a textured face on the
  campaign levels, its local UVs the twin's minus one of three block origins,
  all on page `0x2b`: **A** u 92-139 v 84-91 (CLUT `0x3eec`), **B** u
  128-143 v 32-42 (`0x3f2c`), **C** u 116-139 v 60-83 (`0x2a6c`). The face
  lists are identical on every affected stage.
- **M** Seen in a sweep of every weapon key after `dnstuff`: the Crossbow's
  front (blue-purple stripes), the slot 6 long gun's top (a purple stripe)
  and the RPG's tube ends; HOLY TERROR (8) clean.

## Change

`recomp/tools/local/build_ttk_look.py` (`stage_weapons`): stages 21, 22, 25
and 26 take blocks A, B and C, stage 23 A and B, copied from TIME TO KILL's
raw images (donor level 0) into page 10 (A at (648, 32), B (668, 32), C (648,
48); CLUTs at (928, 46), (928, 58), (672, 68)). Each block goes up once; the
other models on it take its CLUT and page. Places: zero with an 8-texel margin
(CLUTs 4) in all five stages' raw images and in their live VRAM with every
weapon drawn (stage 2 fills page 10 from y 128 at run time), and still zero
after 25 s of combat on each stage with the fix off. The runtime
(`hidden_level_look.cpp`, D61B) is unchanged except its level cap (8 to 16).
Modernized only; Vanilla keeps the original draw. `DNTTK_HIDDEN_LOOK=0` turns
the whole look pack off.

## Results (M)

- After the fix, no weapon mesh on stages 21-26 names CLUT `0xffff`; the log
  reads `level 26: 47 faces textured, 6 VRAM blocks` (23: 39, 4).
- Stage 6, `dnstuff`, 5, six frames 130 ms apart: the tube ends stay gray
  metal in every frame (before: lilac from the second frame on). Crossbow and
  slot 6 gun on stages 6, 2 and 3 match HOLY TERROR. Stage 3's flyer orbs and
  their light draw the same with the fix on and off.
- `test_hidden_level_packs.py` checks the stage entries. Before/after:
  `research/before-after/d63a2/` (local).

## Limits

- Judged offscreen; third person was not shot (the fold meshes have no such
  face, and the armed mesh's two faces are the same in both views).
- The other models a stage loads with unresolved faces (stage props and
  unused models, for example 258, 390, 1191) were not examined: only weapon
  meshes were in scope.
