# Time to Kill jobs - Weapons and combat

Job descriptions and work logs for D38, D39, D44, D44D, D49, D49J, D51, D63, D63A, D63B, D74 and D77. Status and
dependencies are on [the job board](../MODERNIZATION_JOBS.md); the dated
session log is in the `log-YYYY-MM.md` files beside this one. Moved verbatim
from the board on 2026-11-10 (D58), one section per job in ID order.

## Jobs

### D38 - Play the piano with E

**Status: Done (user-accepted; closeout authorized 2026-10-29).** Selected 2026-10-29; revised to the user's
`research/music/pianobag.wav` and a piano-centered audible radius. Finish
loudness, dynamics and decay while preserving the supplied performance. On successful Modernized piano use,
play the performance while preserving the native animation. Authenticate the
current slot-5 object and interaction; prevent repeated/overlapping starts,
respect effects volume and world/load boundaries, and preserve Vanilla.
Acceptance: private slot-5 interaction/repeat/load checks, unrelated-use and
Vanilla isolation, audio mix regressions, finished render and user playtest.

#### D38A - Re-recorded saloon piano performance

**Status: Done (user-accepted; closeout authorized 2026-10-30). Dependencies: D38 (Done).** Selected 2026-10-30. The user
re-recorded the piano line on a MIDI keyboard; the accepted source is now the
audio of `research/music/pianobag-final.mp4` (local, untracked). Extract it,
trim the leading silence and cut-off tail, give it a quality/mastering pass
(mono fold-down, cleanup EQ, gentle dynamics, short room character, natural
tail fade, normalization to the D38 level) so it sits in the game's mix, and
replace `recomp/assets/audio/piano.wav`. Keep the performance's notes, timing
and pitch. Runtime behavior (native use hook, distance falloff, repeat/load
guards, Vanilla isolation) is unchanged. Acceptance: reproducible processing
with recorded hashes/measurements, build and audio regressions, a private
check of the saloon piano in a copy of UI slot 9 and the user's listening
playtest.

### D39 - Screen flash framework (Duke3D palfrom-style colored flashes)

**Status: Done (D39A-D39G accepted 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md)).**
User, 2026-11-03: the project should be able to make any damage or explosion
flash it wants and fully own the feature. Own colored full-screen
flashes the way EDuke32's `palfrom <intensity> <r> <g> <b>` does: an
instant tint toward a color at intensity/64 that fades by one step a 30 Hz
tic, over the world, weapon, HUD and text. D08G7 drew its flash as PS1 GPU
commands, which only approximate a variable mix (bright blues went purple)
and stepped at the game tick (staggered at 180 Hz). The renderer is ours, so
the flash moves there. Note 370 holds the measured spec, the catalog of
Duke3D's 35 palfrom uses and the design direction. Modernized only; Vanilla
never flashes. Polymorph is the target; Classic is frozen (D39G).

#### D39A - Flash spec: measure palfrom in EDuke32

**Status: Done (user-accepted; closeout authorized 2026-11-03; spec table in [note 370](documentation/370-d39-screen-flash-framework.md)). Dependencies: none.** Confirm the D08G7 measurements in
EDuke32 itself (user install under `~/Games`, the `kroztest` save; private
copies only): drive a few flashes (a test CON or the console: pickup
16 0 32, RPG hit 48 52, white 63 63 63 63, an intensity above 63, two
flashes in a row), capture frames and measure the curve. Record: decrement
per tic, the >63 hold, whether a new flash replaces or keeps the stronger,
the 2-tic peak, the blend (linear per channel in 6-bit palette units), what
is tinted (HUD, text, menus). Clean room: behavior only, no engine code.
**Acceptance:** a measured table in note 370 that D39B/C implement.

#### D39B - Polymorph present tint

**Status: Done (user-accepted; closeout authorized 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md); no in-game trigger until D39C). Dependencies: D39A.** A framework capability in
`recomp/psxrecomp` (export with `export_runtime_patch.py`, verify against
the clean pin): a final full-frame mix(frame, color, weight) pass on the
presented image, for the live present and render-replay redraws, with the
weight evaluated per present from the flash state and the interpolated game
time so the fade is smooth at 120/180/240 Hz (optional Duke3D 30 Hz steps).
Settle the layer (before or after host overlays such as the inventory box and
OSD). Never on menus, loading screens, FMV or the pause screen beyond what
the spec says. **Acceptance:** exact color against the spec on captures,
smooth measured fade at 60/120/180 Hz, savestates and redraws consistent, no
cost when idle, Vanilla and Classic unchanged.

#### D39C - Game flash API and Screen Flashes option

**Status: Done (user-accepted; closeout authorized 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md), D39C section). Dependencies: D39B.** `screen_flash(intensity, r, g, b)`
with palfrom units and rules, state in guest mod memory (D08G7's word or a
small versioned record), a developer console command (`flash 48 63 63 63`),
debug JSON, and an OPTIONS / profile setting Screen Flashes On / Reduced /
Off (accessibility, D21). **Acceptance:** native tests of the rules; console
flashes match D39A captures; option persists. User, 2026-11-03: a color
flash should be issued from the console, as the user recalled EDuke32 allowing.
D39A found EDuke32 itself has none (`palfrom` at its
OSD: "unknown command or cvar"), so the console command takes palfrom
arguments directly: `palfrom 48 52` (alias `flash`).

#### D39D - God-mode off flash on D39

**Status: Done (user-accepted; closeout authorized 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md), D39D section). Dependencies: D39C, D08G7.** Replace the D08G7 add/subtract
quads with `screen_flash(32, 32, 0, 0)` (the measured god-off flash). Keep
the text and the 50% pain grunt. **Acceptance:** user's playtest against
`research/screencaps/dnkroz-dncornholio.mp4`: smooth, exact red.

#### D39E - Damage flashes from real hits

**Status: Done (user-accepted; closeout authorized 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md), D39E section). Dependencies: D39C.** From the original damage handler
`0x800a40a8` (type, amount, attacker, source object), map TTK damage to
Duke3D-style flashes (shots and fire red, explosions strong red, freeze blue,
shrink/expand magenta, toxic gas, falls), not while god mode or the steroid
shield cancels the hit. Survey the damage types first. **Acceptance:** each
mapped type flashes as specified; no flash for canceled hits; Vanilla
unchanged; user's playtest.

#### D39F - Pickup and explosion flashes

**Status: Done (user-accepted; closeout authorized 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md), D39F section; pickups only; the user removed the explosion flashes, left for D41). Dependencies: D39C.** Pickups through `0x80081a48`
(item 16 0 32, weapon 32 0 32, armor 24 0 32), and explosions: survey the
explosion and effect spawns (e.g. `0x8006d594`, `0x80070f7c`) and add a white
flash scaled by size and distance for big blasts (the user's own EDuke32
mods flash white on big explosions). **Acceptance:** pickups and blasts
flash as specified; user's playtest.

#### D39G - Classic renderer fallback

**Status: Done (user-accepted; closeout authorized 2026-11-03; [note 370](documentation/370-d39-screen-flash-framework.md), D39G section). Dependencies: D39C.** Decision (user, 2026-11-03): no god-mode flash on Classic; the D08G7 quads are removed; the D35J5 frozen quads stay. Classic is frozen (2026-11-01): decide
between the D08G7 PS1-quad approximation and no flash, behind the same API.
**Acceptance:** Classic shows the chosen behavior without regressions.

#### D39H - Duke takes the ice look of a frozen enemy

**Status: Done (user-accepted 2026-12-30; next build, not in v0.1.0-alpha.5). Dependencies: D35J5.**
Reported: in first person, with two enemies frozen by the Freezer, Duke turns blue but can still move. A save made in that state was supplied.

Acceptance: Duke never shows another actor's look; a Duke who is really frozen still looks and acts frozen in both views; his power-up looks and the enemies' ice stay; saves made while blue load normal; Vanilla unchanged.

Work log 2026-12-30: cause found and fixed. Modernized only, no setting.

- **What was blue.** Duke's arms and weapon in first person. He was not frozen: freeze flags (`0x22000`) and timer (+0x214) were 0 in the save.
- **Cause.** All actors share one blend state (render context `0x800d67a8` +0x48, color at +0x54). The prop and enemy draws clear it before they set their own look (`0x80031eb0`, `0x80033048`).
  Duke's draw (`0x800348d8`) sets it at his root joint only, and a root nearer than the projection distance is skipped. In first person it is skipped, so his arms and gun kept the look of the actor drawn just before him.
- **The count does not matter.** One frozen enemy is enough when it is the last one drawn before Duke; two make that likelier.
- **Whose fault.** The gap is in the original routine, but its camera is not meant to come that near (note 414); the first-person view exposes it. Vanilla was not seen to do it.
- **Fix.** Duke's draw now starts plain, as the other draws do (`actor_blend_begin`, `first_person.inc`), and his root joint still sets his own look. This also stops the other looks that use the same state (ghostly and see-through actors).
  Nothing wrong was stored, so such saves need no repair. Developer comparison: `DNTTK_ACTOR_BLEND_RESET=0` brings the fault back.

| First person, share of strongly cyan pixels in a patch on the gun | Before | After |
| --- | --- | --- |
| The supplied save, right after loading (draw order: frozen lizard, Duke, lizard) | 83.1% | 0% |
| The same scene thawed, then one real Freezer hit on the lizard drawn before Duke | 86.5% | 0% |
| No enemy frozen | 0% | 0% |

Also run, with frozen enemies set through the debug port: a lizard and a pig cop together, both frozen or one of them, in both views; Duke frozen among them (blue screen in first person, iced body in third) and thawed;
saving and loading while an enemy is frozen; the frozen enemy shattered; the three power-up looks in third person. Every other caller of the actor mesh routine (`0x80010000`) was read: each clears the blend state first,
except Duke's own attached weapon, which takes his look on purpose, and the original loading-screen logo, which Modernized replaces with its own (state read as plain through a level change made with two enemies frozen). The native test covers his main, death and mirror draws, a second Duke, three foreign looks, a frozen Duke and Vanilla.
Unchanged: in first person the power-ups do not tint the gun, and a frozen Duke's gun keeps its colors under the blue screen. Not run live: mirrors, Double Duke, hostages, death, other levels' enemies. User accepted.

### D44D - MINER 69ER tremor: ends partway along the tunnel, shakes the secret room

**Status: Done (user-accepted 2026-12-12).** Dependencies: D44C.

The user reported from a MINER 69ER playthrough that the drill section's
earthquake (D44C) runs slightly too long: it starts in the corridor before
the drill room, which is right, holds through the drill room and the drop,
and then keeps going along the tunnel below. It should end at about
`NAME 2 -23421 11779 1999 185` (room 28, the tunnel under the drop). The
secret area under the drill, `NAME 2 -23897 11399 19839 110` (room 64),
does not shake at all, which does not read as making sense beside the drill.

Scope: Modernized with EARTHQUAKES on (D44C's rule). Hold the tremor in
room 28 only north of a grid line near the reported point, keep the native
jitter masked in the whole room, and hold it in room 64. EARTHQUAKES off and
Vanilla keep the native jitter unchanged. Acceptance: user playtest along
the drop and the tunnel, and in the secret room.

**Work log (2026-12-12, Needs playtest).** The level atlas
(`research/atlas/level02.json`, local) shows the layout: the drill room 38
opens down into the shaft room 11 (not a tremor room; the half-second tail
covers the fall), which lands at the north end (z 13312-17408) of room 28, a
2048-wide tunnel running south to z -8192. The reported end point is at
z 1999, so the tremor now holds in room 28 only while Duke's z (`player+12`)
is at or above the z 2048 grid line. Room 64 (flags 5, the secret flag; z
17408-20480 behind the shaft) is added to the held rooms. The native jitter
mask still uses the overlay's own rooms (28, 35, 36, 38), so the tunnel past
the line is quiet, not the native jitter. Change in
`recomp/src/ttk/earthquake.inc` (`earthquake_tremor_held`); no hook, no
framework edit.

Lab `recomp/analysis/d44d/lab.py` (local; private copy of the D51 cards,
offscreen, `goto 2 at ...`, `DNTTK_QUAKE_TRACE`), player saves hash-checked
unchanged after each run:

| Case | Result |
| --- | --- |
| running south from z 5000 in room 28 | earthquake images every update to z 2017, the tail ends at about z 766 (0.45 s after the line), none after; camera `+0x48` 0 throughout |
| walking south from z 9000 | images throughout (still north of the line) |
| standing in room 64 at the reported point | images held for the whole 4 s |
| EARTHQUAKES off, room 28 at z 1000 | no earthquake |

A vest pig in the tunnel blew up during one run and started its own 16-tic
earthquake (D44A), as expected.

**Revision (2026-12-12).** The user asked for the drop shaft to rumble too,
so the rumbling sections link up (`NAME 2 -23450 7677 18607 177` and
`NAME 2 -23421 8707 17987 176`, both room 11). Room 11 is added to the held
rooms; at both points (`goto ... air`) the earthquake holds (images every
update). The tail past the line is the D44C top-up
(up to about a second at a walk, half a second at a run); at a walk the
shake ends a little south of the reported point.

### D49 - Shots in step with the gun (energy beam lags the aim)

**Status: Done (user-accepted 2026-11-08; energy beam, first person; impact glow split to D49A, rounds in flight to D49B; [note 416](documentation/416-d49-beam-follows-gun.md)). Dependencies: none.**
User: the latency between the weapon's projectile and the weapon movement
needs synchronizing; it is most visible with the energy weapon, whose beam
lags behind where Duke is pointing while moving. While Duke turns or moves and fires, the gun and view follow the
input at once, but the beam (and likely other rounds and their flashes) is
drawn where the gun pointed a moment earlier. No open job covers this
(board checked 2026-11-08). Related finished work to read first: D17B
(input latency at high refresh), the D17 redraw path (redraws between game
ticks), D10G3/D10G4 (the shown view's world time, about 90 ms behind at
120/180 Hz) and D22D (the beam's lock and updater `0x800733C8`). Measure
the gap per weapon (beam start and end against the muzzle each presented
frame, 60 and 180 Hz, first and third person), find whether it comes from
the game tick, the redraw or the beam's own update, then draw shots from
the same aim the gun shows. Modernized only; Vanilla unchanged; hit results
must stay as they are. Acceptance: user playtest turning and strafing while
firing the energy weapon, then the other guns.

**Work log (2026-11-08, Needs playtest).** Measured on a private copy of UI
slot 8 (lab `recomp/analysis/d49/lab.py`, offscreen). Cause: the redraw, not
the game tick or the beam's update. At 120/180 Hz the late view turns the
picture to the newest mouse look and the first-person gun is drawn with it
(D14H), but the world is drawn about 90 ms back, and the beam is a world
segment from the muzzle at its shot (D22D origin record) along its shot
angles, alive about three ticks. A dx=20 turn left up to 29 degrees between
a drawn beam and the view. Fix: each beam's record also holds the view it was
aimed from; late first-person redraws move Duke's own beams (origin, start,
end unless locked, angles) by the view change since the shot, in the
worker's copy only. Gameplay, hits and D22D locks unchanged; 60 Hz, third
person and Vanilla unchanged. Console `beamfollow`, `DNTTK_BEAM_FOLLOW=0`.
After: fast and slow turns at 180 and 120 Hz draw the streak from the muzzle
toward the crosshair; still identical. `ttk-aim-test` (new D49 checks) and
`ttk-input-test` pass. Remaining: the impact glow and sparks are game
particles at the real hit point and still trail by the world delay; the
flamethrower's fireballs and Gatling wall puffs trail the same way; third
person unchanged (Duke and beam both delayed). Needs the user's turning and
strafing playtest with the energy weapon.

**Work log (2026-11-08, part 2, Needs playtest).** User: the beam's root
still left the barrel. Second cause: the first-person gun is drawn in its
presentation pose (D12/D36: anchor pushed past the near cull, per-weapon
offsets, kick) under the body camera, about 330 units from the game muzzle
the beam started at. Each first-person Duke draw now records the barrel tip
exactly as the muzzle flash places it (display hand matrix and the slot's
muzzle vector), and at the list step after Duke's draw each of Duke's beams
gets its origin there under the world camera, angles re-aimed at the end.
Lab: every beam draw at 180 and 120 Hz rooted on the barrel; still, fast
turns and running strafe start at the barrel tip. Suites pass. 60 Hz, third
person, impact glow and other guns unchanged.

**Closeout (2026-11-08, Done).** User playtest at 180 Hz: working; the only
part not lined up is the impact point, which lags behind. User accepted. The impact glow is
D49A; launched rounds are D49B. Matched before/after captures (fast turn,
slow turn, running strafe; `DNTTK_BEAM_FOLLOW=0` against default) are kept
locally in `research/before-after/d49-beam-follows-gun/`.

### D49A - Impact glow at the drawn beam's end (then every gun's wall hits)

**Status: Done (user-accepted 2026-11-08; D41B impact lights stay at the real hit, not raised by the user; beam animation rate split to D49C; user request 2026-11-08, after the D49 playtest: the impact point still lags behind; [note 417](documentation/417-d49a-impacts-follow-beam.md)). Dependencies: D49 (beam drawn from the barrel).**
At 120/180 Hz in first person the energy beam now leaves the barrel toward
the crosshair (D49), but the bright glow and sparks where it meets a wall
stay where the beam really hit, about 90 ms of turning behind, so on fast
turns the beam's end and its glow separate. They are game particles, not the
beam: heap records (D49 lab, [note 416](documentation/416-d49-beam-follows-gun.md))
with a list link at +0/+4, a drifting position at +0x10, the spawn point at
+0x50 (exactly the beam's real end +0x34), a word 0x800606f4 at +0x60 and
type 0x0e; static pointers to them sit around 0x800de610..0x800e10f0. Find
their list and spawner, then in late first-person redraws draw the impact
particles of Duke's own beams at the drawn beam's end (the same view change
D49 applies, or anchored to the moved end), drawing only. Then the same for
the other guns' wall-hit effects (Gatling and pistol puffs and sparks, which
trail the crosshair the same way), and decide with the user whether
D41B's impact lights follow. Gameplay, hit points, damage and Vanilla stay
unchanged; 60 Hz and third person unchanged unless agreed. Acceptance: user
playtest turning fast while firing the energy weapon at near and far walls,
then the Gatling.

**Work log (2026-11-08, Needs playtest).** The glow is not a heap particle:
D49's `0x800606f4` lead was stale stack. The beam updater spawns it through
the effects system (`0x8009cd74(0x307, ...)` at the beam's end every fourth
tick; pool `*0x800c5894`, active list `0x800deb50`, position `+0x1c`, drawn as
a billboard by `0x8009ca2c`); it lives about four game frames and starts ten
bounce-engine sparks (kind `0x04002706`, list `0x800dd7f0`, position `+0x10`)
that fall for a second or more. Bullet wall puffs are effects `0x12` (and
`0x20`/`0x21`/`0x1c` by round type) spawned at the hit by `0x8006f1b8`. Fix
(`impact_follow.inc` in `frame_replay.cpp`, `weapon_aim.cpp`): just before each
gameplay frame is published to the redraw workers, new glows at the end of
Duke's unlocked view-aimed beams take that beam's shot view, new sparks beside
them take the glow's, and new puffs at Duke's view-aimed rounds' wall impacts
(each round bound to its shot by its muzzle at the first sweep) take the
shot's view; tags live in guest memory. Late first-person redraws move tagged
records in the worker's copy by the same view change as D49's beams: glows
always, sparks and puffs for 3 frames, then fading back to their real place
over 5. Drawing only; hits, decals, bullet holes, D41B lights, locks, 60 Hz,
third person and Vanilla unchanged. `DNTTK_IMPACT_FOLLOW=0` compares;
`beamfollow off` turns both off. Lab (private slot 8 copy, offscreen): every
glow tagged at 180 and 120 Hz (0 misses); fast turns put the glow on the
drawn beam's end at the crosshair instead of behind the turn; Gatling 21/21,
pistol 12/12, shotgun 30/30 wall impacts tagged, newest puff on the
crosshair. `ttk-aim-test` (new D49A check) and `ttk-input-test` pass. Open:
whether D41B's impact lights should follow (they stay at the real hit). Needs
the user's playtest: fast turns firing the energy weapon at near and far
walls, then the Gatling.

**Accepted (2026-11-08).** User playtest: solid. D41B's
impact lights stay at the real hit point (the user did not ask for them to
follow). The user's next observation, the beam's own animation looking slower
than the game, is D49C.

### D49B - Rounds leave the gun (flamethrower fireballs, rockets, rounds in flight)

**Status: Done (user-accepted 2026-11-08; no code change: covered by D10H8; [note 424](documentation/424-d49b-rounds-covered-by-d10h8.md); user playtest: the weapons and the RPG felt good; press-to-fire lag on the energy weapon and flamethrower split to D10H9; scoped 2026-11-08 from the D49 findings). Dependencies: D49.**
Rounds that fly on their own (flamethrower fireballs, RPG rockets, freezer
shots and other projectiles Duke launches) are world objects drawn about
90 ms back at 120/180 Hz, so while turning or strafing the newest ones appear
beside the gun instead of leaving the barrel (D49 lab screenshots: the
flamethrower stream off to the side of the crosshair). They cannot simply be
glued to the view like the short-lived beam: draw each of Duke's newest
rounds from the drawn barrel (D49's recorded barrel tip) and along the view
it was aimed from, blending into its real world path within a short age
(about 100-200 ms), drawing only. Measure per weapon (first and third
person, 120 and 180 Hz) before choosing the blend. Hits, flight, damage, D41B
flight lights and Vanilla unchanged. Acceptance: user playtest turning and
strafing while firing the flamethrower, then the RPG and the other launched
weapons.

**Work log (2026-11-08, Needs playtest, no code change).** This job was
scoped before D49D (moving world hits to hide delay read as sliding; the user
chose the EDuke32 feel) and D10H8 (the first-person world draw now replays
the newer game frame: new things appear about 18 ms after their game frame
instead of about 70, about 7 instead of 24 degrees of trail at 360 deg/s).
Lab `recomp/analysis/d49b/lab.py` (local; private apartment card copies,
level 1, `dnstuff`, offscreen, 180 Hz, first person): the flamethrower
launches one fireball (type 14) per game frame; still, the newest fireball is
on the crosshair; slow turns put it a little behind; the stream bends with the
turn as each fireball keeps its own shot's path, as in EDuke32. A/B against
the old draw (`DNTTK_WORLD_DRAW=pair`): the newest fireball sits nearer the
crosshair now, and only very fast turns (dx=20) leave it clearly behind. The
RPG run was spoiled (Duke killed by his own point-blank rocket) and the
freezer key did not select. Asked how to proceed, the user chose to playtest
first. If the current build feels like EDuke32, close as covered by D10H8.
Otherwise choose between the original barrel blend (risks the D49D sliding
look) and a smaller birth-point ease, where new rounds start at the drawn
barrel tip without being turned.

**Accepted (2026-11-08).** User playtest of the current build: the weapons
and the RPG felt good. No code
change: launched rounds are covered by D10H8. The user's other observation,
a lag between mouse button down and the first shot on the energy weapon and
flamethrower (unrelated to this work, in the user's view), is
D10H9.

### D49C - Energy beam animated at the display rate

**Status: Done (user-accepted 2026-11-08; [note 421](documentation/421-d49c-beam-animated-per-redraw.md); user report 2026-11-08, D49A acceptance: the beam itself looks animated at a lower frame rate than the rest of the game runs at the high AUTO setting; the user is unsure whether it is real). Dependencies: D49.**
At 120/180 Hz the energy beam looks good and stays on the gun (D49) with its
glow on its end (D49A), but its own look (texture scroll, flicker, width or
color pulse, or the beam being respawned every game tick) may only change
at the game's tick rate while the rest of the picture is interpolated or
redrawn at the display rate. First establish whether it is real: capture the
beam at 180 and 120 Hz in first person (still and turning) and compare
successive redraws of the same game frame; find which beam fields and draw
inputs change per tick and whether the late redraws repeat them unchanged.
If they step at the tick rate, advance the beam's animated look smoothly
between ticks in the redraws (interpolate or extrapolate by redraw time),
drawing only; if it is already per frame, record that this is how it looks
and close. Hits, beam timing, damage, D49/D49A placement, 60 Hz, third
person and Vanilla unchanged. Acceptance: user playtest at the AUTO rate
firing the energy weapon, still and turning.

**Work log (2026-11-08, Needs playtest).** Real: the beam draw `0x80072868`
advances the beam's look itself each time it runs (wave phase `+0x40` by
2454 of a 4096 turn for 3 strands over 10 segments, stripe parity by the
draw count `+0x58`), once per game frame (about 30 Hz), and every redraw
reloads the frame's memory, so the wave stood still for six presents at
180 Hz. Fix (`frame_replay.cpp` `beams_animate`, `weapon_aim.cpp`): each
gameplay redraw job carries its time past the drawn list's frame and the
worker advances every live beam's phase by that fraction (short way round:
-1642 per frame, the wave flows from the gun) and the draw count by whole
frames on the same clock, worker copy only. Stripes still swap at the game
rate, as on the console. Hits, locks, D49/D49A placement unchanged; 60 Hz
and Vanilla have no redraws; third person smoothed too. Console `beamanim`,
`DNTTK_BEAM_ANIM=0`. Lab (private slot 8 copy): per-redraw phases at 180
and 120 Hz, still, turning and third person, continuous across frames.
`ttk-aim-test` and `ttk-input-test` pass. Executable
`2bff2c5ca40aeb384cb738fa3605c9b3a866853454be6e3bbd087a7f6f868160`. Needs
the user's playtest at AUTO firing the energy weapon, still and turning.

**Accepted (2026-11-08, Done).** User accepted. Stripes stay at the game rate. Still captures (`beamanim` off
against default) are kept locally in
`research/before-after/d49c-beam-animated-per-redraw/`.

### D49D - Pistol and shotgun wall smoke in step with the bullet holes

**Status: Done (user-accepted 2026-11-08: the smoke still trails, but much less; bullet hits left at the real hit like EDuke32, the remaining trail is D10H8; first pass judged worse by the user; user report 2026-11-08, after D49A: with the pistol or shotgun firing at a wall face, the trailing smoke is slightly out of sync with the bullets and appears to move towards the bullet hole; [note 418](documentation/418-d49d-holes-with-smoke.md)). Dependencies: D49A.**
At 120/180 Hz in first person, rapid pistol or shotgun fire into a wall face
while moving and turning quickly makes the smoke at each hit look as if it
travels toward its bullet hole instead of starting on it. Likely lead, to be
confirmed: D49A draws each new wall puff (effects `0x12`/`0x20`/`0x21`/`0x1c`)
under the crosshair for 3 game frames and then eases it back over 5 to its
real hit point, while the bullet hole decal is drawn at the real hit point
from the start, so the puff visibly slides onto the hole. Measure the puff
and decal positions per redraw (pistol and shotgun, still, strafing and fast
turns, 180 and 120 Hz), then make smoke and hole agree without bringing back
the D49A lag: for example move the new decal with its puff by the same view
change, shorten or reshape the settle, or anchor the puff to the hole once
the view change is small. Drawing only; hits, decals' real placement, damage,
D49/D49A beam behavior, 60 Hz, third person and Vanilla unchanged. Test:
private copy of UI slot 8, pistol then shotgun, rapid fire at a wall face
while moving and turning quickly. Acceptance: user playtest of the same.

**Work log (2026-11-08, Needs playtest).** Lead confirmed: D49A drew each new
puff under the crosshair and eased it back while the hole stayed at the real
hit. The hole is a persistent sprite record made by the same impact
(`0x8006f1b8` -> `0x8006d848` -> `0x800a291c`, just before the puff): active
list `0x800e1ef8`, pool `*0x800c5984` (96 of 0x3c bytes), position `+0x20`
exactly the puff's point. Fix (`impact_follow.inc` only): each new hole at one
of Duke's tagged round impacts takes the same tag as its puff, and late
first-person redraws move it by the same view change and weights, so smoke
and hole appear together under the crosshair and settle onto the real hit
together. Drawing only; the game's hole records, hits, damage, D41B lights,
the beam, 60 Hz, third person and Vanilla unchanged. `DNTTK_IMPACT_HOLES=0`
compares. Lab (private slot 8 copy, offscreen): every hole tagged with its
puff (pistol 16/16 and 17/17 at 180/120 Hz, shotgun 60/60, Gatling 27/27);
180 Hz pistol fast-turn presents show the hole outside its puff before and
inside it in every frame after. `ttk-aim-test` and `ttk-input-test` pass.
Open: the pair still glides back to the real hit (D49A timing); needs the
user's playtest, pistol then shotgun, rapid fire at a wall while moving and
turning quickly.

**User playtest (2026-11-08): the user judged it worse.** The
hole sliding across the wall read worse than the smoke sliding onto it.
Discussion: the cause is the high-refresh world delay (50-90 ms), not hitscan;
EDuke32 draws its world 0-33 ms behind and never moves a hit (smoke and hole
are world sprites at the hit). Options discussed: (1) leave bullet hits at the
real hit, (2) shrink the world delay (new job D10H8), (3) move the decorative
hit to the crosshair for real (advised against: guessed placement, marks away
from the damage and lights, everything else still late). User chose (1):
the EDuke32 feel (clean-room) is the goal.

**Work log (2026-11-08, second pass, Needs playtest).** Bullet wall hits are
no longer moved: the D49D hole tagging and D49A's puff following are removed,
with D49A's round impact queue (`weapon_aim.cpp` shot views, round binding,
`aim_take_impacts`) and its `ttk-aim-test` group. The energy beam's glow and
sparks still follow (D49/D49A). Smoke and hole now appear together at the real
hit and never move, like EDuke32; on fast turns the hit trails the crosshair by
the world delay (D10H8). Lab: 180 Hz pistol fast-turn presents show smoke and
hole as one world-fixed hit in every frame; energy weapon 64 glows and 220
sparks tagged, 0 misses. `ttk-aim-test` and `ttk-input-test` pass. Needs the
user's playtest: pistol, shotgun and Gatling at a wall while turning.

**Accepted (2026-11-08).** User playtest: the smoke still trails, but much
less. User accepted. Shrinking the trail
itself is D10H8.

### D49E - Laser Gatling bolts leave from the true muzzle

**Status: Done (user-accepted 2026-11-09; user, 2026-11-09, D41J acceptance: the Laser Gatling does not appear to shoot from its true muzzle like the other weapons now do, and should be tightened up and synced properly with the gun). Dependencies: D10H8, D49B, D41J.**
The Laser Gatling (record 28, the Gatling's upgrade; launches projectile
type 27) does not appear to fire from its drawn muzzle the way the other
guns now do after the D10H8/D49B muzzle work (rounds drawn from the barrel,
in step with the gun). Find where its bolts are drawn and placed in their
first frames, in first and third person at 180 Hz, compared with the regular
Gatling (type 7), and make the bolts start at the Laser Gatling's drawn
barrel and stay in step with its spin and fire animation. Game-wide, not
level-specific; regular Gatling, other weapons and Vanilla unchanged; keep
the D41J bolt lights with the bolts. Test with `dnupgrade`. Acceptance: user
playtest.

**Work log (2026-11-09, Needs playtest).** Cause: the bolt (type 27) is the
game's stretched laser-streak model (0x76a), drawn by `0x8003177c` from the
pool draw loop `0x8006d08c`; the streak reaches back from the bolt by its
drawn length (+0x46), and on its first drawn tick (one tick, 2000 units,
after launch) it runs back to the launch point, the third-person skeleton's
muzzle (`player+0xbc`). In first person the gun is drawn in its own
presentation pose, so the streak came out of the gun's side; a shot from
rest also launches from the previous frame's rest-pose muzzle (as in D47).
The regular Gatling's type 7 has no model, so only the Laser Gatling showed
it; fire timing was already right (streak and flash on the same tick).
Fix: `recomp/src/ttk/bolt_barrel.inc` `bolt_at_barrel`, called from
`frame_replay.cpp` at the bolt's transform load `0x800292a0`, turns and
stretches only that draw's transform copy so Duke's type 27 streak runs on
its first drawn tick from the drawn barrel (first person: the D49
`first_person_drawn_muzzle` point, same as the flash; third person: that
draw's muzzle) to the bolt's real position. Flight, hits, lights and game
records untouched; live frames and 180 Hz redraw workers; Modernized only.
Console `boltbarrel on|off|default`, `DNTTK_BOLT_BARREL=0`. Measured gap
between the streak tail and the drawn barrel before the fix (180 Hz): first
person taps 779 units median (39 deg from the eye), held 663; third person
presses from rest 416, held 42; after, on the barrel. Matched stills
`research/before-after/D49E/`. `ttk-input-test`, `ttk-aim-test` pass.
Executable `4b911c4c301cad13648182c13701b6f7235b94a8af46715a681052c1355168b8`.
Limits: bolts are not blended between game ticks at 180 Hz (as the
original; blending would touch every round); enemy laser bolts (type 35, same
model) unchanged; the muzzle light stays at the launch point; Vanilla not
run (code is Modernized only).

### D49F - Laser Gatling bolts bend from the gun to the crosshair

**Status: Done (user-accepted 2026-11-09; user chose Option 3, with Option 4 if the gun still looks off, 2026-11-09; both implemented, regular Gatling in the same pose at the user's request, [note 426](documentation/426-d49f-laser-bolts-from-barrel.md); user, 2026-11-09, after the D49E closeout: in first person the lasers appear to fire along the gun and then bend toward the crosshair; the user asked for help finding a solution). Dependencies: D49E.**
In first person the Laser Gatling's bolts (type 27) leave the drawn barrel
along one line, then turn onto the line to the crosshair. Likely cause, from
the D49E work (to confirm by measuring): D49E only redraws the streak's first
tick, from the drawn barrel to the bolt's real position 2000 units out. From
the second tick on, the streak is drawn on the bolt's real path, which starts
at the third-person muzzle (`player+0xbc`, about 660 to 780 units from the
drawn barrel in first person) and runs to the crosshair. The visible path
is therefore barrel to first head, then the real line: a kink about one tick
out. The drawn gun's own pointing direction and the 180 Hz tick stepping
(bolts not blended between ticks) may add to it.
Options (on the "Laser Gatling Bend" artifact, https://claude.ai/artifact/GUphhKf5yuzEYmyHtyTUZs;
the user chooses before work starts):
1. Visual convergence to the hit: draw every tick of the bolt on one
   straight line from the drawn barrel to where it will land, with the
   offset shrinking to zero at the predicted hit. Hits unchanged.
2. Visual convergence over a fixed distance: the offset fades over the
   first few ticks, so the kink moves further out and gets much shallower.
   Simplest; hits unchanged; a small bend remains.
3. Real launch from the barrel (Modernized gameplay): the bolt leaves the
   drawn barrel's world point, aimed at the point under the crosshair (a
   trace from the eye), so it really flies straight. Hits change slightly;
   needs a guard for walls right in front of the barrel.
4. Gun toe-in: turn the first-person Laser Gatling pose so its barrel points
   at the crosshair's convergence point; pairs with 1, 2 or 3.
5. Skip the first tick's streak: no bend, but the bolt no longer touches
   the barrel (undoes the D49E look).
Game-wide; regular Gatling, other weapons, third person (unless the same
kink is found there) and Vanilla unchanged; keep the D41J bolt lights with
the bolts. Test with `dnupgrade` at 180 Hz, with `boltbarrel on|off` for A/B.
Acceptance: measured path straightness before and after, matched stills in
`research/before-after/D49F/`, user playtest.

**Work log (2026-11-09, Needs playtest).** Cause confirmed by measuring: the
bolt launched from the skeleton muzzle `player+0xbc`, 400-850 units under
and beside the drawn barrel (about 1050 units ahead of the eye), and D49E
drew only its first tick from the barrel, so the path bent about one tick
out (180 Hz first person, `boltlaunch off`: 14.5 deg median on taps, the drawn
barrel 340 units off the bolt's line; 4.3 deg held; 3.1 deg held while
turning). Option 3 (`weapon_aim.cpp`, gun path, record 28, first person,
Modernized): the origin is the drawn barrel tip (the muzzle flash's point,
D49 `first_person_drawn_muzzle`) placed under the view the shot aims from
(D10G3 shown view, whose whole rotation `frame_replay.cpp` now keeps, or the
game camera at 60 Hz); the direction is still the crosshair point's. Guards:
body-to-origin cover (existing), eye-to-barrel floor and ceiling, and a
step-back toward the eye when the line would leave more than 20 deg off the
view or meet the world short of the point (looking down 36 deg the bolt
grazed the floor and struck 30-90 units past the crosshair point; now 1
unit). After: taps 0.03 deg (barrel 1 unit off the line), held 0.27, turning
0.91 (the view moving after the shot, D49D's EDuke32 behavior); 60 Hz 0.04
and 0.30. Option 4 was needed: slot 7's yaw of -26 put the barrel 30.4 deg
off the bolts' line on screen. The Laser Gatling now has its own tilt
(-12, -8.8, 16): slot 7's pose turned in by yaw alone, keeping the accepted
raise and side view; on screen the barrel now lines up with the bolts (0.0
deg; the axis meets the view ray about 2700 units out). The barrel axis was
taken from the mesh (hexagonal prism along the hand's +y). Regular Gatling
keeps slot 7's pose. `boltlaunch on|off|default` / `DNTTK_BOLT_LAUNCH=0`
switch launch and toe-in together (exact pre-D49F state; redraw workers via
the render state). Hits: 1-6 units from the crosshair point at walls; a
pinned pig cop took 7/7 bolts at 1580 units and 6/6 at 2227. Third person and
the regular Gatling: no barrel launches. `ttk-aim-test` (new D49F case) and
`ttk-input-test` pass. Matched stills `research/before-after/D49F/`. Limits:
cover between the barrel and the target now decides what the bolt meets (as
drawn); targets inside the barrel's depth (about 1100 units) keep the
original retraction to the body; enemy laser bolts, rockets and fireballs
unchanged; Vanilla not run (code is Modernized only, asserted in the suite).
Needs the user's playtest at 180 Hz with `dnupgrade`.

**Work log (2026-11-09, part 2, Needs playtest).** User: Duke should hold the
non-upgraded Gatling gun in the same new position too. Slot 7's tilt itself
is now (-12, -8.8, 16), so both Gatlings share it (the Laser Gatling's own
entry removed; override `DNTTK_FP_WEAPON_TILT7`); `boltlaunch off` shows the
old pose (-12, -26, 16) for both. Lab: the regular Gatling logs the same pose
matrix as the Laser Gatling, its rounds are unchanged; stills
`research/before-after/D49F/fp180-gatling-*`. Suites pass.

### D49G - Shots and muzzle effects lined up with the new weapon motion

**Status: Done (user-accepted 2026-11-28; [note 574](../documentation/574-d49g-muzzle-at-drawn-tip.md)). Dependencies: D49, D36N, D36O.**
User: the energy weapon blast does not line up with the tip of the gun; a
quick review should line everything up after the new
animations. D49 rooted the drawn beam on the barrel tip in first person,
using the placement the muzzle flash uses (display hand matrix and the
slot's muzzle vector). Since then D36N moves the weapon and both arms as one
pose about the grip (sway, inertia, bob, air and landing, run carry, breath),
placed in quarter units under the view lock, and D36O draws the viewmodel in
its own depth slice. Note 572 records that the muzzle flash and held items
were not view-locked and kept whole-unit placement. Lead, not established:
the beam's origin may no longer include the motion pose or the quarter-unit
factor, so it starts beside the tip the player sees.

1. **Energy Weapon.** Measure the drawn beam's start against the barrel tip
   as rendered: still, walking, running, strafing, turning, jumping and
   landing, during idle gestures, at WEAPON MOTION on, subtle and off, first
   and third person, 180 and 120 Hz. Find the cause and root the beam on the
   tip in every case.
2. **Review of every weapon.** With the same measurement, check whatever
   leaves or sits at a muzzle: muzzle flashes, Laser Gatling bolts (D49E,
   D49F), rounds in flight, rockets and fireballs (D49B), the Flamethrower
   stream, the Freezer, and impact glows that follow the beam (D49A). Fix
   game-wide in one place, not per weapon.

Modernized only. Vanilla, hit positions and damage are unchanged. Never
move world hits to hide a gap (D49D). Matched before/after captures for the
README. Tests: the D49 lab measurements, `ttk-near-test` (D36O group),
`ttk-controls-test` (D36N group), `ttk-aim-test`. Acceptance: user playtest
of the Energy Weapon moving and turning, then the other weapons.

**Work log (2026-11-28, Needs playtest).** Cause, measured: not the D36N
motion (the recorded barrel point is taken after the motion pose, from the
gun's own matrix) but the mesh's display scale. The eye view draws the Energy
Weapon and Freezer at 1.4 (slot 8 at 1.2) about the hand, while the muzzle
vector (`0x800c45b0 + slot*0x2c`; Energy Weapon (-8, 350, -16), its mesh's
front end at about (18, 353, -12)) stayed unscaled. The muzzle flash, the
beam's root (D49) and the D49E/F bolt point sat about 140 units back inside
the barrel. This shows since D36O depth-tests the gun in front of the beam:
the start of the beam is now hidden in the gun and it seems to leave the
barrel's side. Fix (`first_person.inc`, Modernized first person):
`drawn_muzzle_scale()` (the mesh's own `slot_scale`) scales the vector for
the recorded tip, which the beam root, D49E streak and D49F launch already
read, and for the native flash (its `a3` gets a scaled guest copy; the game's
table is untouched). A/B `DNTTK_FP_MUZZLE_SCALE=0`. Lab
`recomp/analysis/d49g/` (private slot 8 copy, offscreen): Energy Weapon tip
(81, 177, 746) -> (66, 172, 885) firing, Freezer 150 units out, Gatling and
Flamethrower identical; projected (f fitted on the Gatling's tip) the new
point lands on the drawn front end of both enlarged meshes and the beam's
root follows it; 180 and 120 Hz. Review: every flash uses the one hook (slot
8's vector is zero), the Laser Gatling is scale 1, D49B rounds launch from the
game muzzle (D10H8), D49A glows are at the beam's end, so nothing else needed
a change. Stills `research/before-after/D49G/`. Tests: new `ttk-controls-test`
group D49G (fails with the switch off), 171 groups; `ttk-near-test`,
`ttk-aim-test`, `ttk-input-test` pass. Limits: the flash keeps whole-unit
placement (under 1 unit); third person and Vanilla unchanged (not run, code
is first-person Modernized only); offscreen only. Executable
`17f7bbd7a59d8530237903ab927fcb25525dfee697a73d852696796c2a8344dd`.

**Work log (2026-11-28, round 2, Needs playtest).** The user saw no
difference between the two, and the energy weapon still seemed to fire in
front of the weapon; asked, the user chose the blast drawn over the gun. The blast
is the native muzzle flash mesh (identified in the lab: beam follow off moves
the streak, not the blast; a probe throwing the flash away removed it). Cause:
D36N's view lock draws the gun and arms in a camera space 4 times finer, so
their view depth is 4 times larger; the flash (and held item) transforms were
not locked and kept factor 1, so D36O's depth slice and the held packets'
sort took the flash for the nearest part and painted it over the whole gun.
Fix: `view_locked_transform` also locks the flash (ra `0x8003437c`) and held
item (ra `0x8003414c`) transforms at the frame's factor (A/B
`DNTTK_FP_ATTACHED_LOCK=0`). Lab: the gun is drawn in front and the flash and
beam come out of its front end; pistol, Shotgun, Gatling, Freezer and
Flamethrower flashes at their barrels. Tests: controls 172 groups (new D49G
flash-lock group replaces D08A53's "left alone" check), near 16, aim 11,
input, Python 293 OK. Executable
`4e085dfe6e803f0570e64a8494d7de7ff59d93b0f39346726eac83c87d1ffd2d`.
[Note 574](../documentation/574-d49g-muzzle-at-drawn-tip.md) round 2.

**Accepted (2026-11-28).** User playtest: the energy weapons and Freezer now look solid. User accepted. Closed out as Done: the Energy Weapon and Freezer flashes are drawn behind the gun and the flash and beam leave the drawn tip.

### D49H - Laser Gatling auto aim sends bolts off target

**Status: Done (user-accepted 2026-12-01; closeout authorized). Dependencies: D10H3, D49E, D49F.**

**Report.** With auto aim on, the Laser Gatling's bolts sometimes fly away
from the enemies, toward the ceiling: seen in the level 9 horde room (above
the red-lit area) and earlier in Holy Terror's end sequence, so probably not
horde-specific. The user has not seen it with any other weapon and suspects
the Laser Gatling's auto aim locks onto something that is not an enemy. The
user considers HITSCAN the right auto aim setting for this game.

**Facts (source, 2026-12-01; not yet measured in play).**
- AUTO AIM HITSCAN (the default, D10H3) assists weapon records 4, 5, 6, 7 and
  28 (`weapon_aim.cpp` `duke_aim_hitscan`). Record 28 is the Laser Gatling,
  whose rounds are projectile bolts, not hitscan: it is the only projectile
  weapon in the HITSCAN list (the manual names the Gatling Gun, key 4).
- The auto aim (`duke_aim`) picks only enemies by cone, depth and a vertical
  screen test, then aims at the candidate's point after two traces:
  - a live enemy: its aim center `+0xec`, which the game writes only when the
    enemy is drawn (note 586 section 1), so a point can be stale;
  - a D17BF4 sleeping copy (a horde stand-in): a point from its row
    (`far_copy_targets`), accepted when each trace reaches it or ends on a
    wall within the copy's radius.
- Only the Laser Gatling has the D49F barrel launch (`barrel_launch_record`,
  record 28): its bolt starts at the drawn barrel, and when the line from the
  barrel to the aim point is over 20 degrees off the view or meets a wall
  short of it, the origin steps back toward the eye. With auto aim the aim
  point is the enemy's, not the crosshair's.
- After an assisted shot the round follows its target's first step (D10H2,
  `follow_arm`), at most 512 units and only for actors in main RAM.

**Hypotheses to test.**
1. A stale or wrong aim point: an enemy's `+0xec` from an earlier draw, or a
   stand-in's row point, above the enemy (the ceiling).
2. A stand-in accepted through its wall rule while embedded in geometry.
3. The D49F barrel start and step-back combined with an auto-aim point far off
   the view.
4. The original game's own target lock or projectile behavior for this weapon
   still acting with Modernized auto aim.

**Research first.** Reproduce with the developer aim trace (`DNTTK_AIM_TRACE`,
the weapon aim debug JSON: `last_duke_aim_actor`, `last_duke_aim_row`,
`target`, `origin`, `barrel_steps`) in the level 9 horde room and with no
horde (Holy Terror's end sequence or a spawned group): record each shot's
chosen target, aim point and the bolt's path; compare HITSCAN, OFF and
EDUKE32, and the regular Gatling. Then a fix proposal for the user, including
whether the Laser Gatling should stay in HITSCAN's list as a projectile
weapon.

**Work log (2026-12-01, Needs playtest).** Lab `recomp/analysis/d49h/lab.py`
(offscreen, 180 Hz, first person, private card copies; developer line
`ttk-duke-aim` added to the `DNTTK_AIM_TRACE` output with the chosen enemy or
stand-in, its aim point and position).
- Reproduced: level 9 room 25, 60 pig cops, Laser Gatling held while sweeping
  the view: every auto aimed shot (8 of 109; 96 others had a pig cop against
  Duke, `cover=2`, which skips auto aim) went to a D17BF sleeping stand-in,
  27-30 degrees above the view, and the bolts struck about 1,700 units over
  the eye. Not horde-specific: stand-ins sit at every empty spawn point in
  Modernized extended draw distance (Holy Terror has pig cop stand-ins at
  rows 1, 2, 3, 26, 27, 29, 30 in normal play).
- Cause 1: `far_copy_targets` aimed at the stand-in's position +4 minus its
  bounding radius +0x5a (1022 for a pig cop), taken as the body's middle. +4
  is already the body's center height: live pig cops' aim center +0xec is
  121-124 units above it (measured), Duke's eye 293 above his. The point sat
  about 900 units above the body, over the head of a near stand-in.
- Cause 2: in horde mode a round wakes only the first copy along its path,
  and a copy level with the barrel (behind the path's start, within 0.6 of
  its bounding radius) counted as first: the aimed copy stayed asleep and the
  bolt passed through it into the floor or wall behind.
- Fix (Modernized only; stand-ins and AUTO AIM exist only there): the
  stand-in's point is its own aim center +0xec once the renderer has drawn it
  (copies never move), else its position. Auto aim's "trace ends on a wall
  inside the body" rule uses the game's body size (`far_body_radius`, 576
  for a pig cop) instead of the 1022 bounding radius. A round auto aimed at a
  stand-in wakes it at the shot (`far_copy_wake`, as the Energy Weapon beam
  already did), so its first sweep meets the real enemy. The beam lock's
  reach is unchanged and gets the corrected point.
- After, same scenario: auto aimed shots 11-19 degrees below the view (the
  bodies about 1,000 units away, lower than the eye), none above; each aimed
  stand-in woken by its own shot, the round's line check meets that enemy, no
  world impact after any auto aimed shot. Regular Gatling (record 7): aim at
  aim centers. No horde, level 9 room 25 (242 shots) and Holy Terror near the
  first stand-in group (245 shots): auto aimed shots all at live pig cops'
  aim centers, none off target; neither spot reproduced the report.
- Holy Terror's final room fight is not set up yet (no landmark for that
  room): live-enemy causes there (stale aim centers, hypotheses 1, 3, 4) are
  not ruled out. HITSCAN keeps the Laser Gatling.
- Tests: Python 294 OK (2 skipped), `ttk-aim-test` (stub updated for the new
  `far_copy_targets` argument), `ttk-controls-test`, `ttk-input-test` pass.

**Work log (2026-12-01, second report, Needs playtest).** The user, in the
level 9 horde room with the Laser Gatling, was killed, went on with dnkroz,
and then had no gun in view while the Laser Gatling's bolts and then the
Combat Shotgun's rounds flew from where Duke had died. Read live from the
user's running game over the debug port (no writes): Duke at 53304, -10103,
53914 with his muzzle +0xbc still at the death point 49700, -8807, 50383; his
draw stamp +0x5c stopped at the death frame (459306, frame then 463071). The
object pass 0x800374cc draws a living Duke from his room's actor list (+0x4c,
first loop) and a dying one from the draw list *0x800c5698 (second loop); he
was in neither. His list entry (0x800cf894) still held him but nothing
reached it, its next field overwritten. The game's 1024 list entries
(0x800ce418, free count 0x800d141a) never ran low (lowest 442 free). Every
round starts at +0xbc and the held gun is drawn with Duke's body, so both
symptoms follow. Lab (killed by hurt=, revived by dnkroz after 2, 6 and 10 s,
20 or 40 pig cops, also at the reported death spot): the entry moves to the
draw list at death and back to room 25's list at the revive every time; the
cause of the detached entry is not reproduced.
- Repair (Modernized, `goto.inc` `duke_link_repair`, each of Duke's updates
  while he is alive): when no room's actor list and not the draw list holds
  Duke, he is linked into his room's list with the game's own link
  0x8001c6dc, logged once as `[TTK duke link]`. Lab: Duke's entry cut out of
  room 25's list by hand: relinked within the update, drawn again, the muzzle
  follows him, bolts start at the drawn barrel, the gun is in view. A normal
  death and dnkroz revive with the repair: unchanged, no repair.
- Developer `DNTTK_DUKE_LINK_TRACE=1` (hooks registered only then) logs each
  unlink of Duke (0x8001c918, 0x8001c9ac) and each free of an entry holding
  him (0x8001c6ac) with the caller, to name what detaches the entry.
- Tests: Python 294 OK (2 skipped), `ttk-aim-test`, `ttk-controls-test`
  pass. `ttk-input-test` (pc_input.cpp only, unchanged) hung in this run while
  the player's game was open; it passed earlier in the session.

**Work log (2026-12-01, third report, Needs playtest).** The user reported
that auto aim moved shots to the body, so head shots were impossible. D10H3
aimed an enemy already under the crosshair at its body center +0xec too.
Now an enemy under the crosshair (the crosshair ray's actor, targetable and
hostile) keeps the crosshair's own point; auto aim only searches when the
crosshair meets no enemy (`crosshair_enemy_shots` in the aim JSON; developer
`DNTTK_AIM_CROSSHAIR_ENEMY=centre` keeps the old snap). Head hits are real:
a pinned pig cop (test mover, damage log), Desert Eagle, crosshair swept up
its body: rounds meeting it 374-394 units above its position (its head point
+0xdc at 373) took 1,874 health, elsewhere (308, 357, 492) 468, about four
times; the body center (124 above) never reached the head. Manual updated
(Auto aim).

**Closeout (2026-12-01, Done).** User accepted the three fixes after play. Holy Terror's final room was not separately reproduced; the revive's detached list entry keeps its developer trace for a recurrence.
### D49I - Desert Eagle shots sometimes play a Drak sound

**Status: Done (user-accepted 2026-12-12, with the refinement).** Dependencies: none (D19AI to identify the sound).


The user reported that firing the Desert Eagle sometimes plays one of the
Drak sounds, sound test number 5000 or 5001 by ear, possibly 5007 (group 5
of the sound table, D19AI note 630). It does not happen on every shot. It
may happen with other weapons too.

To reproduce: fire the Desert Eagle normally, many times, and listen.

Scope: trace the sound calls (`0x80068b20` and the sound id each call
plays) while firing, find which code plays the group-5 sound and why, then
stop it without losing any sound the shot should make. Fix the cause in the
system, not one weapon: check every weapon in the same pass, in Vanilla too
(the original or ours). Evidence: a trace of the shots before and after.

**Work log (2026-12-12, Needs playtest).** [Note 642](../documentation/642-d49i-dormant-enemies-do-not-hear.md).
The sound is the enemies' "heard you" voice, original code: every noise (a
round's impact, a landing: the 11 callers of `0x800a62f4`) asks each enemy
on the active list whether it heard (radius and a random roll, no line of
sight), and one that does calls out once (`0x800a5668`; types 26, 95, 116,
634 play `0x5001`, pig cops `0x4001`). Vanilla, MINER 69ER, first Desert
Eagle shot: four Draks and four pig cops at 8,000-17,000 units. Ours added
the dormant enemies (D17AQ past the original radius, D17BF3 over the
fighting count), which the original removes but which stayed on the list:
in Modernized the same shot drew five Drak voices, three from dormant
enemies up to 33,000 units away. Fix (`enemy_reach.inc`, existing hooks):
the noise loop's step `0x8001ca4c` (return `0x800a64b0`) passes over
dormant enemies; the loop's first entry, if dormant, has its voice refused
at `0x8006b270` (return `0x800a5720`) and its hearing fields put back from
the tick's copy. After: five voices, all inside the original radius (27,120;
farthest 16,582), the shotgun the same, all gunshot sounds kept, Vanilla
untouched. The user chose to keep the original's grunts from enemies within
its range. Lab `recomp/analysis/d49i/lab.py` (local). Remaining: user
playtest (Desert Eagle on MINER 69ER).

**Closed out (2026-12-12).** User accepted. Done.

**Work log (2026-12-12, refinement, Needs playtest).** The user reported
that the screech still sounds like part of the gun, since the original
calls it in the same update as the shot, and asked for it a moment later, as
Duke 3D's roam sounds read. Modernized: the heard voice (`0x8006b270` from
`0x800a5720`) is held and played from the player update after 280-520 ms of
game time (varied per enemy, host-side, the game's random sequence
untouched), from where the enemy then stands, if it is still the same type,
alive and awake. The hearing itself is unchanged. `DNTTK_HEARD_DELAY=0`
(developer) plays it at once. MINER 69ER, Desert Eagle: five voices at 332,
365, 432, 501 and 501 ms after the gunshot, none dropped. User accepted. Done.

### D49J - Flamethrower stops on a settled landing

**Status: Done (user-accepted 2026-12-12).** Dependencies: none.

The user reported, using the flamethrower as a torch in MINER 69ER's dark
tunnels, that held fire cuts out when Duke lands a jump and settles, then
starts again about a second later. A bunny hop (jumping again on landing)
does not cut it. Same family as D51 (held fire stopped by the wall bump).

Scope: find what ends held fire on the settled landing (a landing clip or
state that the fire routine refuses), fix it so held fire keeps flowing
through landings, Modernized only, Vanilla unchanged; check the other held
weapons (Energy Weapon, Gatling). Acceptance: user playtest, jumps with the
flamethrower held.

**Work log (2026-12-12, Needs playtest).** Lab `recomp/analysis/d49j/lab.py`
(local; private copy of the D51 cards, offscreen, first person, 60 Hz): fire
held 1.5 s, a jump, fire held 2 s, repeated. Reproduced: a standing jump lands
into the recovery pose 105 (lower track) with the gun up (upper 23) and the
fireballs stop for 734 ms, the whole pose, on every landing. The modern
landing (D08Z3, `landing_recover`) already ends 105 when a direction or jump
is pressed; held fire with a weapon drawn (`+0x3b8` 2, not holster or use)
now ends it too, in the stance 63, as D51 did for the wall bump. The
touchdown update still ends the stream once (the original's ground
transition) and the Flamethrower's ignition ramp `+0x81c` is part way back up
(67); a first revision refilled it to 100 at the recovery (replaced, see
the revision below).
`DNTTK_LANDING_FIRE=off` restores the old behavior for A/B. Change in
`recomp/src/ttk/landing.inc`; counter `fire_recoveries` in the landing
debug JSON.

| Case (rounds `ttk-launch`, gaps over 80 ms) | Before | After |
| --- | --- | --- |
| Flamethrower, standing jump x2 | 734, 734 ms | none |
| Flamethrower, standing jump x3 | 734, 734, 733 ms | none |
| Flamethrower, moving jump (W Space) x2 | 96, 99 ms at the landings (recovery only) | none at the landings; one 100 ms at the first takeoff from standing |
| Flamethrower, ramp refill not yet added | - | 100 ms at each landing |
| Energy Weapon, standing jump x2 | - | none |
| Gatling, standing jump x2 (gaps over 130 ms) | none (landing original) | one 133 ms against its 100 ms cadence |

Vanilla passes `DNTTK_LANDING=original`, where `landing_recover` never runs:
unchanged. Observed there: the original's own 105 hands over to 63 within a
sample with fire held, and some landings still drop the stream for 0.4-0.5 s.
Not investigated further: the cause on the modern path was confirmed
(`DNTTK_JUMP_STEADY=off` did not change the 734 ms), but why the original
path shortens 105 by itself is open. Local checks: unit tests 348 OK,
`ttk-input-test` PASS; `ttk-controls-test` does not link
(`psx_get_cycle_count`, in `modern_controls.cpp`, unchanged here).

**Revision (2026-12-12): the sound.** The user reported the flame's sound
cutting out after the landing. Sound trace (`DNTTK_SOUND_TRACE`): at
touchdown the stream tick `0x8003d524` ran the stream's end `0x8003d3bc`
(loop voice `+0x260` stopped, sound 0x100e) because the fire flag `+0x224`
0x400, set each update by the ready pose 23's handler while fire is held,
was not set in the touchdown update; the old path then re-ignited (0x100c,
0x100d), and the refill above brought the flames back silently. The tick has
no entry hook in the generated code (entry hooks are a fixed opt-in list;
adding one means regenerating), so the fix uses the landing selector's own
request of the dry landing thud 0x2007 (return `0x80054ce4`, every dry
landing, before the pose is chosen and before the tick): with fire held, a
weapon drawn, the gun up in 23 and a stream running (0x800), the fire flag
is set (`landing_fire_keep`, counter `fire_kept`). The Energy Weapon's beam
routine `0x80058a7c` has the same rule (end 0x1011, restart 0x100f/0x1010)
and is covered too. The ramp refill is removed. After, two standing jumps
each: Flamethrower one ignition at the start, no 0x100e, no re-ignition, no
round gap over 80 ms; Energy Weapon the same (no 0x1011); moving jumps (W
Space) the same. Water landings (0x3001) keep the original.

### D49K - Auto aim sends rounds away from the aimed enemy

**Status: Done (user-accepted 2026-12-19; closed out).** Dependencies: D49H (Laser Gatling bolts off target, Done),
D10H3 (Duke 3D style auto aim).

The user reported that auto aim sometimes sends rounds somewhere other than
the enemy Duke is clearly pointing at. It shows most with the Laser Gatling,
and other weapons likely do the same. Evidence: the user's video
`research/screencaps/Video_2026-12-17_17-46-40.mp4` (local), the crosshair
on Moloch while the bolts go elsewhere.

Scope: read the video frame by frame (crosshair, target, where the rounds
go), reproduce on a private run (spawn Moloch, or another large enemy, in
front of Duke), find which target or aim vector the auto aim picks over the
one under the crosshair (a nearer or other target in its cone, a stale lock,
the bolt's own launch), and fix it so a target under the crosshair wins,
for every weapon. Modernized only, Vanilla unchanged. Acceptance: user
playtest with the Laser Gatling and the other weapons on Moloch.

**Work log (2026-12-19, In progress: reproduction).** Lab
`recomp/analysis/d49k/lab.py` (offscreen, level 29, private card copies;
`shoot` pins Moloch with `testmove`, `track` keeps the crosshair on a free
Moloch while fire is held, `angles` reads each bolt's pool record). Developer
line `ttk-duke-aim-candidate` (with `DNTTK_AIM_TRACE=1`) prints every enemy
auto aim considers, with its cone and screen-slope figures.
- The video: Duke hovers on the jetpack above the arena, looking steeply down
  at Moloch with the crosshair on his chest; the drawn bolt streaks run from
  the barrel far past him toward the arena's far side, while an impact flash
  shows on Moloch. Later, flatter shots with the crosshair above Moloch are
  pulled onto him by auto aim as intended.
- Moloch is type 62, class 30, hostile, in room 6's targetable list; his aim
  center `+0xec` is 252 units above his position.
- Not reproduced yet: from the ground (auto aimed shots land), pinned and seen
  from the jetpack 2,400 units above (every bolt hits), and tracking a free
  Moloch from 3,700 units up (81 of 82 shots met him). Bolt flights are
  straight along the written direction, and the pool's yaw/pitch fields (the
  streak's draw angles) match the direction at view pitches 0 to 60 degrees.
- Found on the way: auto aim's vertical test is EDuke32's slope window
  (0.625), which is about 32 degrees either side of a level view but narrows
  to about 8 degrees at a 60 degree look down; and the view stops at about 60
  degrees down, so a Moloch directly below cannot be put under the crosshair.

**Work log (2026-12-19, Needs playtest: cause and fix).** The user's save
state (UI slot 10, a private copy in the lab) reproduced it at once: Duke
hovering on the jetpack just above a block at the arena's edge, looking
steeply down at Moloch, crosshair on him.
- Cause: not auto aim. Every shot was refused by the Modernized aim, and the
  game fired its own bolt, level and without the view's pitch (direction y
  -2 of 4096), which flew far past Moloch. The D49F drawn barrel sits about
  1,000 units ahead along the view, so looking steeply down it was 670 units
  below Duke's feet. The body-to-muzzle cover check started at Duke's x, z at
  the muzzle's height, a point inside the block under him; its trace met the
  block at its own start, the retreat had no direction and the shot was
  refused (31 of 31 shots, `barrel_launches` 0). Only the Laser Gatling
  (record 28, the drawn-barrel launch) reaches that far below Duke; the other
  guns launch from his skeleton muzzle.
- Fix (`weapon_aim.cpp`): the cover segment's start takes the muzzle's height
  only within Duke's own height (his position +4 up to 280 units above it,
  his eye), also after the D49F floor guard. Modernized only (the hook is
  gated by `input_modernized()`); Vanilla unchanged.
- After, same save, fire held 3 s: 32 of 32 shots on the aimed path, each
  round's line meets Moloch (`check=2`), Moloch's health falls faster than
  before (19,328 against 21,280 after the same burst). Same spot with the
  Desert Eagle (22 shots), Combat Shotgun (9) and Buffalo Rifle (3): every
  shot meets Moloch. Before/after frames: `research/before-after/D49K/`
  (local).
- Tests: `ttk-aim-test`, `ttk-input-test` and `ttk-controls-test` (D07
  final-controls fixture) pass; Python 353 OK (2 skipped). `ttk-input-test`
  had stopped linking after D22H10 (no stub for `prayer_pad_request`); stub
  added.
- Not changed: auto aim's narrowing vertical window at steep looks (above).
  Acceptance: the user's playtest at slot 10 and against Moloch generally.

**Closeout (2026-12-19).** User accepted after a playtest at the reported spot.

### D51 - Continuous fire stops when running into a wall

**Status: Done (user-accepted 2026-11-08; closeout authorized; [note 391](documentation/391-d10h6-held-fire-clock.md)). Dependencies: none.**
User: in slot 8, firing continuously with the energy weapon (already
selected) or the flamethrower while holding Shift and running backwards, right
or forwards into any wall (backwards is easiest) cuts the flow of fire.
Reproduce on a private copy of UI slot 8 (internal slot 7):
hold fire with the energy weapon or flamethrower, hold Shift (run) and run
into a wall backwards, sideways or forwards; the stream stops. Find what
ends the fire at the wall contact (a wall-bump or blocked-run state, a
D08/D35 traversal or mantle check, the D10 aim or muzzle-cover logic,
D22D's beam lock, or the original game), whether walking into the wall does
the same, and whether other held weapons (Gatling) are affected. Fix so
held fire keeps flowing while running into walls, Modernized only, Vanilla
unchanged. Acceptance: user playtest in slot 8, both weapons, all three
directions.

**Work log (2026-11-08, Needs playtest).** Private copy of UI slot 8 (lab
`recomp/analysis/d51/lab.py`, offscreen). Reproduced: running back into the
wall with the beam held, Duke plays the wall-bump stumble 95 for about 0.3 s
and the beam stops for 633 ms, then resumes while he keeps pushing. The
stumble is the original's run collision (`0x800537f4`..`0x800538d8`);
D10H6 revision 4 (`weapon_feel_bump`) already swapped it for the original's
plain stop, but only when `weapon_feel_armed()`, i.e. the four guns with a
Duke 3D analog. Not a traversal, mantle, aim or beam-lock check. Fix: the
swap now needs only a drawn weapon (+0x3b8 2) under Modernized RETRO weapon
feel. After, first and third person: Energy Weapon and Flamethrower running
back, right and forward into walls: 33-37 ms between beam rounds, no 94/95,
`bumps_stopped` counts each contact; running left found no wall. Walking (S)
into the same wall never bumps (before or after). Gatling was already covered
(100 ms throughout). The Energy Weapon shows a single 82 ms gap running or
walking forward in open space, unrelated to walls. Vanilla: the swap is gated
by `input_modernized()`. `ttk-input-test`, `ttk-aim-test` pass;
`ttk-controls-test` stops at the known D14 HUD check. User playtest accepted
2026-11-08: fixed.

### D63 - Weapon transitions: investigation, review and rebuild

**Status: Done (2026-11-28, accepted and closed; [note 575](../documentation/575-d63-weapon-switch.md)). Dependencies: none.** User: weapon
transitions are the bigger priority; the user asked for a new weapon
transitions investigation/review/rebuild job. Split from D10H,
which stays shelved for per-weapon fire tuning.

Scope: every way a weapon leaves or enters Duke's hands in Modernized, in
first and third person: switching by number key, wheel and `;` `'`, cycling
within a slot (6: Pipe Bomb, grenade, Dynamite; D08A54), quick taps and
queued choices (D08A37, D08A52), drawing from holstered (left click, Scroll
Lock; D08E, D28), automatic holster and redraw around traversal (ladders,
mantles, water, jetpack; D08J, D08J6, D08O3, D08O5, D08Q5), picking up a
new weapon, running out of ammo, and the quick kick's hand-off.

Work in three stages, with the user's choice between them:

1. **Investigation.** Measure each transition offscreen at 180 Hz: press to
   the old weapon starting to go, its lowered pose, the new one appearing,
   and the first possible shot. Note the native tracks and handlers involved,
   which parts are original timing and which are ours, and how arms, wrists
   and grips look through the change (D08A53, D36N weapon motion). Log
   visible defects such as pops, double draws, hands leaving the gun or
   clipping.
2. **Review.** A report comparing these with Duke 3D / EDuke32 (`research/`
   source: weapon lower and raise through `weapon_pos`, switches allowed
   mid-lower, the newest choice wins) and with modern shooters. Propose what
   to keep, tune and rebuild, behind a Modernized switch. Covers the user's
   own observations, collected at the start of the job.
3. **Rebuild.** Implement the transitions the user picks. Purpose-built where
   the native chain fights it, not layered patches. Lab before/after numbers,
   plus matched before/after captures for visual changes.

Modernized only. Vanilla is unchanged. Ammo, damage and fire timing stay as
they are (those belong to D10H). Read
[note 257](../documentation/257-d36-first-person-presentation-audit.md)
first for first-person presentation ownership. Tests: `ttk-controls-test`
(D08A37, D08A52, D08A54 groups), `ttk-input-test`, and new lab measurements.
Acceptance: user playtest of switching in play, first and third person.
- 2026-11-28 - started. Cause of the weapon swelling in (S, read from the code, not yet
  timed): the original draws the held weapon at `player+0x856` (4096 = full),
  passed as `0x80033e40`'s scale (`0x80035308`). `0x8003f1a4` steps it by
  (frame step `0x800d21fc` x `0x28f5`) >> 10 per update: down to `0x400` while
  upper clip 40 plays backwards (`+0x7e` = 1, holster), up to `0x1000` while it
  plays forwards; the swap at `0x8004e518` starts the new weapon at `0x400`
  (about 0.9 s of growth, derived). The automatic throwable redraws
  (`0x8004e5b8-0x8004e654`) start at full size. In first person the seeded
  weapons (slots 4-11) keep their firing pose through clip 40, so the switch
  shows only the scale ramp. User decisions: first person only (third person
  unchanged); switch time equal or shorter (a few ms longer only as a last
  resort); Quake is the archetype; research the true-3D games (Quake, Quake
  III by video, Half-Life, Doom 3, Quake Alkaline, System Shock 1 and 2,
  Hexen II), not Duke 3D.
- 2026-11-28 - stages 1 and 2 reported (local research, private artifact page
  "Time to Kill Weapon Switching"; reports in `research/d63/`). Measured
  (Modernized first person, 180 Hz lab, guest fields per host frame): press to
  ready 0.63-0.90 s, press to first shot 0.70-1.27 s; most switches hold 333 ms
  of empty hands; the shrink only reaches 68-78%; long guns appear at 25%, grow
  to 52-60% and jump to full in one frame (Vanilla too); pistol, RPG, knife and
  throwables never change size. References: Quake and Alkaline 1.2 (measured)
  and System Shock 1 swap instantly; Half-Life draws from below with no visible
  put-away, fire at 500 ms; Quake III 200 ms down and 250 ms up; Doom 3 about
  220 ms down and 584 ms up, first shot about 660 ms; System Shock 2 a 0.6 s
  linear rise; Quake II and Hexen II about 0.8-1.2 s. None scales the weapon.
  Proposal: full size always in first person, a short drop and a Half-Life
  style rise with settle on the D36N pose, live once in place, newest choice
  wins. Waiting on the user's three decisions (speed A/B, put-away, shared or
  per-weapon curve).
- 2026-11-28 - decisions locked (the user chose B, a short put-away and a
  shared curve, with every new gun appearing under 500 ms): 1B motion plus a
  faster switch, 2A a short put-away (about 170 ms), one shared curve with a
  weight factor. Target: the new gun appears under 500 ms for every weapon
  (planned about 170-200 ms, ready about 400 ms). Plan: in Modernized first
  person only, fast-forward the native holster, empty-hands and draw tracks
  through the animation timer so the original completion handlers still swap
  the weapon; full size always in first person; third person keeps the
  original clip and speed. Stage 3 (rebuild) not started.
- 2026-11-28 - final lock-in (user form on the research page): put-away
  170 ms; rise from low right rotating in; subtle 2-4 degree settle; fire as
  soon as in place; a new choice during the rise sends the gun back down;
  holstered draws use the same rise; throwables get the new motion for
  switches only (the redraw after a throw stays native); automatic holsters
  get the new look and faster in two steps (fast redraw after every automatic
  holster in D63, then the holster before one traversal type at a time:
  ladder, ledge, E, water, jetpack, each against its regression routes); an
  OPTIONS toggle WEAPON SWITCH modern / classic. Stage 3 started.
- 2026-11-28 - stage 3 built ([note 575](../documentation/575-d63-weapon-switch.md)).
  `switch_motion.inc`: in the eye view (WEAPON SWITCH MODERN, default) the
  weapon is always full size; a holster drops it in 170 ms (nose down,
  swung in, ease-in); the draw raises the new gun from low right in 200 ms
  (ease-out) with a 120 ms settle scaled by weight; fire during the rise
  finishes it in 66 ms; a holster mid-rise starts the drop from there; the
  redraw after a throw stays native. Faster original tracks through the
  transition hook (the larger of the existing rules and the switch factor;
  every event still runs): player holsters 1.5x (pistol family) or 3x, empty
  hands 4x keyed on the drop (the holster end clears flag 4), gun draws
  1.5-2.5x. Option: profile schema 85, `--weapon-switch modern|classic`,
  menu entry, manual. Lab (180 Hz): new gun in hand 267-367 ms (was 434-751),
  ready 434-501 (was 634-901); first shot with fire held 784-1034 (was
  1034-1368); holstered draws within one field of before. A first version
  held fire off during the rise and made the left-click holstered draw fire
  150 ms later; replaced by the quick finish. Tests: ttk-controls-test 173
  groups (new D63), ttk-input-test, Python 294 OK. Not live-tested:
  traversal redraws, swimming, flight. Item 8 step 2 (faster holster before
  each traversal type) not built. Needs playtest.
- 2026-11-28 - accepted and closed. User accepted. New backlog job
  D63A for the RPG's own draw and holster animation. Still open from the
  lock-in: item 8 step 2 (the faster holster before each traversal type, one
  at a time), to be scoped when the user asks.
- 2026-11-29 - fix from the D17BF6 playtest. User: putting the keycard in
  the slot no longer shows a keycard in Duke's hand. In the eye view with
  MODERN, E stows the gun (drop, then the hidden phase holding the dropped
  pose below the view); the card is then drawn in the same hand (equipment 1,
  upper 47, insertion 266), and the pose, added to the weapon and both display
  arms, held that hand out of view until the next gun. Now a held item
  (equipment 1) in the hidden phase clears the pose, so the item and its arm
  show as the original draws them; the gun still rises after
  (`switch_motion.inc`, debug JSON `switch.items`, developer A/B
  `DNTTK_FP_SWITCH_ITEMS=0`). Lab (level 0 room 77 slot, first person):
  CLASSIC and the fix show the blue card in the gloved hand, the old layer
  none; the redraw rises and settles as before. Applies to every item drawn in
  the hand after an E stow (cards, mission items, the remote). Test:
  ttk-controls-test D63 group (new card case). See
  [note 579](../documentation/579-d17bf6-enemy-pool-in-mod-memory.md) section 7.
  User-confirmed 2026-11-29: the keycard works.

### D63A - RPG transition: research and modernization

**Status: Done (user-accepted 2026-11-29, closeout authorized; [note 576](../documentation/576-d63a-rpg-deploy.md)). Dependencies: D63.** User: one backlog
job to research the RPG transition, which has its own custom animation unlike
the other weapons, and then modernize it.

Context (D63, [note 575](../documentation/575-d63-weapon-switch.md)): the RPG
(slot 8, the twin cannon launcher; Incendiary RPG record 29 shares its framing)
draws with its own upper track 36, not the shared 6/21/30/40 tracks; its draw
end (`0x8005079c`) sets anim 35 and calls `0x8004013c` with the drawn weapon,
and it never used the swell (drawn at full size from the start). D63 speeds
its draw 2x in the eye view and lays the shared drop and rise over it, which
the user accepted, but its own animation still shows through.

Work in two stages, with the user's choice between them:

1. **Research.** Measure the RPG's holster and draw in Modernized first and
   third person at 180 Hz (tracks 36 and its holster, keys and events, what
   `0x8004013c` does, how the arms, hands and the twin barrels move through
   them, and how they read on screen with the D63 rise and the D36N motion).
   Compare with launcher draws in the D63 references (Quake III, Doom 3,
   Half-Life RPG) and report what to keep and what to change.
2. **Modernize.** Implement what the user picks so the RPG's switch matches
   the D63 switch in feel and timing (new gun in hand under 500 ms), purpose
   built where the native track fights it. Lab before/after numbers and
   matched before/after captures.

Modernized first person only unless the user asks for more; third person and
Vanilla unchanged; WEAPON SWITCH CLASSIC keeps the original. Tests:
`ttk-controls-test` D63 group plus a new D63A check, lab timings.
Acceptance: user playtest of switching to and from the RPG.

#### Work log

- 2026-11-28, stage 1 research (report only; no gameplay code, no build). The
  user asked for deep research first, is open to something completely
  different or a total reanimation in Blender for first person, aiming for a
  gold-standard animation, and prefers animating the existing assets as the
  easier route if it works. Findings (local:
  `research/d63a/ttk-findings.md`, `research/d63a/references.md`, private
  artifact page "Time to Kill RPG Deploy", lab `recomp/analysis/d63a/`,
  captures `research/before-after/D63A/before/`):
  - The RPG (records 8 and 29) is a folding launcher drawn as one of seven
    meshes chosen by `player+0x850` (0..6, table `0x800c2790`: meshes
    1080-1085 fold poses, 124 armed; draw at `0x80035280`). The holster
    (`0x8004f55c`, track 36 backwards) starts the fold with `0x800401c0`; the
    draw end (`0x8005079c`) starts the unfold with `0x8004013c` (with ammo;
    without, it stays folded); `0x800401f0` steps one state per game update
    (33 ms), gated only at `0x80042484`. Track 36 is 3 keys of 40 ticks.
    Firing is not gated by the mechanism.
  - Third person shows the intent: reach over the shoulder, lift overhead
    folded, tubes swing forward and lock. In the eye view only the flipbook
    shows: the folded block rises, then after the rise the tubes flip out
    across the whole view in 33 ms steps; armed 517-651 ms from the press
    (MODERN, 180 Hz lab), rocket with fire held 817 ms.
  - Defects: 30 Hz flipbook at 180 Hz; two motions in series; mid-fold meshes
    span the view; no hands or heft; the faster Modernized holster ends
    mid-fold and the next draw folds the rest before reopening (MODERN and
    CLASSIC); holster fold cut off; unfold and fire start on separate clocks.
  - The fold meshes share no vertex set (no morph), but in mesh 124 each tube
    is a clean 16-vertex group (0-15, 16-31) identical to state 5's.
  - References (18 games): launchers switch no slower than light weapons;
    weight comes from the curve, the heft and a settle while usable.
  - Options A-E (armed mesh only; procedural deploy on mesh 124; retimed
    flipbook; purpose-built Blender launcher with hands; B then D).
    Recommended B first, staged so its runtime serves D; stage 2 starts with
    a per-frame vertex override prototype. Waiting for the user's pick.
- 2026-11-29, stage 2: option B. The user chose option E, beginning with
  B. In the Modernized eye view
  (WEAPON SWITCH MODERN) the RPG draws a guest copy of its armed mesh 124 with
  the two tube pods posed per draw from a deploy amount on the D63 switch
  layer (value 8, blended by the redraw workers): retracted in hand (rear
  collars slid 220 toward the block, pods pitched 16 degrees down), extended
  with a smoothstep over the last 75% of the 200 ms rise, a 6% lock in the
  settle, retracted in the first 120 ms of a drop, finished with the quick
  rise on fire; drawn empty it stays folded until rockets arrive. Fixes on the
  way: direct swaps (shotgun or Gatling to RPG) now rise as the new weapon
  (the layer had kept the old slot, so the native fold showed); the RPG's
  display arms are hidden while the deploy owns it (track 36's reach swung a
  glove across the view on direct swaps, also at HEAD; at rest and firing the
  arms are out of view); the near-clip object path admits the copy
  (`rpg_deploy_owns`, like the DeLorean stand) - outside main RAM it had been
  left to the original routine and drew the launcher higher. Lab (180 Hz):
  armed 383-550 ms from the press (was 517-651), rocket unchanged (817 / 751
  with fire held), copy at u = 1 matches the native armed launcher.
  Tests: ttk-controls-test 174 groups (new D63A group), ttk-input-test,
  ttk-near-test 16, ttk-aim-test 11, Python 294 OK. Captures:
  `research/before-after/D63A/` (local). Needs the user's playtest; option D
  (purpose-built launcher) is the planned follow-up under E.
- 2026-11-29, closed out: user-accepted. Done. Option D
  stays planned as D63B.

### D63A1 - Incendiary RPG drawn folded after a won challenge stage

**Status: Done (user-accepted 2026-12-14; closed 2026-12-14). Dependencies: D63A, D20L2.**

Report (D20L2 playtest): after winning CHALLENGE STAGE 4 (the Incendiary
RPG), the next level (HOLY TERROR) starts with the RPG drawn as usual, but
after 3 (shotgun) and 5 again the launcher is drawn much lower, first person.
In a later save (CHALLENGE STAGE 5 won, HOG HEAVEN next), 5 pressed once the
level started was reported to show no RPG.

Cause (measured, private offscreen copies of the two saves): winning the
stage leaves the base RPG (record 8) owned with the upgrade bit (flags
`0x9`) and 0 rounds of its own; the rockets are in the Incendiary RPG record
29 (8 rounds), the word the original's draw end `0x8004013c` reads when the
upgrade bit is set (`addiu a1, zero, 0x1d`; fold state 6, armed, measured).
The D63A deploy (`switch_rpg_ammo`, `switch_motion.inc`) read record 8's own
word, took the launcher for drawn empty and kept its tubes retracted and
dipped: the low pose. The level start's draw is the game's own (no D63
rise), so it looked right until the next number-key draw. The ammo box
(`ammo_hud.inc`) had the same slip for its shot / refill animation of the
upgraded RPG and flamethrower (the count shown is the game's own).

Fix (Modernized only): both read the upgraded record when the held base
record has the upgrade bit, as the original does. Lab after the fix: HOLY
TERROR start, 3, 5: the RPG armed both times (deploy 1, not empty); HOG
HEAVEN, 5 pressed 0 to 0.6 s after play starts: the armed RPG every time.

Not reproduced: the HOG HEAVEN case with a press after play starts. A 5
pressed during the loading screen (about 7.6 s) is dropped, as any key is
there, and Duke arrives with the HiTemp Flamethrower. `challenge_weapon_lab.py`
key and icon checks pass on all three stages; its E2C1 mantle spot no longer
mantles, the same on the committed tree without this change (the lab's spot,
not this fix).

Playtest 2026-12-14: the user loaded the reported save on the real display;
the Incendiary RPG unfolded fully as normal. User accepted.

### D63A2 - RPG flickers in challenge stage 6

**Status: Done (user-accepted 2026-12-15; [note 649](../documentation/649-d63a2-challenge-stage-weapon-textures.md)). Dependencies: D63A.**

Report (D20L2 playtest, 2026-12-14): on CHALLENGE STAGE 6 (E3C2, level 26)
the RPG, and the Incendiary RPG, show flickering areas in the eye view. The
user suspects textures the level does not have. To find: which faces flicker
(D63A's posed copy or the original mesh too, third person too), what texture
page and palette they sample on this level compared with a campaign level,
and whether the flicker is the image changing (a texture page the level
reuses) or depth; then fix it so the weapon draws the same on every level.
Reproduce offscreen (`level force` to 26, `dnstuff`, 5) before any fix.

Work log, 2026-12-15 (Needs playtest; [note 649](../documentation/649-d63a2-challenge-stage-weapon-textures.md)).
Reproduced: from the second frame the RPG's tube ends turn lilac on stage 6.
Cause: the stage loads the armed RPG mesh (model 124) with those two faces
untextured (CLUT `0xffff`, page `0x20`, the loader's mark for a texture the
level lacks), so they draw the frame buffer; image, not depth. A scan of every
weapon mesh on levels 0-12 and 21-29 found the same on stages 1, 2, 3, 5 and
6 in seven meshes (the RPG, the Crossbow 117, 116, 125, 167, 195, 974; 47
faces a stage, 39 on stage 3), none on the campaign, stage 4 or the boss
levels; a sweep of every weapon key showed the Crossbow and the slot 6 long
gun striped as well. Fix by the D61B look pack (`build_ttk_look.py`,
`stage_weapons`): the three campaign blocks those faces come from (page
`0x2b`) are copied from TIME TO KILL into free VRAM on each stage (free in the
disc images and in live VRAM through combat) and the faces take them. The
loader's level cap went from 8 to 16. Lab: no untextured weapon face left on
any stage; stage 6's RPG steady over six frames; Crossbow and slot 6 gun match
HOLY TERROR; stage 3's flyer orbs unchanged. Modernized only. Remaining: the
user's check, also in third person.

**2026-12-15 - Done.** User accepted.

### D63B - Purpose-built first-person RPG launcher (option D)

**Status: Canceled 2026-11-29, no action necessary (the user judged the Blender version unnecessary). Dependencies: D63A.** The second half
of the user's choice of D63A option E (beginning with B): a new eye-view RPG launcher built in Blender to
the accepted style guide ([note 265](../documentation/265-native-mesh-art-style.md))
with gloved hands, for example a heft from low right onto the shoulder line,
panels and tubes deploying in two beats, a lock and a settle, the reverse on
holster, authored keys sampled at 180 Hz. Reuse D63A's runtime (the posed
guest copy on the weapon mesh hook, the switch layer's deploy amount, redraw
blending, `rpg_deploy_owns`, the arm rule) so only the art and its motion
change. Modernized first person only; third person, Vanilla and WEAPON SWITCH
CLASSIC unchanged; D63A's timing (armed 383-550 ms) is the bar. Read the D36
audit and the D36H5 arm notes first. Acceptance: matched before/after
captures against D63A's and the user's playtest.

### D63C - Throwable switch raises before the other weapon has lowered

**Status: Done (user-accepted 2026-12-10). Dependencies: D63 (Modern
weapon switch, note 575, `switch_motion.inc`), D08A58 (quick throws, the
detonator and the slot-6 draws).**

Report (2026-12-10, paraphrased): switching between the throwables (slot 6:
pipe bomb, detonator, grenade, Dynamite) and another weapon (for example slot
7), the throwable seems to lower slightly quicker than the other weapon comes
up, or the incoming item rises very sharply. The two never overlap on screen,
but the outgoing weapon's last lowered frame is followed at once by the
incoming item well up in view, so the hand-off reads as if a third hand held
the new item. Evidence: the user's video
`research/screencaps/Video_2026-12-10_22-22-32.mp4` (local) and two adjacent
frames from it: the detonator low at the bottom of the screen, then the next
weapon already mostly raised.

Scope, Modernized first person (third person and Vanilla unchanged unless the
investigation shows the same defect there):

1. **Measure first.** Step the video frame by frame at the reported switch and
   reproduce it offscreen with the player's key taps (6 to 7, 7 to 6, the
   detonator after a throw, grenade and Dynamite) at 180 Hz. For each
   direction: the outgoing item's lower (clip, scale `player+0x856`, D63
   drop curve), the frame where the hand is empty, and the incoming item's
   first visible frame and height. Compare the throwables' path (the swap at
   `0x8004e518` and the automatic throwable draws `0x8004e5b8-0x8004e654`,
   which start at full size) with the guns' draw (D63, note 575), and check
   whether the D08A58 slot-6 queue or the detonator hand-off skips part of
   the raise.
2. **Fix the cause:** every switch shows the outgoing item lower out of view,
   a short empty-hand beat, then the incoming item rise from below at the
   same pace as other draws, in both directions. Keep D63's total switch time
   (under 500 ms) unless the user accepts a little more. No sped-up clips
   (D08J10); purpose-built where the native chain fights it.
3. Check every slot-6 item in and out, quick taps and queued choices
   (D08A37, D08A52), the wheel and `;` `'`, Weapon Switch MODERN and CLASSIC,
   gamepad. Matched before/after frame strips.

Read note 257 (D36 first-person audit) and note 575 (D63) first.

Acceptance: switching to and from the throwables shows a believable one-hand
hand-off at 180 Hz, with no frame where the new item is already well up right
after the old one's last lowered frame; switch time per D63; Vanilla
unchanged; user playtest.

Work log, 2026-12-10 (measured with `recomp/analysis/d63c/d63clab.py`, local:
offscreen at 180, private D49 card copy, the D63 switch log, per-field
equipment and upper track rows; player files hash-checked unchanged):

- **Cause.** The throwables never pass through empty hands when switching to
  or from a gun: the game swaps the items directly at the end of the
  outgoing holster. D63 ran every requested non-pistol holster at 3x, so a
  throwable's holster (track 40 backwards) ended 100 ms into the 170 ms drop;
  the new item then rose from the old one's pose only a third of the way
  down, well up at once (the report's third hand). Gun-to-gun direct swaps
  come at about 167 ms, when the drop is done, so guns were unaffected. The
  detonator (equipment 1) was outside the drop entirely: its native
  put-away played and the gun rose straight after. Third, the throwables'
  native clip 40 swings the arm well above the hold under the drop and past
  it in the draw, and the channel then blends from clip 40's last (high)
  frame into the one-key hold clip 39 over about 8 ticks.
- **Change** (`switch_motion.inc`, `first_person.inc`; Modernized eye view,
  WEAPON SWITCH MODERN): the throwables' requested holster runs at 1.5x like
  the pistol family (the swap now comes about 200 ms in, after the drop); a
  direct swap that still arrives before 90% of the drop hides the new item
  below the view for 83 ms and raises it from low right (a fallback, not hit
  in the lab cases); the detonator drops on its put-away (track 40 backwards;
  detonating is track 44 and stays native) and rises on a draw that follows
  a drop; through a throwable's or the detonator's drop and rise, and on
  through clip 40 and the blend into the hold, the eye-view hand holds clip
  39's key instead of the native swing. Throws and detonations keep their
  native redraw. Developer A/B: `DNTTK_FP_SWITCH_HOLD=0`.
- **Measured** (log ms from the press): Energy Weapon to Pipe Bomb, Pipe Bomb,
  HHG and detonator to Energy Weapon, Pipe Bomb to HHG, HHG to Dynamite,
  detonator to Pipe Bomb: the drop completes, the new item in hand at
  260-320 ms and in place at 460-520 ms (Pipe Bomb to Energy Weapon was in
  hand at 218 and in place at 418; about 100 ms longer, the gap); Pipe Bomb to
  pistol through empty hands: gone 303, appear 402. Unchanged: HHG throw and
  detonation native redraws, Shotgun to Gatling, quick 6/7 taps both ways.
- **Before/after:** frame strips of Energy Weapon to Pipe Bomb, detonator to
  Energy Weapon and Pipe Bomb to Energy Weapon at
  `research/before-after/D63C/` (local; before built from the previous code).
- **Tests:** Python suite 345 OK; `ttk-input-test` PASS. `ttk-controls-test`
  did not link (stale stubs from D26D and later); the stubs and one stale
  debug-order assertion were fixed, but the suite then stops in the HUD
  draw stubs (`gadget_hud.inc` dispatch calls not allowed by the harness)
  long before the D63 group, so the native D63 group did not run. That
  harness rot predates this job.
- **Not checked:** gamepad, the wheel and `;` `'` (same switch path),
  third person and Vanilla (gated off, not exercised), real display at 180 Hz;
  the gun to detonator draw after a drop did not occur in the lab (the game
  gave a Pipe Bomb there), so its rise is built but unobserved.

Closed out, 2026-12-10: User accepted. Done.

### D74 - Belfry bells toll when shot

**Status: Done, user-accepted 2026-12-21 ([note 667](../documentation/667-d74-belfry-bells.md)).** Selected 2026-12-20. Make
HOLY TERROR's bronze bells toll when Duke shoots them, with the supplied bell
sample (`research/idoberg-creepy-bell-fx-246592.mp3`, local) tidied to sit in
the game. Each weapon gets a rule: rounds and thrown blades toll, the energy
weapon and laser gatling make no sound, and rapid fire (gatling, held Desert
Eagle) must not retrigger the sample over and over. Modernized only; Vanilla
unchanged. Acceptance: the user's choices on the safeguard design, a private
slot 12 check of every weapon class against a bell, audio mix and load/pause
boundaries, Vanilla isolation and the user's listening playtest.

Work log:

- 2026-12-20, research. The game's only bells are in level 8: three in room
  59 (the belfry hall of UI slot 12) and one in room 42. Each bell is two
  objects: the bell with its wooden headstock (type 148, a 46-vertex model
  about 2040 units across) and the clapper inside it (type 486, 24
  vertices). Neither has the pass-through type flag 0x10. Measured on a
  private copy of UI slot 12 (lab `recomp/analysis/bells/`, local): the
  segment query `0x8006d980` that rounds use returned the bell objects for
  Desert Eagle lines at two bells and at a headstock; a line just under the
  lip missed and met the wall. Bells have damage class 0 and health 1 and
  stay in place when shot. Hook point from the code trace: the object hit
  handler (`0x8006fd10`, impact sound `0x8006f2c4` by projectile kind);
  blasts and flames reach props through `0x800a9bf8` and `0x800a9ee0`. Kinds
  (from the type table `0x800c4bc0`): Desert Eagle 0, shotgun 1, buffalo
  rifle 6, gatling 7, knife 16, axe 17, crossbow 18, energy weapon 15, laser
  gatling 27, freezer 13, flames 14/26. Today kinds 0, 6 and 7 play the
  ricochet `0x6007`/`0x6008` on one hit in four; blades thunk with `0x1001`.
- The sample: 3.5 s stereo with anti-correlated channels (a mono fold loses
  about 5 dB), the ring cut at about -23 dB, peak -10.7 dBFS. A tidied mono
  toll (right channel, the bell's partials continued with a matched noise
  layer to a natural fade, 55 Hz high-pass, -1 dBFS, 6.4 s) is in the
  artifact. Research on other games and audio middleware (RE4, Hitman, Sniper
  Elite, Counter-Strike, Sea of Thieves, Minecraft; Unreal concurrency, FMOD,
  Wwise, Source impact thresholds) supports one ringing state per bell with
  a restrike gate and a ping layer. The recommended design and the four
  simpler alternatives are playable in the artifact's bell lab. Proposed
  audio path: the host mixer with distance falloff and the effects volume as
  for the D38 piano, plus a pan from the listener angle.
- Open choices for the user: gatling behavior (ring state or pings only),
  blasts by radius, a small swing on heavy strikes, enemies hearing the bell,
  and the toll's credit. The toll follows the night-vision and Bio Mask cue
  precedent: the finished edited WAV is tracked in `recomp/assets/audio/`
  and embedded by the build (credited in its README, with a processing
  script that recreates it from the local source), so a clone built with
  its owner's disc has the bell.
- 2026-12-20, decision: the user confirmed the toll ships as a tracked,
  edited WAV with a credit in `recomp/assets/audio/README.md` (source sound
  by idoberg on Pixabay, link and license check date), as for the other
  Pixabay cues.
- 2026-12-20, decision: the user chose mode E (one ring state per bell,
  0.7 s restrike gate, energy with a ceiling, two toll voices with a 0.3 s
  fade-out) for rapid fire, with the ping layer slightly quieter than the
  first draft (2.5 dB in the artifact's lab; the final level set by ear in
  the game). Still open: blasts by radius, a swing on heavy strikes,
  enemies hearing the bell.
- 2026-12-20, swing feasibility (not yet proven). Objects are drawn by the
  loop at `0x800a2860`, which passes each draw record to `0x800a2690`: model
  at record `+0x2c`, a rotation and translation matrix at `+0xc`, placed by
  `0x8002e02c`. A draw-time hook for the bell model can multiply a swing
  into that matrix about the headstock pivot (the clapper on its own lag);
  Polymorph takes the game's projection, so it follows. A blind probe on a
  private run (heading changed on the object, and writes to records holding
  the bell's position) showed no usable result: the matrix is not stored on
  the object. Proof shot first when the job is built.
- 2026-12-20, decisions complete: explosions near a bell do not toll; an
  RPG rocket (kinds 8 and 28) that hits the bell directly tolls at full
  strength through the object-hit path. Pipe bombs, holy hand grenades and
  dynamite stay silent. The swing is wanted and is built first, proven
  with before/after shots. No enemy reaction. Ready to implement.
- 2026-12-20, belfry motif: the user asked for the three room 59 bells to
  be tuned to the opening interval of Lee Jackson's "Grabbag" (up a minor
  third, then a whole step), from the user's own playing; the theme's MIDI
  is not used. The toll's strike tone is F (about 174 Hz). Candidates: D F G
  (-3, 0, +2 semitones, recommended) or C D# F (-5, -2, 0), each bell the
  toll resampled; the room 42 bell keeps F. Both are playable in the
  artifact. The composer's credit and copyright notices and the Gearbox
  notice (wording from the theme's license file) are added to `README.md`
  and `recomp/assets/audio/README.md` for the piano and this motif.
- 2026-12-20, decision: the user chose C D# F for the three room 59 bells
  (-5, -2 and 0 semitones from the toll's F, the toll resampled per bell;
  F# A B was also auditioned), to be confirmed by ear in the game. The
  motif plays in the order a player meets the bells; the room 42 bell keeps
  F. Every design choice is made; implementation starts with the swing.
- 2026-12-21, built (Modernized only): `belfry_bells.cpp` finds the bells
  and clappers by their models, asks the game's own segment query again at
  each round sweep near a bell (`round_segment_query`), applies the weapon
  table (headstock-first lines knock on wood, one strike a shotgun blast)
  and swings each bell about its headstock axle in the draw's copy of its
  matrix, the clapper trailing; the pose reaches the redraw workers in the
  render state. `bell_audio.cpp` holds the ring state (1.5 s energy, 0.7 s
  restrike gate, two tolls a bell with a 0.3 s choke, pings at 0.75 and
  four a bell), the C D# F resampling, distance and pan, the effects
  slider, pause hold and 150 ms load fade. The toll is
  `recomp/assets/audio/bell-toll.wav` from the tracked
  `prepare_bell_audio.py` (deterministic), credited in both READMEs.
  Offscreen on a private slot 12 copy: Desert Eagle, shotgun, Gatling (15
  rounds, 3 tolls), knife, axe, buffalo rifle, crossbow and a direct RPG
  hit each strike with their strength; the Laser Gatling stays silent and
  the energy weapon never enters the sweep; pitches -5, -2, 0 along the
  row; a smooth swing at the auto frame rate; Vanilla inactive. Native
  `ttk-audio-test` covers the ring state. Needs the user's listening test
  (level, pings, pitches, swing size).

**Closeout (2026-12-21, Done).** The user played the bells in game and
accepted the toll level, the pings, the C D# F pitches and the swing as built.
No tuning change. User accepted.

### D77 - Freezethrower as in Duke Nukem 3D

**Status: Done (user-accepted 2026-12-30; [note 729](../documentation/729-d77-freezethrower.md)). User accepted. Dependencies: D12E1, D39H.**
Requested: the Freezethrower works as in EDuke32, with a setting to go back. Design approved 2026-12-30.

Acceptance: ice takes health and only the last hit freezes, for enemies and for Duke; a touch never shatters; Duke kicks a frozen enemy by himself when he comes near facing it; every other way of killing works; FREEZETHROWER: ORIGINAL and Vanilla keep the old rules.

Work log 2026-12-30: built and measured in the game, both settings. Modernized, default DUKE 3D.

- **Rules.** A shot takes 20 to 27 of 100, half as much after each bounce. Frozen 4.6 s, then 1 health. More ice and a touch do nothing; any other hit shatters.
- **Kick.** The quick kick, both views, weapon stays up. In third person it starts nearer (720 plus what he closes) than Duke 3D's 1326, because from there the foot would visibly miss.
- **Bosses, turret, robots.** Ice hurts them now, and they die in the ordinary way without freezing.
- **Vest pig and flyers.** They freeze and thaw like the rest. In the original the vest pig never thawed and flyers shattered at once.
- **Found on the way.** At arm's length Duke's own ice hit him as it was fired, and rounds came back off bodies. With DUKE 3D a round ends on the body it hits and spares its shooter until it has bounced.
- **Open.** No water drips before the thaw (no fitting effect found).
- **Carried items.** A shattered enemy drops its mission card, weapon, ammo or health item once, as a shot one does, in both settings.

To play: `python3 recomp/tools/local/run.py`, take the Freezer (0), shoot a pig cop until it freezes, walk at it facing it, then try again with the back turned.
