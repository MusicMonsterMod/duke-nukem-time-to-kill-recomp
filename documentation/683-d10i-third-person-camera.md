# D10I - Modern third-person camera

Built 2026-12-23. Done, user-accepted 2026-12-23. Research and options:
[note 682](682-d10i-third-person-camera-research.md). Job:
[D10I](../jobs/controls.md#d10i---modern-third-person-camera).

User decision: centered, crosshair above Duke, stages 1 and 2 together; shoulder
0, raise 200, distance 3003, follow 116 ms, drop limit 4%.

## What changed

- **Framing** (`clear_lens.inc`, `camera_raise_update`): the look point sits 200
  units over the native one in the centered view. Duke's head top is 94 over it;
  the remaining 106 scale with the lens distance, so the gap keeps its size in
  the picture when a wall pushes the camera in. A ceiling probe limits it. No
  raise in shoulder views, while climbing or while swimming.
- **Vertical follow:** 116 ms in the air, with Duke at most 4% of the camera's
  reach below the look point (12% above). A jump of over 1,500 units is a cut.
- **Turning:** the follow works in the view's own yaw frame, so turning adds no
  sideways swing. At high frame rates the presented frame turns Duke's body with
  the late mouse angle, about his own pivot (`frame_replay.cpp`).
- **Profiles:** schema 93 sets the centered view and the ORIGINAL distance once
  in existing Modernized profiles. Later choices are kept.

Development switches: `DNTTK_CAMERA_FOLLOW=original` (the old follow),
`DNTTK_CAMERA_RAISE`, `DNTTK_CAMERA_AIR_MS`, `DNTTK_CAMERA_DROP`.

## Evidence

Offscreen, 120 Hz, old follow against new, private cards.

| Measure | Old | New |
| --- | --- | --- |
| Steady turn: Duke off center, share of the picture width | 14.9% | 0.2% |
| Steady turn: body behind the view | 57.9 deg | 0.1 deg |
| Fast flick: Duke off center | 26.8% | 0.2% |
| Fast flick: body behind the view | 84.4 deg | 0.1 deg |
| Jetpack fall of about 6,000 units: Duke's hips, lowest, down the picture | 159% (out of view) | 93% |

Levels 2 and 6 were also run standing, turning against a wall while firing,
walking and crouching: the camera never declined a frame, and Duke stays in the
picture. When the lens is very close he fades, as before. Loading cost spikes in
level 2 are the same with the old follow.

`ttk-controls-test` passes in five variants (default, old follow, clear lens off,
tight camera, eduke32 jetpack), with a new D10I group: fall limit, turn, cut,
ceiling, wall and shoulder cases.

## Limits

- While climbing fast on the jetpack, Duke's head can rise to the crosshair.
- On a fast turn the muzzle flash can sit slightly behind the body.
- No menu row for the height. The newer world draw (stage 4) is not used.
- The numbers were measured offscreen; the user accepted the feel in play.
