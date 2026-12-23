# D10J - Third person sees through walls: research and fixes

2026-12-23. The user chose all three fixes; they are built and
accepted (2026-12-23). Job: [D10J](../jobs/controls.md#d10j---third-person-camera-sees-through-walls).
Page: [standalone artifact](artifacts/third-person-see-through.html) (its pictures stay local).

## What was built (Modernized third person only)

- **Fade only what hides Duke** (`near_clip.cpp` `occluder_test`, `prop_box.h`): at
  `0x8002ee50` from the prop loop, the prop keeps the fade only when a line from the lens
  to Duke's head, chest, hips or feet (middle and both shoulders) crosses its box.
  Otherwise the test gets the empty rectangle first person uses. Decided from the drawing
  camera, so redraws decide as the live frame.
- **The wall wins** (`clear_lens.inc`): the ground minimum is 96, not 450. The lens stands
  48 in front of the hit or, closer than that allows, half the way; never at or past it.
- **Closed solid panels stop the lens** (`clear_lens.inc`, `prop_box.h`): a standing prop
  whose box is thin and wide enough to close an opening, and at least 85% solid in its own
  texture (32 x 32 samples, palette color 0 is see-through, blended faces do not count).
  Bars, grates, glass and crates pass. Judged once a model from the level's VRAM snapshot;
  until the snapshot exists, just after a load, panels do not stop the lens.
- **Duke's weapon fades with him** (`third_person_near_fade`): the game sets the close-up
  fade at his first joint and skips joints nearer than the projection distance (386), so
  a closer lens left a solid floating weapon. Later joints now get that fade.

- **Drawn pictures between updates** (`drawn_lens_hold` in `clear_lens.inc`, called by
  `hold_drawn_lens` in `frame_replay.cpp`; ray in `collision_view.h`, guest reader in
  `guest_collision.h`). `apply_late` turns the boom to the newest look at the length solved
  for an older one, so a turn beside a wall drew from behind it. Each redraw's lens is now
  held clear at its own angle, with the same margin and ring, inward at once and outward
  after the same hold and easing. A present cannot run the guest query, so the host reads
  the level collision; closed panels are the last update's. It does not depend on the
  game-side solve, which rarely gives no answer for an update (1 in about 420 in one
  level 2 run, cause not found); before, that let pictures through.

Developer A/B: `DNTTK_DRAWN_LENS=0`, `DNTTK_DRAWN_LENS_LOG=file` (every drawn lens), `DNTTK_OCCLUDER_FADE=1`, `DNTTK_CAMERA_FLOOR=450`, `DNTTK_SOLID_PANELS=0`.

## Evidence

- UI slots 3 and 4 (private copies): bedroom from inside (lens 333), hatch solid. First
  person looks the same in both with the fixes on and off.
- **Drawn pictures while turning** (user report, UI slot 5: turning right at varying speed
  still clipped). Seven speeds in slot 5 and four other places: 752 of 3,863 past a wall
  before the drawn-lens hold, 0 of 3,851 after. Final build, with left, right and classic
  views, movement, pitch, and 60 and 120 pictures a second: 0 of 4,415.
- The host ray against the decoded game trace (`level_trace.py`), 400 random lines in each
  level: 38 of 10,400 differ by more than 12 units (`test_collision_view.py`).
- The next test sampled only the game's camera, which is why it missed the case above.
- Moving camera, seven levels, four camera positions, each sample traced from the pivot
  through the level's collision: 1,712 of 2,274 past a wall with the old rules, 1 of
  4,051 with the new. That sample mixed two updates; 603 samples read within one update
  gave none. A level 3 spot over lava was left out: the orbit camera was not live there.
- Five solid panel types, both sides: lens in the panel in 10 of 10 before, on Duke's
  side in 10 of 10 after. Barred gates 422 and 354 still pass and fade; 278 is an open
  half door (66% solid) and passes.
- A solid door moved open and shut by memory writes: lens 338, 3,244, 338.
- Camera update 0.11 ms against 0.13.
- `ttk-prop-box-test` (new, portable, in CI), `ttk-near-test`, `ttk-controls-test` in six
  variants, `ttk-input-test`, `ttk-aim-test` and 369 Python tests (3 skipped) pass.

## Limits

- With a wall close behind him Duke fades more often.
- Vanilla is covered by the gates and tests, not played. The slot 4 hatch was not opened
  with its switches.
- Four rays 48 apart, not a swept box: something thinner than the gap could slip between.
- `DNTTK_UNIFIED_GEOMETRY=0 ttk-near-test` aborts at an older geometry check (line 804 in
  the committed file as well); not part of this job.

## Causes

1. **The in-front-of-Duke fade (UI slot 4).** The prop loop `0x80031fa0` draws a prop
   almost transparent when its center depth is under camera `+0xa0` (Duke's depth) and
   its screen rectangle overlaps Duke's (camera `+0xa8`, test `0x8002ee50`). The hatch
   (type 846, 2048 x 2048, flat at floor height) is at 3,579 against 3,674, but no line
   from the lens to Duke crosses it. Proof: setting only that type's exempt bit
   (`0x100000` in its type word) in a private run made it solid; clearing it brought the
   hole back. The near-lens fade `0x80034e18` (depth 1024) is not involved.
2. **The 450 floor of the clear lens (UI slot 3).** `clear_lens_solve` never goes under
   450 units, so with a nearer wall behind Duke the lens passes it: 58 units outside
   room 8. With `DNTTK_CAMERA_FLOOR=96` the lens stays inside at 333.
3. **Panels that do not stop the lens.** The segment query skips types with flag `0x10`
   (422 and 354 of the eight tried, both barred); the others are reported as actors, which
   the lens passed when near, or was pushed into by the 450 floor. The first version of
   this note counted five unreported types: for 365, 373 and 582, turned a quarter, Duke
   had been placed beside the panel.

First person holds because its lens is Duke's eye and `occluder_test` (`near_clip.cpp`)
gives the fade an empty rectangle there. D11B's near clipping already runs in third person.

## Survey (offline, from RAM dumps and the levels' collision files)

500 random standing spots a level, 15 levels, 16 headings, 3 pitches, centered view,
distance 3,244.

| Measure | Spots | Views |
| --- | --- | --- |
| Lens past a wall because of the 450 floor | 716 of 7,500 (9.5%) | 4,270 of 360,000 |
| The same with a floor of 96 and the 48 margin | - | 18 of 360,000 |
| Opening panel faded, not in front of Duke | 613 of 7,500 (8.2%) | 3,131 of 6,785 fades |

327 panels of 74 types close an opening and are not exempt from the fade; bars and
grates are included. Challenge stages 21-26 have no such panels and no collision file.

## Options as proposed

1. Fade a prop only when it lies between the lens and Duke (same hook as first person). Small.
2. Let the wall beat the 450 floor, down to 96. Small; Duke ghosts more often.
3. Closed solid panels stop the lens; bars, grates and crates do not. Medium; needs a
   solid-or-barred test from the panel's texture, not a list.

Recommended: 1 and 2 together, then 3. Redraw workers must take the same fade decision
as the live frame.

Sources: Quake III Arena `cg_view.c`, Undersander's collision zoom article (2013), the
Cinemachine Deoccluder manual and TRX `los_camera.c`; links on the page.
Lab (local): `recomp/analysis/d10j/`.
