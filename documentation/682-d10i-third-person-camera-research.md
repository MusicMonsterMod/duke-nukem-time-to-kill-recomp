# D10I - Modern third-person camera: research report

Research only: nothing in the repository was changed, built or launched. 2026-12-23. The interactive page [third-person-camera-plan.html](artifacts/third-person-camera-plan.html) runs the same equations.

Labels: **[code]** read from source or the local disassembly; **[computed]** simulated or calculated from those constants; **[measured]** from an earlier recorded run, with its note; **[inferred]** my judgment. Units are game units (y grows downward). Defaults: distance ORIGINAL (3003), shoulder center, 16:9, third-person H=386. `modern_controls.cpp`, `clear_lens.inc`, `frame_replay.cpp`, `weapon_aim.cpp`, `jetpack.inc`, `game_menu.cpp`, `pc_input.cpp` are in `recomp/src/ttk/`.

**User decision, 2026-12-23: the default framing is centered with the crosshair raised
above Duke, not over the shoulder. This replaces the framing in stage 3 below; the page
has a playable demo of the height (200 units to start; his feet are then at 98 percent
of the picture height, and a shot at 1,000 units leaves about 27 degrees off the view).**

## Recommendation

1. **Keep Duke in frame:** replace the airborne and jetpack vertical follow with a faster one that has a soft limit.
2. **Turn as one piece:** make the boom rigid under mouse turning, and draw Duke's body at the late view yaw.
3. **Frame over the shoulder:** default right shoulder at 0.12 of the distance (360 at default), look point raised 64.
4. **Optional:** first person's newer world draw in third person, as its own A/B.

Build 1 and 2 first; they need no taste decision. Do 3 after the user picks a framing.

## Causes

### 1. Crosshair over Duke's head

- `pivot()` (modern_controls.cpp:367) targets Duke's root plus camera+0x88 = -256, a point at his neck. **[code]**
- `orbit_constraint()` (modern_controls.cpp:673, formula at :688) puts the eye at `target - forward*radius + right*shoulder_offset`. With shoulder center the middle ray always passes through the target, at every yaw and pitch. The crosshair is drawn at exact picture center. **[code]**
- Lens distance is 3003 + 193 = 3196. Duke spans about 45% to 89% down the picture. **[computed]** from the stand-in's head height (350 above the root) and feet 512 below it.
- The cure already exists as an option: H or SHOULDER (game_menu.cpp:503; cycle center, right, left at pc_input.cpp:221), offset 0.22 of the distance, limited to 192-640 (modern_controls.cpp:575). The default is center (`recomp/tools/local/player_profiles.py:266`).

### 2. Turning feels late

| Delay | First person | Third person | Evidence |
|---|---|---|---|
| Mouse to picture turning, 60 Hz with redraws | 66 ms | same path | measured, note 462; the view path is shared |
| Same, 120 Hz | 64-74 ms | same path | measured, note 462 |
| Same, 180 Hz | not measured end to end | not measured | submit lead only: 10-16 ms, note 392 |
| ORIGINAL presentation | 113-135 ms | same path | measured, note 462 |
| Duke's body behind the view, 60/120/180 Hz | drawn with the view | about 97 / 91 / 89 ms | computed |
| New hit or flash after its game frame | 17-23 ms (median, 16 ms setting) | 57-77 ms (pair draw) | measured, note 419 |

So the picture is not later in third person. Three other things are:

- **The boom swings.** The follow easing (0x8003ade4 to 0x8002a038) closes 1/2 of the sideways gap and 1/4 of the depth gap per 30 Hz update, in world space, so a mouse turn drags the camera around Duke. The clear lens keeps those rates (clear_lens.inc:196-202). **[code]**

| Turn | Duke off center | Settles after the turn stops | Shortest boom (3196 at rest) |
|---|---|---|---|
| 180 deg/s, 0.5 s | 2.5 deg, 8% of half width | 133 ms | 3072 |
| 360 deg/s, 0.25 s | 4.8 deg, 15% | 183 ms | 2805 |
| 720 deg/s, 0.125 s | 9.2 deg, 29% | 175 ms | 2338 |

  All **[computed]**.
- **The body trails.** `face_view()` (modern_controls.cpp:1391, called at :2163) writes the heading one update late and it is drawn at the world delay. The D14H fix is first person only: `if(eye && body)`, frame_replay.cpp:1239. **[code]**
- **The world is drawn older.** The D10H8 newer draw is first person only (`world_fp_extrap`, frame_replay.cpp:916, and :1362). Third-person world delay is 68.9 ms **[measured, note 419]**. I found no recorded technical reason for leaving third person out; the job's scope was first person.

The first two are the likely cause of the report **[inferred]**. If the player's frame rate is ORIGINAL, the longer presentation path adds to it in both views.

### 3. Falling out of the picture

- Follow rates are at 0x800c0d4c, indexed by movement mode: ground (2,5,4), **airborne (2,12,4)**, jetpack (2,10,4) for x, y, z. Airborne closes 1/12 of the vertical gap per update, with no limit on the lag. **[code]**
- Gravity 4043 units/s^2, terminal 9867 units/s after about 2.4 s (0x8003ebf4). Fall damage starts after a drop of about 5,900 units. **[code, computed]**
- The original look-at (0x80028f2c) tilted the camera down at Duke. Modernized replaces that rotation with the mouse view (modern_controls.cpp:2138-2148) but kept a lag that relied on it. This is the root cause. **[code; causal link inferred]**

| Drop | Lands after | Max lag now | Head / feet now | Max lag proposed | Head / feet proposed |
|---|---|---|---|---|---|
| 512 | 0.53 s | 324 | 0.23 / 1.09 | 88 | 0.06 / 0.91 |
| 1024 | 0.73 s | 561 | 0.47 / 1.32 | 107 | 0.08 / 0.93 |
| 2048 | 1.03 s | 958 | 0.87 / 1.71 | 111 | 0.08 / 0.94 |
| 5900 | 1.73 s | 1961 | 1.87 / 2.69 | 111 | 0.08 / 0.94 |

Screen positions run from 0 (middle) to 1 (bottom edge). **[computed]** Now, his feet leave after 0.43 s (380 units) and all of him after 1.10 s (2,446 units). The proposed columns include the 64 raise of stage 3; without it he sits about 0.06 higher in the picture. At distance 1536 all of him is gone after 0.77 s today. Proposed, he stays in view there, but his feet are below the edge even at rest.

- **Jump:** about 1.1 s and 600 units high; the lag swings from 306 (rising) to 290 (landing), so his feet dip out as he lands. Proposed: 117 and 94. **[computed]**
- **Jetpack:** climb 3457 and descend 1758 units/s (jetpack.inc:45-46) give a steady lag of about 1037 and 527. On descent his feet are out. **[computed]**
- **Lifts:** mode 0 rate 5 lags 0.13 s times the lift speed, so his feet leave only above about 1,700 units/s. I did not find lift speeds, so a fast lift is unchecked.

## Other games

Sourced:

- Unreal's spring arm has lag speed plus a maximum lag distance, with rotation lag separate: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SpringArmComponent
- Unity Cinemachine third-person follow has per-axis damping, shoulder offset, arm height and camera side: https://docs.unity3d.com/Packages/com.unity.cinemachine@3.1/manual/CinemachineThirdPersonFollow.html . Its position composer has hard limits the target may not leave: https://docs.unity3d.com/Packages/com.unity.cinemachine@3.1/manual/CinemachinePositionComposer.html
- OpenMW 0.47: shoulder offset 30 at distance 192 (about 16%), automatic shoulder switching on by default: https://openmw.readthedocs.io/en/openmw-0.47.0_a/reference/modding/settings/camera.html
- Warframe: side and far offset positions, side switch on H: https://wiki.warframe.com/w/Options
- ARC Raiders: shoulder swap for cover (search excerpt only): https://allthings.how/arc-raiders-shoulder-swap-keyboard-and-controller-controls
- Yoann Pignole on third-person cameras: in a fall, players want to see where they land: https://gamedeveloper.com/design/third-person-camera-design-with-free-move-zone
- "Panic lines" that speed the camera up for a falling player (2D): https://gamedeveloper.com/design/camera-logic-in-a-2d-platformer

**Inferred:** smooth follow plus a limit is the common pattern, and mouse turning is normally kept out of the position smoothing. **Not found:** official follow, fall or lag numbers for any shipped shooter. The numbers below are fitted to this game.

## Options, ranked

| Option | Verdict |
|---|---|
| Limited vertical follow in the air | Do first. Fixes falls, jump landings and jetpack drops |
| Rigid boom and exact rotation, body at the late yaw | Do with it |
| Narrow right shoulder, target raised 64 | Do next, after the user picks |
| Only change the default to today's 640 shoulder | Works at once, but Duke moves to 32% across and close shots bend more |
| Only raise the target, stay centered | Needs well over 100 units to clear his head and pushes his feet down |
| Newer world draw in third person | Separate A/B |
| Automatic shoulder switch, third-person FOV | Later, if asked |
| Automatic look-down in a fall | No: it moves the player's aim |
| Zoom or aim camera on fire | No: declined in D10G (note 384) |
| Blocked-shot hint | No: D10G2 was canceled |
| Compressing the boom in tight spaces | No: D10B was rolled back in D10B1 |

## Plan

### Stage 1: vertical follow

- Where: `clear_lens_solve()`, at the easing step (clear_lens.inc:196-203), modes 9 and 10 only, plus the landing until the lag has settled.
- Rule, in world vertical: `raw = clamp((raw + dy) * exp(-dt/tau), -2U, 2L)`; shown lag `L*(1-exp(-raw/L))` downward, and the same with U upward. tau = 116 ms, L = 4% of the lens distance (128 at default), U = 12% (384). Pitch and crosshair are never moved.
- The wall check that follows (clear_lens.inc:204-228) must run on the new position.
- Risks: a stiffer jump, a visible hand-over on landing, teleports and level starts (reset `raw`), and frames where the clear lens declines and the native easing returns.

### Stage 2: turning

- Turn the stored camera offset with the view, so lag comes only from Duke's own movement.
- **Both halves must ship together.** `apply_late` (frame_replay.cpp:1186) measures the lens in the game's smoothed rotation (0.659 per update). A rigid boom alone overshoots the other way by 3.1 / 6.2 / 12.2 deg at 180 / 360 / 720 deg/s; with exact rotation as well the error is 0. **[computed]** The rotation path is the `smooth` case at modern_controls.cpp:2145.
- Extend the D14H body camera to third person. It must turn about Duke's pivot, not the eye, so it needs a body position as well as a rotation.
- Risks: feet sliding on fast turns, shadows, beams and held weapon effects that follow the game heading, and quick kicks. Climbing, mantling and other owned headings must be excluded.

### Stage 3: framing

- Shoulder 0.12 of the distance (suggested limits 96-640) in place of 0.22, default right.
- Target raised 64 when standing, in the air or on the jetpack. No raise while crouched, climbing, swimming or mantling; a ceiling probe limits it.
- Menu: SHOULDER stays; add SHOULDER OFFSET and CAMERA HEIGHT to our own page in game_menu.cpp, with a schema step in player_profiles.py. New profiles get the new default; existing saved choices are kept unless the user says otherwise.

| Target beyond the muzzle | Now | 360 right + 64 | 640 right (today's H) | 360 left + 64 |
|---|---|---|---|---|
| 1,000 | 17.5 deg | 24.1 | 31.7 | 30.4 |
| 2,000 | 9.0 deg | 12.6 | 17.2 | 16.3 |
| 3,000 | 6.0 deg | 8.5 | 11.6 | 11.1 |
| Duke's place across the picture | 50% | 40% | 32% | 60% |

  Angle between shot and view, **[computed]** from the note 385 fixture (muzzle about 300 below and 100 beside the ray). Shots still meet the crosshair point. Inside 512 units the D10G1 point-blank rule applies (weapon_aim.cpp:203; walls capped at 35 deg, targetable enemies exempt).

- **Cover:** the camera sees about 260 units farther past a right-hand corner than the gun can shoot. H swaps sides.
- **Tight spaces:** the clear lens shortens the shoulder with the boom, so at the 450 floor (clear_lens.inc:51) the offset is about 50 units and Duke covers the crosshair again. The existing fade still applies.
- **Climbing** keeps its centered camera (modern_controls.cpp:573, D08J3). Swimming keeps the shoulder without the raise. The jetpack gets both. Security cameras fail the `pivot()` test and are untouched.

### Stage 4: newer world draw

Open the frame_replay.cpp:916 and :1362 gates to third person behind a developer switch. Note 419 counted a few small eye steps per second at 16 ms; a third-person boom may show them more.

### Unchanged by design

- **Vanilla and the ORIGINAL camera:** all of it stays behind `independent_camera()`.
- **First person:** gate on `fp_blend==0`, and blend out during the view switch.

### Tests

- `ttk-controls-test`: fall limit at 768, 3003 and 6144; jump, jetpack, landing and teleport reset; zero turn error at 180, 360 and 720 deg/s; climb, swim, crouch and mantle; Vanilla, ORIGINAL camera and first person byte-identical; `DNTTK_CLEAR_LENS=0`.
- `ttk-aim-test` and `ttk-input-test`; the wall sweeps of notes 380 and 385 with each shoulder.
- Offscreen runs at 60, 120 and 180 Hz: one harmless long fall, one 90 degree flick, one jetpack drop, logging Duke's screen position per present.

## Questions for the user

1. Default framing: right 360, left 360, centered and raised, or leave it centered?
2. Should a shoulder already saved with H move to 360 or stay at 640?
3. Stages 1 and 2 together first?
4. Should jumps also get the steadier camera, or only falls past some height?
5. Which save shows the worst fall? It would make the acceptance test.

## Limits

- Every fall, turn and framing number is computed, not measured in the running game. The simulation has no walls, stairs or slopes, and holds the view still in falls.
- 180 Hz mouse-to-picture delay has never been measured end to end, and the note 462 figures are not a third-person run.
- `recomp/src/ttk/tp_kick.inc` was being edited by other work during this research.
- Incidental, from reading only: `clear_lens_solve()` rebuilds the lens without the third-person kick's camera punch (modern_controls.cpp:682, :691), so that punch may be lost whenever the clear lens is live. Not tested.
