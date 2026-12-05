# 614 - The automap sprite method (D70B): pre-rendered top-down characters

Status: Done, the method is locked (user-accepted 2026-12-05). Every Duke
costume uses it. Job:
[D70B](../jobs/project.md#d70b---automap-duke-sprite-pre-rendered-90s-look).
The automap itself is [note 612](612-d70-automap.md).

This note is the specification. Anyone, person or AI agent, who adds a
character to the level map (a new costume, a mod character, a second player)
follows it to the letter, so every sprite on the map looks like it came from
the same 1990s render farm as EDuke32's player tile. The numbers here are the
defaults in the two tools; change them in the tools, never per character.

Tools (tracked):

- `recomp/tools/local/render_automap_duke.py`: the pipeline. Exports each
  model, runs Blender, finishes the sprites, finds each level's costume,
  writes the assets and the C include; with no arguments it checks that the
  include matches the PNGs.
- `recomp/tools/local/automap_duke_blender.py`: the Blender side. Pose,
  pistol, materials, lights, camera, render.
- `recomp/tools/local/ttk_anim.py`: exports a model, rig, textures and
  animation clips from the owned disc into a .blend (note 184).

Assets: `recomp/assets/ui/automap/duke-COSTUME-N.png` (N = 0..3) and
`costumes.json`; the game reads `recomp/src/ttk/automap_duke_art.inc`.

## 1. The look in one paragraph

A small, chunky, top-down pre-render of the real character model, as a 3D
artist would have rendered it in 1996 and reduced it to a game sprite: seen
from above and a little behind, head and shoulders big and near, the weapon
arm reaching forward (up the picture), legs mostly hidden under the body with
one boot peeking out behind on alternate walk frames. Smooth CG shading with
one warm key light from the upper left and a cool rim from behind, saturated
colors, a hard pixel edge with a dark fringe, a small palette, no dithering,
a soft dark halo so it reads on any floor. Drawn with nearest-neighbor texels
at any zoom.

Reference (local only, never shipped): EDuke32's `APLAYERTOP` tiles 1400-1403
(`research/eduke32`, `screens.cpp`: `APLAYERTOP + ((totalclock >> 4) & 3)`
while the player moves). Ours matches their proportions, not their pixels.

## 2. Pipeline at a glance

```
disc model + rig + walk    ttk_anim.py blender-export --group G
        |                  (animations 10, 72, 74; hierarchy 1)
        v
pose in Blender            automap_duke_blender.py: walk legs at 70 % about
        |                  their middle, hips 7 degrees out, aim arm, pistol
        v
render 512 x 512 RGBA      Cycles, Standard view, key + rim, perspective
        |                  70 mm at 1600 units, tilted 15 degrees behind
        v
sprite 80 x 80             box filter to 64 px, over near-black, key at 96,
        |                  contrast + saturation (+ denim), 48 colors, halo
        v
assets + include           duke-COSTUME-N.png, costumes.json,
                           automap_duke_art.inc (render_automap_duke.py)
```

Run: `python3 recomp/tools/local/render_automap_duke.py --assets` (about 45 s
for five costumes; `--costume NAME` for one). It needs Blender 4.x and the
owned disc. A second run writes the same bytes.

## 3. The model

- The character's own in-game model with its own textures. For Duke: each
  level group's hierarchy 1 (`ttk_anim.py`, `DB00`-`DB31` in `/D0`-`/D3`, one
  group per level index).
- Smooth shading on every face; texture sampling linear (the game's model is
  flat-shaded with nearest texels; the 90s pre-render look needs smooth).
- Materials as exported (Principled BSDF on the texture page), with
  roughness 0.4 and specular 0.6.
- Props the model does not have are modeled for the sprite, low-poly, in the
  same spirit: Duke's pistol is two boxes (slide 18 x 120 x 22, grip
  16 x 28 x 46 game units), gunmetal (base 0.09 / 0.09 / 0.10, metallic 0.85,
  roughness 0.3), parented to the right hand (animation joint id 15), the
  slide pointing forward. Every costume holds the same pistol.

## 4. The pose (the heart of the look)

All poses come from the character's own animation, adjusted, never hand-keyed
from scratch:

1. **Legs and body: the walk.** Duke's walk is two half-cycle clips laid end
   to end, 72 (left leg leads) then 74 (right leg leads), 150 ticks each (the
   second starts at tick 151). Animations 76 / 78 are the run: do not use
   them. Chest and head follow the walk clips too.
2. **Weapon arm: the aim.** The right arm holds animation 10 (pistol aim,
   one channel, held). The left arm keeps its rest pose, which reaches
   forward toward the grip. From above this reads as the gun forward, as on
   EDuke32's tile.
3. **Shrink the stride about its middle: 70 percent.** For each frame, every
   leg bone (animation joint ids 0-8: the root and both legs) is blended
   from the mean of its pose and the pose half a cycle later (the same step
   on the other leg) toward its own pose, at 70 percent (quaternion slerp;
   the root's location lerped). This keeps both legs taking turns.
   - Never blend toward one fixed pose: that keeps one foot behind in every
     frame and hides the other leg (the first revision lost Duke's left
     leg that way).
   - At 100 percent the trailing leg sticks out long and thin; at 40 percent
     the feet hide under the body.
4. **Widen the stance: 7 degrees.** After the walk pose, each hip (joint ids 1
   and 5) turns outward about the character's forward axis (armature +Z),
   mirrored, through its own joint. The feet then sit about 11 texels apart
   (4 without), so each trailing boot shows on its own side: bottom left on
   the left step, bottom right on the right step. 4 degrees still reads
   pinched; 10 starts to splay.
5. **The four frames.** Walk ticks 151, 226, 0, 75, a quarter cycle apart:
   - 0: standing, the most compact pose (the map shows it when he is still);
   - 1: the left boot back;
   - 2: passing;
   - 3: the right boot back.

   The game advances one frame per 350 units walked (`automap.cpp`).

Joint ids, not bone names: the costumes order their joints differently (the
Old West Duke's indices differ), but the animation joint ids mean the same
body part in all of them. The Blender side finds bones with `bone(id)`:

| Id | Part | Id | Part |
| --- | --- | --- | --- |
| 0 | root (hips' height) | 9 | chest (camera center) |
| 1, 4 | left hip, left foot | 15 | right hand (pistol) |
| 5, 8 | right hip, right foot | 16 | head |

## 5. Camera, lights, render

- Camera: perspective, focal length 70 mm (36 mm sensor), 1600 game units
  from the chest, tilted 15 degrees behind vertical (it looks forward and
  down), centered 110 units ahead of the chest so the pistol fits. The
  picture's up is the character's forward.
  - The perspective makes head and shoulders large and the feet small.
  - The tilt hides the leading leg behind the torso. At 8 degrees the leading
    leg pokes out ahead of him.
- Lights: two suns with an 8-degree disc. A key of 6.0 from the picture's
  upper left (rotation 30 / -30 / 0 degrees), a rim of 2.0 from behind
  (-60 / 40 / 0). World background strength 0.7 (soft fill).
- Render: Cycles, 96 samples, seed 0, no denoiser (Blender's build has
  none), transparent film, 512 x 512, view transform Standard, look None.
  The default AgX view washes the colors out.

## 6. The sprite finish

From the four 512 px renders (`render_automap_duke.py` `sprites()`):

1. Box filter each render to 64 x 64 and center it on an 80 x 80 canvas, a
   clear 8-texel border so the halo is never cut and a turned sprite never
   clips.
2. Composite premultiplied over near-black (14, 10, 8), as a sprite rendered
   over black: this gives the dark edge fringe.
3. Contrast and saturation: saturation x1.25 about the pixel's mean, then
   contrast x1.12 about 128, +6.
4. Denim: pixels where blue exceeds both red and green get saturation x1.6,
   x1.12 brighter and +10 blue, faded in over the first 24 levels of blue
   excess. This is for blue cloth only; it leaves skin, leather and metal
   alone.
5. Key: coverage below 96 of 255 is transparent, everything else opaque:
   hard 1-bit edges.
6. Palette: one 48-color median-cut palette for the character's four
   frames, no dither.
7. Halo: the sprite's mask blurred with radius 3, black at 55 percent, under
   the sprite.

The game draws the 80 x 80 square with nearest texels (`gpu_gl_renderer.c`).
The square is 1519 world units at the current zoom, clamped to 8.4-27
percent of the picture's half height (`automap.cpp`). That makes the
figure 1.35 times the first stand-in's scale.

## 7. Costumes and levels

| Costume | Rendered from | Levels (disc) |
| --- | --- | --- |
| modern | DB00 | 0, 5, 9, 14-26, 29-31 |
| oldwest | DB01 | 1-4, 27 |
| medieval | DB06 | 6-8, 28 |
| roman | DB10 | 10-12 |
| commando (hidden) | DB13 | 13 (Modern 4) |

The table is not typed by hand. The pipeline hashes each level group's Duke
meshes (vertices per joint id) and matches them to the five costumes'
(`costume_of_levels()`). It writes `costumes.json` and the include's
`k_duke_costume_of_level`. Groups with no recognizable Duke fall back to
modern. The automap selects the sheet by the current level index. Each
costume uploads as its own sprite generation, so the texture swaps when
the level changes.

## 8. Adding a new character (the recipe)

For a new costume or a new player character, an agent:

1. **Gets a rigged model** with the same joint ids as Duke (section 4's
   table), or a mapping from its bones to those ids. A mod character built
   on Duke's skeleton (note 184's pipeline) needs nothing more.
2. **Gets a walk and an aim**: two half-cycle walk clips (left leads, right
   leads) and a one-arm aim, or reuses Duke's 72 / 74 / 10 on Duke's
   skeleton.
3. **Adds a costume row** to `COSTUMES` in `render_automap_duke.py` (name
   and the group or model source). New sources other than a disc group need
   a small export step that writes the same .blend layout
   (`TTK_Duke` armature, `TTK_Duke_mesh`, actions named `aNNN_part_cNNNN`).
4. **Changes nothing else.** Same pose numbers (70 percent stride about the
   middle, 7-degree hips, quarter-cycle frames at 151 / 226 / 0 / 75), same
   camera, lights, finish and canvas. If the character is much larger or
   smaller than Duke, keep the camera distance and let the figure be larger
   or smaller on the canvas. Do not refit the camera per character, or the
   map loses its common scale.
5. **Runs** `render_automap_duke.py --assets`, then the check (no
   arguments) and `python3 -m unittest discover -s recomp/tests/local`.
6. **Looks** at the four frames at 4x next to the existing costumes (a sheet
   like `recomp/analysis/d70b/costumes.png`) and in game on the full map,
   standing and walking. Checks:
   - both boots show, one per stride frame, on their own sides;
   - nothing pokes out ahead of the head except the weapon arm;
   - blue cloth reads blue.
7. **For a non-humanoid character**, keeps the camera, lights, finish and
   canvas and replaces only section 4. Use a compact walk with the limbs
   mostly under the body, a forward-facing head, and four frames a quarter
   cycle apart, frame 0 the most compact.

Studies kept locally (`recomp/analysis/d70b/`): `sweep.png` (stride and tilt),
`sweep2.png` (stride about the middle), `sweep3.png` (hip spread),
`costumes.png` (all five), the in-game crops and the review artifact's page.

## 9. Why each number (decision log)

| Choice | Alternatives seen | Reason |
| --- | --- | --- |
| Real model, pre-rendered | cartoon art drawn by script (D70) | the D70 stand-in did not look like Duke Nukem; the pre-render is EDuke32's own method |
| Soft halo | none | reads on bright and busy floors (the user's pick) |
| Nearest texels in game | linear | linear blurred the sprite into a blob beside nearest-sampled floors |
| Full-color mock-ups | animated GIF | a GIF's 256 colors for the whole scene turned the jeans gray-green |
| 15-degree tilt, 70 mm at 1600 | orthographic top; 8 degrees | the orthographic view made the head tiny and the stride long; 8 degrees showed the leading leg |
| Walk 72 / 74 | run 76 / 78 | the run's stride is longer still |
| Stride 70 percent about the middle | 100 percent; 40 percent toward one pose | 100 percent left a thin trailing leg; one pose hid the left leg |
| Hips 7 degrees out | 0, 4, 10 | 0 read oddly close together; 10 splays |
| Denim lift | none | the jeans read gray in the reduced palette |
| 80-texel canvas, figure 64 | 64 canvas | the trailing foot touched the edge and cut the halo |
