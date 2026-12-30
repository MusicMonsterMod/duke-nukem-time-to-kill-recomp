# Time to Kill jobs - Controls

Job descriptions and work logs for D03-D07, D09, D10, D27, D28 and D71: input,
camera, aiming and controller. Status and dependencies are on [the job
board](../MODERNIZATION_JOBS.md); the dated session log is in the
`log-YYYY-MM.md` files beside this one. Moved verbatim from the board on
2026-11-10 (D58), one section per job in ID order.

## Jobs

### D03 — Player, camera and aiming state research

Trace this game's player transform, facing, movement inputs, camera matrices, collision, weapon direction, animation states and overlay ownership. Document verified addresses, units, call sites and evidence separately from candidates. Build only the diagnostics needed to verify those relationships.

**Acceptance:** reproducible observations identify usable hooks for movement and camera, plus an explicit aiming research boundary. Hooks check the supported disc/code/overlay identity and fail safely. Do not patch generated C or assume a candidate camera function is proven.

### D04 — PC action input, rebinding and mouse capture

Add an action layer that supports independent movement and look, keyboard/mouse bindings, input devices and context-specific actions. Preserve the original controller translation in Vanilla. Handle focus loss, mouse capture/release and menu navigation; resolve binding conflicts visibly.

**Acceptance:** bindings persist; held inputs release on focus loss; mouse capture never traps the player; menus remain operable. Modern movement actions exist independently of the original turn-left/turn-right buttons. Update the manual with implemented controls only.

### D04A - Escape reliably frees the mouse for the pause menu

User report (2026-09-30): pressing Escape to open the pause menu should release the mouse so the cursor is visible, especially in windowed mode; it was hit and miss, sometimes the mouse stayed captured.

**Acceptance:** in Modernized, every Escape press during gameplay leaves the mouse free with a visible cursor while the pause menu is open; resuming recaptures automatically; F10, F7 and focus-loss behavior unchanged; Vanilla unaffected.

**Work log (2026-09-30, Needs playtest):** cause from code: Escape released capture and set the auto-recapture request, but recapture only waited 12 host frames for a fresh gameplay offer. Escape's Start reached the game only while the key was physically held, so a quick tap could miss the original pad poll; gameplay kept running, offers kept arriving and the mouse was grabbed again about 12 frames later. Change (local `recomp/src/ttk/pc_input.cpp`): Escape holds Start for a six-frame pulse so a tap reaches the pad poll, and a new Escape hold blocks automatic recapture until gameplay offers have stopped for the freshness window (the pause took hold), counted from the Escape press; host overlays clear it. If the pause somehow still does not open, the mouse stays free (F10 or Escape again). Escape releases are now logged as `Mouse released (Escape)`. Evidence: build OK, binary `10d36eb83fbca9892dd954359c14bfcf25ddcfb1b06a0287cecbec59f2f60168`; `ttk-input-test` PASS with the old Escape pad expectation updated to the pulse and a new case (Escape while offers continue stays released; offers stop, then resume recaptures). Not verified: live gameplay pause timing and cursor visibility in windowed mode (no game launched).

**Work log (2026-09-30, playtest fix, Needs playtest):** the user reported that pressing Escape again seemed to leave modern controls without recapturing the mouse. Session log confirmed `Mouse released (Escape)` with no automatic recapture afterwards (F10 used). Cause: the resume Escape in the pause menu also set the hold, counted from that press; the game resumed within the freshness window, offers never gapped and the hold never cleared. Fix: only an Escape from running gameplay (captured, or offers still fresh) sets the hold; Escape in the pause menu only pulses Start. `ttk-input-test` PASS with a new pause-menu resume case. Game rebuilt after the session closed: binary `198673f5f5643aed5f25c543b79ec69ed0216d69e2f211a075394f3b86ded68e`.

**Work log (2026-09-30, Done):** user playtest on binary `198673f5...ded68e`; user accepted. Escape opens the pause menu with the cursor free and Escape again resumes with the mouse recaptured.

### D04B - Robust Modern controls and settings-only scheme selection

**Done (user-accepted 2026-10-23).** After loading a game and
pressing Escape shortly afterward, Duke can leave the Modern control scheme.
This is a new user-reported control-recovery problem, separate from D19Q2's
accepted paused-save investigation. The candidate reproduces a persistent
Escape capture hold and fixes its recovery; see note 205 below. D19Q2's
successful ordinary load/resume probes did not disprove this timing failure.

**Required behavior:** Modern is the default control scheme. Within a
Modernized session, Legacy controls may be selected only by an explicit,
persistent setting in the settings panel. F10 must not switch Modern/Legacy
or be required to recover Modern controls. Mouse capture/release is a
menu/focus concern, not permission to change the selected control scheme.
The user explicitly rejects silent fallback to Legacy controls.

**Acceptance:**

- Reproduce and fix load followed quickly by Escape, including repeated
  Escape presses around load completion and pause/resume. Test SAVE GAME,
  F2/F3, F6/F9, F7 and relevant legacy/debug saves using private copies.
- With Modern selected, movement, independent camera and weapon aiming remain
  Modern across loads, pause/resume, menus, console, focus loss/return, death,
  level/overlay changes and traversal interruptions. No implicit tank/Legacy
  fallback when capture or a control lease is lost. Preserve verified hook
  identity checks; robustness must not mean running hooks on unknown code.
- Settings are the sole in-game authority for Modern/Legacy selection;
  Modern is the default. An explicit Legacy setting persists and can be
  changed back there. Savestates and transient input state cannot silently
  override that preference.
- Remove F10's Modern/Legacy switching behavior. Normal play and returning
  from menus recover automatically without F10 or another recovery shortcut.
  Audit all other shortcuts and fallback paths for implicit scheme changes.
- Escape reliably pauses with a free cursor; resume restores Modern controls
  and mouse capture. Focus loss safely releases held inputs without changing
  the scheme. Menus remain usable and the pointer is never trapped.
- Test rapid transition sequences at supported frame rates, both camera
  views, and a representative set of levels/traversal states. Include
  regression tests for the confirmed timing failure and manual playtest.
- Preserve explicit `run.py --vanilla` behavior. Update the manual and
  settings/help text to describe the implemented scheme and capture behavior.

Candidate and evidence: [note 205](documentation/205-d04b-control-recovery.md). The older D04A acceptance that left F10
unchanged is superseded by this job's new requested behavior when implemented.

### D05 — Camera-relative WASD movement

Implement forward/backward and strafing relative to camera yaw, preserving the game's collision, movement speed and relevant animation rules. Separate actor facing from movement direction where aiming requires it. Define diagonal normalization and keyboard walk/run behavior.

**Acceptance:** W/S/A/D move as expected while the camera rotates, diagonal movement gives no accidental speed advantage, aiming does not force tank turning, and walls, slopes and steps remain reliable. Vanilla follows its original path.

### D06 — Independent third-person mouse camera

Add continuous yaw/pitch, sensitivity and inversion with a usable pitch range. Keep camera orientation independent of animation-driven facing. Decide how camera recentering and the game's original camera transitions cooperate.

**Acceptance:** looking while standing, moving and firing works at different host frame rates; pause/focus transitions do not produce a camera jump; input does not alter simulation speed. Original camera behavior remains selectable.

### D07 — Modern weapon aiming and crosshair

Connect view direction to actual shots and projectiles. Account for muzzle offset, close walls, third-person parallax and the original auto-aim. Make auto-aim behavior explicit and configurable where appropriate. Cover the available weapon families rather than assuming every weapon uses the same path.

**Acceptance:** the reticle describes the intended hit direction, actual impacts agree within documented weapon behavior, and shots do not pass through near cover because the camera sees around it. Log which weapons and aiming states were tested.

### D07A — View-aligned Duke facing and weapon presentation

**Done — user accepted remaining playtest, 2026-09-28.** Ongoing campaign play
covers the previously open pose/interior checks. Keep documented weapon-family
and cover limits; do not reopen without a new report.

**Implemented 2026-09-27.** In supported Modernized
view-aim states, Duke follows camera yaw while camera-relative WASD remains
independent. Supported armed poses also receive view-aligned upper-body aiming;
original recoil, draw/holster and unsupported poses retain their original paths.
Original camera/weapon aiming and right-click precision aim remain available.
The entrance wall-facing movement lock and wall-bump orbit were corrected.

Evidence: [facing and presentation contracts](documentation/22-view-facing.md)
and [follow-up checks](documentation/24-d07-controls-and-aim-options.md).
Native guard/fallback checks and bounded gameplay routes support implementation;
the user's improved-aiming and later controls feedback supports feel. Remaining
pose/interior coverage was accepted in ongoing play 2026-09-28. D08/D08C
acceptance remains valid independently.

**Acceptance:** standing, moving and firing respond coherently to mouse yaw;
Duke/body/gun presentation agrees with supported aiming within documented animation
limits; no tank-turn coupling or regression to accepted movement/camera behavior.
Verify capture/focus, draw/holster and original precision aim. Retain D07's explicit
weapon, actor-hit, reticle and cover coverage gaps; do not claim these solved without
evidence. Use isolated cards and distinguish automated checks from user playtesting.

**Feedback-pass acceptance:** reproduce and correct wall-facing movement lock;
retain mouse orbit through the verified wall-bump states; test turning and moving
away near the strip-club entrance, with interior/corner user playtesting recorded
separately. Match the chosen EDuke32-style speed policy: walk on launch, Shift
reverses speed, Caps Lock toggles autorun. Preserve saved speed bindings and
original input paths. Clearly distinguish original autoaim from the view reticle.

### D07B — Optional assisted view aiming and display controls

**Done — user accepted remaining playtest, 2026-09-28.** Assistance and display
choices were accepted in ongoing play. Half-size EDuke crosshair and **I**
toggle were already accepted 2026-09-28. D19 still owns in-game menu exposure.

**Implemented 2026-09-27.** Saved launcher preferences
independently control aim assistance (`off` or experimental `original-lock`), the
modern crosshair and the original red autoaim dot. Marker visibility does not
change assistance. D19 still owns in-game menu exposure.

For supported shot paths, optional assistance requires an original acquired live
target within six degrees of the view, visible as the same actor from both camera
and muzzle. Missing acquisition or failed cover checks retain free view aiming.
Original aiming remains selectable; the red dot is an autoaim indicator, not a
laser sight. See [current contracts](documentation/24-d07-controls-and-aim-options.md).

Evidence includes native target/cover/marker checks, bounded original-actor contact
and software/OpenGL marker routes. Later assistance-off close-combat work verified
two original enemy deaths and preserved E interaction-only behavior; see
[close-combat evidence](documentation/28-d08-close-combat.md). This is bounded
implementation evidence, not all-weapon or campaign acceptance.

**Remaining acceptance:** human assessment of assistance and independent display
choices, moving targets, near cover and supported weapon families. Record tested
option combinations and unsupported paths explicitly. Preserve free view aiming,
original options and per-profile preferences. Remaining assistance/display
playtest was accepted 2026-09-28; the half-size EDuke crosshair and **I** toggle
were already accepted that morning.

### D07C — Unified Duke3D-style aiming, facing and projectile coverage

**Done — bounded user acceptance (2026-09-27).** The user confirms aiming is
massively improved, RPG shots follow the modern crosshair at the intended pitch,
and their tested weapons align correctly through firing/aim modes. Preserve prior
automated evidence and campaign/platform limits; this is not every-weapon/era
human verification. See [playtest follow-up](documentation/41-playtest-follow-up-plan.md).

Original scope: See [reproduction and verification](documentation/40-feedback-implementation.md). Duke3D is the interaction baseline for
Modernized: mouse yaw/pitch must determine intended aim, actual weapon travel and
coherent Duke/body/gun presentation. Preserve third-person camera parallax, weapon
spread/arcs and physical muzzle obstruction. The user reports that holding aim
and firing around 360 degrees lets shots go behind a forward-facing Duke, and RPG
shots without held aim travel dead horizontal despite intended vertical aim.
They question whether the modern crosshair or original red dot actually owns aim.
The report initially says left-click, then right-click; reproduce both fire-only
and held right-click/original-aim paths with recorded bindings/settings.

Audit shot/facing/reticle ownership before choosing whether to merge, suppress or
replace the original marker. A cosmetic reticle change alone does not satisfy this
job. Modernized should have one coherent aiming policy in ordinary and held-aim
states, while Vanilla and an explicit original-aim option retain original behavior.
Treat original autoaim as an explicit assistance option, not a hidden override of
free aim. Do not extend a weapon whitelist without proving each projectile path.

**Acceptance:** record weapon IDs, settings, body/gun yaw, camera yaw/pitch,
projectile launch vectors and actual impact positions. Test stationary/moving,
360-degree yaw, high/low pitch, held/released aim, fire, holster/draw, capture/focus,
near walls/actors and camera/muzzle parallax. At minimum pistol, shotgun/rapid-fire
and RPG, plus each materially different available projectile family (including
throwables with documented arcs). RPG must visibly follow pitched aim; shots
behind Duke must have coherent turn/weapon presentation. Compare assistance off/on
and original dot visibility independently. Preserve movement/traversal. Reconcile
D07A/D07B evidence without erasing their earlier bounded acceptance. See
[next-session brief](documentation/39-next-iteration-brief.md).

### D07D - Hide the original red autoaim dot by default in Modernized

**Done (user-accepted, 2026-09-30).** Previously Needs playtest: profile schema 16 defaults `red_dot` off and
migrates older Modernized profiles off once; the marker hook now owns the dot
at its enqueue alone, so it hides on every map and state that draws it. See
the 2026-09-30 D07D work log.

**User request (2026-09-30):** with modern controls the original red autoaim
dot is not needed; the player relies on the modern crosshair. Showing both is
confusing, like two crosshairs.

Context: D07B already has an independent `red_dot` preference
(`--red-dot off`, settings item 9), but `DEFAULT_CONTROLS` in
`recomp/tools/local/player_profiles.py` sets `red_dot: True`, so Modernized
shows it by default. Suppression lives in `marker_hook` in
`recomp/src/ttk/weapon_aim.cpp` (`DNTTK_RED_DOT=0`), and it steps aside when
`g_precise_mode`, `g_ls_mode` or `g_psx_call_bail` is set, so the dot can
still appear during right-mouse precision aim and in some other states.

**Acceptance (user, 2026-09-30: off by default in Modernized):** the red dot is off by default in Modernized, regardless of the
weapon aiming or camera option, and only the modern crosshair shows, in third
and first person, for every supported weapon and during held aim, jetpack
flight, swimming and scripted cameras. A profile migration turns it off for
existing Modernized profiles that still hold the old default. Record how an
explicit user choice is told apart from that default. The setting stays
available for anyone who wants the dot back (note in the manual that
`original` weapon aiming hides the modern crosshair, so turning the dot back
on is the way to get a marker there). Hiding the dot must not change aim
assistance, autoaim target acquisition or damage. Vanilla is unchanged and
keeps the dot. Update the manual examples that pass `--red-dot off`.

### D07E - Stale-lease shots fall back to the original auto-aim

**Done (user-accepted 2026-10-19; [note 154](documentation/154-d07e-frame-lease.md)).** Found in D22D (2026-10-19, offscreen lab). The shot adapter only
adapts a shot while `shot_ready()` holds. `lease_ready` needs the camera hook
within 4 host input frames (`f.sequence - camera_frame <= 4`); when that
lapses (seen with Duke idle, animation 63, mode 0, under the load of an
upgraded energy stream: 11 of 28 shots), the shot fires through the original
path with the original auto-aim and, for the energy weapon, the original lock.
This applies to every weapon. Also seen: Modernized with `original` weapon
aiming never made an original energy lock, because Duke's aim vector
`player+0x144` still pointed the old way after modern movement turned him;
check whether guns in that mode fire along it too. See
[note 152](documentation/152-d22d-energy-beam.md#limitations-and-findings).

**Confirmed 2026-10-19 (real GPU offscreen, the player's settings copied:
120 Hz, fast timing, 150% CPU, 4x; lab `recomp/analysis/d07e-lease/`).**
Host input frames advance once per emulated vblank (60 Hz). The game
normally updates the camera every 3 (20 fps): idle, walking and the pistol
missed nothing (87 shots; the one miss was a run-collision bump, animation
95, where the movement state is camera-only). With the upgraded energy weapon
the game slows to 4.6-4.9 vblanks per camera update (about 12 fps) and 34 of
107 shots missed the adapter, all `gap=5` (21 of 33 while standing). So any
slowdown below 15 game fps drops view aiming to the original aim, and the
same fixed 4-vblank window gates movement (`lease_ready`, the jump camera
and fresh-movement checks, `ground_frame`). New diagnostics: aim JSON
`lease_misses` / `last_lease_miss`, `DNTTK_AIM_TRACE=1` prints
`ttk-aim-lease-miss`, and `DNTTK_TEST_INPUT` accepts `cheat=<word>` and
`act=<action>`.

**Fixed 2026-10-19.** The lease window is one game frame: the slowest of the
last four camera intervals plus one, 4 to 10 vblanks (4 at the normal 20 fps);
energy weapon 0 of 105 misses, pistol 0 of 88. `original` weapon aiming: modern
movement never turned Duke, so the original shot followed the heading the save
gave him; now his heading follows the camera as with `view` (user choice), and
the original shot, auto-aim and energy lock follow it (5 original locks).

**Acceptance:** cause of the stale lease measured; Modernized view-aimed
shots never silently use the original auto-aim in a supported state; the
`original` weapon-aim profile aims and locks like the original; Vanilla
unchanged; the user confirms.

### D07F - Airborne shots ignore the crosshair

**Done (user-accepted 2026-10-20, [note 160](documentation/160-d07f-airborne-shots.md)):
airborne shots use the view aim on the camera-only lease.** Opened
2026-10-20, found by the user while testing D19G. Firing
while jumping does not follow the crosshair: the shot goes straight ahead of
Duke. Repro (user): switch to the rocket launcher, point at the ground, jump
and fire looking down, jump and fire again looking down, then the same with
the shotgun: the blast marks land ahead of Duke, not where the crosshair
was. Likely the view-aim path (D07C) does not own shots in the airborne
states the manual jump (D08Z) uses; verify before fixing.

**Acceptance:** jumping (assisted and manual jump, first and third person)
and firing at the ground or up hits where the crosshair points, for the RPG,
shotgun and the other view-aimed weapons; grounded aim unchanged; Vanilla
unchanged.

### D07G - Readable crosshair scaling in windowed mode

**Status: Done (user-accepted 2026-10-26).**

User report, 2026-10-26: the crosshair looks very small in windowed
mode. Improve its scaling/readability across window sizes. Exact window size,
renderer, aspect ratio and display scale were not supplied; no cause established.

Reference completed **D08A22**, [switcher/card scaling](#d08a22---switcher-strips-and-mission-card-scale-with-the-window-like-the-native-hud):
that repair scaled host UI from the fitted game picture instead of integer-floored
window height, with fractional scale, nearest sampling and a minimum readable size.
Its picture-height / 480 formula was specific to strip art authored at 2x; do not
assume that exact factor suits the crosshair. Its OpenGL/Software and 4:3/16:9
window-size matrix is useful prior evidence. Also consult D07B's crosshair display
contract and D24A's later original TTK art work before changing the visual asset.

When explicitly selected, inspect the current crosshair drawing/scaling path and
compare it with D08A22. Define a readable size relative to the fitted game picture,
including small windows, resizing, fullscreen and letterbox/pillarbox layouts.
Preserve crisp artwork, accurate screen/aim centering, crosshair visibility settings,
weapon aiming and Vanilla behavior. Do not merely enlarge every fullscreen size.

Acceptance: the crosshair remains readily visible in small/windowed play, scales
consistently without abrupt size jumps, stays centered within the game picture,
and retains acceptable fullscreen proportions. Verify representative sizes and
aspect ratios on supported renderer paths; user playtest decides readability.

User accepted. Implementation and documentation
commit/push authorized. [Note 276](documentation/276-d07g-crosshair-scaling.md) records
the completed verification and remaining platform coverage limits.

### D07H - Red dot off but drawn on the 180 Hz redraws

**Status: Done (user-accepted 2026-11-10; cause CONFIRMED live and fixed, see the work log below).** Earlier: Monitoring (diagnostic build; cause not reproduced). Kept open but not
to be actively worked on until the user reports the dot again (user, 2026-11-10).
The dot had not been seen since early development before this report. When it
returns, read the `[TTK red dot]` line in that session's log and fix by its reason;
if it stays away through normal play, close as not reproduced and keep the silent
report.

User report, 2026-11-10 (live, video `research/screencaps/Video_2026-11-10_00-38-20.mp4`,
local): with RED DOT off the original aim dot reappears above and left of the
modern crosshair. Live session (profile Modernized, AUTO AIM EDUKE32, WEAPON AIM
view, GEOMETRY PRECISION corrected, 180 Hz AUTO): weapon 8 (key 5), on a level-1
rooftop near (40727, -3580, -8171) after jetpack, push grabs and four pause/resume
cycles. Debug port: the marker hook hid one dot per game frame (63 in 64 frames)
while 380 of 380 presents in the same window were redraw-worker images, and the
dot was on screen in every desktop grab. Worker spawns 15 (3 + four re-forks).

Not established: why the redraw workers do not hide it in that session. Ruled out
offscreen at 180 Hz (private copy of the session's slot 6, the player's controls
and precision settings, weapon 8 idle and firing): workers hide every dot and
re-run the code identity check per redraw (a frozen fork-time verdict was the first
hypothesis and is refuted). Scripted pause, cheats, view toggles and walking did
not re-fork workers there.

Acceptance: with RED DOT off in Modernized, the original dot never shows in game
or redraw images at any frame rate, for every weapon and state; RED DOT on and
Vanilla unchanged; hiding must not change aim assistance or damage.

**Work log (2026-11-10, recurrence, Needs playtest).** The user saw the dot
again and saved the session to UI slot 6. Session log: `[TTK red dot] off but
drawn in redraw <pid>: ... state 1 ...` from each of the three redraw
workers, none from the game process; the game had hidden 58 dots. `state`
means one of `g_ls_mode`, `g_psx_call_bail` or `busy` was set. sudo gdb
(batch, read only) on the live worker: `g_ls_mode` 0, `g_psx_call_bail` 0,
`ttk::busy` 1; the game process: all 0. Cause (CONFIRMED): `busy` is set
across the aim code's calls into game routines; a worker forked inside that
window (`render_worker.c` `spawn`, from the worker maintenance that runs in
replay publish and submit) inherits `busy` 1 and never clears it, so its
marker hook reports `state` and draws every dot. That fits the first report
(the game hid each dot, every redraw image showed it, worker re-forks
before it). Fix: `weapon_aim.cpp` registers a `pthread_atfork` child handler
that clears `busy` (a forked worker never resumes the interrupted aim work);
not on Windows (no fork). Verified on a private copy of UI slot 6 at 180 Hz:
gdb set `busy` 1 in the game, called `psx_mod_replay_workers_refresh`, set it
back to 0; every new worker read `busy` 0 through `/proc/<pid>/mem` (no stop,
so no deadline kill), no `[TTK red dot]` report, no dot in the shots; build
OK, `ttk-input-test` and `ttk-near-test` pass. The diagnostic stays. Not
verified: the user's own play (needs a relaunch: the running game uses the
old build).

### D09 — Modern controller support

**Status: Done (user-accepted 2026-10-27).** User reports the controller working reliably and authorizes closeout. Implementation, tests and documentation commit/push authorized. [Note 289](documentation/289-d09-modern-controller.md) retains bounded test evidence; this acceptance does not establish a diagnosis of the historical two-pad selection report.

Provide left-stick movement, right-stick look, configurable sensitivity/inversion, dead zones and sensible action bindings using the modern action layer. Support switching input devices and disconnect/reconnect.

**D34B carryover (2026-10-27):** user reports being stuck at Red Duke /
Blue Duke character selection. D34B was closed for now at their request with
no further code changes, not accepted as a working physical-controller route.
Diagnose two physical pads and per-seat menu/character confirmation, then repeat
the complete split-screen match and real-display checks from D34B. Existing
virtual SDL results do not establish hardware acceptance. See
[note 288](documentation/288-d34b-classic-split-screen.md). D09 remained Todo at that closeout; the user subsequently selected it.

**Acceptance:** stick movement is predictable, no drift at rest on the tested controller, menus and gameplay agree on bindings, and disconnects do not leave held actions. Record tested hardware and limitations.

### D09A - Separate keyboard and gamepad seats for local two-player

**Status: Done (user-accepted 2026-10-27). Dependencies: D09
(Done), D34B implementation (retained; physical two-pad acceptance remains bounded).**
Register keyboard and gamepad as independent player controllers for local
split-screen: one player uses the keyboard, the other a physical gamepad.
Investigate existing seat assignment and keyboard merge before implementation.
Provide clear assignment/confirmation so keyboard input can select and confirm
one character while the gamepad independently controls the other.

Acceptance: both seats can select, confirm and start a match; keyboard movement,
fire and actions affect only its assigned player, and gamepad input only the
other. Verify pause/resume, results/exit, save/load and pad disconnect/reconnect
without cross-talk or stuck actions. Preserve accepted single-player mixed
keyboard/mouse/gamepad use, existing two-gamepad play and Vanilla. Keep original
split-screen gameplay rules; modern per-player cameras and networking are not
part of this job. Record hardware, routing and real-display test evidence.

Implementation and bounded evidence: [note 290](documentation/290-d09a-keyboard-gamepad-seats.md).
OPTIONS > CONTROLS > TWO PLAYER INPUT selects KEYS AND PAD. User confirms the
controller/keyboard arrangement fully works and two-player works as a
foundational first step. D09A is accepted; modern gameplay/presentation is D34C.
This is user-reported acceptance, not newly observed exhaustive hardware tests.
User explicitly authorizes implementation/documentation commit and push closeout.

### D09B - Restore classic gamepad auto-aim and red dot

**Status: Done (2026-10-28). Related: D09/D09A, D07D/E.**
User reports Legacy controls with AUTO AIM ON and RED DOT ON do not restore the
original behavior. Investigate auto-aim and the classic red dot separately:
trace saved settings, live values and original gameplay/marker systems, and
identify any input, aim or rendering overrides. Establish original behavior
from evidence; neither a modern aim-assist substitute nor the modern crosshair
is an assumed equivalent.
First report each feature's blocker, whether direct restoration is feasible,
and limitations/alternatives. Then implement supported restoration where
practical, scoped to relevant control/aim modes. Preserve accepted modern mouse
aiming, first-person behavior and Vanilla. Prefer original systems.
Acceptance requires an actual gamepad in Legacy controls: test auto-aim and
red dot independently and together, including acquiring/changing targets and
firing; demonstrate observable settings effects and correct disabling. Record
physical-device evidence separately from injected input or source inspection.
Accepted result: scheme transitions apply Legacy auto-aim/red-dot ON and
crosshair OFF, or the reverse for Modern; manual overrides remain available.
RED DOT ON suppresses the modern crosshair. Render workers refresh on confirmed
scheme/marker changes, fixing the stale red dot after switching to Modern.
The user confirms everything working and authorizes closeout. This is user-reported
playtest acceptance; automated evidence remains separately labeled in
[note 294](documentation/294-d09b-classic-aim.md).

Candidate findings: private single-player Legacy tests reproduce native auto-aim
and the original red marker. All four preference combinations act independently.
The menu incorrectly claimed RED DOT needed AUTO AIM ON; that dependency and
its description are corrected. User now reports auto-aim works and identifies
UI slot 4 for the missing dot. RED DOT ON now suppresses the modern crosshair
without changing aim assistance; RED DOT OFF restores its prior preference. No gameplay restoration is justified by these
results. The reported failing context and physical-controller acceptance remain
open; this is not a diagnosis of the user's report. [Note 294](documentation/294-d09b-classic-aim.md).

### D09C - Controller rumble

**Status: Done (user-accepted 2026-12-24). Dependencies: D09, D09A.** User (2026-11-04, canceling
D12E2): rumble moves to the backlog as a standalone job for later.

Known from earlier notes (not yet verified on hardware): the game drives
DualShock vibration through `0x8001e840` (wall bump, note 131; jump-wall
bounce, note 134; damage types, note 370), and the framework already relays
the guest pad's small/large motor values to `SDL_GameControllerRumble`
(`update_controller_rumble`, seat routing per D09A note 290). Note 381's
no rumble in the host meant no host-originated rumble. Physical rumble has
never been tested on this build.

Scope: verify the original vibration reaches a real pad (wall bump, damage,
explosions) with the game's vibration setting; fix the relay if it does not;
then propose Modernized rumble for events the original leaves silent (kick
hits in first and third person, firing, landings), with an on/off and
strength setting and nothing on a whiff. Two-player routing per seat. Vanilla
keeps the original vibration only.

Acceptance: the user feels the original events on their pad; Modernized
additions judged with the user; keyboard-only play and Vanilla unchanged.

Work log, 2026-12-24 ([note 694](../documentation/694-d09c-controller-rumble.md), [artifact](https://claude.ai/artifact/YM7vt4sxtVhqsSHt8wNGov)):

- The original's vibration never reached a pad: the game saw a digital pad without motors. Vanilla now
  presents a pad with motors and holds the shortest pulses to 50 ms.
- Modernized has its own mixer: 34 effects and 7 held beds for weapons, hits, landings, kicks that touch, blasts by
  distance, pickups, jetpack, earthquakes, teleports, the level end, death and low health. A miss is silent.
- OPTIONS > CONTROLS > VIBRATION: OFF, 10 to 100, a sample at each step (schema 98).
- Verified offscreen with a virtual gamepad and native tests. User accepted. Not tested separately:
  a two-player game with two pads and the rarer events in play (note 694).

### D09D - Gamepad feel review: turning smoothness and run

**Status: Done (user-accepted 2026-12-24). Dependencies: D09.**

Playing with the gamepad feels off compared with the mouse. Two reported
symptoms:

- Turning with the right stick looks like a low frame rate, even when the
  game is running at full rate.
- Running by holding the stick far over is very hard to keep up, and Duke
  is nearly always running anyway. Either a click of L3 toggles run (held
  until clicked again or the stick returns to rest), or L2 (the back trigger)
  runs.

Scope:

- Measure first. Check whether the turn really steps (camera yaw per
  displayed frame at 180 Hz and 60 Hz, stick sampled per frame or per game
  tic, any quantization or smoothing in the stick path) or only reads as
  steppy because of its response curve and acceleration. Separate a
  presentation fault from a feel choice.
- Research how AAA first- and third-person games set up a pad, with sources:
  stick dead zones (radial, inner and outer), response curves, turn
  acceleration and ramp-up, aim assist slowdown (and whether it fits here),
  sprint on L3 (toggle or hold) or a trigger, and the default layouts of
  well-known shooters and action games. Aim for a scheme most players feel
  at home with.
- Propose a default scheme and its settings (a run toggle, the turn curve,
  options a player can change) for the user to choose, then implement the
  chosen one in Modernized. Vanilla keeps the original pad. Prompts, KEY
  BINDINGS (D19AG) and the manual follow the change.
- An artifact presents the research and the proposal: what the games do,
  the measurements, the options side by side.

**2026-12-24 - Turning fixed, schemes proposed.** With the right stick held still, 75% of the presents at 240 Hz
showed no turn (52% at 120 Hz, 23% at 60 Hz): each input frame's turn was drawn as one step. The stick is now a
rate that every present reads for its own time; 1 to 2% after the fix. Running needs L3 held down, since stick
deflection never decides it. The research, a playable demo and three schemes are in
[note 693](../documentation/693-d09d-gamepad-feel.md) and its artifact. Remaining: a playtest on the real display
with a real pad, and the choice of run and turn scheme.

**2026-12-24 - Scheme chosen and built.** The user confirmed smooth turning in the game and chose always run with
balanced turning. OPTIONS > CONTROLS has STICK RUN (ALWAYS, TOGGLE, HOLD) and TURN FEEL (STEADY, BALANCED, QUICK,
LINEAR); STICK LOOK and STICK DEADZONE default to 200 and 15 (schema 97). In ALWAYS and TOGGLE a walk or a run is
always at its full pace; before, the pace also grew with the push. Measured in the game, tests pass
([note 693](../documentation/693-d09d-gamepad-feel.md)). User accepted.

### D09E - Left stick: swimming on the water surface goes in all directions

**Status: Done (user-accepted 2026-12-25). Dependencies: D09, D09D.**

Report (UI slot 2, TIME TO KILL, level 0): moving on the surface of the water with the left stick
feels wrong; Duke goes in all sorts of directions. A read-only copy of the save is in the ignored
`recomp/analysis/d09e/slot2/`.

To establish first (answered in the work log): whether W/A/S/D at the same spot is right, whether swimming
under water is affected, first and third person, and whether it predates D09D (stick run and pace) or
the fluid motion work (D08AH). Compare the stick's angle with Duke's actual path around the full
circle, at gentle and full push, with the camera still and turning.

Acceptance: on the surface Duke goes where the stick points relative to the camera, steadily, at any
angle and push, as smoothly as on land; keyboard swimming, diving, climbing out and Vanilla
unchanged; the user confirms on their pad.

Work log, 2026-12-24: reproduced offscreen from a copy of the slot, the same in first and third person. The surface
stroke had eight fixed directions, up to 50 degrees off the stick, and any sideways lean pressed a strafe button:
a 3 degree sway threw Duke about 20 degrees off, and turning the stick round once left him a median 42 degrees off.
Now he swims along the stick (within 3.2 degrees at 24 angles, walk and run) with one stroke at a time, no idle
between strokes, a clean stop, and he climbs out with E wherever the stick points. The cause predates D09D (read,
not run on an older build). Under water was right already. Keys and Vanilla measured unchanged; new native test
groups pass ([note 695](../documentation/695-d09e-stick-surface-swimming.md)).

User accepted the motion, 2026-12-24. Two follow-ups from the same playtest: D09E1 and D09E2.

Closed out 2026-12-25. User accepted.

### D09E1 - Exact directions for keys in water, wall climb and the stick audit

**Status: Done (user-accepted 2026-12-25). Dependencies: D09E.**

The user chose to correct the W+D diagonals on the water surface too, and asked whether wall climbing and the
jetpacks share the stick fault. Acceptance: key diagonals swim at 45 degrees; a slight lean of the stick never acts
as a full direction on climbs, hangs, falls or the CLASSIC jetpack; keys elsewhere and Vanilla unchanged.

Work log, 2026-12-24: keys use the stick's exact surface heading (within 3 degrees; E climbs out in all six key
directions tried). The audit confirmed the fault on walls (any lean climbed at 45 degrees), the CLASSIC jetpack (28 degrees off)
and near-sideways on ladders; the MODERN jetpack's path was right. The held directions are now the nearest of eight
with hysteresis, and a wall climb follows the exact angle at the same pace. The CLASSIC jetpack keeps the
original's own 28 degree diagonal. Poles, chains, hangs and unowned falls use the same held directions but were not
measured ([note 695](../documentation/695-d09e-stick-surface-swimming.md)).

Closed out 2026-12-25. User accepted.

### D09E2 - Crosshair above the head in water

**Status: Done (user-accepted 2026-12-25). Dependencies: D09E, D10I.**

Report: with the camera that puts the crosshair above Duke's head, the crosshair sat on his head in water.
Acceptance: the same clearance on the surface and underwater as on land, eased between them; the other
views, first person and Vanilla unchanged.

Work log, 2026-12-24: D10I's look-point raise was switched off for swimming. It now has a share of its own on the
surface and underwater. Measured: his highest joint is 41 and 36 lines below the crosshair (land 38) and the raise
eases through dive, surfacing and climb-out. A low ceiling over water was not measured
([note 695](../documentation/695-d09e-stick-surface-swimming.md)). The user's playtest confirmed that shots in water
land on the crosshair.

Closed out 2026-12-25. User accepted.

### D09E3 - Body faces the crosshair while shooting underwater

**Status: Done (user-accepted 2026-12-25). Dependencies: D09E, D08O2A.**

Report: swimming sideways with A and D while shooting, Duke's whole body turns left or right although the
camera does not, and the shots still land on the crosshair.
Acceptance: while he shoots, his body faces the crosshair in every swim direction; he still travels the asked
way at the same pace; swimming without shooting, the surface and Vanilla unchanged.

Work log, 2026-12-25: under water the body heading was the travel direction, 90 degrees off the crosshair with A or D
and 180 with S; only the shoulders aimed. The travel heading is now used only by the original's swim step. While he
shoots the drawn body stays on the crosshair with a 12 degree lean into a sideways swim. Turns are eased, as on the
surface ([note 695](../documentation/695-d09e-stick-surface-swimming.md)).

Work log, 2026-12-25 (2): user accepted the shooting posture and asked for it at all times. All underwater swimming now keeps
the body on the view with the same small lean toward the side he moves; paths and pace as before. The lean
was not reaching the drawn model at first (the facing written before the model build, and the redraw between updates, undid
it); fixed and measured on the skeleton.

Closed out 2026-12-25. User accepted.

### D09F - Quick forward flick of the left stick steps Duke backward

**Status: Done (user-accepted 2026-12-25, [note 701](../documentation/701-d09f-stick-rebound.md)). Dependencies: D09D.**

The user reported, playing from UI slot 1 with a gamepad: after an extremely quick forward flick of the left
stick, Duke walks a step or two backward. It does not happen every time; varying the flick brings it out.
Found during the D23AG1 playtest. No evidence links it to that change, which only places pictures.

Not investigated. First idea, PROPOSED and unproven: a released stick springs past its center, and
the few samples on the other side pass the dead zone and read as a short push back. With STICK RUN each push moves at
a full walk or run pace (D09D), and a step once begun may play on, so a brief overshoot could show as whole steps.

Work: record raw left stick samples of real flicks on the user's pad (time, x, y) beside the direction the game
is given and Duke's movement, to tell an overshoot from a fault in our own handling (stale direction, the turn to face
the camera, the walk/run hook). Replay the recording on a private copy of the slot, then fix the cause found.

Acceptance: recorded and synthetic flicks forward, back, left, right and diagonal never move Duke against the
flick; a deliberate quick reversal still answers at once, with no added delay to starts, stops or turns; slow
pushes and STICK RUN's rule are unchanged; first and third person; keys and Vanilla unchanged.

Work log, 2026-12-25: the idea above is confirmed. On the user's pad a fast flick springs past center, by up to 67% of a
full push for 10 to 30 ms; one input frame landing there ran Duke a whole stride backward. The rebound now counts as
rest, and a reversal past 80% of the push counts at once. The user's recorded flicks replayed in the game: Duke went
against 21 of 40 before and 0 of 60 now, first and third person; none crouched or on the water surface. Recorded
reversals turn him in 14 to 54 ms (19 to 33 before). At every frame phase a fast reversal reads 16 ms later on
average, short of the acceptance's no added delay to turns; the user is to judge it. Vanilla measured unchanged. Climbing
and the jetpack share the path but were not run ([note 701](../documentation/701-d09f-stick-rebound.md)).

Closed out 2026-12-25 after a playtest on the real pad, the feel of reversals included. User accepted.

### D09G - Always run option for the keyboard

**Status: Needs playtest (v0.1.0-alpha.4; 2026-12-30). Dependencies: D09D.**

A new player did not notice that Caps Lock turns on always run and held Shift the whole time. The user wants a menu option, on by default, that turns the meaning of Caps Lock around, as EDuke32
has it. The keyboard then behaves much like the gamepad, which already runs by default (STICK RUN: ALWAYS).

Today: `autorun` in `recomp/src/ttk/pc_input.cpp` starts off at every launch and is never saved. Caps Lock switches it (RUN MODE ON / OFF), and Shift does the opposite while held.

Wanted:

- An option, working name ALWAYS RUN, saved, ON by default for new and existing players. ON: Duke runs, holding Shift walks, Caps Lock switches to walking. OFF: as today.
- The gamepad does not change. STICK RUN: HOLD reads the same `autorun` value today, so it has to be kept apart from the new default. ALWAYS and TOGGLE have their own rule already.
- Crouching, wading and swimming follow the same speed key; check each with the new default. Vanilla and the Legacy scheme stay as they are.
- KEY BINDINGS, the controls tables (README, GAME_MANUAL.md, test sheet) and the notice texts follow.

Decided by the user, 2026-12-29: the option sits in OPTIONS > GAMEPLAY. Caps Lock changes the current session only and never the saved option, so the next launch starts with the saved choice again.

Acceptance: a new profile runs with W alone and walks with Shift held; the option and Caps Lock work in first and third person, on land and in water, and the saved option is kept after a restart, whatever Caps Lock did before; every STICK
RUN setting measures the same as before; Vanilla unchanged.

Work log 2026-12-30: ALWAYS RUN in OPTIONS > GAMEPLAY, saved, ON for new and existing players (settings version 101). W alone moves 2940 units a second instead of 625, Shift walks, Caps Lock turns
it around until the game closes and never changes the saved option. The same in water, crouched and with the jetpack, first and third person. All 72 STICK RUN measurements are equal to alpha.3.
Holding Shift is now the slow way along a ledge too. Test and tour scripts turn the option off in their own profiles. [Note 720](../documentation/720-d09g-always-run.md).

### D10 — Third-person camera polish

**Done - user accepted 2026-09-29.** Distance
portion accepted 2026-09-28.
See [bounded implementation and evidence](documentation/33-controls-shortcuts.md).
**2026-09-29 options pass (accepted):** V recenter, H shoulder cycle
(off by default), Alt+wheel distance and shoulder side saved in the profile.
See [D10 camera polish](documentation/60-d10-camera-polish.md).

Tune follow distance, shoulder offset, recenter behavior and camera collision for Time to Kill's rooms and corridors. Offer practical options without changing the core game rules.

User-selected input: **Alt + wheel**, up closer/down farther, adjusts third-person
distance without changing FOV. Wheel alone cycles weapons; Ctrl belongs to held
crouch and right-click keeps precision aim. Clamp/smooth distance, preserve camera
collision, and keep preferred distance separate from temporary wall compression.
See [the control plan](documentation/32-eduke32-weapon-item-plan.md).

**Acceptance:** doors, corners, tight rooms and vertical traversal do not leave the camera inside geometry or hide necessary action; smoothing does not introduce excessive aiming delay. Record representative playtest locations.

### D10A — Rapid mouse turning and Shift-running investigation

**Done — bounded user acceptance (2026-09-27).** Player no longer encounters the
reported turning difficulty on the street/club route; aiming remains praised.
Sixty-four isolated sweeps never reproduced lost yaw; no speculative camera change
was shipped. Physical high-rate compositor edge cases remain uninstrumented but
are not current blockers. See [iteration 47](documentation/47-playtest-iteration.md).

**Needs playtest; 64 isolated street/club sweeps did not reproduce lost yaw.** See [current evidence](documentation/46-turning-audio-inventory-progress.md). Quick mouse sweeps felt unresponsive in the starting
street and especially running with Shift inside the strip club. Shift involvement
is unproven. Reproduce contrasting motion/state/location cases and trace input,
camera ownership/collision and timing before claiming a cause. Preserve accepted
aiming and Vanilla. **Acceptance:** documented failure/comparison and a bounded
verified repair where supported, with responsive turning and original camera
constraints intact. Full matrix: [current brief](documentation/45-playtest-turning-audio-follow-up.md).

### D10B - Tight-space third-person camera: translucent Duke and see-through doors

**2026-10-24 follow-up - Superseded by D10B1 (not accepted):** user requested later, gentler proximity
fade while retaining the accepted spatial effect. Tune only body coverage;
camera collision and shoulder behavior remain as accepted.

**Done - user accepted 2026-10-24.**
Accepted compression, shoulder centering/recovery, Duke-only proximity fade and
solid near scenery under the agreed policy below. Accepted build `4396ea72a48d95b6de13999501ff8b4f53f46515533b8aa7d7a6ca42d54429eb`.
Implementation, tests, framework patch and documentation included in authorized
closeout. See [note 221](documentation/221-d10b-tight-camera.md) for evidence and
scope limits. No further gameplay changes or next job started.

**Work log (2026-10-24, Needs playtest):** implemented collision compression,
shoulder centering, held/eased recovery and Duke-only proximity coverage on
OpenGL, with solid near scenery. Build, controls/input/aim/near-clipping and
replay codec tests pass. Private apartment routes pass at 60/120 FPS, including
view and shoulder switching, firing and save/load. Framework patch exported
and verified against the clean pinned dependency. See [note 221](documentation/221-d10b-tight-camera.md)
for captures, candidate hash and limits. User camera-feel and campaign playtest
remain; no commit, push or acceptance closeout.

**2026-10-24 - selected implementation:** collision-aware third-person compression,
shoulder centering in confined spaces, smooth return to the saved framing,
and a deliberate Duke proximity fade only when needed. Doors/walls remain
solid; no automatic perspective switch or aiming delay. User delegated design
and implementation. Candidate requires private route verification and user playtest.

The agreed acceptance supersedes the absolute head/body visibility requirement
below: preserve a clear view of the action, keeping Duke opaque where practical
and fading him smoothly only when proximity obstructs the view. Show before/after
sewer, door and tight-corner approaches, backing in/out, camera/aim regressions
and unchanged Vanilla.

**Correction (2026-09-30):** the missing head is not a camera effect. It was a
first-person hide flag stuck in the slot-12 savestate; see D11C. This job
keeps the close-camera transparency and see-through doors.

**User report (2026-09-30, D13 playtest):** in the narrow sewer at the slot-12
save, Duke is drawn semi-transparent with no head. Separately, the camera can
see through doors that vanish up close, like the apartment closet door did in
first person (D11B). Checked on a private copy of slot 12: identical at 1x and
4x, and also with the original camera, so it is the game's own close-camera
behavior. The camera is pinned right behind Duke, his head falls inside the
near cutoff, and the original close-camera transparency applies. Polygon
culling happens on original coordinates before the renderer scales, so
internal resolution cannot change which door polygons are drawn.

**Acceptance:** in tight spaces the Modernized third-person camera keeps
Duke's head and body visible (for example a raised or shoulder-offset
framing, or a smooth approach to first-person framing) with no pops. Doors
and walls near the camera stay solid or fade deliberately, never drop out.
Captures of the slot-12 sewer and a door approach, before and after.
Vanilla is unchanged.

### D10B1 - Roll back D10B behavior

**Done - accepted 2026-10-24.**
Implementation, tests and documentation included in authorized closeout.
Build/controls/clipping checks passed; broad campaign coverage is not claimed.

User compared slot 6 in both modes:
native box transparency preserves third-person combat visibility; D10B's
opaque boxes make the room less pleasant to play. User requested a separately
logged rollback job before implementation.

**Scope:** disable D10B by default using its existing complete behavior gate.
Retain explicit developer opt-in for comparison, not a saved player preference.
Restore native third-person Duke/scenery fading and camera obstruction response.
Preserve pre-D10B work and subsequent jobs. Retain inert shared renderer/replay
support rather than reversing unrelated framework changes.

**Acceptance:** ordinary launch follows the existing `DNTTK_TIGHT_CAMERA=0`
behavior without requiring that environment variable. Native fade state is not
cleared; D10B camera minimum/follow overrides are inactive. First-person and
Vanilla guards continue passing. Build and regression tests pass; user verifies
slot 6 and cramped routes. No commit/push or acceptance closeout without request.
The earlier unaccepted fade-curve experiment is superseded by this rollback.

### D10C - Duke 3D look keys

**Done (user-accepted 2026-10-20; [note 161](documentation/161-d10c-look-keys.md)).** Executable `ee9d3adee53e952bce7acb0c9bc36840cf44fe0aba37b3e11a56d96038efaa19` is the regression baseline. Follow-up D10D (arrow-key turning). Opened during D19G. As in Duke 3D:
**Page Up / Page Down** look up / down while held and recenter the camera
when released; **Home / End** lock the look up / down. New bindable actions
in KEY BINDINGS (CAMERA group) and `run.py --bind`; decide with the user
how they relate to RECENTER CAMERA (V) and mouse look.

**Acceptance:** the keys behave as described in third and first person,
show in KEY BINDINGS and persist; mouse look and V unchanged; Vanilla
unchanged.

**Work log (2026-10-20, Needs playtest; [note 161](documentation/161-d10c-look-keys.md)).**
Reference: the user's EDuke32 capture (Page Up / Down look while held and ease
back in about 0.3 s; Home / End tilt at about half speed and stay; a Page Up /
Down tap recenters). Four held host actions `look_up` PageUp, `look_down`
PageDown, `lock_look_up` Home, `lock_look_down` End (appended to the action
list; no pad bit, never commands; Look presses counted so a tap between
camera updates counts). The camera (`key_look` in `orbit_begin`) moves the
pitch at 150 / 80 degrees per second, eases Look back to the rest pitch (V's
angle and rate), keeps Lock; mouse look stays on top and stops the ease back.
Timed on the presenter clock, so the late camera tilts smoothly at high
refresh. KEY BINDINGS CAMERA rows LOOK UP, LOOK DOWN, LOCK LOOK UP, LOCK LOOK
DOWN; launcher schema 34 adds the keys to older profiles where free.
Executable `ee9d3adee53e952bce7acb0c9bc36840cf44fe0aba37b3e11a56d96038efaa19`. Lab (offscreen, level 1
slot 9, third and first person): hold, ease back, lock while walking, 0- and
2-frame taps, mouse after a lock, V all as described; screenshots confirm
up = sky, down = feet; KEY BINDINGS rows, swap and saved tokens checked.
Native, Python 155 OK. Not verified: feel on the real display. Open question:
center is the rest pitch (7.7 degrees down here, as V), not level.

### D10D - Keyboard turning (arrow keys)

**Done (user-accepted 2026-10-20; [note 162](documentation/162-d10d-keyboard-turning.md)).** Executable `02150d53b5bdaf636ce7fb5abfe8b311d7cb61f75e75e347bac2a2e511da2892` is the regression baseline. Opened 2026-10-20, user request after D10C. As in Duke 3D, the
Left / Right arrows turn Duke and the view left / right in Modernized (the
classic tank-control turn, added to modern controls; WASD still moves and
strafes, the mouse still looks). Turning eases in like Duke 3D keyboard
turning and is smooth at high refresh (late camera, as D10C's pitch). New
bindable actions (TURN LEFT / TURN RIGHT, CAMERA or MOVEMENT group, `--bind`).
Today the arrows are fixed keys that reach the original pad (the D-pad,
menus, D08Q6 jetpack flight movement); decide with the user where turning
replaces that and keep menus and the jetpack scheme working.

**Acceptance:** the arrows turn in third and first person, on foot and in
the other supported Modernized states, without changing movement or mouse
look; rebindable and saved; menus and jetpack flight still work; Vanilla
unchanged.

**Work log (2026-10-20, Needs playtest; [note 162](documentation/162-d10d-keyboard-turning.md)).**
User decision: the arrow keys simply turn left and right, globally,
without affecting the WASD keys; Duke 3D rates. Two held host actions
`turn_left` Left, `turn_right` Right (appended; no pad bit, never commands).
`key_turn` in `orbit_begin` turns the camera yaw on the presenter clock with
Duke 3D's `getinput` rates (5 build units per 30 Hz tic for 1/8 s, then 15,
doubled running: about 26, 79 and 158 degrees/s); `late_view` uses the same
model, so turning is smooth at high refresh. Mouse adds on top, a turn key
stops a V swing, pitch untouched; Duke follows the view as with the mouse.
Captured, Left / Right never reach the original D-pad (no tank-turn anims
fighting the camera) and jetpack flight no longer strafes on them (Up / Down
still fly forward / back); without the modern camera (tank fallback) the turn
keys feed the original D-pad turn. Menus unchanged. KEY BINDINGS CAMERA rows
TURN LEFT / TURN RIGHT; launcher schema 35 adds the keys where free.
Executable `02150d53b5bdaf636ce7fb5abfe8b311d7cb61f75e75e347bac2a2e511da2892`. Lab (offscreen, level 1 slot 9): walk and run rates,
turning while walking / strafing, with the mouse, with Page Up, after V, in
third and first person and in jetpack flight (no strafe drift); KEY BINDINGS
rows and a swap with QUICK KICK saved; the player's profile (a copy)
migrates to 35. Native, Python 157 OK. Not verified: feel on the real
display, scripted-camera fallback states in play.

### D10E - Optional held middle-mouse third-person free look

**Status: Done (user-accepted; closeout, commit and push authorized 2026-10-27). Dependencies: D04, D06, D07, D10 (accepted/Done).**
Candidate and bounded verification: [note 283](documentation/283-d10e-free-look.md).
Requested 2026-10-27. Inspired by @vakho10's
[GTA San Andreas-style camera suggestion, issue #1](https://github.com/MusicMonsterMod/duke-nukem-time-to-kill-recomp/issues/1).
Credit that input while keeping this narrower request distinct: hold middle
mouse to inspect Duke/environment in third person; orbit must not turn Duke
with the camera. Release must smoothly restore existing third-person control
without a camera snap or an unwanted sudden body turn. Preserve ordinary
unheld behavior, first person and Vanilla. This does not select the issue's
separate head tracking, right-click aim or replacement control scheme.

Initial source inspection: `recomp/src/ttk/pc_input.cpp` stores mouse buttons
and accumulated look deltas; `input_bindings.def` has no default middle-button
action (Mouse3 maps to SDL button 2). `modern_controls.cpp` owns orbit/recenter,
uses camera yaw for movement, and calls `face_view()` through multiple state
paths. `weapon_aim.cpp` reads the camera forward vector for shots. Simply
suppressing one facing call would leave movement/aim coupled to the inspection
camera. Investigate a separate inspection orbit and retained gameplay heading,
with one explicit entry/exit owner; this is a proposal, not implemented behavior.

When selected, inspect current code again and decide held movement and firing
policy together: retain pre-look movement/aim heading, cancel free look on fire,
or another coherent policy. Report the choice and any limitation; do not silently
fire behind Duke or make release rotate him. Check custom middle-button binding
conflicts, camera collision, shoulder/recenter, view switches, capture loss,
pause/load and special-action camera ownership.

Acceptance: optional hold-to-orbit works at idle and through walk/run/strafe;
no camera-induced body turn while held; smooth enter/release including large
orbits; movement, aim, firing and their combination remain coherent. Test
repeated presses, 60/120 presentation, first-person/unheld/Vanilla regression,
and explicitly document unsupported states or design decisions. The original intake was backlog-only; the selected candidate and current test
evidence are in note 283.

### D10F - Third-person camera near close surfaces (research report first)

**Status: Done (research report 2026-11-04, [note 379](documentation/379-d10f-close-surface-camera.md); user review and save states recorded, closed for this session; implementation is D10F1). Dependencies: D10, D10B1, D08J3.** The user reported the camera
getting caught behind objects, usually when up against close surfaces. Report
first: reproduce with the user's real input (player-like orbits against
pillars, crates, doorways, ladder walls) on private save copies, record where
the native solve and its 768 minimum leave the camera behind an occluder,
snap, or pop, and compare with the industry pattern above (sphere probe from
the pivot, instant pull-in, eased return, brief thin-occluder tolerance, no
auto-yaw, shoulder toward center when compressed). Propose a camera-only
change that keeps D10B1's native Duke and box fading (the user's rollback
reason) and keeps the saved distance and shoulder. Ask the user for save
states where it feels off. Vanilla and the Original camera unchanged; check
180 Hz.

**2026-11-04 research report (Needs review).** [Note 379](documentation/379-d10f-close-surface-camera.md).
Native solve (static read): four rays from the pivot to the corners of a
512 x 240 window at the anchor, snap to the closest hit, then the 768
minimum puts the anchor back at 768 along Duke's heading frame
(`player+0x7CC`), not the view; the lens sits 193 units behind the tested
window (`camera+0x42`/2). Reproduced on a private D10B apartment copy with
the user's saved distance 3456, mouse sweeps of about 9 degrees per step:
lens inside walls at 1312-2058 units (minimum not involved), the wardrobe
face filling the frame, pinned at 761-775 with the camera's room changing,
and a pop of about 1840 units through a doorway in one step (761 -> 2598,
rooms 83 -> 7). D10B's `DNTTK_TIGHT_CAMERA=1` still shows the lens-in-wall
frames and the doorway pop. Free look held: Duke out of the frame in all
five pinned steps (the push follows his back). 180 Hz identical. Proposal
D10F1 (camera position only, native fades kept): probe the real lens with
the original segment query (`0x8006D980`) and a small ring, an on-axis floor
in place of the push-out (about 450), instant in and eased out (about 0.1 s
hold, 0.35 s), shoulder toward center while compressed. Open: user save
states, the floor, the return speed, and whether a compressed camera may look
into the next room. Limits: one fixture; crates/actors, enemies, climbs and
other levels not probed. No code, build or executable change.

**2026-11-04 user review and closeout.** User saved UI 12 (closet: part of
the closet obscures the camera), UI 11 (crate room: very playable,
the native box fade starts when the camera gets too close) and UI 6
(monkey bars: the camera goes above the grill, where the player wants to
look down and see any enemies below). Direction: go
through several of them and tighten the camera so it adjusts better
against walls instead of clipping into them. Recorded in note 379; D10F Done; D10F1 added.

### D10F1 - Third-person camera: clear lens against walls and grills

**Status: Done (user-accepted 2026-11-04, [note 380](documentation/380-d10f1-clear-lens.md)). Dependencies: D10F.** Implement the D10F proposal
([note 379](documentation/379-d10f-close-surface-camera.md)): probe the real
lens with the original segment query and a small ring (world hits only; crates
and breakables keep the native fade the user likes), an on-axis floor in
place of the 768 push-out (start about 450), instant in and eased out (start
0.1 s hold, 0.35 s), shoulder toward center while compressed. Camera position
only: native fades, saved distance and shoulder, look input and aim
unchanged; Vanilla and the Original camera unchanged; developer A/B switch.
Test on private copies of the user's UI 12 (closet), UI 11 (crate room,
regression: must stay as playable) and UI 6 (monkey bars: camera stays below
the grill with the floor in view; coordinate with D08J3A) plus the D10F
apartment sweep at 60/120/180 (no lens-in-wall frames, no doorway pop, Duke
in frame with free look). Confirm the floor, the return speed and the
doorway rule with the user.

**2026-11-04 implementation (Needs playtest).** [Note 380](documentation/380-d10f1-clear-lens.md).
Modernized third-person orbit only: after the native solve, the follow easing
(`0x8002a038` from `0x8003ade4`) takes an anchor on the orbit's own axis whose
lens is clear. The original segment query traces the pivot to the lens and
three ring points (48 units); the nearest hit less 48 shortens the boom and
shoulder together; floor 450. Actors stop the lens unless the native fade
covers them from it and the lens is outside them (back query): crates pass,
the apartment wardrobe (type 194, whose inside drew black when passed) stops
it. Instant in; out after 0.1 s over about 0.35 s in host time. Native follow
lag kept and its lens re-probed. Monkey bars: the lens stays 96 below the
hanging grate (the query does not report grates). Native fades, saved
distance and shoulder, look input, aim and the 768 word unchanged; Vanilla and
the Original camera unchanged; `DNTTK_CLEAR_LENS=0` A/B. Evidence (private
copies): apartment sweep at 60/120/180 and free look with no black or wall
frames and Duke in frame; UI 12 at distance 3456 the wardrobe no longer fills
the frame; UI 6 the camera below the grill with the floor in view (very close
at a steep pitch, Duke not visible); UI 11 corridor clear but about 200 units
closer than native, so Duke's native fade starts sooner. Cost about 1.35 ms per
camera update orbiting beside the wardrobe (game still 30 updates/s).
`ttk-controls-test` (default, `DNTTK_CLEAR_LENS=0`, `DNTTK_TIGHT_CAMERA=1`),
`ttk-aim-test`, `ttk-near-test` PASS; no framework edits. Candidate executable
`ac4634201d59a1b6133043becb570c55aec461db5631df071c31a9667a5136d4`. Open for the user: the floor, return
speed, the doorway rule (a long boom can still ease into the next room), the
crate room in play and 180 Hz feel.

**2026-11-04 accepted and closed.** The user was satisfied with gameplay, performance and the camera angles. Done at the candidate
defaults (floor 450, hold 0.1 s, return 0.35 s, doorways allowed). The other
open questions (doorway rule, corridor fade, steep monkey-bar framing) were
not raised and stay with D08J3A/D10G if they come up. Runtime patch re-export
unchanged (no framework edits). No gameplay edits, builds or launches after
acceptance. Executable `ac4634201d59a1b6133043becb570c55aec461db5631df071c31a9667a5136d4`.

### D10F2 - Camera behind an object when opening a door (UI slot 11)

**Status: Done (2026-11-05, accepted and closed; [note 395](documentation/395-d10f2-use-action-camera.md); the third-person camera lease now covers door kicks, other use actions, the mirror and idle fidgets, so the orbit and clear lens no longer hand over to the native camera, which swung about 900 units out into the wall). Dependencies: D10F1.** User (2026-11-04): in the
saved UI slot 11, when Duke opens the door the camera goes behind
something and looks wrong. Reproduce on a private
copy of UI slot 11 (runtime 10): open the door and record the lens, the
D10F1 probe hits and actors (a door actor may be passed over by the
crate-fade rule, or the opening door may move into the probed ray between
updates). Fix in the D10F1 clear lens, game-wide, not for this door only.

### D10G - Aim and mouse feel in third person (research report first)

**Status: Done (research report 2026-11-04, [note 384](documentation/384-d10g-aim-mouse-feel.md); user closeout 2026-11-04: the user approved the recommendation; implementation is D10G1, then D10G2 and D10G3). Dependencies: D07, D10, D10E, D10F.** The user asked what tightening
aiming and third-person mouse movement
need. Report first: mouse sensitivity, smoothing and frame-rate
independence of the orbit at 60/120/180, whether the same mouse motion turns
the view by the same angle when the boom is compressed, crosshair against
muzzle agreement near walls (close retractions, muzzle cover), and whether a
light aim camera while firing (tighter shoulder, a little closer, same look
input) fits TTK. Coordinate with D10E free look (fire cancels it). No change
to Vanilla or the original aim option.

### D10G1 - Point-blank aim: fire along the view when the crosshair point is close

**Status: Done (2026-11-04, [note 385](documentation/385-d10g1-point-blank-aim.md); the user chose point blank 0.35 / 35 and accepted; default lift 0.35, cap 35 degrees). Dependencies: D10G.** Measured in
[note 384](documentation/384-d10g-aim-mouse-feel.md): against a wall with the
boom compressed, rounds and the drawn gun arm leave up to 71 degrees off the
view. Modernized, view aiming, third person: when the crosshair point is close
to the muzzle (proposed under about 512 units, or the round would leave more
than about 25 degrees off the view), aim along the view from the muzzle,
blended by distance so nothing visibly switches; the drawn gun arm follows the
same direction. Keep the body-to-muzzle cover guard and the 64-unit
retraction. Test: the D10G wall sweep (no round over about 25 degrees off the
view, every round meets the surface it is fired at), the open-room sweep
unchanged, `ttk-aim-test`, D08J6 climb fire. Vanilla, ORIGINAL aim and first
person unchanged.

### D10G2 - Blocked-shot crosshair hint

**Status: Canceled (2026-11-04; the user decided against it for this game). Dependencies: D10G1.** When something nearer than the
crosshair point blocks the muzzle-to-point line (one query, already used for
cover), show a small marker at the muzzle hit or dim the crosshair, as in
modern third-person shooters. Crosshair stays at screen center. Judged with
the user in play; off in Vanilla and with the crosshair off.

### D10G3 - Shot direction from the newest look

**Status: Done (2026-11-05, [note 386](documentation/386-d10g3-shot-view.md); user-accepted as an improvement). Dependencies: D10G1.** Shots read the previous game update's
camera, about 33 ms behind the per-redraw late view the player sees
([note 384](documentation/384-d10g-aim-mouse-feel.md)). Take the direction
from the late view when the round leaves. Native weapon timing (100-200 ms
press to shot) stays unchanged. Widened 2026-11-05 (latency investigation): also take
the eye from the camera on screen, not only the rotation (the shot eye runs
about 64 ms of Duke's sideways motion ahead, about 186 u at run). Test with
`recomp/analysis/d10g-latency/` (`rays.py` turn and strafe) at 60/120/180.

### D10G4 - Shoot what you see: crosshair tested against enemies where drawn

**Status: Done (2026-11-05, closed; [note 387](documentation/387-d10g4-shoot-what-you-see.md); user-accepted as it is, with further tightening wanted; further tightening is D10H). Dependencies: D10G3.** Proposed by the 2026-11-05 latency
investigation (local `recomp/analysis/d10g-latency/REPORT.md`, candidate 1).
At 120/180 Hz actors are drawn 90 ms in the past (`timeline_pair`) while
rounds are hit-tested against their current positions, so a running enemy
under the crosshair is missed behind (about 171 u at pig cop speed). Test the
D10G3 screen ray against actors where the shown present drew them (the replay
keeps eight snapshots); on an actor hit, aim the round at that actor's current
position after the existing muzzle and cover checks (lag compensation as
network shooters do it). Also fixes the knock-on where the D10G1 targetable
exemption and the D22D beam lock see a wall instead of the moving enemy.
Modernized view aiming only; Vanilla, `original` aiming, native projectile,
spread, damage and weapon timing unchanged; A/B switch like `shotview`. Needs
a moving-enemy test fixture (spawned pig cops stand idle until shot). The user
judges whether it feels fair at 180 Hz on the real display.

### D10H - Weapon responsiveness against Duke Nukem 3D (research report)

**Status: Canceled 2026-12-10 (taken off the board by the user after being shelved 2026-11-28; single weapons are tuned as noticed in their own jobs; the report and D10H1-D10H9 stand). Report 2026-11-05, [note 388](documentation/388-d10h-duke3d-weapon-feel.md)). Dependencies: D10G4.** The user
proposed chasing a pig cop with the pistol as the test (a whole trail of
bullets can miss it entirely) and set Duke 3D as the benchmark: each
analog weapon should respond with the same responsiveness.
From the local EDuke32 source: the pistol fires on the tic after the press
(33-67 ms), repeats at 6/s, is hitscan, and with autoaim on (the user's
`cl_autoaim "2"`) goes exactly at the nearest visible enemy within about 8.4
degrees; the world is drawn at most one tic behind. TTK: 91-228 ms press to
shot, world drawn 90 ms behind, Modernized auto aim off. Jobs D10H1-D10H6
follow, iterating with the D10H1 lab.

Work log:

- 2026-11-28 - reopened for discussion at the user's request. The report's six proposed jobs and
  the later D10H7-D10H9 are Done; remaining gaps against the Duke 3D analogs
  are being reviewed before any new work is scoped.
- 2026-11-28 - shelved. The user was unsure of the remaining gap (not
  mainly fire rate) and preferred small per-weapon tuning requests over
  time as they notice them. Kept open as the home for per-weapon tuning.
  Open items from the review, for when the user returns: Shotgun and RPG
  repeat faster than Duke 3D (1.22 vs 1.0, 2.23 vs 1.5 per second, left by
  D10H6); throwables and the Mighty Boot / quick kick never measured against
  the Duke 3D pipe bomb and knee; moving-target hits proven only for the
  pistol (D10H2), not the Shotgun or Gatling. Weapon transitions moved to
  the new job D63.

### D10H1 - Weapon feel lab: TTK against Duke 3D analogs

**Status: Done (2026-11-05, accepted and closed; [note 389](documentation/389-d10h1-weapon-feel-lab.md); the pistol chase tracker is not reliable yet and moves to D10H2). Dependencies: D10H; the user's
"enemyshoot" save (an EDuke32 save, `~/.config/eduke32/save0004.esv`, E3L1).** Offscreen, private copies: per analog weapon (note 388 table)
measure press to shot, repeat rate while held, press to the shot visible on
screen, and per-round hit or miss against moving enemies (add a diagnostic
log of rounds that damage an actor). Scenarios: "enemyshoot", a pig cop chase
with the pistol, the D10G4 slide fixture (`seen_slide.py`). Output: a TTK vs
Duke 3D table re-run after each later job. No gameplay change.

### D10H2 - Pistol chase: rounds that leave on target land

**Status: Done (2026-11-07, accepted and closed; user-accepted; [note 410](documentation/410-d10h2-pistol-chase.md); aim queries use the rounds' own actor test, round follow `roundfollow`). Dependencies: D10H1.** D10H1 measured it on the slide
fixture: about a third of the rounds that leave with the crosshair on a
moving pig cop miss (still targets 12 of 12). First reproduce that with an
enemy the game moves itself, because the fixture's host writes can land
between the query and the sweep. Using the lab's round hit log, find any
reason a round that leaves on the drawn enemy still misses (the game update
order, the muzzle start beside the screen ray, the running hit box) and fix
it game-wide. Test: the pistol chase; still targets, D10G1, D10G3, D10G4 and
`ttk-aim-test` unchanged.

### D10H3 - Duke 3D style auto aim for bullet weapons (option)

**Status: Done (2026-11-06, accepted and closed; user accepted; [note 403](documentation/403-d10h3-eduke32-auto-aim.md); AUTO AIM EDUKE32 / HITSCAN (default) / OFF / ORIGINAL in ADVANCED > COMBAT; never NPCs). Dependencies: D10H1.** User decision (2026-11-05): on by
default, with a toggle to turn it off; they play EDuke32 with autoaim on
hitscan weapons only ("Available settings are full, hitscan, and off ... If
set to hitscan, this automatic aiming will only apply to hitscan-based
weapons and not missile type projectiles", wiki.eduke32.com/wiki/Player_setup).
So: Modernized AUTO AIM defaults to the Duke 3D hitscan behavior, with an
OFF toggle (keep ORIGINAL available). The Duke 3D analog bullet weapons
(Desert Eagle / starting pistol, Combat Shotgun, Gatling) take the nearest
visible targetable enemy inside the aim cone, roughly on screen vertically,
and aim the round exactly at it after the muzzle and cover checks. RPG,
freezer, throws and the TTK-only weapons stay unassisted. Cone: the source
gives 48/2048 of a turn either side (about 8.4 each side, `AUTO_AIM_ANGLE 48`)
while the wiki says "approximately 9 degree wide". User (2026-11-05): follow
EDuke32's code: the default is the source's 48/2048 either side
(about 8.4 degrees each side, about 17 across); console tunable. Test: the lab's chase and "enemyshoot" hit
rates against off; Vanilla unchanged.

### D10H4 - Shot on press: ready stance, then earlier fire frame

**Status: Done (2026-11-05, accepted and closed; user-accepted; [note 390](documentation/390-d10h4-shot-on-press.md); WEAPON FEEL RETRO / MODERN). Dependencies: D10H1.** D10H1 found that TTK fires only if
fire is still held at the weapon's fire frame: presses under about 150 ms
fire nothing (rest and gun up), while every Duke 3D click fires. Latch the
press. User (2026-11-05): changing native
timing in Modernized is fine, with a toggle; TTK-only weapons
(crossbow, buffalo rifle, flamethrower) keep their timing (their feel
is already good). Keep the gun up while armed in play so
every first shot takes the gun-up path (about 100 ms instead of about 210
from rest), then investigate firing on an earlier animation frame towards the
Duke 3D analog (pistol 33-67 ms). Modernized only; ammo, damage, spread and
Vanilla unchanged. Test: the lab's press-to-shot table, first and third
person, climbs and swimming.

### D10H5 - Shorter world delay at high refresh

**Status: Done (2026-11-05, accepted and closed; the user chose adaptive after playing the whole of Time to Kill, challenge 1 and part of Duke Hill without an issue; [note 392](documentation/392-d10h5-adaptive-world-delay.md); adaptive delay about 63-72 ms at 180 Hz instead of 90, `DNTTK_WORLD_DELAY_MS` fixes it). Dependencies: D10H1.** Bring the 90 ms present timeline delay
(`DNTTK_WORLD_DELAY_MS`) towards Duke 3D's one tic, adaptive and about
55-65 ms first, so the world, muzzle flash and impacts show sooner. Judge at
180 Hz on the real display for judder (130 ms and faster phase correction
were rejected before). D10G3/D10G4 follow automatically.

### D10H6 - Repeat rate parity with Duke 3D analogs

**Status: Done (2026-11-05, accepted and closed; user accepted the fire rate in the water and on land; [note 391](documentation/391-d10h6-held-fire-clock.md); fire CPU 200 while held, not in water, steadies the rate at CPU SPEED 150; user after the D10H4 build: holding fire on the pistol felt inconsistent compared with EDuke32, and the user asked for this job next, towards 1:1 parity). Dependencies: D10H1, D10H4.** Where TTK repeats slower while
fire is held, match the Duke 3D analog (pistol 6/s, chaingun about 10/s,
shotgun 1/s, RPG 1.5/s), Modernized only, with a toggle (user, 2026-11-05).
TTK-only weapons (crossbow, buffalo rifle, flamethrower) unchanged (the user
finds their feel already good). Test: the lab's repeat table.

### D10H7 - Queue redraws at their exact lead

**Status: Done (2026-11-05, accepted and closed; user-accepted; [note 393](documentation/393-d10h7-submit-lead-margin.md): submits are never early, so the present term was tail margin; halved, about 3 ms less world delay at 180 Hz and 4 at 120, starved 0.044%; `DNTTK_WORLD_DELAY_MARGIN=1` is the D10H5 build). Dependencies: D10H5.** D10H5's adaptive world delay is
p99 pair age + lead + one present period; the period term (5.6 ms at 180 Hz,
8.3 at 120) covers redraws being submitted up to a present early, because
`timeline_provider` submits every deadline within the lead at each tick. If
each redraw is submitted at (or measured against) its exact t - lead, the
period term can go: about 3-6 ms less world delay. Measure the actual
submit-to-deadline spread first (`target - submit_ms`); `starved` and pace
repeats must stay at the D10H5 level (`world_delay.py`, 120 and 180 Hz,
levels 1 and 8). Modernized only; Vanilla unchanged. Not in scope (D10H5
note 392): a lower percentile, early partial frames, extrapolation.

### D10H8 - EDuke32-close world delay in first person

**Status: Done (user-accepted 2026-11-08, 16 ms chosen; scoped from D49D; user goal: EDuke32 feel (cleanroom); [note 419](documentation/419-d10h8-newest-world-draw.md)). Dependencies: D10H5, D10H7.**
At 120/180 Hz the view turns at once but the world (hits, smoke, bullet
holes, enemies, pickups, the beam) is drawn about 50-90 ms in the past,
because each present blends two finished game frames (`timeline_pair`; D10H5
note 392: the floor is one game interval plus composition plus lead). EDuke32
(research/eduke32: `drawframe_do` -> `P_GetInput` turns the view every
frame; `G_DrawRooms` blends the last two 30 Hz tics) draws its world 0-33 ms
behind, so a wall hit trails the crosshair by at most one tic of turning and
nothing needs moving. D49D showed that moving individual world objects to
hide the delay reads as sliding; this job attacks the delay itself. Measure
candidates with A/B switches, first person, 120 and 180 Hz, levels 1 and 8:
drawing from the newest finished frame (no blend; moving things step at the
game rate), a short extrapolation past it, and blends in between; record world
delay, `starved`, judder of enemies and Duke's motion, and how far wall hits
trail the crosshair on fast turns. Then decide with the user which D49/D49A
follow tricks are still needed. Modernized only; Vanilla, 60 Hz and gameplay
unchanged. Acceptance: user playtest against EDuke32 for turning and firing
feel.

**Work log (2026-11-08, Needs playtest).** Cause found: the redraw replayed
the older frame's display list, so anything new (hole, smoke, flash, HUD,
weapon frame) appeared a whole world delay (about 65-75 ms) after the game
made it, about 25 degrees of trail at a 360 deg/s turn. First person now
replays the newer frame's list with the same blended positions (as EDuke32
draws its newest sprites at interpolated positions), plus at most 8 ms of
extrapolation past the newest pose, limited per axis to the speed both of the
last two game steps agree on (stairs, stops and reversals hold, no overshoot);
the adaptive delay target is 8 ms lower. `frame_replay.cpp`
(`world_draw`, `lerp_x`, `submit_job`, `shown_poses`) and
`render_state_blend_newer` in `modern_controls.cpp`. Lab (`wd8.py`, private
apartment copies, first person, 180 Hz): new hits appear 28 ms after their
game frame instead of 71 (level 1: 26 vs 66; level 8: 17 vs 57), trail 10
degrees instead of 25 at 360 deg/s, world 6-9 ms fresher, no eye-path
deviation over 8 units, starved and pace unchanged. Rejected: step (no blend,
world jitter p95 28 ms) and 16 ms (no fresher hits in fast scenes, about 3
eye-step deviations per second on level 8). Third person, Vanilla, 60 Hz and
gameplay unchanged. `DNTTK_WORLD_DRAW=pair` / `DNTTK_WORLD_EXTRAP_MS=0|16`
compare (16 became the default after the user's A/B, below). `ttk-aim-test` and `ttk-input-test` pass. Executable
`2fdd2e6b8e4543890ab0154a717359528f2b05a7777ff31f78a7b49d1b2d172b`. Needs
the user's playtest against EDuke32: turning and firing (pistol, shotgun,
Gatling at a wall), strafing, stairs and enemies for smoothness; then decide
which D49/D49A follow tricks are still wanted.

**User playtest (2026-11-08): a clear improvement.** The user found
`DNTTK_WORLD_EXTRAP_MS=16` a little more in sync and saw no wobble at all,
and chose 16 as the default. Default now 16 ms: level 1 run-strafe
new hits 18.5 ms after their game frame (6.7 degrees at 360 deg/s), delay
47 ms, 0 starved. Executable
`289bc12019668f18782a8be599e9934e0baa4a4ef89ad4c40b06ab8599e666f9`.

**Accepted (2026-11-08).** User accepted. The energy
beam's D49/D49A follow (glow and sparks) stays as accepted; revisit only if
the user asks.

### D10I - Modern third-person camera

**Status: Done (user-accepted 2026-12-23;
[note 683](../documentation/683-d10i-third-person-camera.md), research in
[note 682](../documentation/682-d10i-third-person-camera-research.md)).
Dependencies: D10F1, D10G.** The user reported the crosshair over Duke's head,
turning that feels late, and Duke falling out of the picture.

User decision, 2026-12-23: centered, crosshair above Duke, stages 1 and 2
together; shoulder 0, raise 200, distance 3003, follow 116 ms, drop limit 4%.

- Stage 1 (built): a faster vertical follow in the air with a limit on how far he can drop.
- Stage 2 (built): the camera and Duke's body turn with the view, together.
- Framing (built): the crosshair raised above his head in the centered view.
- Not built: a menu row for the height, and first person's newer world draw in
  third person (stage 4, optional).
- To check: the clear lens may drop the third-person kick's camera punch.
- Acceptance: Duke stays in the picture in every harmless fall; no swing after a
  turn; the user accepts the framing; first person, ORIGINAL and Vanilla unchanged.

#### Work log

2026-12-23: built and measured offscreen; see note 683 for the design, numbers
and limits. Profile schema 93 sets the centered view and the ORIGINAL distance
once in existing Modernized profiles; later choices are kept.

2026-12-23: user accepted.

### D10I2 - Third-person view cycle

**Status: Done (user-accepted 2026-12-23). Dependencies: D10I.**
User decision, 2026-12-23: the above view is the Modernized default and the
camera key (H) cycles above, classic, left shoulder, right shoulder, above.

- Classic is centered at the original height, crosshair on Duke. It keeps D10I's
  turning and fall follow; only the framing is the original's.
- OPTIONS > GAMEPLAY > CAMERA (was SHOULDER) and `--shoulder` offer the same four.
- The saved name of the above view stays `center`, so no profile changes.
- Acceptance: the user cycles all four in play and the choice survives a restart.

#### Work log

2026-12-23: `pc_input.cpp` `camera_action`; the raise applies to the above view
only (`camera_raise_goal`). Tests: cycle order (`ttk-input-test`), no raise and no
side offset in classic (`ttk-controls-test`, five variants), saving
(`test_player_profiles.py`).

2026-12-23: user accepted.

### D10J - Third-person camera sees through walls

**Status: Done (user-accepted 2026-12-23, [note 685](../documentation/685-d10j-see-through-walls-research.md)). Dependencies: D10I, D10F1. Related: D10F2, D10B1, D11B, D17BU.**
User report, 2026-12-23: in UI slot 4 the panel below Duke, which opens onto a hidden
room once the switches are hit, turns see-through with no cause and shows the room.
Many other places let the player look through walls in third person, every few seconds in
play; first person hardly ever does. The job is game-wide; the saves are examples.

- Evidence: the user's UI slot 4, level index 8, copied to `research/savestates/d10j/`
  (local, hash-checked). Work on copies only. The other slots of that day are in
  `slots/` there (UI slots 1-3, level indexes 1, 5 and 0); the user says a couple of the
  saves show such spots, which ones is to be found out.
- First step is a report, no code: a new artifact with
  1. the cause in slot 4. To test, none established yet: the native fade of objects near
     the lens (`0x80034e18`), the lens inside or beyond the panel, near-plane clipping,
     and the room and portal choice from the lens position;
  2. why first person holds in the same spot, and which of its parts could serve
     third person (D11B clips near polygons there);
  3. a survey of the levels for other spots, by cause, with pictures and counts;
  4. how other games solved it, with sources: published talks, papers, engine
     documentation or released code, not recollection;
  5. fix options with their costs, and a recommendation for the user to choose from.
- Acceptance: slot 4's panel stays solid until its switches open it; the surveyed spots
  no longer show what is behind a wall in any third-person view; doors, grills and
  crates that should fade still do; first person and Vanilla unchanged.

#### Work log

2026-12-23: report only, no game code. Three causes: the original's fade of props nearer
than Duke hits panels that do not hide him (UI slot 4, proven by exempting the hatch);
the clear lens's 450 minimum beats the wall (UI slot 3, proven with 96); some closed
panels do not stop the lens. Offline survey: 9.5% of random standing spots have a
heading with the lens past a wall, 8.2% a needless fade. Three fixes proposed.

2026-12-23: the user chose all three; built. Only a prop between the lens and Duke fades,
the wall beats the old 450 minimum, closed solid panels stop the lens (judged from shape
and texture, no list), and Duke's weapon fades with him when the lens is very close.
Moving-camera samples past a wall: 1,712 of 2,274 before, 1 of 4,051 after (a sample that
mixed two updates; 0 of 603 on repeat). Both saves repaired; first person looks the same.
Tests pass. Remaining: the user's judgment of the feel.

2026-12-23: the user reported the wall still clipping in UI slot 5 when turning right at
varying speeds. Cause: pictures drawn between camera updates turn the boom to the newest
look without a wall check, and the earlier moving test read only the game's camera. Each
drawn lens is now held in front of walls and closed panels at its own angle. Drawn
pictures past a wall while turning: 752 of 3,863 before, 0 of 3,851 after; other views,
movement, pitch and 120 a second: 0 of 4,415. Furniture that only the game's own query
knows (the wardrobe) is not part of the between-update check.

2026-12-23: user accepted.

### D10K - Crosshair above the head on climbs

**Status: Done (user-accepted 2026-12-30; v0.1.0-alpha.4). Dependencies: D10I, D09E2.**

Report: with CAMERA: ABOVE the crosshair sat on Duke's head on poles and ladders.
Acceptance: above his head on every climb, as on the ground; other cameras, first person and Vanilla unchanged.

Work log, 2026-12-30: D10I's look-point raise was switched off for climbs. It is now 1.2 times the land raise on ladders, poles, chains,
climbing walls and ledge hangs (`camera_raise_goal()`). Under monkey bars it stops just under the grate and fades out over
15 degrees of looking down, where the camera needs that room. Measured while firing at level, highest joint below the
crosshair in 240-line pixels: ladder 38 and pole 39 (before 8 and 9), ground 37. Climbing wall, ledge hang and bars checked in pictures.
Known limit: looking down from a ladder under a low grate, the lens is shorter than before (272 against 528); Duke is
faded there in both. Chains share the pole's code and were not tried.
User accepted.

### D10H9 - Press to fire on the energy weapon and flamethrower

**Status: Done (user-accepted 2026-11-09; user chose proposals 1-3, the recommendation; [note 425](documentation/425-d10h9-stream-weapon-press.md); user report 2026-11-08, D49B playtest: a lag between the mouse click and the actual firing on the energy weapon and the flamethrower). Dependencies: D10H4.**
D10H4 latched the press and kept the gun up for the Duke 3D analogs, but
left TTK-only weapons, including the flamethrower, on their native timing
(user, 2026-11-05: their feel is already good). The
energy weapon's press to fire was not in its table. Measure press to the
first launch and to the first shot on screen (D10H1 lab, `ttk-launch`
types 14 flamethrower and 15 energy beam), from rest and gun up, 180 Hz,
first and third person, and compare with Duke 3D analogs (EDuke32
flamethrower/freezer stream and an instant-fire weapon). Find which part is
the weapon's raise or wind-up, the fire frame and the world draw, then
propose cuts to the user before changing native timing. Modernized only,
behind the D10H4 WEAPON FEEL switch where it changes timing; ammo, damage
and Vanilla unchanged. Acceptance: user playtest clicking and holding fire
with both weapons.

**Work log (2026-11-08, measured, proposals to the user).** No gameplay
change; diagnostic trace `DNTTK_FEEL_TRACE=1` (`ttk-feel-upd` per player
update). Lab `recomp/analysis/d10h9/` (private apartment card copies, 180 Hz,
RETRO). Press to the first round, first person: flamethrower 430-457 ms from
rest and 594-599 ms 0.3 s after a release; energy weapon 289-350 and 458-464
(third person similar). EDuke32 freezer 81, pistol 58; the D10H4 guns 50-82.
Both weapons fire from the ready pose 23 while fire is held (stream flag
`+0x224 0x400`). Before that, the raise 24 takes about 265 ms, after one
update to see the press and one more before the raise starts. The
flamethrower then ramps `+0x81c` to 100 over 3 updates (about 100 ms, nothing
drawn) before the first fireball. A release starts the lowering at once, and
a new press waits for the full lowering and raise. 60 ms and 150 ms clicks
fire nothing (0 of 12 each). The flamethrower stream drops the game to 50 ms
updates (about 20 fireballs/s). Proposals in note 425: (1) latch the press and
run the raise out on the next update, (2) stay ready about 1 s after a
release, (3) cut the flame ramp to 1 update, (4) optional fire CPU under the
flame (changes damage per second). Awaiting the user's choice.

**Work log (2026-11-09, Needs playtest).** The user chose the
recommendation (1-3). `weapon_feel.inc`, RETRO only. A press with the
Flamethrower or Energy Weapon drawn latches fire until the stream starts. The
raise (track 24 forward) runs out and carries into the ready pose 23, and a
lowering in progress runs out first. The original's ready timer `+0x23a` is
kept at 1 s while firing and after its own 333 ms write, so the gun stays up
after a release. The flame charge `+0x81c` is precharged to 68, so ignition
takes one update. Lab, first person, 180 Hz: Energy Weapon about 82 ms from
rest (was 289-350) and 48-50 within a second of a release (was about 460);
Flamethrower 83-130 (was 430-457) and 48-84 (was about 595). Third person is
similar. 60 ms clicks fire every time (were 0 of 12). Held streams, MODERN
(430-605 ms as before) and weapon switching are unchanged. `ttk-input-test`
and `ttk-aim-test` pass. Executable
`381b62070b0bc842475199f487339cafeb25d1cfbd3550bc130040f64355de28`. Needs the
user's playtest clicking and holding fire with both weapons.

**Accepted (2026-11-09).** User playtest; user accepted. The user's lighting observation from the same playtest (the upgraded
flamethrower glows blue, its light stays warm) is D41J.

### D10H10 - Buffalo Rifle fires late after the press

**Status: Needs playtest (v0.1.0-alpha.4; 2026-12-30). Dependencies: D10H4, D10H9.**

A tester on Windows 10 at 230 to 240 frames a second felt a clear delay between pressing fire and the Buffalo Rifle's shot in the second level, and asked whether the original has it. The user feels it
under Proton and does not remember it from the Linux build.

Read from the code, not measured: WEAPON FEEL RETRO brings the first shot forward for the Desert Eagle, Combat Shotgun, Gatling, Freezer and RPG (D10H4), and starts the Energy Weapon and
Flamethrower sooner (D10H9). The Buffalo Rifle and the Crossbow were left at the original's timing on purpose, because Duke 3D has no weapon like them. So part of the delay may simply be the original
raise and fire animation, which stands out now that the others answer at once ([note 390](../documentation/390-d10h4-shot-on-press.md)). Whether Windows adds to it is open.

- Measure press to shot and press to picture: from rest, gun up, running, first and third person; RETRO, MODERN and Vanilla (the original's timing answers the tester's question).
- The same script on the Linux build and on the Windows build under Proton, same settings and frame rate, with the Desert Eagle as the control: a delay that all weapons share there is not the rifle's.
- Then all weapons in one table, as in D10H1, with any that still feels late. A short check made while writing this job read no rifle shot from the shot counter `+0x3b2`; find the right signal first.
- Bring the rifle's first shot forward the way D10H4 does, keeping its cocking motion, repeat rate, damage and ammunition. Propose the same for the Crossbow.

Acceptance: a table of every weapon on Linux and on Windows or Proton; the rifle's first shot leaves about as fast after the press as the Combat Shotgun's, with its reload as accepted; short clicks fire;
Vanilla and MODERN unchanged; the user confirms the feel under Proton.

Work log 2026-12-30: with RETRO the rifle's first shot leaves 33 to 67 ms after the press, like the Combat Shotgun's; it was 350. The delay is the original's hidden raise animation: Vanilla takes about 370 ms.
Windows adds nothing (alpha.3 under Wine takes the same 11 updates). A one-frame click while Duke lowers the gun was lost 6 times out of 6 and is lost 0 times now. Rate of fire, cocking, damage and ammunition are the
same, and clicking is never faster than holding. The Crossbow has the same change. `+0x3b2` does count rifle shots; the text above is wrong there. Table of all weapons: [note 721](../documentation/721-d10h10-rifle-crossbow-press.md).
Open: the feel under Proton or Windows, and Duke's arms in third person.

### D27 — Caps Lock RUN MODE quotes and Shift-run clunk silence

**Done for Caps Lock quotes (user accepted). Shift-run clunk silence deferred
low-priority (2026-09-28).** Plant-aligned gait delay was rejected: longer Shift→run
lag and clunk still audible. Restored immediate frame-0 walk↔run restart (responsive
gait with known plant SFX clunk). Soft mid-stride phase reuse remains forbidden
(prior freeze). Future work: identify plant SFX path and suppress only on Shift
gait restart without delaying the switch — not blocking.

**Acceptance (quotes):** met. **Acceptance (silent Shift-run):** deferred.

### D27A - Modern Shift/run is silent

**Done - user-accepted (2026-10-08).** Modern Shift no longer clicks; the heartbeat is unchanged. See
[note 130](documentation/130-d27a-silent-shift.md). User request, 2026-10-08.
Follow-up to D27's deferred "silent Shift-run".

**Problem.** In Modern controls, pressing (and releasing) Shift to run plays a
sound. The user wants Shift silent: hold Shift -> run, release -> stop, with
no click, pulse, activation, looping or replacement sound caused by either
action.

**The sound is already identified (D08A10, do not rediscover):** see
[note 129](documentation/129-d08a10-steroids-heartbeat.md), "TTK sounds".
- Sound ID `0x0001` (bank 0; `id = bank << 12 | index`). SPU sample address
  `0x012F0`, pitch `0x228`-`0x22F`.
- What the game itself uses it for is not established; the D08A10 survey
  only showed that the player update plays it when `player+0x224` bit 1 (the
  walk/run state) flips. Do not assume any original link between this sound,
  steroids and running.
- Call path: the non-positional sound call `0x8006bbd8(1)` (not the
  positional `0x8006b73c`, so a log of that call alone misses it), from the
  player update at `0x800418cc`, `0x80041934`, `0x80041994` and `0x800419c8`.
  Find which of these the Modern Shift path reaches (by return address).
- Our own reuse: the D08A10 steroids heartbeat (`recomp/src/ttk/steroids_beat.inc`,
  `duke_sound(cpu, beat_sound(), false)`) calls `0x8006bbd8(0x0001)` itself on
  a private stack with return address `0x800000fc`, so it can be told apart
  from the player-update calls.
- Separate from the gait plant footsteps `0x2000` / `0x2001` (`0x80048378`,
  ra `0x80048380`), which are D27's old "clunk" topic and stay as they are.

**Scope.** Modernized only. Suppress `0x0001` only where the Modern Shift
walk/run toggle causes it; do not remove the sound resource or touch the
heartbeat. Find out whether Vanilla / original controls play the same click
on their own run toggle, and keep them unchanged.

**Acceptance.**
1. Shift in Modern makes Duke run normally.
2. Pressing Shift makes no sound.
3. Holding Shift makes no sound.
4. Releasing Shift makes no sound.
5. Repeated presses never trigger it.
6. Running behavior and speed unchanged.
7. The D08A10 heartbeat still plays `0x0001` correctly (same sample, pitch).
8. The heartbeat still plays for the whole steroids cycle.
9. Running while steroids are active does not disturb the heartbeat.
10. Original / Vanilla controls unchanged.
Evidence: SPU KEYON capture (sample `0x012F0`) around Shift press, hold and
release with and without steroids, as in D08A10.

### D28 — Scroll Lock holster and WEAPON LOWERED/RAISED quotes

**Done — explicit user acceptance (2026-09-28 morning).** Scroll Lock holster and
centered quotes confirmed in playtest.

**Acceptance:** default binding + quotes; custom rebinds; E auto-stow/ladders;
manual/game manual updated.

### D71 - Wall humping: fluid E along walls, Duke 3D style

**Status: Done (user-accepted 2026-12-09; option A; the grunt is 0x200c, the user's pick by ear). Dependencies: none known; related D36H5 (interaction arms), D08Z1 (wall bumps keep momentum).**

Wall humping, a staple of 1990s shooters (Doom, Duke 3D, Quake and their
peers): the player runs along a wall pressing use to find secrets. In Duke 3D
it is fluid: Duke keeps moving, and pressing use against plain wall plays a
short grunt and nothing else. Here use is E (modern controls), and two things
get in the way:

- Duke reaches out with his hands on every press, even against plain wall,
  and that slows him while he runs along it. Hands should show only when the
  press really interacts with something (our code triggers a door, switch,
  secret, pickup or device); otherwise Duke keeps moving at full speed.
- The plain-wall press should play Duke 3D's own sound for it, the grunt,
  which is already in our files (the grunt Duke made when he hit his head on
  a ceiling before the jump-bump momentum work).

Good test spot: DUKE HILL (level 1) room 22 at 24213 -629 -22909, facing 266
(landmark line `NAME 1 24213 -629 -22909 266`).

**Research first:** how Duke 3D handles use (EDuke32 source: the use trace,
what counts as a hit, the sound for a wall and its rate limit, holding use),
how Doom and Quake do it, and how Time to Kill's use and hand animations
decide when Duke reaches; then the options (when to show hands, how to keep
speed, the sound's trigger and repeat rate, holding E) in an artifact before
building. Modernized only; Vanilla unchanged.

#### Work log

**2026-12-09 - research (no code changed).** Private offscreen runs at the
test spot and in the hidden shelf corridor behind it; scripts
`recomp/analysis/d71/hump.py` and `sounds.py` (local). Options page: a private
artifact (D71 wall humping).

- Armed E (the usual case) stows the weapon on every press, plain wall or
  not: native Circle (upper 5, 6, 0), one unarmed Cross, then the redraw (6,
  5), about 1.2-1.4 s. In first person that is the gun down, empty hands, the
  gun back up: the reported hands. No native reach pose plays on plain wall.
- Intermittent stop: in 2 of 6 identical runs one E tap while running down the
  open corridor dropped Duke to idle 63 at once, W and Shift held, for about 40
  frames before the stow began (3544/3607 units against 6004-6007 and 6005
  without E). Not traced yet; it precedes the holster.
- Unarmed E reaches the game as Cross and changes nothing on plain wall (no
  speed loss: 1302 units strafing with E taps, 1271 without).
- The bookcase straight ahead at the test spot is a native use object (type
  615, class 2) and a secret door: E aligns Duke, plays the full-body pose 277
  for about 1 s and the shelf opens onto a hidden corridor. A real interaction.
- Diagonal moves along a wall slide on the ground (about 14 units per frame
  against 49 running straight); running head-on into a wall plays the native
  bump 94/95 with thud `0x2007`. Neither is caused by E.
- Duke 3D (EDuke32 `P_CheckSectors`): one action per press
  (`toggle_key_flag`), and with nothing found and a wall under 512 by
  hitscan, `DUKE_SEARCH` (or `DUKE_SEARCH2` 1 in 16); no speed, weapon or hand
  change. Doom: `sfx_noway` on a closed non-special line, edge-triggered.
  Quake: no use key.
- Grunt candidate `0x200b`: the voice-like sample the jump-wall bounce plays at
  random with thud `0x2008` (note 134). Level ambience drowned the lab
  recording; it needs an ear check (`sfx 0x200b`).

Options: A (recommended) asks the game's finder and E's traversal checks first;
nothing there means no stow, Duke keeps running, one grunt when a wall is
close; real uses unchanged; the stop traced and removed. B also keeps the gun
up through every real use (per-class audit, note 238). C only removes the stop
and adds the grunt. Possible follow-ups outside D71: fuller wall-slide speed,
the head-on bump.

**2026-12-09 - option A chosen.** For the ear check, the samples behind
`0x200b`, `0x2009`/`0x200a` (the ordinary-hit pain grunts), `0x2007`/`0x2008`
(the non-vocal thuds) and neighbors `0x2006`/`0x200c` were decoded straight from
SPU RAM at their key-on address and pitch (`recomp/analysis/d71/extract.py`,
local; needs `PSX_TRACE_HISTORY=1`) and put on the private options page.
`0x200b`: 0.35 s, a steady pitch near 183 Hz.

**2026-12-09 - option A built (Needs playtest).** The user picked `0x200c` by
ear. New `recomp/src/ttk/wall_press.inc` (after `sidearm_mantle.inc`), asked
from `pc_input.cpp` on every fresh E (keyboard, mouse, pad) on settled ground;
the stow waits one player update for the answer, as for D08J9/D08Z8:
- Something there (answer 3): the game's finder `0x80077f28` returns an object,
  an object of Duke's cell list (`player+0x220`) is within 740 ahead inside a
  256-unit lane, a ladder top or ladder leap is there, a door use started, or a
  ray along the heading (`0x800774cc`) hits low with the top clear (a ledge).
  E goes on exactly as before.
- Plain wall (2): the ray just above the highest grounded climb (0x4e0 over
  the feet, or just under a lower ceiling) hits within 740 (Duke 3D's 512
  scaled by eye height 608 to 880). Grunt `0x200c` at Duke (`duke_sound`), once
  per press, not within 400 ms of the last.
- Open floor (4): nothing within reach at any height; silent.
- Plain or open with a weapon out: no stow, no Cross, the D08Z8 sidearm
  question canceled before its loan. Unarmed, Cross reaches the game as before.
  While E stays held, quiet rechecks every 3 input frames hand E back to its
  normal path once something comes into reach (held-E mantles).
- `DNTTK_WALL_PRESS=0` turns it off (lab A/B); `DNTTK_WALL_PRESS_TRACE=1` logs
  answers. Counters in `ttk_input` controls, `mantle_fire.wall_press`.
  Vanilla never asks (`input_modernized`).

Correction to the research entry: the intermittent stop was not caused by E.
It is Duke running into a crate (type 272, flags 0x9042) in the shelf
corridor at x about -3533 when the run takes its lane; same timing without E,
3 of 4 runs stopped there in either build. Nothing was changed for it.

Lab (private offscreen runs, executable
`688fe3617493bc2f3c21d69d1444378f4b37a83165dce53e504e4faa9ebb4f94`):
- Shelf corridor, facing the side shelving: 3 of 3 E presses plain, 3 grunts,
  the gun stayed up (upper 5); holstered first: 3 plain, 3 grunts, the weapon
  stays holstered.
- Running down the corridor with an E tap: no stow in 8 of 8 presses (the
  feature off: the stow every time).
- Humping along the shelving (Shift+W+A, 6 E taps): no stow, grunts where the
  shelving was in front.
- The DUKE HILL secret bookcase (type 615): unchanged, use pose 277 and the
  shelf opens (stow and redraw as before).
- LEVEL 2 rock ledge (`goto 2 at 14912 3717 19000 180`): pistol tap at contact
  mantles armed 3 of 3 (2 of 3 with the feature off: timing); shotgun tap
  mantles after the stow; E pressed early and held, pistol and shotgun, mantles
  (134) as before. An early tap released before contact mantles in neither
  build.
- Plain brick wall at the alley ladder top (level 0): plain, grunts; the other
  facings open. A ladder climb could not be reached in the lab in either build
  (not verified; ladders count as objects in reach and the held-E recheck hands
  them back).
- `python3 -m unittest discover -s recomp/tests/local`: OK (2 skipped). The
  native `ttk-controls-test` target does not link on the clean tree either
  (5 undefined references: `input_cheat_warp`, `level_travel`,
  `input_interact_owns_cross`); not built by CI, not caused by D71.

Remaining: the user's playtest (feel along walls, the grunt's level, doors,
switches, ladders, pushables and held-E climbs in both views). Follow-ups to
consider outside D71: fuller wall-slide speed, the head-on wall bump.

**2026-12-09 - ladder report, fail-safe object scan, on/off sweep (paused).**
The user reported a ladder no longer grabbed with a run-up and E held. Cause:
the object scan used `object_box`, which rejects the zero-depth ladder panel
boxes, so the press read as a plain wall (the wall behind the ladder) and the
held-E rechecks kept that answer. The scan now walks Duke's cell list and every
room's complete list (`0x800da454`, 88-byte rooms, list at +0x48), reads every
collision box through `push_bounds` (ladder panels included), gives mounts
(type flags 0x700) 600 more reach, counts an object without a readable box by
its position, and treats an unreadable list as something there.
Lab sweep `recomp/analysis/d71/sweep.py` (local): two private games, feature
on and off, the same trials from a per-level savestate; ladders, poles, wall
panels and use-class objects from 500 and 1000 on both sides, room standing
points at four facings; moves run-up then E held, W+E tap, standing tap.
Levels 0 and 1: 458 valid armed trials; 4 coarse differences, each repeated 5
times in both builds and identical (grabs 5 of 5, including the run-up hold at
a pole); the rest was climb timing seen in both builds. Levels 2-13 are paused
to free the desktop (`resume.sh`).
Side finding: a lab game was left running for about 40 minutes when its
launcher was terminated during an overloaded start. `atlas.Game` now starts the
launcher in its own process group and `close()` ends the group (SIGTERM, then
SIGKILL); a normal close is unchanged (0.1 s). SDL's HIDAPI rumble thread was
only busy while that orphan was killed; quits and SIGTERM with one or four
games did not reproduce it.

**2026-12-09 - closed out.** User accepted. Done. The ladder grab with a
run-up and E held works again with the fail-safe scan. The on/off sweep of
levels 2-13 was not run (paused to free the desktop); levels 0 and 1 and the
feature-by-feature review of every ground E path back the result.

### D71A - Wall humping grunt louder, EDuke32 level

**Status: Done (user-accepted 2026-12-12).** Dependencies: D71.

The user reported that the grunt D71 plays when E meets a plain wall
(`0x200c`) is very quiet, so it barely sounds as if it comes from Duke.

Scope: measure the grunt's level as played now (the call D71 makes, its
table volume and the SOUND EFFECTS slider) against EDuke32's grunt on a wall
press at default volumes (the D19AJ side-by-side lab), and raise ours to
about the same, without touching the other uses of `0x200c` or the bank
entry the original plays elsewhere. Modernized only; Vanilla unchanged.
Acceptance: user playtest by ear.

#### Work log

**2026-12-12 - built (Needs playtest).** Measured first (private offscreen
runs, lab `recomp/analysis/d71a`, local): the grunt's voice gets the same SPU
volume as the pistol's main voice (`0x12BF`), table volume 8000, but its
sample is 9.7 dB (A-weighted) under the pistol's; EDuke32's `DUKE_SEARCH`
(PAIN87.VOC) is 3.8 dB under PISTOL.VOC. The listener is Duke's head, not
the camera. At the DUKE HILL test spot the ambience sits only about 3 dB under
the grunt. The wall press now plays the grunt at twice its table volume (8000
to 16000, +6 dB), scaling only that call's sound object as D12C does for the
kick thud; the table entry and the other uses of `0x200c` are unchanged.
Real E presses at the shelf corridor's side shelving: 4 of 4 grunts, voice
`0x12BF` to `0x257F`. `DNTTK_WALL_GRUNT_GAIN=1..4` is a lab A/B.
[Note 643](../documentation/643-d71a-wall-grunt-level.md).
Not changed: the original pans Duke's own sounds by a small offset (the grunt
and pistol alike, 5-10 dB to one side); a centered grunt would be a separate
change if this level still does not sound like Duke.

**2026-12-12 - closed out.** User accepted. Done. Filed
[D71B](#d71b---wall-humping-smooth-slide-along-walls-eduke32-feel) for the
stutter moving along walls.

### D71B - Wall humping: smooth slide along walls, EDuke32 feel

**Status: Done (user-accepted 2026-12-12; [note 644](../documentation/644-d71b-wall-slide.md)).** Dependencies: D71.
Related: D08Z1 (the airborne wall slide), D08K2/D08K7 (the original move
probe), D08Z6.

The user reported that moving along a wall while wall humping often turns
into a stuttering feel, not the smooth glide along walls of EDuke32. Duke
should slide along a wall he runs or strafes into, at the share of his speed
that runs along it (Duke 3D's clipmove: about 94% at 20 degrees, 71% at 45),
without dropped updates or stops, in both views, walking and running.
Modernized only; Vanilla unchanged.

Scope: find who turns the refused step into the partial slide seen now and why
it loses speed (the modern gait length in `modern_controls.cpp`, which
averages the handler's velocity, or the original's collision after
`0x8007926c`, `0x800788e0`); remove the once-per-loop refused full step; find
why the W+A side stops dead (the refusal code there) and keep Duke going;
then a slide along the wall at the tangent share of the requested speed,
through the original's own queries (no new collision, no off-grid moves).
Keep the D71 E checks, mantles, ledges, pushables, crates, doors and the
head-on bump. Acceptance: per-update traces along walls at several angles
before and after, and the user's playtest.

#### Work log

**2026-12-12 - research (no code changed).** Private offscreen runs, lab
`recomp/analysis/d71b/slide.py` (local): DUKE HILL shelf corridor (the D71
spot, bookcase opened), heading 266 along the corridor, per-frame position,
heading, velocity `player+0xfc/+0x100` and animation.

- Open running, along the corridor: about 95 units per update, run loop 76/78.
- Running 20 degrees into the wall: the into-wall part of the velocity is
  zeroed (`(-91,26)` becomes `(-45,0)`), and the along-wall part keeps only
  about half (45-60 per update); once per run loop the full diagonal comes
  back (`(-85,24)`, `(-73,21)`), is refused, and Duke does not move for that
  update. Near-zero steps (`-5`, `-9`) at each 76/78 loop boundary.
- Running 45 degrees into it: about 27% of the open speed.
- W+D strafe-run into the side shelving: heading unchanged (independent
  movement), the diagonal `(-82,71)` becomes about `(-25,0)`: about 30%.
- W+A strafe-run into the other side: three updates diagonal, then velocity
  0 and idle 63 for the whole 2.5 s hold (keys held, no movement).
- In D71's earlier runs at the test spot, walking diagonally into the wall
  stopped Duke at once (`hump-l`, idle 63, no movement).
- Duke 3D reference: clipmove slides the remaining move along the wall it
  hits (the tangent share), so speed falls only with the angle and never to a
  stop while a tangent remains.
- The modern walk/run hook (`0x80053404`/`0x80053500`, `modern_controls.cpp`)
  sets the velocity to `gait_length` along the input direction, and
  `gait_length` is averaged with the velocity the handler read on the next
  update; the original then judges the whole step (`0x8007926c` allows or
  refuses it and writes no position). Which part zeroes the axis and shrinks
  the rest is not traced yet.

**2026-12-12 - built (Needs playtest).** [Note 644](../documentation/644-d71b-wall-slide.md).
Traced (CODE): on a wall the move probe `0x8007926c` leaves the slide
direction in `+0x1b4/+0x1bc` and the angle to the wall's normal in `+0x1c0`.
The walk handler never slides (a wall is the obstacle action, then idle 63);
the run handler slides only between 45 and 90 degrees off head-on, at
speed x (4 x angle - 1024) / 4096 (25% at 45 degrees into the wall, 53% at
20, 75% at most), and a refused second probe along the slide is idle 63 (the
dead stops). The averaging of `gait_length` was not the cause.
New `recomp/src/ttk/wall_slide.inc`: once per update, before the handler,
the ground dispatcher asks the same probe as the handler (heading kept, the
probe steered to the request by the `0x800780b4` hook; turning the heading
for the call gave different answers, measured). On a plain wall (answer 3,
or 1: under 880 of headroom) with no object in contact, not a climbable ledge
while E is held, more than 22.5 degrees off head-on, and with the slide
direction itself clear, the walk/run hook writes the request's share along
the wall (`v . t`, Duke 3D's clipmove) and the handler's own probe looks
along the wall; the original still judges that step (floors, steps, drops,
objects, the position add). Where the original gives no direction
(headroom, or no floor under the probe point and its normal ray missed) the
two axis parts of the request are tried, the larger first. The idle start
probe takes the same direction. `DNTTK_WALL_SLIDE=0` turns it off,
`DNTTK_WALL_SLIDE_CONE`, `DNTTK_WALL_SLIDE_TRACE`; counters in
`ttk_input` controls, `wall_slide`.
Lab (private offscreen runs, `recomp/analysis/d71b/slide.py`, DUKE HILL
shelf corridor, units per moving update, before/after): run 20 degrees into
the wall 63/94, 45 degrees 31/73, 60 degrees a stop/54; W+D strafe-run 31/72;
W+D walk a stop/17 the whole hold; walk 45 degrees a stop/17; W+A
strafe-run slides to the crate and stops there (an object, kept); straight
runs unchanged (97). LEVEL 2 start (shallow water, rock overhang,
`recomp/analysis/d71/hump.py` mantle cases): W+A walk and run slide under the
overhang to the ledge face (1317 and 1371 units; a stop after 328 and 365
before); E tapped, held and pressed early still mantle (134), identical with
the slide off.
Not verified: other levels, ladders and poles beside walls, pushables in a
slide's path, third person and real-display feel. Remaining: the user's
playtest (walking, running and strafing along walls in both views).

**2026-12-12 - closed out.** User accepted. Done.
