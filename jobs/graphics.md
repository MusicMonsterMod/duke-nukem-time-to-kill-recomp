# Time to Kill jobs - Graphics

Job descriptions and work logs for D13, D15, D16, D17, D40, D46, D52 and D53.
Status and dependencies are on [the job board](../MODERNIZATION_JOBS.md); the
dated session log is in the `log-YYYY-MM.md` files beside this one. Moved
verbatim from the board on 2026-11-10 (D58), one section per job in ID order.

## Background

### Focused D17 follow-ups: shared constraints

Current statuses are in the board above; accepted fixes remain regression
baselines for unfinished follow-ups. Primary quality/regression target is
**120 FPS**; also compare 180 FPS. 240 FPS+ is
robustness/compatibility, Unlimited stress/debug. No 120 FPS technical ceiling.
Preserve accepted mouse feel, FMVs/audio, idle stability, gameplay speed, FPS
reporting, culling improvements, PS1 character and optional Vanilla. Profile
before changing architecture. Do not trade away 120 FPS quality to perfect an
extreme rate. Fix a demonstrated systemic defect at its appropriate level.

Current reproduction copies: local `cards-user8`, UI slot N = file N-1.
Never write to original player saves/cards. Save numbers are not permanent
identifiers: preserve the dated snapshot/manifest and location in each report.
Older generations are explicitly named below. Evidence and baseline identity:
[86](documentation/86-d17-acceptance-and-regression-baseline.md).

## Jobs

### D13 — Higher internal resolution and display scaling

Explicit user priority: selectable high-resolution settings. Inspect and reuse applicable renderer capabilities, then expose tested internal-resolution choices, fullscreen/window modes and output scaling. Distinguish rendering more scene detail from enlarging a low-resolution image. Preserve original-resolution presentation.

**Acceptance:** comparison captures demonstrate the effect, settings survive restart, UI/FMV sizing remains correct and tested performance is recorded. Verify the active build actually supports each offered option.

**Done (2026-09-30, user-accepted).** Per-profile internal scale 1-4x (OpenGL; the
software renderer stays 1x), windowed/borderless/exclusive display, window
width and linear/nearest output filter, via `run.py --settings` choice R or
flags. Vanilla defaults to 1x, Modernized to 4x (user choice). Alt+Enter and
exclusive fullscreen were fixed after the first playtest. Evidence and limits:
[D13 note](documentation/67-d13-resolution-display.md).

### D15 — Optional geometry and texture precision

**Accepted (user playtest, 2026-10-04).** Geometry stability, slot 4 floor seams,
slot 1 idle polish, slot 5 black/missing left surfaces, slot 6 closet/furniture
and the previous slot 8 opacity case are accepted. [Implementation, regression
causes, tests and limits](documentation/96-d15-accepted-precision.md). The newly
replaced slot 8 subway bands are D17P and do not block D15.

Investigate renderer support for reducing vertex jitter and perspective distortion, preserving authentic behavior as an option. Compare effects on animated geometry, effects and seams before enabling enhancements by default.

**Acceptance:** captures show actual improvements and any remaining artifacts; toggles restore original presentation; collision, visibility and game timing remain unaffected. Unsupported renderer features are documented rather than simulated by ineffective settings.

### D16 - Texture manipulation and replacement foundation

**Status: Done (bounded foundation accepted 2026-10-27). Dependency: D13 (Done).**
Real 40x40/160x160 Photon-to-game panel replacement is implemented. Exact source
and palette gating, original fallback and private 60/120 save/load checks pass.
[Note 278](documentation/278-d16-texture-foundation.md) records the artifact,
source provenance, tests and explicit limits. The user accepted the visible club
example and explicitly deferred broader scripting/modding/texture authoring.
Commit and push authorized. This acceptance does not claim whole-game coverage.

Establish control over the game's texture path so original textures can be
identified, inspected, manipulated and replaced deliberately. HD textures and
user-created replacements are possible future uses; this job builds the technical
foundation and proves it with a controlled small-scale example. It does not build
a modding pipeline or produce a full texture pack.

**Scope:**

1. Map the texture lifecycle from disc/source assets through decoding, palettes,
   uploads, VRAM/texture-page reuse and renderer sampling. Identify where a
   replacement can be applied safely. Catalog world, actor/weapon, sprite/UI
   and dynamic texture paths, with explicit coverage and unsupported cases;
   one successful world texture must not imply universal support.
2. Establish reliable texture identity and inspection/export for a small sample.
   Account for level/overlay changes, shared pages, subregions and palette variants;
   a transient VRAM address alone must not accidentally replace unrelated art.
3. Implement a bounded replacement path supporting deliberate texture edits and
   a higher-resolution sample while preserving intended UV mapping and native
   behavior. Determine the required handling of palettes, animation, transparency,
   semi-transparency, wrapping and texture updates from evidence. Keep original
   disc assets intact and provide a deterministic original-texture fallback.
4. Use Photon for the controlled authoring example: retain an editable source,
   export the runtime image, load it in game and revise it through the same path.
   Keep the runtime image interface independent of Photon. Read the accepted art
   guide before material/art work and validate appearance in game.
5. Document the integration points, supported image inputs, identity rules,
   limitations and reproducible local workflow so later texture work can build on
   this foundation without repeating the investigation. Texture filtering,
   internal render resolution and replacement resolution remain separate concerns.

**Acceptance:**

- A small, named sample completes the inspect/export -> Photon edit -> runtime
  replacement -> in-game verification loop, including a higher-resolution variant.
  Choose sample assets after researching the real texture paths.
- Evidence shows only the intended textures change, with exact source/palette
  gating, original fallback and save/load restoration checks. Per the user
  acceptance on 2026-10-27, natural transitions and broader animated/cutout
  specimens are deferred coverage for future expansion, not blockers to this
  bounded foundation. Record those untested paths explicitly.
- Disabling replacements, or encountering missing/invalid replacement data, restores
  original textures predictably. Vanilla retains original behavior. Verify relevant
  renderer paths and bounded memory/performance cost, with limitations stated.
- The result establishes reusable texture handling rather than a hard-coded visual
  swap for one scene. Document what is needed to extend coverage to other classes.
- Record sample provenance. Extracted retail textures and derived local authoring
  references remain local under repository asset rules.

**Outside this job:** user-facing mod tools, pack manifests/installers, mod discovery,
priority/conflict systems, distribution, a full HD pack, model replacement and
reviving canceled D16A HRP work. Further asset production and modding infrastructure
require separately selected work. Filtering options can be evaluated during the
investigation, but are not the purpose or proof of this foundation.

### D16A — HRP assets and first-person weapon research (later)

**Canceled (2026-09-30, user decision).** The first-person weapons and other
presentation work built from the original TTK meshes and assets is the chosen
direction; HRP import or adaptation is unnecessary. The only follow-up kept is
replacing the Duke3D-sourced switcher icons with original TTK art, tracked as
**D08A3**. The text below is kept for history.

Investigate the [Duke Nukem 3D High Resolution Pack](https://hrp.duke4.net/)
as a future source/reference for weapons, interface, HUD/overlays and optional
3D model replacement. Prioritize first-person weapon presentation for D12.
This is later research, not authorization to import assets during controls work.
Inventory candidate weapon models, skins, animations and definitions; map them to
Time to Kill weapons and identify mismatches, missing states and conversion work.
Assess renderer integration, muzzle alignment, clipping, widescreen placement,
performance and disc-asset fallback. Review per-asset provenance, attribution and
applicable art terms before proposing redistribution or adaptation.

**Acceptance:** a sourced compatibility/rights matrix and a bounded prototype
proposal distinguish reusable assets, visual references and new work. Record
unresolved permission and technical questions; no assumption that an EDuke32 pack
loads directly into this recomp. Do not import or adapt HRP scuba gear as a TTK
item (D08N canceled). Implementation requires a later selected job.
Keep additional user-supplied research topics as separate scoped backlog entries.
See [external research register](documentation/23-external-research.md).

### D17 — Presentation smoothness without faster simulation

**Done (user-accepted 2026-10-02):** on the 180 Hz monitor at Match Display
the user saw about 180 FPS with very good stability, correct FMVs and an
accurate fps readout, and accepted the job. Remaining refinements are separate
jobs: geometry/texture instability (D17A) and mouse responsiveness and input
latency (D17B; the acceptance's input-latency measurement moves there).

**Needs playtest (2026-10-02, second pass):** frame-rate option with Match
Display, even display-rate presents and in-between frames redrawn by TTK's own
renderer in worker processes (camera, Duke and object-loop transforms
interpolated; guest timing untouched). After the first playtest: emulation-thread
costs cut (forensic rings off in player sessions, GL binding cache, cheaper
presentation tick and SPU query), one in-between per display refresh (120 Hz: 3
per game frame) reaching nearly every present in all ten test slots, doorway
rooms from the game's own portal walk, FMV and quick-kick fixes. Design,
evidence and limits: [D17 notes](documentation/80-d17-high-refresh-audit.md)
(section 13 for the second pass, section 14 for the third: no repeated images,
copy-on-write redraw saves, exact rotation blends, near-clip seams, fps readout).

**Scope expanded 2026-09-30 (user brief):** arbitrary / high refresh rate
rendering. Full brief: [D17 high refresh brief](documentation/68-d17-high-refresh-brief.md).
Render frequency must be separated from gameplay timing: rendering at 180 FPS
must not run game logic 3x faster, and 30 FPS must not slow it down. Frame-rate
option: **Match Display** (preferred default; the refresh rate of the display
actually presenting the window, handling moves between monitors, never a
hardcoded 180 Hz), **30 / 60 / 120 / 144 / 165 / 180 / 240 FPS**, and
**Unlimited**. Use interpolation (player/camera, actors, projectiles, moving
sectors) where the data permits and it cannot change gameplay; mouse look must
not feel quantized to a lower rate; frame delivery must be evenly paced, not just
a good average. Audit every system listed in the brief rather than assuming
frame independence. Current 60 FPS is the known-good baseline and must not be
destabilized; 30 FPS stays as a compatibility and regression mode.

**First step when selected:** audit and a short technical plan (what sets
simulation frequency, render frequency, remaining frame-dependent systems,
current display refresh detection, where interpolation or delta-time
conversion is needed, and a safe staged path) before any timing-model change.
Until D19 menus exist, the option follows the D13 pattern (profile setting,
launcher/runtime flag). Vanilla keeps its original timing.

**Acceptance (expanded):** a repeatable numeric comparison at 30 / 60 / 120 /
180 / 240 FPS (known-distance walk/run, jump, fall, jetpack, camera rotation,
auto and semi-auto fire, projectile travel, enemy movement, doors/lifts, animations,
timers/scripts) shows equivalent gameplay; measured frame times match the target
cadence; 60 FPS behavior is unchanged; plus the original criteria below.

Measure unique rendered frames, guest timing, host presentation and input latency independently. Investigate interpolation only where the game's data permits it; reset interpolation across teleports, room loads and camera cuts.

**Acceptance:** measured pacing improves without speeding up movement, scripts, audio or cutscenes; discontinuities do not smear or blend incorrectly. Report achieved unique-frame cadence honestly: a 60 Hz guest clock is not proof of 60 unique game images per second.

### D17A - High-refresh texture/geometry instability: popping, flicker, black areas

**Accepted by the user, 2026-10-03**, after natural first-level play at 120 and
180 FPS. Broad systemic work is closed. Remaining focused issues are tracked
in D17D-J and D18C; they do not reopen this parent. The following original
brief and criteria are historical. See [acceptance and baseline](documentation/86-d17-acceptance-and-regression-baseline.md).

User report (2026-10-02, third playthrough at 180 Hz, after D17 was accepted):
parts of the scene vanish for a moment and show black underneath. Places:
the apartment right after using the light switch (looking right and walking
toward where the bed moves from, black patches on the wall to the left); the
wardrobe still flickers; on the highest alley platform looking
toward the burnt-out car, strong flicker of the brick wall and the platform for
a couple of seconds before it settles; occasional popping on the street
pavement; the subway, where vanished parts show as black areas or squares near
the edges of the image; the strip club stairs to the balcony, and bar stools
that disappear and return. Also a slight overall texture vibration or
shimmer. The user notes it often appears around polygon edges and vertices
(descriptive, not a diagnosis).

Known from D17 (documentation/80 sections 13-14), to verify rather than assume:
- Redraws match the real image exactly at alpha 0, and the D17 tools
  (`popsweep.py`, `seqcheck.sh`, `shift2.py`, scripted input) find mostly
  hairline seams and texel sparkle, not whole surfaces vanishing. The reported
  black areas have not been reproduced yet: reproduce first, at the reported
  places, at 60 Hz as well as above (is it high-refresh specific?).
- Native-pixel vertex snapping and affine textures are more visible with six
  distinct images per game frame; geometry/texture correction (D15) cannot
  resolve TTK's CPU-built packets as implemented.
- Near clip (D11B) takes over polygons beside the eye; its pieces meet the
  original polygons at seams, and its packet budget can refuse polygons.
- Black areas near the image edges may be widescreen margins (D14) where the
  game culls to its 4:3 view, or the in-between camera seeing past the real
  camera's cull; the strong flicker that settles after a couple of seconds may
  be a streaming or culling transition.

**Acceptance:** each reported place reproduced (or shown not to reproduce) with
a recorded test; causes identified and fixed or explained with evidence;
no surfaces vanish to black at 60 Hz or above in those places; any remaining
PS1-inherent artifact is documented, with an option (D15) where one is
feasible. Vanilla unchanged.

### D17B - Mouse responsiveness and input latency at high refresh rates

**Accepted by the user, 2026-10-03**, after natural first-level play at 120 and
180 FPS. Broad systemic work is closed. Remaining focused issues are tracked
in D17D-J and D18C; they do not reopen this parent. The following original
brief and criteria are historical. See [acceptance and baseline](documentation/86-d17-acceptance-and-regression-baseline.md).

User report (2026-10-02): frame rate is very stable, but turning with the mouse
(entering the strip club and turning to shoot, and later just walking and
turning) feels slightly delayed or floaty. Mouse input must feel immediate:
no perceptible latency or smoothing between the mouse and the camera.

To measure, not assume: mouse event to camera change to photons, at 60 Hz
(D17 off) and at 120/180 Hz, in first and third person. Candidates:
- The camera turns once per game update (30 per second); in-between images
  interpolate between two game frames, so the newest mouse motion reaches the
  screen only with the next game frame and arrives smoothed.
- Replay presentation draws in-betweens ahead into a cache; a prepared image
  can be up to one present old when shown.
- Swap interval, driver frame queueing and exclusive fullscreen behavior.
- Input sampling once per field and any smoothing in the modern controls.
The runtime has a latency ring (`latency_ring_mark`) and the plugin a present
trace; extend them to a mouse-to-present measurement. A likely direction, if
the camera update is the cause: apply the newest mouse yaw and pitch to every
presented image (late camera update at present time) while gameplay keeps its
original 30 Hz aim.

**Acceptance:** measured mouse-to-present latency at high refresh is no worse
than at 60 Hz and as low as the pipeline allows; the user confirms aiming feels
immediate in first and third person; gameplay timing unchanged.

### D17C - View bob: disable experiment, then a stable modern camera

**Done (user-accepted 2026-10-03).** The user confirms the camera is much more stable and is happy with the current look. This closes the remaining camera-look playtest; the implemented camera and bob options are unchanged.

User request (2026-10-02): TTK's walking view bob looks wrong in the recomp,
especially at high refresh: rather than Duke's head moving, the floor and walls
seem to breathe, swell and melt (with the PS1 geometry wobble). First step: a
clean test with no view bob at all, to judge whether the world feels more
stable, whether the breathing goes away, whether it interacts with the D17A
instability, and whether any rendering work is tied to the bob. Longer term the
recomp should present a stable modern 3D view where appropriate.

**Acceptance (experiment):** a switch that removes the first-person view bob
entirely, verified by measurement; the user playtests it and decides the next
step (keep off, make it an option, or redesign).

### D17D - Club-exit furniture: lower wooden board popping

**Accepted (2026-10-03).** User confirms the UI 9 prop is fixed, along with
the UI 11 closet and the closet inside the strip club. This accepts the
source-plane depth correction and bounded static-prop contact tolerance.
The related closet report D17F is also closed on this explicit playtest.
New blood/tabletop-prop reports are separate D17K/L follow-ups.
[Cause, implementation and evidence](documentation/87-d17d-contact-depth.md).

Original report: UI 9 (`cards-user8`, file 08); inspect the lower wooden
board of furniture near the strip-club exit, stationary and during slow turns.
Also reported in `cards-user6` UI 9 and `cards-user5` UI 1. Triangular fragments
occur in both original and intermediate captures, and at 60 Hz. No clipping
budget, packet or copy exhaustion in the inspected sample. The investigation
confirmed near-coplanar placement plus snapped-depth surface intersections;
see the current evidence above.

**Acceptance:** identify the offending primitives and cause, fix this object
without coordinate hacks or blanket culling changes; capture before/after at
60/120/180, then preserve the opening/club regression baseline. No speculative
mesh change or general renderer rewrite. User confirms the lower board stable.

### D17E - Subway peripheral wall visibility near the camera

**Accepted (user playtest, recorded 2026-10-04).** Current UI 3 (`cards-user8`, file 02; earlier `cards-user7` UI 3).
Walk along the corridor close to either wall, turn near view edges, and walk
up/down stairs. Original report: blank/missing peripheral wall sections,
not conventional tearing. User now reports substantial improvement; bounded
60/180 full-width routes did not reproduce the missing section.

**Acceptance:** reproduce on the accepted build at 120 first, or document
repeatable non-reproduction and seek closure; distinguish widescreen margin,
near clipping and visibility state using full-width compositor captures.
Verify 60/120/180 and wall approach/retreat without regressing fixed walls.
No claimed fix solely from a canonical 512-pixel image that omits the margins.

**Candidate/evidence:** Full-width wall approach/retreat, edge turns and stair routes at 60/120/180 did not reproduce the old missing-wall report. User repeatedly walked the subway corridor and watched peripheral edges without reproducing the old gaps; the result is accepted. No E-specific visibility workaround shipped. Future similar reports get separate targeted jobs. See [implementation and verification](documentation/88-d17e-k-l-visuals.md). D17D/F remain accepted.

### D17F - Apartment/club closet edge and lower-geometry artifacts

**Accepted (2026-10-03, user playtest of the D17D implementation).** The user
explicitly confirms the UI 11 closet and the closet inside the strip club
are fixed. Preserve these accepted surfaces. Tabletop props seen from UI 11
are a distinct new report, D17L; do not reopen the closet job for them.

Historical reproduction: UI 6 and 11 (`cards-user8`, files 05/10): apartment closet,
lower geometry/textures and intersections. Current apartment/secret reveal
is user-reported dramatically improved, stable and pleasant. Preserve it.
Older `cards-user6` UI 8: club closet disappearing walls; UI 11: apartment
lower closet popping; UI 10: good apartment comparison. `cards-user5` UI 6
is an earlier closet reproduction. These old snapshots are not current slot 8.

**Acceptance:** separate currently reproducible minor edge/polygon defects
from fixed see-through doors/walls; classify clipping/order/depth versus actual
texture changes; bounded fix with closet and secret-reveal regression at 120
and 180. Do not smooth away normal moving-camera PS1 character.

### D17G - Strip-club translation jerk during Shift+W / Shift+S

**Done (2026-10-22), no action needed.** The user retested the strip-club area on the current build and could not reproduce the issue and reported the graphics and stability in this area as good. They explicitly requested completion. This supersedes the historical Todo and reproduction notes below. No specific adjacent fix is established as the cause of resolution; frame rate and camera were not reported. No implementation change, rebuild or automated test was needed.

**Historical report:**

**Todo. Primary remaining movement polish.** Current UI 12 (`cards-user8`,
file 11): repeatedly Shift+W, Shift+S. User describes a minor polish issue;
club mouse rotation and general playability are accepted. Compare current
UI 4 opening, UI 5 dancers, UI 8 street, apartment/alley and a fresh entry.

Trace evidence at 180: regular presents can coincide with exhausted world
interpolation history. Roughly 67 ms pose intervals and 38 ms composition
completion delay consume the 90 ms history plus advance-preparation margin.
Alpha 1 alone is not proof of a hitch. Higher world delay (130 ms) and stronger
clock correction were tested and rejected; neither is shipped. No worker
replacement/camera-cut diagnosis was established for this case.

**Acceptance:** reproduce and measure at 120 before assuming the 180 stress
result applies; correlate translation holds, input timestamps, complete pose
availability, CPU/worker/GPU timing and audio. Improve the bounded route without
adding unreviewed movement latency or speculative incoherent geometry. Preserve
late mouse response, original gameplay timing, 180 support and PS1 identity.

### D17H - Train-control and platform/ledge movement stutters

**Done (2026-10-22), no action needed.** After receiving the train-switch and platform/ledge test route, the user could not reproduce the issue and reported smooth play. They explicitly requested completion with no action needed. This supersedes the historical Todo and reproduction notes below. Frame rate was not reported; no specific resolving change is established. No implementation change, rebuild or automated test was needed.

**Historical report:**

**Todo.** Current UI 2 (`cards-user8`, file 01): activate train switch, leave
the door while the train moves, approach the pig cops at the far end. Current
UI 10 (file 09): turn around, walk forward, jump onto the ledge and move there.
UI 10 now means the train-platform area, not the previous late club state.
User reports subtle stutters, not an unplayable scene. The full moving-train
sequence has not been established by the short scripted interaction sample.

Slot 10's scripted jump/fire stress can reduce source throughput and starve
output audio despite high presentation FPS. Coordinate with D18C for audio;
keep this job focused on frame times and movement. Preserve original slowdown
UI 1/2 from `cards-user7` as historical stress comparisons, not proof of a
current severe regression.

**Acceptance:** perform the actual switch/door/train/pig-cop and ledge routes
at 120; capture spikes and source workload, then verify any local fix at 120
and 180 with unchanged train/AI/gameplay timing and opening/club baseline.

### D17I - Unlimited stale-camera scheduling episodes

**Done (2026-10-22), no action necessary.** After receiving the manual Unlimited camera test instructions, the user explicitly asked for the job to be marked complete with no action. Closed on user acceptance; no detailed test observations or settings were supplied. This supersedes the historical Todo below, without claiming a measured timing improvement or a specific resolving change. No implementation change, rebuild or automated test was needed.

**Historical report:**

**Todo. Lower priority stress/debug.** Use `cards-user7` UI 5 early dancers,
UI 10 later club, and current `cards-user8` UI 12. Earlier Unlimited capture:
about 161 distinct images/s, 114 ms stale camera sample and catch-up turns,
while emulation/audio could remain realtime. This is not a requirement to
produce unlimited perfect images, nor evidence that 120 is unacceptable.

**Acceptance:** investigate adaptive cadence/deadline pressure and bounded
queues with frame-age traces, improve correctness/recovery under overload,
retain frame-rate independence at 240+, and prove no 120/180 regression.
Do not impose a 120 ceiling or retune normal play solely for this stress mode.

### D17J - Verify older isolated visual reports against accepted baseline

**Done (2026-10-22), no action necessary.** After receiving the location-by-location visual checklist, the user confirmed these environments are now stable and explicitly requested completion. This supersedes the historical Todo below. Frame rate and camera were not reported; no specific resolving change is established. No implementation change, rebuild or automated test was needed.

**Historical report:**

**Todo. Bounded reproduction triage only.** Preserve reports without reliable
current slot identity: apartment after light switch/bed-secret reveal (black
wall patches); highest alley platform toward burnt-out car (brick/platform
flicker); street pavement/edge/intersection sparkle; club stairs to balcony
and bar stools disappearing. Historical source: note 81 / original D17A brief.
The apartment secret reveal is now user-reported stable: do not reopen it as
a confirmed current failure without reproduction.

Retain older `cards-user7` UI 8 initially slow area and UI 5 early/UI 10 late
club comparisons for first-visit versus revisit observations. No minute-long
shader-cache explanation was established. First-use scratch reforks and the
five-field camera reset were fixed, so do not treat those causes as still open.
Three earlier unmatched moving endpoint captures in note 82 lack generation
labels and are unclassified, not proof of a current visible defect.

**Acceptance:** bounded 120-first capture routes classify each as reproduced,
not reproduced, fixed/user-confirmed, or characteristic PS1 motion. Record
current state identity and primitive provenance for any reproduced defect,
then create a single scoped fix job or assign D17D-F; no broad implementation
under this triage job. Preserve historical evidence rather than guessing slots.

### D17K - Coplanar ground blood in save slot 12

**Accepted (user playtest, recorded 2026-10-04).** User report on 2026-10-03 after
accepting D17D: load UI save slot 12 (file 11) and look at the blood on the
ground directly in front of Duke. The user describes it as coplanar blood.
The initial report did not establish the cause; the candidate addresses a
traced mixed-path ordering defect.

Before testing, verify the current save identity and make a dated private copy;
do not assume its bytes still match the earlier `cards-user8` snapshot. Use
background/offscreen tests and private cards/profiles. Inspect the blood
primitive/decal path, transparency, depth and ordering relative to the floor.
Do not extend the static-prop contact bias blindly to blood or all sprites.

**Acceptance:** identify the offending primitives and establish whether this
is renderer depth/order handling or genuinely ambiguous coplanar placement;
implement a bounded fix if justified, or document an unavoidable placement
limit. Verify 60/120/180, transparent blending and nearby geometry while
preserving the accepted UI 9 prop, UI 11 closet and strip-club closet. User
confirms the result. D17D/F remain accepted.

**Candidate/evidence:** The candidate restores the source floor polygon ordering key so enhanced floor pieces do not paint over native blood. User confirms stable ground splatters, clearly visible varied patterns and excellent appearance. Preserve the current behavior. The original blood state is preserved privately; current UI 12 now holds the separate D17N wall case. See [implementation and verification](documentation/88-d17e-k-l-visuals.md). D17D/F remain accepted.

### D17L - Tabletop props cut off on approach/retreat in save slot 11

**Done - user-accepted 2026-10-04, implementation `1e6fb0a`.** Runtime capture identifies a later native table-top quad overwriting the depth-tested cup. The new bounded correction and 60/120/180 evidence are in [note 95](documentation/95-d17l-tabletop-depth.md). The earlier unresolved candidate and retest below are historical. User report on 2026-10-03: load UI
save slot 11 (file 10), look at the props sitting on the table directly ahead,
and walk forwards and backwards. The props get cut off and reappear as Duke
moves closer. This concerns the objects on the table, not the now-accepted
closet in the same save. The earlier pre-repair retest showed the isolated cup disappearing/flickering, largely unchanged; other cups and the bowl on the bar are stable.

Verify the current save identity and use a dated private copy in background
tests. Trace the affected props through approach and retreat, including
visibility/fade, near clipping, host takeover and depth/order transitions.
Distinguish an entire object disappearing from individual polygons being cut.

**Acceptance:** reproduce and identify the responsible path, make a bounded
fix without coordinate hacks or blanket culling changes, and capture the
approach/retreat at 60/120/180. Preserve legitimate occlusion, the accepted
UI 9 prop and both accepted closets, weapons and original PS1 movement
character. User confirms stable tabletop props. D17D/F remain accepted.

**Historical candidate/evidence (superseded by note 95):** The candidate gives compact static props consistent depth beyond the near radius and groups opaque faces to control draw cost. The user does not accept this candidate as resolving the isolated cup. Read-only mesh inspection establishes polygonal table/cup geometry and shared cup meshes across table/bar instances, but does not yet establish the residual flicker cause. Trace the specific failing instance and supporting surface across a bad frame before changing behavior. See [follow-up inspection](documentation/89-d17-playtest-followup.md). See [implementation and verification](documentation/88-d17e-k-l-visuals.md). D17D/F remain accepted.

### D17M - Shotgun ammo visible through ladder platform (current slot 10)

**Done (2026-10-22).** User accepted.
Implementation and documentation commit/push explicitly authorized. The updated
slot-10 upper-ladder report is separate D17M1 and does not reopen accepted ammo
occlusion. [Note 200](documentation/200-d17m-platform-ammo.md).

Historical candidate evidence follows.

**Needs playtest (2026-10-22).** Reproduced on the current private slot-10 copy.
The candidate adds bounded thin-platform depth coverage and compact pickup
depth for Corrected textures, preserving Original textures and Vanilla.
Build/native renderer tests and offscreen checks are recorded in
[note 200](documentation/200-d17m-platform-ammo.md). User ladder ascent/descent
and unobstructed pickup acceptance remain. No commit or push.

Historical intake follows; its slot number is not the current reproduction.

**Todo - separate backlog bug (2026-10-04).** Load UI save slot 9 (file 08)
and begin climbing the ladder. The shotgun shell/ammo pickup is visible
through the platform it sits on; the platform should occlude it from below.
This is a new report, not the accepted old UI 9 shelf/prop case.

**Investigation:** verify save identity, use a private copy, and trace pickup
and platform primitives. Compare culling, depth/occlusion, sprite handling,
clipping and render order; the symptom does not establish the cause.

**Acceptance:** legitimate platform occlusion throughout ladder ascent and
descent, with the pickup visible when unobstructed. Check nearby geometry,
60/120/180 and Vanilla/Modernized; preserve accepted D17C/D/E/F/K behavior.
No blanket sprite-depth or visibility bypass. User confirms the result.
See [save identity and regression baseline](documentation/89-d17-playtest-followup.md).

### D17M1 - Upper ladder visible through platform (updated UI slot 10)

**Done (user-accepted 2026-10-22).** Fix accepted and closeout authorized; [note 201](documentation/201-d17m1-ladder-platform.md). User reports the upper ladder showing through the
platform when looking slightly upward; small movements and pitch changes
make it easy to see. Intake uses a private copy of the updated UI slot 10
(file 09), SHA-256
`1b709040b1614b4abd6418021cf7bcea99801bf121a611154ff4ee004ce2c9e5`.
This is a separate ladder/platform pair from D17M's accepted ammo occlusion.

**Quick research:** offscreen first-person inspection at 120 with the accepted
D17M executable; local captures in
`recomp/analysis/d17m-platform/shots/ladder-*.png`. Code inspection shows
D17M extends compact pickup depth only to 320 local units, ordinary compact
props remain limited to 256, and thin-platform coverage is gated. A ladder
could remain on the native ordering path; this is a plausible cause, not a
traced diagnosis. A bounded renderer correction appears feasible. No ladder
fix, code changes, rebuild or broad investigation during this intake.

**Next investigation:** authenticate ladder and intervening platform packets,
then compare native ordering, host depth participation and geometric overlap.
Distinguish truly hidden ladder portions from rails physically in front of or
extending above the platform. Reproduce by loading this updated state, looking
up/down and shifting slightly left/right beneath the ladder platform.

**Acceptance:** hidden upper ladder portions occluded through nearby movement
and ladder ascent/descent; legitimately exposed rails/rungs remain visible.
Check both camera views, 60/120/180, nearby geometry and accepted D17M ammo
occlusion. Preserve Original texture and Vanilla behavior, climb controls and
performance. Use private copies only. User confirmed the fix and authorized closeout on 2026-10-22.

### D17N - Diagonal wall artifacts during movement in save slot 12

**Todo - separate backlog bug (2026-10-04).** Load UI save slot 12 (file 11)
and repeatedly walk forwards/backwards. Watch the wall directly ahead:
jagged diagonal lines appear during movement and the surface looks as if it
vibrates. Other nearby walls show similar behavior. This new state is not
the accepted D17K blood reproduction.

**Investigation:** trace affected source faces and output primitives on a
private save copy. Distinguish polygon/triangle boundaries, clipping,
interpolation, precision, native PS1 geometry behavior and other render-path
causes. Do not assign a technical cause from the visual description alone.

**Acceptance:** substantially steadier wall surfaces on repeated W/S routes
at 60/120/180, preserving the deliberately retained PS1 visual character,
textures, legitimate occlusion and accepted D17C/D/E/F/K behavior. Compare
Vanilla/Modernized and nearby walls; user confirms the improvement.
See [save identity and regression baseline](documentation/89-d17-playtest-followup.md).

**Accepted (user playtest, 2026-10-04).** After substantial play the user
reported a major improvement to the zigzag/vibrating texture effect, most
obviously in UI slot 12 and across the game. (The
user's message labeled this job D17P; it is D17N. D17P remains the earlier
accepted draw-distance job.) Accepted executable
`12f42ccf0962c67791e467c208e3409b9dbc5fded9e991da7e7ce86919b1c31f` is the new
regression baseline. Do not extend D17N; remaining subtle flicker is D17Q.

Candidate record: Cause: the original world renderer sends
every polygon within `0x2000` units to a screen-space subdivision
(`0x80012960`/`0x8001205c`) whose midpoints are integer screen averages with
rounded UVs and no projection data, so D15's perspective-correct path skipped
them and each piece was drawn affine; the bends follow piece diagonals and move
as the eye moves. This is general, not slot 12 specific. With Corrected texture
precision, polygons whose corners all have exact projections and fit the GPU
limit are now drawn whole (new hooks `0x800114EC`/`0x8001160C`, guarded by the
existing renderer digest). Offscreen evidence: straight panel borders across
120 Hz walking sequences; 12-slot sweep with exact-projection share 0.29-0.43
rising to 0.73-1.00, lower packet use, unchanged game rate, zero budget hits or
replay misses; Original textures and Vanilla unchanged. Tests pass. Candidate
`12f42ccf0962c67791e467c208e3409b9dbc5fded9e991da7e7ce86919b1c31f`. User to
confirm on W/S routes in UI 12 and elsewhere. See
[cause, implementation and evidence](documentation/98-d17n-world-subdivision.md).

### D17O - Unstable sky appearance when looking up (slot 10)

**Done, user-accepted (2026-10-04).** Investigation verified that the
original sky uses camera-relative meshes. High-refresh object interpolation
incorrectly recorded their matrices under the last world object, replacing the
current eye translation with an older one. A guarded exemption for the three
resident sky calls now retains the original camera-relative draw path and
animated layers. Sampled displacement fell from up to 1075.397 units to zero.
Private ground/flight captures cover 60/120/180 and multiple yaw/pitch views;
the user explicitly accepted the result
Preserve implementation `25734d1` and its recorded coverage limits. See [architecture, evidence and limits](documentation/92-d17o-sky-intake.md).
The report concerns UI slot 10 (file 09) and is not jetpack-specific.

**Scope:** reproduce the look/feel and establish how TTK draws and animates
its sky from owned game code/assets and authenticated active overlays. Trace
camera-relative/world coordinates, primitives, UV/texture motion, clipping,
ordering and update cadence. Compare original guest frames and presented
high-refresh frames before attributing the effect to a skybox, interpolation,
precision or camera motion. Implement a bounded stabilization if evidence
supports it, retaining intended art/parallax/animation and Vanilla behavior.

**Reproduction:** preserve the current UI 10 identity, then use writable private
cards/profiles for stationary look-up, slow yaw/pitch, walking and ground/flight
comparisons. Start at 60/120, then 180; inspect the full presented sky/horizon,
first/third person and another sky view if available. Never use the player's
cards for tests or infer identity from an older slot-10 fixture.

**Acceptance:** documented original sky architecture and verified cause;
before/after evidence of steadier sky motion without broken horizon seams,
world occlusion or lost intended animation; bounded tests/regressions covering
accepted D17C/D/E/F/K and D08Q2/Q3 behavior. Record timing cost and remaining
coverage limits. User confirms the appearance; otherwise Needs playtest.
Heavily document source/asset findings, verified addresses, reproduction data,
rejected hypotheses, implementation rationale and measured versus observed
results. Update status/handoff/manual as appropriate; commit and push source
and documentation, excluding all retail assets and local captures/saves.

[Detailed intake, private save identity and investigation plan](documentation/92-d17o-sky-intake.md).

### D17P - Distant horizontal black bands in the new subway slot 8

**Done (user-accepted 2026-10-04).** Implemented after accepted baseline `8cfd16f`. Separate follow-up
after D15 acceptance and its authorized commit/push. Do not reopen D15 or
confuse the replacement slot with the accepted old slot 8 door opacity case.

**Primary reproduction:** load the new UI save slot 8 in the subway corridor.
Walk forwards while watching distant geometry/textures. Multiple horizontal
black lines/bands appear farther down the corridor and seem to follow the
distant scene, as if sections disappear along horizontal boundaries.

**Investigation:** the suspected culling is a visual report, not an
established cause. Compare visibility/culling, clipping, polygon gaps, depth behavior,
geometry correction, texture rendering, precision and other rendering paths.
Use Original/Corrected geometry and textures independently, primary 120 Hz,
and lower-rate comparisons where useful. Trace the implicated primitives;
review prior fixes and R01 concepts without transplanting unrelated code.

**Acceptance:** eliminate the distant bands during approach and nearby view
changes, explain the responsible rendering path with evidence, and preserve
accepted D15 stability, floor seams, idle behavior, closet/furniture opacity,
Vanilla and optional Modernized modes. Recheck replay consistency and 120 Hz
cost; obtain a focused user playtest before acceptance.

New slot SHA256: `7bf643dcfff92379ce5b9f06789eedf0a1c8c9cd4a46c1cfcde8670d9dba5743`.
UI slot 8 = debug slot 7 / `slot07.pst`. Private intake and player-file manifest
are local at `recomp/analysis/d17p-subway-bands/`. Retail state stays untracked.
[Accepted baseline and distinct old/new state identities](documentation/96-d15-accepted-precision.md).

**Initial investigation:** private approach captures compare all four geometry/texture
precision combinations at 120 Hz and Corrected/Corrected at 60 Hz. A distant
horizontal ceiling discontinuity is visible with both Original and Corrected;
this does not yet establish the cause or identify every reported band. Local
evidence: `recomp/analysis/d17p-subway-bands/intake.json` and `probe.json`.
No renderer changes; player files unchanged. Next: longer approach and matched
primitive tracing before choosing a fix.

**Cause and accepted fix:** Vanilla shows the same bands; they are
three original limits, not a D15 regression. (1) The far limit: rooms past the
render context's `+0x74` (28072/33280 in the subway) are never drawn, and the
fog fade before it is squeezed into a pixel or two, so the corridor ends in a
hard black box. (2) Integer portal rectangles a pixel or two short of distant
openings drop whole strips of the next section's ceiling (rectangle outcodes in
`0x8001160c`), leaving full-width black lines. (3) One-pixel-tall distant faces
whose integer NCLIP is zero or wrong-signed are skipped, leaving jagged partial
lines. Proven with packet rasters, live limit reads, a far-limit experiment and
per-mesh face traces with context limits and rectangles.

New Modernized **Draw distance** option (`extended` default, `original`;
schema 24, `run.py --draw-distance`, settings **D**; Vanilla always original):
doubles the render-only limits (level globals and gameplay checks untouched),
widens portal rectangles by 2 native pixels, and enables the runtime's precise
NCLIP culling (exact PGXP sign, only with Corrected geometry or textures).
Hooks `0x8006276C`/`0x80062B48`/`0x8002FFEC`, guarded code ranges, framework
patch exported and verified on the clean pin. Matched 4x views show a continuous
ceiling and the real corridor end. All 12 private slots: unchanged game rate,
ring peak at most 50%, no budget hits or replay misses; 120 Hz cost unchanged.
Python 106 (2 skips) and native controls/near/input/PGXP/GTE tests pass.
The user's playtest accepted the fix.
[Cause, implementation, evidence and limits](documentation/97-d17p-distant-bands.md).

### D17P1 - DRAW DISTANCE changed in game at once

**Status: Done (user-accepted 2026-12-12).** Dependencies: D17P.


DRAW DISTANCE is read once when the game starts
(`draw_distance_extended()` in `draw_distance.inc` caches the setting), so a
change in OPTIONS waits for the next launch. Make it take effect at once in
game, both ways, without a level reload if possible: the host world pass,
the lighting (D41V), sleeping enemies and everything else that reads it
must follow the switch cleanly.

Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/d17bz/`
(`switch` case).

- `draw_distance_extended()` now returns a latch instead of the launch
  value. The latch takes the confirmed value (`ttk_live_env`, which the
  redraw workers receive with each job, D53E) at the start of each camera
  render (the portal walk's entry) and at the level's spawner setup, so a
  whole render and the game logic between two renders see one value. The
  other readers already decide per frame: the view limits are copied from
  the level globals by every render, the host world pass or D41V's lighting
  path, sleeping enemies (cleared when off), dormant enemies (their class
  swap is always undone) and far hits. The enemy slot count (D17BF3) is set
  at a level load and follows at the next one.
- The DRAW DISTANCE row is a live row (`game_menu.cpp`), confirmed through
  `apply_live` like LIGHTING; OPTIONS and `option draw_distance` also
  refresh the redraw workers. Debug JSON `draw_distance.switches`, log line
  `[TTK draw distance] now ...`.
- Evidence (slot 5 save, FRAME RATE 180, offscreen): EXTENDED -> ORIGINAL
  -> EXTENDED -> ORIGINAL -> EXTENDED with `option draw_distance`, 20
  frames apart: each picture follows (the black far end at ORIGINAL, the
  far train at EXTENDED); enemies 39 live (36 dormant) at EXTENDED, the
  original's 16 at ORIGINAL, back to 39 after walking at EXTENDED; no
  errors in the log.
- Limits: the OPTIONS page itself was not driven in the lab (the console
  command takes the same `apply_live` path); real display not checked.


### D17Q - Residual wall/surface flicker: Corrected-renderer stability polish

**Done, user-accepted (2026-10-04).** After extended play the user accepted
the whole job. Accepted executable
`a6f8c8cbaa3329028c5aed15fd26ca6a2dc45975e0482be8c17723d4af7cb960` is the new regression baseline. Candidate record follows; see
[cause, fix and evidence](documentation/99-d17q-uv-seams.md). The remaining diagonal line
(UI 12 panel at the crosshair on load, flickering on W/S) was a one-texel UV
seam. The GL/VK backends applied the 2D mirrored-sprite UV bump per triangle,
and a wall triangle with an exactly vertical integer edge qualified while its
partner did not, so the two halves of one polygon sampled one texel apart. As
movement changed the integer corners, the seam toggled. Positions, depths and
UVs were verified consistent; offline exact rendering is seamless. Fix:
perspective-corrected 3D triangles use full UV limits and no sprite bump
(`gpu_uv.h`, GL and VK; `PSX_UV_3D_LEGACY=1` compares). Original textures and
Vanilla are pixel-identical; 12-slot 120 Hz sweep and 60/180 Hz: zero replay
misses; tests pass; codegen hash unchanged. **User to confirm** steadier walls
on W/S routes in UI 12 and elsewhere (confirmed). Originally requested by the
user after accepting D17N. With the systemic
subdivision zigzag gone, some walls and surfaces can still show subtle
flickering or residual instability during movement. This is final polish, not
a reopening of D17N.

**Objective:** investigate the remaining wall/surface flicker and determine how
close Corrected geometry and textures can get to genuinely stable rendering
during movement, while Original textures, Vanilla and the software renderer
keep the original PS1 behavior.

**Investigation:** do not assume D17N's cause. First establish, with matched
private captures and primitive/packet evidence, what actually moves or changes
between frames on affected surfaces. Candidate directions only, not diagnoses:
residual PS1 coordinate quantization, geometry transformation, clipping and
near-plane handling, polygons still on the subdivided/fallback path (the D17N
`subdivided_kept` counter and polygons without exact projections), vertex and
depth precision, texture coordinates (including integer UVs and texel
snapping), culling/visibility, high-refresh interpolation and other renderer
behavior. Reuse the method and history of
[D17N](documentation/98-d17n-world-subdivision.md),
[D17P](documentation/97-d17p-distant-bands.md),
[D15](documentation/96-d15-accepted-precision.md),
[R01](documentation/93-disruptor-reference-research.md) and the D17A/D11B
clipping notes where relevant.

**Acceptance:** identify the remaining sources with evidence; implement bounded
Corrected-path improvements where justified, or document unavoidable limits.
Verify 60/120/180 W/S and turning routes across the private slots with no
game-rate, budget or replay-miss regressions, preserve the accepted
D15/D17N/D17P and D17C/D/E/F/K/L/O baselines and the Original/Vanilla paths,
and the user confirms steadier surfaces in play.

### D17R - Sky turns black toward the edges when looking up (game-wide)

**Done (user-accepted 2026-10-21).** Executable
`fbab9bc39f40bc820e4acf06dc161b6ada7ae730814ba174cb35f1807606552d`
is the regression baseline. Follow-up sky artifacts are D17R1.

User report, 2026-10-04 (D22A playtest). UI slot 9: look up. The
central sky renders correctly, but toward the left and right edges of the view
it turns black/dark, as if the edges had become night.

Reproduction saves are the player's own UI slots (savestate files 07/08 in
`recomp/saves/local-play/openbios`, written 2026-10-04 18:01/18:04): UI slot 8
= file 07 SHA-256 `7699132e7e6df9ac13e8925fe5240656a2002ac2c90aeece7b0c174b054dc119`,
UI slot 9 = file 08 SHA-256 `f88cd1a65e67ed0cd59f3c811fb54e52222db6e8dfd210dd30a80929340e5bb6`,
both in LEVEL01 (the Old West map the user calls Level 2). Test only on dated
private copies; verify these hashes first, since slot numbers get reused.

Investigate the underlying sky rendering, not a level patch. Directions, not
assumed causes: the original sky/background geometry and coverage, widescreen
and FOV expansion (D14), clipping, projection, culling, geometry limits and the
original renderer's assumptions about the visible horizontal field, including
our first-person presentation. Reuse D17O ([note 92](documentation/92-d17o-sky-intake.md)),
R01 and the renderer notes.

**Also seen, 2026-10-05 (user, after D22C):** UI slot 2 (savestate file 01,
SHA-256 `756b0e158f744157fb4a4a3a4c9eca9aa357a905166a112c7a420ba4af7cfe59`,
written 2026-10-05 09:10), first medieval level: strange sky behavior directly ahead of the
view. The user suspects the same cause as the
black peripheral sky and asked to record it here rather than as a new job.
Confirm whether it is the same symptom (edges going black) or a different
sky artifact before assuming one cause; split it out if it is not.

**Also reproduced, 2026-10-05 (user, D22B game-wide playtest):** the Roman /
HOG HEAVEN environment (`level 10`) shows the same black sky toward the
peripheral edges of the view. The problem is game-wide, not specific to
LEVEL01's sky.

**Acceptance:** slot 9 and HOG HEAVEN show a continuous sky to both edges in 16:9 and the
original aspect, first and third person; the first map's accepted sky (D17O
slot 10) is unchanged; the solution is shared sky rendering that holds across
levels; the user confirms.

**Work log, 2026-10-20 (Needs playtest).** Cause: the D14 widescreen columns.
4:3 is clean; in 16:9 the dark areas start at the 4:3 boundary. The shared
sky routine `0x800388e4` runs after the screen-mode call has reset the root
rectangle to 4:3, so its flat sky-color fill stops there (black top
corners), its camera-facing backdrop is authored only for the original field
of view (a slanted edge with clouds over black past it), and its object-clip
rectangle rejects cloud and horizon pieces wholly in the margins. New
`recomp/src/ttk/sky_widescreen.cpp` widens all three by the live margin on
existing hooks (`0x8002bc18`, `0x800292a0`, `0x80010000`, sky call sites
only), gated by the D17O routine digest, one player and a live margin;
Vanilla and 4:3 are unchanged. Offscreen evidence: slot 9 (file 08 copy,
hash above) clean at all headings tried in first and third person, 16:9 and
21:9, 60 and 120 FPS (849 replays, 0 failed); medieval slot 2 corners go
from black to the level's fill; D17O slot 10 keeps every sky offset at
0,0,0. New `ttk-sky-test` passes; near, aim and input suites pass. HOG
HEAVEN runs the same routine with all sky layers, but its outdoor view was
not reached offscreen. The medieval strange sky directly ahead was not
separately reproduced. Executable
`fbab9bc39f40bc820e4acf06dc161b6ada7ae730814ba174cb35f1807606552d`.
[Cause, change and evidence](documentation/172-d17r-sky-edges.md).

### D17R1 - Sky artifacts when looking up/down and turning

**Done (user-accepted 2026-10-21).** Executable
`9b296ae1b7d828c5d9ca5880257cd24e4443dd5919d9b2e5c1097dc98adece3f`
is the regression baseline. User report, 2026-10-21, while accepting D17R
(improvements to the new skybox rendering):

- UI slot 2 (savestate file 01, SHA-256
  `756b0e158f744157fb4a4a3a4c9eca9aa357a905166a112c7a420ba4af7cfe59`,
  written 2026-10-05 09:10, first medieval level): look up and down slowly in
  first person and the sky shows artifacting. It gets stronger when looking up
  about 45 degrees and then turning left and right, and the camera may jerk
  there.
- UI slot 8 (savestate file 07, SHA-256
  `115c923ca9179ae3e3d947b4c6e447b0b44ff827bc0aec31542bbab5f1d2a937`,
  written 2026-10-21 06:38, level 1): look left and right, or all around: a
  similar artifact, without the camera jerking.

Test only on dated private copies; verify these hashes first, since slot
numbers get reused. Investigate before assuming a cause: compare 4:3 against
16:9 and `DNTTK_SKY_WIDE=0` (the D17R widening), 60 against higher frame rates
(D17 replays, the D17O camera-relative sky), and Vanilla. The camera jerk may
be a separate frame-pacing or input problem (D17B family) that only shows in
the sky; split it out if so. Reuse note 92 (D17O) and note 172 (D17R).

**Acceptance:** slots 2 and 8 show a stable sky while looking up/down and
turning in first person, 16:9 and 4:3, at 60 and the saved high frame rate;
no camera jerk; D17O slot 10 and D17R slot 9 unchanged; Vanilla unchanged;
the user confirms.

**Work log, 2026-10-21 (Needs playtest).** The user's recording
(`research/screencaps/Video_2026-10-21_07-02-29.mp4`) showed the clouds cut
into stair-stepped, screen-aligned blocks. Reproduced offscreen on the slot 2
save at 60 and 120 FPS with the player's extended draw distance (whole with
original distance). A GP0 dump showed the cloud quads were not drawn, not
covered. Cause: the D11B near clip, which draws the eye view's near polygons
(the sky's clouds included), wrote its packets into the game's render ring
with a 60% per-frame cap; with extended distance the game alone used 61% of
the ring (85.6 KB), so the sky, drawn last, fell back to the original path
about 60 times a second and its near cloud quads were dropped. Change: the
near clip's host packets now have their own 512 KB arena in the GPU DMA
aperture (four 128 KB regions, one per frame), and the game's ring is no
longer touched; framework `gpu.c` keys aperture addresses apart from main RAM
in the host precise-vertex table (patch exported, applies clean to the pinned
framework). Evidence: 0 fallbacks (was 123 per 2 s), clouds whole; 120 FPS
sweeps of slot 2, LEVEL01 slot 8, D17R slot 9 and D17O slot 10 with 0
fallbacks, 0 packet skips and 0 failed redraws; Vanilla unchanged; near (both
precisions), sky, aim and input suites pass. The camera jerk was not
reproduced or isolated. Executable
`d632379685d59dd1fa953f088459ac69af1bff6022ef5bd8886ac2a0bbf27f03`.
[Cause, change and evidence](documentation/173-d17r1-sky-blocks.md).

**Work log, 2026-10-21 (regression fixed, Needs playtest).** User, first
playtest: many graphical breakages, not acceptable.
The high-refresh redraw workers walked the ordering table with a loop that
also ended at any bit-23 link, and every new arena address has bit 23 set:
each in-between image stopped at the first host packet and showed only the
sky fill over stale picture (no weapon, no HUD). Still screenshots show real
frames, so the first checks missed it. Framework `render_replay.c` now ends
the walk like the live walker (`0xFFFFFF`, or a bit-23 link outside the
allocated aperture). Forced-turn redraw and walking/turning replay sequences
on slot 2, LEVEL01 slot 8 and D17O slot 10 are whole, 0 failed; turn pops
match the baseline executable. Patch re-exported and verified. Executable
`9b296ae1b7d828c5d9ca5880257cd24e4443dd5919d9b2e5c1097dc98adece3f`.

### D17R2 - Sky turns black at certain viewing angles (slot 8)

**Done (user-accepted 2026-10-22).** Current slot 8 is LEVEL06 room 28.
Turning away from sky-flagged room 22 makes the portal walk return no sky,
so the entire sky pass is skipped. Modernized now keeps the loaded sky as
background after the original far-limit decisions, with guarded caller,
camera, stack and code identity. Vanilla and empty-sky levels are unchanged.

Build and sky/near contracts pass. Current-slot 60/120 motion, 48-view sweep,
4:3/third-person/original precision-distance samples and prior sky scenarios
pass; user fully accepted the result. [Note 197](documentation/197-d17r2-angle-dependent-black-sky.md).
Accepted executable `c8524d2c08d0b935b92f54780642d9e2e92e9f218ac88823212278d491aa0318`.

**Acceptance:** slot 8 left/up view stays correct; stable yaw/pitch sweeps and
moving turns; prior sky improvements intact; no rendering, culling or
performance regressions; 60/high-refresh presented checks and user playtest.
Preserve Vanilla and existing display/camera modes.

**Dependencies:** D17O, D17R, D17R1 (Done).

### D17S - Auto frame-rate default: follow the display up to a cap

**Done (user-accepted 2026-10-22).** AUTO is the default for new Modernized
profiles. Existing explicit choices are preserved. The compatibility-first
candidate uses `refresh / ceil(refresh / 120)`: the highest refresh divisor
at or below 120 FPS, without assuming variable-refresh support. Examples:
60 -> 60, 120 -> 120, 144 -> 72, 165 -> 82.5, 180 -> 90, 240 -> 120.
Fractional refresh is retained; unknown refresh falls back to 60. This
supersedes the earlier undecided 144/165 exceptions. AUTO follows display
changes and applies from the in-game menu. Vanilla remains unchanged.

**Acceptance:** compiled production resolver and live setter tests cover the
listed modes and display changes; build, profile tests and offscreen live
menu transitions pass. The user fully accepted the result on 2026-10-22. Physical monitor transitions
and the broader hardware matrix remain unmeasured by the agent. [Note 203](documentation/203-d17s-auto-frame-rate.md).

### D17T - Smooth title menu and attract demo at the saved frame rate

**Done (user-accepted 2026-10-18).** Note [140](documentation/140-d17t-frontend-smoothness.md). User request: the title menu and the attract
demo behind PRESS START are the first thing a player sees, and they look like
they run at about 30 fps. Present them at the player's saved Modernized frame
rate (`controls.frame_rate`, e.g. 120 or Match Display) so the first
impression is smooth. Vanilla stays at its original 60 Hz presentation, the
intro FMV keeps its native rate, and demo/menu logic timing must not change.

**Investigation (2026-10-18, before implementation):**

- Code: D17 render replay is gated to gameplay. `gameplay_context()`
  (`recomp/src/ttk/modern_controls.cpp:342`) requires game mode
  `0x800bcbb0 == 1` and no pause (`0x800be568`, `0x800d2540`); mode 0 is the
  frontend/attract dispatcher (`0x8001bb84`). `composition_hook`,
  `timeline_provider` and `start_workers_once` in
  `recomp/src/ttk/frame_replay.cpp` all refuse outside it, so the replay
  workers are not even started until the first level. Note 80 section 3 lists
  "FMV, menus, loading, 2D screens: Step (interpolation off)" by design.
- Measured (offscreen real GPU, D17 harness `SLOT=none`, private profile,
  Modernized at 180, no input): after about 150 s of intro FMV the game enters
  mode 0 with full 3D scenes (Duke running, PRESS START and the logo). Polling
  the display buffer index `0x800bdbd0` gives **9.7-10 guest images per second
  (one every 6 video fields)**, each repeated about 6 times at 60 Hz. That is
  slower than gameplay (30, or 20 on overrun), so it reads as worse than 30 fps.
- Not yet known, and the first step: why the demo is 10 Hz. Either the
  frontend paces itself (a fixed VSync divisor, as on the original console)
  or it is CPU-bound because the CPU overclock and D23F fast timing are leased
  only from the player update during Modernized gameplay
  (`overclock_lease`, `modern_controls.cpp:724`). Compare against Vanilla and
  the original; check the frontend's per-frame delta and VSync calls.
- Risk: the attract demo is probably recorded input playback. Making the
  guest render more frames (faster CPU) could change its pacing or desync the
  demo. Interpolated redraws (D17 replay) leave the guest untouched and are
  the safe route; any change to guest speed needs a demo equivalence check.

**Result (2026-10-18, implemented):** the 10 Hz is the original's own pace:
the flip `0x8001fcbc` waits at least 6 fields in mode 0 (2 in gameplay). A
30 Hz frontend experiment desynced the attract demo at once (recorded
per-frame input), so the guest pace stays and the frontend gets D17
in-between images instead: 118-119 distinct presents a second at 120 (179 at
180, 239 at 240) with the guest still at 10. The user linked the menu's
clunky feel (D19B): the tick reads the pad once per 6 fields, so short taps
were lost (45 ms keyboard taps: 7 of 12); in Modernized a new frontend press
is now held for 6 fields (12 of 12, one step each). Interim until our own
menus (D19). Details in note 140.

**Original plan:** allow render replay in a frontend context
(mode 0, demo running, no FMV), start the workers there, and interpolate the
demo camera and actors between guest images with the non-late path (the game
owns this camera: no mouse look). Check that the attract frames go through the
same composition `0x80026164` (and the `0x800c27bc == 1` gate) and the demo
Duke/actor slots; add discontinuity rules for demo camera cuts, demo scene
changes, loads and the switch into the menu. 2D menu text and logo stay
crisp at their latest state. A 100 ms image interval means larger blends than
gameplay; judge quality at 120 and 180.

**Acceptance:** in Modernized with a saved rate above 60, the attract demo and
the title menu present distinct interpolated images at that rate (measured:
presents and distinct images per second), with demo logic unchanged (guest
fingerprints match a 60 Hz run of the same boot) and no pops at cuts or
ghosting on text; menu input as responsive as now; Vanilla, FMV and gameplay
D17 unchanged; the user judges smoothness on their display.

### D17U - Smooth loading screens (spinning Duke logo) at the saved frame rate

**Done (user-accepted 2026-10-18).** Note [141](documentation/141-d17u-loading-screens.md). User request after accepting D17T: the loading
screens (the spinning Duke logo) still look low frame rate. Make them present
smoothly at the saved Modernized rate, as D17T did for the title, demo and
menu. Vanilla and loading speed/behavior stay original.

First steps: identify the loading screen's mode and draw path (D17T saw 2D
screens between demo scenes at about 10 images/s with no view composition);
measure its guest image rate; find what the logo's spin is driven by (a
per-frame angle, a field counter, or CD progress) and whether it is drawn
through the GTE (3D) or as 2D sprites. Then choose: replay with an
interpolated spin angle, a host redraw of the same logo at present rate, or
another method. Never slow loading or change what the guest does while it
loads; keep the CD/audio timing intact.

**Acceptance:** the spinning logo presents distinct, evenly spaced images at
the saved rate (measured), loading takes no longer than before (measured),
no visual glitches at the start/end of a load, Vanilla and 60 unchanged; the
user judges it on their display.

**Result (2026-10-18, implemented):** loading screens are drawn by three
callers (the blocking load loop `0x8001c440`, the frontend tick's load branch
and the level start) as a static backdrop plus the logo `0x80025554`, a GTE
model turned about Y by the angle `0x800beaf8` plus the field delta; 10
images/s between demo scenes, 30 in level loads. The logo draw is now captured
as a loading image and redrawn by the D17 workers with an interpolated angle
(hook `0x80025554`, regenerated, codegen hash unchanged). At 120: DUKE HILL
load 119 distinct presents/s (5 before), 6.82 s (6.84 before); demo scene
loads 112; 180 and 240 scale; 60, Vanilla and `DNTTK_LOADING_INTERP=off`
original. Details in note 141.

### D17U1 - Fades into and out of the loading screens

**Status: Done (2026-12-16, user-accepted).** Note
[654](../documentation/654-d17u1-loading-screen-fades.md). Dependencies: D17U,
D20L; coordinate D17U2 and the intro sequence review.

The level-end screen's CONTINUE cuts hard to black and the loading screen
(the spinning radiation logo); the user asked for a fade there, and noted
that the intro's loading screen has the same hard cuts. The cut from the
loading screen into the level can stay. Start by finding every place the
loading screen appears (the level-end CONTINUE, the intro and title, New
Game, loading a save, death and restart, the challenge stages) and every cut
into and out of it, with frames; then design one transition rule for all of
them (fade length, black or a cross-fade, what Vanilla keeps), our own
presentation owning the screen (D19Z12). It plays into D20L and the intro
sequence review.

**Work log (2026-12-16, Needs playtest).** Survey with frames (note 654): the
loading screen appears after the intro's title backdrop (then the attract
demo), NEW GAME, the level-end CONTINUE, RESTART LEVEL (pause, death), the
challenge stages' REPLAY / GIVE UP and the console's `level`; LOAD GAME is a
savestate restore with no loading screen, MAIN MENU goes to the game-over
picture. Each entry was a hard cut (often through a few black frames), the
exit into the intro demo too. One rule, Modernized and Polymorph, host time:
the last picture holds and fades to black over 250 ms, black holds until the
loading screen's first image, which fades up over 300 ms; out of a loading
screen into the intro demo the same; into a level the cut stays; Vanilla and
Classic keep the original cuts. A new framework hook
(`psx_mod_set_present_hold`, in the runtime patch) keeps the whole window of a
present and shows it instead of the live picture; the title keeps a picture
only on the title's screens, paused pages, loading screens and the level-end
page (no copy in unpaused play, measured). CONTINUE starts the cut before the
page leaves, and the vista's black now ramps up over the same 250 ms.
Measured offscreen (brightness per shot, about 70 ms apart): CONTINUE 39 ->
25 -> 6 -> 0 -> 1 -> 6 -> 14 -> 21 -> 24 (was 39 -> 0 -> 17 -> 24); NEW GAME,
pause RESTART LEVEL and the intro's logo and demo cuts the same shape; one cut
and one fade-in per path; loading time unchanged (the guest is untouched).
Not reached offscreen: death RESTART LEVEL and the challenge REPLAY / GIVE UP
(the same cut call as pause RESTART LEVEL). The intro's other cuts (the title
screens before the logo) are left to the intro sequence review. Waits for the
user's judgment on their display.

**Closeout (2026-12-16).** The user tested the fades on their display. User
accepted.

### D17U2 - The loading screen's logo as a proper mesh of our own

**Status: Done (2026-12-16, user-accepted).** Note
[655](../documentation/655-d17u2-loading-logo-mesh.md). Filed 2026-12-13 from
the D20L fifth playtest. Dependencies: D17U; read the native mesh art style
guide (note 265) first; coordinate D17U1.

The spinning radiation logo on the loading screens is a cheap model: two
discs either side of a short cylinder, with gaps that show into it. Remake
it as a proper mesh of our own (closed, beveled, the TTK style of D08A28
revision 5) with the headroom we have now, and draw and spin it ourselves,
on the host at the presented frame rate, rather than through the emulated
CPU (the user suspects its occasional judder comes from there: measure it
first). Vanilla keeps the original logo.

**Work log (2026-12-16, Needs playtest).** Measured first (offscreen, 120 Hz,
a new trace of the angle each redraw shows): through a level load the
original logo stalled 2 to 4 times (58-333 ms, the guest's gaps in drawing
during CD reads), 84-97 presents did not move, and a present advanced 2 or 3
integer angle units (per-present rate 120 to 363 units a second). Now, in
Modernized with Polymorph, the game's model draw is left out (a native entry
for `0x80010000` from the logo routine on live frames; loading redraws start
at the routine's return, flag 512 in the job since the workers are other
processes) and a new presenter pass draws our own mesh on every present that
shows a loading picture, turned by host time at the original's speed and
direction with the original's camera. The mesh
(`recomp/assets/models/loading_logo/build_logo.py`, header
`loading_logo_mesh.h`) is an original closed steel coin: the trefoil and hub
raised from a recessed field on both faces, a raised lip, chamfer and thick
band, sloped walls, 888 triangles, 0 open edges, a 128x64 seven-color painted
atlas (steel measured from the original on untinted screens). The skipped
draw notes one GTE projection so the screen keeps its widescreen
classification (without it the loading screen went 4:3 after 45 fields).
After: 0 stalls, 0 unmoving presents, 299.6-299.8 units a second on every
present; loading time unchanged (DUKE HILL 7.38-7.43 s, original 7.38-7.40);
rate 60 draws ours, Vanilla keeps the original; the D17U1 fade out of the
intro's loading screen holds and fades our logo. Developer
`DNTTK_LOADING_LOGO=original|hidden`, debug `render_replay` -> `plugin.logo`.
Waits for the user's judgment of the look and feel on their display.

**Work log (2026-12-16, skin).** The user kept the mesh and asked for the
texturing in the mid-90s PC style (photo-like detail, baked light, palette
dithering). A private 3D skin lab offered four original skins at four
densities; the user chose machined steel at 64 texels across the face (one
texel about two of the loading screen's 240-line pixels). `build_logo.py`
now paints it (`--paint`, numpy) into a stored 192x80, 64-color atlas
(`logo-atlas.png`, the source art) and maps the faces planar and the walls,
chamfer and band round an edge strip; the header test runs from the stored
atlas. Shot on the intro and a level load: placed, lit and spinning as
before, still widescreen. Note 655.

**Closed out (2026-12-16).** User accepted: the mesh, the machined-steel
skin at 64 texels across, the host-timed spin and the game's logo left out.
Done.

**Follow-up, 2026-12-16.** Corrected to Duke's own symbol: the user pointed
out that Duke's nuke logo is the radiation trefoil inverted (one blade up, two
down, as on the Duke Nukem 3D screens and the Duke Nukem Forever icon). The
blades turn by 60 degrees in both the mesh and the painted face
(`BLADE_STARTS` in `build_logo.py`); still 888 triangles, 0 open edges; seen
in game on the title's loading screen, both faces.

### D17V - Modern view bob: steady Duke 3D-style tempo

**Done (user-accepted 2026-10-19).** The user also played it on the strong
setting. Executable
`a1fea19a0a437d9637211d993747a55a8767f8238d1d7773e1ceed6fe9a06193` is the
regression baseline. Duke 3D's fixed-tempo |sin| dip (deeper, not faster, when
running) on vblank time, plus a glide that evens out Duke's stride surge.
[Cause, implementation and evidence](documentation/151-d17v-view-bob.md).

User request (2026-10-19): the first-person running bob looks like a sped-up
walking bob and reads as erratic. Review how the bob works and replace it with
a smoother, more realistic modern bob that emulates the view bob of Duke
Nukem 3D (reference: the user's eDuke32 recording `research/screencaps/running.mp4`,
walking first, then running). Duke 3D's weapon motion while moving is out of
scope. The view's smoothness and stability are what matter.

**Acceptance:** the Modernized first-person bob keeps one steady tempo from
walking to running, grows deeper (not faster) with speed, has no sideways
jitter, and settles smoothly when Duke stops or lands. The existing
off/subtle/on/strong setting still scales it, and Vanilla is unchanged.
Measured on driven walk and run routes, then the user playtests and accepts
the feel.

### D17W - Overturned minecart white triangles in first person

**Done (user-accepted 2026-10-20).**
Executable `8169621316e555cd08b72367c835c1189e9a8d5ae68216497e2b04391cf4700c`
is the regression baseline. Cause found and fixed in the near clip
(`recomp/src/ttk/near_clip.cpp`, no framework change).

Cause: the cart model (object mesh `0x80129f58`) lays two faces on the same
four corners of its back panel: a textured FT4 (records `0x8012a1d0`,
`0x8012a1e0`) and a flat F4 (`0x8012a538`, `0x8012a540`, palette color 0,
white). The original object renderer (`0x80010000`, F4 path `0x80010810`)
gives both one AVSZ slot and inserts at the slot head, so the earlier record,
the texture, is painted last and covers the flat face. In the eye view the
D17A precise path draws every prop polygon within 3072 units itself, and each
host piece took its own slot from its own average depth. Flat and gouraud
triangles are never depth-tested in the GL renderer (painter order only), so
flat pieces in nearer slots painted large white triangles over the panel.
`DNTTK_NEAR_CLIP=0` and third person were clean, and `DNTTK_NEAR_TINT=1`
showed the white areas as host object pieces. A depth push alone did not help
(flat pieces have no depth), which confirmed the ordering cause.

Fix (systemic, every object mesh drawn by the near clip, not this model): for
each pair of host-drawn faces of one mesh that are coplanar (normals within
0.9999, corners within half a unit of the plane) and overlap (separating axes
in the plane, more than half a unit), the face the original paints first
(farther slot, or the later record in one slot) is ranked behind the other.
Every face of such a group sorts by the group's average depth and is emitted
in rank order, so the ordering table paints them as the original did. A
ranked face is also pushed back 1/4096 of its depth per rank for the depth
test of textured pieces. `DNTTK_NEAR_COPLANAR=0` (developer) turns it off for
comparisons. Third person and Vanilla never reach this code.

Evidence (offscreen, OpenGL 4x, 16:9, 120 Hz, first person, private copy of
the player's slot 10 in `recomp/analysis/d19k-load/cards-mine`; screenshots
in `recomp/analysis/d17w-minecart/`, local). Executable
`8169621316e555cd08b72367c835c1189e9a8d5ae68216497e2b04391cf4700c` (the slot 10
shots were taken one build earlier, identical but for the developer switch):
- Slot 10 cart: clean at the load position, walked closer, backed off, turned
  left and right, looking down, strafed to the side (`fixed-*.png`). Before
  the fix: white triangles at the same positions.
- Trace (`DNTTK_PRIMITIVE_TRACE`): the two F4 records carry rank 1 and their
  pieces share the panel's slot.
- A/B on 12 other private savestates (copy of the D22D cards, levels 0 to
  2 and the club), coplanar on and off: identical except animated actors
  (chickens, dancers) and 14 pixels of noise.
- Vanilla on slot 10: unchanged.
- `ttk-near-test` (with the owned EXE): new case, a textured and a flat face
  on the same corners in both record orders; the original's winner keeps the
  nearer depth, both share one slot and the other face is drawn first. It
  fails without the fix. Python 160 OK (2 skipped), `ttk-input-test`,
  `ttk-live-env-test`.

Remaining: world meshes (`0x80011020`) are not
ranked; no coplanar world case is known. Flat/gouraud host pieces still have
no depth in the GL renderer; ordering, not depth, protects them.

**Opened 2026-10-20 (brief research).** The user reported that the overturned
minecart in front of Duke in slot 10 shows heavy artifacts: white triangles
all over it where its texture does not show. Nothing like it had been seen
since early development, so the object may be unusual.

Reproduction: player UI slot 10 (file `state_800AB6FC_slot09.pst`, sidecar
level 3), copied privately to `recomp/analysis/d19k-load/cards-mine`; load and
look straight ahead. Screenshots (local):
`recomp/analysis/d17w-minecart/`.

Brief findings (2026-10-20, offscreen OpenGL 4x 16:9 120 Hz, executable
`15e3d7b2c761613f7f3999d107b0ae251fc333ad5322d85bf377f44daffe999b`):
- **First person (the player's profile):** the green back panel of the cart
  in front shows two or three large flat white triangles over its texture;
  the coal load and the other cart beside it are textured normally.
- **Same with GEOMETRY ORIGINAL:** identical triangles, so not the D15 / D17N
  corrected-geometry subdivision.
- **Third person, same savestate:** the cart is clean.
- So the fault depends on the camera position or first-person processing,
  not on the object alone. Leads, in order: the D11B near-wall clipping of
  textured polygons (a split polygon losing its texture page, CLUT or UVs:
  white is an untextured / zero-color fallback); a polygon type unique to
  this model (e.g. a textured quad or gouraud-textured primitive that only
  this object uses at that distance); the game's own subdivision of large
  near polygons in first person; a texture page or CLUT that is not resident
  in VRAM from this view. Not yet checked: the software renderer, Vanilla
  (no first person; move the original camera close), the GPU command packets
  of those triangles (`render_replay` / GPU trace), and whether the white area
  changes with distance.

**Acceptance:** from player UI slot 10 in first person the cart is fully
textured from every distance and angle; the fix is systemic (the polygon class
or clipping path, not this object); other first-person near-wall clipping
(D11B) unchanged; Vanilla unchanged; the user judges it.

### D17X - Small white triangles on posts and soil in first person

**Done (user-accepted 2026-10-22).** Both slot 6 and slot 7 are accepted.
Slot 7 reproduced as triangular soil cutouts exposing brighter ground during
movement. Warped host quads now retain the native diagonal and per-triangle
plane depth, preserving the mound's floor contact. Both fixes are in the
accepted build. [Note 202](documentation/202-d17x-posts-soil.md).
Originally queued on 2026-10-21. The user thinks it is similar to D17W (the minecart's
white triangles).

- UI slot 6 (savestate file 05, SHA-256
  `9d995e41fe1a9ddda0b500664941ea965970dbc7557c483757f05491019fe594`,
  written 2026-10-21 06:30, level 6): small white triangles appear on the
  wooden posts holding up the boat in front, most visible in first person
  while walking slowly backwards and forwards.
- UI slot 7 (savestate file 06, SHA-256
  `85b08d702946a955ec1f118f53d518dcc0cee8d4107636e63027cacf4a93323e`,
  written 2026-10-21 06:34, level 1): the same kind of artifact on the soil
  from the grave dig, in its corners, when walking back and forth.

Test only on dated private copies; verify these hashes first. Investigate
before assuming the D17W cause: check `DNTTK_NEAR_CLIP=0`, third person and
`DNTTK_NEAR_TINT=1` (host near-clip pieces), whether the posts and soil are
object meshes or world geometry, and whether the D17W coplanar-face ordering
covers them. Fix the system, not these models.

**Acceptance:** no white triangles on the slot 6 posts or slot 7 soil while
walking slowly in first person, 16:9 and 4:3, at 60 and the saved high frame
rate; D17W slot 10 cart unchanged; Vanilla unchanged; the user confirms.

### D17Y - Slot 8 fire-platform flicker and jumping castle-wall disappearance

**Done - user accepted and authorized closeout (2026-10-23).**
User reported two rendering problems from their current UI save slot 8:

- Load slot 8, jump and look on top of the fires to Duke's right. The
  platform supporting those fires flickers heavily.
- From the loaded orientation, turn approximately 90 degrees right and jump
  vertically. The castle walls at the top of the screen disappear during
  the jump, then return when Duke lands.

Both routes reproduced on a private dated copy. The fire artifact came from
animated faces using the game's empty missing-texture descriptor and sampling
the live framebuffer; Modernized now filters those faces from a private mesh
copy. The wall strips were clipped by the top of a direct portal into a taller
sky-bearing room; Extended draw distance now preserves that open upper edge
without opening downstream apertures. See [note 206](documentation/206-d17y-slot8-rendering.md).

Build and native regression suites pass. First/third-person, 4:3/16:9,
60/120 FPS jump captures pass; saved Auto also checked offscreen (60 FPS
fallback without a physical display). User confirmed the graphical oddities are completely resolved and fully
accepted the fix. Player settings/saves were
unchanged by implementation/testing; implementation and documentation are
included in the authorized closeout.

**Acceptance:** reproduce both routes; keep the fire platform stable and the
upper castle walls visible throughout takeoff, apex and landing. Check both
camera views, 4:3/16:9, 60 FPS and the saved high-refresh setting; retain
correct occlusion, nearby geometry, existing sky/depth fixes and Vanilla.
Use a systemic fix supported by evidence, and obtain user playtest acceptance.

**Dependencies:** D17A, D11B, D14 (completed/accepted).

### D17Z - Slot-12 medieval corridor wall glitch

**Status: Done (user-accepted with D17AA; closeout authorized 2026-10-26, commit 5c8b5de). User re-confirmed the renderer state in play 2026-10-30 after the D17AM unified-geometry default. Depends on D11B/D17N/D17Q (accepted).** Candidate
preserves the native triangle diagonal for Corrected-texture world quads before
near clipping, preventing uneven wall UVs from remapping at takeover. Build,
focused interpolation/clipping regression and private 60/120 corridor routes pass;
Original/Vanilla comparison evidence and limits are in [note 266](documentation/266-d17z-medieval-wall-textures.md).
Acceptance still requires the user's matched slot-12 corridor review.
**When fixed, remind the user that `research/screencaps/medieval-glitch-wall.mp4`
is there for comparison, both in the playtest handoff and closeout.**

### D17AA - Slot-12 wall tear exposes the pushable block

Status: In progress. User selected implementation immediately after backlog
creation on 2026-10-26. Load a private copy of current UI slot 12, take one step
forward and identify the wall tear exposing the pushable block. Reproduce and
trace the wall/block primitives before selecting a fix. Preserve accepted D17Z
texture continuity, world/prop occlusion, pushable-block gameplay, precision and
clipping, first/third person, Original/Vanilla and 60/120 replay behavior.
Acceptance: the wall remains opaque on the same step/retreat/turn route, without
hiding legitimately visible block surfaces or introducing missing geometry;
focused regression and matched before/after visual evidence required.

### D17AB - Slot-5 mirror sky leak, HUD loss and palette corruption

**Status: Done (user-accepted; closeout, commit and push authorized 2026-10-27).**
User reports outside clouds rotating overhead while indoors facing the mirror;
walking/jumping close with pistol (key 2) briefly hides HUD elements. After
DNSTUFF, selecting freeze thrower (key 0), firing toward the mirror and repeatedly
jumping/firing can cause severe multicolored rendering and a persistent shifted
world palette. These are user reports until independently reproduced.
Scope: reproduce current UI slot 5 using private save/card/settings copies;
trace mirror render/clipping, ordering, framebuffer/CLUT writes and high-refresh
replay; implement a bounded correction supported by evidence.
Acceptance: indoor mirror approach has correct sky occlusion, stable HUD and no
palette corruption through pistol and freeze-shot jumps, repeated approaches,
load/reload and 60/120 presentation. Preserve reflected geometry/opacity,
intentional freeze effects, outdoor sky, first/third views and Vanilla behavior.
User accepted the delivered mirror fixes.
Implementation, regression tests and documentation commit/push are authorized.
[Note 280](documentation/280-d17ab-mirror-rendering.md) retains the cause,
old/fixed comparison and bounded verification. Existing framework changes are
unchanged; no new sky suppression or gameplay controls.

### D17AC - Slot-11 phone disappears on approach

**Status: Done (user-accepted; closeout authorized 2026-10-28). Related: D17L.**
User reports the phone disappears as the player approaches it in current UI
slot 11. Verify current save identity with private copies, then reproduce
approach/retreat and inspect object visibility, near clipping, culling,
depth/order and contact with adjacent surfaces. A culling fault or touching
sprite is a hypothesis, not an established cause.
Acceptance: identify the responsible path, implement a bounded correction and
verify stable phone visibility while preserving legitimate occlusion and nearby
props in relevant views and refresh rates. D17L's historical slot-11 tabletop
repair is related evidence, not proof this report has the same cause.

Accepted fix: the phone rear panel is embedded roughly 10-11 units in its wall.
A shape-verified, opaque-panel-only 16-unit depth allowance preserves its
visibility without changing raster geometry or gameplay. Build, native packet
contracts, 60/120 private routes and replay restoration checks pass within
[note 292](documentation/292-d17ac-phone-wall-depth.md)'s limits. User accepted
the fix and explicitly authorized implementation, tests and documentation
commit/push closeout on 2026-10-28.

### D17AD - Tile loading background across widescreen resolutions

**Status: Done (user-accepted; closeout authorized 2026-10-28). Related: D17U.**
User reports the background behind the giant spinning nuke loading symbol,
including menu transitions, remains 4:3 with black side bars. Inspect supplied
`screencaps/loading-4-3.png` (resolve its actual local location when selected).
Extend/tile the background without stretching its artwork, adapting to the
active resolution/aspect ratio. Preserve spinner geometry, animation timing,
menu/loading composition and Vanilla.
Acceptance: seamless non-stretched coverage at 4:3, 16:9, 16:10, ultrawide and
window resize/custom resolutions; no uncovered side bars, seams or regression
to the accepted smooth loading spinner. Screenshot inspected during implementation.

Accepted fix: guarded copies of the original tiled backdrop cover both wide
margins without stretching the art or changing the spinner. Adaptive 4:3
retains clipped copies for subsequent window growth. Build/native contracts,
fixed-aspect captures and save-recovery checks pass within
[note 293](documentation/293-d17ad-loading-background.md)'s limits.
User accepted. Implementation,
tests and documentation commit/push are authorized. No next job started.

### D17AE - Slot-11 ceiling artifact above door

**Status: Done (user-confirmed 2026-10-29; follow-up D17AL). Related: D14F, D17AG, D17AK.**
Private copy of current UI slot 11; walk backward/forward at 90. Identify ceiling geometry/render operation; stable ceiling without missing or incorrectly visible adjacent geometry.

User symptom (2026-10-29, re-created as a brand-new-game save in slot 11):
the outdoor sign's support post shows through the top of the doorframe
(research/screencaps/flickering.mp4). Cause: native painter order. The header
is a world face sorted by its farthest corner (slot 105); the post is a prop
sorted by its average depth (slot ~103), so it paints over the nearer header.
Reproduced with host near clipping disabled and in native captures.

Changes:

1. Scene depth (`near_clip.cpp`, `DNTTK_SCENE_DEPTH`, default on in
Modernized). After each world/scenery mesh draws, its own opaque ring packets
are matched to its projected corners and given true view depth through the
host-vertex channel; the drawing-chain close (`0x8001fba0`) flushes the last
mesh. Packets, ordering slots, UVs and colors are unchanged. Translucent
packets, sprites, sky, water, the first-person layer and Vanilla keep painter
order.
2. Framework (`render_replay.c`): replay workers no longer let later PGXP
metadata replace a plugin's host depth for the same vertex word, matching the
live path's precedence. Without this, 120-FPS in-between images still showed
the post. Patch exported and verified (55 files match the clean pin).
3. Reverted Sonnet's removal of the world backface cull: the retail world
renderer does call NCLIP (`0x800115e4`, `0x80011734`, `0x80011764`,
`0x80011788`). The FOV-independent guard band is kept; with it, the original
void route and the new save show an intact ceiling.

Validation: post hidden in every capture at FOV default/60/90/120, 60 and
120 FPS, standing and walking (16-frame rocks, 8-step walks); new
`ttk-near-test` contract plus near, controls, input, aim, gas, loading and
live-env suites pass; 120-FPS replay 0 misses/failures, about 5% more worker
time. Same change fixes D17AG. User confirmed the slot-11 fix in play
(2026-10-29). Known regression: embedded payphone, tracked as D17AL.
See `documentation/322-d17ae-ceiling-investigation.md`.

### D17AF - Latest slot-10 ground water disappears

**Status: Done (user-confirmed 2026-10-29: the water no longer disappears underfoot; [note 326](documentation/326-d17am3-am4-unified-default.md)). Related: D14F, D17AK.**
D17AM4 (new slot 10 save, 2026-10-29 19:38): the native water builder skips
every tile with a corner nearer than H/2 (0x8002f70c), so the tiles around
Duke never reached the clip hook. Near flags are now cleared while the eye
view is live and those tiles are clipped, depth-tested 32 units back (keeps
the channel walkway's grating over the water, as the original paints it).
Preserve latest resaved UI slot 10 without distracting blood. Slow backward/forward movement; distinguish visibility, clipping, depth, transparency and texture state. Correct water/surrounding surface relationships throughout.

Cause: GTE corner saturation on close water tiles; native water FT4 builder at
`0x8002bc18` / RA `0x8002fbb4` is independent of the mesh pipeline, so ordinary
near-clip did not intercept it. Changes: `water_clip.inc` added; hooked in
`near_clip.cpp` at line 1406. Contract tests passing (all groups). Opt-in via
`DNTTK_WATER_CLIP=1` pending gameplay validation. Remaining: gameplay verify in
slot-10, regression check in other water levels, promote from opt-in to default
after validation. Note 321: [documentation/321-d17af-water-clip.md](documentation/321-d17af-water-clip.md).

### D17AG - Slot-6 holes in wooden paneling

**Status: Done (user-confirmed 2026-10-30; earlier: selected 2026-10-29). Related: D14F, D17AE, D17AK.**
Private current UI slot 6; pan left/right at paneling above caravan/crate. Continuous correct visibility without revealing hidden surfaces.

Cause: native painter order (note 320). Fixed by the D17AE scene-depth change:
at the slot-6 load view the canopy holes present with `DNTTK_SCENE_DEPTH=0`
are gone at FOV 64, 90 and 120, 60 and 120 FPS. Turn sweeps across slots
5/6/8/10/12 show no new artifacts. Remaining: user pan playtest. See note 322.

### D17AH - Slot-8 sky glitching and popping

**Status: Done (user-confirmed 2026-10-29: the best the sky has looked; [note 326](documentation/326-d17am3-am4-unified-default.md)). Related: D14D, D17AK.**
The painter-order sky candidate (note 319) holds under unified geometry:
slot 8 clouds continuous while turning at FOV 90/120, 120 FPS. No change.
Private current UI slot 8; move/rotate. Inspect previous sky fixes and assumptions first. Stable sky plus representative other sky variants and regression checks.

Reproduction/fixture: pending inventory. Cause: unconfirmed. Changes: none at
registration. Validation: pending. Remaining: reproduction, diagnosis, correction
and appropriate visual/regression evidence; preserve player originals.

### D17AI - Slot-12 wall near pushable cube disappears

**Status: Done (user-confirmed 2026-10-30; earlier: not reproduced in D17AM4, [note 326](documentation/326-d17am3-am4-unified-default.md)). Related: D17Z, D17AA, D17AK.**
Old slot-12 fixture copy: forward, backward and turning routes past the
cube at FOV 90/120 show the wall intact in both renderers. Needs the
user's check before closing.
Private current UI slot 12; backward/forward movement. Stable wall with correct cube and surrounding depth/visibility.

Reproduction/fixture: pending inventory. Cause: unconfirmed. Changes: none at
registration. Validation: pending. Remaining: reproduction, diagnosis, correction
and appropriate visual/regression evidence; preserve player originals.

### D17AK - Shared renderer investigation and FOV quality sweep

**Status: Done (user-confirmed 2026-10-30; earlier: D17AM3 sweep is its evidence, [note 326](documentation/326-d17am3-am4-unified-default.md)). Related: D14A, D14B, D14D.**
D17AM3/AM4: all 12 slots and 21 level-select levels at FOV 64/90/120, 60/120
FPS, 16:9/4:3, first/third person, Bio Mask. Shared causes found: D20H
(host packet region after mid-frame loads) and the D17AF water rejection.
Cycle available private saves; capture and trace seams/missing surfaces/popping. Establish shared causes from evidence only, coordinate shared renderer edits, prefer principled minimal corrections. Replacement renderer is outside scope.

Reproduction/fixture: pending inventory. Cause: unconfirmed. Changes: none at
registration. Validation: pending. Remaining: reproduction, diagnosis, correction
and appropriate visual/regression evidence; preserve player originals.

Shared acceptance: previous code/config default, 90 and 120 FOV; intermediate
thresholds as needed. Projection/viewport changes require primary and contrasting
supported aspects. Preserve weapons/hands, HUD/menus, occlusion/transparency/sky,
save compatibility, Vanilla and accepted 120-Hz gameplay. Record exact fixtures,
attempt counts, comparable captures, automated and live results separately.
Unavailable fixtures and unreproduced symptoms remain explicit limitations.

### D17AL - Embedded prop contact depth (slot-12 payphone regression)

**Status: Done (user-accepted; closeout authorized 2026-10-29). Related: D17AE, D17AC.**
User slot 12 (new save, 2026-10-29): walking toward the payphone, its front
unit is missing until close, then pops in. Confirmed caused by D17AE scene
depth: with `DNTTK_SCENE_DEPTH=0` the unit shows at every step. The payphone
is embedded about 10-11 units in its wall (D17AC); the original painted it
over the wall, the host near path (props under 3072) already grants its
16-unit contact allowance, but scene depth gives distant native packets exact
depth with no allowance. Fix game-wide: scene-depth prop packets use the same
contact rules as host prop pieces (`DNTTK_PROP_CONTACT`, the verified phone
back allowance), so a prop's appearance cannot change at the handover.
Acceptance: phone stable from far to touching at FOV 64/90/120, 60 and 120
FPS; slot 11 post and slot 6 canopy stay fixed; props flush with walls do not
start showing through walls; Vanilla unchanged. Private copy of current UI
slot 12; old D17AI slot-12 fixture is kept in `recomp/analysis/d17ak/fixtures`.

Candidate: scene-depth prop packets now use the same contact allowance as
host prop pieces (one `prop_contact_shift` rule in `near_clip.cpp`, the phone
back identified by the existing D17AC shape check). Private slot-12 approach:
front unit missing in steps 0-3 with the change off, whole at every step with
it on, at FOV 64/90/120 and 60/120 FPS. Slot 11 post and slot 6 canopy
unchanged; 120-FPS replay 0 misses; near contracts pass. Developer switch
`DNTTK_SCENE_PROP_CONTACT=0`. See
[note 323](documentation/323-d17al-prop-contact-depth.md).

### D17AM - Unified host geometry path (parent)

**Status: Done (D17AM1-AM4 done; user playtest 2026-10-29). Related: D17A, D17AE, D17AK, D11B.**
Goal: every world and prop polygon is drawn by the host at every distance,
with depth, perspective texturing and the original's clipping/color/UV
rules, retiring the 1536/3072 handover and the per-case depth rules that
exist only because of it. Done when D17AM1-AM4 are done.

#### D17AM1 - Inventory and unified rule design (report first)

**Status: Done (user-approved 2026-10-29: the full recommendation, end to end; [note 324](documentation/324-d17am1-unified-geometry-design.md)).** Catalog every current threshold and special
case in `near_clip.cpp` (perspective_z/object_perspective_z handover, platform
depth, compact/pickup props, static box tops, ladders, phone back, coplanar
rank, source order and object bias, warped quads, world subdivision bypass,
scene depth, sky painter, viewmodel) with what each protects and its
evidence. Define the single rule set (contact tolerance, decal/coplanar
order, translucency, sort keys) and measure the cost of full takeover: host
packet bytes per frame against the 128 KB arena, CPU per frame, 120-FPS worker
time, on the heaviest fixtures (canal, outdoor town, club). Present for
approval before implementation.

#### D17AM2 - Implementation behind a developer switch

**Status: Done (user-accepted 2026-10-29; [note 325](documentation/325-d17am2-unified-geometry.md); developer switch `DNTTK_UNIFIED_GEOMETRY=1`).** Implement the approved path with a
developer switch to compare against the current renderer. Resize/restructure
the host packet budget safely (savestate-carried mod memory, D20C region
rules), keep replay precedence and stale-entry rules, and keep the
first-person, Bio Mask, sky and water layers unchanged.

#### D17AM3 - Regression sweep and default switch

**Status: Done (user playtest 2026-10-29, commit authorized; [note 326](documentation/326-d17am3-am4-unified-default.md)).** All private fixtures and level-select levels:
static, walk and turn routes at FOV 64/90/120, 60 and 120 FPS, 16:9 and 4:3;
embedded props, decals, blood, coplanar floors, ladders/platforms, pickups,
actors. Performance within D23 budgets. Then make it the Modernized default
and remove superseded special cases. Vanilla unchanged.

#### D17AM4 - Re-triage the remaining renderer batch

**Status: Done (user playtest 2026-10-29, commit authorized; [note 326](documentation/326-d17am3-am4-unified-default.md); follow-ups D17AN-D17AP).** Re-test D17AF (water), D17AH (sky), D17AI
(slot-12 wall near cube, old fixture copy), D20H and D17AK against the unified
path; close what it fixes and keep only genuine effect/sky/water bugs.

### D17AN - Slot-12 water showing through the bridge deck

**Status: Done (user-confirmed 2026-10-30, [note 327](documentation/327-d17an-ao-ap-renderer-followups.md)). Related: D17AF, D17AM.**
Cause: water tiles kept painter order; a tile under the bridge sorted nearer
than the deck. Fix: with unified geometry every water tile is depth-tested at
its surface 32 units deep (the D17AF rule); a tile taken only for depth
leaves the 48 KB far reserve to near meshes, else stays native (canal).
Bridge clean in capture; contracts, 33-scene A/B, routes and timing pass.
User (Family Jewels, new UI slot 12, 22:23): the water texture clips through
the ground texture of the bridge, especially at the start of the bridge.
Private copy: `recomp/analysis/d17am3/playtest-fixture` (hashes in
`playtest-originals.sha256`). Check the D17AM4 near-tile water depth and the
native water painter order against the deck; Vanilla unchanged.

### D17AO - Slot-11 ceiling hole showing the sky

**Status: Canceled - user decision 2026-11-03: no action required (2026-10-30: authored level gap, acknowledged, deferred) (diagnosed 2026-10-30, [note 327](documentation/327-d17an-ao-ap-renderer-followups.md)). Related: D17AM, D17AH.**
Not a renderer regression: the wedge appears in unified, earlier and native
renderers and in the pre-afd4ad6 build. A trace shows an authored gap: two
room meshes (`0x80192f94`, `0x801bb994`) leave a lens-shaped strip open in
the ceiling and the sky dome shows through. The original camera evidently
never sees it; the independent camera does. Options: leave as authored, a
level-data patch for this spot, or a generic gap-sealing rule.
User (Family Jewels, new UI slot 11, 22:21): a hole in the ceiling of this
area shows the sky, most visibly when jumping; never seen before. Compare
with `DNTTK_UNIFIED_GEOMETRY=0` and the original renderer (clip-rectangle
cull, far silhouettes, downgrades) before changing anything. Same private copy.

### D17AP - Slot-9 grave-dig soil corners flashing again

**Status: Done (user-confirmed 2026-10-30, [note 327](documentation/327-d17an-ao-ap-renderer-followups.md)). Related: D17X, D17AM.**
Cause: unified geometry drew a warped quad wholly on screen as one packet
with no depth plane, bypassing D17X. Fix: warped quads are drawn as their two
native halves with per-triangle plane depth. Notches gone in the pan capture.
User (Old West, new UI slot 9): the corners of the dug grave's dirt flash when
panning, as in D17X (accepted 2026-10-22), now with unified geometry. Read
D17X first; likely coplanar or contact depth between the soil and the ground.
Same private copy.

### D17AQ - Slot-10 jetpack height: level sections pop in and out

**Status: Done (user closed 2026-11-01; B max limit, A open sky (Classic), dormant enemies, load crackle fix; [note 335](documentation/335-d17aq-draw-reach-report.md)). Dependencies: D17AM, D14F.** Opened 2026-10-30
from the user's playtest: in UI slot 10 (saved 2026-10-30 12:24) Duke hovers
high above the level with the jetpack; turning left and right makes parts of
the level appear and disappear, a little at a time. The user asks whether this
is an original PlayStation drawing limit. Measured during D23G: slot 10 holds
120 presents/s at 0.66 of the emulation thread, so it is not a performance
problem; a still from the save shows the center drawn and both sides empty.
Report first: identify whether the game's room/portal visibility, its view
cone or the widescreen portal bounds decide what is skipped at this height,
compare Vanilla 4:3 and Modernized FOV 60/90 from the same private save, and
say what a game-wide fix would involve before implementing anything.
Acceptance (report): cause identified with evidence and a proposed fix the
user approves.

**User follow-up (2026-10-30).** Slot 10 still shows the same reach. Because
Modernized now shows so much more, enemies visibly come into existence only as
Duke gets close (Necros on the long moat stretch). From one end of the long
moat (UI slot 2) the far end is completely black: the level does not draw it.
Include in the report: the far-end cutoff in slot 2 (draw-distance limit,
room/portal visibility or fog), and the enemy activation/spawn distance versus
the now-visible range, with what extending each would cost (frame rate
included, given D23G).

**Work log 2026-10-30 - report ([note 335](documentation/335-d17aq-draw-reach-report.md)).**
Private copies of UI slots 10 and 2 (both level 6), offscreen, player files
hash-checked. Slot 10: Duke hovers at Y -1898 in sky room 1, above the moat
walls (tops near Y 1000). The original portal walk lists neighbors only
through portals and clips them to the portal rectangles, so sky rooms seen
over the walls are never drawn and portal rooms are cut mid-screen and drop
out as Duke turns. Same at FOV 60, 90 and 4:3; Vanilla reaches the same
height and shows the same void. A removed developer experiment listing every
sky room made the view whole (thread 0.66 to 0.82 at 120 Hz, ring peak 64540
to 115872 of 139744); the remaining black is authored void. Slot 2: the moat
end is 50000-63000 away, past the Extended limit 51104; at the GTE maximum
65535 it appears, cost within noise. Enemies: the spawn/despawn radius is the
original mesh far limit (25552 in level 6, set at load at `0x800da474`; cap
12 live of 51 spawners), so they spawn in view under Extended draw distance.
Proposed (Modernized Extended only): A render-only open-sky visibility, B
limit to 65535, C1 spawn radius to the Extended limit with despawn
hysteresis (gameplay change) or C2 fade-in. No player code changed; the
player executable is byte-identical. Next: user picks which fixes to build.

**Work log 2026-10-30 - B, A, C1 implemented (Needs playtest).** The user approved
the recommendation. Modernized Extended only:
B raises the room/mesh limit to 0xffff in every level; A opens sky rooms to
the whole view (or appends them) while the camera is in a sky room and Duke
can see them over the camera room's walls (mesh-piece bounds sight test);
C1 adds entry hook `0x80099164` (regenerated, codegen hash unchanged) so
enemies spawn out to the extended limit and are removed 4096 beyond it, with
exact distance and no game variable written. Native controls (117 PASS, new
D17AQ groups), near, input and profile tests pass; 12-slot sweep shows no
lost geometry; Vanilla unchanged. Cost at 120 Hz/150%: slot 10 hover 30 to 22
game frames/s (open sky shows 4-8 more rooms), slot 2 ground 30.2 to about 28;
presents stay 120. Level cap (12 in level 6) now fills at once with distant
enemies. Playtest: slots 10 and 2, outdoor levels, combat feel.

**Work log 2026-10-30 - C1 withdrawn; dormant enemies (Needs playtest).** User:
C1 changed the flow; wants Duke 3D behavior (present, no reaction until near
or shot) and reported a very slow slot-12 load. C1 removed. New
`enemy_reach.inc` (hooks `0x80099164`, `0x80099530`, `0x80025944`,
`0x800632b8`, `0x8006cefc`): spawn to the extended limit and remove 4096
beyond it with the original cap and replacement; beyond the original radius a
spawned enemy's class controller is skipped (class 0 for that call only)
until it is hurt; post-load heal from the type table. Distant enemies stayed
still in slot 2, a hurt one woke, live never exceeded the cap in 12 slots,
cost about 0.2 game frames/s. Slot 12 loads in about 21 ms here; the user's
log has no slot-12 load and host checks found no contention, so cause
unknown; asked the user how it was loaded.

**Work log 2026-10-30 - slot 10 slowdown (Needs playtest).** User corrected
the slow slot to 10. Cause: open sky at hover, 30 to 23.6 game frames/s at
the player's settings (game runs slow). Fixed in three steps: rectangles of
the seen pieces only, a null mesh to the original world routine when the host
takes every face (all scenes), and the object pass back on the portal walk's
list (new hook `0x800374cc`): 28.1 at hover, slot 2 at parity (30.1). Tests
and a 12-slot sweep pass (note 335, revision 3).

**Work log 2026-11-01 - slot 10 load crackle (Needs playtest).** The user asked
for attention to the audio crackle when loading this save. Their 17:31 session
loaded slot 10 and logged the emulation behind real time (46 frames/s) and a
step to every 2nd refresh; the host was idle (load 0.37, Timeshift's 17:00 run
had ended, no memory or I/O pressure). Reproduced offscreen at the player's
settings (180 Hz, 4x, CPU 150%, Polymorph): after the load the vista ran at
44-50 fields/s and the 180 ms audio ring ran dry (5374 dry pulls in about
1 s) inside the 3 s after a load that the governor does not judge (D17AR3
part 4); the step down came only after it. Fix (Modernized only, our code,
no framework change): `overclock_lease` reads the ring through
`psx_audio_out_stats`; once the ring has filled since the last load or
gap, a fall under half its target sheds one present step at once
(`replay_audio_low`, `audio_sheds` in `render_replay`), the settle window
included; a further step waits 1.5 s and needs a lower ring. Slot 10: 0
dry pulls in three load runs and a turning run (ring low 78-88 ms, game
back to 60). Slot 2 also sheds once after its load and avoids continuous
crackle: with shedding off it runs 41-51 fields/s at 180. The other 10
fixture slots: no shed, no dry pull, about 175-184 presents/s. Vanilla
unchanged (no governor line, no dry pull). `ttk-input-test`,
`ttk-near-test`, `ttk-controls-test` (119 PASS; two stubs added) and
`test_auto_frame_rate.py` pass. Note 335 revision 4. Not addressed: the
vista still runs at 90 presents/s at 180 on this machine (D17AR5 had held
180 there; not re-measured against that build).
User follow-up: right after the load it stutters, then is fine. Measured
(three loads per session, slot 10, 180 Hz): every load draws its first 3-5
game frames on the emulation thread (12-24 ms of host world pass each, 47-113
ms frames) until the first post-load worker redraw exists; then the 180 Hz
redraw feed on the same thread keeps the vista under 60 fields/s until the
step down (about 1 s). Engaging redraw-only after 2 instead of 8 redraws
changed nothing measurable (the first redraw is what is waited for) and was
reverted. Moving the redraw feed off the emulation thread is the change that
would remove both; not started, awaiting the user's choice.

**Work log 2026-11-01 - crackle check revised (Needs playtest).** User:
crackle unchanged. Their 18:22 log: the slot-2 load stepped down only by the
old slow-second rule at 35.8 frames/s, no `audio running low`. Cause: the
check armed only once the ring had refilled to 90% after the load, and a
start that slow never refills it. Now it also arms 0.5 s after a load or
gap, sheds under a third of the target (60 ms; UI slot 5 dipped to 94 ms
without running dry), and a second step waits 0.75 s and needs the ring
still falling. Emulating the slower start (CPU 200%): dry pulls about 7800
to 0-1255 per load, two steps. Player settings: slot 10 0 dry pulls in 3 of
4 loads (566 in one); 15-load sweep of all fixture slots, others 0; UI slot
5 stepped once at 45 ms (near-dry). Native tests (119 PASS) and
`test_auto_frame_rate.py` pass. The remaining slow first second needs
D17AW.
User retest (18:51 log, video): crackle not gone, perhaps
slightly better. The log shows the revised check acting (shed at 29 ms after the
first load, 35 ms after the second); a 180 probe failed and the second load
went to every 3rd refresh (72 presents/s over the minute). The session was
being screen-recorded, which also loads the machine. Distant black areas
in the same video are recorded as D17AX.

**2026-11-01 user report (during the D17AX revision playtest, slot 10).**
No slowdowns, no crackle, stable. The Revision 4b crackle check was in
that build and is committed with D17AX. Status left as Needs playtest for
the user to close.

**2026-11-01 closed.** After D17AW (render thread) was accepted, the user
closed D17AQ. The user reported no crackle on the D17AX and D17AW builds;
their D17AW session log shows one audio-low step at the load and 180
presents/s afterwards. D17AQ is Done. Retained: the slow first second after
loading the slot 10 vista (both builds about 45 fields/s, D17AW note 353).

### D17AR - Host-owned world visibility (parent)

**Status: Done (D17AR1-AR4 done 2026-11-01). Dependencies: D17AM, D17AQ.** Goal: the host owns world
visibility. Each level's room geometry is read from the game's own data once,
kept host-side in world space, and drawn by frustum, distance and depth from
the real camera every frame, independent of the portal walk and its
rectangles. The game keeps all simulation: Duke, enemies, props, doors,
pickups, effects. Expected to remove portal pop-in and edge cut-offs in every
level, and to recover the guest cost of the original room walk. Vanilla
unchanged. Done when D17AR1-AR4 are done.

#### D17AR1 - Inventory, data-format verification and design (report first)

**Status: Done (design user-approved 2026-10-30; [note 336](documentation/336-d17ar1-host-visibility-design.md)).**
Work log 2026-10-30: verified on slot 2 (level 6) that world vertices are
room min + (1024*b0, 128*b1, 1024*b2) and the room transform is
R * (room min - eye) (134 traced meshes, max error 2.8); the 120 Hz redraws
re-run the composition through the same hooks. Design: host world cache and
pass reusing the D17AM emission with a synthesized GTE state, guard-banded
frustum, room-graph and over-wall selection, props/objects fed the host list,
game room walk emptied. Five proofs gate D17AR2. Approved; D17AR2 starts in a
fresh session. D17AS (water triangle) deferred by the user.
Original scope: Verify against the live game: room/piece/mesh
formats and the exact room transform, per-room and per-vertex lighting and
color tables, fog, texture and animated-texture lookup, transparency and
water, special pieces (sky rooms, mirrors, moving or hidden geometry, secret
areas, level overlays), what the room walk does besides drawing (state the
props/actors and object passes depend on), late-camera redraw interaction,
and the cost model (host draw vs the guest room walk). Present the design and
the stages for approval before implementation.

#### D17AR2 - Implementation behind a developer switch

**Status: Done (closed 2026-11-03; visual playtest passed 2026-10-30; performance carried to D17AR3; [note 337](documentation/337-d17ar2-host-visibility.md)).**
Work log 2026-10-30: host world pass behind `DNTTK_HOST_VISIBILITY=1`
(default off; developer console `hostvis on|off`). At the room walk the host
selects rooms (host portal walk with a 15% guard band, sky rooms over the
walls, plus every game-listed room) and pieces, and draws them through the
D17AM emission with the walk's GTE/context state; the game's walk keeps only
pieces the frame budget sends back; props get the host list, the object pass
the game's. Proofs: 84 matched views over all 21 selectable levels, 81 within
animation noise, the rest an explosion and newly drawn far geometry; the slot-10
jetpack pop-in and the castle cut-off are filled. No world piece data changes
in any level; single walk/camera-render caller on the disc; no refusals,
props list at most 15. Fixed during the sweep: portal corners are a 2x2 grid
(level 21 lost a room). Cost: about 4-5% fewer game frames/s at 120 Hz in the
moat views (drawing about 2.6 ms a frame; the expected guest saving was mostly
already taken by D17AQ). Level 28: draw-distance limits refused, host pass
never engages. Remaining for D17AR3: performance, level 28, FOV/aspect/view
modes and routes.
Work log 2026-10-30 (revision 2, after the user's review and live session):
far-end holes were distant pieces the frame budget sent back to the original
renderer (drawn black; 24-37% of host pieces). Host pieces now draw nearest
first and leave only a measured props/actors share; host frames drop the far
reserve for props; the rectangle test is on for host pieces; the host packet
arena is two 256 KB regions (about 350 KB a frame, same allocation, savestate
mirror tagged for both layouts). Pieces handed back 0 at both fixtures, no
prop fallbacks, 84-view sweep clean, Bio Mask and savestates checked. 120 Hz:
slot 10 29.35 off / 28.35 on, slot 2 29.2 / 29.25 game frames/s (28.0 and
28.5 before the job).
Work log 2026-10-30 (revision 3): user playtest saw no change. At `auto`
(120 Hz) most frames are redraw-worker frames, and `hostvis on` reached only
the main process (the launch had no environment switch). The switch now rides
in RenderState to the workers; 120 Hz console-toggle comparisons show the
moat's far end filled and the slot-10 castle wall continuous.
Playtest 2026-10-30 (revision 3, `hostvis on` reaching all four processes):
the user found it visually right, with nothing popping in and out of
existence any more, but performance needing much work to be smooth: the
right direction. Counters: about 312000 host pieces,
none handed back, no fallbacks; 75-90 presents/s most minutes with brief
emulation-behind drops (also with the switch off; main thread at 100% of a
core, no host contention). Open: smoothness (D17AR3); the user's launch with
`DNTTK_HOST_VISIBILITY=1` did not reach the game's environment (to check).

#### D17AR3 - Regression sweep, performance and default switch

**Status: Done (closed 2026-11-03; parts 1-2 accepted 2026-10-30; part 3, default
switch, level 28, regression sweep and its revision 2, accepted 2026-10-31;
part 4, AUTO at the display's full refresh, accepted 2026-10-31, [note 341](documentation/341-d17ar3-auto-full-refresh.md);
renderer named Polymorph; [note 338](documentation/338-d17ar3-host-visibility-performance.md),
[note 339](documentation/339-d17ar3-redraw-only-live-frames.md),
[note 340](documentation/340-d17ar3-host-visibility-default.md)).**
User priority after the D17AR2 playtest: make host
visibility silky smooth at 120 Hz (slot 10 and the moat dip to every second
refresh). Also: level 28 never engages; check why the user's
`DNTTK_HOST_VISIBILITY=1` launch did not reach the game's environment. All private fixtures and level-select levels, static/walk/
turn/jetpack routes, FOV 60/90/120, 4:3 and 16:9, 60 and 120 Hz.
Work log 2026-10-30 (part 1, performance): at slot 10 most redraws were
dropped (their GP0 record overflowed 192K words: 8% while turning, all of them
at the loaded view, where the screen repeated the live 30 fps image). Redraw
buffer 1M words; precise vertices in the GPU DMA aperture indexed directly
instead of a probed hash (the emulation thread's largest single cost); world
coplanar pairs cached per mesh (host piece 48 to 30 us); no unused mesh copy;
cached environment switches. Checks: coplanar cache 0 differences in 67,735
meshes, direct table identical over 46 million lookups, D17AR2 84-view sweep
unchanged, `ttk-near-test` passes, patch re-exported. Same conditions against
the accepted D17AR2 build (120 Hz, scale 4, turning, seconds at full rate of
24): slot 10 host on 10 to 21 (failed redraws 574 to 0, present p95 15.5 to
9.2 ms), slot 2 host on 3 to 21, host off 20 to 24 and 12 to 20. Standing in
the heaviest views (slot 10 loaded view, parts of slot 2) still falls to every
second refresh: the emulation thread needs 110-128% of a core there. A
throwaway experiment that skipped the live frame's host world and GPU drawing
(at 120 Hz every present is a redraw) reached full rate there (slot 10 60.0
fields/s from about 47); making that real is a design change awaiting the
user's decision. `run.py` passes `DNTTK_HOST_VISIBILITY` through (all four
processes log on); the user's earlier launch could not be reproduced.
Playtest 2026-10-30 (part 1): quality improved with the large performance
gain, and the heavy slot 2 save now plays smoothly. Part 1 accepted and committed. Next
(part 2): redraw-only live frames (note 338, last section), then seeing how far
the renderer can be pushed. The user also wants the renderer
named: the in-game renderer choice will be Classic and our renderer (name to
come from the user; EDuke32's are classic, Polymost and Polymer).
Work log 2026-10-30 (part 2, redraw-only live frames, Needs playtest): at 120
Hz an engaged live gameplay frame keeps its host world selection but emits no
pieces, and the GPU DMA lists it sends after its flip drop their drawing
primitives (state, uploads, copies and DMA timing unchanged); the presenter
never shows that image (keeps the screen; thumbnails from the last redraw).
Engaged after 8 redraw presents in a row, only in gameplay with the late
camera and live workers; 3 misses in a row, a failed redraw or a savestate
load draw again; never at 60 Hz, Vanilla, menus, pause, loading, split screen.
TTK sends each frame as about 9 lists chained after the flip, so the flip is
the frame boundary. `DNTTK_REDRAW_ONLY=0` / console `redrawonly off`
(developer); `PSX_LIVE_SKIP_CANARY=1` check. Canary over all 10 fixture slots,
pause, thumbnail, save/load: no stale pixel shown; an early garbled-texture
frame after loads (re-presenting a cache entry) fixed by not swapping. Same
build off/on, 120 Hz, scale 4, seconds at full rate of 24, host visibility on:
slot 10 turning 20 to 24, standing at the loaded view 1 to 24 (p95 26.7 to 8.8
ms), slot 2 turning 11 to 24, standing 20 to 24; host off slot 2 20 to 24.
Forced full rate: slot 10 loaded view 47.7 to 60.0 fields/s. `ttk-near-test`
passes; patch re-exported and verified. Not automated: pause resume,
inventory, level changes, split screen (playtest).
Playtest 2026-10-30 (part 2): very smooth. Part 2 accepted
and committed. D17AR3 continues: host visibility default switch, level 28, the
full regression sweep, then pushing the renderer further and naming it.
Work log 2026-10-30 (part 3, Needs playtest): host world visibility is on by
default in Modernized (Extended draw distance, unified geometry, near path
live); `DNTTK_HOST_VISIBILITY=0` (developer) turns it off, console `hostvis`
still overrides. Level 28: its own alternate room limit is 69511, past
0xffff, and the draw-distance check refused it every frame; now accepted and
kept as the game sets it, so the extended limits and the host pass run there
(about 61 host pieces a frame, none handed back). Sweep: 21 levels x 5 views x
5 configurations (FOV 60/90/120, 4:3 and 16:9, first and third person, 60 Hz
matched host off/on/off): engaged in all 525 views, no refusals, no pieces
handed back, no piece data changes; the 8 views above noise are gameplay
events and animation, checked by eye. Fixture routes (10 slots, still/turn/
walk, scale 4, default build, no environment): 120 Hz 180 of 180 seconds at
full rate (same as host off), 60 Hz all engaged, 120 Hz FOV 120 4:3 180 of
180 (one route without host frames: Duke killed, death camera at 4:3 uses the
game's walk); redraw-only engaged in every 120 Hz route. Vanilla: no
draw-distance or host frames. `ttk-near-test`, `ttk-input-test` pass; no
framework changes. Seen, not visibility: level 28 sky drawn as a box with
black around it in some views (host off the same).
Playtest 2026-10-31 (part 3): performance and visuals good, with
regressions: muzzle-flash light stuck on the ground (slot 12), the slot-4
club garbled, slow and then halted (GP0 0x1F). Work log 2026-10-31 (revision
2, Needs playtest): the club failure dates from D17AR2's two-region packet
arena (same with every switch off; fine before D17AR2): in the club three
passes a frame each started a new region, so the frame overwrote its own
packets. Now the first reset after a flip picks the frame's region and later
ones append (carried to the workers). The stuck light: a redraw-only live
frame drew no pieces, so the renderer's vertex light-mark clear never ran in
live RAM; it now applies that clear to its selected pieces. Club at 120 Hz
scale 4: 16 of 16 seconds at full rate, drawn correctly; light clears after
firing. Canary, level sweep, 120 Hz routes and `ttk-near-test` clean. Note
340.
Playtest 2026-10-31 (part 3, revision 2): accepted. The user reported no issue
with the club or the muzzle flash, the club back room correct, and no sign
of slowdown in slot 10 at jetpack height. D17AR3
continues: pushing the renderer further and naming it.
Closeout 2026-10-31: part 3 committed and pushed (`49085e8`). The user named
the renderer **Polymorph** (the n-space engine morphed far beyond its 1998
bounds) and chose full 180 Hz as the push, then left AUTO to the agent, with
the widest monitor compatibility as the goal.
Work log 2026-10-31 (part 4, accepted the same day): the player's 180 Hz display
had AUTO at 90 (D17S `refresh / ceil(refresh / 120)`). AUTO now gives every
refresh up to 240 Hz its own picture (an even fraction above: 360 -> 180);
the existing governor drops evenly to every 2nd or 3rd refresh where a scene
cannot keep up. Savestate loads no longer count as emulation behind for 3 s;
after stepping down, the governor retries the faster rate only when the
redraws are clearly cheaper (under 75% of the cost at the step down) or after
30 clean seconds, and a failed retry returns after one slow second. Results
(fixture routes, scale 4): final build 120 Hz 120 of 120 route seconds at full rate, 180 Hz 115 of 120 (only slot 10's vista); 144 and 165 full everywhere but slot 10's jetpack
vista standing; 180 full except that vista (steps to 90, sometimes 60);
240 full in 7 of 10 slots, the rest stepping to about 120. Cause in the vista
(perf): drawing finished worker redraws into the GL renderer takes 46% of the
main thread (3.5 ms a redraw), mostly per-primitive batcher work; workers,
scale and GPU are not limits. That is D17AR5. Tests: auto-rate, profile,
`ttk-near-test`, `ttk-input-test`, `ttk-controls-test` pass; patch
re-exported and verified. Note 341.

#### D17AR4 - Retire superseded portal patches

**Status: Done (user-accepted 2026-11-01; closeout authorized; [note 344](documentation/344-d17ar4-portal-patches.md)).** D17AQ open sky, D17P/D17Y portal widening and similar
rules, once host visibility covers them. User decision 2026-11-01: keep them
for the Classic renderer; Polymorph must not depend on them.
Work log 2026-11-01 (Needs playtest): the three rules already ran only on
frames the host pass did not draw, but Polymorph's over-the-walls selection
read the Classic switch `DNTTK_OPEN_SKY`, and Polymorph did not cover D17Y:
third person in the slot-8 castle jump (wall view), room 22's rectangle top
fell to -33 and the tower tops showed sky, as in Classic with the rule off.
Now one predicate (`upper_edge_open`) serves Classic's rule and the host
portal walk, which gives that direct neighbor the camera room's top;
`DNTTK_OPEN_SKY` is Classic-only; Classic code is labeled. Developer audit
`DNTTK_HOST_VIS_AUDIT=1` compares Classic's rectangles with the host's each
frame: open tops past the host 35 of 447 before, 0 after; only the 2-pixel
margin remains (exact face tests make it unnecessary; subway clean).
Matched routes (Polymorph / Classic / Classic rules off): jetpack moat castle
whole / whole / cut; subway clean / clean / dark outline; castle tower tops
drawn / drawn / sky; also at 120 Hz. 21-level sweep: no refusals or pieces
handed back, 83 of 84 views within noise, one an enemy's muzzle flash.
`ttk-near-test`, `ttk-input-test` pass; `ttk-controls-test` stops at the
existing `movement_ready()` assertion. No framework changes. Note 344.
Playtest 2026-11-01 (slot 8 replaced at the user's request with the D17Y
castle copy; their push/pull save backed up under `recomp/saves/backups/`):
third-person castle jump in Polymorph and Classic, logs clean. User accepted.
Committed and pushed.

#### D17AR5 - Polymorph: cheaper redraw feed for 180 Hz in the heaviest views

**Status: Done (user-accepted 2026-10-31; closeout authorized).** Slot 10's jetpack vista falls to half the refresh at 180
Hz: each finished worker redraw costs the main thread about 3.5 ms to draw
into the GL renderer (46% of the thread; textured quad path, command
dispatch, batch flushes, widescreen helpers; note 341 profile). Goal: about a
third cheaper, or the feed off the emulation thread, so the vista holds 180
with game speed at 60. Measure with `recomp/analysis/d17ar3p5/` probes.
Work log 2026-10-31 (Needs playtest): the feed had no single hot spot; it
repeated small costs for about 46,000 GP0 words and 7,600 triangles a redraw.
Exact framework changes (same pictures, less work): recorded GP0 runs go in as
whole commands instead of word by word; display info, the native-4:3
classifier and the sprite-tag lookup are answered once while their inputs
cannot change; the widescreen census ring records live primitives only;
textured vertices are 56 bytes instead of 88 (small integers as
non-normalized integers, shader unchanged); a redraw session saves the 1 MB
CPU VRAM array only when something writes it. Slot 10's vista standing at 180
(scale 4, shedding off, three alternating pairs): main thread per redraw 4.0
-> 3.07 ms (24% lower; feed alone 20%), game 43.5 -> 59.1 fields/s, 158 ->
179 presents/s. Default governor: two long holds kept 180 every interval
(75 s, 45 s) at game 60; the governed route held 180 standing and turning in
4 of 5 runs (one stepped to 90 at 57.0 frames/s just after the load). Margin
over the governor's 57 line is about 1-3 frames/s with the desktop busy.
Route sweep: 120 Hz 120 of 120 seconds full; 180 Hz 111 of 120 (part 4 build
the same evening: 92 of 120). Vanilla renders normally. `ttk-near-test`,
`ttk-input-test`, `test_auto_frame_rate.py` pass; `ttk-controls-test` gets
its missing `live_frame_redraw_only` stub and then stops at an existing
`movement_ready()` assertion that the part 4 executable fails too. Patch
re-exported and verified. Not moved off the emulation thread. Note 342.
Playtest 2026-10-31: accepted. Committed and pushed.

#### D17AR6 - Renderer choice in OPTIONS: Classic and Polymorph

**Status: Done (user-accepted 2026-11-01; closeout authorized).** The user named our renderer Polymorph (2026-10-31). Offer
Classic (the original renderer) and Polymorph in OPTIONS > DISPLAY and the
launcher, mapping to the existing switches (host visibility, unified
geometry, near path, redraw-only); Vanilla stays Classic.
Work log 2026-10-31 (Needs playtest): OPTIONS > DISPLAY has RENDERER:
POLYMORPH / CLASSIC (next launch); the launcher has `--world-renderer
polymorph|classic` (profile field `world_renderer`, default polymorph).
Classic turns off unified geometry, host visibility and redraw-only (developer
values still win). The near path stays on: with it off, first person broke
(D36 arms changed, close walls vanished in slot 10), while with it on Classic
first person matched Polymorph in nine views. Vanilla sets none of the
switches and is unchanged. The ADVANCED OpenGL / software row is renamed
BACKEND. Real-key round trip (confirm CLASSIC, quit, relaunch): host frames 0,
unified off, redraw-only off, near on; back to Polymorph with the flag. Profile
tests (112), `ttk-near-test`, `ttk-input-test`, `test_auto_frame_rate` pass.
No framework changes. Not live (a later option). Note 343.
Accepted 2026-11-01. User accepted. Committed and pushed.

### D17AS - Slot-2 moat: large dark triangle in or under the water

**Status: Done - closed as original level design (user decision 2026-11-01: option 1, leave as authored; no fix planned; [note 347](documentation/347-d17as-moat-stray-triangle.md)). Dependencies: D17AM.**
Work log 2026-11-01: reproduced from the clip's route (wade forward, dive,
turn) on a private fixture copy. Identical with the default, earlier,
native (`DNTTK_NEAR_CLIP=0`), host-visibility-off and water switches off, so
not a renderer regression. Both symptoms are one face, `0x8018dd5c` of room
mesh `0x8018dad0`, drawn by the game's room walk: a lone triangle hanging
from the water surface on the channel's west wall to 2048 units deep across
the channel, in the plane where this room meets the next. It shares its deep
corner with no other face, and the next room continues the channel through
that plane, so it closes nothing. The user's theory holds; same class as
D17AO. Recommendation: leave as authored (or one small level-data job for
D17AO and D17AS together). No code changed.
User decision 2026-11-01: option 1. The triangle is part of the original
level design; it stays as authored and the job is closed with no fix planned.
Original report: User clip
`research/screencaps/triangle.mp4` (17.9 s, 60 fps, 1456x820): around 1.5 s
a large sharp-edged dark triangle covers the moat floor while Duke stands in
the water, and around 7-9 s a dark vertical wedge crosses the center of the
view underwater. Not reproduced by a scripted look-down/turn route from slot
2 (the dark region there was close textured rock, identical with D17AQ off).
Not known whether it predates D17AQ. Next: reproduce from the clip's route
(wade into deeper water and dive), compare with D17AQ off and with
`DNTTK_UNIFIED_GEOMETRY=0`, and trace the triangle's source.

### D17AT - Ground decals and small props stable on any surface

**Status: Done (user-accepted 2026-11-01). Design approved by the user 2026-11-01 (the
recommended three-stage fix; water option A)
([note 348](documentation/348-d17at-decal-stability-report.md)). Dependencies: D17AM, D17K.** User: the shells
on the ground in slot 12 (file 11, medieval canal) clip in and out as the
water texture animates; ground blood in slot 11 (file 10) pops in and out
when walking left and right over it; the blood in slot 7 (file 6, Family
Jewels castle tower, across the jump) flickers. The renderer must own this
and never show the problem. D17K fixed one
case (floor ordering key); this is the general rule. Find for each case which
path draws the decal or prop (game OT, host world pass, scene depth), where
it is coplanar or nearly so with the surface under it, and what decides the
order frame to frame (animated water texture swaps, host depth, OT slot). Then
design one host rule that keeps a decal or small prop lying on a surface
drawn over it at every distance, angle and frame rate, in every level, without
showing it through walls. Private copies of the three saves; verify at 60 and
120 Hz.

**2026-11-01 report (note 348).** All three reproduced offscreen on private
copies. Blood is a per-frame decal queue (`0x8009b7fc` queues,
`0x8009b1c0` draws) that the host never took over: native painter-only
packets over host floors with depth, so a floor polygon the original sorts
nearer cuts the blood (also with the game's own packets: not a Polymorph
regression). Slot-12 shells: the shell-box prop lies 15 above to 140 below
the water plane; host water writes depth (D17AN, 32-unit push) on its
non-transparent texels, so the cut follows the animated texture; with
`DNTTK_WATER_DEPTH=0` the boxes are whole. Proposed rule: decals as host
geometry with plane depth and a distance-scaled contact allowance (D17AT2);
water tested but not written via a small framework depth mode (D17AT3);
sweep (D17AT4). No code changed.

**2026-11-01 implementation (Needs playtest; note 348).** Correction: the
blood is not the sprite queue but small flat meshes from the small-model
renderer `0x8002e02c`. D17AT2: new hooks `0x8002D848`/`0x8002BD48`
(regenerated C, codegen hash unchanged); each model is re-projected and
checked against the game's records, near flags cleared, and every face is
drawn as a host prop polygon (plane depth, two-unit contact allowance, game
slot and material) with its native packet emptied (`model_depth.inc`,
`DNTTK_MODEL_DEPTH=0` to compare). D17AT3: framework
`psx_mod_gpu_host_vertex_test_only` (patch exported, verified on a clean pin);
water tiles test depth without writing it (`DNTTK_WATER_WRITE=1` to compare).
Offscreen: slot-12 shell boxes whole in every frame, slot-11 pool identical
frame to frame (it now ends at a 128-unit step it used to spread over), slot-7
ledge blood host-drawn; moat, bridge and grating regressions clean; 120 Hz no
replay failures; no measurable cost at 180; Vanilla untouched;
`ttk-near-test` PASS with new contracts. Python suite has one pre-existing
failure (`test_primitive_trace`, same at HEAD). Player check at 180 Hz needed.

**2026-11-01 follow-up D17AT5 (Needs playtest; note 348).** User: the
shimmer is only where blood blobs overlap. Measured z-fighting between blobs of
one pool (depth winner changed 5x more often than edge motion explains). Flat
small models are now decals: depth-only pass 2 units up (new framework mode
`psx_mod_gpu_host_vertex_depth_only`) and a test-only color pass 6 units up,
so blobs keep the game's painter order among themselves while floors and
nearer walls still resolve by depth. No measurable cost at 180. Blob parts
that run under a wall stay cut (deliberate). Compare: `DNTTK_DECAL_LIFT=0`.

**2026-11-01 follow-up D17AT6 (Needs playtest; note 348).** User: blood
disappears at the sides of the view when turning. Cause: the blood-object
draw (`0x800a2690`) tests the room bitset the game's portal walk fills, while
Polymorph shows more rooms than that walk lists; a pool in such a room was
skipped whole (434-840 draws per turning route on the user's save). Fix: a new
hook sets the room bit for that one object's test when the host showed the
room, cleared before anything else runs. Decal offsets are now depth scales
(robust where a shifted plane fell back). The game's screen cull was ruled
out (redraws use the late camera) and left as is. No measurable cost at 180.

**2026-11-01 follow-up D17AT7-9 (Needs playtest; note 348).** From the
user's clip `bloody.mp4`: blood vanishing at the view edges came from two game
culls sized for the 4:3 view (a side cull at about half-width 341 against 480,
and an oversize-face cull of 120000 in the facing test), now bypassed for
live blood models with the host clipping and testing facing in view space;
the remaining shimmer came from blob order following view depth, which
changes while turning; decals now sort by straight-line distance, so turning
never reorders them (measured winner changes at fixed points: 1631 to 831,
with 802 explained by edge motion alone). Compare: `DNTTK_MODEL_SIDE_CULL=1`,
`DNTTK_DECAL_SLOT=0`.

**2026-11-01 follow-up D17AT10 (Needs playtest; note 348).** User clip
`Video_2026-11-01_12-31-22.mp4`: edges fixed, harsh flicker while turning.
Single-image dropouts of wall splats that sit up to ~2 units inside their
wall, introduced by D17AT9's distance slots (the wall could be drawn after
the splat). The decal depth pass now writes 4 units up (was 2), so the order
no longer matters; no dropouts in 15 fast-turn runs, blob order still stable.

**2026-11-01 follow-up D17AT11 (Needs playtest; note 348).** User clip
`Video_2026-11-01_12-57-03.mp4`: much more stable, nothing
disappearing; minimal glitching left where splats meet surfaces. Each blood
model's translation was truncated to whole units by the game, so its plane
jittered by up to a unit per frame; the host now places blood models with
the exact translation (object and camera positions through the camera
matrix). No dropouts, order stable, no measurable cost.

**2026-11-01 follow-up D17AT12 (Needs playtest; note 348).** User: blobs
still swap which is on top while panning (all three saves). Blobs crossed
distance-slot boundaries as the eye moved (about 7% of comparisons). All
blood decals now share one ordering slot, so their order is always the
game's object order. A ranked depth rule was tried and left off.

**2026-11-01 accepted and closed.** User accepted, while noting it was not
perfect: slot 7 no longer showed issues, but slots 11 and 12 showed a very
slight shimmer. Remaining shimmer moved to D17AU.

### D17AU - Polymorph decals: no shimmer at all

**Status: Canceled (user satisfied, 2026-11-01). Dependencies: D17AT.** User, accepting D17AT (2026-11-01):
the next job aims for no shimmer at all, pushing Polymorph so blood
splatters look solid. Reference clip `research/screencaps/Video_2026-11-01_14-22-44.mp4`:
slot 7 (UI) clean; slots 11 and 12 show a very slight shimmer of the pools
while panning. Start from note 348 (what D17AT learned: the small-model
renderer `0x8002e02c`, decal passes, exact placement, slots, the measures
that could and could not see the problem). Candidate directions, report
first: measure the residual per pixel with a deterministic camera path in
the redraw workers rather than video; separate texture crawl (texel
aliasing in motion, every renderer) from blob order changes; consider a
true decal composite (blobs of one surface resolved together in a stable
order, for example by object id in a stencil or a per-surface layer) instead
of depth offsets; and texture filtering or supersampling for blood only, if
the residual is aliasing. Classic and Vanilla unchanged; verify at 180 Hz.

**2026-11-01 report (In progress, awaiting choice; note 349).** Measured on
a fixed redraw yaw path (new developer switch `DNTTK_LATE_TEST_YAW_FILE`;
runs repeat to the pixel), scale 4, 180 Hz. Three parts: (1) decal corners
still use the game's GTE screen positions (whole-unit truncation), so blobs
slide against each other by up to 0.1 native px per image; developer switch
`DNTTK_DECAL_EXACT=1` projects them exactly and cuts pan-induced pops by a
third to a half (slot 11 close 0.09% to 0.06%, slot 12 about 0.26% to
0.12%); (2) slot 12's pool lies under the canal's animated translucent
water, drawn the same in Vanilla: authored, most of the change seen there;
(3) the rest is aliased speckle edges (cutout texels), which only
coverage-based edges can remove. Proposed: D17AU2 exact corners by default;
D17AU3 anti-aliased decal edges with a decal composite (framework, design
report first). Nothing changes in play until a stage is chosen.

**2026-11-01 canceled.** After playing, the user shelved the job: the blood
already looked right and other work had priority. D17AU2 and D17AU3 are not
built. The report (note 349) and both developer switches stay, off by
default (`DNTTK_DECAL_EXACT`, `DNTTK_LATE_TEST_YAW_FILE`), for reference if
the job is ever reopened. Nothing changed in play.

### D17AV - Polymorph: flickering triangle on corridor walls (slot 8)

**Status: Done (user-accepted 2026-11-01; [note 351](documentation/351-d17av-coplanar-wall-flicker.md)). Dependencies: D17AM, D17W.** User (2026-11-01): in a
new state in UI slot 8 (file 7), looking left and right shows a flickering
triangle on a section of corridor wall, which must never happen in our
renderer. Find the cause, fix it in Polymorph and check for other
places in the game with the same problem. Classic is frozen: from now on
renderer work targets Polymorph only (user, 2026-11-01). Vanilla unchanged.

**2026-11-01 implementation (Needs playtest; note 351).** Each corridor wall
panel (level 6, room 22) is several faces in the same place, quads and
triangles with different textures. Polymorph gives such faces a small depth
step by rank (D17W/D17AM2), and three faults let them fight or swap: a
triangle stored as a quad with a repeated corner got no plane and was never
ranked (the left panel's stripes); counted ranks could tie along a chain; and
when a triangle and the quad it covers tied in the original's farthest-corner
order, record order chose, so turning made the triangles come and go (the
right panel; Classic does the same). Fixed in `near_clip.cpp`: repeated
corners dropped before the plane is made, rank = one more than the highest
face over it, and on a tie the face built from the other's corners wins.
Traced 56-step pan: each panel keeps one winner in every frame (93 and 37
traced frames). Static sweep of every selectable level: repeated-corner pairs
only on level 6 (5); tie-prone chains in 20 meshes; 144 subset pairs with
different textures on levels 1, 2, 3, 5, 6, 7, 8, 9, 11 and 25, all covered by
the same rules. `ttk-near-test` and `ttk-controls-test` pass. Not seen: the
other levels' places in game, 120/180 Hz, third person.

**2026-11-01 follow-up (Needs playtest; note 351).** The issue was
still present but flickered less (`Video_2026-11-01_16-30-27.mp4`).
The order now held; the remaining triangle is a shading break: one corner of
each panel is lit, and the GPU shades a quad as two triangles on a diagonal,
so the light stops at a hard edge (as in the original). The panels' extra
faces are exact duplicates of the quad's texture map, and the left panel's
front is two triangles plus a back-side triangle showing through (repeated-
corner quads pass the cull from both sides). Polymorph now shades such quads
smoothly (four triangles around a center with the mean color, only where
one texture map covers the face), joins flat triangle pairs into such quads,
keeps the whole face over exact duplicates, and culls repeated-corner quads
as their triangle. Slot 8: both panels one even wall. A/B on slot 8 and
levels 1 and 5: no texture or edge changes. Cost at 180 Hz: worker job
average 9.0 to 9.5 ms, peak and cadence unchanged. Developer
`DNTTK_SMOOTH_QUADS=0`, console `smoothquads`.

**2026-11-01 accepted and closed.** User accepted and authorized the
closeout. D17AV is Done. Retained limits: a
possible cross-room ceiling hairline seen briefly after turns (not tied to
this change), other levels' lit quads not visited one by one, not measured
on the player's 180 Hz display.

### D17AW - Polymorph: present redraws from a host render thread

**Status: Done (user-accepted 2026-11-01; [note 353](documentation/353-d17aw-render-thread-report.md)). Dependencies: D17AR5, D17AQ.** The emulation
thread also feeds every finished worker redraw into the GL renderer (about
3 ms each, 46% of the thread at 180 Hz in slot 10; GPU about 7% busy). In
heavy views (slot 10 jetpack vista, slot 2 moat) that keeps the game under
60 fields/s at 180 Hz, so the governor steps to 90, and every savestate load
churns for about a second first (D17AQ work log 2026-11-01). Goal: a host
render thread owns GL and presents the redraws, so the emulation thread only
emulates. Report first: GL context ownership, VRAM and redraw-cache handoff,
presenter timing, savestate loads, the first post-load frames, menus/FMV,
failure and fallback, measured headroom. Polymorph only; Classic frozen;
Vanilla unchanged. Acceptance: slot 10 and slot 2 hold 180 at 60 fields/s,
loads without a slow second, no audio dropouts, 21-level sweep and native
tests pass, user playtest.

**2026-11-01 stage 1 report (awaiting decision; note 353).** Slot 10 vista
at 180 (shedding off): the emulation thread is at 100% and half of it (50-51%)
is the redraw feed, so the game runs 41-43 fields/s. Since D17AX the vista
redraw is about 79,500 GP0 words and 5.2 ms (D17AR5: 46,000 and 3.07 ms); the
distant pieces that used to fall back are now drawn every redraw, and the
D17AR5 margin is gone. Turning: 2.5 ms, 56-57 fields/s. GPU 24-49% busy; the
driver is 13% of the thread. Without the feed the game needs about 72% of a
thread at 60 fields/s (still vista). One render thread would need about 94%
at 180 in the still vista; two about 47% each. After loads the slow stretch
is the feed saturation until the step down, plus about 0.2 s of live-drawn
frames. Options: R1 all GL on a render thread (not recommended: the live
command path reads guest RAM); R2 redraw renderer instances on their own
threads with shared GL contexts, per-thread renderer state, a per-frame
snapshot (VRAM blit, GPU snapshot, RAM reads from the worker slot image),
presentation on the render thread (recommended); R3 workers send ready
vertex batches (later, if needed). Staged plan 2a/2b/3/4 in note 353. No
code changed.

**2026-11-01 implementation (Needs playtest; note 353).** The user chose
R2. Polymorph's redraws are drawn on a host render thread with its
own renderer instance (the renderer sources compiled again with every global
renamed, `runtime/src/render_copy/`), a shared GL context and a per-publish
snapshot of the VRAM surfaces, CPU VRAM, GPU emulator and widescreen state.
The emulation thread queues redraws and adopts finished images. Title: cache
victims skip images being drawn, leads include the render latency, a due
present waits briefly for an image already being drawn, and the slack/budget
governors no longer hold queueing back. Classic and `DNTTK_RENDER_THREAD=0`
keep the single-thread path; Vanilla unchanged.
- Same pictures: 1646 of 1646 sampled images exact against the single-thread
  path (`PSX_RT_VALIDATE=1`, all 10 fixture slots, still and turning).
- Slot 10 vista at fixed 180: game 41-43 to 59.9 fields/s, presents 155 to
  180, emulation thread 100% to about 70%, feed share 50% to 0.
- Route sweep at 180 with the governor: 162 of 180 seconds at full rate
  (D17AX build: 130); every slot but the vista holds 180, slot 2 99 to 180.
- Slot 2 load: 0 audio underruns (was 504).
- Limits: the vista standing still holds 180 presents but about 110 fresh
  images/s, limited by worker jobs (21-23 ms each, 3 workers; more workers
  are slower on 8 cores); the slow first second after loading the vista
  remains (both builds about 45 fields/s). One render thread by default
  (`PSX_RENDER_THREADS=2` gives no gain here).
- Tests: controls 119 PASS, near, input, auto rate; clean quit; the patch
  applies to the pinned commit; codegen hash unchanged.

**2026-11-01 accepted and closed.** User accepted. Their session log (slot 2 load, about
7 minutes): one step to every 2nd refresh at the load (audio ring 28 ms),
back to every refresh, then 180.0 presents/s in every full minute with no
further changes; window-close exit, no crash; RSS 408 to 472 MB, leveling
off. D17AW is Done. Retained limits: the slot 10 vista standing still is
limited by worker job cost (about 110 fresh images/s); the slow first
second after loading the vista; 120 Hz, the 21-level sweep with this build
and the second instance's GPU memory not measured.

### D17AX - Polymorph: draw the whole level from jetpack height (slot 10)

**Status: Done (user-accepted 2026-11-01: no slowdowns, crackle or flicker; [note 352](documentation/352-d17ax-jetpack-vista-report.md)). Dependencies: D17AR, D17AQ; related D17AW.**
Video review (2026-11-01): hovering in slot 10 (level 6) facing the castle,
the band between the front wall's top and the mountain backdrop is black
(the castle interior and anything beyond the wall), and turning left or right
the level reads as a floating island: everything past the moat banks is
black down to the screen edge. Same class as the original D17AQ report
(center drawn, sides empty), which concluded the rest was authored void
after listing every sky room; that was never shown for every room or with
host visibility. Report first, per black region (castle interior, both
side banks, behind the camera):
- Geometry the level has but the host pass does not select (host portal
  walk, over-the-walls test, guard band, far limit 65535, piece budget, the
  original room data's rectangles) - prove it with a developer mode that
  draws every room and piece of the level in range.
- Geometry the level never authored (the PlayStation camera never saw it).
  Propose fills for the user to choose: extend terrain to the backdrop,
  a horizon skirt matched to the sky/mountains, distance fog or haze, or
  authored meshes per the D08A28 style guide.
Measure cost at 180 Hz with D17AW in mind (the player's machine already
steps slot 10 to every 2nd/3rd refresh). Then implement the chosen fix
game-wide (every outdoor level from jetpack height, not a slot-10 patch),
Polymorph only; Classic frozen; Vanilla unchanged. Acceptance: slot 10
turning a full circle at hover shows no black ground or wall gaps the user
objects to, slot 2 moat and other outdoor levels checked, 21-level sweep
without lost geometry, user playtest.

**2026-11-01 report (awaiting decision; note 352).** Full-turn captures at
hover with a new developer switch `DNTTK_HOST_VIS_ALL` (`1`, `sky` or a room
list; rooms drawn whole-view, kept out of the props list; debug `list` of
selected rooms). Behind the camera and past both moat banks: authored void.
Level 6 has no room beyond room 1's outer bank (Z -6144) or the moat rooms'
outer edges, and forcing any room group adds nothing there. The castle band:
the keep tower and gatehouse exist in non-sky rooms 33, 34, 38 and 43-49,
which the over-the-walls test never offers because it considers sky rooms
only. The rest of the band is void below the sky model's black mountain
ring. Every sky room with geometry in view is already selected; the guard
band, the 65535 limit and the room rectangles hide nothing. Side finding:
every room whole-view fills the near-clip arena (139616 of 139744 bytes),
and pieces falling back to the game's renderer overran its packet area
(garbage textures, Duke dropped, GPU stopped on 0x1F; reproduced twice). Arena
peak: 30% current, 59% with all interior rooms. Cost at 180 Hz (player
settings) with all interior rooms: within run-to-run noise, fields at 60.
Sky rooms exist in levels 1, 5, 6, 8, 10, 11, 21 and 28. Proposed: A
(over-the-walls for every room, capped before the arena fills, never handed
back to the game's renderer), then B1 (backdrop continued below the
horizon) with B2 (distance haze); B3 horizon skirt or B4 authored terrain
optional. `ttk-controls-test` (119 PASS), `ttk-near-test` and
`ttk-input-test` pass. The player-facing build is unchanged apart from the
developer switch and debug field.

**2026-11-01 implementation (Needs playtest; note 352).** The user judged B4
too extreme for now and approved the rest of the recommendation (A, B1, B2;
B3 left for later).
- A: from a sky room, every room is offered to the over-the-walls test. Non-sky
  ("scenery") pieces also need a sight line to their top that clears every
  regularly drawn piece's bounds. They are drawn last, dropped (never handed
  to the game's walk) when unaffordable, and kept out of the props list and
  shown set.
- More packet space: the vista already exceeded the 350 KB region, and the
  1 MiB GPU aperture was full. The framework gains a second 1 MiB aperture
  below it (0x80E00000), which each near-clip region uses for another
  512 KB. It is carried in savestates as an optional tail older builds skip,
  and in replay images. The first aperture's layout and the codegen hash
  (0x8bab543c) are unchanged, and existing saves load (`modmem=restored`).
  Two post-load faults found while testing were fixed: the missing world for
  a few frames, and texture corruption after the third cycle.
- B1: a mist band below the horizon in the level's own sky tone (sampled
  from VRAM), under the mountain ring.
- B2: GL distance haze towards the band's horizon color for host-depth
  primitives, from the original fog start to the extended limit, at most
  55%. B1 and B2 are on only in sky rooms and ease over 0.5 s.
- Evidence: in slot 10 the keep tower and gatehouse show, and black below
  the mountains is now mist. 153 pieces a frame, no fallbacks or drops
  (original-renderer fallbacks 1404 to 0). Slot 2 is unchanged, and a 21-level
  sweep against the old behavior lost no geometry. Three save/load cycles
  are clean. Vanilla is unchanged. Tests: controls 119 PASS, near, input,
  framework aperture; the patch is exported and verified on the pinned
  commit.
- Cost at 180 Hz (player settings): about 2 fields/s more in the slot 10
  vista (raw 57 to 54-55). With the governor it runs at every second refresh
  (90 presents/s), with fields at 60; D17AW is the fix for that.
- Developer switches: `DNTTK_OVER_WALLS_ROOMS`, `DNTTK_SCENERY_OCCLUSION`,
  `DNTTK_EXTRA_ARENA`, `DNTTK_MIST`, `DNTTK_HAZE`, `DNTTK_HOST_VIS_ALL`.
- Not seen: other outdoor levels from the jetpack (scripted flights did not
  climb), the gatehouse notch filled (it stays black), the player's display.

**2026-11-01 revision (Needs playtest; note 352 Revision 2).** User after
the playtest: the fog did not look right and the gatehouse was probably
unnecessary; the aim was only that a few draw distance issues stop
flickering. The high KB per frame stays, and may go much higher. Mist and haze are for
a later, better-integrated job; the notes stay in note 352.
- Removed: A (non-sky rooms over the walls, per-piece occlusion), B1 (mist
  band, sky sampling), B2 (haze API and shader terms).
- Cause of the flicker: in the slot 10 vista the 350 KB region overflowed in
  about half the frames, and the distant pieces that did not fit went back to
  the original renderer as black holes, changing with the view. Consecutive
  turning shots show a far wall section missing in one frame and present in
  the next (old size); with the larger region it is present in every frame,
  and nothing goes to the original renderer.
- Kept and grown:
  - Second GPU DMA aperture, 2 MiB at 0x80D00000 (3 MiB at 0x80C00000 stopped
    the BIOS at boot). Each frame region gains 1 MiB (1.35 MB in all, about
    2.8 times the vista's peak); the two regions alternate 64 KB chunks.
  - Replay images and the "XTR2" savestate tail copy only the part ever
    written. Older saves load untouched; the codegen hash is unchanged.
- Evidence: three save/load cycles clean; 21-level sweep identical at heading
  0; controls 119 PASS, near, input and the framework header test pass; the
  patch is verified on the pinned commit.
- Cost at 180 Hz: raw 54.6-56.7 fields/s against 55.2-57.3 (about 1
  field/s, within spread).
- Developer: `DNTTK_EXTRA_ARENA=0`, `DNTTK_HOST_VIS_ALL`.

**2026-11-01 accepted and closed.** User accepted: no slowdowns, crackle or
flicker. D17AX is Done.
Retained limits: other outdoor levels' jetpack vistas not flown by script;
the authored void past level edges stays black; mist and haze are a future
job (design kept in note 352); the slot 10 vista still needs D17AW to hold
180 presents/s on this machine.

### D17AY - Full-refresh presentation: no draw-time reads of 30 Hz tick state

**Status: Done (user-accepted 2026-11-02). Dependencies: D17 (render replay), D14H, D35D1.** The game
logic, physics and animation timing run at the original 30 Hz tick and stay
there; raising the simulation rate is not the goal. Render replay already
interpolates the camera, object transforms and Duke's joint matrices to the
display rate (120/180 Hz). The defect class is host presentation code that,
at draw time, reads gameplay state that is only updated per tick (player
position +4..+12, facing +0x1c, held/attached object positions, timers) and
combines it with interpolated data. D35D1 revision 2 was one instance: the
push grip anchored to Duke's last-tick position stepped against the
interpolated eye (up to 29 units in redraws) and vibrated; D14H's body camera
versus the late camera was a second, rotational instance.

Scope:
1. Inventory every draw-time hook in `recomp/src/ttk/` (first-person eye and
   body/limb rigs, contact arms, weapon/viewmodel and display-hand placement,
   Q/door legs, swim/jetpack arms, HUD and world markers, crosshair/red dot,
   reflections, the D14H body camera) and list the tick-rate state each reads.
2. Provide shared interpolated values for redraws (for example player
   position/facing and the held or attached object) through the render-replay
   snapshot, so fixes reuse one source instead of per-feature workarounds.
3. Add a per-draw diagnostic that reports a presentation quantity stepping at
   the tick rate against the interpolated view, and use it at 120 and 180 Hz
   (the player's display is 180 Hz).

**Acceptance:** an inventory with each reader classified (fixed, already
interpolated, intentionally tick-rate); measured before/after evidence for
every fix at 120 and 180 Hz; Vanilla and 60 Hz unchanged; the user's
playtest of the reported cases.

### D17AZ - The slot-12 train vanishes at the edge of the view

**Status: Done ([note 365](documentation/365-d17az-object-reach.md)), accepted 2026-11-02. Dependencies: D17AR (host world visibility), D17AR4, D17AX.**
Priority medium. Renderer work targets Polymorph (Classic is frozen).

Observed (user, 2026-11-02): load UI slot 12 and slowly turn right. The train
disappears before it leaves the view. The user compares it with EDuke32, where
a sprite or voxel that spans several sectors disappears at the edge of the
view when the sector it belongs to is culled.

Brief investigation (documentation and code notes only; nothing run; every
cause is a **hypothesis to confirm**): the user's guess holds up. In TTK the
"rooms" do work like sectors for drawing. Each frame the portal walk
`0x8006276c` lists the rooms whose portal openings are on screen (at most 32,
each with the screen rectangle of its opening). The game's room walk, the
props/actors pass `0x8002ffec` and the object pass `0x800374cc` all draw from
that list ([note 336](documentation/336-d17ar1-host-visibility-design.md)).
D17AR moved **world geometry** to a host decision. The props/actors pass gets
the host room list. The **object pass still gets the game's own portal list**,
because its handlers affect play ([note 337](documentation/337-d17ar2-host-visibility.md)).
Likely causes, in order:
1. The train is drawn through the object or props pass. It is linked to one
   room (or to the room of its origin). When that room's opening leaves the
   screen, the room is not listed and the whole train is skipped, even
   though its body still reaches into rooms that are on screen. This is the
   EDuke32 sector case.
2. A per-object cull against the listed room's rectangle or the frustum uses
   the object's origin and a small radius instead of its real extent. A long
   train is then dropped once its origin leaves the view.
3. Less likely: the D17AM3 far reserve hands it back to the original
   renderer, or a far limit cuts it (D17P, D17AX).

Investigation: identify the train's owner in slot 12 (level, object or prop
record, type, room link, bounds/radius). Trace the frame where it vanishes:
is its room listed (game and host walk)? Is it submitted and then culled, and
by which test? Compare Polymorph with Classic and with `hostvis off`, in first
and third person and at FOV 90/120. Then sweep the other levels for large
multi-room objects (trains, vehicles, doors, lifts, big props) that show the
same pop.

Direction (to choose after the report): a game-wide rule, not a slot-12 patch.
Draw an object when its real bounds intersect the view frustum and any room
visible to the host, whichever room it is linked to. Keep the object pass's
gameplay handlers on the game's own list (as D17AR requires); only the drawing
decision widens. Classic and Vanilla stay unchanged.

Acceptance:
1. Slot 12: turning slowly in either direction, the train stays drawn until
   its real extent leaves the screen. First and third person, FOV 90 and 120,
   at 180 Hz.
2. The object pass's gameplay behavior (handlers, triggers, AI) is unchanged.
3. A level sweep finds no other object popping at the view edge, or lists the
   remaining cases with their causes.
4. Polymorph frame rate holds in the heaviest views (D17AR5); Classic and
   Vanilla are unchanged.

### D17BA - The burning barrel's inside is missing up close

**Status: Done ([note 366](documentation/366-d17ba-open-models.md)), accepted 2026-11-02. Dependencies: none (renderer work targets Polymorph).**
Priority medium.

Observed (user, 2026-11-02): load UI slot 12 (saved 2026-11-02 20:33) and walk
up to the burning barrel. Its back is not drawn; the rest only appears once
Duke walks around it.

Brief look (offscreen, private copy of the save; nothing changed; every cause
is a **hypothesis to confirm**): the barrel is a placed static object (type
220, renderer kind 1 `0x80031d10`, model `0x8012cb90`, local box about 320 x
750 x 280, room 22), with the flame drawn above it. From about 500 units and
looking down, the barrel's open top shows the floor and the wall behind it
where the far inside wall should be (`recomp/analysis/d17az-barrel/barrel-sheet.png`).
Likely causes, in order:
1. The user's hypothesis: the model's faces are one-sided. From outside, the
   far side's inner faces point away from the camera and are back-face culled
   (NCLIP), so the open top shows through to the background. The original
   PlayStation view (low, far camera) rarely looked into it.
2. The host culling decision (D17 precise culling, `DNTTK_PRECISE_CULLING`)
   or the near-clip emission drops faces the original NCLIP would keep.
3. The model has no inner faces at all (only an outer shell and no lid), so
   only added geometry or a cap would close it.

Investigation: compare Polymorph, `DNTTK_PRECISE_CULLING=0`, Classic and
Vanilla in the same view. Trace the barrel's polygons (primitive trace) for
culled versus absent faces. Then sweep the levels for other open models
(barrels, bins, pipes, crates) with the same look.

Direction (to choose after the report): a game-wide rule, not one barrel. For
example, draw both sides of the faces of open models (flagged per model from
the game's own data), with the inside showing the same texture, if cause 1 or
2 holds. Classic and Vanilla stay unchanged.

Acceptance:
1. Slot 12: walking up to and around the barrel, its far side and inside are
   always drawn; first and third person, 180 Hz.
2. No double-sided faces show through solid models elsewhere (z-fighting,
   wrong-side lighting); the level sweep lists every model the rule changes.
3. Polymorph frame rate holds; Classic and Vanilla unchanged.

### D17BB - Other rooms' wall pieces show over the castle walls

**Status: Done (region rule; accepted 2026-11-02; [note 367](documentation/367-d17bb-over-wall-leaks-report.md)). Dependencies: D17AR (done). Renderer work targets Polymorph.**
Priority high (visible in normal play, not only from the jetpack).

Observed (user, 2026-11-02): load UI slot 12 (castle courtyard, level 6) and
look over the castle walls. Fragments of other walls show above the
battlements: a spire, a tilted merlon-like block, small spikes and a dark
roof stub. It looks glitched.

Cause (confirmed, note 367): the over-the-walls test in host visibility
(`host_vis_select`, from D17AQ's open sky) offers every sky room whose piece
tops seem to clear the camera room's walls. From the courtyard (room 8) it
admits moat rooms 2, 3 and 4, which the original portal walk never lists
there. Room 2 holds the moat-side skin of the same wall, with its own spire
and merlons; what rises above the inner wall is drawn. The test compares
bounding boxes only where the sight line crosses the room edge, and an edge
point with no piece counts as open. The game's own room list shows a clean
wall. Classic's D17AQ rule does the same (Classic frozen).

Options (note 367): A, over the walls only while the eye is above the
camera room's walls (with hysteresis); B, an over-wall room's pieces that
form the far skin of a shared wall stay hidden from inside; C, a per-level
visibility rules file of room pairs with a developer console to author it
live (override layer); D, a precomputed visibility set (not recommended now).
Recommended: A, then B if raised views still show skins, C for single cases.

Acceptance:
1. Slot 12: no foreign wall pieces above the courtyard walls at any heading,
   first and third person, FOV 90 and 120, 180 Hz.
2. Slot 10 jetpack vista and slot 2 moat: what D17AQ, D17AR and D17AX fixed
   stays fixed (no pop-in, no lost towers or banks).
3. Sweep of the outdoor levels (1, 5, 6, 8, 10, 11, 21, 28) at ground level
   and from raised spots: every remaining over-the-walls admission listed and
   checked; no regression elsewhere.
4. Polymorph frame rate holds; Classic and Vanilla unchanged.

### D17BF - Sleeping enemies: visible, not live, as in Duke 3D

**Status: Done (user-accepted 2026-11-09: everything wanted is visible in the security cams; closeout authorized 2026-11-09; [note 431](documentation/431-d17bf-sleeping-enemies-report.md)). Delivered: sleeping copies drawn (step 1) and the slot churn fix. Hits waking copies, blasts/flames and the D17AQ review moved to D17BF1.** Dependencies: D17AQ, D17AZ, D52 (Done).**
TTK creates spawn-point enemies only near Duke, up to a per-level cap of
live enemies (`0x800c56a8`, 12 in level 0); every other spawn point is a
stored position (`*0x800de720`, 48-byte records: +0 type, +4 live actor, +8
position, +0x14 flags). So security monitors and distant views show empty
rooms, and D17AQ spends real slots on far dormant enemies just to show them.
The user wants the enemies as in Duke3D: not live,
but visible; a shot creating the real enemy matches how Duke3D works.

Wanted (Modernized; Vanilla and the "original" draw distance unchanged):
- **Sleeping copies.** For each spawn point with no live enemy (and not
  killed or disabled), the host draws that type's model at the record's
  position and heading in a standing pose, through the game's own actor
  renderer with a stand-in actor in mod memory: no game slot, no AI. The
  record is the truth, so a removed enemy's saved position moves its copy.
- **Everywhere the world is drawn.** Security monitors and other game-owned
  views (D52) and distant views; room visibility as the game's (D17AZ-style
  reach draws), nearest first under a per-frame budget, lit like real
  enemies (D41), steady in 120/180 Hz redraws.
- **Handover.** When the game spawns the real enemy, its copy disappears the
  same frame at the same spot and, ideally, pose.
- **Hits wake them, as in Duke 3D.** A bullet, blast or projectile that hits
  a sleeping copy creates the real enemy there (at the cap the farthest
  dormant enemy gives way, as the original rule does) and the hit is
  applied through the game's own damage path, so it reacts and wakes for
  good. Auto-aim may target copies as Duke 3D allows. If every slot holds an
  awake enemy near Duke the shot passes and the copy sleeps (verify how
  often that can happen).
- **Combat unchanged.** Enemies near Duke, their count and their AI stay
  the original's; revisit whether D17AQ's far dormant actors are still
  needed once copies cover distant views.

Start report-only: pose source (the game's pose routine on the stand-in, or
a captured standing pose of the type), how killed and disabled records are
marked (flag 0x10, script-held +0x16 rows), visibility and draw budget, and
the hit paths (hitscan, radius damage, projectiles in flight, auto-aim; see
D10H3 and D49). Then a prototype on the slot 9 monitors (UI slot 9, file 8,
private copies only). Acceptance: enemies visible asleep on monitors 2 and
3 and in a distant view, no pop on handover, a shot copy wakes as a real
damaged enemy, combat counts unchanged, Vanilla unchanged, user playtest.

**Work log (2026-11-09, report).** [Note 431](documentation/431-d17bf-sleeping-enemies-report.md).
No game code changed. Slot 9 (private copy, level 0): 71 rows, 12 live
(cap 12), 25 eligible for a copy (`flags & 0x17 == 0`), 15 dead (0x4,
carried from the actor, inferred), 18 disabled (0x10). The actor renderer
`0x80032e78` reads no lists and rebuilds the joints each call from the
skeleton at +0x40, so a stand-in actor in mod memory can be drawn the D17AZ
way (CPU copy, render state saved); pose from the type's skeleton template
or, if that is a bind pose, a captured idle pose. Rows carry facing (+0x18
quaternion). TTK rounds are projectiles: the existing sweep hook
`0x8006dd2c` can wake copies for rounds and rockets; blasts (`0x800a9bf8`)
and flames (`0x800a9ee0`) need new entry hooks; beam lock, auto-aim and kick
are host-side. Found: `spawn enemy 26` fails in level 0 (also without
D17AQ). Next: user approves the plan (render-only prototype first).

**Work log (2026-11-09, step 1 drawing, Needs playtest).** The user approved
the plan. New `recomp/src/ttk/sleeping_enemies.inc` ([note 431](documentation/431-d17bf-sleeping-enemies-report.md)
section 8), Modernized Extended only; no new hook, no regenerated code.
Up to 48 nearest eligible rows get a stand-in actor in mod memory, built by
the creation's own type setup `0x80095504` (flag 0x10 during the call, no
list entry), placed at the row or its position slot, facing from the row,
resting height learned per type from live enemies; listed in a mod-memory
table the redraw workers also see; drawn by `0x80032e78` at the object pass
in the pass's rooms and host-shown rooms, nearest 16 a frame. Slot 9: copies
on both monitor views (empty with `DNTTK_SLEEPING_ENEMIES=0`), steady in a
180 Hz burst; slot 2: 20 handovers at the copy's x/z and facing, height 0
(type 57) / 17 (Necro) off; about 0.45 ms per visible copy, fields 60/s
unchanged; Vanilla builds nothing. `ttk-near-test`, `ttk-aim-test`,
`ttk-input-test` pass; `ttk-controls-test` link failure predates this.
Manual updated. Remaining: hits waking copies (step 2), blasts and flames
(step 3), D17AQ review (step 4), distant view seen on screen, user playtest.

**User playtest (2026-11-09).** Accepted: everything wanted is visible
in the security cams. Slot 2, watched read-only on the
debug port: the distant static Necro the user saw was a live D17AQ dormant
enemy (row 0, 32539 away), not a copy; two rockets took it 8000 to 1048
(woke, `woken` 1) to 111, then dead. After the kill the D52 tie rule let a
hovering Necro (row 28) and a type 57 (row 38) trade the last slot every 19
frames: actor positions were compared with row positions, and the Necro
hovers about 1100 above its row. Fix (`enemy_reach.inc`): the enemy that
would give way counts at the nearer of where it stands and its row's place,
so a replacement can never be reversed. Offscreen slots 2 and 9: 0 spawner
changes in 6 s windows, live 12 of cap 12. User repeated the kill on the
new build (watched read-only): rockets 8000 to 1154, dead at frame 2642;
the freed slot went to row 18, then nearer rows 23 and 29 within 10 frames
(each replacement brings a nearer enemy), then no change for the remaining
975 frames until the user closed the game (before: a swap every 19 frames).

### D17BF1 - Sleeping enemies wake when hit

**Status: Done (user-accepted and closed out 2026-11-27: the test passed playing slot 2 from far away). Dependencies: D17BF (Done), D17BF2, D17BF3. Remaining paths moved to D17BF4.**
Steps 2-4 of the D17BF plan ([note 431](documentation/431-d17bf-sleeping-enemies-report.md)
sections 5 and 7). A round, rocket, kick, beam lock or auto-aim that would
hit a sleeping copy creates the real enemy at the copy (at the cap the
farthest live enemy gives way, as the original rule does) and applies the
hit through the game's own damage path, so it wakes for good. Rounds and
rockets through the existing sweep hook `0x8006dd2c`; kick, beam lock and
auto-aim host-side; then blasts (`0x800a9bf8`) and flames (`0x800a9ee0`),
which need new entry hooks (check the codegen hash so savestates still
load). Check first that host-called creation works where `spawn enemy 26`
fails (level 0). Then review whether D17AQ's far dormant live enemies are
still needed now that copies cover distant views. Modernized Extended only;
Vanilla unchanged. Acceptance: a shot copy wakes as a real damaged enemy in
slot 2 and slot 9, combat counts unchanged, user playtest.

**Work log (2026-11-27, discussion).** The user had seen no recent issues
with waking sleeping enemies and asked whether the work was still
outstanding, then reported one save slot where shots at a Necro quite far
away do not hit it. That Necro
(UI slot 2, level 6, row 0, 34,900 units) is a live D17AQ dormant enemy, not a
copy: rounds stop short of it (with aim within 0.3 degrees, hits at 31,974 or
nearer, none at 32,986 or farther). The slot's copies are 55,000-65,000 away.
The user agreed that waking far enemies when hit must work and selected the
new job and whatever else is needed to interact with enemies far away, as
foundational work. Filed D17BF2 (round range) and
D17BF3 (more enemy slots, found on the way: the cap is the pool size).

**Work log (2026-11-27, Needs playtest).** [Note 564](../documentation/564-d17bf1-far-hits.md)
section 4. `far_hits.inc`: at the round sweep `0x8006dd2c` (a second plugin
at the existing hook), any of Duke's projectiles whose path this update
passes within reach of a sleeping copy creates the real enemy there first
(`0x80098f3c` on the copy's row) so the original sweep meets and hits it; at
the cap the farthest dormant, unhurt, unscripted enemy gives way
(`0x80098d70`), else the copy sleeps on. `enemy_reach.inc`: a created enemy is
listed at once with its health at creation and 30 ticks of grace (the pool
reuses the slot of the one that gave way; the first version kept the old entry
and the enemy was replaced and created again); hurt enemies are never removed
by range or replacement (`spared`, `yielded`). Test (UI slot 1, level 9, room
25, a type 95 copy at 22,620 in clear view, lab radius shrunk so enemies can
give way): one wake, hit to 3126, killed on the third shot, kill count 6/30 ->
7/30. `farhits probe` (developer) finds copies in clear view: one spot in
about 350 rooms of five levels with 12 slots, none near the tested rooms with
20. Remaining: blasts and flames near a copy, kick, beam lock and auto-aim on
copies; user playtest.

### D17BF2 - Duke's rounds reach the extended view

**Status: Done (user-accepted and closed out 2026-11-27, with D17BF1).
Dependencies: D17AQ, D17P (Done).** [Note 564](../documentation/564-d17bf1-far-hits.md)
sections 1-2.
In Extended draw distance real enemies stand out to the view limit (D17AQ),
but the original ends a round once its travel counter (`+0x40`) passes its
kind's range (type table `0x800c4bc0` `+0x1c`: 32767 for bullets), about
32,500 units from Duke. The user approved the fix.

**Work log (2026-11-27, Needs playtest).** `far_hits.inc`, at the round sweep
called from the round mover `0x8006ed5c` (ra `0x8006efc0`), for Duke's own
rounds of kinds with a range of at least 25000: the counter grows by
`step * range / far`, `far` = the extended view limit x 1.16 (76,021 in level
6), so the original range is used up over the far range. Speed, spread,
damage and hit test unchanged; enemy rounds and flames (3072) unchanged;
rockets had no range limit. The slot 2 Necro at 34,900: 8000 -> 7063 on the
first well-aimed round from the user's spot. With `original` draw distance:
0 of 9 rounds stretched. `DNTTK_ROUND_RANGE=original`, console `farhits`.
Remaining: user playtest.

### D17BF3 - More enemy slots

**Status: Done (user-accepted and closed out 2026-11-27, with D17BF1). Dependencies:
D17AQ, D52 (Done). Remaining checks and larger pools moved to D17BF5.** [Note 564](../documentation/564-d17bf1-far-hits.md)
section 3.
The per-level cap of live enemies (12 in most levels) is the size of the enemy
pool the level load allocates from the game heap (`0x800c56b4[level]`); a far
copy could not be woken while 12 enemies near Duke filled it. Toward the
slaughter-map flexibility the user wants, the pool grows inside the heap the game
already has.

**Work log (2026-11-27, Needs playtest).** New hook `0x8009934C` (the spawner
setup, right before the pool allocation; one generated line, codegen hash
unchanged): the level's own count + 8 in Modernized extended
(`DNTTK_ENEMY_SLOTS`), the own count otherwise; only with 100 KB of heap
spare. Levels 1, 3, 6, 8, 10, 12, 21, 23 loaded grown (20, or 28/18/24 where
the own count differs); lowest heap left 19,656 bytes (level 6), unchanged
through fighting, pause, inventory and a quicksave. At most the level's own
count of unhurt enemies are active inside the original radius (sticky, nearest
first); the rest stand dormant (level 6 fresh: 20 live, 9 active).
Remaining: death and continue, cutscenes and the other levels' heap; frame
cost at 180 Hz; user playtest. Far larger counts need a pool outside the game
heap (a later job).

**User playtest and closeout (2026-11-27).** User accepted: the test passed playing slot 2 from far away. The user hit the far
Necro in UI slot 2 from where they stood. D17BF1, D17BF2 and D17BF3 Done;
follow-ups filed as D17BF4 and D17BF5.

### D17BF4 - Far wakes from blasts, flames, kick, beam lock and auto-aim

**Status: Done (user-accepted and closed out 2026-11-29; [note 577](../documentation/577-d17bf4-far-wakes.md)). Dependencies:
D17BF1 (Done).** [Note 564](../documentation/564-d17bf1-far-hits.md) section 7.
D17BF1 wakes a sleeping copy when one of Duke's projectiles passes it (rounds,
rockets). Still to do: a blast (radius damage `0x800a9bf8`, new entry hook)
or flames (`0x800a9ee0`, new entry hook) that reach a copy without their
projectile passing it; the kick sphere (`0x800a979c`, hooked); the energy
beam lock and EDUKE32/HITSCAN auto-aim taking copies as targets (host code in
`weapon_aim.cpp`). Check the codegen hash for the new hooks. Copies in direct
view are rare with 20 slots (note 564 section 5), so test with
`DNTTK_ENEMY_SLOTS=0` or the lab radius as in D17BF1.

**Work log (2026-11-29, Needs playtest).** [Note 577](../documentation/577-d17bf4-far-wakes.md).
Two new entry hooks, `0x800A9BF8` (radius damage) and `0x800A9EE0` (flame
damage); one generated line each, codegen hash `0xebce51ea` unchanged. Both
take the center, radius and source and walk the center's rooms with the
reach test `0x800a9390` (`d^2 < r^2 + R^2`, R the actor's own size; blasts
also the line test `0x80060980`). At their entry each copy inside that reach
(for a blast on a clear line, by the game's own test) is created with the
spawner's creation, so the walk hurts it. Sources: Duke, his projectiles and an
exploding object; from a chained blast (ra `0x80096c9c`, inside another
blast's walk, which holds the next node) a copy wakes only into a free slot.
The kick sphere's copies wake just before each sphere call (original kick at
its entry, eye-view and third-person quick kicks in the host). AUTO AIM takes
copies as candidates (both traces must reach the body); the beam wakes and
locks an auto aimed copy, or one its line passes inside its range (6000). Lab
(UI slot 1, level 9, row 18, new developer `farhits hold N`): a rocket at a
wall 2,659 away woke and killed the copy (its flight never near it); the
flamethrower woke it at 411 and burned it; kicks at 129-330 woke and hurt it,
one at 627 does not (game size 532, not the bounding radius 1002); the beam
locked it (5000 -> 2876) with AUTO AIM off and with EDUKE32 4 degrees off;
HITSCAN AUTO AIM 4 degrees off aimed at and hit it (5000 -> 4063 -> 2189).
`ttk-controls-test` 175 groups (new D17BF4 group), `ttk-aim-test`,
`ttk-near-test`, `ttk-input-test`, Python 294 OK. Manual updated. Remaining:
chained barrels and enemy sources not seen in the lab, 180 Hz cost, user
playtest.

**Closeout (2026-11-29).** User accepted. D17BF4 Done. Not covered and left
as recorded in note 577 section 6: chained barrels and enemy sources not seen
in the lab, the 180 Hz cost, copies in reach but beyond the blast room's
neighbors.

### D17BF5 - Enemy pool outside the game heap

**Status: Done (report accepted and closed out 2026-11-29; [note 578](../documentation/578-d17bf5-enemy-pool-report.md); follow-ups D17BF6, D17BF7, D17BF8; filed at the D17BF3 closeout 2026-11-27).
Dependencies: D17BF3 (Done).** [Note 564](../documentation/564-d17bf1-far-hits.md)
sections 3 and 7.
User, 2026-11-27: Doom slaughter maps with hundreds or thousands of
enemies play smoothly, which makes this game feel restrictive; this is
foundational for the flexibility wanted.
D17BF3 grows the enemy pool by 8 inside the game's own heap (at least 19,656
bytes left, level 6). Many more enemies need the pool (0x2cc-byte actors and
0x544-byte skeletons) in mod memory: research how the level load's
allocations (`0x800246d4`-`0x80024804`) can be served from outside the heap,
what else is sized by the pool, AI and draw cost per live enemy at 180 Hz,
and the heap after death and continue, cutscenes and every level. Report
first.

**Work log (2026-11-29, report).** [Note 578](../documentation/578-d17bf5-enemy-pool-report.md).
Memory is not the limit: the pool's three heap requests (ra `0x80024708`,
`0x80024774`, `0x800247c0`) can become zero-byte requests through one new
entry hook at `0x8002b8bc`, with the pool, table and skeletons pointed at
Expansion 1 before first use (`0x800bb61c`, `0x8002b834`). No game code in
the EXE or the 50 overlay files packs enemy pointers into 24 bits or tests
them against main RAM (the sound system's 24-bit handles hold its own voice
records); the D17BF sleeping copies are already actors there drawn by the
game's renderer; Expansion 1 has no emulated wait. Other limits: spawner rows
(`(rows + 6) * 0x30` from the heap), the combat count, the packet arena,
about 280 host checks of `< 0x80200000`. The CPU is the limit: level 9, 180
Hz, CPU SPEED 150%, 30 updates a second with no enemies, 19.8 with 4
fighting near Duke, 13.8 with 9, 7.5 with 15; the emulation thread reaches a
full core at 12-13 and 150/200% converge. Same 14 in view dormant (no AI):
24.2. Heap with the grown pool, every selectable level: nothing allocates in
play; lowest 19,656 (level 6), unchanged through a death. Not covered:
continue (the death menu ignores test input), cutscenes, Expansion 1's
current use, a guest-PC profile. Options: A pool in mod memory (foundation),
B cheaper fighting enemies (profile, native rebuilds), C a horde tier with a
lighter native AI past the combat count. Recommended: A, then B's profile.
No code changed.

**Closeout (2026-11-29).** The user asked what option C would achieve (more
enemies in the existing levels, with near, medium and far tiers), then approved
filing them and closed the job. D17BF5 Done as a report. The three options are
filed as D17BF6 (A), D17BF7 (B) and D17BF8 (C). Not covered and recorded in
note 578 section 6: continue after death, cutscenes, Expansion 1's current
use.

### D17BF6 - Enemy pool in mod memory

**Status: Done (user-accepted and closed out 2026-11-29; [note 579](../documentation/579-d17bf6-enemy-pool-in-mod-memory.md); filed at the D17BF5 closeout 2026-11-29).
Dependencies: D17BF5 (Done).** [Note 578](../documentation/578-d17bf5-enemy-pool-report.md)
sections 2-3, option A.
Serve the enemy pool from Expansion 1 in Modernized extended: one new entry
hook at `0x8002b8bc` turns the pool's three requests (ra `0x80024708`,
`0x80024774`, `0x800247c0`) into zero-byte requests, and the pool, table
and skeletons are pointed at mod memory before first use (`0x800bb61c` ra
`0x80024758`, `0x8002b834` ra `0x8002480c`). The pool is allocated once at
startup at its largest size (for example 64 slots, 132 KB); measure
Expansion 1's current use first and grow `MOD_MEMORY_SIZE` only if needed.
The enemy-related host checks of `< 0x80200000` move to one helper that also
admits the pool. Check the codegen hash, savestates across the move (old
states keep their heap pool), the host cost of the slow load path, death and
continue, cutscenes. The combat count stays the level's own. Vanilla always
loads the original pool. Acceptance: more slots per level with the heap
given back, no regressions in combat, saves and far hits, user playtest.

**Work log (2026-11-29, Needs playtest).** [Note 579](../documentation/579-d17bf6-enemy-pool-in-mod-memory.md).
In Modernized extended the pool, its table and the skeletons come from a block
pinned at the top of Expansion 1 at startup (64 slots, 132,352 bytes): new
entry hooks `0x8002B8BC` (the load's three heap requests become zero-byte
requests) and `0x8002B834` (after the skeleton loop); codegen hash
`0xebce51ea` unchanged. Slots: every spawner row plus the 6 spare (at least
own + 8, at most 64): level 9 45, level 1 64; the heap keeps `count * 2068`
bytes (level 9 free after load 62,716, was 21,356). Framework: pinned
Expansion 1 (`psx_mod_alloc_guest_memory_pinned`), saved in a `PIN1`
savestate tail and carried by render replay images, so a state restores its
pool whatever order a process allocated mod memory in (lab: same process
`restored` 22/22 enemies; fresh process with another bump layout `partial`,
pool intact 22/22; old states keep their heap pool). Host checks: shared
`enemy_pool.h`; two audits found no list walk that stops at a pool enemy;
16 files changed (aim, beam, auto-aim, 180 Hz blending and shot rewind, far
wakes, cheats, death view, lights, night vision, shadows, ladder top, push,
ledges, sleeping copies, spawn). Cost at 180 Hz, CPU SPEED 150%: level 1
start 62 live vs 28, 30.0 updates a second and 0.40 core both; crowd of 9
near Duke 12.7 vs 13.0 (within variation). Far wakes into the pool (flame,
beam) and kicks on pool enemies match the heap. Tests: `ttk-controls-test` 176
groups (new D17BF6 group), `ttk-aim-test`, `ttk-near-test`, `ttk-input-test`,
Python 294 OK, new runtime test `test_mod_memory_pinned.py` (CI). Remaining:
continue after death and cutscenes (not exercised: the death menu takes no
test or debug-pad input), user playtest.

**Playtest round 1 (2026-11-29).** The user confirmed enemy behavior
after death and continue, and reported that putting the keycard in the slot
no longer shows a keycard in Duke's hand (level 0 room 77) and that the
enemy carrying the card did not visibly drop it (room 25). Neither comes from the pool
(identical with `DNTTK_ENEMY_POOL=0`). The card in hand was D63's switch layer
holding the dropped gun's pose over the hand that draws the card: fixed (D63
work log, note 579 section 7; the user confirmed the keycard working). The dropped card resting under the floor in
part of rooms 17/77 is filed as D64.

**Playtest round 2 (2026-11-29).** The user played through the whole
game, quick loaded it again and judged it a success, but felt the controls
drop out for a second, recorded
(`research/screencaps/Video_2026-11-29_11-12-09.mp4`, local; at 10:33, in
the sewers). Video against session log (11:11-11:26):
- At 10:33.8-10:35.2 (11:22:43) Duke stands in a sewer doorway for 1.4 s, the
  view not turning, while the game runs (HUD timer counting, weapon sway
  moving); no `[TTK hitch]` report that minute (presents on time), no
  capture or focus change logged (a focus loss releases the mouse and its
  return logs a recapture). The game does not log input, so whether keys or
  the mouse arrived is not known; Duke may have been held at the doorway.
- The one bad report (line 719, minute 9-10, level 0 coming down the ladder
  shaft past room 73) is two short freezes in the video, 0.30 s at 9:01.7 and
  0.23 s at 9:10.8 (the two presents over 20 ms; its "39.1 updates a second"
  overstates it; the HUD timer lost about 0.4 s there and runs smoothly
  elsewhere, 1% slower than the recording). In the same minute the process grew
  once by 548 MB (rss 621 -> 1172 MB, malloc 965 -> 1511 MB), then stayed flat;
  no earlier session (13 checked) shows such a step. Cause not established.
- Host: journal quiet (a 60 ms fwupd refresh at 11:20:44, a multipass image
  check at 11:22:01; the PCIe correctable errors are the Wi-Fi card's), no
  NVIDIA shader cache writes, no files written by the game. Ruled out for the
  548 MB: replay images (shared mmap, about 6 MB each), the neon snapshot
  (level loads only), lamp breaks (no re-bake), a shader compile; the lab at
  the same level 0 positions (offscreen) shows no step.

**Watched session (2026-11-29, 11:48-11:56).** User played level 0 to its end
while a read-only watcher (`recomp/analysis/d17bf6/watch.py`, local) polled the
debug port: no forward hold of a second or more without Duke moving (once the
check counted climbs as movement), no game-update gap, modern controls and
the mouse capture held throughout; the only capture and focus changes were
the level's end screen (11:56:07) and the user leaving the window (11:56:17).
The 10:33 doorway moment did not recur.

**Closeout (2026-11-29).** The user could not replicate the fault and
accepted. D17BF6 Done: the enemy pool in pinned mod
memory (every spawner row has a slot, the heap given back, savestates carry
the pool), the D63 held-item fix found in its playtest, D64 filed. Open
observations left as recorded above: the one-off 548 MB growth with two short
freezes in level 0, the doorway hold at video 10:33 (not reproduced).

### D17BF7 - What makes a fighting enemy expensive

**Status: Done (2026-11-29, report user-accepted),
[note 580](../documentation/580-d17bf7-fighting-enemy-cost.md). Follow-ups filed:
D17BF9 (proposal 1), D17BF10 (proposals 2, 3, 8), D17BF11 (proposal 4).
Dependencies: D17BF5 (Done).**
[Note 578](../documentation/578-d17bf5-enemy-pool-report.md) section 4, option B.
Each fighting enemy costs about 4-5 ms of host time per game update on the
desktop, and the emulation thread is at a full core with 12-13. Profile by
guest routine (not host stacks) with 15 fighting enemies (level 9, the
`cost.py` lab), split AI, their projectiles and effects, collision, animation
and drawing, and the emulation thread's own overhead (`ttk_ft_edge_slow` 15%
of host time). Report first: which routines to rebuild natively with exact
validation, and the expected gain. Its numbers set the size of D17BF8's near
tier.

Work log, 2026-11-29 (report, [note 580](../documentation/580-d17bf7-fighting-enemy-cost.md)):

- Lab (`recomp/analysis/d17bf7/`, local): level 9 fresh, god mode, 0 to 13 enemies
  fighting near Duke, CPU SPEED 150%, 180 Hz, offscreen on the desktop GPU, dev
  build. A fighting enemy costs 4.8-8.3 ms of emulation-thread time per game
  update (light to heavy fire); at 13: guest code 33%, dispatch 30%, title hooks
  19%, devices 18%.
- Guest callers: generated calls are CPS, so the host stack holds only the
  innermost guest function. New developer-only profiler option `PSX_PROF_GUEST=1`
  (`host_profiler.c`, exported into the framework patch; verified on a pristine
  pinned checkout, 85 files identical) keeps the guest `$ra`, `$sp` and 256 stack
  words per sample; `gstack.py` unwinds exactly from each function's prologue.
- Findings:
  - The skeleton pose `0x80098204` (drawing and hit tests, per-joint helpers,
    normalize, compose) is 1.1-2.3 ms per enemy.
  - Drawing is about 1 ms.
  - The gunfire hit tests (`0x8006d980` -> `0x80076984` -> `0x80076330` ->
    `0x80075f0c`) are 0.3-1.3 ms.
  - The 180 Hz joint blending in `frame_replay.cpp` is 0.3-0.5 ms.
  - The game's own `add` -> `addu` patch of the normalize core `0x800b3d9c`
    sends every call through the overlay loader: 6% of the thread with no
    enemies, 9-10% in a crowd. The generated code never traps, so the EXE body
    is equivalent.
  - The AI decision code itself is cheap.
  - Note 578's "fast-timing edge 15%" was device work nested under the edge.
- Proposals (note 580 section 6):
  1. accept the EXE body for that patch;
  2. a native exact pose;
  3. a native exact hit test;
  4. a cheaper joint blend;
  5. then a native live object pass;
  6. device work off the thread;
  7. emitter direct calls;
  8. the emulated-cycle charge choice.

  Proposals 1-4 estimated at 31-41% of an enemy's cost. Near-tier sizing for
  D17BF8 in section 7.
- Not established: emulated cycles per routine, exact call counts, laptop and
  the TV PC figures.

### D17BF8 - Horde tier: near, medium, far enemies

**Status: Accepted design, in progress as the parent of D17BF8A-E (the user chose [note 585](../documentation/585-d17bf8-horde-tier-design.md) section 11's rundown 2026-11-30; filed at the D17BF5 closeout 2026-11-29).
Dependencies: D17BF6, D17BF7.** [Note 578](../documentation/578-d17bf5-enemy-pool-report.md)
option C.
Toward the user's slaughter maps in the existing levels: the nearest enemies
(the combat count) run the game's own AI; a medium tier runs a lighter,
purpose-built native AI (chase, attack, take damage and die through the
game's own damage, projectiles and animations); a far tier stands, patrols
or masses with little simulation. Enemies are promoted and demoted as the
fight moves, without a visible seam. Also needed: a source of placements
beyond each level's spawner rows (extra placements, waves or spawn points)
and cheaper drawing for hundreds in view (14 dormant enemies in view already
cost 30 -> 24 updates a second). Design report first: tier rules, handover,
what the medium tier keeps of TTK's behavior (a fidelity choice for the
user), placement format, draw budget. New maps are out of scope.

#### Work log

**2026-11-30 - design report (In progress, waits for the user's choices).**
[Note 585](../documentation/585-d17bf8-horde-tier-design.md). No game, title,
framework or setting change. Lab (local): `recomp/analysis/d17bf8/cost.py`,
`prof.py`.

- Measured after D17BF9-BF12 (level 9, 180 Hz, desktop dev build): a fighting
  enemy costs about 3.6 ms of emulation-thread time per game update, a
  standing enemy in view about 1.4 ms (mostly the guest actor renderer, joint
  loop and vertex renderer), out of view almost nothing. 13 spawned: 13.3
  updates a second at CPU SPEED 150%, 20.0 at 200%; the same enemies dormant
  in view 28.5 and 30.0.
- Disassembly: the ground shooters (26, 57, 95, 634, 635, 1044) share the
  data-driven class 6 controller `0x80065040` (AI mode `+0x2ab`, action
  `+0x2a7`/`+0x2a6`, body clip `+0x60`); flyers, alarm units, turrets and
  bosses have handlers in each level overlay; the class handler table is per
  level. Sight is the full round segment query. Corrections to note 431: row
  `+0x29` is the AI kind, `0x800d2548` the AI node table.
- Design: near tier (the game's AI, hurt enemies now counted), medium tier
  for class 6 (M1 the game's controller at a reduced rate, or M2 a native
  horde brain on the game's clips, fire and damage), far tier standing or
  massing; promotion and demotion through the game's AI fields at safe
  moments with hysteresis; a host crowd draw path that skips the guest actor
  renderer; horde rows and nodes in pinned mod memory from a per-level
  placement file with console authoring.
- Proposed child jobs D17BF8A-E (crowd draw first); choices for the user in
  section 9.

**2026-11-30 - UZDoom study and recommended rundown (In progress).** Note 585
sections 10 and 11. UZDoom 5.0.3 on a 23,241-monster slaughter map (local
research copy, private config, Xvfb): 28,434 thinkers asleep cost 6.1 ms a
tic, hundreds awake 7.0-7.6 ms (action functions 1.2-1.3 ms). The source shows
no horde path: Doom thinks on state changes with cadences, wakes by a sight
ladder (REJECT, distance and view cone, then a line walk) and a one-off sound
flood, skips movement at zero velocity, uses a 128-unit grid, draws only what
the BSP walk reaches, and skins models on the GPU from one bone buffer.
Recommended for every choice: the native horde brain built on those cadences,
Doom-gated fire through the game's projectiles, a host-record far tier woken by
a room-pair table and a sound flood, near budget as a setting, fixed budgets,
no emulated cycles for native tiers, the placement file, plus a GPU-skinned
crowd draw with shared poses and instancing and a native grid. Revised
child-job order D17BF8A-E (crowd draw first).

2026-12-01 / D17BF8 / V2:
Scope and decisions: the user moved the horde line to the version after the first release; it leans on level design. D17BF8 and the unfinished D17BF8D2-J are **V2** in the board's Post-release (V2) table, kept and not canceled. D17BF8A-C and D17BF8D1 stay Done; horde mode stays opt-in (`horde on`) and the default plays as before.
Remaining limitations / next action: none for the release; resume by selecting a D17BF8 child by ID.

### D17BF8A - Crowd draw path

**Status: Done (user-accepted 2026-12-01; foundational; the remaining stages continue in D17BF8I). Dependencies: the D17BF8 design.**
[Note 585](../documentation/585-d17bf8-horde-tier-design.md) sections 6 and 11.8.
Enemies in view are drawn without the guest actor renderer `0x80032e78`, its
joint loop and vertex renderer: visibility first (the game's room list, a
distance cull), poses computed once per game update and shared per type, clip
and frame, each type's joint meshes uploaded once, skinning on the GPU from one
bone buffer, instanced draws per type. Near enemies keep the guest draw until
the path is validated. Validation: one enemy drawn by both paths with 0
differing pixels; security monitors and game-owned views still show them; the
180 Hz redraw blends them. Target: 1.4 ms per standing enemy in view down to
0.02-0.05 ms on the emulation thread.

#### Work log

**2026-11-30 - engineering design and cost bound (In progress).**
[Note 586](../documentation/586-d17bf8a-crowd-draw-design.md).

- Mapped the actor renderer `0x80032e78` (kind 2, reached only by `jalr` from
  the object passes and the sleeping copies): early-outs, pose, gameplay
  points (`+0xbc..+0xf4`, `+0x240`), lighting into the render context, the
  joint loop through `0x800292a0` and `0x80010000`, the `+0x5c` frame stamp;
  the plain path for types 57 and 95 has no random draws; the flags a native
  body declines on.
- New developer switch `DNTTK_CROWD_DRAW_BOUND=1` (`enemy_reach.inc`): the
  actor renderer returns at once for a dormant enemy (a native body on the
  D17BF10 table), for measuring only. Default off; Vanilla never reaches it.
- Measured (level 9, 10-12 dormant in view, CPU SPEED 200%, work = thread time
  minus the VSync wait and devices): a standing enemy in view costs 1.11 ms of
  work per update drawn and 0.66 ms not drawn. The guest draw is about 0.45 ms;
  the rest is being a game actor (actor loop, segment queries that pose it,
  redraw publishing), which goes only with D17BF8B's host records.
- Design: crowd records drawn by a native body at `0x80032e78` (stage A1b,
  the near clip's own emit from cached meshes, shared poses at the game-update
  rate, root interpolation outside the redraw's 64-actor table), then a
  skinned instanced vertex stage in the GL backend feeding its existing
  textured fragment program (A2), then D17BF8B's records drawn by it (A3).
- Tests: `ttk-controls-test` 176 groups (stub for the new registration),
  `ttk-input-test`, `ttk-near-test`, `ttk-aim-test`, Python suite OK.
- Next: stage A1b.

**2026-11-30 - stand-in rest poses cached.** Note 588 section 2.
- The native renderer serves the static joint builder `0x800987cc` from a
  cache for stand-ins with unchanged inputs (30,048 reused, 2,174 built in a
  run): a stand-in's draw about 630 -> 470 us.
- A perf profile of the crowd puts the near clip's per-mesh topology
  (`smooth_model_normals`, `coplanar_pairs`) at about 12% and the emit at about
  20%: the next cuts (note 588 section 5).

**2026-11-30 - A1b step 1: exact native actor renderer (needs playtest).**
[Note 586](../documentation/586-d17bf8a-crowd-draw-design.md) section 6.

- `recomp/src/ttk/native_draw.inc` (new):
  - the actor renderer `0x80032e78` with every branch, plus the transform
    `0x800292a0` and its leaves, ported instruction by instruction on the
    D17BF10 table;
  - entry hooks called at the compiled points;
  - the object renderer, the attachment points, effects and `rand` stay guest
    calls.
- Modernized only; no framework or generated change. `near_clip.cpp` gains
  three developer read-outs for check modes (the host packet cursor and the
  packet words).
- Check: 8,320 calls exact, 0 diverged, 7,332,905 GPU packet words identical
  (level 9, 0 to 13 enemies and 13 dormant). The negative control caught
  3,511 of 3,701.
- Cycle charge: 1.034 cycles a counted instruction (within about 2% of the
  original's).
- Stills against off differ by a capture-moment shift: the HUD timer differs
  by 0.04 s; the original through the entry matches off within 124 pixels.
- Speed at CPU SPEED 150%: 5 spawned 19.1-19.7 -> 20.5-21.1 updates a
  second, 13 spawned 14.4-14.6 -> 15.6-15.9, the emulation thread lighter in
  every window.
- Vanilla: no native calls.
- Tests:
  - native suite all 16 programs (`ttk-controls-test` 176 groups);
  - Python 294 OK;
  - `check_jobs.py`, `check_repo.py`.
- Left: the user's playtest (enemy fights and crowds, monitors, 180 Hz);
  then step 2 (crowd records without the guest object renderer).

**2026-12-01 - near clip mesh topology cache (needs playtest).**
[Note 586](../documentation/586-d17bf8a-crowd-draw-design.md) section 7.

- `near_clip.cpp`: each object mesh's smooth-normal weld, face lists and
  coplanar candidates are built once and kept (keyed by list and vertices,
  checked by a signature of the positions and the list), instead of at every
  draw. Exact by construction: the weld from model space under a nonzero
  rotation determinant; the coplanar search on proven candidates only, under
  a Gershgorin bound on the rotation.
- Check: 37,625 lit meshes and 37,640 coplanar rankings, 0 differing (level 9,
  up to a 60 horde); negative control caught 151 meshes. The original object
  search found no coplanar pair in 433,480 draws over 12 levels.
- Speed, a real crowd (horde mode on at the load, 100 created, `fighters 1`):
  11.4 / 11.7 -> 11.8 / 12.3 real updates a second (about 4%). The crowd is
  host-limited (the game in slow motion, 36-38 video frames a second).
  Correction: earlier runs had only about 19 created (cap 45, horde mode
  turned on after the load); their "100 hold 30" is withdrawn.

**2026-12-01 - the horde's 4:3 picture: redraw stream overflows (needs playtest).**
[Note 586](../documentation/586-d17bf8a-crowd-draw-design.md) section 8.
- The user's session: 532 of 536 failed 180 Hz redraws overflowed their GP0
  stream (`RW_OUT_WORDS`, 1,048,576 words), then redraw-only switched off
  repeatedly and the picture turned 4:3.
- Measured peaks: 1,390,535 words (100 spawned), 1,591,185 (200).
- Framework `render_worker.c`: `RW_OUT_WORDS` 4M words (pages touched only as
  far as a stream reaches), a `words_max` counter; the title's stats line
  prints the whole JSON. Patch exported and verified (105 files); CI runtime
  tests pass.
- Lab: 0 overflows with 100 and 200 spawned (12-16 before); no switch-off
  from a failure. The 4:3 picture did not reproduce offscreen; the user's
  retest on the real display decides.
- Modernized only; no framework or generated change.

**2026-12-01 - closed out.** User accepted: the horde played with 6 fighting and the 4:3 picture gone after the redraw stream fix. Remaining stages (host-only stand-in draw, GPU stage, crowd records, faster redraw jobs) move to D17BF8I.

### D17BF8B - Tier manager and Doom wake

**Status: Done (user-accepted 2026-12-01). Dependencies: the D17BF8 design.**
Note 585 sections 4 and 11.3-11.5. Near budget as a setting (default the
level's own count) with hurt enemies counted; far enemies as host records that
cost a counter; a wake ladder (a room-pair table built at level load from the
room portals, distance and view cone, then the game's line test) and a sound
flood over the room portals on each of Duke's shots; fixed budgets; native
tiers charge no emulated cycles.

#### Work log

**2026-11-30 - first version (Needs playtest).**
[Note 588](../documentation/588-d17bf8b-far-tier.md).

- A dormant ground shooter away from Duke goes back to its row (the game's
  removal); the D17BF stand-in shows it. It comes back through the game's
  creation within 600 units of Duke, or inside the original radius with a
  fighting place free, or when hit.
- Stand-ins: 1,024 in a high block, up to 256 drawn a frame, second-cast-list
  rows included. Two bugs fixed (stand-ins not drawn and not wakeable once the
  rows moved).
- Framework: Expansion 1 is 8 MB; cycle-free spans
  (`psx_cycles_free_begin/end`, developer use only, measured to turn the
  limit into slow motion).
- Real-time updates a second in level 9 room 25: 60 spawned 10.8 -> 18.7-19.0,
  100 spawned 8.6-9.4 -> 10.4-10.5. With stand-ins not drawn, 100 run at 29.9;
  the rest is drawing (D17BF8A).
- A stand-in shot woke and took the hit.
- Tests: native suite 16 programs, Python 294 OK, CI runtime tests, patch
  verified (105 files), Vanilla 0 native calls.
- Left:
  - hurt enemies still fight outside the fighting number;
  - the wake ladder and sound flood;
  - the user's playtest.

**2026-11-30 - playtest fixes (Needs playtest).** Note 588 section 6.
- The user's 60-enemy session was a slideshow: every round woke about two
  stand-ins, so firing made the crowd real again, with churn.
- Fixes:
  - one wake per round (the first copy whose body column the path crosses,
    0.6 radius);
  - a 120-tick hold after a wake;
  - hurt enemies counted in the fighting number (strict ranking with 20%
    hysteresis);
  - hurt enemies demoted away from Duke keep their health.
- Level 9, 60 spawned, firing:
  - first person 29 updates a second throughout (100 spawned: 22-25);
  - third person with fighters 4: 13 after firing (was 8.6);
  - with the default 12 fighting near Duke: about 7, the original AI's own
    cost (D17BF8C).
- Tests: `ttk-controls-test` 176, aim, near, input, Python 294, Vanilla 0
  native calls.

**2026-11-30 - the arrival glitch fixed; the fighting cost measured (Needs
playtest).** Note 588 section 7.
- The 4:3 picture and the aim marker on arrival:
  - the render thread's busy refusal counted as a failed redraw and switched
    redraw-only off;
  - framework: `psx_mod_replay_render_job` returns -1 for busy, and the
    title skips that redraw;
  - large spawns are made 8 a frame.
- With the strict ranking the default 12 nearest really fight: 60 spawned,
  first person, about 8.5 updates a second; `fighters 4` 20-30, `fighters 1`
  30. Next: D17BF8C.
- Tests:
  - `ttk-controls-test` 176, Python 294;
  - the 9 CI runtime tests;
  - patch verified (105 files);
  - Vanilla 0 native calls.

**2026-11-30 - horde mode becomes opt-in.** Note 588 section 8.
- After the user's next session (4:3 title card at arrival, the horde
  standing, a slideshow once woken), the far tier, the 1,024-slot growth, the
  horde stand-in limits and the horde wake rule moved behind developer horde
  mode (`DNTTK_HORDE=1`, console `horde on|off`), off by default.
- Default arrival with a 60 spawn: no pillarboxed frames.
- Rebuild one piece at a time, each checked on the real display, starting
  with D17BF8C.

### D17BF8C - Native horde brain

**Status: Done (user-accepted 2026-12-01; foundational; target 6-8 fighting at 30 at CPU SPEED 150% continues in D17BF8J). Dependencies: D17BF8B.**
Note 585 sections 5 and 11.1-11.2. A native state machine for the class 6
ground shooters on the game's clips (locomotion 72-85, pain 220/221, death
157-263): looks 3-4 times a second, re-chooses direction every few steps or
when blocked, fires through `0x80064bd4` gated by a step counter and a
distance roll, sight by the world line test; promotion and demotion through
`+0x2ab`, `+0x2a6`/`+0x2a7`, `+0x2bc` and `+0x29e` at safe moments.

#### Work log

**2026-12-01 - step 1: Doom sight (horde mode).**
[Note 589](../documentation/589-d17bf8c-horde-brain.md).
- An enemy's sight of Duke (`0x800a5958`, the full round segment query
  through every actor on the line) becomes, in horde mode, the world line test
  `0x80060980` alone, as Doom's `P_CheckSight`.
  - A native body on the D17BF10 table, with code-identity guards.
  - It declines outside horde mode, on a wrapped CPU or with changed bytes.
- Level 9, 60 spawned, first person, firing, with the default 12 fighting:
  8.5 -> 19.5 updates a second.
- In 10 samples: 129 attacking and seeing Duke (was 50, with 76 searching).
- Tests: `ttk-controls-test` 176, console syntax, aim, Python 294, Vanilla 0
  native calls.
- Next: waking by sound (a gunshot room flood), then the real-display check.

**2026-12-01 - what limits a horde fight; the exact controller shell.**
[Note 589](../documentation/589-d17bf8c-horde-brain.md) section 5.
- Measured at CPU SPEED 150%: the standing crowd costs almost nothing; each
  enemy running the game's AI does. 60 spawned: 4 fighting 29.9 updates a
  second, 6 26.3, 8 21.6, 12 19; 12 spawned and fighting 19.4, with 1
  fighting 30.0.
- The limit is the emulated CPU budget (an update must finish under 2 fields;
  the host is 60-87% busy). A fighter costs about 140,000 emulated cycles an
  update, its controller about 68,700.
- New developer `native_ctl.inc`: the class 6 controller `0x80065040` ported
  instruction by instruction with every callee a nested guest call; check 891
  exact, 0 diverged, negative control caught 1,279 of 1,279; per-part profile
  (animation runner 24,100, object gather 21,400, brain 15,300).
- Tried and removed: running distant controllers at a cadence (slower, or
  enemies at half speed).
- The user chose to keep CPU SPEED at 150% with native code billing the
  original's cycles; target 6-8 fighting at once at 30.
- Correction: those runs had horde mode turned on after the load (live cap
  45, so only 15-19 created). A real crowd of 100 (horde mode on before the
  load) runs at about 11-12 real updates a second with 1 fighting, limited by
  the host (drawing the crowd).
- The user's session: 100 spawned in level 9, dozens killed; the picture
  turned 4:3. Cause in the log: 180 Hz redraw jobs overflowing their
  1,048,576-word GP0 stream (532 overflows), workers behind, redraw-only off.
  Reproduced (16 overflows in 15 s); the fix belongs to D17BF8A.

**2026-12-01 - closed out.** User accepted as foundational work. The 6-8 fighters target, the medium-ring work and waking by sound move to D17BF8J.

### D17BF8D1 - The second cast list

**Status: Done (user-accepted 2026-12-01). Dependencies: D17BF6 (Done).**
Found in the D17BF8A playtest setup: `spawn enemy 57 x20` in level 9 used only
the level's own 11 rows of type 57; from the 12th spawn on, the farthest live
one was moved, so enemies seemed to vanish. They also landed on one spot.

- The level's own spawner rows stay untouched.
- New rows of our own, with an AI node each, live in mod memory beside them
  (the array moved there at level load, its count raised as rows are added).
- `spawn enemy TYPE` then creates a new, separate enemy through the game's own
  creation, spread over the floor in front of Duke. The enemy pool grows well
  beyond 64.
- Host limits sized for today's crowds (mod memory size, the 180 Hz blend's
  64 drawn actors, the per-frame packet arena) are measured and raised where a
  horde needs it.
- Only types the level loads can be spawned (other levels: D17BF8F and
  D17BF8G).

#### Work log

**2026-11-30 - implemented (Needs playtest).**
[Note 587](../documentation/587-d17bf8d1-second-cast-list.md).

- Framework:
  - Expansion 1 from 1 to 4 MB; the first megabyte keeps its layout (the
    D17BF6 pool stays at `0x9F0DFB00`);
  - high blocks from `0x9F100000` (`psx_mod_alloc_guest_memory_high`);
  - the PIN2 savestate tail (PIN1 saves still restore);
  - `test_mod_memory_pinned.py` extended;
  - patch exported and verified (105 files).
- Title:
  - a 1,024-slot horde pool (the load sees at most 64, then it grows);
  - the second cast list: rows and AI nodes copied to the horde block at the
    same indices, new rows past the total with their own node, created by
    `0x80098f3c`, and a death write-back at the spawner tick;
  - `spawn enemy TYPE [COUNT]` on open floor in rings round Duke;
  - `fighters N`;
  - pool-aware row checks in eight files.
- Lab (level 9 room 25):
  - 100 of 100 new pig cops, live 132 of 1,024;
  - a new one shot dead and its row returned;
  - the list restored by savestates in the same and in a fresh process;
  - 8.6-9.4 updates a second with 132 live at CPU SPEED 150%;
  - Vanilla untouched.
- Tests: native suite, Python 294 OK, CI runtime tests.
- Left: the user's horde playtest. Speed comes from D17BF8A's next steps and
  D17BF8B and C; the 180 Hz blend's 64-actor cap stays.

### D17BF8D2 - Horde placement file, waves and grid

**Status: Todo. Dependencies: D17BF8D1, D17BF8B.**
Note 585 sections 7, 11.7 and 11.9, on the second cast list: a per-level
placement file (groups with count and spread, waves) and developer console
words to author and save it, waves and spawn points, and a native 128-unit
grid for enemy pushes and medium-tier moves.

### D17BF8E - First horde

**Status: Todo. Dependencies: D17BF8A-C, D17BF8D1, D17BF8D2.**
A first horde in an existing level chosen with the user; figures on the field
laptop and the TV PC.

### D17BF8F - Enemies from other levels: ground shooters

**Status: Todo. Dependencies: D17BF8D1.**
A class 6 ground shooter of another level (for example a GOLD AND GUNS gunman
in TIME TO KILL) spawned into the current one. Their controller is the EXE's
own (note 585 section 3), so what must come along is the type's model,
skeleton template, animations, textures (through the second texture bank, as
the borrowed sky and the D66A wheel hub) and sounds, read from that level's
files on the owned disc into mod memory.

### D17BF8G - Enemies from other levels: other families

**Status: Todo. Dependencies: D17BF8F, D22I1.**
Flyers, turrets, alarm units and bosses whose class handlers live in their own
level's overlay (note 585 section 3): run the handler from a copy beside the
current overlay, or rebuild it natively, one family at a time. Mounted types
need D22I1's wall and ceiling placement.

### D17BF8H - Horde on without a level reload

**Status: Todo. Dependencies: D17BF8D1.**
Today `horde on` grows the enemy limit (0x800c56a8) to 1,024 only at the next
level load (`pool_after_load`); after a savestate load, or a `goto` inside the
level already loaded, the limit stays at the load's (45 in level 9) and a
large `spawn enemy` creates only a few, the rest trickling in as kills free
slots. Grow it at once: when the level's pool lives in the horde block (the
game's pool and table pointers point at it), the console request is applied
at the next spawner tick: the slots at and above the current limit cleared,
their skeletons linked, the limit raised. If the pool is not ours, `horde on`
says to reload the level. `horde off` keeps the limit until the next load.
The spawn limit message names `horde on`. Test: a savestate, then `horde on`
and `spawn enemy 57 100` with no `goto`.

### D17BF8I - A cheaper crowd on the host

**Status: Todo. Dependencies: D17BF8A.**
Note 586 stages A1b step 2, A2 and A3, and note 586 section 8. A real crowd of
100 (horde mode on at the load) runs at about 11-12 real updates a second
with 1 fighting, host-limited (the game in slow motion). Drawing about 100
stand-ins is the cost; redraw jobs take about 40 ms with the crowd, so the
workers still fall behind now and then (13 switch-offs in 20 s, none from a
failure). Steps: the host-only stand-in draw (no guest vertex pass, no
transform record for static stand-ins), then the GPU skinned instanced stage
(Polymorph), then D17BF8B's records drawn by it. Measured in real-time
updates a second with horde mode on before the load.

### D17BF8J - 6-8 fighting at 30 at CPU SPEED 150

**Status: Todo. Dependencies: D17BF8C.**
Note 589 sections 5 and 6. The user's decision: CPU SPEED stays 150% and
native code bills the original's cycles. A fighting enemy costs about 140,000
emulated cycles an update (with about 45 live: 4 fighting 30 updates a second,
6 26.3, 8 21.6). Distant fighters do less of the original work, each change
measured and shown to the user: the object gather (21,400 cycles), the three
overlay blend channels (about 7,000), head and torso aim (3,500), then a
native brain in place of `0x800a87cc` (15,300; note 585 option M2). The
developer controller shell `native_ctl.inc` (exact, with a per-part profile)
is the base. Then waking by sound (a gunshot room flood).

### D17BF9 - Patched normalize runs its compiled body

**Status: Done (closed out 2026-11-29). Dependencies: D17BF7 (Done).**
[Note 580](../documentation/580-d17bf7-fighting-enemy-cost.md) sections 5 and 6,
proposal 1; result in [note 581](../documentation/581-d17bf9-normalise-compiled-body.md).

The game rewrites `add` to `addu` at `0x800b3dbc`/`0x800b3dc0` inside the vector
normalize core `0x800b3d9c` ([note 83](../documentation/83-opening-responsiveness.md)),
so every call runs the cached overlay variant through the overlay loader (5.8%
of the emulation thread with no enemies, 9-10% in a crowd). No generated `add`
traps, so the EXE's compiled body is the same function. Accept it for exactly
these two words (a recorded code-identity equivalence, codegen hash unchanged).
Validate: the note 83 native/interpreter comparison against the EXE body, PGXP
equivalence of the ADD/ADDU words, 0 differing pixels, Vanilla screenshots
byte-identical; measure the thread with 0 and 13 fighting enemies (`recomp/analysis/d17bf7/`).

#### Work log

**2026-11-29 - implemented (Needs playtest).**
[Note 581](../documentation/581-d17bf9-normalise-compiled-body.md).

- Framework: recorded code-identity equivalences in `memory.c`
  (`dirty_ram_text_register_equivalent`).
  - A differing word passes the static-text range check only as a
    registered (image word, live word) pair at its own address. The check
    runs only after the byte compare fails, is a pure function of live
    bytes and image, and is never cached.
  - New CI runtime test `test_text_equivalent.py`; counter
    `text_equivalent_accepts` in `dirty_ram_stats`.
- Title: `record_normalise_equivalence()` in `frame_replay.cpp` records the two
  ADD -> ADDU pairs when Modernized activates (`DNTTK_NORMALISE_EQUIV=0` for
  A/B). Codegen hash unchanged.
- Exactness:
  - The emitted C for EXE and patched bytes differs only in the two
    `PGXP_ALU` words, and matches the static body.
  - PGXP treats ADD and ADDU in one case.
  - Same-state comparator on entry `0xB3D9C`: 930,049 segments, 0
    divergences (level 9, 8 enemies, 1,800 frames); off-path negative
    control 0 segments.
  - Modernized pictures: an on/off pair with 0 differing pixels.
- Comparator fixes:
  - `lockstep_func` reports `observers_quiet` and takes an `entry` filter.
  - The replay entry state comes from the dispatching `CPUState` (title
    hooks use copies).
  - `psx_mod_read_*` reads are suppressed from lockstep record and replay:
    the `widescreen_active()` read of `0x800C27BC` caused two false
    divergences.
- Cost (same binary A/B, 180 Hz, CPU SPEED 150%):
  - Thread 56% -> 53% with no enemies; 10.9 -> 11.5 updates a second
    with 13 spawned.
  - Dispatch 27.2 -> 20.7 ms per update; `overlay_flush_leave` gone.
- Vanilla does not record the pairs and is unchanged (`run.py --vanilla` lab:
  0 accepts).
  - The static path checks pending interrupts at the routine's entry. The
    overlay route reaches them through wrappers that can defer.
  - Vanilla times updates from the emulated clock, so byte-identical
    Vanilla pictures cannot be promised on the static path. Enabling it
    there is the user's choice.
- Tests: Python 294 OK, the 7 CI runtime tests OK, framework patch exported
  and a pristine pinned checkout plus the patch matched all 103 files.
- Left: the user's playtest (a fight in a crowd).

**2026-11-29 - playtest and closeout (Done).** The user played two crowded
areas in Modernized with the change on: level 8 from a save state (9 enemies
to 1), then the level 5 corridor fight (43 to 28 live).
- A watched session (226 two-second samples, up to 57 live) held 30 game
  updates a second except one sample at 20 as the corridor fight opened, with
  no hitch report for it. Emulation thread at most 0.61 of a core.
- Host quiet (load 1.2-2.8, only the game's threads busy). The one slow second
  after the first fight came with the emulation thread almost idle and an
  unanswered debug query (a menu or pause, most likely).
- User accepted: no gameplay issue in these two character-heavy areas.

### D17BF10 - Native skeleton pose and actor hit test

**Status: Done (user-accepted 2026-11-29: the native skeleton pose; the actor
hit test moved to [D17BF12](#d17bf12---native-actor-hit-test)). Dependencies:
D17BF9 (Done).**
[Note 580](../documentation/580-d17bf7-fighting-enemy-cost.md) proposals 2, 3
and 8; part 1: [note 582](../documentation/582-d17bf10-native-skeleton-pose.md).

A native host port of the skeleton pose `0x80098204` with its per-joint
rotation builders (`0x8002a564`-`0x8002b4d8`), normalize and compose, entered
through an entry hook and writing the same joint matrices and GTE state (the
D23N2 pattern, note 456; note 477 replays `0x80098204` exactly). Then the actor
hit test under the round segment query (`0x80076984` -> `0x80076330` ->
`0x80075f0c` -> `0x80074b18`), optionally reusing a pose already built in the
same update with unchanged inputs. Modernized only; Vanilla keeps the original
code. A check mode compares every store and GTE state; damage trace A/B. The
emulated-cycle charge (the original's, or less in Modernized extended) is a user
choice. Expected 0.8-2.0 ms per fighting enemy per game update.

**Work log, 2026-11-29 (part 1: the native skeleton pose; Needs playtest).**
[Note 582](../documentation/582-d17bf10-native-skeleton-pose.md).

- Framework: a trusted native-function table in the game dispatcher
  (`dirty_ram_register_native_function`; one load and branch while empty;
  entered like the compiled body, a decline runs it). Debug counters in
  `dirty_ram_stats`. New CI runtime test `test_native_function.py`. Exported
  into the framework patch; a pristine pinned checkout plus the patch matched
  all 104 files.
- Title, `native_pose.cpp` (Modernized only):
  - `0x80098204` and 14 routines it calls, ported instruction by instruction
    onto the live CPUState: every register, HI/LO, every store in order with
    the dead stack frames, and the GTE register file. The four GTE commands it
    uses run on the register file directly.
  - The two common aim helpers are native. The head aim runs the game's code
    as nested guest calls.
  - The two entry hooks on ported routines are called at their points.
  - Error paths decline. The text of all 15 routines must be native-safe.
  - Codegen hash unchanged.
- Exact: the check mode (`DNTTK_NATIVE_POSE_CHECK`) compares all main RAM, the
  scratchpad, the enemy pool, all registers and the GTE against the original
  from the same state.
  - Final code, level 9, 13 spawned: 9,114 calls, **0 divergences**.
  - Coverage: both callers (drawing 4,115, hit tests and others 4,999) and
    every aim branch.
  - Every development stage was also exact, and so were the redraw workers.
  - The negative control (`DNTTK_NATIVE_POSE_FAULT=1`) was caught on every
    check.
- Cycles: the default charge is the original's least-squares fit (924 a
  joint + 78 an aim joint - 119 a call; the original averages 12,676 a call).
  `DNTTK_NATIVE_POSE_CYC=0,0,0` charges nothing (note 580 proposal 8). That is
  the user's choice and undecided.
- Cost, desktop dev build, 180 Hz, CPU SPEED 150%:
  - host time a pose 107.8 -> 33.4 us;
  - level 9, 5 spawned: 18.4 -> 18.85 updates a second;
  - 13 spawned: 13.05 -> 14.0, thread 0.99 -> 0.94 of a core;
  - charging nothing: 20.0 and 15.4.
- Pictures: on/off pairs 1,255 and 3,973 differing pixels against 221,086 and
  220,887 for off/off and on/on controls (the frame-landing noise of note 581).
- Vanilla: not registered (0 native calls).
- Tests: Python 294 OK, CI runtime tests OK.
- Remaining: part 2, the actor hit test (proposal 3), and the cycle-charge
  decision.

**2026-11-29 - closeout (Done).** User playtest with the native pose on: no
problem with the enemy animations, in combat or death poses; user accepted.
Done for the native pose, with the
default cycle charge (the original's fit). The actor hit test (note 580
proposal 3) moved to D17BF12. Charging the pose no emulated cycles
(`DNTTK_NATIVE_POSE_CYC=0,0,0`, note 582 section 3) stays an open choice for
the user.

### D17BF11 - Cheaper 180 Hz joint blending

**Status: Done (user-accepted 2026-11-29). Dependencies: D17BF7 (Done).** [Note 580](../documentation/580-d17bf7-fighting-enemy-cost.md)
proposal 4; result in [note 583](../documentation/583-d17bf11-joint-blend-cache.md).

`frame_replay.cpp` recomputes joint quaternions at every present (`blend_rot`,
`to_quat`, `from_quat`, `append_xf`; 0.25-0.4 ms per fighting enemy per update
on the emulation thread). Convert each joint's keyframes once per game update or
move the blend to the redraw workers; give `psx_mod_function_entry` a direct
table. Pictures identical at 180 and 120 Hz (0 differing pixels).

Work log, 2026-11-29 (Needs playtest):
- `blend_rot` split into `decompose` and `blend_dec`. Each captured joint
  matrix and object transform keeps its decomposition beside it
  (`ActorState::dec`, `Frame::xf_dec`): computed at its first blend, reset at
  recapture, reused about 17 times. Same arithmetic operation for operation
  (no `-march`, no fast-math).
- Framework: `psx_mod_function_entry` probes an open-addressed table of each
  address's callbacks in registration order instead of scanning all 83 hook
  addresses. A registration builds a new table and old tables stay allocated.
  New CI runtime test `test_function_entry_table.py`, added to `ci.yml`.
  Framework patch exported; a pristine pinned checkout plus the patch matched
  all 105 files.
- Exact: `DNTTK_BLEND_CHECK=1` compared every blend against `blend_rot`.
  - 180 Hz, level 9, 0/5/13 spawned: 3,052,483 compared, 0 differing.
  - 120 Hz, 0/13 spawned: 1,227,071 compared, 0 differing.
  - Negative control `DNTTK_BLEND_FAULT=1`: 676 of 673,460 caught.
- Cost (dev build, 180 Hz, CPU SPEED 150%, `DNTTK_BLEND_TIME=1`, A/B
  `DNTTK_BLEND_CACHE=0`): the blend per game update fell from 138-140 to
  91-106 us with no enemies, and from 653-1,719 to 415-1,135 us with 13
  spawned. In `perf`, `psx_mod_function_entry` fell from 1.50% to 0.30% of
  the game's samples. With no enemies the emulation thread fell from 0.58 to
  0.51-0.55 of a core. Updates a second with 5 or 13 spawned stayed inside
  the fight noise (12.4-13.7 at 13).
- The worker-side blend was not pursued: after the cache the blend is 0.4% of
  samples. The camera blends keep the old path.
- Vanilla: lab launch normal, no blends run. Python 294 OK, CI runtime tests OK.
- Remaining: the user's playtest.

Closed out, 2026-11-29 (Done): user accepted.

### D17BF12 - Native actor hit test

**Status: Done (user-accepted 2026-11-29 after playtest; split from D17BF10 at its closeout).
Dependencies: D17BF10 (Done).** [Note 580](../documentation/580-d17bf7-fighting-enemy-cost.md)
proposal 3; [note 582](../documentation/582-d17bf10-native-skeleton-pose.md)
section 8.

- Port the actor hit test under the round segment query `0x8006d980` (D10G,
  note 387): `0x80076984` -> `0x80076330` -> `0x80075f0c` -> `0x80074b18`.
- Use the D17BF10 native-function table and its exactness check (all memory,
  registers and GTE against the original from the same state, with a negative
  control).
- Its skeleton poses already run natively through `0x80098204`.
- Respect the title hook on `0x80076330`.
- Validation: the check mode, plus a damage-trace A/B (`DNTTK_AIM_TRACE`).
- Optionally, reuse a pose already built in the same update with unchanged
  inputs (repeat rounds of the shotgun or Gatling test the same actors).
- Cycle charge: the original's by default, as in D17BF10.
- Expected 0.2-0.8 ms per enemy per game update under heavy fire.
- Modernized only; Vanilla unchanged.

**Work log, 2026-11-29 (Needs playtest).** [Note 584](../documentation/584-d17bf12-native-actor-hit-test.md).

- Native body at `0x80076330` (every caller: gunfire actor query, movement
  segment query, E use finder) in `recomp/src/ttk/native_hit.inc`, included
  by `native_pose.cpp`. Ported: `0x80076330`, the pre-test `0x800755ac`, all
  three actor tests (`0x80075f0c`, `0x80075840`, `0x80075bfc`), the box
  clipper `0x80074b18` with its faces and planes, `0x8002afe4` and the GTE
  leaves. The pose runs on the native pose directly. Drafted with a lab
  translator from the owned EXE (`analysis/d17bf12/xlate.py`, local) and
  reviewed. The entry hook of `0x80076330` is called at its point. Declines on
  a sandboxed or recording CPU. No framework edit.
- Exact: 0 divergences over 80,000+ compared calls (level 9 with 13 spawned;
  level 8 with the native pose off); negative control caught.
- Cycle charge: 356 + 1.332 an instruction + 30 a divide (+0.5% of the
  original on level 9, -8.5% on level 8).
- Cost: host time a call 65.0 -> 29.4 us. The hit-test group goes from 0.476
  to 0.125 ms per enemy per update, plus 0.161 ms for the native itself (net
  about 0.19).
- Damage A/B: the first centered shot matched (same check, same damage).
  Vanilla: 0 native calls.
- Not done: pose reuse within an update (the optional item).

**Work log, 2026-11-29: closed out (Done).** User playtest: nothing seemed off and enemies responded normally. User accepted.
Decided at closeout: the port is tracked title code like `native_pose.cpp`
(small exact rebuilds of game routines, as a decompilation would make; rule
added to `AGENTS.md`), and the cycle charge stays the original's (the user
tried `DNTTK_NATIVE_POSE_CYC=0,0,0 DNTTK_NATIVE_HIT_CYC=0,0,0` and felt no
difference).

### D17BG - Sandstone room ceiling face drops out to black

**Status: Done (user-accepted 2026-11-10: closed as not a player fault; software OpenGL notice added).** Found in D41F (note 439):
a ceiling face in the sandstone room (UI slot 8) showed black on some frames.
It happens only in the offscreen test runs (Xvfb, Mesa llvmpipe): llvmpipe
samples wrong texels for a perspective-textured triangle it clips at the
framebuffer edge, in one of the two display buffers. On the real display
(NVIDIA) the face showed in every sample (30 and 180 Hz). No code changed.
Closed as not a player fault; a software OpenGL now gets a launch-log line
and a one-time main menu notice (install the graphics driver). [Note 440](documentation/440-d17bg-ceiling-dropout.md).

### D40 - Switch renderer live in game (EDuke32-style)

**Status: Done (user-accepted 2026-11-03; closeout authorized; [note 371](documentation/371-d40-live-renderer-switch.md)). Dependencies: D17AR6 (renderer choice), D39G (Done).**
User, 2026-11-03: switching renderer on the fly, as in EDuke32, was
requested. In EDuke32 the renderer (`setrendermode` / the video menu) changes
immediately, mid-game. Here OPTIONS > DISPLAY > RENDERER (Polymorph / Classic)
applies only on the next launch.

Known from intake (not yet audited): `run.py` passes the choice as
`DNTTK_WORLD_RENDERER` and, for Classic, defaults `DNTTK_UNIFIED_GEOMETRY`,
`DNTTK_HOST_VISIBILITY` and `DNTTK_REDRAW_ONLY` to 0. Several readers latch the
environment once in function statics (`screen_flash_classic()`, host
visibility, `frame_replay.cpp`), and the near-clip packet arenas, redraw
workers and render replay state are sized and chosen per frame from them.

Scope:
1. Survey every consumer of the four switches (and anything derived: arenas,
   replay workers, present tint, unified geometry caches, host visibility
   state) and classify each as switchable per frame, at a frame boundary, or
   needing a level reload.
2. One runtime renderer state (in RenderState / mod memory as appropriate)
   replacing the latched getenv reads; environment and profile only seed it at
   launch. Explicit developer overrides keep winning.
3. The OPTIONS entry applies on Confirm, mid-level, at a clean frame boundary
   (no torn or black frame, no packet arena overflow, redraw workers resynced),
   and still saves the preference. Optionally a console command (`renderer
   polymorph|classic`, like EDuke32's `setrendermode`) and a debug port command
   for tests.
4. Flashes follow the switch: a Polymorph tint in flight stops cleanly on
   Classic; Classic's frozen quads stop on Polymorph (D39G).

**Acceptance:** switching both ways repeatedly mid-level, in third and first
person, while moving, firing, frozen and during a flash, at 60/120/180 Hz,
shows the chosen renderer from the next frame with no crash, stall, missing
geometry or stale state; savestates load correctly after a switch; the choice
persists; Vanilla stays Classic and unchanged; native regressions; user's
playtest.

### D46 - Apartment mirror shows the outside when Duke turns left

**Status: Done (user-accepted 2026-11-08; [note 414](documentation/414-d46-mirror-portal-depth.md)). Dependencies: none known.** User, after the
D41H playtest: in slot 8 (the apartment), turning Duke to the left makes the
mirror pop into the outside, not noticed before. Unknown whether it is a regression and from which job
(candidates to check: the D41C/D41H host-drawn lit Duke and models, D17
host visibility and unified geometry, the D40 renderer switch); compare with
dynamic lights off, `light smooth off`, `DNTTK_DUKE_LIGHT=0`, the Classic
renderer and Vanilla, and older builds if needed. Work only on a private copy
of the player's slot 8 (never the player's saves or cards). Acceptance:
reproduce on the copy, name the owner of the wrong mirror view with evidence,
fix it game-wide (not for this mirror only) and matched shots before and after
turning left; user playtest.

Work log 2026-11-08: reproduced offscreen on a private copy of UI slot 8
(file 7): from about yaw 55 the mirror shows the outdoor wall behind the
bathroom. Same in Classic, with lights off, original draw distance and the
other host culling switches off. Owner: the game's portal walk listed street
rooms 5 and 6 (blanking room 6's pieces restored the reflection), because the
portal rectangle test uses `camera+0xa0` (the depth of Duke) as its
near-portal limit, and in the eye view Duke's draw returns before storing it
(nearer than H), so it stayed at the third-person 5386. `camera_target_near`
(first_person.inc) completes the original `max(depth, H)` for that case:
`camera+0xa0` = H (160) for the main camera's own target, Modernized only,
`DNTTK_TARGET_DEPTH=0` to compare. Matched before/after shots over a full
left turn (60, 180 Hz, Classic): the mirror keeps its reflection; the street
through the doorway is unchanged; third person and Vanilla identical.
`ttk-near-test`, `ttk-input-test`, `ttk-aim-test` pass; `ttk-controls-test`
stops at a pre-existing assertion with or without the change. Remaining:
user playtest; other mirrors and first-person doorways elsewhere not
surveyed.

### D52 - Security camera screens: low frame rate and glitches over them

**Status: Done (user-accepted 2026-11-09: the cams are stable, and cams 2 and 3 show no enemies; closeout authorized 2026-11-09; [note 430](documentation/430-d52-security-cameras.md)). Dependencies: none known. Follow-up: D17BF.**
User: in slot 9 the security cameras display at a seemingly low frame rate
with graphical glitches over them; check the three cams, find the cause and
fix them. Work
only on a private copy of UI slot 9 (file 8); never the player's saves or
cards. Find the three camera screens, measure how often each screen's image
changes against the game and display rates, capture the glitches, and name
the owner of each fault with evidence (original game behavior, the 120/180
Hz redraw workers, Polymorph, D17 host visibility or culling, D41 lighting,
the D46 target-depth fix). Fix it game-wide (every security camera, not just
these three), Modernized default; Vanilla unchanged in play. Acceptance:
matched before/after shots of all three screens at 60 and 180 Hz, a measured
screen update rate, and the user's playtest in slot 9.

**Work log (2026-11-09, Needs playtest).** Lab `recomp/analysis/d52/lab.py`,
private copy of UI slot 9. The monitors open with the action (left mouse);
the view is the alternate camera `0x800d7010` (Duke +0x224 bit
`0x20000000`, D35K). Two faults. (1) Frame rate: the composition draws from
`0x800da488`, the alternate camera or the player's camera
(`0x8002620c..0x8002626c`), but the 120/180 Hz redraws interpolated only
`0x800d6eb0`, and recorded objects only drawn through it. So the security
picture moved at the game's 30 fps, and with the late camera the newer- and
older-list redraws (D10H8) alternated between two camera positions. Old
build, 180 Hz: pan in whole 0/3/6 px game-frame steps, 7 of 39 shot pairs
identical. (2) Glitch: a dark slab across the middle camera's picture, from
the object near clip drawing faces wholly nearer than H, which the original
drops: the camera's own housing (only `DNTTK_NEAR_CLIP=0` or `=world`
removes it). Fix: `composition_camera()` and `game_camera_view()`
(near_clip.cpp); redraws capture, interpolate and write the drawn camera
(switches are cuts; late mouse view, body camera and room walk only for the
player's camera), and record objects drawn through it; in a game-owned view
the object near clip leaves all-near faces to the original. After, 180 Hz:
no identical pairs, 1-2 px in-between steps, about 500 game-camera blends a
run, first and third person and Classic; the slab is gone in matched shots
at camera heading 350; exit back to Duke's view clean; ordinary play takes
the same paths (`game_camera_blends` 0). The right camera's see-through
block is the original's water. `ttk-near-test`, `ttk-aim-test` pass;
`ttk-input-test` (no D52 file) hung on the desktop display after its
rebuild. Remaining: user playtest; Vanilla not compared on screen (pad
injection did not move Duke); other levels' cameras and `0x800da488`
scripted views not visited.

**Work log (2026-11-09, revision 2, Needs playtest).** User: better than
before with the higher frame rate, but enemies on the security feed glitch
in and out, apparently only on monitors 2 and 3. Reproduced at 180 Hz on the middle monitor: an enemy in
2 of every 8 shots while the camera barely moves; the same at 60 Hz (no
redraws), with every host renderer switch off, in Classic and in the build
from before D52. A per-tick list of the actors the game drew showed actor
`0x801cff94` (draw kind `0x80032e78`) in 3 ticks of 18, its position and
room different almost every tick (rooms 43, 76, 31, 48, 34, 67, 54...),
each one a spawner record (`*0x800de720`, type 26 and 123). With
`DNTTK_ENEMY_REACH=0` it stopped. Cause: D17AQ dormant enemies spawn far
spawners while the live cap (12 in level 0) is full, so the spawn check
`0x8009926c` asks the replacement `0x80099048`, which keeps the farthest
live enemy by the `0x800675d4` distance and replaces it unless the new
spawner is farther. That distance is `0x7fffffff` once an axis differs by
32768, so every far spawner tied with the far enemy and replaced it: one
actor round-robined between them, and an enemy in a watched room existed
one tick in six. Vanilla could not be compared on screen (the savestate
loads frozen there), but the original's spawn radius (about 25552) never
reaches saturated distances. Fix (`recomp/src/ttk/enemy_reach.inc`, in the
existing range-test hook, Modernized Extended only): with the cap full, a
spawner counts as in reach only if the enemy that replacement would remove,
worked out on the host with the original's saturated distances, is farther
from Duke than the spawner by exact distance; every replacement now brings
a nearer enemy in, so none can repeat. Guards added for `0x80099048` and
`0x800675d4`; counter `churn` in the reach debug JSON. No new game hook, no
regenerated code. After: the actor keeps one position, the middle monitor's
enemy pixels stay 0 in 40 shots at 180 Hz, the right monitor draws the same
16 objects every tick; slot 9 walking and turning: cap 12, live 12, 10
dormant, 474 tie replacements refused. Those far rooms now show no enemy,
as in the original. `ttk-near-test` and `ttk-aim-test` pass;
`ttk-controls-test` does not link (`gpu_vram_peek` from
`level_lights.inc`, D41D1, before this change). Strips in
`research/before-after/D52/enemy-flicker-*.png` (local). Remaining: user
playtest.

### D53 - Security monitors, Duke 3D style: camera overlay, screen art, light, toggle

**Status: Done (user-accepted 2026-11-09; revisions 1-7: Duke 3D TV and camera frame, edge culling fix, keypad and power-switch glow, FEED screen text, brighter screens, glow ring; [note 432](documentation/432-d53-security-monitors.md)). Dependencies: D52 (Done), D41D1 (Done). Follow-ups: D53A, D41K.**
User, slot 9: Duke3D had a recognizable overlay on the security cameras, so
the player knew it was a security cam view; TTK lacks it, and the subway
screens are easy to walk past because their design does not read as
monitors. Bring that back. Scope, game-wide (every security monitor
and camera view, not slot 9 only):

- **Camera overlay.** While a monitor view is up (composition camera is the
  alternate camera, D52), draw the Duke 3D camera overlay: four corner
  brackets, the "REC" lettering in the top left bracket and the blinking red
  record light (EDuke32 `G_DrawCameraText`, CAMCORNER 2482/2483 and CAMLIGHT
  2484, blink on `totalclock & 16`). Original TTK-style art, made in Photon
  Studio, not the retail tiles.
- **Monitor screen art.** Replace the dark glass of the TTK monitor face with
  a screen in the spirit of Duke 3D's VIEWSCREEN (tile 502: black terminal
  with "SECURITY" and status lines) inside a TV-style bezel like tile 638,
  so the screens read as screens. Original art per the D08A28 texel density
  and style guide (note 265); verify in game.
- **Screen light.** The screens give off a soft cool light (D41D1 texture
  emitters).
- **Settings toggle.** "Security monitors: TTK / Duke 3D" (Modernized default
  Duke 3D). TTK draws the original screens and no overlay. Vanilla
  unchanged.

Process: research (EDuke32 source and the "securitycam" save, user screenshot
`research/screencaps/Screenshot_2026-11-09_11-56-20.png`, reference tiles
`research/screencaps/tile0502.png`, `tile0638.png`), then a design proposal
artifact for user approval, then buildout. Acceptance: user playtest in slot
9 with both toggle values.

**Work log (2026-11-09, Needs playtest).** Proposal artifact approved: TV
face B, overlay in the 4:3 area, screen light. User during the buildout: TVs
a little bigger than those in TTK; then much closer to Duke3D's security
screen, matching its colors; the bezel's bottom did not line up, so study
the Duke3D one further; and drop the subway element for a generic asset.
Built: `security_monitor.cpp`
swaps the LEVEL00 monitor mesh (found by shape) for a guest copy of a 620x620
TV mesh at the near-clip object entry, drawn from the second texture bank
(TV atlas at x 0..255, shared with the D17AO1 sky); the original is restored
whenever the host path cannot take it. Glass unlit by room and dynamic light,
cursor blink, faint flicker, an olive light per TV (0.9, radius 1800), and
the camera frame in the present pass (framework patch). Art: original,
Photon Studio (`recomp/assets/ui/security-monitor`), painted in Duke 3D's
style and palette values, no tile pixels. Option: OPTIONS > GAMEPLAY >
SECURITY MONITORS, schema 72, `--security-monitors`. Lab (private slot 9
copy): DUKE 3D at 60/180 Hz, first and third person, camera frame and blink,
TTK and Vanilla originals; `ttk-near-test`, `ttk-aim-test`, profile and UI
art tests pass; `ttk-controls-test` still fails to link (`gpu_vram_peek`,
D41D1, known). Before/after in `research/before-after/D53/` (local).
Remaining: user playtest in slot 9 both ways; light strength tuning; other
levels' monitor meshes (LEVEL05/09) unverified.

**Revision 2 (2026-11-09, Needs playtest).** User after the first
playtest: the TV disappears entering peripheral vision, the box sides look
like stretched pixels, the record dot's white glow does not work, and the
console by the door should light at its controls. Cause of the vanish
confirmed: props are culled by their own bounds (+0x4c), TTK's smaller panel;
monitor props now carry the TV's bounds in the Duke 3D look (composition
hook, restored for TTK). New 128x32 / 32x128 side strips, flat recess, glow
removed from the record light, and a green console light (type 17 console,
found by shape, 1.8 / radius 900, DYNAMIC LIGHTS). Lab: matched 180 Hz edge
sweep with and without the bounds fix, monitor use still works, console and
side before/after in `research/before-after/D53/`; `ttk-near-test` passes.

**Revision 3 (2026-11-09, Needs playtest).** User: only the console's
controls should glow, and the TV light went off far from the control room.
The controls are a separate one-quad prop (type 477 keypad on the console's
right section); it is now drawn self-lit (a guest copy as a gouraud quad at
color 255, no dynamic light) when found lying on the console; the console
light is removed (point lights barely brighten these props). The 9000-unit
TV light range cut is removed. Lab: keypad 1.7x-2x brighter, desk unchanged;
3 TV lights published along a walk to the far door.

**Revision 4 (2026-11-09, Needs playtest).** Screen text made generic (any
number of cameras): of four mocked-up row sets the user chose B:
FEED LIVE / LINK SECURE / TAPE REC. Atlas rebuilt in Photon,
checked in game (slot 9).

**Revision 5 (2026-11-09, Needs playtest).** User, slot 10: make the power
button and the sign above it emit light and look striking. Usable
keypads (type 477, subtype set) glow on walls as on the console; the
lightning power sign (type 481) beside one is self-lit with an electric
breath and crackle, and a pulsing electric blue light throws a halo on the
wall. Lab at the user's slot 10 save: before/after and pulse strip in
`research/before-after/D53/power-*.png`; console keypad unchanged.

**Revision 6 (2026-11-09, Needs playtest).** User, slot 9: brighter
screens, only the screens. Screen faces' self-lit level 140 to 230
(`DNTTK_SCREEN_LEVEL`); bezel, box and wall light unchanged. Matched shots:
text about 1.6x brighter, bezel and wall equal.

**Revision 7 (2026-11-09, Needs playtest).** User: the border is too dark
when the lights go off; a touch of light haze around it was wanted. Added a self-lit
additive glow ring: a haze gradient layer in the atlas (Photon) and four
mitred strips in front of the bezel, sorted just nearer than the TV's opaque
faces (translucent faces are painter-only). Lab: full ring, steady at 180 Hz,
third person fine. Also stood up D41K (props in dynamic light).

### D53A - Security monitors keep a low-res live picture as you walk away

**Status: Done (user-accepted 2026-11-21; [note 527](../documentation/527-d53a-security-feed.md)). Dependencies: D53 (Done).**
User: in Duke3D, after leaving a screen it keeps showing a low-res picture
as Duke walks away until it resets; that was wanted here. EDuke32: after the use key, the VIEWSCREEN sprite stays
active and keeps rendering its camera into a small tile (refresh every
`ud.camera_time` clock ticks, 4 by default, about 30 per second) while the
player is within `VIEWSCREEN_ACTIVE_DISTANCE` 8192 units; past that the
screen resets to tile 502 (`actors.cpp` VIEWSCREEN case, `sector.cpp`
viewscreen refresh, `game.cpp` tsprite swap). For TTK: after leaving a
camera view, draw that camera's view at low resolution into the monitor's
screen face until Duke walks out of range, then back to the D53 idle
screen. Needs a second scene pass to an offscreen target in Polymorph.
Duke 3D toggle value only. Acceptance: user playtest in slot 9.

Work log, 2026-11-21 (Needs playtest; [note 527](../documentation/527-d53a-security-feed.md)).
User at selection: it has to be as cheap as possible; stop if it becomes
unrealistic. It stayed cheap: no new renderer. The camera view is one more
redraw job in the existing workers (the saved alternate camera written into
the worker's image with Duke's view bit), drawn into a reserved renderer
cache entry, then shrunk by a small framework pass into a 96x96 rectangle of
the second texture bank (double buffered, gamma 0.75), which the used TV's
screen face samples at self-lit 220. At most 15 pictures a second, only
while that TV is on screen and Duke is within 8192 of it; a load, a level
change, the TTK look or leaving the range resets the screen to SECURITY.
Render threads now share the emulation thread's second bank texture.
Evidence (offscreen, real GPU, private copy of the D52 slot 9 save): the
feed at 180/60 Hz, first and third person, render threads off; none at
FRAME RATE ORIGINAL, in the TTK look or Vanilla; 15/s with the TV in view,
0 without; range, reuse and load resets; cost at 180 Hz facing the TV: GPU
clock-weighted 9.3 % to 10.05 %, presents 180 either way. Native near, aim
and controls tests, 268 local tests and the CI runtime tests pass; the
exported framework patch applies to the pinned framework. Before/after in
`research/before-after/D53A/` (local). Limits: a panning camera keeps the
direction it had when the player looked away; needs a FRAME RATE other than
ORIGINAL. Remaining: the user's look in slot 9 on the real display.

Closed out, 2026-11-21: the user accepted it and authorized the closeout.
Done. Before/after pairs (local) in
`research/before-after/D53A/`.

### D17BH - Translucent horizontal bands over the bottom of the screen

**Status: Done (user-accepted 2026-11-15, closeout authorized). Dependencies: -.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: two or more translucent horizontal bands across roughly
the bottom quarter of the display, now and then. They disappeared on their
own, then returned after restarting the game and loading a save. Related in
look only: D17P (distant black bands, Done).

Work: catch it first (ask the user for a screenshot or savestate if it
cannot be reproduced; capture the presented frame and the redraw state when
it shows). Suspects to rule in or out: redraw-only frames presenting stale
or partly written images, snapshot tiles, the output pass, HUD or overlay
quads. Compare with redraw-only off (`[TTK redraw-only] off` in the log).
Acceptance: no bands in the user's normal play or after loads.

Work log, 2026-11-15 (Needs playtest; [note 475](../documentation/475-d17bh-redraw-vsync.md)).
User, 2026-11-15: still seen; slot 1 reproduces best; settings Modernized,
Polymorph, AUTO (180 Hz), 4x, exclusive fullscreen; the agent may use the
real display.
- D50G does not explain them (all reports predate it; its pre-fix A/B shows
  wrong colors on world polygons that move with the camera; UI slot 1's
  tunnel draws no stand-in).
- Nothing in the presented image: offscreen at 180 Hz on private copies of
  UI slot 1 (184 composed shots, turning, walking, three loads) no stripes;
  `PSX_RT_VALIDATE` 1,356 of 1,357 redraws exact (the exception at a load,
  whole-picture timing, no band); temporal blending is off.
- Cause (code, CONFIRMED): `present_replay_vsync()` gave swap interval 0 to
  every redraw present (vsync only with developer `PSX_REPLAY_VSYNC=1`), so
  VSYNC ON did nothing above 60. Exclusive fullscreen under Cinnamon is not
  composited: tear lines, held almost still by a pacer at the panel's rate.
  Tearing is at scanout, so captures cannot show it.
- Fix (framework patch): the player's VSYNC (on, off, adaptive) applies while
  redraws present no faster than the panel; presents go to the middle of the
  refresh after the last one (blank phase from swaps that waited); swap-interval
  and once-a-minute `[present swap]` log lines; OPTIONS text, run.py help,
  launcher line and GAME_MANUAL updated.
- Real display, exclusive 180 Hz, UI slot 1 copy: before 179.8 presents/s
  with swap interval 0; plain vsync fell to 96 (swaps waited, pacing went to
  every 2nd refresh); final 178.0 presents/s, game 59.9-60, mean swap 0.19 ms,
  about 1-2 % of presents one refresh late. Borderless 177.8; a composited
  window 179.5 with no late seconds. VSYNC OFF still gives swap interval 0.
  No `nvidia-modeset` timeouts.
- Vanilla: route differences equal run-to-run noise. Local tests 259, 1
  pre-existing failure (`test_primitive_trace`).
- Remaining: the user's eyes: no stripes in normal play and after loads,
  and whether the occasional repeated refresh shows in turns. One-launch A/B
  of the old swap: `PSX_REPLAY_VSYNC=0 python3 recomp/tools/local/run.py`.

User accepted, 2026-11-15; closeout
authorized. In the same closeout the local test `test_primitive_trace` (failing
since unified geometry became the default; CI skips it, it needs the owned EXE)
was fixed: the unified fixture's prop draws now pass distinct object pointers
(s2) so the trace sees several instances, and an `emit` may carry 4 corners
(one GT4 per unclipped quad, D17AM2). Local tests 259, all pass.

### D17BI - OBEY OR DIE magazines on a desk flicker

**Status: Done (user-accepted 2026-11-20, [note 522](../documentation/522-d17bi-flat-props.md)). Dependencies: -.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: two magazines on a desk at the far end of an apartment
room in OBEY OR DIE flicker excessively. Suspected: depth fighting between
the magazines and the desk top (coplanar). Work: find the objects, check
their depth against the desk in Polymorph's host-depth path, fix the class
(coplanar decals on props) rather than this desk. Acceptance: both magazines
steady from every angle, not floating; Vanilla unchanged.

Work log, 2026-11-20 (Needs playtest). Found in OBEY OR DIE room 8, the
upstairs apartment off the alley: desk object `0x801d82e8` (type 196) and
two magazines `0x801dccd8`/`0x801dcc78` (type 932, one flat textured quad
each). Primitive trace: every magazine corner lies exactly on the desk top
plane; they are separate static props, so the D17W coplanar ranking (one
mesh) never compares them and the D17D contact allowance lifts both by the
same 2 units, a depth tie decided by rounding as the view moves. The game's
own packets (`DNTTK_NEAR_CLIP=0`) are steady. Fix (game-wide,
`near_clip.cpp`): a scene mesh whose vertices all lie within half a unit of
one plane is a flat prop and takes 4 units of contact instead of 2 (host
pieces and scene-depth packets); depth only, so nothing floats. Developer
`DNTTK_FLAT_PROP_CONTACT=2` restores the old rule. Same route from the test
save: magazine area in the desk crop steady and growing with the fix (drops
at most 4 pixels), erratic before (down to 3 pixels, drops of 16); matched
loads of 12 lab saves differ only in animation; Vanilla loads; local tests
268 OK. Test save: UI slot 12 (the ladder save it replaced is in
`research/savestates/d17bl-2/`). Needs the user's look on their display.

Closed out, 2026-11-20: the user accepted it and authorized the closeout.
Before/after shots (local) in
`research/before-after/D17BI/`.

### D17BJ - GOLD AND GUNS cabin ceiling should show the sky (UI slot 9)

**Status: Done (user-accepted 2026-11-17, [note 504](../documentation/504-d17bj-cabin-sky.md)). Dependencies: D17AO1.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14, UI slot 9 (their correction from slot 10; the 13:09 save,
GOLD AND GUNS): a cabin's ceiling area is bright or open and should look
like the sky already given to the start of GOLD AND GUNS. Work: find what
the ceiling draws, reuse the existing sky (D17AO1, D17O) where it fits; no
seams or black gaps; ask before treating an authored gap differently.
Acceptance: the user's UI slot 9 shows the sky there at high FOV.

Test save (2026-11-15): a private copy of UI slot 9 (runtime slot 8, the
2026-11-14 13:09 save, GOLD AND GUNS) with the player's cards, in
`recomp/analysis/d17bj/cards` (local, ignored; hash-checked identical when
copied). Test on this copy; the player is free to save over their slot.

Work log, 2026-11-17 (Needs playtest). The save looks up a vertical shaft
whose top is open: nothing is drawn there, so the cleared background shows
black. It carries no face painted with the small sky picture (primitive
trace: none emitted or processed), so D17AO1, which requested the borrowed
sky only while a painted face was in view, never drew it. Change
(`sky_borrow.h`): a level with a painted sky and no sky of its own (GOLD AND
GUNS only) draws the borrowed Duke Hill sky behind every composition; the
sky routine draws behind the world, so only uncovered pixels change. No
per-opening data. Same-camera off/on survey (a temporary per-composition
gate, removed): 24 views in the cabin shaft, the lava cavern beside it and
the level start; the only black that became sky is the cabin opening (seams
and tunnel ends are dark texels). Cabin shows the sky at 180 first and third
person and 120 first person; the start shaft is unchanged; 180 Hz in the start
tunnel 59.88 fields/s, 1442 images, 0 misses (off: 60.0, 1441, 0);
`ttk-sky-test` ok; local unit tests OK. `ttk-controls-test` does not link
before or after (pre-existing). Offscreen only; needs the user's look at
UI slot 9 on their display.

Closed out, 2026-11-17: the user accepted it and authorized the closeout.
Done.

### D17BK - The picture pops from 4:3 to 16:9 after a load

**Status: Done (2026-11-17: does not reproduce at HEAD; the user's field laptop test passed; no code change). Dependencies: none.**

User, 2026-11-16 (field laptop, also seen in the automated runs on its
screen): when the game loads, the picture pops from 4:3 to 16:9.
Measured on the desktop (offscreen, UI slot 2's savestate, shots after the
load): frames 8 and 14 after the load show 4:3 with black margins, frame 20
on is 16:9. The framework widens the world cull at once
(`psx_ws_x_margin`, gpu.c: it deliberately does not wait for game-mode
detection) but the presentation waits for game-mode detection to see 3D
frames again. Work: keep the widescreen presentation across a savestate
load (and a level load) when the state before it was 3D gameplay, or
classify the restored frame at once; Vanilla and menus unchanged.
Acceptance: no 4:3 frame after a load in matched shots, at 60 and 120.

Work log, 2026-11-16 (tried, reverted): TTK classifies with the GTE
detector (`gte_game_mode`, 45-frame hysteresis; `s_frame_count` is the debug
server's counter, not in a savestate). A title call after a savestate load
that stamped the detector when 0x800c27bc read 1 (single-view gameplay) made
frame ~14 wide in UI slots 5 and 12 but not UI slot 2, and frame ~8 stayed
4:3 everywhere: after a load the presents come from the redraw path, which
the render threads classify with their own gpu.c copies (render_copy/rc_*,
own detector state), and the present ring only records main-path presents.
A fix must give the render-thread copies the classification too (or
publish it with the slot, like `slot_ws_margin`). Reverted; nothing left in
the tree. Lab case `ring` (present ring dump) in the desktop d23ab lab.

Work log, 2026-11-16 later (tried, reverted): stamping the detector inside
the savestate restore itself (boot_state.c, when 0x800c27bc reads 1) left
frame ~8 after the load 4:3 in all four tested saves (UI slots 2, 5, 8 and
12), so the classification is not the cause. INFERRED: the first frames
after a load present the restored canonical 4:3 picture from the save's
VRAM; the wide margins come from a host surface that is empty until the
game draws its first new frame (about 8-15 frames after the load). A fix
decides what to show until then (hold the restored picture centered and
fill the margins from the first new frame, or keep the last picture until
it), not detection.

Work log, 2026-11-17 (measured, no code change): a fresh lab
(`recomp/analysis/d17bk/`, local: `probe.py` with a private profile from the
lab base profile and a copy of the lab card; `ana.py` classifies each shot by
its side columns) took back-to-back present shots from the first shown frame
after each load. `present_shot` is taken inside the GL present, so it covers
redraw presents too, and the present ring has no presents for frames 2-5
after a savestate load (the load pause), so the first shot (frame 4-9) is the
first picture the player sees. Every shot was 16:9 and every ring entry after
the load `wide`:
- desktop offscreen, UI slots 2, 5 and 8: BALANCED 60, SIMPLE 60, PRETTY 60,
  ULTRA 120 (3 redraw workers) and pure AUTO;
- field laptop (HEAD fe18de2 plus the D23AF work, built 2026-11-17), pure
  AUTO (BALANCED, up to 120 images a second), offscreen and on its real
  60 Hz screen, each slot loaded twice;
- loads started from the pause menu (Escape), the quick load menu, the main
  menu's LOAD GAME (drawn over a 3D backdrop, so already wide), the title
  screen, and the pause menu's LOAD GAME, the last with 60 shots across the
  confirm;
- debug level loads (`level 1`, `level 2`, `level 5`) on both machines: the
  game's own fade to black, the loading screen presented wide with its tiled
  backdrop, then wide gameplay.
The first picture after a savestate load lacks the HUD and has the lights
still coming in (D41W), which can read as a jump, but its width is 16:9.
Yesterday's frames 8 and 14 at 4:3 (no files kept) are not reproduced; which
change since then removed them is not established (candidates in between:
D23AD/D23AE presentation pacing, D50A load audio, D23AF1/D23AF2). Acceptance
(no 4:3 frame after a load at 60 and 120) is met in these measurements;
remaining: the user's check on the field laptop. If it recurs, note the
load path (savestate menu, F9, LOAD GAME, level exit) and the settings.

Closeout, 2026-11-17: the field laptop was brought to 87c7fc6 and rebuilt
(its uncommitted D23AF edits, already in main, kept in a stash); two loads on
its real screen at pure AUTO were 16:9 from the first shown frame. The user
ran the load test there (F3 LOAD GAME, F6/F9, the pause menu's LOAD GAME,
LOAD GAME after a launch, a level change) and accepted. Done with no code
change.

### D17BL - The sky flashes while climbing a ladder (UI slot 12)

**Status: Done (user-accepted 2026-11-20). Dependencies: none.** [Note 518](../documentation/518-d17bl-eye-room.md).

User, 2026-11-18 (desktop): climbing this ladder, the skybox appears
briefly. Evidence: the user's UI slot 12 savestate at the ladder,
copied (read only, the original untouched) to
`research/savestates/d17bl/` (`state_800AB6FC_slot11.pst` with its `.ttk`
and `.thumb`, saved 2026-11-18 00:32; local, never committed). Test on a
copy of that file, never the player's slot.

Work: reproduce the climb from the save, find which frames show the sky
and why (world pieces or a room missing from the host visibility walk, a
near-clip or budget fallback, or the sky drawn over the world), and fix it
in the game-wide rule, not for this ladder. Acceptance: no sky visible
during the climb in matched frame captures at 60 and at the player's
frame rate, the rest of the view unchanged, Vanilla unchanged.

Work log, 2026-11-20 ([note 518](../documentation/518-d17bl-eye-room.md)):
reproduced from the save on the first private run (7 of 60 shots were the sky
fill with only the ladder; also with Classic, DRAW DISTANCE ORIGINAL and at
60; never in third person or Vanilla). Cause: the ladder climbs through a
ceiling hatch, and the camera's room word (camera +0x90), from which the
portal walk finds every visible room, stayed in the lower room for about 20
game frames after the first-person eye had passed above the hatch. New
game-wide rule `recomp/src/ttk/eye_room.inc` (Modernized only): the walk starts
in the room the eye is in, found through the camera room's portal planes
(room boxes overlap, so a box test alone cannot tell) or, outside the box,
the joined room whose box holds it; only the walk's start room changes, never
the game's state. The host world pass also draws the game's room through the
whole view while the eye is inside the hatch slab. Result: 0 sky shots at
180 (two runs), 120, 60, Classic, ORIGINAL draw distance and the climb back
down; the trace (1659 walks, workers included) shows no walk left in the
lower room with the eye above the hatch. The player's other 11 saves: no
moves in first person, identical load pictures with the rule on and off.
Limit: Classic can still show a thin sky strip beside the opening in the
frames inside the hatch slab (Classic frozen). The user's save was restored
to UI slot 12 at their request; the save it replaced is kept in
`research/savestates/slot11-before-d17bl-restore-20261119/`. Needs playtest:
climb the ladder on the real display at the player's frame rate.

Work log, 2026-11-20 (the user saw a kind of small ladder in the
distance): the far end of the shaft room's corridor (brick panels between
wooden posts, the level's own frames 11000-15000 units on) reads as a small
ladder; identical with the rule off, ORIGINAL draw distance and Classic. No
change; note 518.

Work log, 2026-11-20, revision 2 (user video): with the eye level with the
hatch the lower half showed the sky fill and the ladder below. The walk
starts in the shaft room with the eye on the hatch plane, where the opening
is inside the near plane; the host pass now also draws every room behind an
opening the eye is within 48 units of. Not reproduced in the lab with or
without it; savestate asked for.

Work log, 2026-11-20, revision 3: reproduced on the user's new UI slot 12
save. The opening sits below the lower room's real ceiling, so with the eye
between them the lower room (60) was never listed. The host pass now also
draws the room behind an opening whose box holds the eye within 256 of the
opening's plane. Fixed at the spot; climb and other saves unchanged.

Work log, 2026-11-20, revision 4 (user: W/S at the spot still shows the
ladder through a gap): caught on the real display during the user's play
with a screenshot watcher and the new `DNTTK_HOST_VIS_TRACE=1`. From the
shaft, room 60's top band (above the opening's plane) is in view while the
opening is off screen; room 60 is now drawn whenever the eye is over the
opening within 768 of its box. Real-display W/S run: no gap, nothing left
undrawn.

### D53B - No impatient idle lines while watching a security camera

**Status: Done (user-accepted 2026-11-21; [note 531](../documentation/531-d53b-no-idle-lines-at-camera.md)). Dependencies: D52 (Done). Follow-up: D53G.**
Source: the user's long playthrough on 2026-11-14 (spoken commentary, tidied into a list).

User, 2026-11-14: while watching a security-camera feed Duke sometimes
says his impatient waiting lines, which does not fit: the player is busy.
Work: find what starts the idle timer's lines and hold it while a camera
view is active; normal idle lines return after leaving the camera. Check
both Modernized and Vanilla (Vanilla keeps the original unless the user
decides otherwise). Acceptance: no idle lines during a long camera view.

Work log, 2026-11-21 (Needs playtest): reproduced offscreen on a private copy
of UI slot 9 (LEVEL00 security room): during a camera view the original idle
countdown (`player+0x240`, routine `0x80053038`) ran on with a neutral pad and
started a waiting fidget about every 10 s (65, 68, 66 in 30 s); fidget 66
carries a voice-length sound about 1 s in. `console_idle.inc` (the D26K
console hold) now also holds the countdown while Duke `+0x224` has the view
bit `0x20000000`, latched for the continuous view (the input epoch advances
every update there), with its own readiness check since the view moves the
camera off Duke. Leaving resumes the original countdown. Modernized only.
Evidence: 40 and 45 s views with the timer held at 2980-2990 and no fidget;
idle resumes after the view; new `ttk-controls-test` D53B group fails without
the change and passes with it (157 groups); unit tests 268 OK. Remaining: the
user's playtest; the hold covers every alternate-camera view, not only
security cameras.

Work log, 2026-11-21, part two (Needs playtest). The user was not sure
any of Duke's idle behavior was playing, even away from a security camera;
then asked for the fix in D53B, with mouse look counting as activity and Duke
leaving the idle state the moment the player interacts, and chose: a playing line finishes, keep the holster but
redraw at once, keep the ~10 s delay. Cause: Modernized walk mode held the
original Walk bit, which the idle routine counts as activity, so Duke never
idled in walk mode with capture on (25 s, timer 3000); the camera view was the
one place without the bit. The original also holds input until a fidget ends
(61 frames for W, first shot about 1.4 s after fire). Change: a player
activity clock in `pc_input.cpp`; the Walk bit is let go after 0.5 s idle with
Duke standing; activity (keys, movement, mouse or stick look of 3+ counts, not
the Walk modifier) resets the countdown, ends a fidget in the same update, and
after an idle holster requests the weapon again at the 2x draw rate. Evidence:
idle in walk mode (holster about 8 s, fidget 65 at 16.4 s); W in a fidget:
walking at frame 7, weapon ready at 13; mouse: fidget over by frame 4; fire
after the holster: first shot at frame 18; camera views still idle-free with
capture on; run mode unchanged; native D53B idle-owner and input groups (158
and both input groups pass), unit tests 268 OK. Remaining: the user's
playtest, in particular the snap-out pose change in third person; crouched
idle not covered.

Work log, 2026-11-21, part three (Needs playtest). Requested: Duke always
reholsters a weapon he lowers (in first person a lowered weapon alone looks
wrong); an options switch for idle animations on, voice only or off; a Duke
talk toggle in SOUND as in EDuke32; the speech slider may gray out too.
Built:
IDLE ANIMATIONS (GAMEPLAY) ON / VOICE ONLY / OFF and DUKE TALK (SOUND), schema
81, `--idle-animations`, `--duke-talk`. ON: third person holster, fidget a
second later, weapon back by itself after the fidget; first person plays as
VOICE ONLY. VOICE ONLY: weapon kept, the fidget-66 lines (143, 329, 330, 331)
said through the original say on the same idle cadence. DUKE TALK OFF: every
speech line plays at zero gain (timing kept, SPEECH value untouched); SPEECH
shows MUTED in gray, and VOICE ONLY is gray and inert. Speech findings: one
XA line table and say wrapper, no second speaker found (not every line heard).
Evidence offscreen with capture on for each mode, output peak 1503 muted
against 7251; native, music and profile tests pass. Not seen: the OPTIONS
screens themselves. New backlog D53G (first-person idle poses).

### D17BM - A wall panel sometimes shows dimmed instead of lit (UI slot 12)

**Status: Done (user-accepted 2026-11-20). Dependencies: -.** [Note 524](../documentation/524-d17bm-power-panel-stays-lit.md).

User, 2026-11-20: in slot 12 this panel sometimes shows oddly dimmed rather
than lit; switching it on turns the panel on, and a power-on animation or
light-up would fit, but the dimmed look is wrong. The screenshot did not reach the agent's session;
first step: ask for it or find the panel in UI slot 12 (private card copy).
Work: find which panel and what draws the dimmed look (the game's own off
state, our lighting or bake, D53-style screen art, or a renderer fault), and
why only sometimes. Then give it a clean off look and a short power-on
light-up when it is switched on. Acceptance: the panel never shows the odd
dimmed look; switching it on lights it up cleanly; Vanilla unchanged.

User, selecting the job (2026-11-20): it does not always reproduce, so the
interactive wall panel should simply stay on, with no animation, and present
well. The power-on light-up is
dropped; acceptance: the panel is always lit, steady, before and after use.

Work log, 2026-11-20 (Needs playtest):
- The panel: LEVEL00's wall power switch, keypad type 477 (object slot 38;
  E sets +0x35 and swaps model 0x80142980 for 0x801429e0) under the
  lightning sign type 481. Since D53 both are drawn self-lit in Modernized
  with a blue-white wall light; unlit, that light turns the bolt dark olive.
- Cause, reproduced: D53's scan kept the glowing models in host-side slots
  that every second rescan emptied, and redraw workers keep the host state
  they were forked with, so the panel was unlit for long stretches depending
  on when the workers were forked. Live frames only, old executable, the
  user's save: bolt lit, then 0 bright pixels for 23 shots (about 460
  frames), then lit; the unlit frames match the save's thumbnail.
- Fix (`security_monitor.cpp`): keypads and power signs are recognized by
  their models when drawn, in every process; the sign is steady at 255 and
  its light steady at its former peak (no pulse); the glow block is
  allocated on the first live frame, before workers fork.
- Evidence: new executable lit in 60 of 60 live-frame shots and at 180 Hz
  in 10 of 10 before and 30 of 30 after using the switch; Vanilla
  pixel-identical; local tests 268 OK. Shots in
  `research/before-after/D17BM/` (local).
- Remaining: the user's playtest (UI slot 12, and the room on entering).

User, 2026-11-20: confirmed fixed and accepted. Done; the lab is trimmed to its scripts.

### D17BN - Floor blood splatter flickers again (UI slot 12)

**Status: Done (user-accepted 2026-11-21, [note 525](../documentation/525-d17bn-blood-lit-side.md)). Dependencies: -.**

User, 2026-11-20, after accepting D17BM: a new slot 12, the same spot as the
slot 12 just examined, shows the blood splatter on the ground flickering
again; it was thought fixed and must be fixed thoroughly.

Test save: UI slot 12 (saved 2026-11-20 22:18, level 0, TIME TO KILL,
looking down at a large blood splatter on the tiled floor), copied to
`research/savestates/d17bn/` (local, never committed). Load private copies,
never the player's card.

Known history: D17K (coplanar ground blood, slot 12) and D17AT (ground
decals and small props stable on any surface; blood pools drawn as host
decals, [note 348](../documentation/348-d17at-decal-stability-report.md))
fixed it before; D17AU (no shimmer at all) was canceled when D17AT
satisfied the user. Suspect first: D57F revision 4 (2026-11-20, [note
523](../documentation/523-d57f-crystal-slot-glow.md)) now draws flat
semi-transparent mode 1 small-model faces (blood) opaque, which sends them
down D17AT's decal path with depth and rank; check whether that changed the
blood's depth handling or overlap between pools (`DNTTK_BLOOD_OPAQUE=0`
restores the old draw for an A/B). Also check D57F revision 7's 8-unit bake
snap and D17BI's flat-prop contact lift (4 units, `DNTTK_FLAT_PROP_CONTACT`).

Work: reproduce at the save at 180 Hz (and 120), measure the flicker
(matched frame strips, while still and while turning or walking), find the
owner, and fix it game-wide so blood never flickers against the floor or
against other blood, without moving blood off the floor (no sliding) and
keeping D57F's solid color. Verify on the real display (Polymorph, user
display at 180 Hz). Acceptance: no blood flicker in UI slot 12 while still,
turning or moving; other levels' blood also steady; Vanilla unchanged.

Work log, 2026-11-21 (Needs playtest). Not D57F: this pool's packets are
already opaque, so D57F's solid-blood and stain rules never apply; blob
order, the D17AT blob depth rule, runtime depth and the chosen bake floor
were all measured steady. Owner: the floor bake lighting
(`DNTTK_MODEL_BAKE=0` removes it). The shader lights a model fragment from
the lit or unlit side of the floor chart by which side of the floor plane it
lies on (D41P); blood lies on the plane, so view-dependent rounding flipped
straight-edged parts of the pool between bright red and near black. Fix
(game-wide, `near_clip.cpp`, `model_depth.inc`): a D17AT decal's lighting
position is lifted 16 units off its face toward the eye; the polygon and its
depth do not move. Developer `DNTTK_DECAL_LIGHT_LIFT=0`. Slow turn at
180 Hz: changed blood pixels per image 4215 -> 2731 and no spike images (the
rest is texture crawl), 120 Hz and the real display the same; color
(68.6, 3.6, 1.3) as Vanilla (72, 6, 4); D17AT's slot 7 and 11 fixtures
unchanged; Vanilla loads; `ttk-near-test` PASS; Python suite 268 OK. A
deferred blob depth pass was tried, measured no difference and was reverted.
The user offered a full blood reimplementation; not needed for this cause,
kept as the next step if anything still flickers. Needs the user's look at
UI slot 12 on their display.

Closed out, 2026-11-21: the user accepted it and authorized the closeout.
Before/after sheets (local) in
`research/before-after/D17BN/`.


### D17BO - Subway train flickers as Duke walks (UI slot 12)

**Status: Done (user-accepted 2026-11-22; [note 535](../documentation/535-d17bo-train-floor-origin.md)). Dependencies: -.**

User, 2026-11-22, closing D41Y: in the newly saved slot 12, walking forwards
and backwards makes the train to the left of the shot flicker.

Test save: UI slot 12 (saved 2026-11-22 03:08, LEVEL00, the subway tunnel:
Duke at (13571, -6009, 42585) on the track bed, the train car alongside on
the left, its windowed side running down the tunnel), copied to
`research/savestates/d17bo/` (local, never committed). Load private copies,
never the player's card.

Not yet investigated: a single offscreen look on the D41Y lab (2026-11-22)
saw the scene but held `w`/`s` moved Duke only about 30 units, too little to
show it. Reproduce first with the player's real input (walk forwards and
back at the player's frame rate, 180 Hz), then classify: what flickers (the
train's side faces, its windows, the ground or wall behind), whether it
appears in LIGHTING ORIGINAL and Vanilla, and on the real display as well as
offscreen. Known neighbors to rule in or out: D17Q (wall/surface flicker),
D17AT and D17BI (depth fighting of flat and coplanar faces, [note
522](../documentation/522-d17bi-flat-props.md)), the D41 dynamic lights on a
large model (light list changes as Duke moves), the occluder fade on near
props, and redraw/interpolation (D23N1). Fix the system, not this train.

Acceptance: walking forwards and backwards past the train in UI slot 12 at
180 Hz on the real display, the train shows no flicker; the same fix holds
for other large models and levels; Vanilla unchanged; the user agrees.

Work log, 2026-11-22 (Needs playtest). Lab `recomp/analysis/d17bo/`
(local), private copies of UI slot 12. Single shots never caught it (they
land on one image phase); a new developer burst capture of every presented
image did: walking forwards then back, 60 of 360 images showed the train's
whole side blinking between warm lit and gray while the world stayed
steady; RELIT and ENHANCED only, not ORIGINAL or Vanilla, not the D41X/D41Y
prop lamps. Owner: the D41P model bake. The train (static prop, model
`0x8011c41c`, 9,471 units long) finds its floor from its origin rebuilt from
the view, and that origin (z 39932) sits exactly on D57F's 8-unit snap
boundary next to a cell line (39936): the view's sub-unit rounding, which
differs between a live image and its redraws, sent the lookup to floor 12413
or 12409 in turn. Fix, game-wide (`near_clip.cpp`): a static prop drawn by
the prop loop (`0x80032288`, record in s2, mesh at +0x44) looks up its floor
from the record's exact position (+4) when it agrees with the view's to 16
units; other models keep the snapped view origin. Developer
`DNTTK_EXACT_ORIGIN=0` (A/B), `DNTTK_EXACT_ORIGIN_TRACE=1`. Evidence: 360-image
bursts at 180 Hz, RELIT 67 -> 0 flashes, ENHANCED 79 -> 0, 120 Hz 0, switch
off 52 (returns); one floor (12413) for every lookup; 21-level survey with no
fallback; Vanilla loads, no flashes; `ttk-near-test` PASS; Python suite 269
OK; runtime patch applies to the pinned commit. Ruled out on the way (see
the note): renderer, precision, subdivision, shadows, smooth light and
quads, open models, depth, and perspective-correct vertex color (tried,
no change, reverted). Framework (developer): `present_shot` `count` bursts
and `.raw` output. Needs the user's look at UI slot 12 on their display.

Closed out, 2026-11-22: the user accepted it and authorized the closeout.
Before/after (local):
`research/before-after/D17BO/`. Follow-up backlog: D41Z (the caged wall
lamps in the new UI slot 12 give no light).
### D17BP - GOLD AND GUNS sky patch in the cavern ceiling (UI slot 10)

**Status: Done (user-accepted 2026-11-23; closed out; [note 550](../documentation/550-d17bp-cavern-roof-gap.md)). Dependencies: -.**

User, 2026-11-23: a patch of sky has opened up in the cavern on GOLD AND
GUNS. Evidence: the user's UI slot 10 savestate (runtime file
slot09, level 3, saved 2026-11-23 02:13), copied (read only, hash-checked
identical to the player's file) to `research/savestates/d17bp/`; work from
private card copies, never the player's slot. The thumbnail shows a dark
cave ceiling with one flat pink-purple quad of sky in it.

Lead, not verified: D17BJ ([note 504](../documentation/504-d17bj-cabin-sky.md)) made an open ceiling
in this level's cabin show the level's sky; check first whether that rule
(or another sky/ceiling path) also catches this cavern face, and compare
with Vanilla, ORIGINAL world settings and the Classic renderer to see
whether the original game draws it too.

Work: find the face and the rule that draws sky there; fix by rule (no
per-level data); the cabin of D17BJ must keep its sky. Acceptance: the
cavern ceiling draws as rock in the user's playtest, D17BJ's sky unchanged.

Work log, 2026-11-23 overnight ([note 550](../documentation/550-d17bp-cavern-roof-gap.md);
the user's overnight list named D17BJ, taken as this job, whose lead it
is): with the borrowed sky off the patch is black: room 16's roof mesh has a
hole (six unshared, sloped edges, about 2000 across; no face of any room and
no prop covers it), a gap in the original geometry that the game draws
black. D17BJ's always-on sky showed through it. Room flags and painted light
do not tell it from the cabin's shaft; the shape does. `sky_borrow.cpp` now
reads the level's mesh once a level (and after a load) for open shaft tops
(level rims of unshared wall edges at a room's highest point: GOLD AND GUNS
room 45, the cabin, only) and draws the borrowed sky while a painted face
was left out (D17AO1) or while a shaft room is shown (host walk, or the
game's portal walk in Classic). Cavern: black, as the original; cabin and
start shaft: sky as before; Classic the same. Limit: the gap is black, not
rock (filling it is geometry, a possible follow-up). Needs the user's look.

Revision 2, 2026-11-23 ([note 550](../documentation/550-d17bp-cavern-roof-gap.md)):
the user saw only a black patch on the ceiling - either add depth and a
halo, or patch it with the rock texture (their new UI slot 12 shows the
start shaft's depth). The call: patch with rock. The gap is one missing
cell of the roof's grid; `find_shafts` now also joins the non-rim unshared
edges into loops and caps each roof gap (near level, upper quarter of the
room, corners on the grid round one missing grid point) with a piece in the
game's world format: a fan of tile triangles with the neighboring roof's
texture entries and painted colors, drawn with its room by the host
visibility pass, in a mod-memory block the redraw workers read. GOLD AND
GUNS: one cap (room 16); doorways and pit rims are not caps. The cavern now
shows seamless rock in all three modes and in 40 consecutive 180 Hz
presents; cabin and start shaft keep their sky; Classic keeps the black gap;
Vanilla untouched. Needs the user's look (UI slot 10).

User review of revision 2, 2026-11-23: accepted. Awaiting the closeout
instruction.

Closed out 2026-11-23: user accepted. Done.

### D17BQ - Slot-12 room sky gap and lopsided geometry study

**Status: Done (user-accepted 2026-12-05; [note 615](../documentation/615-d17bq-hall-roof-on-grid.md)). Dependencies: D17AM, D70. Follow-up: D17BR.**
Source: the user's playtest notes on 2026-12-04, during D70.

User, 2026-12-04: in the room of the user's slot-12 save, the surface under
the crosshair shows the sky where the building's outside is solid: another
gap left from the original geometry, like earlier D17 fixes. The room is
also lopsided: the sloped ceiling shows five texture squares on the left and
four on the right before it drops straight down, while the floor is four
tiles wide on both sides. The automap suggests void space beside the right
side, as if the room were cut off early.
Work: copy the save first (never the player's file), identify the level and
room, then study the room's geometry in an artifact (room and mesh dump,
plan and section views, the automap's floors and lines): why the ceiling
and floor disagree, whether a technical limit (room size, grid, portals,
vertex budget) explains it, and what lies in the void. Then fix the sky gap,
and if it is safe the room's shape, locally (this room only), as earlier
level fixes did. Acceptance: no sky through the wall from any angle; the
room's change touches no other room; before/after shots.

Work log, 2026-12-05 (Needs playtest; [note 615](../documentation/615-d17bq-hall-roof-on-grid.md)).
Save copied to `research/savestates/d17bq/` (identical to the player's
file); lab `recomp/analysis/d17bq/` (local). LEVEL 10 room 7: a 9-cell hall
whose gable roof has its ridge on the grid line x -8192, half a cell off the
floor's center (the grid has no line there), 4 cells on one side and 5 on
the other at 512 per cell; the short side's eave is 512 above its wall top,
an open strip 8 cells long over void. Room 8 next door has the same roof over
10 cells, centered. The user and a friend had found the off-center ridge;
the user set the rule that level geometry stays within the game's grid and
conventions (AGENTS.md; guide filed as D17BR) and chose the on-grid flat
crown: `sky_borrow.cpp` finds an off-center gable with an open short eave
(LEVEL 10: room 7 only) and draws a rebuilt roof, 4-1-4 at the same pitch,
both eaves on the wall tops (40 tiles in one piece of the roof cap block,
copied texture entries and painted colors; old faces left above it).
Evidence: the strip's sky pixels 2930 -> 0 from the user's view; flat crown
and closed ends along the ridge; 0 in 40 presents at 180 Hz; level 9 and
level 3 caps unchanged; Vanilla no scan. Pairs in
`research/before-after/D17BQ/` (local). Limits: Polymorph only (Classic keeps
the original), collision unchanged, real display not checked.

Closed out 2026-12-05: user accepted. Done.

### D17BR - Level geometry guide: grid and design conventions

**Status: Done (user-accepted 2026-12-05; [note 617](../documentation/617-d17br-level-geometry-guide.md)). Dependencies: D17BQ (the case that raised it).**
Source: D17BQ, 2026-12-05. The user set the rule that level geometry work
adheres to the game's own standards (its grid, format and level-design
conventions) and asked for a guide, with a deep research component, unless
it is already known and written. What exists: one line in
[note 62](../documentation/62-d11b-near-clip.md) (world vertices: x/z bytes
x 1024, y byte x 128, GT3 0x60 and GT4 0x61 records), the room-table and
piece reads in `sky_borrow.cpp` (D17BP, D66C, D22H5) and notes 550 and 559;
no guide.
Work: survey every level's world mesh (offscreen, private copies; all
rooms) and write a focused note: the room table (origin, piece list, prop
lists), the piece and face formats (vertex words, painted colors, texture
entries and their corner mapping, flags), the grid and its limits (room
origin steps, byte ranges, room size), and the measured design conventions:
texture tile per cell, roof and ramp slopes in use (height steps per cell),
wall and ceiling heights, gables and ridges on odd and even widths, how
rooms meet at portals, how the designers handled cases the grid cannot
express (D17BQ's half-cell ridge). Add a checklist for geometry fixes (stay
on the grid, reuse the level's texture entries and vertex colors, touch one
room, Vanilla and Classic behavior, before/after). Acceptance: a reviewed
note the AGENTS.md rule points to, with per-level statistics from the
survey.

Work log, 2026-12-05 (Needs review; [note 617](../documentation/617-d17br-level-geometry-guide.md)).
New tool `recomp/tools/local/level_geometry_survey.py` (read-only; tests
`recomp/tests/local/test_level_geometry_survey.py`) reads the D61 atlas RAM
dumps of all 32 level indices and, from the owned disc, each `LEVELxx.BIN`,
and writes `research/level-geometry/` (local). Campaign: 790 rooms, 2980
pieces, 172809 vertices, 132518 faces. Findings in the note:
- Format: `LEVELxx.BIN` loads as one block (portals, water boxes, room table,
  pieces, texture entries; no pointers in the file). The game writes the
  piece count, the list pointers, some room flags (the secret bit 0x4
  among them), the vertex light bit 0x10, and masks the light phase to
  5 bits. Room +0x10 is a copy of the origin (790 of 790). Piece header
  +0x04..+0x10 are the exact bounds of the referenced vertices (2980 of
  2980). Vertex counts are padded to a multiple of 3. Every world face is
  single-sided with flags 0. Every world texture is 4-bit.
- Grid: every campaign origin on the grid (x/z 1024, y 128); every box a
  whole number of cells; x/z grid bytes at most 29 (31 anywhere), so a room is
  at most 31 cells from its origin. The only off-grid campaign values are 4
  horizontal portal pairs placed at the middle of the overlap of stacked
  rooms. Unfinished indices 13 and 31 have origins 1-4 units off.
- Conventions: one tile per cell (43832 of 43833 floors 1024 x 1024; 96% of
  walls 1024 wide, 4% 45-degree diagonals; 76% of walls a full 1024 tall);
  32- or 64-texel tiles inset by 1-2 texels; partial walls crop the tile;
  slopes in 128 steps per cell (74%; the rest two-axis); even spans have a
  centered sharp ridge, odd spans a one-cell flat crown (RESISTANCE IS
  FEUDAL 11, 30, 31). HOG HEAVEN room 7 is the one multi-cell gable that
  breaks this, and D17BQ's 4 / 1 / 4 rebuild matches the game's own answer.
  Portals are axis-aligned and identical on both sides (1700 of 1700).
- A 16-step checklist for geometry fixes and a per-level table. The
  challenge stages are the arenas' geometry. Unknowns listed (the `.COL`
  collision format among them).
AGENTS.md now points to the note. Remaining: the user's review of the note.
Review follow-up, same day: the user asked whether the True Grit work had
decoded `.COL`. It had not: D61B (note 561) documented object collision (a
model mesh header's box list, used for the totem poles), not the level's
collision file. Section 1.9 now gives both. A search of the start-of-level
RAM dumps (LEVEL 0, 4, 10) found no run of the `.COL` file's bytes, so it is
not kept in memory as loaded; its format stays unknown.

### D17BS - LEVEL 6 channel: stray fin removed

**Status: Done (user-accepted 2026-12-05; [note 616](../documentation/616-d17bs-stray-fin.md)). Dependencies: D17AS (the face's first study, note 347).**
Source: the user's report on 2026-12-05 from UI slot 9 (LEVEL 6): a small
dark fin pokes out of the channel wall. It is the stray triangle D17AS
identified and, by the user's decision then, left as authored; the user now
wants it corrected.
Work: copy the save, identify the face from the user's view, confirm it is
the D17AS face and that it closes nothing (shape, shared corners, collision),
then leave it out locally (this face only), within the game's grid rule
(D17BQ). Acceptance: no fin from the user's view or from either side of the
channel; nothing else on the level changes; Vanilla unchanged; before/after
shots.

Work log, 2026-12-05 (Needs playtest; [note 616](../documentation/616-d17bs-stray-fin.md)).
Lab `recomp/analysis/d17bs/` (local; private card copy, player files
hash-checked by every run). The user's view was matched by projecting the
dumped room meshes with the game's own camera matrix (camera +0x20, eye
+0x14), focal lengths fitted to the shot's edges: every pixel of the wedge is
record `0x8018dd5c`, a GT3 of LEVEL 6 room 3's mesh `0x8018dad0`, texture
entry 415, the D17AS face. It hangs in the plane z 9216 from the west wall
(heights 8192 and 10240) to one cell across at 10240, 1024 above the channel
floor; its off-wall corner and its texture entry are used by no other face of
the level, and Duke swims through it (the collision file has nothing there).
New `stray_faces.h`: the face is recognized by level, texture entry and grid
shape and skipped in the Polymorph world face loop (`near_clip.cpp`, as D57O)
and in the live-shadow mesh (`light_shadows.inc`, 24407 -> 24406
triangles); guest RAM and the level's data are untouched, so savestates and
Vanilla see the level as built. Modernized only; developer
`DNTTK_STRAY_FIN=0`. Evidence: the user's slot view and a view from above the
water, before and after (`research/before-after/D17BS/`, local); 40 presents
at 180 Hz without the wedge; new unit test `test_stray_faces.py` (shape rule
and near misses). Limits: Classic and Vanilla keep the fin; real display not
checked.

Closed out 2026-12-05: user accepted. Done.


### D17BT - Level collision: .COL format

**Status: Done (user-accepted 2026-12-10; walls decoded and measured; bits 0x10/0x20 moved to D17BT1). Dependencies: D17BR (note 617).**
Source: D17BR review, 2026-12-05. Duke collides with each level's
`LEVELxx.COL`, not with the drawn faces (notes 609, 615, 616), so every
geometry fix leaves collision as it was, and a fix that must change where Duke
stands or is stopped needs the format. Known so far: object collision boxes
in a model's mesh header (D61B, note 561); the level file's format is not.
A search of the start-of-level RAM dumps of LEVEL 0, 4 and 10 found no run of
the file's bytes, so the game converts it at load or reads and releases it.
Work: trace the load (the file read and the code that consumes the buffer),
find the run-time structure and its owner, and decode it against the
queries that use it (segment query `0x8006D980`, room at a position
`0x8005D790`, floor and ceiling `0x8005d358`, water `0x8005b85c`); relate its
records to rooms, portals and the world faces of note 617 (grid, units,
which surfaces exist only in collision or only in the picture). Extend
`level_geometry_survey.py` (or a sibling reader) to measure it over every
level, read-only. Document it in note 617 (sections 1.9 and Part 5) with
evidence labels. No gameplay change in this job.
Acceptance: the format documented with field-level evidence, a reader that
decodes every level's collision and matches the game's own queries at sampled
points (floor heights and wall hits measured in game agree with the decode),
and note 617 updated.

**2026-12-07 - format decoded (In progress).**

- Loader `0x8005bc48`: the file is loaded whole and used in place at
  `*0x800da348`; only the 160 column addresses are written into it. In play
  the copy matches the file apart from those and at most 2 bytes (levels 0, 7, 8, 11;
  none on 1-3, 5, 6, 9, 10, 12, 27), so the earlier
  "not in memory" finding was wrong.
- Format (note 617, 1.9, with evidence labels): a 0x2c-byte header (the
  collision box, the floor and ceiling slope counts, the slope tables'
  offset), 160 X columns of {address, cells, entries}, per column sorted
  cells {Z cell, first entry} and 7-byte entries (floor and ceiling in
  128-unit steps from the box bottom, a slope index each, floor flags, a
  light value, split and stack flags), then the slope normals. Every one of
  the 26 files parses to its exact size. Floors and ceilings sit on the
  world grid (1024 across, 128 high), sloped by a plane through the cell's
  reference corner, optionally halved on a diagonal, stacked in layers.
- Byte 4: `0x08` a moving floor an idle Duke rides, `0x01` gates the floor
  grab use; `0x02` and `0x10` unknown. Byte 5: the light value things
  standing there are lit with. No room number in the entries.
- Reader `recomp/tools/local/level_collision.py` (the owned disc, or
  `--dir` with extracted files): per-level summary, `--at LEVEL X Z [Y]`
  for the layers and the game's choice, `--json` to
  `research/level-collision/` (local). It reproduces the game's query
  0x8005d358 in its own integer arithmetic (slopes through 0x800741c0).
- Check (`recomp/analysis/d17bt/check.py`, offscreen): Duke put in sampled
  rooms with `goto` on 13 levels (0-3, 5-12, 27; an exit room skipped); the reader's entry, floor and ceiling
  at his position equal the game's stored +0x48, +0x204 and +0x208 at
  147 of 147 points, slopes and stacked layers included. The challenge
  stages 21-26 have no `.COL` of their own.
- Unit test `recomp/tests/local/test_level_collision.py` (a synthetic file:
  flat, stacked, split and sloped cells).
- Remaining for acceptance: walls. There are no wall records; the movement
  sweep (0x8005f748 walks a segment across cell and triangle edges, its
  callers 0x8005ff7c / 0x800607d4 decide) blocks at cell edges, and that
  rule (step height, missing cells) is not decoded, so wall hits are not yet
  compared. Also: the two unknown floor bits.

**2026-12-10 - walls decoded and measured (report job).**

- Walls (note 617, 1.9): no wall records. Every level line test runs
  through the segment trace `0x80060980` (Duke's move probes `0x800774cc`,
  the segment query `0x8006d980`; the job text's "segment query" is
  `0x8006D980`, the `0x8005d980` seen earlier lies inside the room lookup
  `0x8005d790`). It checks the start (the floor query; outside a layer it
  answers "starts in solid"), walks the cells along X/Z, and in each cell
  tests the entry point: no cell, no layer whose ceiling is not above it,
  or a point under that layer's floor is a wall with the edge's normal;
  otherwise the floor and ceiling planes are tested. A wall is a cell edge
  the line cannot enter at its height.
- Decoder `recomp/tools/local/level_trace.py` (tracked), in the game's
  integer arithmetic, with a command line
  (`level_trace.py LEVEL X Y Z X2 Y2 Z2`) and the exact floor query.
  Unit test `recomp/tests/local/test_level_trace.py` (synthetic level);
  its cases give the same answers when the game's own code runs them.
- Equal to the game's code: a small R3000 interpreter
  (`recomp/analysis/d17bt/mips.py`, local) runs `0x80060980` on RAM dumps
  of levels 0-12 and 27; 42,000 of 42,000 random segments agree in answer,
  point, normal and entry (10,899 walls, 3,050 floors, 3,375 ceilings,
  18,509 clear, 6,167 starting in solid).
- An original defect: in the `.COL` files whose size is 2 mod 4 (levels 0,
  7, 8, 11) the next load buffer overwrites the last two bytes, the Z of the
  last ceiling slope (1, 4, 19, 1 ceilings tilt otherwise in play). These
  were the "2 bytes" of the first check. Documented, left as is.
- Duke's walking (`0x8007926c`, note 185): refused under 880 of headroom
  at the probe point, for a rise over 256 (strictly `< -0x100`), or when the
  head ray 880 over his feet hits; the probe reaches `+0xb0 x 275 / 4096`
  ahead (308 at the measured 4600).
- In game (`recomp/analysis/d17bt/walk.py`, local; offscreen, Modernized,
  `goto` to the middle of a flat cell, 100 updates of walking; LEVEL 0, 2,
  3, 7, 9, 12, 90 cases): every edge the rule calls a wall stopped him (56
  of 56), 46 of them 288-311 short (the probe's length); 45 of the last
  recorded hits lie on the decoded edge unit with its normal (the rest on
  the same face: Modernized's wall press and push also write those fields).
  23 of 31 open edges crossed; the other 8 were a door or prop (object
  contact `+0x174` set, 7) or did not repeat (1). 3 cases started outside
  the intended cell. No case contradicts the rule.
- Floor bit `0x02`: a trigger floor. Level overlays read it through the
  entry at `+0x48` and fire a one-shot event in a given room (LEVEL 0 rooms
  44/46 at `0x800cbf84`, LEVEL 2 room 60, LEVEL 8 room 38; once-only bits in
  `0x800dd878`). Bits `0x10`, `0x20` (LEVEL 5 only) have no reader in the
  main executable or LEVEL 5's overlay: still unknown.
- No gameplay change; the player build is unchanged (a temporary logger
  was reverted and the rebuild compared byte-identical).
- Remaining: bits `0x10`/`0x20`; how collision cells relate to rooms.

**2026-12-10 - closed out.** User accepted. Done. Floor bits `0x10` and
`0x20` moved to [D17BT1](#d17bt1---collision-view-command-and-level-5-floor-bits).

### D17BT1 - Collision view command and LEVEL 5 floor bits

**Status: Done (user-accepted 2026-12-12). Dependency: D17BT.** Two parts
in one job: a developer view of the level collision, and the two floor flag
bits D17BT left unknown. No gameplay change in either.

**Part A - the collision view (developer tool, Modernized).** D17BT showed
the game never collides with what it draws (note 617 1.9): faces can be
drawn but not solid (the LEVEL 6 fin, D17BS; every host-side patch face of
D17BQ, D17BP and D66C), or solid but not drawn (invisible walls, see-through
gaps such as D17BU and D17BW). Today such places are found only from play
reports and checked by hand with `level_trace.py`; nothing shows the
collision in game.

- An intentional backtick console command, not a key: `collision` toggles
  it (`collision on` / `collision off`; options such as `collision walls`
  or `collision floors` if useful). No key binding, nothing in the menus,
  not saved in the profile: off at every launch, so a player never meets it
  by accident. Modernized only; Vanilla unchanged.
- Drawn over the normal picture by the host (Polymorph), from the `.COL` in
  memory (`*0x800da348`) with the D17BT decode: red lines on every cell edge
  that is a wall for a walking Duke (a missing cell, a rise over 256,
  headroom under 880; split-cell diagonals), a faint tint of floors by
  height, the trigger floors (bit `0x02`) in their own color, and a marker
  at the movement probe's last hit (`player+0x184`, normal `+0x194`). Depth
  tested against the scene where it helps legibility; a thin wireframe,
  readable at 180 Hz in first and third person.
- Reads only: no change to collision, movement or the level's memory; the
  draw cost is zero while off.
- Tests: offscreen shots in known places (the LEVEL 12 staircase, a missing
  cell, the LEVEL 6 fin), then a real-display check. Before/after shots
  into `research/before-after/d17bt1/`.

**Part B - LEVEL 5 floor flag bits `0x10` and `0x20`** (suits an unattended
session: offscreen runs, private settings and card copies). D17BT decoded
every `.COL` field except these two bits of byte 4. They occur only in
`LEVEL05.COL`: `0x10` on 59 entries and `0x20` on 28, in rooms 66, 32, 51,
53 and 23, beside the moving floors' `0x08` (115 entries). No code reads
them through the collision entry pointer at `+0x48`: neither the main
executable (which tests `0x08` and `0x01` there) nor LEVEL 5's overlay as
dumped in play. Bit `0x02` was found this way in other levels' overlays
(trigger floors).

1. Map the 87 cells and look at them in game (`goto`, third-person shots;
   Part A's view helps): what is there (moving floors, water, lifts,
   conveyor or crush areas)?
2. Widen the reader search: other paths to the entry (copies of the byte,
   reads via the column table or `*0x800da348` directly, a whole-word load
   then a mask, other actors' `+0x48`), every overlay LEVEL 5 loads (dump
   RAM at each room set or event), and the moving floor code that handles
   `0x08`.
3. If a reader is found: decode the behavior and check it in game. If none:
   state that the bits are unused in the retail game, with the search that
   shows it.

Acceptance: the `collision` command draws the decoded collision in game
(Modernized, off by default, no binding), checked on the real display and
user-accepted; both bits documented in note 617 (byte 4 row, Part 5) with
evidence labels, either their meaning (checked in game) or a documented
search showing no reader; the private D17BT artifact updated with the view's
shots, the map and the findings.

**2026-12-12 - collision view built, bits 0x10/0x20 decoded (Needs playtest).**

Part A, the view:

- Console `collision` (`on`, `off`, `walls`, `floors`; alone it toggles),
  Modernized, Polymorph only (a message says so on Classic; Vanilla refuses).
  It has no binding, appears in no menu and is never saved: the mode is an
  in-memory live setting (`DNTTK_COLLISION_VIEW`, live_env), which also
  carries it to the redraw workers. Developer environment
  `DNTTK_COLLISION_VIEW=walls|floors|all` starts it on;
  `DNTTK_COLLISION_VIEW_TRACE=1` logs counts and cost; `help all` lists it.
- `src/ttk/collision_view.h`: the D17BT decode (header, columns, binary
  search of a column's cells, layers of a split cell's triangle, the floor
  and ceiling heights through the slope planes in the reader's integer
  arithmetic) and the walking rule (no layer, a rise over 256, headroom under
  880 over the higher floor; the layer taken is the lowest whose ceiling is
  at or above a step's top), over a memory accessor.
- `src/ttk/collision_view.inc` (in the near clip): from `*0x800da348` each
  image, for the cells within 7 of the eye a red fence (Duke's feet to 256
  up) on every edge piece the rule stops Duke at from each standable layer,
  orange for headroom only, split cells' diagonals too; within 5 cells each
  layer's outline at its floor by height and crosses for the floor flags;
  the probe's last hit (`player+0x184`, normal `+0x194`) every image. Thin
  ribbons (untextured quads, host depth, test only, a near ordering slot):
  scenery hides them, they hide nothing. Segments are rebuilt when the eye's
  cell, Duke's floor or the mode changes, else every 8 images (about 1.1 ms
  to build, 0.4 ms to draw an image); at most 48 KB of packets, nearest
  first, and none once the frame's packet budget falls under 96 KB.
- The camera: the room walk's camera is now handed to the near clip at every
  walk, whatever the draw distance and lighting (`host_view_camera`,
  host_visibility.inc, called from draw_distance.inc), so the view works
  with DRAW DISTANCE ORIGINAL too. It changes no other path.
- Reads only: no change to collision, movement or guest memory; off, it
  costs one live-setting lookup per image.
- Tests: `tests/local/test_collision_view.py` compiles the header against
  the reader: the same layers, floors and ceilings at 400 points of the
  synthetic D17BT level and at random points over every occupied cell of
  every level's `.COL` (local, skipped in CI), and the walking rule on the
  synthetic level (128 up open, 384 up wall, missing cell, 640 of headroom,
  a drop of 384 open). Against D17BT's 90 measured walks
  (`recomp/analysis/d17bt/walk-main.json`) the rule gives D17BT's
  prediction in 89 (the other started outside its cell); all 50 edges it
  calls walls stopped Duke.
- Offscreen shots (`recomp/analysis/d17bt1/view.py`, local; Modernized,
  private settings, empty cards; first and third person): LEVEL 12 a missing
  cell (room 51), the staircase (room 11), a low-ceiling edge; the LEVEL 6
  fin's channel; DRAW DISTANCE ORIGINAL. Walking into the room 51 wall: the
  yellow marker on the decoded edge (hit x -29696, normal -x), Duke 303
  short. Before/after pairs in `research/before-after/d17bt1/`.
- Known limits: Duke's translucent body (third person, near the camera)
  does not write depth, so a fence behind him draws over him; floors are
  outlines, not a tint (a flat translucent fill would need a blend state
  change in the packet stream).

Part B, the bits:

- A static search (`recomp/analysis/d17bt1/scan.py`, local) of the main
  executable and LEVEL05.OVR for every load of a record's byte 4 followed by
  a test of `0x10` or `0x20` found the reader D17BT's `+0x48` search missed:
  Duke's update `0x800412a4` at `0x80041ce8` loads his entry, and on a floor
  with `0x08` moves him by `(frame step 0x800d21fc x 13981) >> 12` (34 at
  the usual 10) per update: `0x30` bits 0 +z, `0x10` -z, `0x20` +x, `0x30`
  -x; then the floor query again. `0x08` is a conveyor belt, `0x10`/`0x20`
  its direction. The search's other hit, `0x80068968`, reads another record
  (not a 7-byte entry).
- LEVEL 5 (OBEY OR DIE) has three belts: 56 entries `0x08` (+z), 31 `0x18`
  (-z), 28 `0x38` (-x); `0x28` is unused. Map:
  `research/before-after/d17bt1/map-level05.png` (local).
- The push runs only while bit 31 of `0x800dd878` is clear; LEVEL 5's
  overlay sets it (calling `0x9ae10`) and clears it (calling `0x9ae54`) from
  a switch object's state. At the level's start it is set: the belts stand
  still. Measured (`gate.py`, `belts.py`, local; offscreen): Duke idle on
  each belt did not move; with bit 31 cleared in a lab run he moved +1088 z,
  -1122 z and -1156 x in about 65 frames, and not at all on a plain floor.
  That the switch is the conveyor power slot of note 519 is an inference.
- Note 617 updated: byte 4 row, 1.9 (Conveyors; the collision view), Part 5.
  `GAME_MANUAL.md`: the developer command. Private D17BT artifact updated
  with the view's shots, the LEVEL 5 map and the findings.

Remaining for acceptance: the view on the real display (legibility at 180 Hz,
first and third person) and the user's acceptance.

**2026-12-12 - Done.** User accepted.

### D53C - Duke's hand goes into the security screen (UI slot 10)

**Status: Done (user-accepted 2026-11-21; [note 526](documentation/526-d53c-no-reach-at-tv.md)). Dependencies: D53.**

User, 2026-11-20: in slot 10 the security screens look wrong when Duke uses
them, as his hand goes into the screen. Either drop the hand animation, or
keep the hand out of the screen (the touch presented entirely above the
screen). Work: check the use pose against the screen in
first and third person (owner: the interaction presentation; read the D36
audit, note 257, and the D36H5 arm notes first); then either skip the hand
animation for security screens or keep the touch in front of the screen
surface. Acceptance: Duke's hand never goes into a security screen; the
screen still switches to the camera as before; Vanilla unchanged.

**Work log (2026-11-21, Needs playtest).** Lab `recomp/analysis/d53c/lab.py`
(local), private copy of UI slot 10 (file 9, LEVEL00 by the three monitors).
Cause: the monitor use plays the class-2 use 277 (the vending/NPC gesture),
equipment 0, perspective `use` (D36H5 contact rig in first person, the native
skeleton in third). The Action press lines Duke up with `0x8007ec4c(player,
0x113)`: a ray to the monitor's collision face, then Duke is set 275 units
from it in one update. That face is the TTK panel on the wall, and 277's hand
joint reaches 283 in front of Duke: onto the panel. D53's Duke 3D TV stands
140 out from the panel with the glass at 125, so the hand went about 130
units through the glass, in both views (first person: the fist vanished into
the screen for about 0.4 s). The monitor event 3 (camera, `0x8003b36c`) is
keyed inside 277, about 0.47 s in. Keeping the touch in front of the glass was
ruled out: from the lined-up spot Duke's shoulder joint is 46 units from the
glass, and lining him up further back would snap him 130 units backwards. So
the user's other option: no reach at a TV. `recomp/src/ttk/monitor_use.inc`,
at the pose build `0x800411b8` (after every channel blend, as the D08J7C
one-handed pull-up): while 277 plays during a committed use of a monitor drawn
as the TV (`ttk::security_tv_object`, new in `security_monitor.h`: the Duke 3D
look on and the TTK monitor mesh), the chest, neck and arms (joints 9, 16,
10-15) take the unarmed idle's (63) first frame on their own channels, ramped
in over 60 ms and out over 150 ms. Legs, root, the line-up, 277's timing, the
camera event, weapon stow and return are the original's; both views, the
contact rig, reflections and redraws read the same joints. TTK look, Classic,
Vanilla and every other 277 use keep the reach. Developer A/B:
`DNTTK_MONITOR_USE=native`; debug JSON `monitor_use`.
Evidence (offscreen, private copies; player saves unchanged after every run):
third and first person at 60 and third person at 180 show no hand at the
screen, the camera bit set at the same point in 277 and the weapon back after;
TTK look (`security_monitors` ttk): native reach onto the wall panel, override
unused; A/B native: unused. Native group D53C (held pose, ramp-out, legs
native, vending-style 277, no TV look, other caller, Vanilla, no use in
progress); `ttk-controls-test` 161 groups, `ttk-input-test`,
`ttk-aim-test`, `ttk-near-test` pass. Pairs in
`research/before-after/D53C/` (local). Executable
`cdef94b467b718da4ac71bc19ba79210c802a3b7ceb4b1a4747bb9237b5bdd18`.
Observed, not changed: one frame at the switch draws the REC frame over
Duke's own view before the feed (present in the build before this change).
Limits: only the LEVEL00 monitors (the only ones the TV replaces); first person
at 180 and the real display not checked; Vanilla checked in source and the
native test, not on screen.

**Closed out (2026-11-21).** User accepted. Done; note 526.

### D53D - Security monitors in LEVEL05 and LEVEL09 (UI slots 9 and 10)

**Status: Done (user-accepted 2026-11-21; [note 528](../documentation/528-d53d-level05-09-monitors.md)). Dependencies: D53, D53A, D53C (Done). Follow-ups: D53E, D61.**
User, 2026-11-21: selected the D53 TVs in LEVEL05 and LEVEL09; for testing,
savestates in slots 9 and 10 give the user easy access to those spots too.
Note 432 left these levels' monitors unverified (D35K camera callbacks:
LEVEL05 subtypes 17-19, LEVEL09 11-13). Acceptance: in both levels the
monitors are the Duke 3D TV with the camera frame, the live picture after the
view and no hand through the glass; the TTK look and Vanilla keep the
originals; savestates at both spots in UI slots 9 and 10.

Work log, 2026-11-21 (Needs playtest; [note 528](../documentation/528-d53d-level05-09-monitors.md)).
Both levels use LEVEL00's monitor model exactly (16 vertices, nine quads,
radius 320) under other prop types (818 in LEVEL05, 1000 in LEVEL09), and D53
finds everything by model, so no code change was needed. Checked offscreen on
private card copies: TV swap, TV lights, use and REC frame, D53A feed after
the view, D53C third person, TTK look originals. LEVEL09's monitors stand on
a raised platform beside the RE-ENTRY POINT. Savestates: UI slot 9 = LEVEL05
(900 in front of the middle monitor), UI slot 10 = LEVEL09 (1100 in front of
the middle monitor, on the platform), each reloaded and checked; the previous
slot 9 and 10 states are in `research/savestate-backups/2026-11-21-d53d-before/`
(local). Pairs in `research/before-after/D53D/` (local). Found, not changed:
the TTK look turns LEVEL05's monitor room deep red (the three baked red sign
lamps of the monitors, D41D1/D41P2; LEVEL09 too, LEVEL00 a pink cast), and a
click held about 150 ms or longer to leave a camera starts a new use of the
same TV (taps up to 100 ms are clean; every level). Remaining: the user's look
in slots 9 and 10 on the real display; Vanilla was not run at these spots.

Closed out, 2026-11-21: user playtest in UI slots 9 and 10: accepted;
closeout authorized. Done. Reported in the same playtest: switching SECURITY MONITORS to TTK while
playing leaves the TVs (D53E); the D53D savestates show no weapons and look
wrong (suspected: they were made after a developer `level N` load, not a
real arrival), which led to D61.

### D53E - Security monitors setting does not switch the look live

**Status: Done (user-accepted 2026-11-21; [note 529](../documentation/529-d53e-live-options-reach-redraws.md)). Dependencies: D53D (Done). Follow-up: D53F.**
User, 2026-11-21, UI slots 9 and 10: changing the security monitor type back
to TTK in settings does not revert these; the original ones show in the
pause menu, but after the change the monitors stay as they are with their
original lamp color. Lead (not yet verified): the
option is read with `ttk_live_env`, whose values live in the game process;
the high-refresh frames are drawn by forked redraw workers that keep the
values they were forked with, while paused frames are drawn live, so the
pause menu shows the TTK monitors and play keeps the TV. Other live options
pass through the redraw state for this reason. The red light seen after the
switch is the monitors' own baked sign lamps (note 528). Acceptance: the
option switches both ways at once in play, paused and at 180 Hz, in LEVEL00,
LEVEL05 and LEVEL09 (TV, frame, feed, lights, bounds, no-reach use); Vanilla
unchanged. Decide with the user whether the TTK look keeps the red monitor
lamps (note 528).

Work log, 2026-11-21: cause confirmed. OPTIONS rows store their value in a
table of process statics (`live_env.cpp`); the in-game pictures come from
forked redraw workers holding the table they were forked with, while paused
frames are drawn live. `leave_screen` re-forks workers for four D41S rows,
not SECURITY MONITORS. Fix for every live option: each published frame
carries the confirmed table in `RenderState` (`ttk_live_env_pack`/`unpack`,
1536 bytes), and the worker drawing it takes that frame's values. Developer
`DNTTK_REPLAY_LIVE_ENV=0` (old behavior) and console `option KEY VALUE`
(the menu's apply path, not saved). Offscreen at 180 Hz in LEVEL00, LEVEL05
and LEVEL09: both directions switch at once in play, paused and resumed;
TV, REC frame, live feed and the TTK camera view follow; A/B reproduces the
report with the old behavior. 60 Hz checked in LEVEL05. The TTK red lamps
stay for now (the user will check them after the
work). Needs the user's check in the real OPTIONS screen.

### D53F - TTK-look security monitor lamps turned down

**Status: Done (user-accepted 2026-11-21; [note 530](../documentation/530-d53f-ttk-monitor-lamps.md)). Dependencies: D53E (Done).**
User, 2026-11-21, after D53E: turn down the vanilla monitor lamps only; the
Duke 3D ones stay as they are. (Vanilla here is the TTK look of SECURITY MONITORS in Modernized.) Acceptance: with SECURITY
MONITORS TTK, the monitor rooms of LEVEL00, LEVEL05 and LEVEL09 are no longer
flooded red; the DUKE 3D look, other lamps and the Vanilla profile unchanged;
follows a live option switch.

Work log, 2026-11-21: the D41D1 sign lamps of props drawn with the monitor
model (found by model, `security_monitor_object`) are scaled while the TTK
look is on, in the live lamp list and the bake's per-tick lamp colors
(`level_lights.inc`, `lamp_bake.inc`); developer `DNTTK_TTK_MONITOR_LAMP` (0-1). First 0.15
(frame red mean LEVEL00 100 to 47, LEVEL05 214 to 90, LEVEL09 80 to 22);
the user found it a little too dim and asked for 60%, now 0.6 (82, 188, 54); DUKE 3D look 152.8 / 152.5 (unchanged). Live switch
at 180 Hz matches the launched look. Pairs in `research/before-after/D53F/`
(local).

### D53G - First-person idle poses

**Status: Done (user-accepted 2026-11-22; [note 532](../documentation/532-d53g-first-person-idle-gestures.md)). Dependencies: D53B (Done), D36 (Done).**

User, 2026-11-21: in first person the knuckle cracking and similar gestures
cannot be seen, so a lowered weapon alone looks wrong; first-person poses for
the idle animations were wanted. D53B makes
IDLE ANIMATIONS ON play as VOICE ONLY in first person (no holster, lines only).
Work: idle gestures that read in first person (weapon inspect, hand and arm
moves in the view; read the D36 audit, note 257, and the D36H5 arm rig, note
305, first), so ON can animate in first person too. Acceptance: a visible,
interruptible first-person idle that snaps out at once like the D53B fidgets;
third person and Vanilla unchanged.

Work log, 2026-11-22 (Needs playtest). The user expected some
reposing to be needed. In first person the eye sees the display pose (the weapon
matrix and the arms rebuilt from it, D36), not the native skeleton, so the
gesture is a layer on that pose. IDLE ANIMATIONS ON in first person is now its
own mode: VOICE ONLY's cadence (countdown full, no holster, the fidget-66
lines) plus, on each idle beat with a ready weapon, one of three gestures
(inspect 3.4 s, heft 2.0 s, rest 3.0 s; keyed pitch/yaw/roll/offset about the
grip, Catmull-Rom, game-timed), published in `RenderState` and blended for
redraws. Activity eases it out over 0.1 s; fire, a weapon key or any upper
action cuts it in the same update. RPG at 0.35 amplitude, two-handed rest at
0.6. Developer console `fpidle`. Evidence (offscreen, 180, private copies):
stills on nine weapons; natural idle, first gesture 9.5 s after standing
still; W walking at frame 4 with the gesture gone by frame 7, mouse by 8, fire
cut in the shot's own update (frame 3); new `ttk-controls-test` D53G group,
159 groups pass; unit tests 269 OK. Remaining: the user's look at 180 on the
real display; thrown weapons, crossbow and upgrades not seen; unarmed first
person stays lines only.

Work log, 2026-11-22, part two (Needs playtest). User, after watching
all the weapon idles in first person: only 7, the energy weapon, needs a
tweak, as an exposed shoulder joint looks disembodied. The support upper arm rose with the gun
until its cut shoulder end showed bottom left; at 0.35 amplitude it still
did. The energy weapon now has its own inspect, heft and rest that never rise
above ready (turned while dropped, bounced below, lowered rest); 13 stills
through the three show the arm running off the bottom. Controls test 159 and
unit tests 269 OK.

### D53H - Security monitors slow the game on the TV PC, third TV shows no feed

**Status: Done (user-accepted 2026-11-24; [note 558](../documentation/558-d53h-security-monitors-tv-pc.md)). Dependencies: D53A (Done).**

User, 2026-11-24, on the TV PC (Ryzen 3 3200GE, Vega 8 iGPU, KDE Wayland
1080p60, the D19Z4 build): dropouts when using the security monitors, and
the game ran very poorly; the third monitor showed no video feed. It was
worst at the third monitor, though none of the three seemed entirely right.
The user left the game paused at the spot and asked for the same
scene on the field laptop as well.

Acceptance: using each of the three LEVEL00 cell-block TVs on the TV PC keeps
the game at full speed (60 game frames a second, no audio underruns) and the
TV last used shows its feed afterwards; the field laptop checked at the same
scene; the desktop, Vanilla and the TTK monitor look unchanged.

Work log, 2026-11-24 (report and first evidence). The TV PC's session log
(copied to `research/savestates/d53h/`, local): the level ran 60 game frames
a second until the monitors; at the TVs (Duke near 3361, -6647, 36029) it fell
to 52-53, then 42, 40 and 36 frames a second with audio underruns, and the
pacer switched to the original presentation ("redraws again in 120 s"), which
stops the redraw workers that draw the D53A feed, so every TV showed
SECURITY. Host idle throughout (load 0.3, no CPU, memory or IO pressure, no
updates or backups); the GPU read 100 % busy even while paused, the swap call
blocked 16 ms at the median and 36 ms at p95, and the workers' jobs averaged
9.8 ms (69 ms max) against about 2.5 ms on the desktop: the iGPU is the
bottleneck. The user's slot-1 save from that spot is copied (never the
original) to `research/savestates/d53h/` and to the laptop's separate
`recomp/saves/tv-pc-scene/` folder with its own desktop icon; the laptop
runs the desktop's LTO+PGO D19Z4 build (previous kept as `.pre-d53h`).

Work log, 2026-11-24 (Needs playtest). Two causes
([note 558](../documentation/558-d53h-security-monitors-tv-pc.md)).
Deployment: the TV PC ran the new executable with a launcher and data from
2026-11-17 (checkout fe18de2 plus lab files), so the D23AO no-fallback
defaults and the D23AK lighter worker were missing; the switch to the original
presentation was that launcher's. The TV PC's checkout is now at main with the
current runtime patch (its lab files kept as a git stash and a diff in
`~/ttk-ab/d53h/` there). Slowdown: the TV screens' (and power sign's) light
cast live shadows, and at a TV wall they took shadow slots that every pixel of
the wall sampled (10 shadowed lights instead of 6). The TV PC A/B with the
synced launcher: feed off barely helped, live shadows off did. Change
(Modernized, Polymorph): those lights no longer cast live shadows (as in
Duke 3D); developer `DNTTK_SECURITY_LIGHT_SHADOWS=1` keeps the old way.
MEASURED on the TV PC's TV, same build interleaved, after the camera at the TV:
TV3 60 game frames / 58 presents / GPU 69-70 % against 50-53 / 35-37 /
86-96 %; TV2 60 / 59-60 against 54-55 / 35-36; the feed kept running (107
pictures). Desktop pictures at the TV: identical (0 pixels over 24 levels).
Observed, not changed: the first E at a TV is ignored and E does not leave the
camera view (jump does); the feed redraw is full resolution for a 96x96
picture (a follow-up if wanted). Waits on the user at the spot on the TV PC and
the field laptop.

Closeout, 2026-11-24 (Done). User accepted. The LTO+PGO build with the change
is installed on the desktop, the TV PC and the field laptop (each previous
executable kept as `.pre-d53h`); the laptop keeps its "TV PC monitor scene"
icon and save folder. Lab trimmed to its scripts and results. Follow-ups
noted, not filed: the first E at a TV is ignored and E does not leave the
camera view; a smaller feed redraw.


### D53I - Security monitors flicker (UI slot 12)

**Status: Done (user-accepted 2026-12-09). Dependencies: D53 and D53A (Done); related D53D, D53H, D17BX.**

The user reported the security monitors flickering, a serious bug that ruins
their presentation. Reproduction: the user's UI slot 12 save (file slot 11,
LEVEL00, saved 2026-12-09), copied privately to `research/savestates/d53i/`
(never the player's own card or save folder).

Scope: reproduce on a private run at the player's frame rate (180 Hz, and
120/60 to compare), in both monitor looks (Duke 3D and TTK) and both views;
find what flickers (the live feed, the screen art, the bezel, the lamps, a
draw-order or redraw-worker fault) and its owner (D53/D53A/D53H code or the
renderer); fix the cause, not with a fade or a clamp. Confirm on the real
display; offscreen llvmpipe can show its own artifacts. Matched before/after
captures for the README.

Work log, 2026-12-09 (Needs playtest). Lab `recomp/analysis/d53i/`
(local; private copy of the slot 12 savestate, player files hash-checked by
every run; offscreen, real GPU, the player's profile).

- Reproduced: at FRAME RATE AUTO the bezels of the left and middle TVs
  alternated between a warm light frame and the dark gray atlas bezel, about
  13,000 TV pixels changing between consecutive presents. Steady at FRAME
  RATE ORIGINAL (live frames only), flickering at 60 and with render threads
  off; not the D53A feed (`DNTTK_SECURITY_FEED=0`), not D17BY
  (`DNTTK_PROP_BASE_CONTACT=0`), not dynamic lighting.
- Cause: D17BX (2026-12-08) makes a static prop's own translucent faces test
  the scene's depth. The TV copy is drawn by the static prop loop, and the
  rule checked only `poly.foreign`, not `f.borrowed`, so it also took the
  TV's glow ring (revision 7). The test-only depth mode then replaced the
  second-bank flag in `near_clip.cpp`, so the ring sampled retail VRAM at its
  atlas coordinates. That VRAM differs between live frames and the redraw
  workers' images: a bright smear in one, nothing in the other. With
  `DNTTK_PROP_TRANSLUCENT_DEPTH=0` the picture was steady and correct.
- Fix (`near_clip.cpp`): D17BX's rule skips host copies drawn from the second
  bank (`!f.borrowed`), as its note intended, so the ring keeps D53's slot
  rule; and the depth mode and the second-bank flag are now independent (a
  second-bank face with a depth mode goes through the mode call with both),
  so no such face can fall back to retail VRAM again. The game's own props
  (D17BX's vats) are unchanged.
- Evidence: after the fix, at most 47 TV pixels change between presents over
  40 frames (the screen's own flicker) at AUTO, 60, ORIGINAL and with render
  threads off; first and third person steady; the TTK look steady; the TV
  region matches the D17BX-off picture pixel for pixel. Before/after:
  `research/before-after/D53I/` (local).
- Tests: `ttk-near-test` updated. Its static-prop contract still expected
  painter order (it had failed since D17BX). It now checks D17BX test-only
  depth for a prop and, for the TV copy, painter order, the ring's slot and
  the second bank on every face. It fails with the fix removed. Python 336
  OK. `ttk-controls-test` does not link on the clean tree either (undefined
  `level_travel`, `input_cheat_warp`, `input_interact_owns_cross`); unrelated.
- Limits: not checked on the real display; the scripted walk did not reach a
  TV, so the after-view feed was not exercised in this lab (its screen face
  is opaque and never took D17BX's rule).

Closed out 2026-12-09: user accepted. Done.

### D17BU - Challenge 1: see-through strip over an area

**Status: Done (user-accepted 2026-12-12). Dependencies: D17BR (level geometry guide, note 617).**

In the user's UI slot 10 save (Challenge 1, level 21) a strip over the top
of an area can be seen right through: a missing or untextured face that the
original third-person camera probably never showed, and that first person
now does. The save is copied privately to `research/savestates/d17bu/`.

Scope: load the save, find the gap, and patch it on the level's own grid
and piece format (note 617 checklist): the missing face with the matching
texture tile, no free-form geometry. Same class as earlier first-person
gap fixes.


Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/d17bu/` (local;
private card copy with the save in slot 9, player files hash-checked by every
run; offscreen, Modernized, first person). The save's view looks up at a
passage two cells wide (z -6144..-4096) through the brick wall of room 0 at
x 10240. A ray along the view's center meets no face. The wall's front faces
over the passage (faces 804 and 986, entry 2) end at height -2048; the
passage's sloped ceiling (faces 809 and 990) starts at -1792 at the wall and
rises to -1536 at x 11264, and nothing closes the 256 between them: a black
strip over the opening, above the original third-person camera's view. An
edge scan of every room (open horizontal edges stacked in one wall plane)
finds exactly one other case, the arena's mirror passage at x -10240 (faces
173/184 and 322/327), with the same gap.

Fix, as D17BV did: the ceiling's three front corners of each passage are
drawn two 128 steps higher, at -2048, so the ceiling meets the wall's lower
edge; the slope steepens (-2048 to -1536 over the cell) and the passage's
side walls reach up to it. Six moves (four vertex records a passage, in two
mesh pieces) in `stray_faces.h`: `VertexMove` now carries its level, and
`vault_join_find` serves every level with a move (`vault_join_level`). Its
guard of 16 mesh pieces a room was too low for room 0 (30 pieces) and now
checks only the list's bounds. Only the picture and the live-shadow mesh see
the moves; guest RAM, savestates and collision are unchanged. Modernized,
Polymorph; Classic and Vanilla keep the strip. Developer:
`DNTTK_VAULT_JOIN=0` (kept name) turns off both levels' joins.

Evidence: the user's view off/on (the strip, then the ceiling meeting the
brick), two fixed nearby views of each passage off/on (strip in each, then
none; two more views with no passage in sight identical), the D17BV vault's
accepted view reshot pixel-identical, unit test `test_stray_faces.py` (moves
on the grid, onto the wall's edge). Before/after shots:
`research/before-after/d17bu/` (local). Remaining: the real-display check.

**2026-12-12 - Done.** User accepted.

### D17BV - LEVEL 6: ceiling gap to the sky

**Status: Done (user-accepted 2026-12-06; Modernized, Polymorph; [note 621](../documentation/621-d17bv-ceiling-gap.md)). Dependencies: D17BR (level geometry guide, note 617).**

In the user's UI slot 3 save (LEVEL 6, file `slot02`) Duke looks up at a
stone ceiling and a thin crack at its top shows the sky through it: an
oversight in the original level geometry, probably never seen from the
original third-person camera. The save is copied privately to
`research/savestates/d17bv/`.

Scope: load the save, find the faces around the crack (as D17BS did for the
same level's fin: project the dumped room meshes with the game's camera),
classify the gap (missing face, T-junction or off-grid vertex, open edge
between rooms) and close it on the level's own grid and piece format (note
617 checklist), with the matching texture tile and painted colors, no
free-form geometry. Acceptance: no sky through the ceiling from the user's
view or nearby views; nothing else on the level changes; Vanilla unchanged;
before/after shots.

Work log, 2026-12-06 (Needs playtest; [note 621](../documentation/621-d17bv-ceiling-gap.md)).
Lab `recomp/analysis/d17bv/` (local; private card copy, player files
hash-checked by every run). The room meshes were dumped and scanned for open
edges: at the crown line z 47104 of the vault in rooms 7 and 41 the southern
row of ceiling cells ends one 128 step higher (5632) than the northern row
(5760) over x -19456..-18432, and the risers that should close the step are
a collapsed triangle (room 7 face 44, all corners on one line) and nothing
in room 41: a V notch onto the sky. A first patch drew the two missing
risers on the neighboring riser's texture strip; in the game it looked
stretched and unlike the brickwork, and the user asked for the two parts to
be joined. Replaced: the three southern corners on the crown (room 7
vertices 3 and 11, room 41 vertex 64) are drawn one grid step lower, at
5760, so both rows meet along one crooked crown line and the risers lie flat
(`stray_faces.h` `vault_join_moves`; the world vertex pass and guest mesh
copy in `near_clip.cpp`; `light_shadows.inc`). Guest RAM untouched;
Modernized only; developer `DNTTK_VAULT_JOIN=0`. Evidence: the user's view
off/on (1290 notch pixels -> 0), four nearby views off/on (notch in each,
then none), 40 presents at 180 Hz with no notch, unit test
`test_stray_faces.py`; before/after shots in `research/before-after/D17BV/`
(local). Limits: real display not checked; Classic and Vanilla keep the
notch; two other collapsed triangles on the level (room 38) not examined.

Closed out 2026-12-06: user accepted. Done.

### D17BW - LEVEL 7: see-through gap in a grille floor (room 7)

Now covers every grille that meets a wall (see Scope below).

**Status: Done (user-accepted 2026-12-08). Dependencies: D17BR (level geometry guide, note 617).**

On RESISTANCE IS FEUDAL (level 7) room 7 at -1113 12173 49739, facing 174
(landmark line `NAME 7 -1113 12173 49739 174`): jumping up and down there and
looking through the metal grille floor just ahead shows a gap in the
geometry, where the grille meets the stone wall, through which another room
is visible. The user's video: `research/screencaps/Video_2026-12-06_15-18-33.mp4`.

Two more spots, reported the same day, show the same defect, both in room 4:
366 -3063 25282, facing 183 (landmark line `NAME 7 366 -3063 25282 183`), and
-1430 -507 26863, facing 182 (landmark line `NAME 7 -1430 -507 26863 182`).

Scope (user decision 2026-12-06): many grilles are affected, so the job is a
survey of every place a grille meets a wall, in every level, not three spot
fixes. Find the defect's pattern first (the grille piece itself, how its
edge meets the wall, or a missing wall strip behind it), list every affected
place, then close them all on the grid.

- Very hard to spot: ask the user to point it out (a still from the video
  or a save state) rather than spending long searching for it.
- Read the level geometry guide (note 617) first; the fix stays on the
  game's 1024/128 grid and piece format (as D17BV), drawn level-specific.
- Find the missing or collapsed faces (room dump and face bisect, as in the
  D17BU/D17BV labs; then a scan of every grille piece's edges against the
  walls it meets), close them in the matching texture, and take matched
  before/after shots at the three reported spots.

**2026-12-07 - first look (no fix).**

- The three reported spots are reachable with their landmark lines (room 7,
  room 4 twice; `recomp/analysis/d17bw/spots.py`, offscreen third person,
  standing and mid-jump). No gap shows in those views; the user's video at
  1 and 4 frames a second shows the grilles but not a gap clear enough to
  place.
- Needed to go on, as the job planned: a still from the video (or a save
  state) at each spot with the gap in view, ideally in first person, so the
  faces can be bisected there. Then the survey of grille edges against walls
  per note 617.

**2026-12-07 - the bands closed (Needs playtest).**

- The user located the defect live: hovering with the jetpack just under
  the room 7 grille, at the edges where it meets the walls. Cause: a grille
  is a thin slab (an up and a down flat GT4 128-512 apart), and the walls
  stop at its top and start again at its underside, so the band between has
  no face. Through the grille's holes the eye sees past the wall: black
  where nothing is behind, the next room (room 10) where one is.
- Survey of every level (`recomp/analysis/d17bw/`, local: `dump.py`,
  `bands.py`): 99 see-through bands against a wall, LEVEL 2 room 29 (21),
  LEVEL 7 rooms 4, 7 and 17 (62), level 21 room 3 (16). Other levels' thin
  slabs are solid.
- Fix (`recomp/src/ttk/grille_bands.inc`, note 625): at each level load the
  runtime finds the bands from the level's geometry and closes each with one
  GT4 on the grid in the wall's own stone (an existing texture entry on the
  wall's page and palette cut to the band's height), laid as the wall with
  its painted colors, as pieces in the roof caps' block drawn with the room.
  Guest RAM untouched; Modernized only; every level, custom levels included.
  `DNTTK_GRILLE_BANDS=0` turns it off.
- Evidence: trace counts match the survey on levels 2, 7 and 21 (0 left
  open); matched before/after at room 7 (the lit specks of room 10 gone);
  savestate reload and level change rebuild the same pieces at the same
  addresses; 3-5 ms once per load.
- To check in play: the room 7 grille edges from under the grille, and the
  two room 4 spots.

**2026-12-07 - rev 2: room 17, diagonal edges and stone in a grille (Needs playtest).**

- Reported in room 17: dark strips into the void behind the grille
  walkways (139 7679 31317), and a thin stone plate with the void under it
  on the lowest walkway (-2197 14850 33389) and its twin across the room,
  where grille was expected.
- Cause: the walkways end in triangle halves against the room's cut
  corners, and their diagonal edge band was open; on the lowest walkway
  those triangles are stone (1027/1004) where the walkway above has grille
  (1028/1006).
- Fix: bands on any edge line, including diagonals; a thin solid slab beside
  a grille slab at the same heights is drawn as grille, with the stone faces
  left out of the host draw (note 625, rev 2).
- Evidence: the ray sweep of LEVEL 7 goes from 58 faces looking into the
  void to 0 (`recomp/analysis/d17bw/void.py`); LEVEL 7 builds 72 faces;
  other levels unchanged. Level 2's sweep counts remain to be explained.

**2026-12-07 - rev 3: stretched edge panels (Needs playtest).**

- Reported after rev 2: the walkway edges facing the player looked
  stretched (room 17, `NAME 7 438 7680 30398 33`). They are original panels
  that map 5 grille rows over 512 units; the void behind them had hidden it.
- Fix: a grille slab's stretched edge panel is drawn in stacked tiles of an
  existing entry at the grille's own density (456, 10 rows per 256), laid as
  the panel, with the original left out of the host draw (note 625, rev 3).
  LEVEL 7: 50 panels in rooms 4, 16 and 17; other levels have none.
- The level 2 sweep mismatch from rev 2 was a fault in the analysis tool;
  its 18 faces are fences, not grille slabs.

**2026-12-08 - rev 4: the triangle platforms' sides (Needs playtest).**

- Reported after rev 3: the side of the stone triangle drawn as grille in
  room 17 still showed the stretched panel (`NAME 7 -2467 14854 33036 3`).
- Fix: the panel pass also takes half-cell slabs and reads a regrilled
  slab's grille entry (note 625, rev 4). LEVEL 7: 52 panels, 176 faces;
  shots in `research/before-after/D17BW/level7-room17-triangle-side-*`.

### D17BW1 - Grille gaps left open after a pause at the start

**Status: Done (user-accepted 2026-12-31). Dependencies: D17BW.**
On Challenge Stage 1 the sky showed through a strip where a grille meets the wall.

**2026-12-31:** the repair of D17BW needs the level's VRAM snapshot, which is only
taken in play, and gave up after 40 looks (at least 20 seconds). A game paused
for longer than that as the level began kept its gaps for the whole level. The
repair now waits as long as it takes. The lava scan had the same limit and no
longer counts the looks made before the snapshot is there. In a 43 second pause
at the stage's start the old build logged that it gave up; the new one filled the
strip afterwards. User accepted.

### D17BX - LEVEL 7: glow showing through the vats (room 17)

**Status: Done (user-accepted 2026-12-08). Dependencies: none.**

On RESISTANCE IS FEUDAL (level 7) room 17 at -23 7687 29940, facing 181
(landmark line `NAME 7 -23 7687 29940 181`), hovering among the vats with
the jetpack: pale triangles show over the sides of the vats. The user's
video: `research/screencaps/Video_2026-12-08_00-31-40.mp4`.

**2026-12-08 - fix (Needs playtest).**

- Identified with a near-clip primitive trace at the view: the triangles
  are one face of a static prop (mesh `0x80150464`, a flat 2048 x 1280
  sheet of four additive GT3 faces, blend mode 3, a soft gradient), three
  copies set in the window recesses beside the room 17 walkway (objects at
  -1536 6784 27648, 1536 6784 27648 and 0 6784 25088). The sheet fits its
  recess; it showed outside it because unified geometry (D17AM2) draws
  every translucent scene face in painter order with no depth test, and the
  game's slot put the sheet after the vat in front of it.
- Fix (Modernized, unified geometry): a static prop's own translucent faces
  (the game's static prop loop) test the scene's depth without writing it,
  as the held weapon's translucent faces do (D36O). The host's glows (D41L,
  second bank), planar shadows (D41S), water and sky keep their rules.
  `DNTTK_PROP_TRANSLUCENT_DEPTH=0` (developer) restores painter order.
  Note 626.

**2026-12-08 - accepted.** User accepted (D17BW and D17BX).

### D17BY - LEVEL 2: bird cage floor flickers (room 26)

**Status: Done (user-accepted 2026-12-09; note 629). Dependencies: D17BI (flat props, note 522).**

On MINER 69ER (level index 2) room 26 at -4599 -282 42590, facing 213
(landmark line `NAME 2 -4599 -282 42590 213`): the bottom of the canary's
bird cage on its crate flickers. Wanted: a steady cage floor.

**2026-12-09 - fix (Needs playtest).**

- Identified with a near-clip primitive trace at the view: the cage
  (mesh `0x801298a8`, static prop instance `0x801cd824`, 50 vertices) and
  the crate under it (mesh `0x80122b5c`) are both static props. The cage's
  floor is a hexagon of four opaque triangles on vertices 21-26, all six
  within 0.1 unit of the crate's top plane. Both props take the same
  2-unit contact allowance (D17D), so the floor tied with the crate top
  and the depth test picked by rounding as the view moved: frame to frame
  the floor showed as the cage's dark plate or as the crate's wood. The
  original's ordering table paints the cage after the crate. The D17BI
  flat-prop rule did not apply: the cage is not flat.
- Fix (Modernized, game-wide): a prop's base faces, every corner on the
  mesh's bottom plane (its largest model y, exact integers), take the
  decal allowance flat props have (4 units), so they win over whatever the
  prop stands on by 2 units, and anything nearer still hides them. Host
  pieces and scene-depth packets share the rule (D17AL). Only depth
  moves: corners, UVs and ordering unchanged. No per-level data.
  `DNTTK_PROP_BASE_CONTACT=0` (developer) restores the plain rule. Classic
  shares the near path; Vanilla never reaches it. Note 629.

**2026-12-09 - accepted.** User accepted. Done.

### D17BZ - DRAW DISTANCE ORIGINAL robustness pass (no tears)

**Status: Done (user-accepted 2026-12-12). Dependencies: D17BR (level geometry guide, note 617), D41V.**

In the user's UI slot 5 save (TIME TO KILL, level 0), walking forward and
backward shows a tear in a ceiling where the sky shows through. The user
then found it happens with DRAW DISTANCE ORIGINAL: the setting, not a hole
in the level. The save is copied privately to `research/savestates/d17bz/`
(file slot 04).

At ORIGINAL the game's own room walk draws the world (its own room and
piece culling, view limits and far clip); EXTENDED draws through the host
world pass instead, and D41V only feeds the lighting from the original
walk. A ceiling that opens to the sky for a moment fits a room or world
piece the original walk drops for a frame, a piece cut by its limits, or a
seam the host draw leaves open on that path.

Scope: a robustness pass on ORIGINAL, game-wide, not a fix for one spot.
- Reproduce with the user's movement at the save's spot (private card copy,
  ORIGINAL vs EXTENDED), at the player's frame rate; confirm on the real
  display, not only offscreen (llvmpipe).
- Find which pieces drop out and why (trace the walk's room list and the
  drawn primitives frame by frame around the tear).
- Smooth it out so ORIGINAL keeps the original range and look but never
  tears: for example margins on the walk's culling, keeping rooms a frame
  longer, or drawing the original range through the host world pass;
  pick the leanest sound fix, for every level.
- Then sweep other levels at ORIGINAL for the same class of tear.

Acceptance: no tears at the slot 5 spot walking forward and back at
ORIGINAL, matched before/after shots, the original draw distance
unchanged, EXTENDED and Vanilla unchanged, frame cost measured; the user's
check.

Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/d17bz/`
(local; private card copy with the save at `research/savestates/d17bz/`
and copies of six other levels' saves; offscreen on the desktop's GPU,
first person, FRAME RATE AUTO and 180; player files hash-checked by every
run).

- Reproduced: walking forward and back (and running, with Shift) in the
  slot 5 subway, a 1-3 pixel line of the background (the level's
  near-black purple sky color) crosses the far ceiling just above the
  original's far end, moving and flickering from frame to frame. A
  detector for thin components of that color found it in 88 of 120 frames
  walking at ORIGINAL; EXTENDED had none there.
- Cause (MEASURED): the portal rectangles. At ORIGINAL the game's own walk
  draws the world (D41V), and the room walk skips faces whose corners all
  lie beyond an edge of the integer screen rectangle of the opening a room
  is seen through. For distant openings that rectangle falls a pixel or two
  short of the ceiling behind it: the D17P case. D17P's 2-pixel margin
  (`widen_portals`) ran only at EXTENDED. Ruled out: precise NCLIP culling
  (tried at ORIGINAL; in Polymorph the world faces go through the host near
  clip, 0 GTE NCLIP checks, no change; reverted).
- Fix: `draw_distance.inc` `draw_distance_apply` runs `widen_portals` at
  the room walk at ORIGINAL too (Modernized only). Only rectangles grow,
  within the view; the view limits and the rooms listed stay the game's,
  so the original range and its far end are unchanged. The D17Y open upper
  edge comes with it. `DNTTK_PORTAL_MARGIN=0` (developer) turns it off.
  Debug JSON `draw_distance.original_margin` (renders, nanoseconds).
- Evidence: slot 5 walk, margin off 88/120 frames with the line, on 0/120
  (an earlier build: 142/180 and 4/180, the 4 single 8-12 pixel specks
  also seen at EXTENDED). Matched before/after shots:
  `research/before-after/d17bz/` (local). Frame cost: about 3 microseconds
  a render (0.66 and 0.72 ms over about 240 renders), game pace unchanged
  (59.99 and 59.98 fields a second over 300 fields of walking, margin on
  and off, each twice). EXTENDED walk after the change: no line (6 threshold
  specks against 3 before, same kind). Vanilla: the margin never runs (0
  renders, 0 rectangles).
- Sweep: the same walk at ORIGINAL with the margin off and on in saves of
  levels 1, 2, 3, 6, 10, 12 and 21: no tear seen before or after (center
  crops compared by eye); several of those spots face a near wall, so long
  views elsewhere are covered by the rule, not by a measurement.
- Limits: not checked on the real display or at the display's own 180 Hz
  (the 180 Hz runs were offscreen); Classic not checked (it gets the same
  margin through the same walk).

User accepted (2026-12-12).

### D17CA - EXTENDED draw distance: enemies killed before their scene

**Status: Done, user-accepted 2026-12-12. Dependencies: D17AQ (dormant enemies), D61 (level atlas, note 559).**

Report: TIME TO KILL (level 0), just before the subway cart is sent down
the track (room 23 at 30796 -6011 41695, facing 96; landmark line
`NAME 0 30796 -6011 41695 96`). Three pig cops wait behind the cart. With
DRAW DISTANCE EXTENDED two of them are dead by the time Duke gets there,
run over by the cart; at ORIGINAL all three are alive. The user's UI slots
6 (the cart gone; its far end is past the ORIGINAL range) and 7 (the three
pig cops alive at ORIGINAL) are copied privately to
`research/savestates/d17ca/` (file slots 05 and 06). This is the only case
of EXTENDED changing play the user has seen so far.

Cause (from the atlas, `research/atlas/level00.json`; not yet confirmed in
game): spawners 62, 63 and 64 (type 57, pig cops, class 6) are the level's
last three, all in room 23, 4641, 6137 and 7841 units from the reported
spot. The original creates a spawner's enemy only inside its fog radius
(D17AQ); EXTENDED creates it at the extended mesh limit and keeps it
dormant (its controller does not run) until Duke is near or it is hurt.
Created early and standing still, they are in the cart's path when it
runs; the original never let them exist then. A dormant enemy hurt by
anything wakes for good, so the cart kills them as it would kill awake
ones.

Options (private artifact, see the session's link): (1) a spot fix, a
per-level list of spawners that keep the original reach (data, not code
per level), with level 0 spawners 62-64 its first entry; (2) a detector in
`enemy_reach.inc` that logs a dormant enemy hurt or killed with no attack
from Duke (level, spawner, position) and prints the ready list line, so
players and the lab name new cases; (3) a lab sweep with the atlas: for
every level, list spawners that only EXTENDED creates early and that share
a room with a moving object, for review; (4) systemic alternatives
(dormant enemies immune to world damage; or spawners in a hazard's room
always at original reach), judged riskier: the first shows the cart
driving through them, the second needs hazard paths the atlas does not
record. Custom levels built later assume EXTENDED and need none of it.

Decision (2026-12-12): the user chose options 1 and 2 for this job (the
spot-fix list and the detector). Option 3, the atlas sweep, is its own job,
D17CB. Option 4 is not taken.

Acceptance: the three pig cops alive behind the cart at EXTENDED in slot 6
and from the slot before it; ORIGINAL and Vanilla unchanged; the detector
silent on a normal walk through the level and naming spawners 62-64 with
the list entry removed.

Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/d17ca/`
(local; private card copy with the user's UI slots 5, 6, 7 and 9 from
`research/savestates/d17ca/`, `d17bz/` and `d41aa/`; offscreen, debug port;
every run checks the player's saves and settings unchanged).

- Cause (MEASURED, corrects the atlas reading above): the UI slot 6 and 7
  saves are both after the train ran. The scene is the ticket booth (UI slot
  9, D41AA): pressing E there sends the train west from room 23 (D41AA's
  states 0-4) and, in the same press, enables spawners 62-64 (row flags
  0x10010 cleared). Duke is at the booth, about 30000 units from them, past
  the original radius (28072 in level 0), so the original creates them only
  later, when Duke comes back. EXTENDED created them at once, dormant at
  their spawn points; the car is 9470 long and its tail sweeps west over
  them: rows 63 and 64 died in most runs (flags 0x40000004), 63 alone in
  one, row 62 lived. No class damage handler (table 0x800c5ecc, class 6
  0x800a383c) is called for those deaths: the train kills directly.
- Option 1, spot fixes: `enemy_reach.inc` `reach_keep_list`, one data line
  per spawner (level, row, enemy type; a row of another type is left alone).
  A listed spawner gets the original range test for creation and removal
  (`reach_range` returns before changing a0); an enemy the player has hurt
  or woken by a far hit still stays (D17BF1), and its sleeping copy still
  shows. First entries: level 0, rows 62, 63, 64 (type 57).
  `DNTTK_REACH_KEEP=0` (developer) ignores the list.
- Option 2, detector: at each spawner tick, an enemy that was dormant at the
  last tick and has lost health or died, more than 2048 from Duke, with no
  attack from Duke in the last 90 frames (his rounds at each sweep, blasts
  and flames he or a barrel chain caused, kicks: stamped from
  `far_hits.inc`), is logged once per spawner per level load:
  `[TTK reach hazard] level 0: dormant enemy of spawner 63 (type 57) hurt
  with no attack from Duke, spawn point 35297 -5996 40560, 29244 from Duke;
  to keep its original reach add {0,63,57} to reach_keep_list
  (enemy_reach.inc)`. Debug JSON `draw_distance.enemies.keep` and
  `.hazard` (hits, reported, last line).
- Procedure for new cases: a `reach hazard` line in a session log (or a
  D17CB lead) names the level and spawner; check it at both draw distances
  and add its line to `reach_keep_list`.
- Evidence (UI slot 9, E pressed, 6-12 s after): EXTENDED with the list,
  rows 62-64 not created during the run (flags 0, as at ORIGINAL), detector
  silent; walking back east all three are created, at 3750 health, and come
  for Duke, as at ORIGINAL. List off: rows 63 and 64 killed, the detector
  reported exactly those two with their lines. ORIGINAL: rows 62-64 enabled
  and not created during the run, the list never consulted (0 tests).
  Detector with the list off on a god-mode walk through ten rooms of level 0
  from UI slot 5 (rooms 5, 12, 19, 23, 30, 40, 51, 61, 70, 82): silent
  (0 hits). Vanilla: the list never consulted (0 tests); the booth's E is
  a Modernized key there, so the train run itself was not repeated in
  Vanilla. Unit tests 348 OK (2 skipped).
- Limits: not played by hand; a hazard striking within 90 frames of Duke's
  own shot or blast is not reported; the detector reports, it never fixes.

User accepted (2026-12-12): played through the booth scene at EXTENDED,
all three pig cops alive.

### D17CB - Atlas sweep for enemies created early into a hazard

**Status: Done (user-accepted 2026-12-15).** Dependencies: D17CA (list and detector), D61 (level atlas, note 559).

D17CA's option 3, a job of its own because it is large. One offscreen run
over every level lists the spawners whose enemies EXTENDED creates earlier
than the original would (outside the original radius from where Duke can
first see them) and that share a room with an object that moves or hurts
(carts, trains, doors, crushers, lifts, hazards). The atlas has no hazard
paths or event triggers, so the list is leads, not proof.

The results are a private artifact: each situation with its level, room,
spawners, the moving object, a picture where one helps and a ready `goto`
line (backtick console) to review it in game. The user picks which ones to
action; each chosen one becomes a D17CA list entry, checked at both draw
distances. Cases the D17CA detector logs during playtests are merged in.

Work log, 2026-12-15 (Needs playtest). [Note 648](../documentation/648-d17cb-atlas-hazard-sweep.md);
lab `recomp/analysis/d17cb/` and results `research/d17cb/` (local; offscreen,
private settings at EXTENDED, empty cards, `DNTTK_REACH_KEEP=0`, god mode; the
player's files are hash-checked by every run).

- Static scan of the 21 levels' overlays: every call that starts a level
  object (`0x80091c88`: object, class, state; key panels `0x80092a84`), every
  scripted wake-up (`0x80091828`, AI node to spawner row) and reinforcement.
  101 set pieces in levels 0-3 and 5-11; doors (class 32) move no object,
  lifts and platforms (class 43) and the overlays' vehicles do.
- New developer command `goto setpiece N CLASS` (`goto.inc`): starts level
  object N as `0x80091c88` does, without the key or switch its script checks.
- Set-piece lab: for each one, the level reloaded, Duke at the nearest
  standing point past the original radius plus 3000, the far enemies left to
  EXTENDED, the set piece started and watched 15 s (objects, rows, the D17CA
  detector). Validated on the train: rows 62-64 woken, 63 and 64 killed, the
  detector named both, as D17CA measured.
- Room tour of every room of the 21 levels (803 arrivals of 920 rooms): no
  detector line; the only self-moving objects are small wanderers.
- Result: the train is the only set piece that hurt an enemy (already
  listed). Four movers pass near enemies that existed, dormant, and left them
  untouched: the TIME TO KILL wardrobe (room 8), the DUKE HILL vehicle
  (rooms 46-48) and moving block (room 31), the GOLD AND GUNS mine cart
  (rooms 1-3). No list entry added. Script-held rows besides the train's
  (TIME TO KILL 3, 4, 11-14, 57-59; DUKE HILL 16, 37) have no mover near them.
- False leads removed: BLOOD BATHS health readings that were an actor slot
  changing hands at a cap replacement (probe: Necro 8000, pig cop 3750 at
  creation; detector 0 hits); the GOLD AND GUNS vest pig blowing itself up
  near Duke.
- Results: a private page (the session's link) with a picture, the enemies,
  a `goto` line and a ready list line per situation.
- Limits: set pieces started by other means, hazards that only harm a moving
  enemy, and chains needing earlier steps are not simulated; the detector
  keeps watching in play.

User accepted (2026-12-15): no near miss is listed. A near-complete
playthrough at EXTENDED showed no set-piece breakage beyond cases already
reported and fixed. The D17CA detector stays in the build: a player's
session log (`build-local/logs/session-*.log`) names any new case with its
list line (`[TTK reach hazard]`).

### D17CD - GOLD AND GUNS skylight sky shows banding (room 1)

**Status: Done (user-accepted 2026-12-12).** Dependencies: D17AO1, D61B, D57W.

The user reported banding in the sky seen through the GOLD AND GUNS room 1
skylight, at 10727 -565 -342 facing 109 (landmark line
`NAME 3 10727 -565 -342 109`), the opening D57W fitted the light beam to.
GOLD AND GUNS borrows DUKE HILL's sky with D17AO1's cloud deck overhead. D61B
(work log 2026-11-26, sky) found that shipped skies never turn clouds
overhead and left the deck out of the restored old west sky, so overhead is
the plain backdrop; GOLD AND GUNS kept the deck. Expected quick fix: the same
treatment here (deck left out, or whatever D61B's change covers), unless the
banding turns out to be something else.

Acceptance: no banding in the skylight looking straight up and at an angle,
first and third person, at the player's frame rate; the other GOLD AND GUNS
skylights (D17BJ cabin) and the skies of DUKE HILL and the hidden levels
unchanged.

Work log, 2026-12-12 (Needs playtest). Lab `recomp/analysis/d17cd/` (local;
the D57W skylight lab: offscreen fresh boot, empty private cards, `goto`; the
player's files are hash-checked by every run).

- Cause: the banding is D17AO1's flat cloud deck. It tiled the bands' first
  panorama tile (page 0x3b u 0-63 v 0-63), whose top rows are black and whose
  clouds are horizontal streaks; mirrored cell by cell they form dark lines,
  and a flat plane seen at a slant crowds its texels toward the ring (by
  1/sin^2 of the elevation), so through the opening they read as bands.
- First pass: the deck removed (the D61B treatment). Overhead became the plain
  backdrop; the user asked for a little gently turning cloud back, as the
  early deck gave.
- Second pass: a dome with the band's puffy tile, mirrored. Its tiling still
  banded on the user's display: mirrored cell by cell, any tile becomes a
  kaleidoscope of bright and dark rows. The user also asked for the clouds
  to move.
- Fix, texture (`build_ttk_sky.py`): the deck is a low dome through each
  band's top ring (a sphere about the eye: a 6x6 plan grid cut to the ring,
  its points lifted onto the sphere, ring-edge points kept at the band's
  height so no crack opens). It samples our own seamless 128 x 128 cloud
  texture, tiled by translation (no mirroring): periodic value noise, five
  octaves from 32 to 2 texels, deterministic seed, matched to the histogram
  of the band's puffy tile (u 193-254, v 1-59) so it has the authored tones.
  The builder writes it 2 x 2 into page 0x0c of the bank's Duke Hill image
  (x 768, y 0; no borrowed mesh samples that page); the faces keep the puffy
  tile's CLUT 0x626c and flags. Pack 518960 bytes.
- Fix, motion (`sky_borrow.cpp`): the clouds never turned in GOLD AND GUNS.
  A temporary trace showed the sky routine ran only in the render workers
  (replay), whose RAM is discarded, so the live phase counter 0x800c0c64
  stayed put (600 for 5 s; DUKE HILL's advances 300 per second). After a live
  composition that did not run the routine, the counter now advances as the
  routine's own first lines do (game delta 0x800d21fc, not while the halves
  0x800be568 or 0x800d2540 are set). Measured: 300 per second, as on DUKE
  HILL; the fast deck turns once in about 110 s, the slow one in about 7 min.
  Only GOLD AND GUNS (a painted sky, Modernized, one player) takes this path;
  nothing else reads the counter (note 92).
- Third pass: the user flew the jetpack up the shaft into the open and saw
  two arcs across the sky: the dome's joins with the slow and fast bands.
  The bands fade into their black top rows (additive, so black adds
  nothing) while the dome started at full strength right above them. The
  dome's faces are now GT3 (shaded textured, 20-byte records) with a 32-step
  gray color table placed after the vertices (as the backdrop 0x611 keeps
  its colors): black at the ring, rising (smoothstep) to neutral 0x808080
  at 45% of the radius inward (about 62 degrees elevation). Neutral is the
  flat faces' level: the inside of the room 1 opening measures the same as
  before to 0.1 (mean 110.9 98.5 139.2, deviation 29.3 27.1 52.4); 0xe0e0e0
  had come out 15% brighter. Jetpack up the shaft (spawned, `act=jetpack`,
  Space): no seam at full zoom, clouds overhead blend into the bands.
- Unchanged: the restored skies (True Grit) still leave the deck out at run
  time, Modern 4's set is untouched, DUKE HILL draws its own sky.
- Evidence: room 1 under the skylight looking up, first person: before,
  streaks; after, soft clouds that move between shots 2.5 s apart; from the
  jetpack above the shaft, the dome fades into the bands with no arc. Third
  person and the D17BJ cabin shaft (room 45) show the same sky. A yellow
  screen tint seen about 5 s into one run is the same with the borrowed sky
  off (`DNTTK_SKY_BORROW=0`): a level effect, not this change. Before/after
  in `research/before-after/D17CD/` (local). Python suite 348 OK (2 skipped);
  `check_repo.py`, `check_jobs.py` OK.
- Limits: offscreen (llvmpipe) at the lab's rate; the user's display at 180 Hz
  is the check. The texture repeats about three times across the dome, so a
  wide opening could show the repeat. Other machines need the rebuilt
  `ttk-sky.pack` with the binary.

**2026-12-12 - Done.** User accepted.

### D17CE - Boss arenas get a sky (THE REAPER, MOLOCH)

**Status: Done (user-accepted 2026-12-14).** Dependencies: D61B, D17AO1.

From the D20L playtest: THE REAPER (level 27) and MOLOCH THE GATEKEEPER
(level 29) load no sky of their own, so the open space above their walls is
black. The user chose the Los Angeles sky (TIME TO KILL's backdrop and cloud
bands, D61B's modern set) for both, with the Old West sky kept ready to
compare. WING'ED DEATH has its own sky and is unchanged.

Acceptance: both arenas show the Los Angeles sky above the walls in play and
behind the level-end screen; no seams or banding; Vanilla unchanged.

Work log 2026-12-13: `sky_borrow.cpp` `lent_skies` ({27,1},{29,1}): a level
in the list that loads no sky (all sky words zero) draws the lent set
whenever the game draws its sky, the same path D61B uses for MODERN 4
(`sky_borrow_always`; `sky_background` forces the request). Developer switch
`DNTTK_BOSS_SKY`: `la` (default), `west` (DUKE HILL's set 0), `off` (black,
as the original). Offscreen shots: THE REAPER shows the Los Angeles clouds
above the arena walls; MOLOCH's hall is mostly roofed, the sky shows in the
open strip above the walls. Not yet judged on the real display.

### D17CE1 - A mountain horizon for the boss skies

**Status: Done (user-accepted 2026-12-15).** Dependencies: D17CE.

The user liked THE REAPER's borrowed LA sky; where it meets the arena it
ends in a flat line. Add a horizon band of distant mountains: the Old West
range from Episode 1's sky, perhaps tinted for night, or another of the
game's own ranges. The design is the agent's call; check it on MOLOCH too.

Work log 2026-12-15: the lent LA set had no fixed horizon ring (the
routine's word `0x800da344` zero), so its cloud bands stopped in a flat line
at y -83 over the black fill. `sky_borrow.cpp` now puts DUKE HILL's mountain
ring `0x612` in that slot while the lent LA sky is drawn: the routine's own
fixed-ring path, as on DUKE HILL, whose ring tops meet the bands' lowest
ring. Night tint: the ring copy's faces name new CLUTs in the second bank
(x 448, y 413), each a moonlit violet ramp of DUKE HILL's own (brightness
relative to the CLUT's brightest, power 1.3, times RGB 52, 50, 84), so the
range reads as a dim silhouette lit at the ridges under the night clouds.
The copy and a table for ids `0x612..0x61b` live inside the borrowed copy
(second bank, `sky_borrow_owns`). Developer switch `DNTTK_BOSS_HORIZON`:
`night` (default), `day` (DUKE HILL's sandy colors, for an A/B), `off` (the
flat line). Modern 4, True Grit, DUKE HILL and the `west` boss sky
unchanged. Evidence (offscreen, vista camera raised 0/1500/4000):
THE REAPER shows the range all round above the arena walls, also from the
ground between the walls; MOLOCH's hall is roofed, its peaks show in the
open strip from high up; Modern 4 has no ring. Shots
`research/before-after/D17CE1/` (local). Unit tests 348 OK. Not yet judged
on the real display. Note: `documentation/398-d17ao1-borrowed-sky.md`.

2026-12-15: played on the real display; the night range is the boss
arenas' sky. User accepted.

### D17CC - Floor blood pops in and out while moving

**Status: V2 (post-release; fix reverted 2026-12-12).** Dependencies: D17AT, D44A.

The user reported from MINER 69ER (UI slot 10, the tunnel below the drill
with blood on its floor and walls) that the blood pops in and out while
moving back and forth during the tremor's earthquake; it is otherwise
stable (D17AT), and the blood rule itself should not change.

**Work log (2026-12-12, Needs playtest).** Lab `recomp/analysis/d44e/lab.py`
(local; a private copy of the player's saves, UI slot 10, offscreen, first
person, player files hash-checked unchanged): S and W in turn, 0.6 s each,
a screenshot about every 50 ms (`STILL=1`: standing). Measure
(`dips.py`): the red pixels of the floor area (x 150-874, y 230-440 of
1024x576); a pop is an image under half of both its neighbors (whole floor
blobs vanishing for one image and coming back; wall blobs did not).

Slot 10 stands in room 28 at z 6550, inside the D44D tremor, so every run
there has an earthquake (or, with EARTHQUAKES off, the level's own jitter);
the first comparisons "without the earthquake" were not, and are withdrawn.
A temporary developer switch (removed) zeroed the shake or skipped the
earthquake's camera altogether:

| Case (moving, 180 Hz unless noted) | Pops |
| --- | --- |
| standing still, full earthquake | 0 of 128 |
| earthquake camera unused | 0 of 233, 0 of 247 |
| full earthquake | 4 of 230 (60 Hz: 4 of 97) |
| earthquake with zero bob and yaw | 4 of 231 |
| full earthquake, decal depth pass 8 / color 10 (not kept) | 0 of 232 |

A shake of zero still popped, so the cause is the earthquake's camera
handling, not the shake. `quake_end` (`frame_replay.cpp`, D44A) puts the
steady camera back after each composition and gave the view translation
(`+0x34`) the eye's value (`+0x14`); the two differ by a rounding unit, and
blobs lying a few units inside the tunnel's uneven rock floor then lost the
decal depth test to it whole in some images. Fix: each gets its own steady
value back (`c.view_t`). After: full earthquake 0 of 232 (180 Hz), 0 of 244
(180 Hz, again), 0 of 173 (60 Hz); zero shake 0 of 237. The decal rule
(`model_depth.inc`, D17AT12: depth pass 4, color 6, farthest slot) is
unchanged: a first revision raising it to 8/10 hid the pops but was
reverted. `ttk-near-test` PASS.

**Revision (2026-12-12, reverted, Todo).** In play the fix was worse: inside
the tremor the floor blood slid across the screen in front of Duke until he
left the earthquake area. The `quake_end` change is reverted (the view
translation gets the eye's value again, as D44A shipped), so the pops are
back but the blood stays in place. The lab's dip measure did not catch the
sliding. Not yet understood: why the decals follow the restored view
translation; the next attempt should compare decal screen positions
frame to frame, not only red-pixel counts. Minor; the user moved it to
V2.

### D17CE2 - A Los Angeles city skyline for the LA stages' horizon

**Status: Done (user-accepted 2026-12-16).** Dependencies: D17CE1, D18E.

From the D18E playtest: mountains should not appear on a Los Angeles level.
E1C1 showed DUKE HILL's night range (D17CE1) round its lent LA sky, and on
E1C1, E1C2 and E3C2 a piece of that range showed at the edges of the full
automap. Replace the range on the LA stages with a city skyline of our own:
a horizon band in the exact manner of TIME TO KILL's mountain band (its
size, 4-bit palette and dithering), whose subject is the night skyline of
Duke Nukem 3D's first level (Hollywood Holocaust's parallax sky): the same
colors and look, done as a TIME TO KILL band. Drawn with the project's image
tools.

Work log 2026-12-16:

- Study. Duke Nukem 3D's first level draws its parallax ceiling with tile 89
  (`LA`; read from E1L1.MAP's sectors), eight 128 x 300 panels of tiles
  89-93 in EDuke32's `G_InitMultiPsky` order: near-black towers read only by
  warm yellow window grids, red aviation lights on roof corners and masts,
  one tower with a lit crown band, gray clouds behind, a dark hill with
  scattered lights. TIME TO KILL's horizon band (DUKE HILL's ring `0x612`):
  36 FT4 faces of 10 degrees at radius 474-480, y -83..0, each a 64 x 64
  4-bit tile (three tiles on page `0x3b`, repeated), one 16-entry ramp with
  entry 15 clear; the silhouette in the top 15 rows, the body fading to black
  toward the horizon with scattered-pixel dithering between neighboring
  shades.
- The band: `recomp/assets/sky/la-skyline.png`, 768 x 64, 16 colors, twelve
  seamless 64 x 64 tiles (the city repeats three times round the horizon).
  Drawn by `recomp/tools/local/draw_ttk_skyline.py` (seeded): two downtown
  clusters each with a lit-crown tower, a pyramid cap, a mast with a beacon
  and stepped setbacks; lower blocks and gaps between them; hazy far blocks
  and hills behind; window grids in three styles dimming toward the
  horizon; red beacons on about half the roofs; the lowest eight rows
  dithered to black as the mountain band's are. The palette sits below the
  night sky's tone at the horizon (measured on screen) so the towers read
  as silhouettes. The layered source (hills, far blocks, towers) was
  assembled in Photon Studio (local, `research/skyline/`).
- Pack: `build_ttk_sky.py` adds a `TTKSKYC1` section: the ring `0x612`'s
  bytes with its faces re-pointed (followed corner to corner round the ring,
  tile k on face k) to the band's tiles on the second bank's free page
  `0x13` (x 192-255, y 256-447) and one CLUT at x 448, y 417; the texels are
  4-bit indices of the PNG. A round-trip check of the pack: 12 tiles, 0 of
  49,152 texels different. D18E's costume texels now stay in x 0-191
  (builder and loader), leaving page `0x13` to the skyline.
- Runtime: `sky_borrow.cpp` loads the section (rectangles only inside that
  page and CLUT row) and paints it into the bank; a new horizon kind `city`
  takes the ring slot on the lent LA sky for E1C1 (21), E1C2 (22) and E3C2
  (26) (`city_horizon_levels`). The boss arenas keep the night range
  (D17CE1). Developer `DNTTK_BOSS_HORIZON=city` puts the skyline on every
  lent sky (A/B); `off`, `day` and `night` apply to all. (Superseded the
  same day: see the second pass.)
- Full automap: the map hides the world by emptying its ordering-table
  buckets, yet pieces of the fixed ring still showed at the map's edges
  (E1C1, E1C2 and E3C2; why they got through was not traced). On a full-map
  frame the
  sky hook now zeroes the ring word `0x800da344` for the sky call (after a
  lent sky's words are written) and sets it back at `0x8002e850`, before the
  lent words are restored (`automap_full_frame()`, automap.cpp). Every level,
  own or lent ring.
- Evidence (offscreen, vista camera raised over the walls, four headings):
  the skyline all round on 21, 22 and 26; THE REAPER keeps the night range;
  full map on 21, 22, 26 and DUKE HILL shows no ring; normal view unchanged.
  Shots `research/before-after/d17ce2/` (local).

Work log 2026-12-16 (second pass, after a playtest of the first):

- Mapping (user decision): the skyline belongs to the Los Angeles levels,
  not to every lent-sky stage. E1C2 (Old West) and E3C2 (ancient Rome) go
  back to the night mountains; E1C1 keeps the skyline; it is added to E1L1
  TIME TO KILL, E2L1 OBEY OR DIE and E3L1 PIG FACTORY (their own Los Angeles
  sky) and to E3L5 MOLOCH THE GATEKEEPER (a Los Angeles level: the cut
  MODERN 4 puts his lair there). THE REAPER keeps the mountains.
  `city_horizon_levels` = 0, 5, 9, 21, 29.
- Own-sky levels (`ring_only`): 0, 5 and 9 load TIME TO KILL's sky words
  with an empty ring slot. For the sky call the ring word becomes `0x612`
  and the table pointer the lent table, holding the city ring and, for every
  other id, the level's own table entry, so their own cloud bands are
  untouched; restored at `0x8002e850` with the other words.
- Setting: OPTIONS > ADVANCED > GRAPHICS > LA HORIZON, SKYLINE (default) or
  ORIGINAL (the sky as the game draws it, no ring). Profile schema 89
  `la_horizon`, `run.py --la-horizon`, `DNTTK_LA_HORIZON` read live;
  Vanilla always original. The mountains elsewhere are not part of it.
- The band, redrawn closer to Duke Nukem 3D's LA sky (tiles 89-93, studied
  again): that sky is a quantized photograph with black towers, sparse
  irregular lit windows in yellow-green, cream and olive, red lights on
  corners and masts, and the HOLLYWOOD sign on a dark hill with a radio
  mast. `draw_ttk_skyline.py` now paints each scene soft at four times the
  size, box-filters it down, adds grain and error-diffuses it into a palette
  taken from the reference's measured colors; red lights and the sign's
  letters are set texel-crisp after.
- Sixteen tiles (1024 x 64) in five scenes (Hollywood Hills, downtown,
  midtown, east, low), each starting and ending on one seam patch so they
  join in any order; the 36 faces put the hills, and the sign, once round
  the horizon. The face order is stored in the PNG (`ttk-faces`); the pack's
  texels grow to x 192-255, y 256-511 (the block y 448-511 was free).
- The ring's faces run right to left as seen from inside: the sign read
  backward on the first try. The pack now mirrors each face's tile and walks
  the order backward, so the band reads left to right.
- Evidence (offscreen): the skyline on 0, 5, 9, 21 and 29; the mountains on
  22, 26 and 27; E1C1 at eight headings shows the sign once, readable; LA
  HORIZON switched live on 0 and 21 (ring off and back); full map on 0, 5, 9
  and 29 shows no ring; pack round trip 16 tiles, 0 of 65,536 texels
  different; profile tests pass (schema 89).

### D17CF - Cloud band and magenta texels on FAMILY JEWELS' mountain ridge

**Status: Done (user-accepted 2026-12-15; [note 651](../documentation/651-d17cf-family-jewels-ridge.md);
filed 2026-12-13 from the D20L fifth playtest). Dependencies: none; Polymorph only.**

The user saw cloud texture come through the mountaintops behind FAMILY
JEWELS' castle (small squares along the ridge), looking from the level-end
spot `13818 1454 16134 61.3 20.2 16`. Lab (2026-12-13, 21:9, sway off,
pitch 5 from that spot): in the first second after the view settles a
faint light band lies across one peak's slope, gone a second later; a few
magenta texels sit along the ridge in every frame. Both are the same with
`DNTTK_SKY_WIDE=0` (the original sky geometry), so not the D17R widescreen
sky; the borrowed-sky work (D17CD, D17CE) does not touch this level. Find
the layer drawn over the mountains (a cloud piece's draw order or depth,
semi-transparency) and the texels' source (the ridge texture's edge or its
filtering), compare with the original at the same view, and fix what is
ours.

Work log, 2026-12-15 (Needs playtest; [note 651](../documentation/651-d17cf-family-jewels-ridge.md)).
Both come from the original's own data, not from our sky work. The cloud
squares: the sky routine squashes the slow cloud band to 0.625 of its height,
so its lowest row lies over the top of the mountain ring (`0x615`) and a
little nearer; by the faces' own sort depth (the game gives the ring one slot
of lead) its additive clouds were painted over the peaks. Turning layers off
in RAM confirmed it (slow band off: gone). The magenta outline: the ridge
texture's anti-aliasing ramp (CLUT entries 5-12) is pure purple with no
green, drawn opaque at 0x808080 (entry 5 gives exactly the measured
(0x31, 0x00, 0x39)), against a gray-violet sky. Modernized fix in
`near_clip.cpp`: the fixed horizon ring takes 4 more slots of lead on every
level that has one, so it is painted after the clouds
(`DNTTK_SKY_RING_LEAD=0` for the game's one slot); FAMILY JEWELS' ridge faces
read the same ramp with the sky's green from the second bank at (256, 483)
(`sky_borrow.h`, `DNTTK_SKY_RIDGE_EDGE=0` for the original). Lab (21:9 and
16:9): the level-end view and a full turn are clean, the world still covers
the ring; level-end spots on levels 1, 6, 8, 10, 11, 27, 28 and 29 differ
only by animation. `ttk-near-test`, `ttk-sky-test` (new ridge checks) and the
Python tests pass. Before/after `research/before-after/d17cf/` (local).
Remaining: the user's look on the real display.

**2026-12-15 - Done.** User accepted.

### D17CG - Texture on the top of the LA street lamp posts

**Status: Done (user-accepted 2026-12-15; [note 650](../documentation/650-d17cg-street-lamp-top.md)).
Dependencies: none.**

From above (jetpack height, the vista camera) the top surface of the LA
street lamp post has no texture, and it shows strongly in vista shots. The
post is prop type 160 (D57I, [note 540](../documentation/540-d57i-sodium-street-lamps.md)):
a 26-vertex pole with an arm out over the road to a cobra head, on levels 0
(TIME TO KILL, 6 posts), 5 (5) and 9 (6), the shared LA street block.

- First find out what the top is: a face with no texture (flat or vertex
  color only), a texture page or UV that samples an empty area, or no face
  at all (an open top showing the inside or the sky). Compare with the
  original drawn the same way (Classic or a Vanilla run) to separate the
  model's own state from anything of ours.
- Fix the model, not a per-level spot: the post type everywhere it appears.
  A mesh or material revision follows the accepted style guide
  ([note 265](../documentation/265-native-mesh-art-style.md), D08A28
  revision 5): angular geometry, texel density and painted materials
  matching the post's own texture, an original TTK-style piece. Keep D57I's
  lens glow and the sodium light in place.
- Check from the jetpack and in vista mode (`vista here` above a post) on
  all three levels, at 21:9 and 16:9, and from street level, where the post
  must look unchanged.

Work log, 2026-12-15 (Needs playtest; [note 650](../documentation/650-d17cg-street-lamp-top.md)).
The top is no face at all: the model (type 160, model 424) has no face over
the pole's cap, the arm's top or the head's top, so from above the arm read
as two rails with its inside open. As D66A's valve wheel, the polygon list is
copied to mod memory with three quads on the model's own vertices, textured
with the post's own tiles (the pole's olive metal on the cap, the arm's gray
band on the arm and head), and the mesh points at the copy
(`hidden_level_look.cpp`, `street_lamp_cap`); `near_clip.cpp` and D57I's post
finder accept the copy. One model serves every post on levels 0, 5 and 9. Lab:
the cap on all three levels, the sodium light still on 6, 5 and 6 posts, the
street view unchanged, a savestate keeps it. Modernized only;
`DNTTK_LAMP_CAP=0` turns it off. Before/after `research/before-after/d17cg/`
(local). Remaining: the user's look from the jetpack and a vista, at 21:9.

**2026-12-15 - Done.** User accepted.

### D17CH - OBEY OR DIE: desk back see-through (room 12)

**Status: Done, user-accepted 2026-12-20. Dependencies: D17BR (level geometry
guide, note 617).**

On OBEY OR DIE (level 5) there is a desk where a cash register would be.
Seen from behind, in room 12 at 5959 -9724 -314, facing 208 (landmark line
`NAME 5 5959 -9724 -314 208`), the back of the desk is transparent. From the
other side, in room 17 at 5583 -9726 -2328, facing 354 (landmark line
`NAME 5 5583 -9726 -2328 354`), it is opaque. Make the two sides consistent.

- First classify it (D57O): find whether the desk is a prop model or part
  of the level's room geometry, and whether the back has no face, a face
  culled from that side, or a face with a transparent texture or texels.
  Compare with the original drawn the same way (a Vanilla run) to separate
  the game's own state from anything of ours.
- Fix it at its owner. A prop model is fixed as the model, everywhere it
  appears. Level geometry is fixed in place, on the level's grid and in its
  piece format (note 617). New faces take the desk's own textures.
- Check both landmarks in first and third person, and from any other angle
  where the desk shows.

Work log:

- 2026-12-20 - Needs playtest. The desk is a prop, object type 196 (12
  corners, 600 x 600 x 340), not level geometry. Its customer side has a
  top strip, a kick strip and a single-sided recessed panel on the back
  plane facing the customer; its clerk side has no face, so from room 12 the
  desk was an empty frame. D17BA's open-model rule skipped the panel because
  its back is the model's outside. Fix in `near_clip.cpp`: a list of
  backless models keyed by their corner checksum. A listed model's inward
  side-wall face also gets its back side, closing the desk with its own
  texture. The same model has four copies each on TIME TO KILL, OBEY OR DIE,
  PIG FACTORY and Modern 4, and all of them get the fix. Developer switch
  `DNTTK_MODEL_BACKS=0`. Before/after offscreen shots in first and third
  person: room 12 closed, room 17 and the room 13 desks unchanged. Local
  unit tests pass. [Note 665](../documentation/665-d17ch-desk-back.md).
- 2026-12-20 - Needs playtest, round 2. The user found the OBEY OR DIE desk
  plain black next to TIME TO KILL's textured copy, and reported a flicker at
  its lower left (video, and a save state at the customer side). The black is
  the level's own tile. The body now takes TIME TO KILL's tile through the
  D61B look pack (level 5 entry, the donor block and CLUT copied to free
  VRAM). The flicker (the west wall over the desk's left side panel, 7-37
  units in front of the wall) did not reproduce in about 2,900 lab frames,
  the user's save state replay included. At the user's choice, the desk's
  faces take 32 units of contact depth and two slots of painter lead
  (`DNTTK_DESK_CONTACT=0` off). Unit tests pass. Note 665.
- 2026-12-20 - Done. The user's playtest on the real display: the flicker
  is gone and the textured desk is right. User accepted.


### D17CI - MOLOCH: ceiling strip open to the sky, and the dais structure seen from one side

**Status: Done, user-accepted 2026-12-22. Dependencies: D17BR (level geometry guide, note
617), D17CE (the lent sky that now shows through the gap).**

Two defects in MOLOCH THE GATEKEEPER (level 29), room 6, the boss arena:

- At -3942 -500 -12766, facing 137 (landmark line
  `NAME 29 -3942 -500 -12766 137`), a section of the ceiling is missing and
  the sky shows through it. Fill it.
- In the grille-covered section in the middle of the arena, seen from
  -143 -510 3680, facing 181 (landmark line `NAME 29 -143 -510 3680 181`),
  the structure inside has walls drawn from one side only: walking round it,
  its back side disappears. Make it visible from both sides, as earlier
  one-sided fixes did (D17CH, D17BA).

Follow the level geometry standard (note 617): find the faces in the data,
classify, stay on the grid and in the level's own textures, check collision,
Modernized only, a developer switch, before/after shots.

Work log:

- 2026-12-22 - Needs playtest. **Ceiling:** the north row of the arena's
  rim (z -15360..-14336) has its flat ceiling at y -3072 only in its two
  end cells (x -5120 and x 3072, the same tile, entries 278 and 467); the
  seven cells between have no face, so the lent sky showed between the wall
  top and the sloped ceiling. Collision has the same opening (no ceiling
  layer there). The D66C gap filler could not see it (the wall-top edges
  count as shaft rims, and the gap is low in the room), so a checked entry
  in `sky_borrow.cpp` (`ceiling_strips`, built in `find_shafts` with the
  D66C tile writer) fills the seven cells with the end cell's face shifted
  along the row: same entry, corner order and flags, the room's own paint at
  every corner. `DNTTK_CEILING_STRIP=0` leaves it open. **Dais:** the
  grille dais (x -4096..4096, z -4096..3072, ramps up to a platform at
  -384) covers a tub, a pit down to 3072 around a hollow core. Its 249
  faces are single-sided and most face away from a viewer above the grille,
  so looking through the grille the far side and the core's funnel were
  culled. Faces in that box are now drawn two-sided in the Polymorph world
  path (`stray_faces.h` `two_sided_boxes`, `near_clip.cpp`). The two grille
  tiles (ramp slab and platform) kept their cull in this round (changed in
  round 2). No back-to-back duplicates there. `DNTTK_TWO_SIDED=0` keeps the
  original cull; `DNTTK_TWO_SIDED_BOX` is a lab override. Offscreen
  before/after shots (`research/before-after/D17CI/`, local): the strip
  closed from the reported view and looking up; through the grille from the
  dais edge the far wall no longer shows through the structure. Level 9's
  D66C caps are unchanged (2 tiles). Local unit tests pass (354, 2 skipped).
  Remaining: a playtest on the real display at both landmarks, walking
  round the dais; a jetpack flight straight up the strip passes through the
  drawn ceiling (render fix only, as with every cap).
  [Note 671](../documentation/671-d17ci-moloch-ceiling-and-dais.md).
- 2026-12-22 - Needs playtest, round 2. The user confirmed the ceiling
  fixed but found only about half the dais drawn from both sides. A
  near-clip trace showed all 172 non-grille faces in the box drawn
  two-sided; the 77 faces with the grille slab tile, kept one-sided on
  purpose in round 1, culled on the far sides of the octagon as seen from
  outside. The exception is removed: the whole box is two-sided, so every
  side's grating shows (a denser lattice through both faces of the slab).
  Offscreen shots from floor level on four sides. Note 671.
- 2026-12-22 - Done. The user's playtest: the ceiling strip closed and the
  dais drawn from both sides on every side. User accepted.

### D17CJ - DUKE HILL: the open bookcase door flickers (room 22)

- Report (2026-12-23, UI slot 1): in its open state the hidden door's texture
  flickers heavily while looking around; closed (a fresh level) it looks fine.
- Acceptance: the open door is steady from every heading, on top of the wall as
  in the original; the closed door, other flat props and Vanilla unchanged.
- 2026-12-23, Needs playtest ([note 677](../documentation/677-d17cj-open-bookcase-door.md)):
  the panel (type 615, one flat sheet at x 23549) stands 3 units behind the
  shelf wall (x 23552); the flat-prop allowance of 4 units (D17BI) left 1, and
  the view's rounding used that up. Upright flat props now take 8 units
  (`near_clip.cpp`, `DNTTK_SHEET_PROP_CONTACT`). 26 headings from a private
  copy of the save: the wall takes over at 3 with the old rule, at none now.
  Near-clip contract test and local unit tests pass.
- 2026-12-23 - Done. Confirmed fixed in play. User accepted.

### D17CK - Wrong wall textures: DUKE HILL and HOG HEAVEN

**Status: Done (user-accepted 2026-12-24, [note 688](../documentation/688-d17ck-wall-art.md)). Dependencies: D17BR (level geometry
guide), D08L7 (second texture bank).**

Report (UI slots 1-8), wall textures laid wrongly by the original levels:

- DUKE HILL: slot 1, artifacts on the parapet; slot 2, a lintel whose logs do
  not line up; slot 3, the wrong tiles at the top of the timber building; slot
  4, tiles with a black background showing.
- HOG HEAVEN: slots 5, 6 and 8, courses and columns that do not line up; slot 7,
  a wall tree with its top drawn twice.

Acceptance: each spot reads as one continuous wall, matching the level's own
correct examples; geometry, collision, saves and Vanilla unchanged.

- 2026-12-24, Needs playtest: the build repairs nine tiles from the owned disc
  (`build_ttk_walls.py`, `ttk-walls.pack`) and lists 134 faces (22 and 112) that take them or
  another tile of the level; the Polymorph world path swaps only the picture of
  a face whose record matches (`wall_art.h`, `DNTTK_WALL_ART=0` off). All eight
  slots checked offscreen, on and off; Vanilla slot 4 is pixel-identical. Tests:
  `test_wall_art.py`. Other levels were not surveyed for the same faults.
- 2026-12-24, Done. User accepted.

### D17CL - A roofed hall's ceiling shows over the courtyard wall

**Status: Done (user-accepted 2026-12-24, [note 689](../documentation/689-d17cl-roofed-rooms.md)). Dependencies: D17BB, D17BC (over-the-walls
rule), D17BR (level geometry guide).**

Report (UI slot 1, LET THE GAMES BEGIN): over the wall in front of Duke the inside of the next
room's ceiling is visible. That hall has a raised middle; the matching hall opposite has a pointed roof.

Acceptance: no part of either hall shows over the courtyard's walls; the halls look the same
inside and through their doors; other levels lose no scenery; Vanilla unchanged.

- 2026-12-24, Needs playtest: the original never showed it. Our over-the-walls rule took the
  hall for open sky, because the disc flags it so. A room with a ceiling over all of its floor
  (`roofed_room.h`) now shows through openings only, in both renderers
  (`DNTTK_ROOFED_ROOMS=0` off). Compared on and off in 148 views on four levels; tests:
  `test_roofed_room.py`. Small scraps remain from wall-top height in later yards of the level.
- 2026-12-24, Done. User accepted.

### D17CM - Something in the shopping cart has no texture

**Status: Done (user-accepted 2026-12-25). Dependencies: D17BR (level geometry guide).**

Report (UI slot 1, TIME TO KILL, level 0): the shopping cart holds something that shows with a missing
texture. A read-only copy of the save and its picture is in the ignored `recomp/analysis/d17cm/slot1/`.

Scope: find the faces and what they ask for (texture page, palette, coordinates), and whether the
original shows the same or this port lost it. If the disc never had it loaded, deduce what it was
meant to be from the level's other textures, other carts and other levels. Present the candidates
with pictures before choosing one.

Acceptance: the cart's contents read as a believable object in the game's own style, approved by the
user; geometry, collision, saves and Vanilla unchanged.

- 2026-12-25, identified, nothing changed in the game. The object is its own prop: type 223, model
  `0x206`, beside the cart (type 222), 32 vertices and 38 faces. Every face has palette `0xFFFF` and
  page 0, so it samples screen memory. The disc has the same in all three levels that load the model
  (0, 3 and 12); only level 0 places it. This port did not lose the texture.
- Its shape is a cranium with a face and jaw on one side, and its texture coordinates survive: a
  mirrored half face (16 x 32), a side view (32 wide), back, top and base. By inference, a human skull.
  The skeleton prop (type 294, model `0x257`) has no head.
- Skull art is on the disc in levels 2 and 11 (side 24 x 24, bearded front 16 x 32), used by the
  seated dead man (type 755, level 2). That it was this model's own texture is not proven.
- Seven looks were painted on the real mesh for the choice: painted skull (recommended), skull from
  the disc art, mannequin head, severed head, helmet, watermelon, trash. Scripts and pictures are in the ignored
  `recomp/analysis/d17cm/work/`. Next: the chosen look in game, Modernized only.
- 2026-12-25, Needs playtest: the painted skull, chosen by the user, is in the game
  ([note 698](../documentation/698-d17cm-cart-skull.md)). It is an entry in the look pack (D61B). Checked
  offscreen on the reported save, on a fresh start and in Vanilla (unchanged). The game's own placement
  turned the face to the wall; the user chose to turn it to the room, Modernized only (heading 0 to 2560).
- 2026-12-25, Done: user accepted.

### D17CN - Curb strip missing under one alley wall panel

**Status: Done (user-accepted 2026-12-30). Dependencies: D17.**

A tester saw one piece of texture that looks off in the first alley: level 0, room 7, at 13738 -9722 13994 facing 330 (`goto 13738 -9722 13994 face 330`).

Reproduced in the current Linux build, 2026-12-29: right in front of that spot, about one cell of the brick wall runs down to the paving, while the gray curb strip at the foot of the wall goes on to its
left and right. Picture in the ignored `research/alpha3-reports/`. That this is the piece meant is likely, not confirmed.

- Look at the same spot in Vanilla first: is it in the original's data, or did our wall, texture or shadow work cause it?
- If it is the original's, propose the fix by the level geometry guide ([note 617](../documentation/617-d17br-level-geometry-guide.md)): the neighbor's tile and vertex colors, on the grid.
- Search the other levels for the same fault: one panel without the foot strip that both neighbors have. Level 4's room 7 is a copy of this alley.

Acceptance: the strip runs through at this spot in first and third person; the cause is written down; other places found are listed or fixed; Vanilla unchanged.

Work log 2026-12-30: the original draws the brick without a curb there, and the wall repair of D17CK stopped one panel short. The repair now covers the panel; the same fault was fixed in the copies of the alley (levels 5, 9
and 13; not level 4 as written above) and on a rail in level 0, room 78. Brick pixels where the curb belongs went from 12,277 to 1,219. No collision or room data changed; textures only, Modernized only. 31,863 wall
panels were searched; six doubtful places are listed and left alone. One of nine Vanilla pictures differed slightly between two runs, unexplained. [Note 723](../documentation/723-d17cn-alley-curb.md).

### D17CO - Smooth textures as an option

**Status: V2 (post-release; first update). Dependencies: none.**

The OpenGL renderer has a bilinear texture filter from the framework (`u_filter`, `[video] texture_filtering` in the game configuration, default `nearest`). It is not offered in the menus.
Tried on 2026-12-31 with a private configuration: it works for the world, enemies and first-person weapons. Floors and guns look cleaner, near walls softer. What the title draws itself stays crisp.

**To do:**

- A row in OPTIONS > DISPLAY, TEXTURE FILTER: CRISP (default) or SMOOTH, live, saved with the profile. Vanilla stays as it is.
- Faint seams between texture tiles on grass and dirt (TIME TO KILL's first street, DUKE HILL's start).
- Compare, for the user to choose: the title's own drawings (loading logo, item picker, mission items) left crisp, or smoothed as well. They have their own textures.
- A look through every level: fences and other cutouts, water, sprites, enemies up close, decals, the sky. Frame time on the field laptop and the TV PC.

### D17CP - Painted statue out of line in LET THE GAMES BEGIN

**Status: Done (user-accepted 2027-01-01). Dependencies: D17CK, D17CN ([note 723](../documentation/723-d17cn-alley-curb.md)).**

Level 11 (LET THE GAMES BEGIN), room 44: the statue painted in the wall's niches does not line up. Its head and shoulder are on the tile left of the column, its body on the tile beside it, and the niche's edge breaks off in a diagonal over the brick.

- Place: `NAME 11 27325 -501 -67392 280` (at 27325 -501 -67392, facing 280). Console: `goto 11 at 27325 -501 -67392 280`.
- **2026-12-31:** Reported by the user and seen in the current build at that place. Not looked into yet: whether the disc's own tiles are wrong there or one of our repairs moved them (compare with Vanilla first).
- **2026-12-31:** Both are in the disc's data. Room 44: four left-over triangles, a niche one cell off, lie on a wall that is right; Polymorph keeps them on top. They now show the tiles under them. Room 45: one cell had the other statue's foot; it takes the right one. Five faces in `build_ttk_walls.py`, Polymorph only (Classic hides room 44's by its drawing order and keeps room 45's foot). Every niche of the level looked at; the others are right. Compared in game from three places in room 44 and one in room 45.

### D17CQ - Parts of other rooms over the lava yards' walls

**Status: Done (user-accepted 2027-01-01). Dependencies: D17CL ([note 730](../documentation/730-d17cq-wall-backs.md)).**

In two later yards of LET THE GAMES BEGIN (level 11), pieces of the rooms beyond stand over the walls, in the sky.

- Room 35: `NAME 11 79583 -2944 -40211 185`. Console: `goto 11 at 79583 -2944 -40211 185`. Wall tops with thin upright edges over the far wall, and a small scrap to their right.
- Room 33: `NAME 11 80764 -2931 -75393 258`. Console: `goto 11 at 80764 -2931 -75393 258`. A ribbed roof piece, a block with a dark underside and a flat piece over the far walls.
- **2026-12-31:** Reported by the user and seen in the current build at both places. D17CL fixed the same kind of sight in the level's first courtyard and noted that small scraps from wall-top height remain in later yards;
these may be those. The cause at these two places is not looked into yet.
- **2026-12-31:** Cause: world faces show from one side, so the far inside walls of taller rooms (34, 30, 31) showed through the undrawn back of their near walls. A piece over a wall is now left out when everything of it that faces the eye is behind such a back (`wall_backs.h`), in every level and both renderers. Both places clean in Polymorph and Classic; 36 views on six other levels lose nothing.

### D17CR - Slots in the gate pillars of level 26

**Status: Done (user-accepted 2027-01-01). Dependencies: D17BV ([note 731](../documentation/731-d17cr-gate-pillar-slots.md)).**

A narrow slot near the top of each gate pillar showed the sky.

- Places: `NAME 26 4680 -2546 -29208 90`, `NAME 26 5557 -2559 -1548 90`, `NAME 26 14859 -2553 -1541 270`, `NAME 26 15119 -2559 -28865 269`.
- **2026-12-31:** Reported by the user. The disc's level data ends the pillars' upper halves 128 above their ledge. Their lower corners are drawn one grid step lower, on the ledge (Polymorph). All four places compared in game; no other level has the fault.

### D17CS - CLASSIC play style: camera behind walls and sky over the view

**Status: Todo (for beta 2). Dependencies: D17BL, D19Z14.**

A player of 0.1.0-beta.1 reports two faults with PLAY STYLE CLASSIC: the camera sometimes stays behind geometry, apparently where enemies come out of a closet, and the sky sometimes seems to be drawn in front of everything. Levels not given; DUKE HILL is the first place to try for the sky.

Acceptance: both found in game and compared with Vanilla at the same place; the sky never covers the view in CLASSIC; the camera is either shown to be the original's own behavior or repaired; MODERN, SOURCE and Vanilla unchanged.

Research 2027-01-02 (code read only, not reproduced in game):

- CLASSIC uses the original camera; the tight-space camera needs the independent one. The camera part may be the original's own behavior.
- CLASSIC does not change the renderer, so the sky is ours to check. The two may be one fault: with the camera in a wall, the eye can be outside every room near its own. `eye_room_for` (`recomp/src/ttk/eye_room.inc`, D17BL) then keeps the game's room, and a walk from a room the eye is not in can find no opening, which leaves only the sky.
- First check: `DNTTK_EYE_ROOM_TRACE=1` and the `eye_room_unfound` count while the original camera is pressed into walls. If the count rises with the sky, that is the cause.
